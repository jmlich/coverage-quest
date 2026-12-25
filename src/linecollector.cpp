// SPDX-License-Identifier: LGPL-2.1-or-later
#include "linecollector.h"

#include <QtQml/private/qv4engine_p.h>
#include <QtQml/private/qv4executablecompilationunit_p.h>
#include <QtQml/private/qv4function_p.h>
#include <QtQml/private/qv4stackframe_p.h>

LineCollector::LineCollector(QV4::ExecutionEngine* engine)
    : m_engine(engine)
{
}

// The engine calls maybeBreakAtInstruction() only when this returns true.
bool LineCollector::pauseAtNextOpportunity() const
{
    return true;
}

void LineCollector::maybeBreakAtInstruction()
{
    count();
}

void LineCollector::enteringFunction()
{
    count();
}

void LineCollector::leavingFunction(const QV4::ReturnedValue& retVal)
{
    Q_UNUSED(retVal)
}

void LineCollector::aboutToThrow()
{
}

void LineCollector::count()
{
    QV4::CppStackFrame* frame = m_engine->currentStackFrame;
    if (frame == nullptr) {
        return;
    }
    // In a QML engine, code compiled from a string (Qt.createQmlObject(), eval()) has no source time stamp. Its URL is
    // made up or names another file, and its lines are not the lines of that file. A WorkerScript engine (no
    // jsEngine()) gives no time stamp to its script files either, so there the check would drop everything.
    if (m_engine->jsEngine() && frame->v4Function->executableCompilationUnit()->unitData()->sourceTimeStamp == 0) {
        return;
    }
    int line = frame->lineNumber();
    if (line > 0) {
        QMutexLocker locker(&mutex);
        hits[frame->source()][line]++;
    }
}
