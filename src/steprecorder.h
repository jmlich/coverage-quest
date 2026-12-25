// SPDX-License-Identifier: LGPL-2.1-or-later
// Copyright (C) 2026 Jozef Mlich <jmlich83@gmail.com>

#ifndef STEPRECORDER_H
#define STEPRECORDER_H

#include <QElapsedTimer>
#include <QFile>
#include <QObject>
#include <QPointF>
#include <QPointer>
#include <QString>
#include <QTextStream>
#include <QTimer>

class QKeyEvent;
class QQuickItem;
class QQuickWindow;

// Writes what the user does in the Qt Quick windows of the app as a steps file (doc/steps.md), which TestSteps
// replays. Created when the first window is shown.
//   a click on an item with an id or objectName   click NAME
//   any other click                               tap X Y
//   a long press                                  hold X Y MS
//   a press, a move and a release                 drag X1 Y1 X2 Y2
//   text                                          type TEXT
//   Return, Backspace, Escape and the arrow keys  key NAME
//   a pause of more than one second               wait 1000
class StepRecorder : public QObject {
    Q_OBJECT
public:
    StepRecorder(QQuickWindow* window, const QString& stepsFile);

    bool eventFilter(QObject* watched, QEvent* event) override;

private:
    void mousePress(QQuickWindow* window, const QPointF& position);
    void mouseRelease(const QPointF& position);
    void keyPress(QKeyEvent* event);
    QString clickName(const QPointF& position);
    void writeTyped();

    QFile m_file;
    QTextStream m_out;
    // since the last step
    QElapsedTimer m_idle;
    // A press of the left button: where, when, in which window, and the last item that the window gave it to
    bool m_pressed = false;
    QPointF m_pressPosition;
    QElapsedTimer m_pressTime;
    QPointer<QQuickWindow> m_pressWindow;
    QPointer<QQuickItem> m_pressItem;
    // Text typed and not written yet; written before the next step or after a pause
    QString m_typed;
    QTimer m_typedTimer;
};

#endif // STEPRECORDER_H
