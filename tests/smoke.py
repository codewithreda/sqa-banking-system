import os
import shutil
import subprocess
import sys
import tempfile

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
PROGRAM = os.environ.get("BANK") or os.path.join(ROOT, "bank.exe" if os.name == "nt" else "bank")

INPUT = """login
standard
Ahmet
withdrawal
00001
200.00
withdrawal
00001
300.01
transfer
00001
00002
100.00
paybill
00001
EC
50.00
logout
"""

ACCOUNTS = """account_id,owner,status,balance,plan,transaction_count
00001,Ahmet,A,1149.85,SP,3
00002,Mehmet,A,400.00,NP,1
00003,Ayse,D,50.00,SP,0
"""

HISTORY = """command,account_id,target_id,owner,amount,company
withdrawal,00001,,,200.00,
transfer,00001,00002,,100.00,
paybill,00001,,,50.00,EC
"""


def read(path):
    with open(path, encoding="utf-8", newline="") as file:
        return file.read()


with tempfile.TemporaryDirectory() as folder:
    accounts = os.path.join(folder, "accounts.csv")
    history = os.path.join(folder, "transactions.csv")
    shutil.copy(os.path.join(ROOT, "accounts.csv"), accounts)
    result = subprocess.run([PROGRAM, accounts, history], input=INPUT.encode(),
                            capture_output=True, timeout=10)
    passed = (result.returncode == 0 and b"ERROR [LIMIT]" in result.stdout
              and read(accounts) == ACCOUNTS and read(history) == HISTORY)

print("SMOKE PASS" if passed else "SMOKE FAIL\n" + result.stdout.decode())
sys.exit(0 if passed else 1)
