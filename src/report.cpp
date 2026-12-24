// SPDX-License-Identifier: LGPL-2.1-or-later
// coverage-quest-report: reads the .hits files that apps wrote under coverage-quest and writes a Cobertura XML report
// of every .qml, .js and .mjs file under the root folder. Files that never ran are in the report with 0 hits.
#include <QCommandLineParser>
#include <QCoreApplication>
#include <QDateTime>
#include <QDebug>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QMap>
#include <QRegularExpression>
#include <QSaveFile>
#include <QTextStream>
#include <QUrl>
#include <QXmlStreamReader>
#include <QXmlStreamWriter>

#include "codelines.h"

// The source files under root, as paths relative to root, and the .qrc files. Hidden folders (.git, .rcc), build
// folders (with a CMakeCache.txt) and other git repositories (with a .git) below root are skipped; a folder that a
// symlink leads to again is read once.
static QStringList findSources(const QString& root, const QList<QRegularExpression>& excludes, QStringList* qrcFiles)
{
    QStringList sources;
    QStringList folders = { root };
    QSet<QString> seen;
    while (!folders.isEmpty()) {
        const QDir folder(folders.takeFirst());
        if (folder.path() != root
            && (folder.exists(QStringLiteral("CMakeCache.txt")) || folder.exists(QStringLiteral(".git")))) {
            continue;
        }
        if (seen.contains(folder.canonicalPath())) {
            continue;
        }
        seen.insert(folder.canonicalPath());
        const QFileInfoList entries
            = folder.entryInfoList(QDir::Files | QDir::Dirs | QDir::NoDotAndDotDot, QDir::Name | QDir::DirsFirst);
        for (const QFileInfo& entry : entries) {
            if (entry.isDir()) {
                folders.append(entry.filePath());
                continue;
            }
            const QString suffix = entry.suffix();
            if (suffix == QLatin1String("qrc")) {
                qrcFiles->append(entry.filePath());
                continue;
            }
            if (suffix != QLatin1String("qml") && suffix != QLatin1String("js") && suffix != QLatin1String("mjs")) {
                continue;
            }
            const QString relative = QDir(root).relativeFilePath(entry.filePath());
            bool excluded = false;
            for (const QRegularExpression& exclude : excludes) {
                if (exclude.match(relative).hasMatch()) {
                    excluded = true;
                }
            }
            if (!excluded) {
                sources.append(relative);
            }
        }
    }
    return sources;
}

// qrc path -> source file relative to root, from the .qrc files: "/qml/components/platform/ButtonPL.qml" ->
// "ui/qml/components/platform.kirigami/ButtonPL.qml" for <file alias="qml/components/platform/ButtonPL.qml">.
static QHash<QString, QString> readQrcFiles(const QString& root, const QStringList& qrcFiles, const QStringList& sources)
{
    QHash<QString, QString> qrcMap;
    for (const QString& qrcFile : qrcFiles) {
        QFile file(qrcFile);
        if (!file.open(QIODevice::ReadOnly)) {
            continue;
        }
        const QDir qrcDir = QFileInfo(qrcFile).dir();
        QXmlStreamReader xml(&file);
        QString prefix;
        while (!xml.atEnd()) {
            xml.readNext();
            if (!xml.isStartElement()) {
                continue;
            }
            if (xml.name() == QLatin1String("qresource")) {
                prefix = xml.attributes().value(QLatin1String("prefix")).toString();
            } else if (xml.name() == QLatin1String("file")) {
                const QString alias = xml.attributes().value(QLatin1String("alias")).toString();
                const QString path = xml.readElementText().trimmed();
                const QString source = QDir(root).relativeFilePath(QDir::cleanPath(qrcDir.filePath(path)));
                const QString qrcPath = QDir::cleanPath(QLatin1Char('/') + prefix + QLatin1Char('/')
                    + (alias.isEmpty() ? path : alias));
                if (sources.contains(source)) {
                    qrcMap.insert(qrcPath, source);
                }
            }
        }
    }
    return qrcMap;
}

// The number of path parts at the end that a and b have in common: "qml/Main.qml" and "src/qml/Main.qml" give 2.
static int commonEnd(const QString& a, const QString& b)
{
    const QStringList partsA = a.split(QLatin1Char('/'), Qt::SkipEmptyParts);
    const QStringList partsB = b.split(QLatin1Char('/'), Qt::SkipEmptyParts);
    int count = 0;
    while (count < partsA.size() && count < partsB.size()
        && partsA.at(partsA.size() - 1 - count) == partsB.at(partsB.size() - 1 - count)) {
        count++;
    }
    return count;
}

// The source file of a URL from a .hits file, relative to root, or an empty string. A file URL must be under root.
// A qrc URL gets the file of a .qrc under root, or else the source file with the longest common end; when two files
// tie, none is taken.
static QString sourceOfUrl(const QString& urlText, const QString& root, const QStringList& sources,
    const QHash<QString, QString>& qrcMap)
{
    const QUrl url(urlText);
    if (url.isLocalFile()) {
        // The app or the root may name the file through a symlink.
        const QString file = QFileInfo(url.toLocalFile()).canonicalFilePath();
        for (const QString& source : sources) {
            if (QFileInfo(QDir(root).filePath(source)).canonicalFilePath() == file) {
                return source;
            }
        }
        return QString();
    }
    if (url.scheme() != QLatin1String("qrc") || url.path().startsWith(QLatin1String("/qt-project.org/"))) {
        return QString();
    }
    const QString mapped = qrcMap.value(QDir::cleanPath(url.path()));
    if (!mapped.isEmpty()) {
        return mapped;
    }
    QString best;
    int bestCount = 0;
    bool tie = false;
    for (const QString& source : sources) {
        const int count = commonEnd(url.path(), source);
        if (count > bestCount) {
            best = source;
            bestCount = count;
            tie = false;
        } else if (count == bestCount && count > 0) {
            tie = true;
        }
    }
    if (tie) {
        qWarning().noquote() << "coverage-quest-report: more source files fit" << urlText << "- skipped";
        return QString();
    }
    return best;
}

int main(int argc, char* argv[])
{
    QCoreApplication app(argc, argv);
    QCoreApplication::setApplicationName(QStringLiteral("coverage-quest-report"));

    QCommandLineParser parser;
    parser.setApplicationDescription(QStringLiteral("Writes a Cobertura XML report of QML and JavaScript line coverage "
                                                    "from the .hits files of coverage-quest."));
    parser.addHelpOption();
    QCommandLineOption rootOption(QStringLiteral("root"),
        QStringLiteral("The source folder; the report has every .qml, .js and .mjs file under it. Default: ."),
        QStringLiteral("DIR"), QStringLiteral("."));
    QCommandLineOption hitsOption(QStringLiteral("hits"),
        QStringLiteral("The folder with the .hits files. Default: coverage-quest-hits."), QStringLiteral("DIR"),
        QStringLiteral("coverage-quest-hits"));
    QCommandLineOption outputOption(QStringList() << QStringLiteral("o") << QStringLiteral("output"),
        QStringLiteral("The Cobertura XML file. Default: coverage-quest.xml."), QStringLiteral("FILE"),
        QStringLiteral("coverage-quest.xml"));
    QCommandLineOption excludeOption(QStringLiteral("exclude"),
        QStringLiteral("Leave out the files whose path relative to root matches REGEX. Can be repeated."),
        QStringLiteral("REGEX"));
    parser.addOptions({ rootOption, hitsOption, outputOption, excludeOption });
    parser.process(app);

    const QString root = QDir(parser.value(rootOption)).absolutePath();
    QList<QRegularExpression> excludes;
    const QStringList excludeTexts = parser.values(excludeOption);
    for (const QString& text : excludeTexts) {
        const QRegularExpression exclude(text);
        if (!exclude.isValid()) {
            qCritical().noquote() << "coverage-quest-report: --exclude" << text << exclude.errorString();
            return 2;
        }
        excludes.append(exclude);
    }
    QStringList qrcFiles;
    const QStringList sources = findSources(root, excludes, &qrcFiles);
    const QHash<QString, QString> qrcMap = readQrcFiles(root, qrcFiles, sources);

    // relative source path -> line -> hits
    QMap<QString, QMap<int, quint64>> hits;
    const QDir hitsDir(parser.value(hitsOption));
    if (!hitsDir.exists()) {
        qCritical().noquote() << "coverage-quest-report: the hits folder" << hitsDir.path() << "does not exist";
        return 2;
    }
    const QStringList hitsFiles = hitsDir.entryList(QStringList() << QStringLiteral("*.hits"), QDir::Files);
    QHash<QString, QString> sourceOfUrlCache;
    for (const QString& name : hitsFiles) {
        QFile file(hitsDir.filePath(name));
        if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
            qWarning().noquote() << "coverage-quest-report: cannot read" << file.fileName();
            continue;
        }
        while (!file.atEnd()) {
            const QStringList fields = QString::fromUtf8(file.readLine()).trimmed().split(QLatin1Char('\t'));
            if (fields.size() != 3) {
                continue;
            }
            if (!sourceOfUrlCache.contains(fields.at(0))) {
                sourceOfUrlCache.insert(fields.at(0), sourceOfUrl(fields.at(0), root, sources, qrcMap));
            }
            const QString source = sourceOfUrlCache.value(fields.at(0));
            if (!source.isEmpty()) {
                hits[source][fields.at(1).toInt()] += fields.at(2).toULongLong();
            }
        }
    }

    // relative source path -> code line -> hits; a run line that is not a code line (a closing bracket) is left out.
    QMap<QString, QMap<int, quint64>> report;
    int linesValid = 0;
    int linesCovered = 0;
    int result = 0;
    for (const QString& source : sources) {
        QSet<int> codeLines;
        QString error;
        if (!readCodeLines(QDir(root).filePath(source), &codeLines, &error)) {
            qWarning().noquote() << "coverage-quest-report: cannot compile" << source << error
                                 << "(leave it out with --exclude)";
            result = 1;
            continue;
        }
        QMap<int, quint64>& lines = report[source];
        for (int line : codeLines) {
            const quint64 count = hits.value(source).value(line);
            lines.insert(line, count);
            linesValid++;
            if (count > 0) {
                linesCovered++;
            }
        }
    }

    QSaveFile output(parser.value(outputOption));
    QDir().mkpath(QFileInfo(output.fileName()).absolutePath());
    if (!output.open(QIODevice::WriteOnly)) {
        qCritical().noquote() << "coverage-quest-report: cannot write" << output.fileName();
        return 2;
    }
    QXmlStreamWriter xml(&output);
    xml.setAutoFormatting(true);
    xml.writeStartDocument();
    xml.writeDTD(QStringLiteral("<!DOCTYPE coverage SYSTEM 'http://cobertura.sourceforge.net/xml/coverage-04.dtd'>"));
    xml.writeStartElement(QStringLiteral("coverage"));
    const QString lineRate = QString::number(linesValid == 0 ? 0.0 : double(linesCovered) / linesValid, 'f', 4);
    xml.writeAttribute(QStringLiteral("line-rate"), lineRate);
    xml.writeAttribute(QStringLiteral("branch-rate"), QStringLiteral("0"));
    xml.writeAttribute(QStringLiteral("lines-covered"), QString::number(linesCovered));
    xml.writeAttribute(QStringLiteral("lines-valid"), QString::number(linesValid));
    xml.writeAttribute(QStringLiteral("branches-covered"), QStringLiteral("0"));
    xml.writeAttribute(QStringLiteral("branches-valid"), QStringLiteral("0"));
    xml.writeAttribute(QStringLiteral("complexity"), QStringLiteral("0"));
    xml.writeAttribute(QStringLiteral("timestamp"), QString::number(QDateTime::currentSecsSinceEpoch()));
    xml.writeAttribute(QStringLiteral("version"), QStringLiteral("coverage-quest " COVERAGE_QUEST_VERSION));
    xml.writeStartElement(QStringLiteral("sources"));
    xml.writeTextElement(QStringLiteral("source"), root);
    xml.writeEndElement();
    xml.writeStartElement(QStringLiteral("packages"));
    xml.writeStartElement(QStringLiteral("package"));
    xml.writeAttribute(QStringLiteral("name"), QStringLiteral("qml"));
    xml.writeAttribute(QStringLiteral("line-rate"), lineRate);
    xml.writeAttribute(QStringLiteral("branch-rate"), QStringLiteral("0"));
    xml.writeAttribute(QStringLiteral("complexity"), QStringLiteral("0"));
    xml.writeStartElement(QStringLiteral("classes"));
    for (auto file = report.cbegin(); file != report.cend(); ++file) {
        int covered = 0;
        for (quint64 count : file.value()) {
            if (count > 0) {
                covered++;
            }
        }
        const int valid = int(file.value().size());
        xml.writeStartElement(QStringLiteral("class"));
        xml.writeAttribute(QStringLiteral("name"), file.key());
        xml.writeAttribute(QStringLiteral("filename"), file.key());
        xml.writeAttribute(QStringLiteral("line-rate"),
            QString::number(valid == 0 ? 0.0 : double(covered) / valid, 'f', 4));
        xml.writeAttribute(QStringLiteral("branch-rate"), QStringLiteral("0"));
        xml.writeAttribute(QStringLiteral("complexity"), QStringLiteral("0"));
        xml.writeEmptyElement(QStringLiteral("methods"));
        xml.writeStartElement(QStringLiteral("lines"));
        for (auto line = file.value().cbegin(); line != file.value().cend(); ++line) {
            xml.writeEmptyElement(QStringLiteral("line"));
            xml.writeAttribute(QStringLiteral("number"), QString::number(line.key()));
            xml.writeAttribute(QStringLiteral("hits"), QString::number(line.value()));
            xml.writeAttribute(QStringLiteral("branch"), QStringLiteral("false"));
        }
        xml.writeEndElement(); // lines
        xml.writeEndElement(); // class
    }
    xml.writeEndElement(); // classes
    xml.writeEndElement(); // package
    xml.writeEndElement(); // packages
    xml.writeEndElement(); // coverage
    xml.writeEndDocument();
    if (!output.commit()) {
        qCritical().noquote() << "coverage-quest-report: cannot write" << output.fileName();
        return 2;
    }
    QTextStream(stdout) << "coverage-quest-report: " << linesCovered << " of " << linesValid << " QML lines run, "
                        << report.size() << " files, " << output.fileName() << "\n";
    return result;
}
