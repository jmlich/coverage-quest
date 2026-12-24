// SPDX-License-Identifier: LGPL-2.1-or-later
// Test app: loads a QML file or qrc URL in the way that MODE names, so the tests can check that the hits are written
// however an app creates its engines and ends.
// Usage: robustapp MODE FILE.qml|qrc:/URL
//   exit          QQmlApplicationEngine on the stack, then exit(0) from C++
//   leak-quit     QQmlApplicationEngine on the heap, never deleted; QCoreApplication::exit(0) ends the event loop
//   two-seq       two QQmlApplicationEngine objects one after another
//   two-parallel  two QQmlApplicationEngine objects at the same time
//   view          QQuickView, shown, quits from the event loop
//   component     plain QQmlEngine and QQmlComponent, no event loop
#include <QDebug>
#include <QFileInfo>
#include <QGuiApplication>
#include <QQmlApplicationEngine>
#include <QQmlComponent>
#include <QQmlEngine>
#include <QQuickView>
#include <QTimer>
#include <QUrl>
#include <cstdlib>

static bool loadInto(QQmlApplicationEngine* engine, const QUrl& url)
{
    engine->load(url);
    return !engine->rootObjects().isEmpty();
}

int main(int argc, char* argv[])
{
    QGuiApplication app(argc, argv);
    if (argc < 3) {
        qCritical("usage: robustapp MODE FILE.qml|qrc:/URL");
        return 2;
    }
    const QString mode = QString::fromLocal8Bit(argv[1]);
    const QString arg = QString::fromLocal8Bit(argv[2]);
    QUrl url = QUrl::fromLocalFile(QFileInfo(arg).absoluteFilePath());
    if (arg.startsWith(QLatin1String("qrc:"))) {
        url = QUrl(arg);
    }

    if (mode == QLatin1String("exit")) {
        QQmlApplicationEngine engine;
        if (!loadInto(&engine, url)) {
            return 2;
        }
        exit(0);
    }
    if (mode == QLatin1String("leak-quit")) {
        QQmlApplicationEngine* engine = new QQmlApplicationEngine;
        if (!loadInto(engine, url)) {
            return 2;
        }
        QTimer::singleShot(0, &app, [] { QCoreApplication::exit(0); });
        return app.exec();
    }
    if (mode == QLatin1String("two-seq")) {
        for (int i = 0; i < 2; i++) {
            QQmlApplicationEngine engine;
            if (!loadInto(&engine, url)) {
                return 2;
            }
        }
        return 0;
    }
    if (mode == QLatin1String("two-parallel")) {
        QQmlApplicationEngine first;
        QQmlApplicationEngine second;
        if (!loadInto(&first, url) || !loadInto(&second, url)) {
            return 2;
        }
        return 0;
    }
    if (mode == QLatin1String("view")) {
        QQuickView view;
        view.setSource(url);
        if (view.status() != QQuickView::Ready) {
            return 2;
        }
        view.show();
        QTimer::singleShot(0, &app, [] { QCoreApplication::exit(0); });
        return app.exec();
    }
    if (mode == QLatin1String("component")) {
        QQmlEngine engine;
        QQmlComponent component(&engine, url);
        QObject* object = component.create();
        if (object == nullptr) {
            qCritical().noquote() << component.errorString();
            return 2;
        }
        delete object;
        return 0;
    }
    qCritical("robustapp: unknown mode %s", argv[1]);
    return 2;
}
