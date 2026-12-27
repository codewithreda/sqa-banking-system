# 4. Process, regression and defects

Author: Eren

## Process

We used Kanban with a GitHub Projects board: Todo, In Progress, Code Review, Testing and Done, with limits of
4, 2 and 3 cards for the middle columns. A card is done only after code, review, tests and documentation.
Every change reached `main` through a pull request that another member approved.

From Extreme Programming we used frequent integration, automated tests, code review and pair programming.
The sessions are listed in `docs/pairing_log.md`.

| Member | Contribution |
|---|---|
| Eren | validation and file_io modules, test runner, random and loop tests, regression demo |
| Emin | transaction module, integration and boundary tests, data flow analysis |
| Feyza | account module, acceptance tests, traceability matrix, control flow graphs |
| Ruken | project skeleton, session and main modules, system tests, coverage analysis |

## Regression testing

`make regression-demo` changes one requirement in a separate copy: owner names may have 25 characters instead
of 20. Before the tests were updated, only BV-02, RT-01 and UT-V14 failed, and all of them test name length.
After the update the whole suite passed. The submitted program still uses the specified limit.

## Defects

`docs/defects.md` lists the defects we found, their fixes and the tests that reproduce them.
