# 3. Testing and mutation

Author: Emin

`make test` builds the program, prepares new files for every test, runs all tests and compares console and
CSV output with the expected results. The last run had 391 checks and no failures (`evidence/test_log.txt`).

| Technique | How tests were selected | Where |
|---|---|---|
| Unit | Each public function of a module | `tests/unit/` |
| Integration, gray box | Data that passes between modules | `tests/integration/` |
| System | Whole sessions, both files, early end of input | `tests/system/test_sessions.py` |
| Acceptance | Section 4.3 and an admin equivalent | `tests/acceptance/` |
| Equivalence, boundary, output | One value per class; below, at and above each limit | `tests/system/test_boundaries.py` |
| Shotgun | 200 random sessions, seed 20261225, compared with an independent model | `tests/system/test_random.py` |
| Data flow | `error` and `new_source` in `process_transfer`, all five criteria | `analysis/data_flow.md` |

## Mutation testing

Every member created one value, one decision and one statement mutant: 12 in total. Each mutant changes one
place in the same original program.

| Run | Valid (M) | Equivalent (E) | Killed (K) | Score |
|---|---|---|---|---|
| Initial | 12 | 1 | 10 | 10 / 11 = 90.91% |
| Final | 12 | 1 | 11 | 11 / 11 = 100% |

M-R1 is equivalent: it changes only the first size of the history array, which grows when needed, so the
output is the same for every input. M-E2 survived the first run because no test used a transaction count with
18 digits. We added UT-F13, which kills it. The changes and results are in `evidence/mutants/`.
