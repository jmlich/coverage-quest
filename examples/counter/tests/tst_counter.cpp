#include <QSignalSpy>
#include <QTest>

#include "counter.h"

class TestCounter : public QObject {
    Q_OBJECT

private slots:
    void incrementStopsAtLimit()
    {
        Counter counter;
        counter.setLimit(2);
        QVERIFY(counter.increment());
        QVERIFY(counter.increment());
        QVERIFY(!counter.increment());
        QCOMPARE(counter.value(), 2);
    }

    void resetGoesToZero()
    {
        Counter counter;
        QSignalSpy spy(&counter, &Counter::valueChanged);
        counter.increment();
        counter.reset();
        QCOMPARE(counter.value(), 0);
        QCOMPARE(spy.count(), 2);
    }

    void sameLimitEmitsNothing()
    {
        Counter counter;
        QSignalSpy spy(&counter, &Counter::limitChanged);
        counter.setLimit(counter.limit());
        QCOMPARE(spy.count(), 0);
        counter.setLimit(3);
        QCOMPARE(spy.count(), 1);
    }
};

QTEST_GUILESS_MAIN(TestCounter)
#include "tst_counter.moc"
