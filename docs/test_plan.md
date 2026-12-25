# Test Plan

Reviewed by the whole team. Run everything with `make test`; `docs/rtm.csv` links the rules to the tests.

## Main risks

| Risk | How we test it |
|---|---|
| Rounding or overflow in money | Unit tests of `parse_amount`, balances at 0.00 and 99,999.99 |
| Fee forgotten in a balance check | Balances one kurus below and at amount + fee, for SP and NP |
| Limit checked per command, not per session | Several commands that add up to the limit |
| Rejected command changes data | Compare both CSV files after each rejection |
| Transfer updates only one account | Integration test of both balances and both counts |
| Damaged or missing accounts file | One test per invalid record type; files must stay untouched |

## Levels

| Level | Scope | Input data |
|---|---|---|
| Unit | Single C functions, `tests/unit/` | Values in the test code |
| Integration | Modules together without the console, `tests/integration/` | Small CSV file |
| System | Whole sessions through the console, `tests/system/` | CSV files and typed lines |
| Acceptance | One customer and one admin scenario, `tests/acceptance/` | Section 4.3 and an admin equivalent |

## Techniques and completion criteria

| Technique | Selection | Complete when |
|---|---|---|
| Functionality | Split each FR, GR and FS into rules | Every rule has at least one test in the RTM |
| Equivalence partitioning | One value per valid and invalid class | Every class is used |
| Boundary values | Just below, at, just above | Every numeric and length limit is covered |
| Shotgun | At least 100 sessions, fixed seed | All agree with an independent model |
| Output | Partition messages, records, history | Every error code reachable by input is seen |
| White box | gcov results, then add missing tests | Every gap is covered or explained |
| Data flow | Two variables in `process_transfer` | All five criteria are reported |
| Mutation | 12 mutants, 3 per member | Every survivor is killed or explained |

Expected results are written from the requirements before a test is run, never copied from program output.
Each test starts from fresh files. A failing test stays in the suite after its defect is fixed.

## Gray box selection

Knowledge of the modules influenced these tests:

- `transaction.c` reads the session totals, so the limit tests use two accounts of the same owner.
- `file_io.c` saves accounts from an array in number order, so one test starts from an unsorted file.
- `session.c` doubles the history array when it is full, so one test adds 40 records.
