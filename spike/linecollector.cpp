// SPDX-License-Identifier: LGPL-2.1-or-later
#include "linecollector.h"

#include <QtQml/private/qv4engine_p.h>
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
    int line = frame->lineNumber();
    if (line > 0) {
        hits[frame->source()][line]++;
    }
}
