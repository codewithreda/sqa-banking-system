"""Regression demonstration: one controlled requirement change in a separate copy.

Change: GR-01 allows owner names of up to 25 characters instead of 20.
The real project is never edited, so the specified rule stays in the submission.
"""
import os
import re
import shutil
import subprocess
import sys
import tempfile

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
CHANGE = [("src/models.h", "#define MAX_NAME_CHARS   20", "#define MAX_NAME_CHARS   25")]
TEST_UPDATES = [
    ("tests/unit/test_validation_file_io.c", '"123456789012345678901"', '"12345678901234567890123456"'),
    ("tests/system/test_boundaries.py", '(20, "OK"), (21, "BAD_NAME")', '(25, "OK"), (26, "BAD_NAME")'),
    ("tests/system/test_random.py", '"ş" * 21', '"ş" * 26'),
    ("tests/system/test_random.py", "1 <= len(name) <= 20", "1 <= len(name) <= 25"),
]


def apply(project, edits):
    for name, old, new in edits:
        path = os.path.join(project, *name.split("/"))
        with open(path, encoding="utf-8") as file:
            text = file.read()
        if text.count(old) != 1:
            sys.exit("%s: expected exactly one match of %s" % (name, old))
        with open(path, "w", encoding="utf-8", newline="\n") as file:
            file.write(text.replace(old, new))
        print("    %s: %s -> %s" % (name, old, new))


def run_suite(project):
    done = subprocess.run([sys.executable, os.path.join("tests", "run_tests.py")],
                          cwd=project, capture_output=True)
    output = done.stdout.decode("utf-8", "replace")
    failed = sorted(set(re.findall(r"^    FAIL ([\w-]+):", output, re.M)))
    print("    " + output.strip().splitlines()[-1])
    print("    Failed test IDs: " + (", ".join(failed) or "none"))
    return failed


with tempfile.TemporaryDirectory() as folder:
    project = os.path.join(folder, "project")
    shutil.copytree(ROOT, project, ignore=shutil.ignore_patterns(".git", "build", "bank*"))
    print("1. Baseline, original requirement")
    baseline = run_suite(project)
    print("2. Requirement change in the code")
    apply(project, CHANGE)
    print("3. Old tests on the changed program: only name length tests may fail")
    affected = run_suite(project)
    print("4. Update the affected tests")
    apply(project, TEST_UPDATES)
    print("5. Full suite again: unrelated behavior is unchanged")
    final = run_suite(project)

print("6. The original project was not edited; run make test to confirm it")
sys.exit(0 if not baseline and affected and not final else 1)
