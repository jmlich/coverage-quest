# Spec: Qt test and coverage framework

Interview with the user, in three phases: intake, grilling, consolidation.

- [description.md](description.md) - what it is, vocabulary, requirements, what exists, decision register.
- [open-questions.md](open-questions.md) - questions and challenges with status.

## Where we stopped

2026-12-03: the user wants to stay with the description for now; the implementation comes later.

Answered: Q1-Q4, Q7 (Qt 6.10 first), Q11 (spike works), Q12, Q13 and Q15 (what not to count), Q14 (WorkerScript
later). Partly answered: Q8, Q9.

Also answered 2026-12-03: Q10 (100 % of `tst_*`), Q6 (CMake example first), Q5 (amazfish-like steps files), C3
(reuse qoverage tests).

Still open, in the order to ask:

1. Intake: read `tests/screenshots.steps` and `test-steps.md` from harbour-amazfish (not mounted in this sandbox).
2. Q13 - try the proposed method in the spike, then show the result.
3. C4 - GPL-2.0-or-later or LGPL-2.1-or-later.
4. Q8, Q9 - the full feature list from the Qt docs; GitLab support.

Q16: `objectName` first, more selector kinds later.

Deferred work is in [../TODO.md](../TODO.md).
