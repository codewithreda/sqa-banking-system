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
