// SPDX-License-Identifier: LGPL-2.1-or-later
// Spike: load one QML file with the line collector, then compare the hits with the "// hit" and "// miss" markers
// in the file. Exit code 0 when all markers match.
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QGuiApplication>
#include <QQmlComponent>
#include <QQmlEngine>
#include <QRegularExpression>
#include <QSet>
#include <QTextStream>
#include <QTimer>
#include <QUrl>
#include <QtQml/private/qqmlcomponent_p.h>
#include <QtQml/private/qv4script_p.h>
#include <QtQml/private/qv4compileddata_p.h>
#include <QtQml/private/qv4engine_p.h>
#include <QtQml/private/qv4executablecompilationunit_p.h>

#include "linecollector.h"

// Q13: the lines with code in a file, from the line tables of its compiled functions. The file is compiled, not run.
static QSet<int> compiledLines(QQmlEngine* engine, const QUrl& url)
{
    const QV4::CompiledData::Unit* unit = nullptr;
    QQmlComponent component(engine);
    QQmlRefPointer<QV4::ExecutableCompilationUnit> module;
    QV4::Script* script = nullptr;
    if (url.path().endsWith(".qml")) {
        component.loadUrl(url, QQmlComponent::PreferSynchronous);
        if (component.isReady()) {
            unit = QQmlComponentPrivate::get(&component)->compilationUnit()->unitData();
        }
    } else if (url.path().endsWith(".mjs")) {
        module = engine->handle()->compileModule(url);
        if (module) {
            unit = module->unitData();
        }
    } else {
        const QString path = url.isLocalFile() ? url.toLocalFile() : ":" + url.path();
        QString error;
        script = QV4::Script::createFromFileOrCache(engine->handle(), nullptr, path, url, &error);
        if (script != nullptr) {
            unit = script->compilationUnit->unitData();
        } else {
            qWarning().noquote() << error;
        }
    }
    QSet<int> lines;
    if (unit == nullptr) {
        qWarning().noquote() << "cannot compile" << url.toString() << component.errorString();
        return lines;
    }
    for (quint32 i = 0; i < unit->functionTableSize; i++) {
        const QV4::CompiledData::Function* function = unit->functionAt(i);
        const QV4::CompiledData::CodeOffsetToLineAndStatement* table = function->lineAndStatementNumberTable();
        for (quint32 j = 0; j < function->nLineAndStatementNumbers; j++) {
            lines.insert(qAbs(int(table[j].line)));
        }
    }
    delete script;
    return lines;
}

int main(int argc, char* argv[])
{
    QGuiApplication app(argc, argv);
    if (argc < 2) {
        qCritical("usage: spike FILE.qml|qrc-url [--dump] [--sources DIR] [--hits FILE]");
        return 2;
    }
    const QString arg = QString::fromLocal8Bit(argv[1]);
    bool dump = false;
    QString sourcesDir;
    QString hitsFile;
    for (int i = 2; i < argc; i++) {
        if (QByteArray(argv[i]) == "--dump") {
            dump = true;
        } else if (QByteArray(argv[i]) == "--sources" && i + 1 < argc) {
            sourcesDir = QString::fromLocal8Bit(argv[++i]);
        } else if (QByteArray(argv[i]) == "--hits" && i + 1 < argc) {
            hitsFile = QString::fromLocal8Bit(argv[++i]);
        }
    }
    const QUrl url = arg.startsWith("qrc:") ? QUrl(arg) : QUrl::fromLocalFile(QFileInfo(arg).absoluteFilePath());

    QQmlEngine engine;
    QV4::ExecutionEngine* v4 = engine.handle();
    LineCollector* collector = new LineCollector(v4);
    v4->setDebugger(collector);

    if (hitsFile.isEmpty()) {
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
    } else {
        // Q6: the hits come from another process, written by the preloaded library.
        QFile file(hitsFile);
        if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
            qCritical().noquote() << "cannot read" << hitsFile;
            return 2;
        }
        while (!file.atEnd()) {
            const QStringList fields = QString::fromUtf8(file.readLine()).trimmed().split('\t');
            if (fields.size() == 3) {
                collector->hits[fields[0]][fields[1].toInt()] += fields[2].toULongLong();
            }
        }
    }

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
    // Q13 and Q15: a line with only brackets, commas and semicolons is not counted.
    static const QRegularExpression bracketsOnly("^[\\s(){}\\[\\],;]*(//.*)?$");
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
        const QUrl fileUrl = sourcesDir.isEmpty() || !arg.startsWith("qrc:") ? QUrl::fromLocalFile(path)
                                                                                : url.resolved(QUrl(name));
        QSet<int> code = compiledLines(&engine, fileUrl);
        QList<int> dropped;
        for (int line : code) {
            if (line > 0 && line <= lines.size() && bracketsOnly.match(lines[line - 1]).hasMatch()) {
                dropped.append(line);
            }
        }
        for (int line : dropped) {
            code.remove(line);
        }
        int hitCount = 0;
        for (int line : code) {
            if (fileHits.value(line) > 0) {
                hitCount++;
            }
        }
        if (dump) {
            QList<int> sorted = code.values();
            std::sort(sorted.begin(), sorted.end());
            std::sort(dropped.begin(), dropped.end());
            QTextStream out(stdout);
            out << "CODE " << name << ":";
            for (int line : sorted) {
                out << " " << line;
            }
            out << " DROPPED:";
            for (int line : dropped) {
                out << " " << line;
            }
            out << "\n";
        }
        QTextStream(stdout) << "LINES " << name << " " << hitCount << "/" << code.size() << "\n";
        // A run line that is not a code line, or the reverse, would break the report.
        for (auto it = fileHits.cbegin(); it != fileHits.cend(); ++it) {
            if (!code.contains(it.key()) && !dropped.contains(it.key())) {
                failures++;
                QTextStream(stdout) << "FAIL " << name << ":" << it.key() << " ran, but is no code line: "
                                    << lines.value(it.key() - 1).trimmed() << "\n";
            }
        }
        for (int i = 0; i < lines.size(); i++) {
            QRegularExpressionMatch m = marker.match(lines[i]);
            if (!m.hasMatch()) {
                continue;
            }
            if (!code.contains(i + 1)) {
                failures++;
                QTextStream(stdout) << "FAIL " << name << ":" << i + 1 << " marked, but is no code line: "
                                    << lines[i].trimmed() << "\n";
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
