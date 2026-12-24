// SPDX-License-Identifier: LGPL-2.1-or-later
// An ordinary Qt Quick app with no coverage code: it loads the QML file or qrc URL given as argument.
#include <QFileInfo>
#include <QGuiApplication>
#include <QQmlApplicationEngine>
#include <QUrl>

int main(int argc, char* argv[])
{
    QGuiApplication app(argc, argv);
    if (argc < 2) {
        qCritical("usage: plainapp FILE.qml|qrc:/URL");
        return 2;
    }
    const QString arg = QString::fromLocal8Bit(argv[1]);
    QUrl url = QUrl::fromLocalFile(QFileInfo(arg).absoluteFilePath());
    if (arg.startsWith(QLatin1String("qrc:"))) {
        url = QUrl(arg);
    }
    QQmlApplicationEngine engine;
    engine.load(url);
    if (engine.rootObjects().isEmpty()) {
        return 2;
    }
    return app.exec();
}
