// SPDX-License-Identifier: LGPL-2.1-or-later
// Copyright (C) 2026 Jozef Mlich <jmlich83@gmail.com>

#include "steprecorder.h"

#include "teststeps.h"

#include <QCoreApplication>
#include <QGuiApplication>
#include <QKeyEvent>
#include <QKeySequence>
#include <QMouseEvent>
#include <QQmlContext>
#include <QQuickItem>
#include <QQuickWindow>
#include <QStyleHints>

// A longer pause becomes a wait step; the steps wait no longer than this either.
static const int pauseTime = 1000;

StepRecorder::StepRecorder(QQuickWindow* window, const QString& stepsFile)
    : QObject(QCoreApplication::instance())
    , m_file(stepsFile)
{
    if (!m_file.open(QIODevice::WriteOnly | QIODevice::Truncate | QIODevice::Text)) {
        qWarning("coverage-quest: cannot write %s; nothing is recorded", qPrintable(stepsFile));
        return;
    }
    m_out.setDevice(&m_file);
    m_out << "# Recorded by coverage-quest --record. Add expect lines, then replay it with --steps (doc/steps.md)."
          << Qt::endl;
    m_out << "size " << window->width() << " " << window->height() << Qt::endl;
    m_idle.start();

    m_typedTimer.setSingleShot(true);
    m_typedTimer.setInterval(pauseTime);
    connect(&m_typedTimer, &QTimer::timeout, this, &StepRecorder::writeTyped);
    connect(QCoreApplication::instance(), &QCoreApplication::aboutToQuit, this, &StepRecorder::writeTyped);
    QCoreApplication::instance()->installEventFilter(this);
}

bool StepRecorder::eventFilter(QObject* watched, QEvent* event)
{
    QQuickWindow* window = qobject_cast<QQuickWindow*>(watched);
    const QEvent::Type type = event->type();
    if (window && (type == QEvent::MouseButtonPress || type == QEvent::MouseButtonRelease)) {
        QMouseEvent* mouse = static_cast<QMouseEvent*>(event);
        if (mouse->button() == Qt::LeftButton && type == QEvent::MouseButtonPress) {
            mousePress(window, mouse->position());
        } else if (mouse->button() == Qt::LeftButton && m_pressed) {
            mouseRelease(mouse->position());
        }
    } else if (window && type == QEvent::KeyPress) {
        keyPress(static_cast<QKeyEvent*>(event));
    } else if (m_pressed && type == QEvent::MouseButtonPress && qobject_cast<QQuickItem*>(watched)) {
        // The window passes the press on to the items under it until one takes it: the last one has it.
        m_pressItem = static_cast<QQuickItem*>(watched);
    }
    return false;
}

void StepRecorder::mousePress(QQuickWindow* window, const QPointF& position)
{
    writeTyped();
    if (m_idle.elapsed() > pauseTime) {
        m_out << "wait " << pauseTime << Qt::endl;
    }
    m_pressed = true;
    m_pressPosition = position;
    m_pressTime.start();
    m_pressWindow = window;
    m_pressItem = nullptr;
}

void StepRecorder::mouseRelease(const QPointF& position)
{
    m_pressed = false;
    const QStyleHints* hints = QGuiApplication::styleHints();
    const int x = qRound(m_pressPosition.x());
    const int y = qRound(m_pressPosition.y());
    if ((position - m_pressPosition).manhattanLength() > hints->startDragDistance()) {
        m_out << "drag " << x << " " << y << " " << qRound(position.x()) << " " << qRound(position.y()) << Qt::endl;
    } else if (m_pressTime.elapsed() >= hints->mousePressAndHoldInterval()) {
        // To 100 ms, so that a replay records the same file again
        const int duration = int(m_pressTime.elapsed() + 50) / 100 * 100;
        m_out << "hold " << x << " " << y << " " << duration << Qt::endl;
    } else {
        const QString name = clickName(m_pressPosition);
        if (name.isEmpty()) {
            m_out << "tap " << x << " " << y << Qt::endl;
        } else {
            m_out << "click " << name << Qt::endl;
        }
    }
    m_idle.start();
}

// The id or objectName under which click finds the pressed item or the nearest named item around it; empty when
// a click on that item would not hit the same place: no name, a name that click finds elsewhere first, or a press
// away from the middle of the item, where click clicks.
QString StepRecorder::clickName(const QPointF& position)
{
    if (!m_pressWindow) {
        return QString();
    }
    for (QQuickItem* item = m_pressItem; item; item = item->parentItem()) {
        // A Popup, Dialog or Drawer has its name; its popup item has the popup as its parent object.
        QObject* object = item;
        if (item->inherits("QQuickPopupItem") && item->parent()) {
            object = item->parent();
        }
        QQmlContext* context = qmlContext(object);
        // The ids inside Qt Quick Controls styles belong to Qt, not to the app.
        if (!context || context->baseUrl().toString().startsWith("qrc:/qt-project.org/")) {
            continue;
        }
        QString name = context->nameForObject(object);
        if (name.isEmpty()) {
            name = object->objectName();
        }
        if (name.isEmpty()) {
            continue;
        }
        if (TestSteps::findVisibleItem(m_pressWindow->contentItem(), name) != item) {
            return QString();
        }
        const QPointF inItem = item->mapFromScene(position);
        const bool nearMiddle = qAbs(inItem.x() - item->width() / 2) <= item->width() / 4
            && qAbs(inItem.y() - item->height() / 2) <= item->height() / 4;
        return nearMiddle ? name : QString();
    }
    return QString();
}

void StepRecorder::keyPress(QKeyEvent* event)
{
    const int key = event->key();
    if (key == Qt::Key_Shift || key == Qt::Key_Control || key == Qt::Key_Alt || key == Qt::Key_Meta
        || key == Qt::Key_AltGr || key == Qt::Key_CapsLock || key == Qt::Key_NumLock) {
        return;
    }
    const bool shortcut = event->modifiers() & (Qt::ControlModifier | Qt::AltModifier | Qt::MetaModifier);
    QString name;
    if (key == Qt::Key_Return || key == Qt::Key_Enter) {
        name = "Return";
    } else if (key == Qt::Key_Backspace) {
        name = "Backspace";
    } else if (key == Qt::Key_Escape) {
        name = "Escape";
    } else if (key == Qt::Key_Left) {
        name = "Left";
    } else if (key == Qt::Key_Right) {
        name = "Right";
    } else if (key == Qt::Key_Up) {
        name = "Up";
    } else if (key == Qt::Key_Down) {
        name = "Down";
    }
    const QString text = event->text();
    const QList<uint> characters = text.toUcs4();
    const bool printable = !characters.isEmpty() && QChar::isPrint(characters.first());

    if (name.isEmpty() && !shortcut && printable) {
        if (m_typed.isEmpty() && m_idle.elapsed() > pauseTime) {
            m_out << "wait " << pauseTime << Qt::endl;
        }
        m_typed += text;
        m_typedTimer.start();
    } else {
        writeTyped();
        if (m_idle.elapsed() > pauseTime) {
            m_out << "wait " << pauseTime << Qt::endl;
        }
        if (!name.isEmpty() && !shortcut) {
            m_out << "key " << name << Qt::endl;
        } else {
            const QString keys = QKeySequence(event->keyCombination()).toString();
            m_out << "# not recorded: the key " << keys << Qt::endl;
        }
    }
    m_idle.start();
}

void StepRecorder::writeTyped()
{
    m_typedTimer.stop();
    if (!m_typed.isEmpty()) {
        m_out << "type " << m_typed << Qt::endl;
        m_typed.clear();
    }
}
