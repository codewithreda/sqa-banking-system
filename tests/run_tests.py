"""Build the program, run every test and report the results.

python3 tests/run_tests.py               run everything
python3 tests/run_tests.py transaction   run only files whose name contains this
python3 tests/run_tests.py --coverage    run everything and measure coverage

New files are found by name, so nobody has to edit this script:
tests/unit/test_*.c, tests/integration/test_*.c,
tests/system/test_*.py and tests/acceptance/test_*.py
"""
import csv
import glob
import os
import re
import shutil
import subprocess
import sys
import tempfile

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
BUILD = os.path.join(ROOT, "build")
EXE = ".exe" if os.name == "nt" else ""
CC = os.environ.get("CC", "gcc")
FLAGS = ["-std=c11", "-Wall", "-Wextra", "-pedantic", "-g", "-Isrc", "-Itests/support"]


def compile_or_stop(arguments):
    done = subprocess.run([CC] + arguments, cwd=ROOT, capture_output=True, text=True)
    if done.returncode != 0:
        print("BUILD FAILED\n" + done.stderr)
        sys.exit(2)
    if done.stderr:
        print(done.stderr)


def build(coverage):
    """Compile each module once; return the program and the module objects."""
    extra = ["--coverage"] if coverage else []
    objects = {}
    for source in sorted(glob.glob(os.path.join(ROOT, "src", "*.c"))):
        name = os.path.basename(source)[:-2]
        objects[name] = "build/%s.o" % name
        compile_or_stop(FLAGS + extra + ["-c", "src/%s.c" % name, "-o", objects[name]])
    program = os.path.join(BUILD, "bank" + EXE)
    compile_or_stop(extra + ["-o", program] + list(objects.values()))
    modules = [path for name, path in objects.items() if name != "main"]
    return program, modules, extra


def find_tests(word):
    patterns = ["unit/test_*.c", "integration/test_*.c",
                "system/test_*.py", "acceptance/test_*.py", "smoke.py"]
    files = []
    for pattern in patterns:
        files += sorted(glob.glob(os.path.join(ROOT, "tests", *pattern.split("/"))))
    return [path for path in files if word in os.path.basename(path)]


def run_file(path, program, modules, extra):
    """Run one test file in an empty folder; return its output and exit code."""
    name = os.path.splitext(os.path.basename(path))[0]
    if path.endswith(".c"):
        command = [os.path.join(BUILD, name + EXE)]
        compile_or_stop(FLAGS + extra + ["-o", command[0], os.path.relpath(path, ROOT)] + modules)
    else:
        command = [sys.executable, path]
    support = os.path.join(ROOT, "tests", "support")
    environment = dict(os.environ, BANK=program, PYTHONPATH=support, PYTHONIOENCODING="utf-8")
    with tempfile.TemporaryDirectory() as folder:
        try:
            done = subprocess.run(command, cwd=folder, env=environment,
                                  stdout=subprocess.PIPE, stderr=subprocess.STDOUT, timeout=300)
        except subprocess.TimeoutExpired:
            return "FAIL %s: timeout\n" % name, 1
    return done.stdout.decode("utf-8", "replace").replace("\r\n", "\n"), done.returncode


def measure_coverage():
    """Run gcov and write one summary line per module."""
    folder = os.path.join(BUILD, "coverage")
    os.makedirs(folder)
    rows = []
    for source in sorted(glob.glob(os.path.join(ROOT, "src", "*.c"))):
        name = os.path.basename(source)
        subprocess.run(["gcov", "-b", "-c", "-o", "build", "src/" + name],
                       cwd=ROOT, capture_output=True)
        with open(os.path.join(ROOT, name + ".gcov"), encoding="utf-8", errors="replace") as file:
            text = file.read()
        shutil.move(os.path.join(ROOT, name + ".gcov"), os.path.join(folder, name + ".gcov"))
        missed = len(re.findall(r"^\s*#####:", text, re.M))
        ran = len(re.findall(r"^\s*\d+\*?:", text, re.M))
        outcomes = re.findall(r"^branch\s+\d+ (never executed|taken \d+)", text, re.M)
        taken = sum(1 for outcome in outcomes if outcome not in ("never executed", "taken 0"))
        rows.append([name, ran, ran + missed, taken, len(outcomes)])
    for path in glob.glob(os.path.join(ROOT, "*.gcov")):
        os.remove(path)
    rows.append(["TOTAL"] + [sum(row[i] for row in rows) for i in range(1, 5)])
    with open(os.path.join(folder, "summary.csv"), "w", newline="") as file:
        writer = csv.writer(file)
        writer.writerow(["file", "lines_run", "lines_total", "branches_taken", "branches_total"])
        writer.writerows(rows)
    print("\n%-16s %-20s %s" % ("file", "lines", "branch outcomes"))
    for name, ran, lines, taken, branches in rows:
        print("%-16s %3d/%3d %6.2f%%     %3d/%3d %6.2f%%" % (
            name, ran, lines, 100 * ran / max(lines, 1),
            taken, branches, 100 * taken / max(branches, 1)))
    print("Details: build/coverage/*.gcov (##### marks lines that never ran)")


def main():
    arguments = sys.argv[1:]
    coverage = "--coverage" in arguments
    words = [argument for argument in arguments if not argument.startswith("--")]
    shutil.rmtree(BUILD, ignore_errors=True)
    os.makedirs(BUILD)
    program, modules, extra = build(coverage)

    log, rows = [], []
    for path in find_tests(words[0] if words else ""):
        name = os.path.relpath(path, ROOT).replace(os.sep, "/")
        output, code = run_file(path, program, modules, extra)
        log.append("== %s\n%s" % (name, output))
        found = re.findall(r"^(PASS|FAIL) ([\w-]+): (.*)$", output, re.M)
        if name == "tests/smoke.py":
            found = [("PASS" if code == 0 else "FAIL", "SM-01", "worked example of Section 4.3")]
        if not found or (code != 0 and all(result == "PASS" for result, _, _ in found)):
            found.append(("FAIL", "CRASH", "%s stopped with exit code %d" % (name, code)))
        rows += [[name, test_id, detail, result] for result, test_id, detail in found]
        failed = [item for item in found if item[0] == "FAIL"]
        print("%-46s %4d checks, %d failed" % (name, len(found), len(failed)))
        for _, test_id, detail in failed:
            print("    FAIL %s: %s" % (test_id, detail))

    with open(os.path.join(BUILD, "test_log.txt"), "w", encoding="utf-8") as file:
        file.write("\n".join(log))
    with open(os.path.join(BUILD, "test_results.csv"), "w", encoding="utf-8", newline="") as file:
        writer = csv.writer(file)
        writer.writerow(["file", "test_id", "check", "result"])
        writer.writerows(rows)

    failures = sum(1 for row in rows if row[3] == "FAIL")
    print("\n%d test IDs, %d checks: %d passed, %d failed" % (
        len({row[1] for row in rows}), len(rows), len(rows) - failures, failures))
    if coverage:
        measure_coverage()
    sys.exit(1 if failures or not rows else 0)


main()
