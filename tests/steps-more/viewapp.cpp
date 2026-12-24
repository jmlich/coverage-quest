// SPDX-License-Identifier: LGPL-2.1-or-later
// A Qt Quick app with a QQuickView: the root item of the QML file is not a window.
#include <QGuiApplication>
#include <QQuickView>
#include <QUrl>

int main(int argc, char* argv[])
{
    QGuiApplication app(argc, argv);
    if (argc < 2) {
        qCritical("usage: viewapp FILE.qml");
        return 2;
    }
    QQuickView view;
    view.setResizeMode(QQuickView::SizeRootObjectToView);
    view.setSource(QUrl::fromLocalFile(QString::fromLocal8Bit(argv[1])));
    if (view.status() != QQuickView::Ready) {
        return 2;
    }
    view.show();
    return app.exec();
}
