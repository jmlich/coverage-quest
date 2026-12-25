# coverage-quest

[![CI](https://github.com/jmlich/coverage-quest/actions/workflows/ci.yml/badge.svg)](https://github.com/jmlich/coverage-quest/actions/workflows/ci.yml)

Line coverage of QML and JavaScript for Qt 6 apps, in the same report as the C++ coverage. It works like Valgrind:
you run an unchanged app or test under the `coverage-quest` command. It can also run UI test steps on the app and save
screenshots.

- No change in the app, no rebuild: the command preloads a library (`LD_PRELOAD`) that collects the QML lines.
- QML from files, from Qt resources (`.qrc`) and from QML modules (`qt_add_qml_module`), also when qmlcachegen
  compiled it to C++. The JavaScript of a `WorkerScript` too.
- Files that never ran show 0 %, not "no data".
- The report is Cobertura XML, so gcovr merges it with the gcov results of the C++ code into one report.

To start, read the [user guide](doc/user-guide.md): from a project with tests to one HTML report, step by step. This
README is the short reference.

Status: first version, Linux, Qt 6.10. See [PROGRESS.md](PROGRESS.md) and [TODO.md](TODO.md).

## Build and install

Needs Qt 6.10 with its private development files (`Qt6QmlPrivate`, `Qt6QmlCompilerPrivate`), CMake 3.25 and a C++17
compiler. gcovr 7 is needed for the merged report.

```bash
cmake -B build -DCMAKE_INSTALL_PREFIX=/usr/local
cmake --build build
sudo cmake --install build
```

To run the tests of coverage-quest itself, add `-DBUILD_TESTING=ON` and run `ctest --test-dir build`.

## Use it

Run the tests of your project under `coverage-quest`, then write the report:

```bash
coverage-quest --hits build/qml-hits ctest --test-dir build
coverage-quest-report --root . --hits build/qml-hits -o build/qml.xml
```

- `coverage-quest [--hits DIR] [--steps FILE] [--shots DIR] APP [ARGS...]` runs APP. Every process that APP starts
  gets the library too, so it can be `ctest`. Each QML engine writes the lines it ran to
  `DIR/APP-PID-N-RANDOM.hits`; default DIR: `coverage-quest-hits`. The files add up over runs, as gcov `.gcda` files
  do: delete the folder to start from zero. The hits are written when the engine is deleted, at `exit()`, and at
  SIGTERM or SIGINT (a test timeout, Ctrl+C) when the app runs its event loop. A crash loses them.
- `coverage-quest-report [--root DIR] [--hits DIR] [-o FILE] [--exclude REGEX]` reads all `.hits` files and writes
  the Cobertura report of every `.qml`, `.js` and `.mjs` file under `--root`. Hidden folders and build folders (with
  a `CMakeCache.txt`) are skipped; `--exclude` leaves out more. Qt's own QML files are never in the report.

CTest kills a test at its `TIMEOUT` with SIGKILL, and its hits are lost. With CMake 3.27 or later, set the test
properties `TIMEOUT_SIGNAL_NAME SIGTERM` and `TIMEOUT_SIGNAL_GRACE_PERIOD 2`, and the hits are written.

A project with several platform flavors has QML files that the build does not use; they count as 0 %. Leave the other
flavors out with `--exclude`.

## CMake

`find_package(coverage-quest)` finds an install by `CMAKE_PREFIX_PATH`, and a build folder by its `bin` folder in
`PATH`. Then your tests get the QML coverage without a wrapper around ctest:

```cmake
find_package(coverage-quest)
if(coverage-quest_FOUND)
    coverage_quest_wrap_tests(tst_qml)          # tests of this folder; hits go to COVERAGE_QUEST_HITS_DIR
    coverage_quest_add_report(qml-coverage ${PROJECT_SOURCE_DIR} ${CMAKE_BINARY_DIR}/qml.xml)
    add_test(NAME ui COMMAND coverage-quest::coverage-quest --hits ${COVERAGE_QUEST_HITS_DIR}
        --steps ${CMAKE_CURRENT_SOURCE_DIR}/ui.steps $<TARGET_FILE:app>)
endif()
```

Run `ctest`, then `cmake --build build --target qml-coverage`. `COVERAGE_QUEST_HITS_DIR` is `build/qml-hits`
unless you set it before `find_package`. The commands are the imported targets `coverage-quest::coverage-quest` and
`coverage-quest::coverage-quest-report`. Needs CMake 3.22.

## One report of C++, QML and JavaScript

Build the C++ code with `--coverage`, run the tests under `coverage-quest`, then merge with gcovr. gcovr runs gcov
only when it gets no tracefile, so the C++ part is a step of its own:

```bash
gcovr -r . build --json build/cpp.json
gcovr -r . --json-add-tracefile build/cpp.json --cobertura-add-tracefile build/qml.xml --html-details coverage.html
```

With gcovr 8 or later, `--html-single-page coverage.html` writes the report as one page.

[examples/counter](examples/counter) is a complete small project: an app with its QML in `qml.qrc`, a Qt Test, a
Qt Quick Test and a UI steps test. Its [README](examples/counter/README.md) explains the files. A Remove button has
no test, so the report shows missed lines in all three languages. Its [coverage.sh](examples/counter/coverage.sh)
does all the steps:

```
File                                       Lines    Exec  Cover   Missing
------------------------------------------------------------------------------
counter.cpp                                   28      22    78%   37,39-40,42-44
CounterView.qml                               11       8    72%   40-42
format.js                                      5       4    80%   5
main.cpp                                       9       8    88%   14
main.qml                                       1       1   100%
tests/qml/tst_CounterView.qml                 20      20   100%
tests/qml/tst_qml.cpp                          3       3   100%
tests/tst_counter.cpp                         25      25   100%
```

To leave the code that moc, rcc and qmlcachegen generate out of the C++ part, use a `gcovr.cfg` like the one of the
example.

## Valgrind and AddressSanitizer

Put Valgrind inside `coverage-quest`. The other way round, Valgrind checks only the `coverage-quest` script, and the
app runs unchecked:

```bash
coverage-quest --hits build/qml-hits valgrind --error-exitcode=1 --leak-check=full ./app
```

An app built with `-fsanitize=address` runs under `coverage-quest` as it is. The command sets
`ASAN_OPTIONS=verify_asan_link_order=0`, because ASan refuses a preloaded library before its own; your own
`ASAN_OPTIONS` are kept. A process that ASan stops writes no hits.

The tests of coverage-quest itself check it in the same ways:

- `-DCOVERAGE_QUEST_SANITIZE=ON` builds the library, the report tool and the test apps with ASan and UBSan; `ctest`
  runs all tests with them. Leaks of other code are in [tests/lsan.supp](tests/lsan.supp).
- `-DCOVERAGE_QUEST_VALGRIND=ON` adds tests that run the library, the steps, the recorder and the report tool under
  Valgrind memcheck: `ctest -L valgrind`. Errors of Qt are in
  [tests/valgrind/valgrind.supp](tests/valgrind/valgrind.supp).
- `-DCOVERAGE_QUEST_COVERAGE=ON` builds the library, the steps and the report tool with gcov, and the tests keep the
  lines of the recorder window (`COVERAGE_QUEST_SELF=1`). After `ctest`,
  `cmake --build build --target coverage-report` writes one report of the C++ of `src/` and `src/RecorderPanel.qml`:
  `build/self-coverage/coverage.html`. Delete the `.gcda` files to start from zero.

## UI test steps and screenshots

`coverage-quest --steps FILE APP` runs the steps of a plain text file on the first window of the app: click, type,
wait for a condition, check a value, save a screenshot, run a command. Then the app quits with exit code 0, or 1 when
a step failed.
`coverage-quest --record FILE APP` writes such a file while you use the app. `--junit FILE` writes the result as
JUnit XML.
The counter example has a [steps file](examples/counter/tests/steps/counter.steps) to try. See
[doc/steps.md](doc/steps.md).

## Which lines count

A line counts when it has code that runs:

- Bindings with an expression, function bodies, signal handlers, and the first line of a function or handler.
- `} else {`, `try {` and `} finally {`, because the engine runs code there.

These lines do not count:

- Static values (`width: 100`, `text: "Save"`) and `qsTr("Save")` alone: Qt sets them without running code.
- Bindings to one enum value (`horizontalAlignment: Text.AlignHCenter`): Qt makes them a constant.
- Lines with only brackets, commas and semicolons, `enum` blocks and `ListElement`.

Each folder in [tests/features](tests/features) shows one QML feature with `// hit`, `// miss` and `// none`
markers; the tests check the report against them.

## Limits

- It uses private Qt API (the QML engine debugger interface and the QML compiler), so it must be built against the
  same Qt version as the app. Tested with Qt 6.10.
- QML debugging with `-qmljsdebugger` or Qt Creator does not work at the same time.
- With the library, the QML engine runs bytecode only, also for functions compiled to C++: tests run slower.
- Code compiled from a string (`Qt.createQmlObject()`, `eval()`) has no source file and is not in the report, also
  when the URL argument of `Qt.createQmlObject()` names a real file.
- A qrc URL that fits several source files, and that no `.qrc` file under `--root` maps, is skipped with a
  warning.

## License

LGPL-2.1-or-later, see [COPYING](COPYING). The design notes are in [spec/](spec/README.md).
