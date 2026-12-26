import csv
import os
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))


def read(name):
    with open(os.path.join(ROOT, *name.split("/")), encoding="utf-8", newline="") as file:
        return list(csv.DictReader(file))


def write(name, header, rows):
    with open(os.path.join(ROOT, "build", name), "w", encoding="utf-8", newline="") as file:
        writer = csv.writer(file)
        writer.writerow(header)
        writer.writerows(rows)


results = {}
for row in read("build/test_results.csv"):
    results.setdefault(row["test_id"], []).append(row["result"])

records, problems = [], []
cases = read("docs/test_cases.csv")
for case in cases:
    found = results.get(case["test_id"], [])
    passed = found.count("PASS")
    verdict = "NOT RUN" if not found else "PASS" if passed == len(found) else "FAIL"
    records.append(list(case.values()) + ["%d of %d checks as expected" % (passed, len(found)), verdict])
write("test_records.csv", list(cases[0]) + ["actual", "result"], records)
verdicts = {record[0]: record[-1] for record in records}

rules, exercised = [], 0
for rule in read("docs/rtm.csv"):
    ids = rule["test_ids"].split()
    for test_id in ids:
        if test_id not in verdicts:
            problems.append("%s in the matrix has no test case" % test_id)
    ran = [test_id for test_id in ids if verdicts.get(test_id) in ("PASS", "FAIL")]
    failed = [test_id for test_id in ran if verdicts[test_id] == "FAIL"]
    exercised += bool(ran)
    rules.append([rule["requirement"], rule["rule"], rule["test_ids"],
                  "yes" if ran else "no", "FAIL" if failed else "PASS" if ran else "GAP"])
write("rtm_report.csv", ["requirement", "rule", "test_ids", "exercised", "result"], rules)

for test_id in sorted(set(results) - set(verdicts)):
    problems.append("%s ran but has no row in docs/test_cases.csv" % test_id)
for test_id, verdict in verdicts.items():
    if verdict == "NOT RUN":
        problems.append("%s has a row but did not run" % test_id)

print("Rules exercised: %d / %d = %.1f%%" % (exercised, len(rules), 100 * exercised / len(rules)))
print("Rules passing: %d, failing: %d, gaps: %d" % tuple(
    sum(1 for rule in rules if rule[4] == value) for value in ("PASS", "FAIL", "GAP")))
print("Test cases: %d passed, %d failed, %d not run" % tuple(
    list(verdicts.values()).count(value) for value in ("PASS", "FAIL", "NOT RUN")))
for problem in problems:
    print("PROBLEM: " + problem)
sys.exit(1 if problems else 0)
