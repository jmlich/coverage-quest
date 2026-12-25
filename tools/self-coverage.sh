#!/bin/bash -x
# The coverage report of coverage-quest itself: the C++ of src/ by gcov, src/RecorderPanel.qml by
# coverage-quest-report. Run it after ctest in a build with -DCOVERAGE_QUEST_COVERAGE=ON.
# Writes BUILD_DIR/self-coverage/coverage.html (with one page per file), coverage.txt and coverage.xml (Cobertura).
# Usage: self-coverage.sh BUILD_DIR
set -e
SOURCE_DIR=$(dirname "$(dirname "$(readlink -f "$0")")")
BUILD_DIR=$(readlink -f "$1")
OUT=$BUILD_DIR/self-coverage

# The hits of the recorder window are in the hits folders of many tests; the file names are unique.
rm -rf "$OUT"
mkdir -p "$OUT/hits"
find "$BUILD_DIR" -name '*.hits' -not -path "$OUT/*" -exec cp -t "$OUT/hits" {} +
# The root is the gcovr root, so the report names the file src/RecorderPanel.qml; the qrc URL maps to it by its name.
# The rest of the tree (tests, examples) is left out.
"$BUILD_DIR/bin/coverage-quest-report" --root "$SOURCE_DIR" --exclude '^(?!src/)' --hits "$OUT/hits" -o "$OUT/qml.xml"

# gcovr runs gcov only when it gets no tracefile, so the C++ part is a step of its own. Only src/: no test apps, no
# code that moc and rcc generate in the build folder. gcov fails on the moc files of a build folder outside the
# sources, so the _autogen folders are not read at all.
cd "$SOURCE_DIR"
gcovr -r "$SOURCE_DIR" "$BUILD_DIR" --filter src/ --exclude-directories '.*_autogen' --json "$OUT/cpp.json"
gcovr -r "$SOURCE_DIR" --json-add-tracefile "$OUT/cpp.json" --cobertura-add-tracefile "$OUT/qml.xml" \
    --txt "$OUT/coverage.txt" --cobertura "$OUT/coverage.xml" --html-details "$OUT/coverage.html"
cat "$OUT/coverage.txt"
