#ifndef COUNTER_H
#define COUNTER_H

#include <QObject>

// A counter with a limit: increment() stops at the limit.
class Counter : public QObject {
    Q_OBJECT
    Q_PROPERTY(int value READ value NOTIFY valueChanged)
    Q_PROPERTY(int limit READ limit WRITE setLimit NOTIFY limitChanged)

public:
    explicit Counter(QObject* parent = nullptr);

    int value() const;
    int limit() const;
    void setLimit(int limit);

    Q_INVOKABLE bool increment();
    Q_INVOKABLE void reset();
    // Not tested on purpose: the coverage report shows these lines as missed.
    Q_INVOKABLE bool decrement();

signals:
    void valueChanged();
    void limitChanged();

private:
    int m_value = 0;
    int m_limit = 10;
};

#endif // COUNTER_H
