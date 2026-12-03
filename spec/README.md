# Spec: Qt test and coverage framework

Interview with the user, in three phases: intake, grilling, consolidation.

- [description.md](description.md) - what it is, vocabulary, requirements, what exists, decision register.
- [open-questions.md](open-questions.md) - questions and challenges with status.

## Where we stopped

2026-12-03: the user wants to stay with the description for now; the implementation comes later.

Answered: Q1-Q4, Q7 (Qt 6.10 first), Q11 (spike works), Q12, Q13 and Q15 (what not to count), Q14 (WorkerScript
later). Partly answered: Q8, Q9.

Still open, in the order to ask:

1. Q10 - is the restated R8 right (test files reach 100 % line coverage; checks as one-line macros)?
2. Q6 - how a user adds the framework to a project (CMake package, copied module, wrapper command).
3. Q5 - how a scenario file is written.
4. Q13 - method for the code lines of files that never ran (proposal in the table, try it in the spike).
5. C3, C4 - qoverage tests under GPL-3.0; GPL or LGPL.
6. Q8, Q9 - the full feature list; GitLab support.
