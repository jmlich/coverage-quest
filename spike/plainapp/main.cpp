// SPDX-License-Identifier: LGPL-2.1-or-later
// An ordinary Qt Quick app with no coverage code, for the LD_PRELOAD spike: it loads the QML file given as argument.
#include <QGuiApplication>
#include <QQmlApplicationEngine>
#include <QUrl>

int main(int argc, char* argv[])
{
    QGuiApplication app(argc, argv);
    QQmlApplicationEngine engine;
    engine.load(QUrl::fromLocalFile(QString::fromLocal8Bit(argv[1])));
    if (engine.rootObjects().isEmpty()) {
        return 2;
    }
    return app.exec();
}
