# Open questions

Status: `open`, `answered` or `parked`.

## Questions

| # | Question | What turns on it | Status |
|---|---|---|---|
| Q1 | Is the framework a separate project, with mvc-demo as its example, or does it start inside mvc-demo? | Where the code and this spec live; repo, license, name. | answered 2026-12-03: separate project; mvc-demo is a user of it. Consequence: the spec moves to the new repo; name and license still open (Q12). |
| Q2 | How does the collector get QML/JS line hits: rewrite the source files (qoverage, Coco) or an in-process engine hook (`QV4::Debugging::Debugger`)? | Whole architecture; qrc and qmlcachegen support; Qt version coupling. | answered 2026-12-03: engine hook. Constraint: Qt itself is not modified. Consequences: uses private Qt headers (distro `*-private-devel` packages), so it builds per Qt minor version; must prove that the hook sees every line without patching Qt (Q11). |
| Q3 | Contribute to qoverage, or start a new tool? | License (GPL-3.0), language (Python), effort. | answered by Q2: new tool; qoverage rewrites files, the hook does not. qoverage stays a reference for the Cobertura output. |
| Q4 | In which format does the collector write, so that gcovr merges it into one report (gcovr JSON, Cobertura, or gcov text)? | R3. | open |
| Q5 | How is a scenario file written: a QML file, a steps file like amazfish, or a script? | R6, how easy scenarios are to write. | open |
| Q6 | How does a user add it to a project: a CMake package (`find_package`), a CMake module to copy, a wrapper command like `valgrind ./app`? | R10. | open |
| Q7 | Which Qt versions: only Qt 6 (which minor), or Qt 5 too (Nemo)? | Q2: the private API differs between versions. | partly answered 2026-12-03: Qt 6.10 first. Other versions later. |
| Q8 | What does "the whole QML syntax" mean for the example: a list of language features to cover, and in which project? | R9; mvc-demo should stay small for teaching. | open |
| Q9 | Where do screenshots show: GitHub, GitLab, or both? | CI files and artifact format. | open |
| Q11 | Before more design: build a small spike that proves the hook counts QML and JS lines on an unmodified Qt 6.10? | If it fails, Q2 must be reopened. | answered 2026-12-03: yes, and cover all QML language features from the Qt documentation: small projects, one per feature; mvc-demo stays one demo. qoverage tests may be used. |
| Q12 | Name, license and host of the new project. | Where the spec and code live; Q9. | answered 2026-12-03: `coverage-quest` (`quest` dropped: too generic), GPL-2.0-or-later "or something like this", GitHub. See C3, C4. |
| Q10 | R8 was not clear to the user. Restate it in plain words and confirm or drop it. | Report filters, test style rules. | open |

## Challenges

| # | Inherited decision | Doubt | Status |
|---|---|---|---|
| C1 | "Build a new framework if none exists." | qoverage exists and is small; is a new project better than a contribution? | answered by Q2: different method, so a new project. |
| C2 | "One report made by gcovr." | gcovr is a gcov tool; the QML part may fit better as a second input than as gcovr's own data. | open |
| C3 | qoverage tests may be copied in. | qoverage is GPL-3.0-only; its files cannot become GPL-2.0-or-later. Copying them makes the project GPL-3.0 as a whole, or they stay in a separate folder under their own license. | open |
| C4 | GPL-2.0-or-later. | The collector is loaded into the app under test. A GPL collector is fine for test binaries that are not distributed, but some companies avoid GPL tools; LGPL-2.1-or-later is the alternative if this matters. | open |
