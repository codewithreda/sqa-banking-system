# Data flow coverage: `process_transfer`

Author: Emin. File: `src/transaction.c`. Line numbers refer to the submitted version.
Tests: `tests/unit/test_transaction.c`.

Variables: `error` has three definitions, `new_source` has one.
A P-Use is covered when both outcomes of its condition have run.

## Definitions and uses

| Variable | Definition | P-Use | C-Use |
|---|---|---|---|
| `error` | D1, line 83: result of `check_initiator` | line 84 | line 85 |
| `error` | D2, line 87: result of `check_target` | line 88 | line 89 |
| `error` | D3, line 91: result of `session_check_limit` | line 92 | line 93 |
| `new_source` | D4, line 97: balance after amount and fee | line 99 | line 109 |

Each path below is definition-clear: no other definition of the variable lies between the two lines.
D1 cannot reach lines 88 to 93, because line 87 defines `error` again. D2 cannot reach lines 92 and 93
for the same reason. These pairs are infeasible, not untested.

## Pairs and tests

| Pair | Path | Test |
|---|---|---|
| D1, P-Use true and C-Use | 83, 84, 85 | UT-T14 |
| D1, P-Use false | 83, 84, 87 | UT-T04 |
| D2, P-Use true and C-Use | 87, 88, 89 | UT-T15 |
| D2, P-Use false | 87, 88, 91 | UT-T04 |
| D3, P-Use true and C-Use | 91, 92, 93 | UT-T08 |
| D3, P-Use false | 91, 92, 95 | UT-T04 |
| D4, P-Use true | 97, 98, 99, 100 | UT-T11 |
| D4, P-Use false | 97, 98, 99, 102 | UT-T04 |
| D4, C-Use | 97, 98, 99, 102, 105, 109 | UT-T04 |

## Criteria

| Criterion | Needed for each definition | Tests | Covered |
|---|---|---|---|
| All-Defs | One use | UT-T04 | 4 of 4 definitions |
| All-Uses | Every C-Use and P-Use | UT-T04, T08, T11, T14, T15 | 8 of 8 uses |
| All C-Uses / Some P-Uses | Every C-Use | UT-T04, T08, T14, T15 | 4 of 4 C-Uses |
| All P-Uses / Some C-Uses | Every P-Use | UT-T04, T08, T11, T14, T15 | 4 of 4 P-Uses, both outcomes |
| All P-Uses | Every P-Use | UT-T04, T08, T11, T14, T15 | 4 of 4 P-Uses, both outcomes |

There are no gaps for these two variables.
