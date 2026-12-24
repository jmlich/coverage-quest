// SPDX-License-Identifier: LGPL-2.1-or-later
#include "codelines.h"

#include <QFile>
#include <QRegularExpression>
#include <QStringList>
#include <QUrl>
#include <QtQml/private/qqmlirbuilder_p.h>
#include <QtQml/private/qv4compileddata_p.h>
#include <QtQmlCompiler/private/qqmljscompiler_p.h>

bool readCodeLines(const QString& path, QSet<int>* lines, QString* error)
{
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly)) {
        *error = file.errorString();
        return false;
    }
    const QStringList sourceLines = QString::fromUtf8(file.readAll()).split(QLatin1Char('\n'));

    // The compiler hands the compiled unit to this function instead of saving it to a .qmlc file.
    QByteArray unitData;
    QQmlJSSaveFunction save = [&unitData](const QV4::CompiledData::SaveableUnitPointer& unit,
                                  const QQmlJSAotFunctionMap&, QString*) {
        return unit.saveToDisk<char>([&unitData](const char* data, quint32 size) {
            unitData = QByteArray(data, int(size));
            return true;
        });
    };

    QQmlJSCompileError compileError;
    bool compiled = false;
    if (path.endsWith(QLatin1String(".qml"))) {
        // Debug mode, as in the app under coverage-quest: the same statements get lines.
        QmlIR::Document document(path, QUrl::fromLocalFile(path).toString(), true);
        compiled = qCompileQmlFile(document, path, save, nullptr, &compileError);
    } else {
        compiled = qCompileJSFile(path, QUrl::fromLocalFile(path).toString(), save, &compileError);
    }
    if (!compiled || unitData.isEmpty()) {
        *error = compileError.message;
        return false;
    }

    static const QRegularExpression bracketsOnly(QStringLiteral("^[\\s(){}\\[\\],;]*(//.*)?$"));
    // "horizontalAlignment: Text.AlignHCenter", "property int mode: Counter.Mode.Up": all parts after the colon
    // start with a capital letter.
    static const QRegularExpression enumBinding(
        QStringLiteral("^\\s*[\\w. ]+:\\s*[A-Z]\\w*(\\.[A-Z]\\w*)+\\s*;?\\s*(//.*)?$"));
    const auto* unit = reinterpret_cast<const QV4::CompiledData::Unit*>(unitData.constData());
    lines->clear();
    for (quint32 i = 0; i < unit->functionTableSize; i++) {
        const QV4::CompiledData::Function* function = unit->functionAt(i);
        const QV4::CompiledData::CodeOffsetToLineAndStatement* table = function->lineAndStatementNumberTable();
        for (quint32 j = 0; j < function->nLineAndStatementNumbers; j++) {
            // Debug instructions have negative line numbers.
            const int line = qAbs(int(table[j].line));
            if (line < 1 || line > sourceLines.size()) {
                continue;
            }
            const QString& text = sourceLines.at(line - 1);
            if (!bracketsOnly.match(text).hasMatch() && !enumBinding.match(text).hasMatch()) {
                lines->insert(line);
            }
        }
    }
    return true;
}
