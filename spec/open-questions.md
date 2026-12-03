# Open questions

Status: `open`, `answered` or `parked`.

## Questions

| # | Question | What turns on it | Status |
|---|---|---|---|
| Q1 | Is the framework a separate project, with mvc-demo as its example, or does it start inside mvc-demo? | Where the code and this spec live; repo, license, name. | answered 2026-12-03: separate project; mvc-demo is a user of it. Consequence: the spec moves to the new repo; name and license still open (Q12). |
| Q2 | How does the collector get QML/JS line hits: rewrite the source files (qoverage, Coco) or an in-process engine hook (`QV4::Debugging::Debugger`)? | Whole architecture; qrc and qmlcachegen support; Qt version coupling. | answered 2026-12-03: engine hook. Constraint: Qt itself is not modified. Consequences: uses private Qt headers (distro `*-private-devel` packages), so it builds per Qt minor version; must prove that the hook sees every line without patching Qt (Q11). |
| Q3 | Contribute to qoverage, or start a new tool? | License (GPL-3.0), language (Python), effort. | answered by Q2: new tool; qoverage rewrites files, the hook does not. qoverage stays a reference for the Cobertura output. |
| Q4 | In which format does the collector write, so that gcovr merges it into one report (gcovr JSON, Cobertura, or gcov text)? | R3. | answered 2026-12-03: Cobertura XML. gcovr 7.2 merges it (`--cobertura-add-tracefile`); then gcovr does not run gcov, so the C++ part is first saved with `gcovr --json`. |
| Q5 | How is a scenario file written: a QML file, a steps file like amazfish, or a script? | R6, how easy scenarios are to write. | answered 2026-12-03: like `tests/screenshots.steps` and `test-steps.md` in harbour-amazfish (not in this sandbox yet; read them in the next intake). Scenarios are written by hand, recorded, or generated with an AI assistant, so the format must be easy for all three. |
| Q6 | How does a user add it to a project: a CMake package (`find_package`), a CMake module to copy, a wrapper command like `valgrind ./app`? | R10. | answered 2026-12-03: a simple CMake example in the docs is enough for the first release. A CMake module (`find_package`) comes later (TODO.md). |
| Q7 | Which Qt versions: only Qt 6 (which minor), or Qt 5 too (Nemo)? | Q2: the private API differs between versions. | partly answered 2026-12-03: Qt 6.10 first. Other versions later. |
| Q8 | What does "the whole QML syntax" mean for the example: a list of language features to cover, and in which project? | R9; mvc-demo should stay small for teaching. | partly answered 2026-12-03 (with Q11): small projects, one per feature (the spike fixtures); mvc-demo stays one demo. Open: the full feature list from the Qt docs. |
| Q9 | Where do screenshots show: GitHub, GitLab, or both? | CI files and artifact format. | partly answered by Q12: the project is on GitHub. Open: GitLab support for user projects (artifacts, JUnit attachments). |
| Q11 | Before more design: build a small spike that proves the hook counts QML and JS lines on an unmodified Qt 6.10? | If it fails, Q2 must be reopened. | answered 2026-12-03: yes, and cover all QML language features from the Qt documentation: small projects, one per feature; mvc-demo stays one demo. qoverage tests may be used. Result 2026-12-03: the hook works on unmodified Qt 6.10 for bindings, signal handlers, Connections, JS statements, generators, classes, promises, imported .js (with and without .pragma library), .mjs, inline components, Loader, Repeater, states, transitions, Timer, qrc, and QML modules with C++-compiled functions (the engine runs bytecode while a debugger is set). See `spike/`. |
| Q12 | Name, license and host of the new project. | Where the spec and code live; Q9. | answered 2026-12-03: `coverage-quest` (`quest` dropped: too generic), GPL-2.0-or-later "or something like this", GitHub. See C3, C4. |
| Q10 | R8 was not clear to the user. Restate it in plain words and confirm or drop it. | Report filters, test style rules. | answered 2026-12-03: yes. Passing condition: the `tst_*` files reach 100 % line coverage. Tests must not skip parts with conditions such as `if (argv[1])`; checks are one-line macros (QVERIFY, QCOMPARE, compare()). |
| Q13 | Which lines count as executable, so that a file that never ran shows 0 % and not "no data"? | The coverage percentage; files never loaded. | partly answered 2026-12-03: lines with only brackets are not counted. The user is not sure about the method; Claude proposes one and tests it in the spike: compile each file without running it, take the statement lines from the compiled line table, drop bracket-only lines. |
| Q14 | WorkerScript runs in its own engine in another thread; the spike does not collect it. Support it, or document it as a gap? | Completeness of R1. | answered 2026-12-03: support it, in a later step (not the first release). |
| Q15 | Closing-brace lines of functions are counted as run (the engine reports them on return). Keep, or drop them from the report? | How the report looks next to gcov. | answered 2026-12-03: drop them; same rule as Q13. |
| Q16 | How does a scenario select an element: `objectName`, the QML `id`, type plus property (like `Button` with `text: "OK"`), or the accessibility name (`Accessible.name`)? | R15; what app authors must add to their QML; whether scenarios survive UI changes and translations. | open |

## Challenges

| # | Inherited decision | Doubt | Status |
|---|---|---|---|
| C1 | "Build a new framework if none exists." | qoverage exists and is small; is a new project better than a contribution? | answered by Q2: different method, so a new project. |
| C2 | "One report made by gcovr." | gcovr is a gcov tool; the QML part may fit better as a second input than as gcovr's own data. | answered by Q4: gcovr merges Cobertura from the collector, so one gcovr report works. |
| C3 | qoverage tests may be copied in. | qoverage is GPL-3.0-only; its files cannot become GPL-2.0-or-later. Copying them makes the project GPL-3.0 as a whole, or they stay in a separate folder under their own license. | answered 2026-12-03: reuse the qoverage tests, contribute improvements back later. Consequence: the copied files keep GPL-3.0-only and their copyright, in their own folder with SPDX headers; the repository has mixed licenses. |
| C4 | GPL-2.0-or-later. | The collector is loaded into the app under test. A GPL collector is fine for test binaries that are not distributed, but some companies avoid GPL tools; LGPL-2.1-or-later is the alternative if this matters. | open |
