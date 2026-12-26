# Statement, decision and condition coverage

Author: Ruken (loops: Eren, see `loops.md`; basic blocks and paths: Feyza, see `cfg.md`).
Measure again with `make coverage`. Tool: `gcov` from the Apple command line tools (Apple clang on macOS). Included: every
function in the seven files of `src/`. GCC counts lines and branches differently, so another computer may show
slightly different totals.

## Results

Values of the run on 26 December 2026:

| File | Lines run | Branch outcomes taken |
|---|---|---|
| account.c | 78 of 82 | 30 of 34 |
| errors.c | 4 of 4 | none |
| file_io.c | 175 of 177 | 109 of 118 |
| main.c | 125 of 128 | 94 of 103 |
| session.c | 56 of 57 | 37 of 38 |
| transaction.c | 127 of 131 | 52 of 56 |
| validation.c | 100 of 100 | 83 of 86 |
| **Total** | **665 of 679 (97.94%)** | **405 of 435 (93.10%)** |

We use line coverage as an estimate of statement coverage. Almost every line holds one statement. The
exceptions are one-line `if (...) return ...;` statements. For these we read the branch data, which shows
whether the `return` ran. `gcov` counts the outcomes of every atomic condition, so its branch numbers are
stricter than decision coverage.

## Statements that never ran

| Place | Reason |
|---|---|
| `return ERR_MEMORY` in account.c, transaction.c and session.c | `realloc` must fail. Feasible, but not forced by the tests. |
| `ERR_FILE_OPEN` after `ferror` in file_io.c | The disk must fail while reading. Feasible, not tested. |
| `default` in `execute` in main.c | Infeasible: login and logout are handled before this call. |
| Error branch of `handle_logout` in main.c | Saving must fail at logout. The save function itself is tested by UT-F12. |

## Decisions with a missing outcome

Besides the lines above: an accounts file line that is too long, input that ends at some of the prompts in `read_params`, starting the program
without file arguments, three combinations of UTF-8 bytes in `utf8_char_length`, and failures of single
file operations in `save_session`. All are feasible and were not tested, except where the table says so.

## Condition coverage

### `session_check_command`: `is_admin_command(command) && session->role != ROLE_ADMIN`

| A: admin command | B: role is not admin | Result | Test |
|---|---|---|---|
| true | true | true | UT-S02 |
| true | false | false | UT-S03 |
| false | skipped by short circuit | false | UT-S02, UT-S03 |

### `has_active_account`: `state == SLOT_USED && active && strcmp(owner) == 0`

| A: slot used | B: active | C: same name | Result | Test |
|---|---|---|---|---|
| true | true | true | true | UT-S05 |
| true | true | false | false | UT-S04 |
| true | false | skipped | false | UT-S04 |
| false | skipped | skipped | false | UT-S04 |

Every atomic condition was evaluated to true and to false.
