# Team records

Made on 27 December 2026 from the GitHub data of pull requests #7 to #38.

- `commit_history.txt`: every commit on `main` with date, author and message
- `reviews.csv`: every review with reviewer, result, time and comment
- `../board/` and `../reviews/`: images of the board and of the pull request list
- `../../docs/pairing_log.md`: pair programming sessions

Repository: https://github.com/codewithreda/sqa-banking-system

## Contributions

All 32 pull requests were approved by a member who did not open them. Every member also wrote three mutants.

| Member | GitHub | Main work | Pull requests opened | Pull requests reviewed |
|---|---|---|---|---|
| Eren | `ernakkc` | validation and file_io modules, test runner, random and loop tests, mutation runner, regression demo | 9 | 10 |
| Emin | `gkck38` | transaction module, integration and boundary tests, data flow analysis | 7 | 10 |
| Feyza | `seyfeyza` | account module, acceptance tests, traceability matrix, control flow graphs | 7 | 9 |
| Ruken | `codewithreda` | project skeleton, session and main modules, system tests, coverage analysis, README messages | 9 | 8 |

### Eren

- #8 Feature/validation file io
- #12 Move sources to src and align transaction module names
- #13 Add make test and shared test helpers
- #18 Add random session tests
- #19 Add loop coverage
- #29 Add mutation runner and my mutants
- #33 Kill the surviving mutant
- #35 Add regression demo and defect records
- #38 Add report section 4 and all evidence

Reviewed: #7, #10, #11, #14, #17, #20, #25, #26, #30, #37

### Emin

- #10 Add transactions and error messages
- #14 Add unit tests for the transaction module
- #20 Add data flow analysis
- #25 Add integration tests
- #26 Add equivalence, boundary and output tests
- #30 Add my three mutants
- #37 Add report section 3: testing and mutation

Reviewed: #9, #12, #13, #15, #18, #19, #29, #33, #35, #38

### Feyza

- #11 Add account commands
- #17 Add unit tests for account commands
- #21 Add acceptance tests
- #24 Add control flow graphs of two functions
- #27 Add traceability matrix and test records
- #31 Add my three mutants
- #34 Add report section 1: requirements

Reviewed: #8, #12, #15, #16, #22, #23, #28, #32, #36

### Ruken

- #7 Add project skeleton and test plan
- #9 Add session, console and error messages
- #15 Finish test plan with test locations and gray box choices
- #16 Add unit tests for sessions, permissions and error texts
- #22 Add system tests for sessions and CSV files
- #23 List all console messages in the README
- #28 Add statement, decision and condition coverage analysis
- #32 Add three mutants by Ruken
- #36 Add design and coverage section of the report

Reviewed: #10, #12, #17, #21, #24, #27, #31, #34
