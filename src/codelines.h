// SPDX-License-Identifier: LGPL-2.1-or-later
#ifndef CODELINES_H
#define CODELINES_H

#include <QSet>
#include <QString>

// The lines of a .qml, .js or .mjs file that have code, so that a file that never ran shows 0 % and not "no data".
// The file is compiled as qmlcachegen does, without running it and without its imports. The lines are those in the
// line tables of the compiled functions, without lines that have only brackets, commas and semicolons, and without
// bindings to one enum value (Text.AlignLeft): Qt makes them a constant and never runs them.
// Returns false and sets error when the file cannot be read or compiled.
bool readCodeLines(const QString& path, QSet<int>* lines, QString* error);

#endif // CODELINES_H
