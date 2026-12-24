// SPDX-License-Identifier: LGPL-2.1-or-later
// C++ types that cpptypes/qml/Main.qml uses: one with QML_ELEMENT, one for qmlRegisterType, one as a context property.
#ifndef CPPTYPES_H
#define CPPTYPES_H

#include <QObject>
#include <QString>
#include <QtQml/qqmlregistration.h>

// Registered by QML_ELEMENT in the QML module CppTypes.
class Counter : public QObject {
    Q_OBJECT
    QML_ELEMENT
    Q_PROPERTY(int value READ value WRITE setValue NOTIFY valueChanged)

public:
    enum Mode { Slow, Fast };
    Q_ENUM(Mode)

    int value() const
    {
        return m_value;
    }

    void setValue(int value)
    {
        if (m_value == value) {
            return;
        }
        m_value = value;
        emit valueChanged();
    }

    Q_INVOKABLE int add(int step, Mode mode)
    {
        if (mode == Fast) {
            step = step * 10;
        }
        setValue(m_value + step);
        emit fired(QStringLiteral("add"));
        return m_value;
    }

signals:
    void valueChanged();
    void fired(const QString& text);
    void neverFired();

private:
    int m_value = 0;
};

// Registered with qmlRegisterType() in main.cpp, as older code does.
class LegacyCounter : public QObject {
    Q_OBJECT
    Q_PROPERTY(int ticks READ ticks NOTIFY ticked)

public:
    int ticks() const
    {
        return m_ticks;
    }

    Q_INVOKABLE void tick()
    {
        m_ticks++;
        emit ticked();
    }

signals:
    void ticked();

private:
    int m_ticks = 0;
};

// Set with setContextProperty("backend", ...) in main.cpp.
class Backend : public QObject {
    Q_OBJECT
    Q_PROPERTY(int level READ level CONSTANT)

public:
    int level() const
    {
        return 4;
    }

    Q_INVOKABLE void notify(const QString& message)
    {
        emit notified(message);
    }

signals:
    void notified(const QString& message);
    void neverNotified();
};

#endif // CPPTYPES_H
