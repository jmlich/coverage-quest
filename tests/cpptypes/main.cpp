// SPDX-License-Identifier: LGPL-2.1-or-later
// An app whose QML uses C++ types: a QML_ELEMENT type of its QML module, a qmlRegisterType() type, a context property
// and a required property of the root object set with setInitialProperties(). It has no coverage code.
#include "cpptypes.h"
#include <QGuiApplication>
#include <QQmlApplicationEngine>
#include <QQmlContext>

int main(int argc, char* argv[])
{
    QGuiApplication app(argc, argv);
    qmlRegisterType<LegacyCounter>("CppTypesLegacy", 1, 0, "LegacyCounter");
    Backend backend;
    QQmlApplicationEngine engine;
    engine.rootContext()->setContextProperty(QStringLiteral("backend"), &backend);
    engine.setInitialProperties({ { QStringLiteral("title"), QStringLiteral("cpp types") } });
    engine.loadFromModule("CppTypes", "Main");
    if (engine.rootObjects().isEmpty()) {
        return 2;
    }
    return app.exec();
}
