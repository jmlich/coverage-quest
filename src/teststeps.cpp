// SPDX-License-Identifier: LGPL-2.1-or-later
// Copyright (C) 2026 Jozef Mlich <jmlich83@gmail.com>

#include "teststeps.h"

#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QGuiApplication>
#include <QImage>
#include <QJSEngine>
#include <QJSValue>
#include <QKeyEvent>
#include <QMouseEvent>
#include <QProcess>
#include <QQmlContext>
#include <QQmlEngine>
#include <QQmlExpression>
#include <QQuickItem>
#include <QQuickWindow>
#include <QRegularExpression>
#include <QStyleHints>
#include <QTimer>
#include <QTouchEvent>
#include <QWheelEvent>
#include <QXmlStreamWriter>
#include <QtQml/private/qqmlcontextdata_p.h>
#include <qpa/qwindowsysteminterface.h>

static const int pollInterval = 50;
static const int defaultTimeout = 5000;
static const int defaultHoldTime = 1500;
static const int dragSteps = 10;
static const int commandTimeout = 60000;
static const int commandErrorLines = 3;

// Writes the output of the steps to stdout and keeps a copy for the JUnit file.
class LogDevice : public QIODevice {
public:
    LogDevice(QByteArray* copy, QObject* parent)
        : QIODevice(parent)
        , m_copy(copy)
    {
        open(QIODevice::WriteOnly);
    }

protected:
    qint64 readData(char*, qint64) override { return -1; }
    qint64 writeData(const char* data, qint64 size) override
    {
        m_copy->append(data, size);
        fwrite(data, 1, size, stdout);
        fflush(stdout);
        return size;
    }

private:
    QByteArray* m_copy;
};

TestSteps::TestSteps(QQuickWindow* window, const QString& stepsFile, const QString& outputDir,
    const QString& shotCommand)
    // Not a child of the window: a splash window may be deleted before the steps end.
    : QObject(QCoreApplication::instance())
    , m_window(window)
    , m_stepsFile(stepsFile)
    , m_outputDir(outputDir.isEmpty() ? QDir::currentPath() : outputDir)
    , m_shotCommand(shotCommand)
    , m_out(new LogDevice(&m_log, this))
    , m_junitFile(qEnvironmentVariable("COVERAGE_QUEST_JUNIT"))
    , m_startTime(QDateTime::currentDateTime())
{
    m_runTimer.start();
    // The window may be still empty here: QML fills it before the event loop runs. QCoreApplication::exit() also
    // works only in a running event loop.
    QTimer::singleShot(0, this, &TestSteps::start);
    QCoreApplication::instance()->installEventFilter(this);
    // QCoreApplication::exit() ends the event loop with no Quit event, so its exit code cannot be changed.
    connect(QCoreApplication::instance(), &QCoreApplication::aboutToQuit, this, [this]() {
        if (!m_finished) {
            quitBeforeEnd();
        }
    });
}

// The app quits by itself (Qt.quit(), the last window closed): before the last step is done, the steps fail.
bool TestSteps::eventFilter(QObject* watched, QEvent* event)
{
    if (event->type() != QEvent::Quit || watched != QCoreApplication::instance() || m_finished) {
        return false;
    }
    if (m_lastStepDone) {
        pass();
    } else {
        quitBeforeEnd();
        QCoreApplication::exit(1);
    }
    return true;
}

TestSteps::TestSteps(QQuickWindow* window, QObject* parent)
    : QObject(parent)
    , m_window(window)
    , m_outputDir(QDir::currentPath())
    , m_out(new LogDevice(&m_log, this))
    , m_interactive(true)
{
}

void TestSteps::runLine(const QString& line, const QString& stepsFile)
{
    m_stepsFile = stepsFile;
    m_outputDir = QFileInfo(stepsFile).absolutePath();
    m_lines = QStringList { line };
    m_index = 0;
    if (!m_rootObject && (!m_window || !useWindow(m_window))) {
        fail("no QML root object in the window");
        return;
    }
    runNextStep();
}

void TestSteps::quitBeforeEnd()
{
    m_finished = true;
    m_out << "test steps: FAILED: the app quit before the last step" << Qt::endl;
    writeJUnit(currentStep() + "the app quit before the last step");
}

void TestSteps::start()
{
    QFile file(m_stepsFile);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        fail("cannot open " + m_stepsFile);
        return;
    }
    m_lines = QString::fromUtf8(file.readAll()).split(QLatin1Char('\n'));

    if (!m_window || !useWindow(m_window)) {
        fail("no QML root object in the window");
        return;
    }
    QDir().mkpath(m_outputDir);
    m_out << "test steps: " << m_stepsFile << ", screenshots in " << m_outputDir << Qt::endl;
    runNextStep();
}

// Makes window the window of the steps. Returns false when it has no QML root object.
bool TestSteps::useWindow(QQuickWindow* window)
{
    QObject* rootObject = findRootObject(window);
    if (!rootObject) {
        return false;
    }
    m_window = window;
    m_rootObject = rootObject;
    // A context of our own, so that __steps and __window do not change the contexts of the app. It gets the imports
    // of the QML file, so that type names such as ListView.Beginning are known.
    delete m_context;
    QQmlContext* rootContext = qmlContext(rootObject);
    m_context = new QQmlContext(rootContext, this);
    QQmlContextData::get(m_context)->setImports(QQmlContextData::get(rootContext)->imports());
    m_context->setContextProperty("__steps", this);
    m_context->setContextProperty("__window", window);

    // Without a window manager, as in xvfb-run, no window is active, so no item gets the key events of type and key.
    window->requestActivate();
    return true;
}

// When the window of the steps is hidden or deleted, as a splash screen is, the steps go on in a visible Qt Quick
// window. Returns false when there is no window for the steps.
bool TestSteps::followVisibleWindow()
{
    if (m_window && m_rootObject && m_window->isVisible()) {
        return true;
    }
    const QWindowList windows = QGuiApplication::topLevelWindows();
    for (QWindow* window : windows) {
        QQuickWindow* quickWindow = qobject_cast<QQuickWindow*>(window);
        // The window of the recorder is not part of the app.
        if (window->objectName() == "coverage-quest recorder") {
            continue;
        }
        if (quickWindow && quickWindow->isVisible() && useWindow(quickWindow)) {
            m_out << "  the steps go on in another window" << Qt::endl;
            return true;
        }
    }
    return m_window && m_rootObject;
}

// The window itself when QML created it (a Window in QQmlApplicationEngine), else the first QML item in the window
// (the root item of a QQuickView).
QObject* TestSteps::findRootObject(QQuickWindow* window)
{
    if (qmlContext(window)) {
        return window;
    }
    const QList<QQuickItem*> children = window->contentItem()->childItems();
    for (QQuickItem* child : children) {
        if (qmlContext(child)) {
            return child;
        }
    }
    return nullptr;
}

QQuickItem* TestSteps::item(const QString& name)
{
    if (!m_window) {
        return nullptr;
    }
    return findVisibleItem(m_window->contentItem(), name);
}

void TestSteps::runNextStep()
{
    // The event loop runs the events it has before it ends.
    if (m_finished) {
        return;
    }
    while (m_index < m_lines.size()) {
        const QString line = m_lines.at(m_index).trimmed();
        m_index++;
        if (line.isEmpty() || line.startsWith(QLatin1Char('#'))) {
            continue;
        }
        m_out << "step " << m_index << ": " << line << Qt::endl;
        const QString command = line.section(QLatin1Char(' '), 0, 0);
        const QString argument = line.section(QLatin1Char(' '), 1).trimmed();
        runStep(command, argument);
        return;
    }
    pass();
}

bool TestSteps::hasNextStep() const
{
    for (int i = m_index; i < m_lines.size(); i++) {
        const QString line = m_lines.at(i).trimmed();
        if (!line.isEmpty() && !line.startsWith(QLatin1Char('#'))) {
            return true;
        }
    }
    return false;
}

void TestSteps::runStep(const QString& command, const QString& argument)
{
    QVariant value;
    QString error;
    m_stepTimer.start();
    m_lastError.clear();
    // waitfor and click wait also for a window
    if (command != "waitfor" && command != "click" && !followVisibleWindow()) {
        fail("no visible window");
        return;
    }

    if (command == "size") {
        QList<int> numbers;
        if (readNumbers(argument, 2, &numbers)) {
            m_window->resize(numbers.at(0), numbers.at(1));
            stepDone();
        } else {
            fail("size needs WIDTH HEIGHT");
        }
    } else if (command == "wait") {
        QList<int> numbers;
        if (readNumbers(argument, 1, &numbers)) {
            QTimer::singleShot(numbers.at(0), this, &TestSteps::stepDone);
        } else {
            fail("wait needs MS");
        }
    } else if (command == "waitfor" || command == "click") {
        poll(command, argument);
    } else if (command == "expect") {
        if (!evaluate(argument, &value, &error)) {
            fail(error);
        } else if (!isTrue(value)) {
            fail("expected true: " + argument + " is " + valueText(value));
        } else {
            stepDone();
        }
    } else if (command == "js") {
        if (evaluate(argument, &value, &error)) {
            stepDone();
        } else {
            fail(error);
        }
    } else if (command == "tap") {
        bool xOk = false;
        bool yOk = false;
        const int x = argument.section(QLatin1Char(' '), 0, 0).toInt(&xOk);
        const int y = argument.section(QLatin1Char(' '), 1).trimmed().toInt(&yOk);
        if (xOk && yOk) {
            click(QPointF(x, y));
            stepDone();
        } else {
            fail("tap needs X Y");
        }
    } else if (command == "hold") {
        QList<int> numbers;
        if (!readNumbers(argument, 2, &numbers) && !readNumbers(argument, 3, &numbers)) {
            fail("hold needs X Y [MS]");
            return;
        }
        const QPointF position(numbers.at(0), numbers.at(1));
        const int duration = numbers.size() > 2 ? numbers.at(2) : defaultHoldTime;
        m_timestamp += 1000;
        sendMouse(QEvent::MouseButtonPress, position, Qt::LeftButton);
        QTimer::singleShot(duration, this, [this, position, duration]() {
            m_timestamp += duration;
            sendMouse(QEvent::MouseButtonRelease, position, Qt::NoButton);
            stepDone();
        });
    } else if (command == "drag") {
        QList<int> numbers;
        if (!readNumbers(argument, 4, &numbers)) {
            fail("drag needs X1 Y1 X2 Y2");
            return;
        }
        const QPointF from(numbers.at(0), numbers.at(1));
        const QPointF to(numbers.at(2), numbers.at(3));
        m_timestamp += 1000;
        sendMouse(QEvent::MouseButtonPress, from, Qt::LeftButton);
        for (int i = 1; i <= dragSteps; i++) {
            m_timestamp += 50;
            sendMouse(QEvent::MouseMove, from + (to - from) * i / dragSteps, Qt::LeftButton);
        }
        m_timestamp += 50;
        sendMouse(QEvent::MouseButtonRelease, to, Qt::NoButton);
        stepDone();
    } else if (command == "wheel") {
        QStringList words = argument.split(QLatin1Char(' '), Qt::SkipEmptyParts);
        const bool ctrl = !words.isEmpty() && words.last() == "ctrl";
        if (ctrl) {
            words.removeLast();
        }
        QList<int> numbers;
        if (readNumbers(words.join(QLatin1Char(' ')), 3, &numbers)) {
            wheel(QPointF(numbers.at(0), numbers.at(1)), numbers.at(2), ctrl ? Qt::ControlModifier : Qt::NoModifier);
            stepDone();
        } else {
            fail("wheel needs X Y DELTA [ctrl]");
        }
    } else if (command == "pinch") {
        const QStringList words = argument.split(QLatin1Char(' '), Qt::SkipEmptyParts);
        QList<int> numbers;
        bool scaleOk = false;
        const double scale = words.size() == 3 ? words.at(2).toDouble(&scaleOk) : 0;
        if (words.size() == 3 && readNumbers(words.mid(0, 2).join(QLatin1Char(' ')), 2, &numbers) && scaleOk
            && scale > 0) {
            pinch(QPointF(numbers.at(0), numbers.at(1)), scale, 0);
        } else {
            fail("pinch needs X Y SCALE, SCALE more than 0");
        }
    } else if (command == "type") {
        // Code points, not UTF-16 units: an emoji is one key press, not two halves.
        for (const char32_t character : argument.toUcs4()) {
            if (!sendKey(QChar::toUpper(character), QString::fromUcs4(&character, 1))) {
                return;
            }
        }
        stepDone();
    } else if (command == "key") {
        int key = 0;
        QString text;
        if (argument == "Return") {
            key = Qt::Key_Return;
            text = "\r";
        } else if (argument == "Backspace") {
            key = Qt::Key_Backspace;
            text = "\b";
        } else if (argument == "Escape") {
            key = Qt::Key_Escape;
            text = "\x1b";
        } else if (argument == "Left") {
            key = Qt::Key_Left;
        } else if (argument == "Right") {
            key = Qt::Key_Right;
        } else if (argument == "Up") {
            key = Qt::Key_Up;
        } else if (argument == "Down") {
            key = Qt::Key_Down;
        }
        if (key == 0) {
            fail("unknown key: " + argument);
        } else if (sendKey(key, text)) {
            stepDone();
        }
    } else if (command == "shot") {
        const QString path = m_outputDir + QLatin1Char('/') + argument + ".png";
        if (!m_shotCommand.isEmpty()) {
            // The grab shows only the window; a compositor screenshot shows also what it draws around the window.
            const int exitCode = QProcess::execute(m_shotCommand, QStringList { path });
            if (exitCode == 0) {
                m_out << "  " << m_shotCommand << " saved " << path << Qt::endl;
                stepDone();
            } else {
                fail(m_shotCommand + " failed with exit code " + QString::number(exitCode) + " for " + path);
            }
        } else if (m_window->grabWindow().save(path)) {
            m_out << "  saved " << path << Qt::endl;
            stepDone();
        } else {
            fail("cannot save " + path);
        }
    } else if (command == "run") {
        runCommand(argument);
    } else {
        fail("unknown step: " + command);
    }
}

void TestSteps::stepDone()
{
    m_lastStepDone = !hasNextStep();
    QTimer::singleShot(0, this, &TestSteps::runNextStep);
}

void TestSteps::pass()
{
    if (m_interactive) {
        emit lineDone(true, QString());
        return;
    }
    m_finished = true;
    m_out << "test steps: PASS" << Qt::endl;
    writeJUnit(QString());
    QCoreApplication::exit(0);
}

void TestSteps::fail(const QString& reason)
{
    if (m_interactive) {
        m_out << "  FAILED: " << reason << Qt::endl;
        emit lineDone(false, reason);
        return;
    }
    m_finished = true;
    m_out << "  FAILED: " << reason << Qt::endl;
    m_out << "test steps: FAIL" << Qt::endl;
    writeJUnit(currentStep() + reason);
    QCoreApplication::exit(1);
}

// "step 15: expect counter.value === 2: ", the step that runs or ran last, or nothing before the first step
QString TestSteps::currentStep() const
{
    if (m_index == 0) {
        return QString();
    }
    return "step " + QString::number(m_index) + ": " + m_lines.at(m_index - 1).trimmed() + ": ";
}

// Writes the result to the JUnit XML file of COVERAGE_QUEST_JUNIT: one test case named after the steps file. An
// empty failure means that the steps passed.
void TestSteps::writeJUnit(const QString& failure)
{
    if (m_junitFile.isEmpty()) {
        return;
    }
    QDir().mkpath(QFileInfo(m_junitFile).absolutePath());
    QFile file(m_junitFile);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
        m_out << "test steps: cannot write " << m_junitFile << Qt::endl;
        return;
    }
    const QString time = QString::number(m_runTimer.elapsed() / 1000.0, 'f', 3);
    const QString failures = failure.isEmpty() ? "0" : "1";

    QXmlStreamWriter xml(&file);
    xml.setAutoFormatting(true);
    xml.writeStartDocument();
    xml.writeStartElement("testsuite");
    xml.writeAttribute("name", "coverage-quest steps");
    xml.writeAttribute("tests", "1");
    xml.writeAttribute("failures", failures);
    xml.writeAttribute("errors", "0");
    xml.writeAttribute("skipped", "0");
    xml.writeAttribute("time", time);
    xml.writeAttribute("timestamp", m_startTime.toString(Qt::ISODate));

    xml.writeStartElement("testcase");
    xml.writeAttribute("name", QFileInfo(m_stepsFile).completeBaseName());
    xml.writeAttribute("classname", QCoreApplication::applicationName());
    xml.writeAttribute("file", m_stepsFile);
    xml.writeAttribute("time", time);
    if (!failure.isEmpty()) {
        xml.writeStartElement("failure");
        xml.writeAttribute("message", failure);
        xml.writeEndElement();
    }
    xml.writeTextElement("system-out", QString::fromUtf8(m_log));
    xml.writeEndElement();
    xml.writeEndElement();
    xml.writeEndDocument();
}

// Checks the condition of waitfor or click again every pollInterval until it holds or the timeout runs out.
void TestSteps::poll(const QString& command, const QString& argument)
{
    if (m_finished) {
        return;
    }
    // A number at the end is the timeout, unless an operator stands before it: "count === 1" has no timeout.
    QString expression = argument;
    int timeout = defaultTimeout;
    bool isNumber = false;
    const int lastNumber = argument.section(QLatin1Char(' '), -1).toInt(&isNumber);
    const QString beforeNumber = argument.section(QLatin1Char(' '), 0, -2).trimmed();
    if (command == "waitfor" && isNumber && !beforeNumber.isEmpty()
        && !QStringLiteral("=<>!+-*/%&|?:,(").contains(beforeNumber.back())) {
        timeout = lastNumber;
        expression = beforeNumber;
    }

    if (!followVisibleWindow()) {
        m_lastError = "no visible window";
    } else if (command == "click") {
        QQuickItem* item = findVisibleItem(m_window->contentItem(), argument);
        if (item) {
            click(item->mapToScene(QPointF(item->width() / 2, item->height() / 2)));
            stepDone();
            return;
        }
        m_lastError = "no visible item with the id or objectName " + argument;
    } else {
        QVariant value;
        QString error;
        if (evaluate(expression, &value, &error)) {
            if (isTrue(value)) {
                stepDone();
                return;
            }
            m_lastError = expression + " is " + valueText(value);
        } else {
            m_lastError = error;
        }
    }

    if (m_stepTimer.elapsed() > timeout) {
        fail("timeout after " + QString::number(timeout) + " ms: " + m_lastError);
        return;
    }
    QTimer::singleShot(pollInterval, this, [this, command, argument]() {
        poll(command, argument);
    });
}

bool TestSteps::evaluate(const QString& expression, QVariant* value, QString* error)
{
    QQmlExpression qmlExpression(m_context, m_rootObject, expression);
    *value = qmlExpression.evaluate();
    if (qmlExpression.hasError()) {
        *error = qmlExpression.error().toString();
        return false;
    }
    return true;
}

// The truth value of JavaScript, so that waitfor and expect accept numbers, strings and objects too.
bool TestSteps::isTrue(const QVariant& value)
{
    return qmlEngine(m_rootObject)->toScriptValue(value).toBool();
}

QString TestSteps::valueText(const QVariant& value)
{
    return qmlEngine(m_rootObject)->toScriptValue(value).toString();
}

// The objectName of the item, or its id in the QML file where the item is created. An id is found also inside
// another component, where the expressions of the steps cannot see it.
static bool hasName(QQuickItem* item, const QString& name)
{
    if (item->objectName() == name) {
        return true;
    }
    QQmlContext* context = qmlContext(item);
    if (context && context->nameForObject(item) == name) {
        return true;
    }
    // A Popup, Dialog or Drawer is no item: its popup item has the popup as its parent object.
    QObject* popup = item->parent();
    if (popup && item->inherits("QQuickPopupItem")) {
        QQmlContext* popupContext = qmlContext(popup);
        return popup->objectName() == name || (popupContext && popupContext->nameForObject(popup) == name);
    }
    return false;
}

// The center of the item, where click clicks, is in the window and not cut off by a clipping parent such as a
// ListView or a Flickable.
static bool isInView(QQuickItem* item)
{
    const QPointF center = item->mapToScene(QPointF(item->width() / 2, item->height() / 2));
    if (!QRectF(QPointF(0, 0), item->window()->size()).contains(center)) {
        return false;
    }
    for (QQuickItem* parent = item->parentItem(); parent; parent = parent->parentItem()) {
        if (parent->clip() && !parent->contains(parent->mapFromScene(center))) {
            return false;
        }
    }
    return true;
}

QQuickItem* TestSteps::findVisibleItem(QQuickItem* parent, const QString& name)
{
    // Every item with no id and no objectName has the empty name.
    if (name.isEmpty()) {
        return nullptr;
    }
    const QList<QQuickItem*> children = parent->childItems();
    for (QQuickItem* child : children) {
        if (!child->isVisible()) {
            continue;
        }
        if (hasName(child, name) && child->width() > 0 && child->height() > 0 && isInView(child)) {
            return child;
        }
        QQuickItem* found = findVisibleItem(child, name);
        if (found) {
            return found;
        }
    }
    return nullptr;
}

// A press and a release at position, like QTest::mouseClick(). Each click gets a timestamp one second after the
// previous one, so that two clicks in a row are not taken as a double click.
void TestSteps::click(const QPointF& position)
{
    m_timestamp += 1000;
    sendMouse(QEvent::MouseButtonPress, position, Qt::LeftButton);
    m_timestamp += 50;
    sendMouse(QEvent::MouseButtonRelease, position, Qt::NoButton);
}

// Reads exactly count whole numbers separated by spaces.
bool TestSteps::readNumbers(const QString& argument, int count, QList<int>* numbers)
{
    const QStringList words = argument.split(QLatin1Char(' '), Qt::SkipEmptyParts);
    numbers->clear();
    if (words.size() != count) {
        return false;
    }
    for (const QString& word : words) {
        bool ok = false;
        numbers->append(word.toInt(&ok));
        if (!ok) {
            return false;
        }
    }
    return true;
}

// One mouse event of the left button at a window position, with the timestamp m_timestamp.
void TestSteps::sendMouse(QEvent::Type type, const QPointF& position, Qt::MouseButtons buttons)
{
    // The window may be deleted during hold.
    if (!m_window) {
        return;
    }
    const QPointF global = m_window->mapToGlobal(position);
    const Qt::MouseButton button = type == QEvent::MouseMove ? Qt::NoButton : Qt::LeftButton;
    QMouseEvent event(type, position, position, global, button, buttons, Qt::NoModifier);
    event.setTimestamp(m_timestamp);
    QCoreApplication::sendEvent(m_window, &event);
}

// Sends a key press and release to the window, which passes them to the item with active focus.
bool TestSteps::sendKey(int key, const QString& text)
{
    if (!m_window->activeFocusItem()) {
        fail("no item has active focus");
        return false;
    }
    QKeyEvent press(QEvent::KeyPress, key, Qt::NoModifier, text);
    QCoreApplication::sendEvent(m_window, &press);
    QKeyEvent release(QEvent::KeyRelease, key, Qt::NoModifier, text);
    QCoreApplication::sendEvent(m_window, &release);
    return true;
}

// Wheel events of at most one notch each, as a real wheel sends them.
void TestSteps::wheel(const QPointF& position, int delta, Qt::KeyboardModifiers modifiers)
{
    const QPointF global = m_window->mapToGlobal(position);
    int left = delta;
    while (left != 0) {
        const int notch = qBound(-120, left, 120);
        left -= notch;
        m_timestamp += 50;
        QWheelEvent event(position, global, QPoint(), QPoint(0, notch), Qt::NoButton, modifiers, Qt::NoScrollPhase,
            false);
        event.setTimestamp(m_timestamp);
        QCoreApplication::sendEvent(m_window, &event);
    }
}

// A touch screen for pinch; registered, as Qt Quick keeps the state of the touch points per device.
static const QPointingDevice* touchScreen()
{
    static QPointingDevice* device = nullptr;
    if (!device) {
        device = new QPointingDevice("coverage-quest touch screen", 7001, QInputDevice::DeviceType::TouchScreen,
            QPointingDevice::PointerType::Finger, QInputDevice::Capability::Position, 2, 0);
        QWindowSystemInterface::registerInputDevice(device);
    }
    return device;
}

// Two fingers on a horizontal line through center, through the window system as QTest does: Qt Quick needs the
// press positions that QGuiApplication adds. Event 0 presses them 40 pixels apart; event 1 moves them apart just past
// the drag threshold, where a pinch handler starts and measures its scale from; events 2 to dragSteps + 1 change that
// distance to scale times it; the last event releases them. One event every 30 ms: Qt Quick merges touch moves until
// the next frame, and a pinch handler needs several. The step is done after the release.
void TestSteps::pinch(const QPointF& center, double scale, int event)
{
    if (!m_window) {
        return;
    }
    const double pressDistance = 40;
    const double startDistance = pressDistance + 2 * (QGuiApplication::styleHints()->startDragDistance() + 2);
    const int lastEvent = dragSteps + 2;
    QEventPoint::State state = QEventPoint::State::Updated;
    double distance = startDistance * (1 + (scale - 1) * (event - 1) / dragSteps);
    if (event == 0) {
        state = QEventPoint::State::Pressed;
        distance = pressDistance;
    } else if (event == lastEvent) {
        state = QEventPoint::State::Released;
        distance = startDistance * scale;
    }
    QList<QWindowSystemInterface::TouchPoint> points;
    for (int id = 0; id < 2; id++) {
        const QPointF position = center + QPointF(id == 0 ? -distance / 2 : distance / 2, 0);
        QWindowSystemInterface::TouchPoint point;
        point.id = id;
        point.state = state;
        point.pressure = state == QEventPoint::State::Released ? 0 : 1;
        point.area = QRectF(m_window->mapToGlobal(position) - QPointF(2, 2), QSizeF(4, 4));
        points.append(point);
    }
    m_timestamp += 30;
    QWindowSystemInterface::handleTouchEvent<QWindowSystemInterface::SynchronousDelivery>(m_window, m_timestamp,
        touchScreen(), points);
    if (event == lastEvent) {
        stepDone();
        return;
    }
    QTimer::singleShot(30, this, [this, center, scale, event]() {
        pinch(center, scale, event + 1);
    });
}

// Runs command with bash in the folder of the steps file, so that "run ./prepare.sh" finds a script next to it. The
// event loop goes on, so the app keeps drawing. The step is done when the command exits with 0.
// The environment of the app without coverage-quest: else the library goes into bash and every program that the
// command starts, and a Qt program there would run the steps too.
static QProcessEnvironment commandEnvironment()
{
    QProcessEnvironment environment = QProcessEnvironment::systemEnvironment();
    for (const char* name : { "COVERAGE_QUEST_STEPS", "COVERAGE_QUEST_RECORD", "COVERAGE_QUEST_SHOTS",
             "COVERAGE_QUEST_SHOT_COMMAND", "COVERAGE_QUEST_JUNIT" }) {
        environment.remove(name);
    }
    QStringList preload;
    const QStringList libraries = environment.value("LD_PRELOAD").split(QRegularExpression("[: ]"), Qt::SkipEmptyParts);
    for (const QString& library : libraries) {
        if (QFileInfo(library).fileName() != "libcoverage-quest.so") {
            preload.append(library);
        }
    }
    if (preload.isEmpty()) {
        environment.remove("LD_PRELOAD");
    } else {
        environment.insert("LD_PRELOAD", preload.join(QLatin1Char(':')));
    }
    return environment;
}

void TestSteps::runCommand(const QString& command)
{
    if (command.isEmpty()) {
        fail("run needs COMMAND");
        return;
    }
    m_commandErrors.clear();
    QProcess* process = new QProcess(this);
    process->setWorkingDirectory(QFileInfo(m_stepsFile).absolutePath());
    process->setProcessEnvironment(commandEnvironment());
    connect(process, &QProcess::readyReadStandardOutput, this, [this, process]() {
        printCommandOutput(process, QProcess::StandardOutput, false);
    });
    connect(process, &QProcess::readyReadStandardError, this, [this, process]() {
        printCommandOutput(process, QProcess::StandardError, false);
    });
    connect(process, &QProcess::errorOccurred, this, [this, process](QProcess::ProcessError error) {
        // finished() does not come after a failed start.
        if (error == QProcess::FailedToStart && !m_finished) {
            fail("cannot start /bin/bash: " + process->errorString());
            process->deleteLater();
        }
    });
    connect(process, &QProcess::finished, this, [this, process](int exitCode, QProcess::ExitStatus status) {
        printCommandOutput(process, QProcess::StandardOutput, true);
        printCommandOutput(process, QProcess::StandardError, true);
        process->deleteLater();
        if (m_finished) {
            return;
        }
        QString errors = "no stderr";
        if (!m_commandErrors.isEmpty()) {
            const int first = qMax(0, m_commandErrors.size() - commandErrorLines);
            errors = "stderr ends with: " + m_commandErrors.mid(first).join(" | ");
        }
        if (status == QProcess::CrashExit) {
            fail("the command crashed; " + errors);
        } else if (exitCode != 0) {
            fail("the command ended with exit code " + QString::number(exitCode) + "; " + errors);
        } else {
            stepDone();
        }
    });
    // A timer of the process: it ends with the process.
    QTimer::singleShot(commandTimeout, process, [this, process]() {
        fail("timeout after " + QString::number(commandTimeout / 1000) + " s");
        process->kill();
        process->waitForFinished(1000);
    });
    process->start("/bin/bash", QStringList { "-c", command });
}

// Prints the complete lines of one output channel of the command, indented as the other step output; with all, also
// the last line without a newline. Keeps the stderr lines for the message of a failure.
void TestSteps::printCommandOutput(QProcess* process, QProcess::ProcessChannel channel, bool all)
{
    process->setReadChannel(channel);
    while (process->canReadLine() || (all && process->bytesAvailable() > 0)) {
        QString line = QString::fromLocal8Bit(process->readLine());
        if (line.endsWith(QLatin1Char('\n'))) {
            line.chop(1);
        }
        m_out << "  " << line << Qt::endl;
        if (channel == QProcess::StandardError) {
            m_commandErrors.append(line);
        }
    }
}
