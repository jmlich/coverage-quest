# Spec: Qt test and coverage framework

Interview with the user, in three phases: intake, grilling, consolidation.

- [description.md](description.md) - what it is, vocabulary, requirements, what exists, decision register.
- [open-questions.md](open-questions.md) - questions and challenges with status.
- [qml-features.md](qml-features.md) - the QML features to cover, from the Qt docs (Q8).

## Where we stopped

2026-12-03: the user wants to stay with the description for now; the implementation comes later.

Answered: Q1-Q4, Q7 (Qt 6.10 first), Q11 (spike works), Q12, Q13 and Q15 (what not to count), Q14 (WorkerScript
later). Answered 2026-12-24: Q8 (list from the Qt docs, [qml-features.md](qml-features.md)). Partly
answered: Q9.

Also answered 2026-12-03: Q10 (100 % of `tst_*`), Q6 (CMake example first), Q5 (amazfish-like steps files), C3
(reuse qoverage tests).

Still open, in the order to ask:

1. Q5 - the amazfish steps library is read (2026-12-24); decide how it moves into coverage-quest.
2. Q13 - try the proposed method in the spike, then show the result.
3. C4 - GPL-2.0-or-later or LGPL-2.1-or-later.
4. Q9 - GitLab support.

Q16: `objectName` first, more selector kinds later.

Deferred work is in [../TODO.md](../TODO.md).
