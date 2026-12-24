// SPDX-License-Identifier: LGPL-2.1-or-later
// An app with its QML in a QML module (qt_add_qml_module): qmlcachegen compiles the QML ahead of time, and typed
// functions to C++. It has no coverage code.
#include <QGuiApplication>
#include <QQmlApplicationEngine>

int main(int argc, char* argv[])
{
    QGuiApplication app(argc, argv);
    QQmlApplicationEngine engine;
    engine.loadFromModule("CoverageQuestModule", "Main");
    if (engine.rootObjects().isEmpty()) {
        return 2;
    }
    return app.exec();
}
