# Progress

Short log for the maintainers and for the next work session. Newest first.

## 2026-12-25

- Record mode: `--record FILE` writes clicks, holds, drags, keys, wheel turns and pinches as steps. A recorder window
  next to the app lists the steps files of the folder, shows the steps in an editable list, adds `waitfor` and
  `expect` from a picked item, and replays step by step or to the end; a failed step is fixed in place.
- New steps: `wheel`, `pinch`, `run` (bash in the folder of the steps file, without coverage-quest in its environment).
  JUnit results: `--junit FILE`.
- Hits: `Qt.createQmlObject` code is left out; WorkerScript code is collected.
- Own checks: ASan/UBSan (`COVERAGE_QUEST_SANITIZE`), Valgrind (`COVERAGE_QUEST_VALGRIND`, `ctest -L valgrind`) and an
  own coverage report (`COVERAGE_QUEST_COVERAGE`, 93 %). GitHub CI runs all of them, with a JUnit job summary;
  failed tests are error annotations, because job logs need admin rights.
- i18n of the recorder window (Czech). The translator is installed in record mode only: a later language change
  re-evaluates the qsTr of the app and changes its coverage.
- mvc-demo: branch `coverage-quest` with the option `MVC_DEMO_QML_COVERAGE` and a UI steps test (93 % QML).
- Found: a pinch needs touch events through `QWindowSystemInterface`, one move per frame, and a first move past the
  drag threshold, or `PinchHandler` gets a wrong scale.
- Found: the `run` command got `LD_PRELOAD`; under ASan, ASan caught the crash of the command.
- Found: with gcc 13 (GitHub runner) ASan crashes in a preloaded program built without it, as cmake.
- Found: the Qt 6.10 use-after-free in `QV4::Function` has more stack frames in the Qt of install-qt-action.
- Decided: no GitHub Code Quality coverage; it needs a repository owned by an organization.

## 2026-12-24 (implementation)

- `coverage-quest` (wrapper, `LD_PRELOAD`), `libcoverage-quest.so` (debug connector, line collector, steps runner)
  and `coverage-quest-report` (Cobertura) work from the console. All CTest tests pass: 28 QML feature fixtures through
  an app with no coverage code, qrc and QML module apps, the steps runner, and the counter example with one gcovr
  report of C++, QML and JavaScript.
- The report compiles each file with the qmlcachegen compiler in debug mode (`qCompileQmlFile`), without imports, so
  files with app-registered types compile too. Its lines match the lines of the engine in all fixtures.
- Found: a binding to one enum value is compiled but never runs (Qt makes it a constant); the report drops it.
- Found: `TestCase` is `visible: false`; mouse clicks need `visible: true` on it.
- Found: `Qt.createQmlObject` hits go to a URL made from its third argument; they are not in the report.
- The steps runner is the libglacierapp one with `size` and the shot command of harbour-amazfish.

## 2026-12-24

- Q13 in the spike: each `.qml`, `.js` and `.mjs` file is compiled without running it; the line tables of its
  functions give the code lines; bracket-only lines are dropped. Files that never ran show 0 %. A marker on a line
  without code fails the test. Private API used: `QQmlComponentPrivate`, `QV4::Script::createFromFileOrCache`,
  `ExecutionEngine::compileModule`. `QQmlScriptBlob::scriptData()` is not exported, so the type loader is not used.
- Decided: license LGPL-2.1-or-later (C4); hook by `LD_PRELOAD`, `attach()` as fallback (Q6); console first, then
  GitHub CI (Q9); feature list in `spec/qml-features.md` (Q8).
- Q6 in the spike: `LD_PRELOAD=libcoverage-quest-preload.so COVERAGE_QUEST_OUTPUT=FILE app` collects QML lines in
  an unchanged app, also in the mvc-demo `tst_qml`. The library calls `QQmlDebuggingEnabler::enableDebugging()`,
  `setServices()` and `startDebugConnector()` from `Q_COREAPP_STARTUP_FUNCTION`; its connector is a static plugin in
  the same `.so`. Found: `removeEngine()` comes before `Component.onDestruction`, so the collector writes its hits
  in its destructor.
- Found: Qt 6.10 does not parse `virtual` and `final` properties (Qt 6.11).

## 2026-12-03

- Spike in `spike/`: a `QV4::Debugging::Debugger` subclass counts lines on unmodified Qt 6.10. 9 CTest tests pass:
  7 fixture folders, the same fixture from qrc, and a QML module whose typed functions qmlcachegen compiled to C++.
- Found: `pauseAtNextOpportunity()` must return true, or the engine never calls `maybeBreakAtInstruction()`.
- Found: with a debugger set the engine runs bytecode, also for functions compiled to C++. Coverage runs are slower.
- Found: static values (`label: "text"`) have no code and no line to count.
- Not done: executable lines of files that never ran (Q13), output format (Q4). WorkerScript (Q14) is planned for a later step.
- Decided: lines with only brackets are not counted (Q13, Q15).

## 2026-12-02

- Interview started; see `spec/`.
