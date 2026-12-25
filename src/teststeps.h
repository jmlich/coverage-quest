// SPDX-License-Identifier: LGPL-2.1-or-later
// Copyright (C) 2026 Jozef Mlich <jmlich83@gmail.com>

#ifndef TESTSTEPS_H
#define TESTSTEPS_H

#include <QDateTime>
#include <QElapsedTimer>
#include <QEvent>
#include <QList>
#include <QObject>
#include <QPointF>
#include <QPointer>
#include <QProcess>
#include <QStringList>
#include <QTextStream>
#include <QVariant>

class QQmlContext;
class QQuickItem;
class QQuickWindow;

// Scripted UI test of a QML app. The steps run one after another; then the app quits with 0, or with 1 at the first
// failed step. Screenshots go to outputDir (default: the current directory). See doc/steps.md.
// When the window is hidden or deleted (a splash screen), the steps go on in another visible Qt Quick window.
// When COVERAGE_QUEST_JUNIT names a file, the result is also written there as JUnit XML: one test case.
//
// One step per line; empty lines and lines starting with # are ignored. Expressions are QML expressions evaluated
// in the context of the root object: the window itself when QML created it, else the QML item in the window (a
// QQuickView). So the ids and properties of the main QML file are visible. __window is the window.
// __steps.item(NAME) gives the first visible item with this id or objectName, also inside other QML files, e.g.
// expect __steps.item("number").text === "123".
//   size WIDTH HEIGHT           resize the window
//   wait MS                     wait MS milliseconds
//   waitfor EXPR [TIMEOUT_MS]   wait until EXPR is true; fail after TIMEOUT_MS (default 5000). A number at the end
//                               is the timeout unless an operator stands before it: "count > 5" has none
//   expect EXPR                 fail when EXPR is false; prints the value
//   js EXPR                     evaluate EXPR, e.g. pageStack.push(Qt.resolvedUrl("pages/About.qml"))
//   click NAME                  wait until the item with this id or objectName is visible, then click its center
//   tap X Y                     click at window coordinates
//   hold X Y [MS]               press at window coordinates and release after MS (default 1500), for press and hold
//   drag X1 Y1 X2 Y2            press at X1 Y1, move to X2 Y2 in ten steps, release: a swipe or a slow scroll
//   wheel X Y DELTA [ctrl]      turn the mouse wheel at window coordinates; 120 is one notch, a positive DELTA turns
//                               it away from the user; ctrl holds Ctrl, as for zoom in many apps
//   pinch X Y SCALE             two fingers at X Y move apart (SCALE > 1, zoom in) or together (SCALE < 1); a pinch
//                               handler gets about SCALE
//   type TEXT                   send the key presses of TEXT to the focused item
//   key NAME                    send one key: Return, Backspace, Escape, Left, Right, Up or Down
//   shot NAME                   save the window to outputDir/NAME.png; with a shotCommand, run that program with
//                               the path instead, e.g. a compositor screenshot
//   run COMMAND                 run COMMAND with /bin/bash -c in the folder of the steps file; fail when it does not
//                               exit with 0 within 60 s. The app keeps running meanwhile
class TestSteps : public QObject {
    Q_OBJECT
public:
    TestSteps(QQuickWindow* window, const QString& stepsFile, const QString& outputDir, const QString& shotCommand);
    // Interactive, for the recorder window: runs one line at a time with runLine(), does not read a file, does not quit
    // the app, and gives each result by lineDone().
    TestSteps(QQuickWindow* window, QObject* parent);
    // Runs one step; a comment or an empty line is done at once. Commands of run steps start in the folder of
    // stepsFile.
    void runLine(const QString& line, const QString& stepsFile);

    Q_INVOKABLE QQuickItem* item(const QString& name);
    bool eventFilter(QObject* watched, QEvent* event) override;
    // The first visible item below parent with this id or objectName, as click finds it
    static QQuickItem* findVisibleItem(QQuickItem* parent, const QString& name);

signals:
    void lineDone(bool ok, const QString& message);

private:
    void start();
    bool useWindow(QQuickWindow* window);
    bool followVisibleWindow();
    QObject* findRootObject(QQuickWindow* window);
    void quitBeforeEnd();
    void runNextStep();
    bool hasNextStep() const;
    void runStep(const QString& command, const QString& argument);
    void stepDone();
    void pass();
    void fail(const QString& reason);
    QString currentStep() const;
    void writeJUnit(const QString& failure);
    void poll(const QString& command, const QString& argument);
    bool evaluate(const QString& expression, QVariant* value, QString* error);
    bool isTrue(const QVariant& value);
    QString valueText(const QVariant& value);
    void click(const QPointF& position);
    bool readNumbers(const QString& argument, int count, QList<int>* numbers);
    void sendMouse(QEvent::Type type, const QPointF& position, Qt::MouseButtons buttons);
    bool sendKey(int key, const QString& text);
    void wheel(const QPointF& position, int delta, Qt::KeyboardModifiers modifiers);
    void pinch(const QPointF& center, double scale, int event);
    void runCommand(const QString& command);
    void printCommandOutput(QProcess* process, QProcess::ProcessChannel channel, bool all);

    QPointer<QQuickWindow> m_window;
    QPointer<QObject> m_rootObject;
    QQmlContext* m_context = nullptr;
    QString m_stepsFile;
    QString m_outputDir;
    QString m_shotCommand;
    QStringList m_lines;
    int m_index = 0;
    QElapsedTimer m_stepTimer;
    QString m_lastError;
    ulong m_timestamp = 0;
    QTextStream m_out;
    // A copy of the output, for the JUnit file
    QByteArray m_log;
    QString m_junitFile;
    QDateTime m_startTime;
    QElapsedTimer m_runTimer;
    bool m_lastStepDone = false;
    // PASS or FAIL is printed
    bool m_finished = false;
    bool m_interactive = false;
    // The stderr lines of the command of run, for the message when it fails
    QStringList m_commandErrors;
};

#endif // TESTSTEPS_H
