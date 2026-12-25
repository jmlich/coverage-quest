# Counter example

A small Qt Quick app with every kind of test that coverage-quest works with, and one coverage report of all of them.
Use it to try coverage-quest, and as a template for your own project.

The app counts clicks up to a limit. Its **Remove** button has no test on purpose, so the report shows missed lines in
C++, QML and JavaScript.

| File | What it is |
| --- | --- |
| `counter.h`, `counter.cpp` | `Counter`, a C++ type for QML |
| `main.cpp` | Registers `Counter` and loads `main.qml` from `qml.qrc` |
| `main.qml`, `CounterView.qml` | The window and the view with the buttons |
| `format.js` | A JavaScript helper for the label |
| `tests/tst_counter.cpp` | Qt Test of `Counter` |
| `tests/qml/tst_CounterView.qml` | Qt Quick Test of `CounterView.qml` |
| `tests/steps/counter.steps` | UI test of the whole app (see [doc/steps.md](../../doc/steps.md)) |
| `tests/CMakeLists.txt` | The three tests, with the QML coverage from `find_package(coverage-quest)` |
| `coverage.sh` | Builds, runs the tests and writes the report |
| `gcovr.cfg` | Leaves the code that moc, rcc and qmlcachegen generate out of the C++ part |

## Run the UI test and watch it

The UI test needs no test framework: the app runs the steps itself. Build the app, then run it with the steps in a
window:

```bash
cmake -S examples/counter -B build-counter
cmake --build build-counter
coverage-quest --steps examples/counter/tests/steps/counter.steps --shots shots build-counter/counter
```

The app clicks through the steps and quits. It prints each step and `test steps: PASS`, and saves three screenshots in
`shots/`. To run it without a screen, as in a CI, set `QT_QPA_PLATFORM=offscreen`.

To record your own steps, run `coverage-quest --record my.steps build-counter/counter`, click in the app and close it.

## The coverage report

`coverage.sh` builds with gcov coverage, runs all tests and prints the report of C++, QML and JavaScript. It also
writes the HTML report `build-coverage/coverage.html`. coverage-quest must be in `PATH`, or its install prefix in
`CMAKE_PREFIX_PATH`; gcovr must be in `PATH`.

```bash
examples/counter/coverage.sh
```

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

The missed lines are the **Remove** button (`CounterView.qml` 40-42, `Counter::decrement()`, `emptyMessage()` in
`format.js`) and the error return of `main.cpp` when the QML does not load.
