# Description (intake, 2026-12-02)

Working name: **the framework**. Name candidate: `coverage-quest` `[user 2026-12-03]`.

Sources:

- `[user]` the request of 2026-12-02 in the mvc-demo session.
- `[mvc-demo]` the mvc-demo repository, branch `qt6-tests`.
- `[amazfish]` the `tests` branch of harbour-amazfish.
- `[qoverage]` the qoverage README (github.com/SanderVocke/qoverage).
- `[coco]` the Qt Coco QML coverage manual (doc.qt.io/coco/qml-coverage.html).
- `[qt-headers]` the Qt 6.10 private headers in the sandbox.

## What it is

An open-source way to test a Qt app and measure the coverage of C++, QML and JavaScript in one report. `[user]`

Two deliverables `[user]`:

1. **The framework**: something a project adds as easily as Valgrind or ASan.
2. **An example project** that uses all of it and shows the best practices. mvc-demo is the first candidate. `[user]`

## Vocabulary

| Term | Meaning |
|---|---|
| unit test | A C++ Qt Test or a Qt Quick Test (`tst_*.qml`) that tests one function or component. |
| scenario | One integration test of the whole app, in its own file. It drives the app and saves screenshots. `[user]` |
| collector | The part that records which QML and JS lines ran. |
| report | One coverage report of C++, QML and JS together, made with gcovr or readable by it. `[user]` |
| checks | Valgrind and ASan runs of the tests. `[user]` |

## Requirements as stated

| # | Requirement | Source |
|---|---|---|
| R1 | C++ coverage, QML coverage, JS coverage. | `[user]` |
| R2 | Output in standard formats; Cobertura at least. | `[user]` |
| R3 | One report for everything, preferably made by gcovr. | `[user]` |
| R4 | Generated files (moc, rcc, qmlcache) are not in the report by default. | `[user]` |
| R5 | QML unit tests of functions. | `[user]` |
| R6 | Integration tests of the app with screenshots, one scenario per file. | `[user]` |
| R7 | Valgrind and ASan in CI. | `[user]` |
| R8 | Test files themselves reach 100 % line coverage (every line runs; branch coverage may be lower). | `[user]` |
| R9 | The example project covers "the whole QML syntax" (Connections, Behavior, states, ...). | `[user]` |
| R10 | Integration into a project is as easy as Valgrind or ASan; a simple integration example. | `[user]` |
| R11 | Linux first. Other platforms if possible. Later Nemo Mobile. | `[user]` |
| R12 | Follow normal Linux practice; do not invent own infrastructure. | `[user]` |
| R13 | Human-readable user documentation and a progress log. | `[user]` |
| R14 | Commits in small logical steps; when there are two ways, the simple one first. | `[user]` |
| R15 | Scenarios find elements with a selector. | `[user 2026-12-03]` |

## What exists already

- **qoverage**: open source (GPL-3.0), pre-alpha, line coverage only. It rewrites the `.qml` files with qmldom and
  dumps the counts on stdout at exit, then writes Cobertura XML. It does not instrument imported `.js` files. The README
  does not mention qrc. `[qoverage]`
- **Qt Coco** (commercial): `cocoqmlscanner` rewrites `.qml` and `.js` files with counters, a tracker plugin records
  them. Same idea as qoverage, more complete. `[coco]`
- **QML engine debugger hook**: Qt has a private class `QV4::Debugging::Debugger` with `maybeBreakAtInstruction()`,
  `enteringFunction()` and `leavingFunction()`, and `ExecutionEngine::setDebugger()`. An in-process collector could
  count lines without rewriting files. Not tried yet; it is private API. `[qt-headers]`
- **C++ side**: gcov + gcovr already work in mvc-demo with a `gcovr.cfg` that drops generated files. `[mvc-demo]`
- **Screenshots**: amazfish has a screenshot test driven by a steps file and xvfb-run. `[amazfish]`

## Decision register

| Decision | Source | Reason to doubt |
|---|---|---|
| mvc-demo keeps QML in `qml.qrc`, no `qt_add_qml_module()`. | `[user]` | Qt documents qt_add_qml_module as the way; qmlcachegen and qmllint need it. A collector must handle both. |
| Report made by gcovr. | `[user]` | gcovr reads gcov data; it can merge Cobertura/JSON input, but QML lines need a format gcovr accepts. |
| Build our own framework if nothing exists. | `[user]` | Answered: new project, because the method differs (Q2, Q3). |
| The framework is a separate project; mvc-demo uses it. | `[user 2026-12-03]` | mvc-demo must stay small for teaching. |
| The collector uses the QML engine hook `QV4::Debugging::Debugger`, not rewritten files. | `[user 2026-12-03]` | Private API: may break between Qt minor versions. Proven on Qt 6.10 by the spike (Q11). |
| Qt itself is not modified. | `[user 2026-12-03]` | Rules out patches to the engine if the hook misses lines. |
| Name `coverage-quest`, hosted on GitHub. | `[user 2026-12-03]` | |
| The steps runner starts from a copy of libglacierapp `src/teststeps.cpp` and `doc/test-steps.md` (the user's code), adjusted as needed. | `[user 2026-12-24]` | Q5. |
| License LGPL-2.1-or-later. | `[user 2026-12-24]` | C4; replaces GPL-2.0-or-later and GPL-3.0-or-later. Same family as libglacierapp. |
| No code change in the app: `LD_PRELOAD` of the coverage-quest library starts steps and QML coverage. Fallback: one `CoverageQuest::attach(engine, window)` call in `main.cpp`. | `[user 2026-12-24]` | Q6. Works in the spike (2026-12-24). |
| Qt 6.10 first, other versions later. | `[user 2026-12-03]` | Nemo may need another version. |
| The collector writes Cobertura XML; gcovr merges it with the C++ data. | `[user 2026-12-03]` | gcovr's Cobertura import may lose details that its JSON format keeps. |
| Lines without real code (only brackets) are not counted, neither as run nor as missed. | `[user 2026-12-03]` | Needs the list of code lines of files that never ran (Q13). |
| WorkerScript is supported, in a later step. | `[user 2026-12-03]` | Its engine runs in another thread. |
| Language features are tested in small projects, one per feature; mvc-demo stays one demo. | `[user 2026-12-03]` | |
| Test files pass only with 100 % line coverage; no conditional skipping inside tests. | `[user 2026-12-03]` | Data-driven tests with an empty data set would still pass 100 %. |
| First release: a simple CMake example; a CMake module later. | `[user 2026-12-03]` | R10 asks for Valgrind-like ease; a copied example may drift in user projects. |
| Scenario files look like the amazfish steps files; written by hand, recorded, or generated by AI. | `[user 2026-12-03]` | The amazfish files were not read yet. |
| The qoverage tests are reused (GPL-3.0-only files kept as they are) and improvements go back upstream. | `[user 2026-12-03]` | Mixed licenses in one repository (C3, C4). |
| Scenarios select elements by `objectName` first; the syntax leaves room for more selector kinds. | `[user 2026-12-03]`, `[claude]` | The user was not sure; other kinds may matter more for recorded or AI-written scenarios. |
