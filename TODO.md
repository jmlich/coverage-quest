# To do

Everything that was asked for and is not done yet. Not in order of priority.

## Collector

- [ ] Code lines of files that never ran (Q13): compile without running, read the line table, drop bracket-only lines.
- [ ] Write Cobertura XML; merge with the C++ part in one gcovr report.
- [ ] Leave generated files out of the report by default.
- [ ] WorkerScript (its own engine in another thread).
- [ ] Qt versions other than 6.10 (Nemo).
- [ ] Other platforms than Linux.

## Tests of the framework

- [ ] The full QML feature list from the Qt documentation, one small project per feature.
- [ ] Reuse the qoverage tests (keep GPL-3.0-only, SPDX headers); contribute improvements back.

## Integration into user projects

- [ ] Simple CMake example in the user documentation.
- [ ] CMake module (`find_package(coverage-quest)`).
- [x] Spike: `LD_PRELOAD` plus a debug connector plugin hooks every engine (Q6).
- [ ] Exclude Qt's own QML (`qrc:/qt-project.org/`) from the report by default.
- [ ] Integration example on mvc-demo.

## Example project

- [ ] C++ coverage, Valgrind and ASan in CI.
- [ ] QML unit tests; `tst_*` files reach 100 % line coverage.
- [ ] Scenario files like the harbour-amazfish steps files, with element selectors (Q16: objectName first, more kinds later); screenshots from the console first, then in GitHub CI (Q9). GitLab (artifacts and JUnit
      attachments) later.

## Documentation

- [ ] User documentation, readable without knowing the internals.
- [ ] Keep PROGRESS.md up to date.
