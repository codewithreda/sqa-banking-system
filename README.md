# Banking System

A command-line banking simulator in C11 for the Software Quality Assurance project.
It uses fictional data and two local CSV files. The program has no external dependencies.

## Build and run

Requirements: GCC (or Clang), Make and Python 3 (tests only).

    make            # builds ./bank
    cp accounts.csv demo.csv
    ./bank demo.csv transactions.csv
    make smoke      # replays the worked example of Section 4.3 on a copy of the data

With no arguments the program uses `accounts.csv` and `transactions.csv` in the current folder.
Logout **overwrites** the accounts file, so the commands above run on a copy of the sample data.

Windows: use `mingw32-make PYTHON=python`, and run `chcp 65001` before typing Turkish letters.

Exit codes: `0` saved at logout, `1` file problem, `2` input ended before logout.

## Modules

Source and header files are in `src/`; tests are in `tests/`.

| File | Responsibility |
|---|---|
| `models.h` | Shared types, constants and error codes |
| `main.c` | Prompts, messages, command loop |
| `session.c` | Login, permissions, session limits, accepted-change history |
| `account.c` | Lookup, create, delete, disable, changeplan |
| `transaction.c` | Withdrawal, transfer, paybill, deposit, fees |
| `validation.c` | Input formats |
| `file_io.c` | Reading and writing the CSV files |
| `errors.c` | Error codes and messages |

## Tests

| Command | What it does |
|---|---|
| `make test` | Builds the program, runs every test, compares console and CSV output, reports the totals |
| `make coverage` | Runs the same tests and writes line and branch coverage to `build/coverage/` |
| `make records` | Checks the traceability matrix and fills in the actual results of the test cases |
| `make mutants` | Runs the whole suite against every mutant in `mutants/*.json` |
| `make regression-demo` | Demonstrates one requirement change in a separate copy |
| `make evidence` | Runs all of the above and copies the results to `evidence/` |

To run one file: `python3 tests/run_tests.py transaction`. Every test file runs in its own empty folder.
Results are written to `build/test_log.txt` and `build/test_results.csv`.

## Console conventions

One value per line. Commands and codes are case-sensitive; spaces are not trimmed.

| Command | Prompt order (values marked * are asked only in an admin session) |
|---|---|
| `login` | mode (`standard` or `admin`), then owner name for standard mode |
| `withdrawal`, `deposit` | account number, owner name*, amount |
| `transfer` | source account number, owner name*, target account number, amount |
| `paybill` | account number, owner name*, company code (`EC`, `CQ`, `FI`), amount |
| `create` | account number, owner name, initial balance |
| `delete`, `disable`, `changeplan` | account number, owner name |
| `logout` | none |

- A command reads all of its parameters before checking them, so it always uses the same number of lines.
- A command that is unknown or not allowed is rejected immediately and reads no parameters.
- `login` with an invalid mode is rejected before the owner name is asked.
- Success lines start with `OK:`. Errors have the form `ERROR [CODE]: message`; `src/errors.c` lists every code.

## Messages

| Situation | Message |
|---|---|
| Login | `OK: standard session started.` or `OK: admin session started.` |
| Monetary command | `OK: withdrawal accepted for account 00001. Fee 0.05 TL. Balance 1299.95 TL.` |
| Other command | `OK: create accepted for account 00010.` |
| Logout | `OK: session saved. Goodbye.` |
| Input ends before logout | `INCOMPLETE SESSION: input ended before logout. Changes discarded.` |
| Damaged accounts file | The `FILE_RECORD` error, then `Problem at line N.` |

Errors are printed as `ERROR [CODE]: message`:

| Code | Message |
|---|---|
| `UNKNOWN_COMMAND` | Unknown command. |
| `NOT_LOGGED_IN` | Log in first. |
| `ALREADY_LOGGED_IN` | A session is already active. |
| `PERMISSION` | This command requires an admin session. |
| `BAD_MODE` | Mode must be standard or admin. |
| `BAD_ACCOUNT` | Account number must be five digits from 00001 to 99999. |
| `BAD_NAME` | Name must be 1-20 characters without commas or double quotes, and not only spaces. |
| `BAD_COMPANY` | Company code must be EC, CQ or FI. |
| `BAD_AMOUNT` | Amount must be digits with at most two decimals, such as 125 or 125.50. |
| `LOGIN_FAILED` | No active account belongs to this name. |
| `ZERO_AMOUNT` | Amount must be greater than zero. |
| `SAME_ACCOUNT` | Source and target accounts must be different. |
| `NOT_FOUND` | Account does not exist. |
| `NEW_ACCOUNT` | This account was created in this session and cannot be used until the next one. |
| `OWNER_MISMATCH` | The account does not belong to this owner. |
| `DISABLED` | Account is disabled. |
| `TARGET_NOT_FOUND` | Target account does not exist. |
| `TARGET_NEW` | Target account was created in this session and cannot be used until the next one. |
| `TARGET_DISABLED` | Target account is disabled. |
| `LIMIT` | Session limit exceeded. |
| `FUNDS` | Insufficient balance for the amount and fee. |
| `MAX_BALANCE` | Balance would exceed 99999.99 TL. |
| `NUMBER_IN_USE` | Account number is already in use. |
| `NUMBER_DELETED` | This number was deleted in this session and cannot be reused yet. |
| `ALREADY_NP` | Account is already on the NP plan. |
| `MEMORY` | Out of memory; the command was not applied. |
| `FILE_OPEN` | Accounts file cannot be opened. |
| `FILE_RECORD` | Accounts file contains an unreadable record. |
| `FILE_SAVE` | Session files could not be saved. |

## Error priority

When several rules fail, only the first error in this order is reported.

1. Unknown command, then login state, then role permission.
2. Malformed parameters, in prompt order.
3. Zero amount in a monetary command, then identical source and target.
4. Initiating account: does not exist, created this session, wrong owner, disabled.
5. Target account: does not exist, created this session, disabled.
6. Session limit (standard sessions only).
7. Insufficient balance, then maximum balance.

`create` checks number in use, number deleted this session, then maximum balance.
`changeplan` checks step 4 and then whether the account is already NP.

## Interpretations

- An amount such as `0` is well formed, so it is a rule violation, not malformed input.
- Names are counted in UTF-8 characters, not bytes, and are never trimmed.
- `accounts.csv` must have the exact header, six fields per record, two decimals and no blank lines
  or duplicate numbers. Records may be in any order; Windows line endings are accepted.
- Both output files are written to temporary files first. If the operating system fails between the two
  final renames, the history may be new while the accounts file is still old.
