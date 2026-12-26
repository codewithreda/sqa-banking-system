# Control flow graphs: `create_account` and `change_plan`

Author: Feyza. File: `src/account.c`. Line numbers refer to the submitted version.
Tests: `tests/unit/test_account.c`.

## `create_account`

```mermaid
flowchart TD
    B1["B1: 36-38 number in use?"] -->|yes| B2["B2: 39 NUMBER_IN_USE"]
    B1 -->|no| B3["B3: 41 number deleted?"]
    B3 -->|yes| B4["B4: 42 NUMBER_DELETED"]
    B3 -->|no| B5["B5: 44 balance above maximum?"]
    B5 -->|yes| B6["B6: 45 MAX_BALANCE"]
    B5 -->|no| B7["B7: 47 no memory for a record?"]
    B7 -->|yes| B8["B8: 48 MEMORY"]
    B7 -->|no| B9["B9: 51-65 store, record, OK"]
```

Decisions: 4. Cyclomatic complexity: 4 + 1 = 5, so there are 5 independent paths.

| Path | Blocks | Test |
|---|---|---|
| P1 | B1, B2 | UT-A02 |
| P2 | B1, B3, B4 | UT-A06 |
| P3 | B1, B3, B5, B6 | UT-A03 |
| P4 | B1, B3, B5, B7, B8 | Not run |
| P5 | B1, B3, B5, B7, B9 | UT-A01 |

Basic blocks visited: 8 of 9. B8 was not visited.

## `change_plan`

```mermaid
flowchart TD
    C1["C1: 105-106 not authorized?"] -->|yes| C2["C2: 107 return error"]
    C1 -->|no| C3["C3: 109-110 disabled?"]
    C3 -->|yes| C4["C4: 111 DISABLED"]
    C3 -->|no| C5["C5: 113 already NP?"]
    C5 -->|yes| C6["C6: 114 ALREADY_NP"]
    C5 -->|no| C7["C7: 116 no memory for a record?"]
    C7 -->|yes| C8["C8: 117 MEMORY"]
    C7 -->|no| C9["C9: 120-123 change, record, OK"]
```

Decisions: 4. Cyclomatic complexity: 5, so there are 5 independent paths.

| Path | Blocks | Test |
|---|---|---|
| Q1 | C1, C2 | UT-A08, UT-A10 |
| Q2 | C1, C3, C4 | UT-A08 |
| Q3 | C1, C3, C5, C6 | UT-A08 |
| Q4 | C1, C3, C5, C7, C8 | Not run |
| Q5 | C1, C3, C5, C7, C9 | UT-A08 |

Basic blocks visited: 8 of 9. C8 was not visited.

## Result

8 of 10 independent paths and 16 of 18 basic blocks ran. P4 and Q4 need `realloc` to fail. That is possible
on a real computer, so the paths are feasible, but the test suite cannot force it without changing the
submitted code. We accept this gap and list it as a limitation.
