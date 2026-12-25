// SPDX-License-Identifier: LGPL-2.1-or-later
// Plays a user on the QML file given as argument, with window-system events as from a real mouse and keyboard
// (QTest), then quits. The same actions as drive.steps, which sends its events to the window directly.
#include <QGuiApplication>
#include <QQmlApplicationEngine>
#include <QQuickWindow>
#include <QTest>

int main(int argc, char* argv[])
{
    QGuiApplication app(argc, argv);
    if (argc < 2) {
        qCritical("usage: userapp FILE.qml");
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

    QTest::mouseClick(window, Qt::LeftButton, Qt::NoModifier, QPoint(60, 30));
    QTest::mouseClick(window, Qt::LeftButton, Qt::NoModifier, QPoint(60, 30));
    QTest::mouseClick(window, Qt::LeftButton, Qt::NoModifier, QPoint(150, 30));
    QTest::qWait(1200);
    QTest::mouseClick(window, Qt::LeftButton, Qt::NoModifier, QPoint(95, 80));
    QTest::mouseClick(window, Qt::LeftButton, Qt::NoModifier, QPoint(35, 80));
    QTest::mouseClick(window, Qt::LeftButton, Qt::NoModifier, QPoint(140, 80));
    QTest::mouseClick(window, Qt::LeftButton, Qt::NoModifier, QPoint(110, 130));
    // keyClicks() is for widgets only
    for (const char letter : { 'A', 'l', 'i', 'c', 'e' }) {
        QTest::keyClick(window, letter);
    }
    QTest::keyClick(window, Qt::Key_Backspace);
    QTest::keyClick(window, 'e');
    QTest::keyClick(window, Qt::Key_Return);

    QTest::mousePress(window, Qt::LeftButton, Qt::NoModifier, QPoint(260, 130));
    QTest::qWait(1000);
    QTest::mouseRelease(window, Qt::LeftButton, Qt::NoModifier, QPoint(260, 130));

    QTest::mousePress(window, Qt::LeftButton, Qt::NoModifier, QPoint(200, 280));
    for (int i = 1; i <= 10; i++) {
        QTest::qWait(20);
        QTest::mouseMove(window, QPoint(200, 280 - 11 * i));
    }
    QTest::mouseRelease(window, Qt::LeftButton, Qt::NoModifier, QPoint(200, 170));
    return 0;
}
