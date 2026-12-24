// SPDX-License-Identifier: LGPL-2.1-or-later
// Test tool: compares a Cobertura report with the markers in the sources. A line with "// hit" must be in the report
// with hits, a line with "// miss" must be in the report with 0 hits, a line with "// none" must not be in the report.
// Usage: markercheck REPORT.xml DIR   (DIR is the --root of the report)
#include <QCoreApplication>
#include <QDir>
#include <QDirIterator>
#include <QFile>
#include <QHash>
#include <QMap>
#include <QRegularExpression>
#include <QTextStream>
#include <QXmlStreamReader>

int main(int argc, char* argv[])
{
    QCoreApplication app(argc, argv);
    if (argc != 3) {
        qCritical("usage: markercheck REPORT.xml DIR");
        return 2;
    }
    QFile reportFile(QString::fromLocal8Bit(argv[1]));
    if (!reportFile.open(QIODevice::ReadOnly)) {
        qCritical("cannot read %s", argv[1]);
        return 2;
    }

    // file name -> line -> hits
    QHash<QString, QMap<int, quint64>> report;
    QXmlStreamReader xml(&reportFile);
    QString fileName;
    while (!xml.atEnd()) {
        xml.readNext();
        if (!xml.isStartElement()) {
            continue;
        }
        if (xml.name() == QLatin1String("class")) {
            fileName = xml.attributes().value(QLatin1String("filename")).toString();
            report[fileName];
        } else if (xml.name() == QLatin1String("line")) {
            const int number = xml.attributes().value(QLatin1String("number")).toInt();
            report[fileName][number] = xml.attributes().value(QLatin1String("hits")).toULongLong();
        }
    }

    QTextStream out(stdout);
    const QDir dir(QString::fromLocal8Bit(argv[2]));
    static const QRegularExpression marker(QStringLiteral("//\\s*(hit|miss|none)\\b"));
    int failures = 0;
    int markers = 0;
    QDirIterator it(dir.path(), QStringList() << "*.qml" << "*.js" << "*.mjs", QDir::Files,
        QDirIterator::Subdirectories);
    while (it.hasNext()) {
        const QString path = it.next();
        const QString relative = dir.relativeFilePath(path);
        if (!report.contains(relative)) {
            out << "FAIL " << relative << " is not in the report\n";
            failures++;
            continue;
        }
        QFile source(path);
        if (!source.open(QIODevice::ReadOnly)) {
            continue;
        }
        const QStringList lines = QString::fromUtf8(source.readAll()).split(QLatin1Char('\n'));
        const QMap<int, quint64>& fileReport = report.value(relative);
        for (int i = 0; i < lines.size(); i++) {
            const QRegularExpressionMatch match = marker.match(lines.at(i));
            if (!match.hasMatch()) {
                continue;
            }
            markers++;
            const int number = i + 1;
            const QString where = relative + QLatin1Char(':') + QString::number(number);
            if (match.captured(1) == QLatin1String("none")) {
                if (fileReport.contains(number)) {
                    out << "FAIL " << where << " is counted, but must not be: " << lines.at(i).trimmed() << "\n";
                    failures++;
                }
            } else if (!fileReport.contains(number)) {
                out << "FAIL " << where << " is marked, but is no code line: " << lines.at(i).trimmed() << "\n";
                failures++;
            } else if ((match.captured(1) == QLatin1String("hit")) != (fileReport.value(number) > 0)) {
                out << "FAIL " << where << " expected " << match.captured(1) << ", hits "
                    << fileReport.value(number) << ": " << lines.at(i).trimmed() << "\n";
                failures++;
            }
        }
    }
    out << (failures == 0 ? "PASS" : "FAIL") << " " << markers << " markers, " << failures << " failures\n";
    return failures == 0 ? 0 : 1;
}
