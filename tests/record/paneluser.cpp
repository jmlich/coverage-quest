// SPDX-License-Identifier: LGPL-2.1-or-later
// Uses the window of the recorder on the QML file given as argument, as a person would, with QTest events: a click
// in the app, a wait for a picked item, a shot, a typed step, then insert, edit, move and remove, a replay with a
// failed step that is fixed, a second steps file, and a click while paused. Saves the recorder window to panel.png
// in the current folder, where the steps files are.
#include <QFile>
#include <QGuiApplication>
#include <QQmlApplicationEngine>
#include <QQuickItem>
#include <QQuickWindow>
#include <QTest>

static QQuickItem* findItem(QQuickItem* parent, const QString& name)
{
    const QList<QQuickItem*> children = parent->childItems();
    for (QQuickItem* child : children) {
        if (child->objectName() == name && child->isVisible()) {
            return child;
        }
        QQuickItem* found = findItem(child, name);
        if (found) {
            return found;
        }
    }
    return nullptr;
}

// The item with this objectName once the window has it; null after 30 s. Under Valgrind a list makes its rows late.
static QQuickItem* waitForItem(QQuickWindow* window, const QString& name)
{
    for (int i = 0; i < 600; i++) {
        QQuickItem* item = findItem(window->contentItem(), name);
        if (item) {
            return item;
        }
        QTest::qWait(50);
    }
    return nullptr;
}

// Clicks the middle of the item with this objectName; false when there is none.
static bool clickItem(QQuickWindow* window, const QString& name)
{
    QQuickItem* item = waitForItem(window, name);
    if (!item) {
        qCritical("no item %s; the window is in failure.png", qPrintable(name));
        window->grabWindow().save("failure.png");
        return false;
    }
    const QPointF middle = item->mapToScene(QPointF(item->width() / 2, item->height() / 2));
    QTest::mouseClick(window, Qt::LeftButton, Qt::NoModifier, middle.toPoint());
    QTest::qWait(100);
    return true;
}

// The offscreen platform does not activate a window on a click, as a window manager does.
static void typeText(QQuickWindow* window, const QString& text)
{
    window->requestActivate();
    QTest::qWait(50);
    for (const QChar character : text) {
        QTest::keyClick(window, character.toLatin1());
    }
    QTest::keyClick(window, Qt::Key_Return);
    QTest::qWait(100);
}

// True once the step is the next one: its number has the arrow; false after 30 s.
static bool waitForNextStep(QQuickWindow* panel, int index)
{
    for (int i = 0; i < 600; i++) {
        QQuickItem* number = findItem(panel->contentItem(), QString("number %1").arg(index));
        if (number && number->property("text").toString().startsWith(QChar(0x25b8))) {
            return true;
        }
        QTest::qWait(50);
    }
    qCritical("step %d does not become the next one", index + 1);
    return false;
}

// The index of the step in the list of the window, or -1
static int stepIndex(QQuickWindow* panel, const QString& step)
{
    QQuickItem* stepList = findItem(panel->contentItem(), "stepList");
    return stepList ? stepList->property("model").toStringList().indexOf(step) : -1;
}

// The result of the step in the replay once it ran: "ok" or the failure; empty after 60 s, for slow runs as under
// Valgrind.
static QString waitForResult(QQuickWindow* panel, int index)
{
    for (int i = 0; i < 1200; i++) {
        QQuickItem* item = findItem(panel->contentItem(), QString("result %1").arg(index));
        const QString result = item ? item->property("result").toString() : QString();
        if (!result.isEmpty() && result != "running") {
            return result;
        }
        QTest::qWait(50);
    }
    return QString();
}

int main(int argc, char* argv[])
{
    QGuiApplication app(argc, argv);
    if (argc < 2) {
        qCritical("usage: paneluser FILE.qml");
        return 2;
    }
    QQmlApplicationEngine engine;
    engine.load(QUrl::fromLocalFile(QString::fromLocal8Bit(argv[1])));
    if (engine.rootObjects().isEmpty()) {
        return 2;
    }
    QQuickWindow* window = qobject_cast<QQuickWindow*>(engine.rootObjects().first());
    if (!window || !QTest::qWaitForWindowExposed(window)) {
        return 1;
    }
    QQuickWindow* panel = nullptr;
    for (QWindow* topLevel : QGuiApplication::topLevelWindows()) {
        if (topLevel->objectName() == "coverage-quest recorder") {
            panel = qobject_cast<QQuickWindow*>(topLevel);
        }
    }
    if (!panel || !QTest::qWaitForWindowExposed(panel)) {
        qCritical("no recorder window");
        return 1;
    }

    // recorded: click addButton. In a slow run, as under Valgrind, a wait comes before it; removed, so that the
    // steps have the same numbers in every run.
    QTest::mouseClick(window, Qt::LeftButton, Qt::NoModifier, QPoint(60, 30));
    QTest::qWait(100);
    const int wait = stepIndex(panel, "wait 1000");
    if (wait >= 0 && !clickItem(panel, QString("remove %1").arg(wait))) {
        return 1;
    }

    // picked, not clicked: the choices for addButton; choose its text
    if (!clickItem(panel, "waitForButton")) {
        return 1;
    }
    QTest::mouseClick(window, Qt::LeftButton, Qt::NoModifier, QPoint(60, 30));
    QTest::qWait(100);
    QQuickItem* choiceList = findItem(panel->contentItem(), "choiceList");
    const QStringList choices = choiceList ? choiceList->property("model").toStringList() : QStringList();
    const int choice = choices.indexOf("waitfor __steps.item(\"addButton\").text === \"Add\"");
    if (choice < 0) {
        qCritical("no choice for the text in: %s", qPrintable(choices.join(" | ")));
        return 1;
    }
    QMetaObject::invokeMethod(choiceList, "positionViewAtIndex", Q_ARG(int, choice), Q_ARG(int, 1));
    QTest::qWait(100);
    if (!clickItem(panel, QString("choice %1").arg(choice)) || !clickItem(panel, "shotButton")) {
        return 1;
    }

    // a step typed by hand
    if (!clickItem(panel, "newStep")) {
        return 1;
    }
    typeText(panel, "js root.count = 5");

    // size, click, waitfor, shot, js: insert after size and edit it, move click up, remove shot
    if (!clickItem(panel, "insert 0") || !clickItem(panel, "step 1")) {
        return 1;
    }
    typeText(panel, "wait 10");
    if (!clickItem(panel, "up 2") || !clickItem(panel, "remove 4")) {
        return 1;
    }

    // replay from step 2 to the end
    if (!clickItem(panel, "number 1") || !waitForNextStep(panel, 1) || !clickItem(panel, "runAllButton")) {
        return 1;
    }
    for (int index = 1; index <= 4; index++) {
        const QString result = waitForResult(panel, index);
        if (result != "ok") {
            qCritical("replay: step %d gave %s", index + 1, qPrintable(result));
            return 1;
        }
    }
    // a step that fails stays the next one; fixed in its field, it passes
    if (!clickItem(panel, "newStep")) {
        return 1;
    }
    typeText(panel, "expect root.count === 6");
    if (!clickItem(panel, "number 5") || !waitForNextStep(panel, 5) || !clickItem(panel, "stepButton")) {
        return 1;
    }
    const QString failure = waitForResult(panel, 5);
    if (!failure.contains("root.count === 6 is false") || !findItem(panel->contentItem(), "failure")) {
        qCritical("replay: the failing step gave %s", qPrintable(failure));
        return 1;
    }
    panel->grabWindow().save("panel-failed.png");
    if (!clickItem(panel, "step 5")) {
        return 1;
    }
    panel->requestActivate();
    QTest::qWait(50);
    QTest::keyClick(panel, Qt::Key_A, Qt::ControlModifier);
    typeText(panel, "expect root.count === 5");
    if (!clickItem(panel, "stepButton") || waitForResult(panel, 5) != "ok") {
        qCritical("replay: the fixed step failed");
        return 1;
    }

    // a second scenario in a new file of the same folder, then back to the first one
    if (!clickItem(panel, "newFileName")) {
        return 1;
    }
    typeText(panel, "second");
    if (!clickItem(panel, "newStep")) {
        return 1;
    }
    typeText(panel, "js root.count = 7");
    QFile second("second.steps");
    const QString secondText = second.open(QIODevice::ReadOnly) ? QString::fromUtf8(second.readAll()) : QString();
    if (!secondText.endsWith("size 400 420\njs root.count = 7\n")) {
        qCritical("second.steps is wrong: %s", qPrintable(secondText));
        return 1;
    }
    if (!clickItem(panel, "file recorded.steps")) {
        return 1;
    }

    // paused: not recorded
    if (!clickItem(panel, "pauseButton")) {
        return 1;
    }
    QTest::mouseClick(window, Qt::LeftButton, Qt::NoModifier, QPoint(60, 30));
    QTest::qWait(100);

    panel->grabWindow().save("panel.png");
    return 0;
}
