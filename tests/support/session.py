"""Helpers for the Python tests: run one bank session and read its files."""
import os
import re
import subprocess
import sys
import tempfile

PROGRAM = os.environ.get("BANK", os.path.abspath("bank"))
ACCOUNTS_HEADER = "account_id,owner,status,balance,plan,transaction_count\n"
HISTORY_HEADER = "command,account_id,target_id,owner,amount,company\n"
SAMPLE = ACCOUNTS_HEADER + (
    "00001,Ahmet,A,1500.00,SP,0\n"
    "00002,Mehmet,A,300.00,NP,0\n"
    "00003,Ayse,D,50.00,SP,0\n")

_failures = 0


class Result:
    def __init__(self, code, output, accounts, history):
        self.code = code              # exit code of the program
        self.output = output          # everything it printed
        self.accounts = accounts      # accounts.csv after the run, or None
        self.history = history        # transactions.csv after the run, or None
        # One entry per answer: "OK" or the error code, such as "LIMIT".
        self.answers = [error or "OK" for error in
                        re.findall(r"OK: |ERROR \[(\w+)\]", output)]

    def row(self, account_id):
        for line in self.accounts.splitlines()[1:]:
            if line.startswith(account_id + ","):
                return line
        return None


def _read(path):
    if not os.path.exists(path):
        return None
    with open(path, encoding="utf-8", newline="") as file:
        return file.read()


def run(*lines, accounts=SAMPLE, history=None):
    """Type the given lines into a new session that has its own files."""
    with tempfile.TemporaryDirectory() as folder:
        accounts_path = os.path.join(folder, "accounts.csv")
        history_path = os.path.join(folder, "transactions.csv")
        for path, text in ((accounts_path, accounts), (history_path, history)):
            if text is not None:
                data = text if isinstance(text, bytes) else text.encode("utf-8")
                with open(path, "wb") as file:
                    file.write(data)
        typed = "".join(line + "\n" for line in lines).encode("utf-8")
        done = subprocess.run([PROGRAM, accounts_path, history_path],
                              input=typed, capture_output=True, timeout=20)
        output = done.stdout.decode("utf-8", "replace").replace("\r\n", "\n")
        return Result(done.returncode, output, _read(accounts_path), _read(history_path))


def check(condition, test_id, detail):
    global _failures
    print("%s %s: %s" % ("PASS" if condition else "FAIL", test_id, detail))
    if not condition:
        _failures += 1


def finish():
    sys.exit(1 if _failures else 0)
