#!/bin/bash -x
# Builds the example with C++ coverage, runs its tests under coverage-quest and writes one report of C++, QML and
# JavaScript: BUILD_DIR/coverage.html. gcovr must be in PATH; CMake finds coverage-quest by its bin folder in PATH
# or by CMAKE_PREFIX_PATH.
# Usage: coverage.sh [BUILD_DIR]
set -e
SOURCE_DIR=$(dirname "$(readlink -f "$0")")
BUILD_DIR=$(readlink -f "${1:-$SOURCE_DIR/build-coverage}")

cmake -S "$SOURCE_DIR" -B "$BUILD_DIR" -DBUILD_TESTING=ON -DENABLE_COVERAGE=ON
cmake --build "$BUILD_DIR"

# Start from zero: the .gcda and .hits files add up over runs.
find "$BUILD_DIR" -name '*.gcda' -delete
rm -rf "$BUILD_DIR/qml-hits"

# The tests write their QML hits to BUILD_DIR/qml-hits; the qml-coverage target writes BUILD_DIR/qml.xml.
# The JUnit results go to BUILD_DIR/ctest-junit.xml.
ctest --test-dir "$BUILD_DIR" --output-on-failure --output-junit ctest-junit.xml
cmake --build "$BUILD_DIR" --target qml-coverage

# gcovr runs gcov only when it gets no tracefile, so the C++ part is a step of its own.
cd "$SOURCE_DIR"
gcovr -r "$SOURCE_DIR" "$BUILD_DIR" --json "$BUILD_DIR/cpp.json"
gcovr -r "$SOURCE_DIR" --json-add-tracefile "$BUILD_DIR/cpp.json" --cobertura-add-tracefile "$BUILD_DIR/qml.xml" \
    --txt --html-details "$BUILD_DIR/coverage.html"
