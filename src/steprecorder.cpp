// SPDX-License-Identifier: LGPL-2.1-or-later
// Copyright (C) 2026 Jozef Mlich <jmlich83@gmail.com>

#include "steprecorder.h"

#include "teststeps.h"

#include <QCoreApplication>
#include <QGuiApplication>
#include <QKeyEvent>
#include <QKeySequence>
#include <QLineF>
#include <QMouseEvent>
#include <QQmlContext>
#include <QQuickItem>
#include <QQuickWindow>
#include <QStyleHints>
#include <QTouchEvent>
#include <QWheelEvent>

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

    m_pendingTimer.setSingleShot(true);
    m_pendingTimer.setInterval(pauseTime);
    connect(&m_pendingTimer, &QTimer::timeout, this, &StepRecorder::writePending);
    connect(QCoreApplication::instance(), &QCoreApplication::aboutToQuit, this, &StepRecorder::writePending);
    QCoreApplication::instance()->installEventFilter(this);
}

StepRecorder::~StepRecorder()
{
    writePending();
}

bool StepRecorder::eventFilter(QObject* watched, QEvent* event)
{
    QQuickWindow* window = qobject_cast<QQuickWindow*>(watched);
    const QEvent::Type type = event->type();
    if (window && (type == QEvent::MouseButtonPress || type == QEvent::MouseButtonRelease)) {
        QMouseEvent* mouse = static_cast<QMouseEvent*>(event);
        // Qt makes mouse events from touch that no one took; the touch is recorded instead.
        if (mouse->device() && mouse->device()->type() == QInputDevice::DeviceType::TouchScreen) {
            return false;
        }
        if (mouse->button() == Qt::LeftButton && type == QEvent::MouseButtonPress) {
            mousePress(window, mouse->position());
        } else if (mouse->button() == Qt::LeftButton && m_pressed) {
            mouseRelease(mouse->position());
        }
    } else if (window && type == QEvent::KeyPress) {
        keyPress(static_cast<QKeyEvent*>(event));
    } else if (window && type == QEvent::Wheel) {
        wheel(static_cast<QWheelEvent*>(event));
    } else if (window && (type == QEvent::TouchBegin || type == QEvent::TouchUpdate || type == QEvent::TouchEnd)) {
        touch(static_cast<QTouchEvent*>(event));
    } else if (m_pressed && type == QEvent::MouseButtonPress && qobject_cast<QQuickItem*>(watched)) {
        // The window passes the press on to the items under it until one takes it: the last one has it.
        m_pressItem = static_cast<QQuickItem*>(watched);
    }
    return false;
}

// Writes what is pending and a wait step after a pause, before a new step starts.
void StepRecorder::writePause()
{
    writePending();
    if (m_idle.elapsed() > pauseTime) {
        m_out << "wait " << pauseTime << Qt::endl;
    }
}

void StepRecorder::mousePress(QQuickWindow* window, const QPointF& position)
{
    writePause();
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
        if (m_typed.isEmpty()) {
            writePause();
        }
        m_typed += text;
        m_pendingTimer.start();
    } else {
        writePause();
        if (!name.isEmpty() && !shortcut) {
            m_out << "key " << name << Qt::endl;
        } else {
            const QString keys = QKeySequence(event->keyCombination()).toString();
            m_out << "# not recorded: the key " << keys << Qt::endl;
        }
    }
    m_idle.start();
}

// Turns at one place with the same Ctrl add up to one step.
void StepRecorder::wheel(QWheelEvent* event)
{
    const int delta = event->angleDelta().y();
    const bool ctrl = event->modifiers() & Qt::ControlModifier;
    const bool samePlace = (event->position() - m_wheelPosition).manhattanLength()
        <= QGuiApplication::styleHints()->startDragDistance();
    if (delta == 0) {
        return;
    }
    if (m_wheelDelta == 0 || !samePlace || ctrl != m_wheelCtrl) {
        writePause();
        m_wheelPosition = event->position();
        m_wheelCtrl = ctrl;
    }
    m_wheelDelta += delta;
    m_pendingTimer.start();
    m_idle.start();
}

// The scale is measured from where the fingers moved past the drag threshold, as a pinch handler does, so that the
// replay gives the handler the same scale.
void StepRecorder::touch(QTouchEvent* event)
{
    const QList<QEventPoint>& points = event->points();
    const bool twoDown = points.size() == 2 && points.at(0).state() != QEventPoint::State::Released
        && points.at(1).state() != QEventPoint::State::Released;
    if (twoDown) {
        const double distance = QLineF(points.at(0).position(), points.at(1).position()).length();
        if (!m_touching) {
            writePause();
            m_touching = true;
            m_pinchCenter = (points.at(0).position() + points.at(1).position()) / 2;
            m_pressDistance = distance;
            m_startDistance = 0;
        } else if (m_startDistance == 0
            && qAbs(distance - m_pressDistance) > 2 * QGuiApplication::styleHints()->startDragDistance()) {
            m_startDistance = distance;
        }
        m_lastDistance = distance;
        return;
    }
    if (m_touching && event->type() == QEvent::TouchEnd) {
        m_touching = false;
        if (m_startDistance > 0) {
            const double scale = qRound(m_lastDistance / m_startDistance * 100) / 100.0;
            m_out << "pinch " << qRound(m_pinchCenter.x()) << " " << qRound(m_pinchCenter.y()) << " "
                  << QString::number(scale) << Qt::endl;
        }
        m_idle.start();
    }
}

void StepRecorder::writePending()
{
    m_pendingTimer.stop();
    if (!m_typed.isEmpty()) {
        m_out << "type " << m_typed << Qt::endl;
        m_typed.clear();
    }
    if (m_wheelDelta != 0) {
        m_out << "wheel " << qRound(m_wheelPosition.x()) << " " << qRound(m_wheelPosition.y()) << " " << m_wheelDelta
              << (m_wheelCtrl ? " ctrl" : "") << Qt::endl;
        m_wheelDelta = 0;
    }
}
