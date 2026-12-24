#include <QtQml>
#include <QtQuickTest>

#include "counter.h"

int main(int argc, char** argv)
{
    qmlRegisterType<Counter>("Example", 1, 0, "Counter");
    return quick_test_main(argc, argv, "counter", QUICK_TEST_SOURCE_DIR);
}
