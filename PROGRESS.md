# Progress

Short log for the maintainers and for the next work session. Newest first.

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
