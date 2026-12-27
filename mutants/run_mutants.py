"""Run the whole test suite against every mutant and report the mutation score.

Each member lists mutants in mutants/<name>.json. The real source is never
changed: every mutant is built in its own temporary copy of the project.
"""
import csv
import difflib
import glob
import json
import os
import re
import shutil
import subprocess
import sys
import tempfile

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
OUTPUT = os.path.join(ROOT, "build", "mutants")


def run_suite(folder):
    done = subprocess.run([sys.executable, os.path.join("tests", "run_tests.py")],
                          cwd=folder, capture_output=True)
    output = done.stdout.decode("utf-8", "replace")
    return done.returncode, re.findall(r"FAIL ([\w-]+): (.*)", output)


def copy_project(folder):
    target = os.path.join(folder, "project")
    shutil.copytree(ROOT, target, ignore=shutil.ignore_patterns(".git", "build", "bank*"))
    return target


def main():
    mutants = []
    for path in sorted(glob.glob(os.path.join(ROOT, "mutants", "*.json"))):
        with open(path, encoding="utf-8") as file:
            mutants += json.load(file)

    with tempfile.TemporaryDirectory() as folder:
        code, failures = run_suite(copy_project(folder))
    if code != 0:
        print("Baseline failed, fix the tests first:", failures)
        sys.exit(1)
    print("Baseline: all tests pass on the original program\n")

    shutil.rmtree(OUTPUT, ignore_errors=True)
    os.makedirs(OUTPUT)
    rows = []
    for mutant in mutants:
        with tempfile.TemporaryDirectory() as folder:
            project = copy_project(folder)
            path = os.path.join(project, *mutant["file"].split("/"))
            with open(path, encoding="utf-8") as file:
                original = file.read()
            if original.count(mutant["original"]) != 1:
                print("%s: the original text must occur exactly once in %s" % (
                    mutant["id"], mutant["file"]))
                sys.exit(1)
            changed = original.replace(mutant["original"], mutant["mutant"])
            with open(path, "w", encoding="utf-8", newline="\n") as file:
                file.write(changed)
            code, failures = run_suite(project)
        diff = difflib.unified_diff(original.splitlines(True), changed.splitlines(True),
                                    mutant["file"], mutant["file"] + " (" + mutant["id"] + ")")
        with open(os.path.join(OUTPUT, mutant["id"] + ".diff"), "w", encoding="utf-8") as file:
            file.writelines(diff)
        if code == 2:
            result = "INVALID"
        elif code == 1:
            result = "KILLED"
        else:
            result = "EQUIVALENT" if mutant.get("equivalent") else "SURVIVED"
        killers = sorted({test_id for test_id, _ in failures})
        first = "%s: %s" % failures[0] if failures else ""
        rows.append([mutant["id"], mutant["author"], mutant["type"], mutant["file"],
                     result, " ".join(killers), first])
        print("%-6s %-6s %-10s %-10s %s" % (mutant["id"], mutant["author"], mutant["type"],
                                            result, " ".join(killers[:6])))

    with open(os.path.join(OUTPUT, "results.csv"), "w", encoding="utf-8", newline="") as file:
        writer = csv.writer(file)
        writer.writerow(["id", "author", "type", "file", "result", "killed_by", "first_difference"])
        writer.writerows(rows)
    valid = sum(1 for row in rows if row[4] != "INVALID")
    equivalent = sum(1 for row in rows if row[4] == "EQUIVALENT")
    killed = sum(1 for row in rows if row[4] == "KILLED")
    print("\nM (valid) = %d, E (equivalent) = %d, K (killed) = %d" % (valid, equivalent, killed))
    if valid == equivalent:
        print("Mutation score: undefined")
    else:
        print("Mutation score = 100 x %d / (%d - %d) = %.2f%%" % (
            killed, valid, equivalent, 100 * killed / (valid - equivalent)))


main()
