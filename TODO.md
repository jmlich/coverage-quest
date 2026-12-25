# To do

Everything that was asked for and is not done yet. Not in order of priority.

## Collector

- [x] Code lines of files that never ran (Q13): compile without running, read the line table, drop bracket-only lines.
- [x] Write Cobertura XML; merge with the C++ part in one gcovr report.
- [x] Leave generated files out of the report by default (gcovr.cfg for C++; the QML report reads sources only).
- [x] WorkerScript (its own engine in another thread).
- [ ] Qt versions other than 6.10 (Nemo).
- [ ] Other platforms than Linux.

## Tests of the framework

- [x] The full QML feature list from the Qt documentation, one small project per feature (spec/qml-features.md).
- [x] Fixtures for C++ types in QML (`QML_ELEMENT`, `Q_INVOKABLE`) and context properties (tests/cpptypes).
- [x] QML created from strings (`Qt.createQmlObject`): left out of the report, also when its URL names a real file.
- [ ] Reuse the qoverage tests (keep GPL-3.0-only, SPDX headers); contribute improvements back.

## Integration into user projects

- [x] Simple CMake example in the user documentation (examples/counter).
- [x] CMake module (`find_package(coverage-quest)`): imported commands, `coverage_quest_wrap_tests`, a report target.
- [x] Spike: `LD_PRELOAD` plus a debug connector plugin hooks every engine (Q6).
- [x] Exclude Qt's own QML (`qrc:/qt-project.org/`) from the report by default.
- [x] Integration example on mvc-demo: branch coverage-quest there (option MVC_DEMO_QML_COVERAGE, UI steps test).
- [ ] Run the mvc-demo UI steps test with the real QtLocation; it ran only with a stub map.

## Example project

- [x] Valgrind and ASan with coverage-quest from the console (README; valgrind_basic test).
- [ ] C++ coverage, Valgrind and ASan in GitHub CI.
- [ ] GitHub CI that checks that coverage-quest works; one job gives the coverage report of the example.
- [x] QML unit tests; `tst_*` files reach 100 % line coverage (examples/counter).
- [x] Scenario files like the harbour-amazfish steps files, with element selectors (Q16: objectName first, more kinds later); screenshots from the console first (done), then in GitHub CI (Q9, todo). GitLab (artifacts and JUnit
      attachments) later.
- [x] Record mode: `coverage-quest --record FILE APP` writes the clicks and keys of a manual session as a steps file;
      `--steps FILE` replays it (spec R6: scenarios are written by hand, recorded, or generated).
- [x] Interactive recorder: define all steps while using the app, also waitfor (a page is loaded), expect, shot and
      zoom; the runner needs zoom steps too. The steps are shown in a list view; insert, remove and edit each step
      and its arguments by hand. Replay recorded steps interactively: step by step, see where it fails, fix the step.
- [x] The recorder window lists the step files of a folder to switch between them. One step file is one test scenario,
      as one test of Jira Xray.
- [x] A step that runs an external command, e.g. a bash script that puts the OS into a known state.
- [x] Test results as JUnit XML (ctest and the steps): `--junit FILE` of the runner, `ctest --output-junit`.
- [ ] A summary of the JUnit results in GitHub CI (job summary, artifacts): written, check it on the first GitHub run.
- [x] The tests of coverage-quest itself run with ASan/UBSan (`-DCOVERAGE_QUEST_SANITIZE=ON`) and under Valgrind
      (`-DCOVERAGE_QUEST_VALGRIND=ON`, `ctest -L valgrind`).
- [ ] Check the test-asan and test-valgrind jobs on GitHub.
- [x] i18n of the recorder window (qsTr, src/i18n, Czech).
- [ ] i18n of the messages of the runner and the report, if testers need it; their logs are parsed by CI now.
- [x] A coverage report of coverage-quest itself (C++ by gcov, the QML of the recorder window):
      `-DCOVERAGE_QUEST_COVERAGE=ON`, the `coverage-report` target.
- [ ] Check the self-coverage job on GitHub (job summary, the HTML artifact).
- [ ] Coverage change and added tests in GitHub CI, as GitLab shows them in a merge request: open. Not GitHub Code
      Quality (it needs a repository owned by an organization, the user does not want to move it).

## Documentation

- [x] User documentation, readable without knowing the internals (README.md, doc/steps.md).
- [ ] Keep PROGRESS.md up to date (last: 2026-12-25).
