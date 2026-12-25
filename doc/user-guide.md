# User guide

This guide takes a Qt 6 project with tests from no coverage to one HTML report of its C++, QML and JavaScript. Each
part builds on the one before, but you can stop after any part. The short reference of all options is in
[README.md](../README.md).

[examples/counter](../examples/counter) is a complete small project that does every step of this guide. Its
[coverage.sh](../examples/counter/coverage.sh) runs them all.

## 1. Build and install coverage-quest

You need Qt 6.10 with its private development files, CMake 3.25, a C++17 compiler and gcovr 7 or later. On Debian and
Ubuntu, the private files are in `qt6-declarative-private-dev`.

```bash
git clone URL coverage-quest
cmake -S coverage-quest -B coverage-quest/build -DCMAKE_INSTALL_PREFIX=$HOME/.local
cmake --build coverage-quest/build
cmake --install coverage-quest/build
```

Replace `URL` with the address of the repository. This installs two commands to `$HOME/.local/bin`:

- `coverage-quest` runs a program and collects the QML lines that it runs.
- `coverage-quest-report` writes the report.

Build coverage-quest with the same Qt that your app uses. It uses private Qt API, which changes between Qt versions.

## 2. QML coverage of your tests

You don't change or rebuild your project. Run its tests under `coverage-quest`, as you would run them under Valgrind:

```bash
cd PROJECT
coverage-quest --hits build/qml-hits ctest --test-dir build
coverage-quest-report --root . --hits build/qml-hits -o build/qml.xml
```

`PROJECT` is the source folder of your project, and `build` is its build folder.

The first command runs `ctest`. Each test process gets the coverage library too, and writes the QML lines that it ran
to a `.hits` file in `build/qml-hits`. The second command reads these files and writes `build/qml.xml`, a Cobertura
report of every `.qml`, `.js` and `.mjs` file under `--root`. It prints a summary:

```
coverage-quest-report: 148 of 185 QML lines run, 6 files, build/qml.xml
```

To see the report per file:

```bash
gcovr -r . --cobertura-add-tracefile build/qml.xml --txt
```

The `.hits` files add up over runs. Delete `build/qml-hits` before a run to start from zero.

## 3. One report of C++, QML and JavaScript

Build your project with gcov coverage: add `--coverage` to the compiler and linker flags, for example with a CMake
option:

```cmake
option(ENABLE_COVERAGE "Build with gcov coverage" OFF)
if(ENABLE_COVERAGE)
    add_compile_options(--coverage -O0)
    add_link_options(--coverage)
endif()
```

Then build, run the tests and merge both parts with gcovr:

```bash
cmake -B build -DBUILD_TESTING=ON -DENABLE_COVERAGE=ON
cmake --build build
find build -name '*.gcda' -delete
rm -rf build/qml-hits
coverage-quest --hits build/qml-hits ctest --test-dir build
coverage-quest-report --root . --hits build/qml-hits -o build/qml.xml
gcovr -r . build --json build/cpp.json
gcovr -r . --json-add-tracefile build/cpp.json --cobertura-add-tracefile build/qml.xml \
    --txt --html-details build/coverage.html
```

Open `build/coverage.html` in a browser. It has one table of all files and a page per file, with the lines that never
ran in red. With gcovr 8 or later, `--html-single-page build/coverage.html` writes all of it as one page.

The C++ part is a step of its own, because gcovr runs gcov only when it gets no tracefile. Use the same `-r` folder
in both gcovr commands and in `--root`, so that the file names match.

The code that moc, rcc and qmlcachegen generate is in the build folder. To leave it out of the C++ part, put a
`gcovr.cfg` like the one of the example in your source folder.

## 4. Coverage from CMake

Instead of the commands of part 2, CMake can set up the coverage for your tests. Then a plain `ctest` collects the
QML lines:

```cmake
find_package(coverage-quest)
if(coverage-quest_FOUND)
    coverage_quest_wrap_tests(tst_qml tst_other)
    coverage_quest_add_report(qml-coverage ${PROJECT_SOURCE_DIR} ${CMAKE_BINARY_DIR}/qml.xml)
endif()
```

- `coverage_quest_wrap_tests(TEST...)` gives the named tests the coverage library. Call it in the `CMakeLists.txt`
  that defines the tests.
- `coverage_quest_add_report(TARGET ROOT OUTPUT)` adds a build target that writes the report.
- `COVERAGE_QUEST_HITS_DIR` is the folder of the `.hits` files: `build/qml-hits`, unless you set it before
  `find_package`.

CMake finds coverage-quest when its `bin` folder is in `PATH`, or with `-DCMAKE_PREFIX_PATH=$HOME/.local`. Then:

```bash
ctest --test-dir build
cmake --build build --target qml-coverage
```

## 5. Test the user interface

The tests of parts 2 to 4 reach the QML that they load. The main window, and the way the parts work together, need a
test of the whole app. `coverage-quest --steps` runs a plain text file of steps in the unchanged app: click, type,
wait for a condition, check a value, save a screenshot. The same run gives the QML coverage.

Try the demo of the counter example first:

```bash
cmake -S examples/counter -B build-counter
cmake --build build-counter
coverage-quest --steps examples/counter/tests/steps/counter.steps --shots shots build-counter/counter
```

A part of [counter.steps](../examples/counter/tests/steps/counter.steps):

```
size 320 200
waitfor counterView.value === 0
shot 01-start
click incrementButton
click incrementButton
expect counterView.value === 2
shot 02-two
```

The app quits after the last step with exit code 0, or with 1 at the first step that fails. Then write a steps file
for your app, or record one while you use the app: `coverage-quest --record my.steps APP`. Add it to CTest.
`--junit result.xml` writes the result as JUnit XML, for the CI or a test management tool such as Xray.
[steps.md](steps.md) has all steps, the CTest setup, recording, how items are found and tips.

## 6. Read the report

A line counts when it has code that runs: a binding with an expression, a function body, a signal handler. Static
values such as `width: 100` or `text: qsTr("Save")` don't count, because Qt sets them without running code. The
README lists [which lines count](../README.md#which-lines-count).

A file that no test loaded shows 0 %. That is often the most useful part of the report: a page or a dialog without a
test.

## When something is wrong

- **No `.hits` files.** The app must use Qt 6 from the same version as coverage-quest. Check that it doesn't start
  with `-qmljsdebugger`, which takes the same hook.
- **A test ends by timeout and its lines are missing.** CTest stops a test at its `TIMEOUT` with SIGKILL, and the
  hits are lost. With CMake 3.27 or later, set the test properties `TIMEOUT_SIGNAL_NAME SIGTERM` and
  `TIMEOUT_SIGNAL_GRACE_PERIOD 2`.
- **A crash loses the hits** of that process. The other tests are not affected.
- **`cannot compile FILE`.** A file under `--root` is not QML or JavaScript that Qt can read, for example a web or
  node script. Leave it out with `--exclude REGEX`, for example `--exclude '^web/'`.
- **Files of other platforms show 0 %.** A project with QML for several platforms has files that your build doesn't
  use. Leave them out with `--exclude`.
- **`more source files fit qrc:/... - skipped`.** Two files with the same name could be the one that ran, and no
  `.qrc` file under `--root` says which. Add the `.qrc` file, or leave one of the files out with `--exclude`.
- **Tests run slower.** With the library, QML runs as bytecode only. A tight JavaScript loop can be about ten times
  slower; most tests are about two times slower.
- **Valgrind or AddressSanitizer.** Put Valgrind inside: `coverage-quest valgrind ./app`. AddressSanitizer works as
  it is.
