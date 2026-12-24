#include "counter.h"

Counter::Counter(QObject* parent)
    : QObject(parent)
{
}

int Counter::value() const
{
    return m_value;
}

int Counter::limit() const
{
    return m_limit;
}

void Counter::setLimit(int limit)
{
    if (limit == m_limit) {
        return;
    }
    m_limit = limit;
    emit limitChanged();
}

bool Counter::increment()
{
    if (m_value >= m_limit) {
        return false;
    }
    m_value++;
    emit valueChanged();
    return true;
}

bool Counter::decrement()
{
    if (m_value <= 0) {
        return false;
    }
    m_value--;
    emit valueChanged();
    return true;
}

void Counter::reset()
{
    m_value = 0;
    emit valueChanged();
}
