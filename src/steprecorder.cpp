// SPDX-License-Identifier: LGPL-2.1-or-later
// Copyright (C) 2026 Jozef Mlich <jmlich83@gmail.com>

#include "steprecorder.h"

#include "teststeps.h"

#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QGuiApplication>
#include <QKeyEvent>
#include <QKeySequence>
#include <QLineF>
#include <QLocale>
#include <QMetaProperty>
#include <QMouseEvent>
#include <QQmlComponent>
#include <QQmlContext>
#include <QQmlEngine>
#include <QQuickItem>
#include <QQuickWindow>
#include <QStyleHints>
#include <QTextStream>
#include <QTouchEvent>
#include <QTranslator>
#include <QWheelEvent>

// A longer pause becomes a wait step; the steps wait no longer than this either.
static const int pauseTime = 1000;

StepRecorder::StepRecorder(QQuickWindow* window, const QString& stepsFile)
    : QObject(QCoreApplication::instance())
    , m_appWindow(window)
{
    const QFileInfo info(stepsFile);
    QString name = info.fileName();
    m_folder = info.absolutePath();
    if (info.isDir()) {
        // The first steps file of the folder, or a new one
        m_folder = info.absoluteFilePath();
        name = files().value(0, "scenario-1.steps");
    }
    openFile(name);
    if (!QFileInfo(m_stepsFile).isWritable()) {
        qWarning("coverage-quest: cannot write %s; nothing is recorded", qPrintable(m_stepsFile));
        return;
    }
    m_idle.start();

    m_pendingTimer.setSingleShot(true);
    m_pendingTimer.setInterval(pauseTime);
    connect(&m_pendingTimer, &QTimer::timeout, this, &StepRecorder::writePending);
    connect(QCoreApplication::instance(), &QCoreApplication::aboutToQuit, this, &StepRecorder::writePending);
    QCoreApplication::instance()->installEventFilter(this);
    showPanel();
}

// In an engine of its own, so that the app's engine and its contexts stay as they are.
void StepRecorder::showPanel()
{
    QQmlEngine* engine = new QQmlEngine(this);
    engine->rootContext()->setContextProperty("recorder", this);
    QQmlComponent component(engine, QUrl("qrc:/coverage-quest/RecorderPanel.qml"));
    QObject* object = component.create();
    m_panel = qobject_cast<QQuickWindow*>(object);
    if (!m_panel) {
        qWarning("coverage-quest: the recorder window failed: %s", qPrintable(component.errorString()));
        delete object;
        return;
    }
    static_cast<QObject*>(m_panel)->setParent(this);
    if (m_appWindow) {
        m_panel->setPosition(m_appWindow->x() + m_appWindow->width() + 20, m_appWindow->y());
    }
}

void StepRecorder::installTranslator()
{
    QTranslator* translator = new QTranslator(QCoreApplication::instance());
    if (translator->load(QLocale(), "coverage-quest", "_", ":/coverage-quest/i18n")) {
        QCoreApplication::installTranslator(translator);
    } else {
        delete translator;
    }
}

StepRecorder::~StepRecorder()
{
    writePending();
    // before its engine
    delete m_panel;
}

bool StepRecorder::eventFilter(QObject* watched, QEvent* event)
{
    QQuickWindow* window = qobject_cast<QQuickWindow*>(watched);
    const QEvent::Type type = event->type();
    if (m_paused || m_playing || (m_panel && window == m_panel)) {
        return false;
    }
    if (window && (type == QEvent::MouseButtonPress || type == QEvent::MouseButtonRelease || type == QEvent::MouseMove)
        && (!m_picking.isEmpty() || m_pickPressed)) {
        QMouseEvent* mouse = static_cast<QMouseEvent*>(event);
        if (type == QEvent::MouseButtonPress && !m_picking.isEmpty()) {
            m_pickPressed = true;
            pick(window, mouse->position());
        } else if (type == QEvent::MouseButtonRelease) {
            m_pickPressed = false;
        }
        return true;
    }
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
        addStep(QString("wait %1").arg(pauseTime));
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
        addStep(QString("drag %1 %2 %3 %4").arg(x).arg(y).arg(qRound(position.x())).arg(qRound(position.y())));
    } else if (m_pressTime.elapsed() >= hints->mousePressAndHoldInterval()) {
        // To 100 ms, so that a replay records the same file again
        const int duration = int(m_pressTime.elapsed() + 50) / 100 * 100;
        addStep(QString("hold %1 %2 %3").arg(x).arg(y).arg(duration));
    } else {
        const QString name = clickName(m_pressPosition);
        if (name.isEmpty()) {
            addStep(QString("tap %1 %2").arg(x).arg(y));
        } else {
            addStep("click " + name);
        }
    }
    m_idle.start();
}

// A Popup, Dialog or Drawer is no item; its popup item has the popup as its parent object.
static QObject* itemOrPopup(QQuickItem* item)
{
    if (item->inherits("QQuickPopupItem") && item->parent()) {
        return item->parent();
    }
    return item;
}

// The id or else the objectName of the item in the QML of the app. Empty for the items inside Qt Quick Controls
// styles: their ids belong to Qt.
static QString appName(QQuickItem* item)
{
    QObject* object = itemOrPopup(item);
    QQmlContext* context = qmlContext(object);
    if (!context || context->baseUrl().toString().startsWith("qrc:/qt-project.org/")) {
        return QString();
    }
    QString name = context->nameForObject(object);
    if (name.isEmpty()) {
        name = object->objectName();
    }
    return name;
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
        const QString name = appName(item);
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
            addStep("key " + name);
        } else {
            const QString keys = QKeySequence(event->keyCombination()).toString();
            addStep("# not recorded: the key " + keys);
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
            addStep(QString("pinch %1 %2 %3")
                        .arg(qRound(m_pinchCenter.x()))
                        .arg(qRound(m_pinchCenter.y()))
                        .arg(QString::number(scale)));
        }
        m_idle.start();
    }
}

void StepRecorder::addStep(const QString& step)
{
    m_steps.insert(m_nextStep, step);
    m_results.insert(m_nextStep, QString());
    m_nextStep++;
    save();
    emit stepsChanged();
    emit playChanged();
}

bool StepRecorder::save()
{
    QFile file(m_stepsFile);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Truncate | QIODevice::Text)) {
        return false;
    }
    QTextStream out(&file);
    out << "# Recorded by coverage-quest --record. Add expect lines, then replay it with --steps (doc/steps.md).\n";
    for (const QString& step : std::as_const(m_steps)) {
        out << step << "\n";
    }
    return true;
}

QStringList StepRecorder::files() const
{
    return QDir(m_folder).entryList(QStringList { "*.steps" }, QDir::Files, QDir::Name);
}

void StepRecorder::openFile(const QString& name)
{
    QString fileName = name.trimmed();
    if (fileName.isEmpty()) {
        return;
    }
    if (!fileName.endsWith(".steps")) {
        fileName += ".steps";
    }
    writePending();
    m_stepsFile = QDir(m_folder).filePath(fileName);
    m_steps.clear();
    QFile file(m_stepsFile);
    if (file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        QTextStream in(&file);
        while (!in.atEnd()) {
            const QString line = in.readLine();
            // The first line that save() writes
            if (!line.startsWith("# Recorded by coverage-quest")) {
                m_steps.append(line);
            }
        }
    } else if (m_appWindow) {
        m_steps.append(QString("size %1 %2").arg(m_appWindow->width()).arg(m_appWindow->height()));
        save();
        emit filesChanged();
    }
    // A new file starts at the size the app has now; the steps of a file that is there are still to run.
    m_nextStep = file.isOpen() ? 0 : m_steps.size();
    m_results = QStringList(m_steps.size(), QString());
    m_runTo = -1;
    emit fileChanged();
    emit stepsChanged();
    emit playChanged();
}

void StepRecorder::add(const QString& step)
{
    writePending();
    addStep(step);
    m_idle.start();
}

void StepRecorder::setStep(int index, const QString& step)
{
    if (index >= 0 && index < m_steps.size()) {
        m_steps[index] = step;
        m_results[index].clear();
        save();
        emit stepsChanged();
        emit playChanged();
    }
}

void StepRecorder::insertStep(int index, const QString& step)
{
    writePending();
    const int at = qBound(0, index, int(m_steps.size()));
    m_steps.insert(at, step);
    m_results.insert(at, QString());
    if (at < m_nextStep) {
        m_nextStep++;
    }
    save();
    emit stepsChanged();
    emit playChanged();
}

void StepRecorder::removeStep(int index)
{
    if (index >= 0 && index < m_steps.size()) {
        m_steps.removeAt(index);
        m_results.removeAt(index);
        if (index < m_nextStep) {
            m_nextStep--;
        }
        save();
        emit stepsChanged();
        emit playChanged();
    }
}

void StepRecorder::moveStep(int from, int to)
{
    if (from >= 0 && from < m_steps.size() && to >= 0 && to < m_steps.size()) {
        m_steps.move(from, to);
        m_results.move(from, to);
        if (from < m_nextStep && to >= m_nextStep) {
            m_nextStep--;
        } else if (from >= m_nextStep && to < m_nextStep) {
            m_nextStep++;
        }
        save();
        emit stepsChanged();
        emit playChanged();
    }
}

// shot 01, shot 02 and so on, by the shots in the steps so far
void StepRecorder::addShot()
{
    int count = 0;
    for (const QString& step : std::as_const(m_steps)) {
        if (step.startsWith("shot ")) {
            count++;
        }
    }
    add(QString("shot %1").arg(count + 1, 2, 10, QLatin1Char('0')));
}

void StepRecorder::startPick(const QString& command)
{
    m_picking = command;
    m_choices.clear();
    emit pickingChanged();
    emit choicesChanged();
}

void StepRecorder::cancelPick()
{
    m_picking.clear();
    m_choices.clear();
    emit pickingChanged();
    emit choicesChanged();
}

void StepRecorder::choose(int index)
{
    if (index >= 0 && index < m_choices.size()) {
        add(m_choices.at(index));
    }
    cancelPick();
}

void StepRecorder::setNextStep(int index)
{
    if (!m_playing && index >= 0 && index <= m_steps.size()) {
        m_nextStep = index;
        emit playChanged();
    }
}

void StepRecorder::runNext()
{
    if (m_playing || m_nextStep >= m_steps.size() || !m_appWindow) {
        return;
    }
    writePending();
    if (!m_player) {
        m_player = new TestSteps(m_appWindow, this);
        connect(m_player, &TestSteps::lineDone, this, &StepRecorder::stepDone);
    }
    m_playing = true;
    m_results[m_nextStep] = "running";
    emit playChanged();
    m_player->runLine(m_steps.at(m_nextStep), m_stepsFile);
}

void StepRecorder::runTo(int index)
{
    m_runTo = index;
    runNext();
}

void StepRecorder::stop()
{
    m_runTo = -1;
}

// A failed step stays the next one, to fix it and run it again.
void StepRecorder::stepDone(bool ok, const QString& message)
{
    m_playing = false;
    if (m_nextStep < m_results.size()) {
        m_results[m_nextStep] = ok ? "ok" : message;
    }
    if (ok) {
        m_nextStep++;
    }
    if (!ok || m_nextStep > m_runTo || m_nextStep >= m_steps.size()) {
        m_runTo = -1;
    }
    emit playChanged();
    if (m_runTo >= 0) {
        QTimer::singleShot(0, this, &StepRecorder::runNext);
    }
}

// All visible items at the position, the top and inner ones first.
static void itemsAt(QQuickItem* parent, const QPointF& scenePosition, QList<QQuickItem*>* items)
{
    const QList<QQuickItem*> children = parent->childItems();
    for (int i = children.size() - 1; i >= 0; i--) {
        QQuickItem* child = children.at(i);
        if (!child->isVisible()) {
            continue;
        }
        // A child can stick out of its parent.
        itemsAt(child, scenePosition, items);
        if (child->contains(child->mapFromScene(scenePosition))) {
            items->append(child);
        }
    }
}

// The named items at the position become the choices: for each, the conditions that hold now.
void StepRecorder::pick(QQuickWindow* window, const QPointF& position)
{
    const QString command = m_picking;
    m_picking.clear();
    m_choices.clear();
    QList<QQuickItem*> items;
    itemsAt(window->contentItem(), position, &items);
    QStringList names;
    for (QQuickItem* item : std::as_const(items)) {
        const QString name = appName(item);
        if (name.isEmpty() || names.contains(name) || TestSteps::findVisibleItem(window->contentItem(), name) != item) {
            continue;
        }
        names.append(name);
        for (const QString& condition : conditions(itemOrPopup(item), name)) {
            m_choices.append(command + " " + condition);
        }
    }
    if (m_choices.isEmpty()) {
        // An item with no name: the window is ready at least.
        m_choices.append(command + " __window.visible");
    }
    emit pickingChanged();
    emit choicesChanged();
}

// A value as a JavaScript literal; empty when it has no simple one.
static QString literal(const QVariant& value)
{
    const QMetaType type = value.metaType();
    if (type.flags() & QMetaType::IsEnumeration) {
        return QString::number(value.toInt());
    }
    switch (type.id()) {
    case QMetaType::Bool:
        return value.toBool() ? "true" : "false";
    case QMetaType::Int:
    case QMetaType::UInt:
    case QMetaType::LongLong:
    case QMetaType::ULongLong:
    case QMetaType::Double:
    case QMetaType::Float:
        return QString::number(value.toDouble());
    case QMetaType::QString: {
        QString text = value.toString();
        text.replace("\\", "\\\\").replace("\"", "\\\"");
        return text.contains(QLatin1Char('\n')) ? QString() : "\"" + text + "\"";
    }
    default:
        return QString();
    }
}

// Conditions that hold now. First the usual ones for a page or view that is ready, then the properties that the
// item has beyond those of every item, with their values.
QStringList StepRecorder::conditions(QObject* object, const QString& name)
{
    const QString item = QString("__steps.item(\"%1\")").arg(name);
    QStringList result;
    if (object->inherits("QQuickLoader") && object->property("status").toInt() == 1) {
        result.append(item + ".status === Loader.Ready");
    }
    if (object->inherits("QQuickImageBase") && object->property("status").toInt() == 1) {
        result.append(item + ".status === Image.Ready");
    }
    if (object->inherits("QQuickStackView") && !object->property("busy").toBool()) {
        result.append("!" + item + ".busy");
    }
    result.append(item + ".visible");
    const QMetaObject* meta = object->metaObject();
    const int first = object->inherits("QQuickItem") ? QQuickItem::staticMetaObject.propertyCount() : 1;
    for (int i = first; i < meta->propertyCount(); i++) {
        const QMetaProperty property = meta->property(i);
        const QString value = literal(property.read(object));
        if (property.isReadable() && !value.isEmpty() && !QString(property.name()).startsWith("__")) {
            result.append(item + "." + property.name() + " === " + value);
        }
    }
    return result;
}

void StepRecorder::writePending()
{
    m_pendingTimer.stop();
    if (!m_typed.isEmpty()) {
        addStep("type " + m_typed);
        m_typed.clear();
    }
    if (m_wheelDelta != 0) {
        addStep(QString("wheel %1 %2 %3%4")
                    .arg(qRound(m_wheelPosition.x()))
                    .arg(qRound(m_wheelPosition.y()))
                    .arg(m_wheelDelta)
                    .arg(m_wheelCtrl ? " ctrl" : ""));
        m_wheelDelta = 0;
    }
}
