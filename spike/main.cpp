// SPDX-License-Identifier: GPL-2.0-or-later
// Spike: load one QML file with the line collector, then compare the hits with the "// hit" and "// miss" markers
// in the file. Exit code 0 when all markers match.
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QGuiApplication>
#include <QQmlComponent>
#include <QQmlEngine>
#include <QRegularExpression>
#include <QTextStream>
#include <QTimer>
#include <QUrl>
#include <QtQml/private/qv4engine_p.h>

#include "linecollector.h"

int main(int argc, char* argv[])
{
    QGuiApplication app(argc, argv);
    if (argc < 2) {
        qCritical("usage: spike FILE.qml|qrc-url [--dump] [--sources DIR]");
        return 2;
    }
    const QString arg = QString::fromLocal8Bit(argv[1]);
    bool dump = false;
    QString sourcesDir;
    for (int i = 2; i < argc; i++) {
        if (QByteArray(argv[i]) == "--dump") {
            dump = true;
        } else if (QByteArray(argv[i]) == "--sources" && i + 1 < argc) {
            sourcesDir = QString::fromLocal8Bit(argv[++i]);
        }
    }
    const QUrl url = arg.startsWith("qrc:") ? QUrl(arg) : QUrl::fromLocalFile(QFileInfo(arg).absoluteFilePath());

    QQmlEngine engine;
    QV4::ExecutionEngine* v4 = engine.handle();
    LineCollector* collector = new LineCollector(v4);
    v4->setDebugger(collector);

    QObject::connect(&engine, &QQmlEngine::quit, &app, &QCoreApplication::quit, Qt::QueuedConnection);
    QQmlComponent component(&engine, url);
    QObject* root = component.create();
    if (root == nullptr) {
        qCritical().noquote() << component.errorString();
        return 2;
    }
    QTimer::singleShot(3000, &app, &QCoreApplication::quit);
    app.exec();
    delete root;

    int failures = 0;
    const QStringList files = collector->hits.keys();
    for (const QString& file : files) {
        if (dump) {
            QTextStream out(stdout);
            const QMap<int, quint64>& lines = collector->hits[file];
            for (auto it = lines.cbegin(); it != lines.cend(); ++it) {
                out << file << ":" << it.key() << " " << it.value() << "\n";
            }
        }
    }

    // Check the markers of every .qml and .js file in the directory of the loaded file.
    const QDir dir = sourcesDir.isEmpty() ? QFileInfo(url.toLocalFile()).dir() : QDir(sourcesDir);
    const QStringList sources = dir.entryList(QStringList() << "*.qml" << "*.js" << "*.mjs", QDir::Files);
    static const QRegularExpression marker("//\\s*(hit|miss)\\b");
    for (const QString& name : sources) {
        const QString path = dir.filePath(name);
        QFile f(path);
        if (!f.open(QIODevice::ReadOnly)) {
            continue;
        }
        const QStringList lines = QString::fromUtf8(f.readAll()).split('\n');
        QMap<int, quint64> fileHits;
        for (const QString& key : files) {
            if (key.endsWith("/" + name)) {
                fileHits = collector->hits[key];
            }
        }
        for (int i = 0; i < lines.size(); i++) {
            QRegularExpressionMatch m = marker.match(lines[i]);
            if (!m.hasMatch()) {
                continue;
            }
            const bool expectHit = m.captured(1) == "hit";
            const bool wasHit = fileHits.value(i + 1) > 0;
            if (expectHit != wasHit) {
                failures++;
                QTextStream(stdout) << "FAIL " << name << ":" << i + 1 << " expected " << m.captured(1) << ": "
                                    << lines[i].trimmed() << "\n";
            }
        }
    }
    QTextStream(stdout) << (failures == 0 ? "PASS" : "FAIL") << " " << failures << " mismatches\n";
    return failures == 0 ? 0 : 1;
}
