// SPDX-License-Identifier: LGPL-2.1-or-later
// Copyright (C) 2026 Jozef Mlich <jmlich83@gmail.com>

#ifndef STEPRECORDER_H
#define STEPRECORDER_H

#include <QElapsedTimer>
#include <QObject>
#include <QPointF>
#include <QPointer>
#include <QString>
#include <QStringList>
#include <QTimer>

class QKeyEvent;
class TestSteps;
class QTouchEvent;
class QWheelEvent;
class QQuickItem;
class QQuickWindow;

// Writes what the user does in the Qt Quick windows of the app as a steps file (doc/steps.md), which TestSteps
// replays. Created when the first window is shown. It shows its own window, RecorderPanel.qml, with the steps to edit
// and buttons for the steps that a click cannot record: wait for and expect a condition of an item, a screenshot.
// The file is written again after every change. stepsFile is a steps file, new or to continue, or a folder: the
// window lists the steps files of the folder, and the steps go to the one that the user opens there.
//   a click on an item with an id or objectName   click NAME
//   any other click                               tap X Y
//   a long press                                  hold X Y MS
//   a press, a move and a release                 drag X1 Y1 X2 Y2
//   text                                          type TEXT
//   Return, Backspace, Escape and the arrow keys  key NAME
//   turns of the mouse wheel at one place         wheel X Y DELTA [ctrl]
//   two fingers that move apart or together       pinch X Y SCALE
//   a pause of more than one second               wait 1000
class StepRecorder : public QObject {
    Q_OBJECT
    Q_PROPERTY(QStringList steps READ steps NOTIFY stepsChanged)
    Q_PROPERTY(QString file READ file NOTIFY fileChanged)
    // The steps files in the folder of file, by name
    Q_PROPERTY(QStringList files READ files NOTIFY filesChanged)
    Q_PROPERTY(bool paused MEMBER m_paused NOTIFY pausedChanged)
    // waitfor or expect while the user picks an item in the app, else empty
    Q_PROPERTY(QString picking READ picking NOTIFY pickingChanged)
    // The steps that the panel offers for the picked item
    Q_PROPERTY(QStringList choices READ choices NOTIFY choicesChanged)
    // The replay: the index of the next step, the result of each step ("ok", the failure, or empty when not run),
    // and whether a step runs now. New steps go in before the next step: they happened there.
    Q_PROPERTY(int nextStep READ nextStep NOTIFY playChanged)
    Q_PROPERTY(QStringList results READ results NOTIFY playChanged)
    Q_PROPERTY(bool playing READ playing NOTIFY playChanged)
public:
    StepRecorder(QQuickWindow* window, const QString& stepsFile);
    ~StepRecorder() override;
    // The translation of the window for the language of the user. Installed when the app starts: a translator
    // installed later makes the app evaluate its qsTr() bindings again, which changes its coverage.
    static void installTranslator();

    bool eventFilter(QObject* watched, QEvent* event) override;

    QStringList steps() const { return m_steps; }
    QString file() const { return m_stepsFile; }
    QStringList files() const;
    QString picking() const { return m_picking; }
    QStringList choices() const { return m_choices; }
    int nextStep() const { return m_nextStep; }
    QStringList results() const { return m_results; }
    bool playing() const { return m_playing; }

    // The panel changes the steps by their index.
    // A file in the folder by its name; a missing one is made, with the size of the app window.
    Q_INVOKABLE void openFile(const QString& name);
    Q_INVOKABLE void add(const QString& step);
    Q_INVOKABLE void setStep(int index, const QString& step);
    Q_INVOKABLE void insertStep(int index, const QString& step);
    Q_INVOKABLE void removeStep(int index);
    Q_INVOKABLE void moveStep(int from, int to);
    Q_INVOKABLE void addShot();
    // The next press in the app picks an item instead of clicking it; then choices lists steps for it.
    Q_INVOKABLE void startPick(const QString& command);
    Q_INVOKABLE void cancelPick();
    Q_INVOKABLE void choose(int index);
    // Runs the next step; runs the steps up to index, stopping at a failure; stops after the step that runs now.
    Q_INVOKABLE void runNext();
    Q_INVOKABLE void runTo(int index);
    Q_INVOKABLE void stop();
    Q_INVOKABLE void setNextStep(int index);

signals:
    void stepsChanged();
    void fileChanged();
    void filesChanged();
    void pausedChanged();
    void pickingChanged();
    void choicesChanged();
    void playChanged();

private:
    void showPanel();
    void pick(QQuickWindow* window, const QPointF& position);
    QStringList conditions(QObject* object, const QString& name);
    void addStep(const QString& step);
    void stepDone(bool ok, const QString& message);
    bool save();
    void mousePress(QQuickWindow* window, const QPointF& position);
    void mouseRelease(const QPointF& position);
    void keyPress(QKeyEvent* event);
    void wheel(QWheelEvent* event);
    void touch(QTouchEvent* event);
    void writePause();
    QString clickName(const QPointF& position);
    void writePending();

    QString m_folder;
    QString m_stepsFile;
    QStringList m_steps;
    QPointer<QQuickWindow> m_appWindow;
    QPointer<QQuickWindow> m_panel;
    bool m_paused = false;
    QString m_picking;
    QStringList m_choices;
    TestSteps* m_player = nullptr;
    int m_nextStep = 0;
    QStringList m_results;
    bool m_playing = false;
    // the last step of runTo(), or -1
    int m_runTo = -1;
    // The press that picked an item: its move and release events do not reach the app either.
    bool m_pickPressed = false;
    // since the last step
    QElapsedTimer m_idle;
    // A press of the left button: where, when, in which window, and the last item that the window gave it to
    bool m_pressed = false;
    QPointF m_pressPosition;
    QElapsedTimer m_pressTime;
    QPointer<QQuickWindow> m_pressWindow;
    QPointer<QQuickItem> m_pressItem;
    // Text typed and wheel turns not written yet; written before the next step or after a pause
    QString m_typed;
    int m_wheelDelta = 0;
    QPointF m_wheelPosition;
    bool m_wheelCtrl = false;
    QTimer m_pendingTimer;
    // Two fingers: where they were pressed, their distance at the press, where a pinch starts and the last one
    bool m_touching = false;
    QPointF m_pinchCenter;
    double m_pressDistance = 0;
    double m_startDistance = 0;
    double m_lastDistance = 0;
};

#endif // STEPRECORDER_H
