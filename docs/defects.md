# Defects

Add a row for every defect as soon as it is found. Do not add examples that did not happen.

| ID | Found | Defect | Test that reproduces it | Fix | Retest |
|---|---|---|---|---|---|
| D-01 | 2026-12-24, integration | `main` did not build: the transaction module used other file and function names than `main.c`, and its header was missing | The build step of `make smoke` | PR #12 | SM-01 passes |

The mutation test also showed a gap in the tests, not in the program: no test used a transaction count with
18 digits (mutant M-E2). UT-F13 closes it.
