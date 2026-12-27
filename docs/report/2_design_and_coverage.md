# 2. Design and code coverage

Author: Ruken

## Design

The banking rules are separate from the console and the files, so each part can be tested alone.

| Module | Responsibility |
|---|---|
| `main.c` | Prompts, messages and the command loop |
| `session.c` | Login, permissions, session limits and history |
| `account.c` | Create, delete, disable, changeplan and the owner check |
| `transaction.c` | Withdrawal, transfer, paybill, deposit and fees |
| `validation.c` | Input formats |
| `file_io.c` | Reading and writing the CSV files |
| `errors.c` | Error codes and messages |

Money is stored as integer kurus. A command checks everything first and changes data only at the end, so a
rejected command changes nothing. Files are written to temporary files and then renamed.

## Coverage

665 of 679 lines (97.94%) and 405 of 435 branch outcomes (93.10%) ran. `analysis/coverage.md` lists every
missing statement and explains the condition coverage of two compound decisions. The gcov files are in
`evidence/coverage/`.

## Limitations

- Failures of memory allocation and most failures of the disk were not forced by a test.
- If the operating system fails between the two final renames, the history may be new while the accounts
  file is still old.
