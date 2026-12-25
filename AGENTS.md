# Notes for AI agents and reviewers

coverage-quest measures QML and JavaScript line coverage of an unchanged Qt app. A library preloaded with
`LD_PRELOAD` hooks the QML engine debugger and writes `.hits` files; `coverage-quest-report` turns them into Cobertura
XML. The same library runs and records UI steps files. Start with [README.md](README.md), then
[doc/user-guide.md](doc/user-guide.md) and [doc/steps.md](doc/steps.md).

## Build and test

```bash
cmake -S . -B build -G Ninja -DBUILD_TESTING=ON
cmake --build build
ctest --test-dir build -j4 --output-on-failure
```

Each check below needs its own build folder:

| Option | What it adds |
|---|---|
| `-DCOVERAGE_QUEST_SANITIZE=ON` | ASan and UBSan; ctest sets the sanitizer options and `tests/lsan.supp`. |
| `-DCOVERAGE_QUEST_VALGRIND=ON` | Tests under Valgrind (`ctest -L valgrind`); suppressions in `tests/valgrind/`. |
| `-DCOVERAGE_QUEST_COVERAGE=ON` | The coverage report of coverage-quest itself: the target `coverage-report`. |

A change to `src/` passes the normal suite and the ASan suite. Run the Valgrind subset too when the change touches
memory handling, threads or the recorder window. GitHub CI runs all of them (`.github/workflows/ci.yml`).

## Layout

- `src/`: the preloaded library (`preload.cpp`, `linecollector.cpp`, `teststeps.cpp`, `steprecorder.cpp`,
  `RecorderPanel.qml`), the report tool (`report.cpp`, `codelines.cpp`), the wrapper script (`coverage-quest.in`) and
  the CMake package (`coverage-quest-config.cmake.in`).
- `tests/features/`: one folder per QML feature. A `// hit` or `// miss` comment marks a line that must be run or
  missed; `markercheck` compares the report with the markers.
- `tests/steps`, `tests/steps-more`, `tests/record`: the steps runner and the recorder.
- `examples/counter`: the demo for users; the docs refer to it.
- `spec/`: the requirements and the decisions with their reasons. `TODO.md` is the to-do list, `PROGRESS.md` the log.

## Project decisions

- Linux and Qt 6.10 for now. The library uses private Qt API (`QV4::`, `QQmlComponentPrivate`, `qpa/`); keep each use
  small and in one place, so that other Qt versions stay possible.
- The app is not changed and not rebuilt for coverage. Anything that needs a change in the app goes to the docs as a
  limit.
- Code that coverage-quest itself adds to the app (the recorder window, `qrc:/coverage-quest/`) is never in the
  app's report.
- The report format is Cobertura, so gcovr merges it with the C++ coverage.
- A line without code (only brackets, static values) is neither run nor missed. See Q13 in `spec/open-questions.md`.
- License LGPL-2.1-or-later; each source file starts with an SPDX line.

## Every change

- Comes with a test. A new QML feature gets a fixture in `tests/features/` with markers; a new step gets a steps file
  and a CMake test that checks the output, also for the failure.
- Updates the user docs: `doc/steps.md` for steps (its table and its Limits), `doc/user-guide.md` or `README.md` for
  the rest. Keep the docs short.
- Keeps user-visible strings of `RecorderPanel.qml` in `qsTr()`; the target `update_translations` runs lupdate on
  `src/i18n/`.
- Tests use no absolute paths of a machine; use CMake variables.

## Review

Review C++ and QML with the Qt agent skills from
[TheQtCompanyRnD/agent-skills](https://github.com/TheQtCompanyRnD/agent-skills):

- [qt-cpp-review](https://doc.qt.io/agentictools/skills/qt-cpp-review/) for `.cpp` and `.h` files.
- [qt-qml-review](https://doc.qt.io/agentictools/skills/qt-qml-review/) for `.qml` files.

The project decisions above win over a skill rule. Also check:

- C++ is in the WebKit style of clang-format: `git diff -U0 | clang-format-diff -p1 -style=WebKit` prints nothing.
  The repository has no `.clang-format`.
- Lines are at most 120 columns. Code stays readable for a beginner; comments are short and in plain English.
- The tests pass in the normal and the ASan build, and print no new QML warnings.

## Commits

- One logical change per commit, small enough to review. Each commit builds and passes the tests.
- A subject line in the imperative and a body that says why, so that the commit could go upstream as it is.
