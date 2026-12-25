// SPDX-License-Identifier: LGPL-2.1-or-later
#ifndef LINECOLLECTOR_H
#define LINECOLLECTOR_H

#include <QHash>
#include <QMap>
#include <QMutex>
#include <QString>
#include <QtQml/private/qv4debugging_p.h>

// Counts how often the QML engine runs each line. The engine calls maybeBreakAtInstruction() before each statement
// when a debugger is set.
class LineCollector : public QV4::Debugging::Debugger {
    Q_OBJECT
public:
    explicit LineCollector(QV4::ExecutionEngine* engine);

    bool pauseAtNextOpportunity() const override;
    void maybeBreakAtInstruction() override;
    void enteringFunction() override;
    void leavingFunction(const QV4::ReturnedValue& retVal) override;
    void aboutToThrow() override;

    // file URL -> line -> count
    QHash<QString, QMap<int, quint64>> hits;
    // Guards hits: the engine of a WorkerScript counts in its own thread while the main thread writes the hits.
    QMutex mutex;

private:
    void count();

    QV4::ExecutionEngine* m_engine;
};

#endif // LINECOLLECTOR_H
