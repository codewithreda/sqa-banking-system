"""Run every measurement and copy the results to evidence/ for the submission."""
import glob
import os
import shutil
import subprocess
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
BUILD = os.path.join(ROOT, "build")
TARGET = os.path.join(ROOT, "evidence")


def run(log, *arguments):
    done = subprocess.run([sys.executable] + list(arguments), cwd=ROOT,
                          stdout=subprocess.PIPE, stderr=subprocess.STDOUT)
    text = done.stdout.decode("utf-8", "replace")
    with open(os.path.join(TARGET, log), "w", encoding="utf-8") as file:
        file.write(text)
    print("%-22s %s" % (log, "ok" if done.returncode == 0 else "FAILED"))
    return done.returncode


os.makedirs(os.path.join(TARGET, "coverage"), exist_ok=True)
os.makedirs(os.path.join(TARGET, "mutants"), exist_ok=True)
codes = [run("coverage.txt", "tests/run_tests.py", "--coverage"),
         run("traceability.txt", "docs/make_records.py"),
         run("mutation_final.txt", "mutants/run_mutants.py"),
         run("regression_demo.txt", "regression/run_demo.py")]
for name in ("test_log.txt", "test_results.csv", "test_records.csv", "rtm_report.csv"):
    shutil.copy(os.path.join(BUILD, name), TARGET)
shutil.copy(os.path.join(BUILD, "coverage", "summary.csv"), os.path.join(TARGET, "coverage"))
for path in glob.glob(os.path.join(BUILD, "coverage", "*.gcov")):
    shutil.copy(path, os.path.join(TARGET, "coverage", os.path.basename(path) + ".txt"))
for path in glob.glob(os.path.join(BUILD, "mutants", "*")):
    shutil.copy(path, os.path.join(TARGET, "mutants"))
sys.exit(1 if any(codes) else 0)
