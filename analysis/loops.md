# Loop coverage

Author: Eren. Tests: `tests/unit/test_loops.c` and `tests/unit/test_validation_file_io.c`.

Selection: one test for zero, one, two and many iterations of each loop.
Complete when every feasible number of iterations has run.

## Loop 1: `read_line`, `while (c != EOF && c != '\n')`

One iteration handles one character before the line ending.

| Iterations | Input | Test |
|---|---|---|
| 0 | Line break only | LP-01 |
| 1 | `a` | LP-02 |
| 2 | `ab` | LP-03 |
| Many | `withdrawal` (10 characters) | LP-04 |

## Loop 2: `load_accounts`, `while (error == OK)`

One iteration reads one line. A valid file needs one extra iteration, which finds the end of the file.

| Iterations | Input | Test |
|---|---|---|
| 0 | Bad header, so `error` is not `OK` before the loop | UT-F07 |
| 1 | Header only | LP-05 |
| 2 | One record | LP-06 |
| 3 | Two records | LP-07 |
| Many | 50 records | LP-08 |

A valid file can never give zero iterations, because the loop itself detects the end of the file.

## Result

All planned iteration counts ran for both loops. There are no gaps.
