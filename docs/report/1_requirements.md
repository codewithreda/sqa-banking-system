# 1. Requirements and traceability

Author: Feyza

The program simulates a small bank. One run is one session for a customer or an administrator. It reads
`accounts.csv` at login and writes `accounts.csv` and `transactions.csv` at logout.

We split FR-01 to FR-10, GR-01 to GR-06 and FS-01 to FS-03 into 63 testable rules. `docs/rtm.csv` links each
rule to its test cases, and `docs/test_cases.csv` describes each test case. `make records` adds the actual
results. The full tables are in `evidence/rtm_report.csv` and `evidence/test_records.csv`.

| Measure | Result (`evidence/traceability.txt`) |
|---|---|
| Rules exercised | 63 of 63 |
| Rules passing / failing / not tested | 63 / 0 / 0 |
| Test cases passed / failed | 114 / 0 |

Rules that the assignment leaves open, such as the error priority, are documented in `README.md`.

The control flow graphs of `create_account` and `change_plan` are in `analysis/cfg.md`. 8 of 10 independent
paths and 16 of 18 basic blocks ran. The missing ones need a memory allocation to fail.
