import random
import re

from session import ACCOUNTS_HEADER, HISTORY_HEADER, check, finish, run

SEED = 20261225
SESSIONS = 200
FEES = {"SP": 5, "NP": 10}
LIMITS = {"withdrawal": 50000, "transfer": 100000, "paybill": 200000}
MAXIMUM = 9999999
OWNERS = ["Ali", "Veli", "Ayşe Nur"]


def money(kurus):
    return "%d.%02d" % divmod(kurus, 100)


def to_kurus(text):
    if not re.fullmatch(r"[0-9]+(\.[0-9]{1,2})?", text):
        return None
    lira, _, cents = text.partition(".")
    return int(lira) * 100 + int((cents + "00")[:2])


class Model:
    def __init__(self, accounts, owner):
        self.accounts = {number: dict(fields) for number, fields in accounts.items()}
        self.owner = owner            
        self.totals = {}
        self.new, self.deleted, self.rows = set(), set(), []

    def problem(self, number, owner):
        account = self.accounts.get(number)
        if account is None:
            return "NOT_FOUND"
        if number in self.new:
            return "NEW_ACCOUNT"
        return None if account["owner"] == (self.owner or owner) else "OWNER_MISMATCH"

    def record(self, command, number, target="", owner="", amount="", company=""):
        self.rows.append(",".join([command, number, target, owner, amount, company]))
        return "OK"

    def monetary(self, command, number, owner, amount, target="", company=""):
        if amount == 0:
            return "ZERO_AMOUNT"
        if number == target:
            return "SAME_ACCOUNT"
        problem = self.problem(number, owner)
        if problem:
            return problem
        account = self.accounts[number]
        if account["status"] == "D":
            return "DISABLED"
        if target:
            if target not in self.accounts:
                return "TARGET_NOT_FOUND"
            if target in self.new:
                return "TARGET_NEW"
            if self.accounts[target]["status"] == "D":
                return "TARGET_DISABLED"
        total = self.totals.get((command, company), 0) + amount
        if self.owner and command in LIMITS and total > LIMITS[command]:
            return "LIMIT"
        change = amount if command == "deposit" else -amount
        balance = account["balance"] + change - FEES[account["plan"]]
        if balance < 0:
            return "FUNDS"
        if balance > MAXIMUM or (target and self.accounts[target]["balance"] + amount > MAXIMUM):
            return "MAX_BALANCE"
        account["balance"] = balance
        account["count"] += 1
        if target:
            self.accounts[target]["balance"] += amount
            self.accounts[target]["count"] += 1
        self.totals[(command, company)] = total
        return self.record(command, number, target, "", money(amount), company)

    def create(self, number, owner, amount):
        if number in self.accounts:
            return "NUMBER_IN_USE"
        if number in self.deleted:
            return "NUMBER_DELETED"
        if amount > MAXIMUM:
            return "MAX_BALANCE"
        self.accounts[number] = {"owner": owner, "status": "A", "balance": amount, "plan": "SP", "count": 1}
        self.new.add(number)
        return self.record("create", number, owner=owner, amount=money(amount))

    def manage(self, command, number, owner):
        problem = self.problem(number, owner)
        if problem:
            return problem
        account = self.accounts[number]
        if command == "delete":
            del self.accounts[number]
            self.deleted.add(number)
            return self.record(command, number)
        if account["status"] == "D":
            return "DISABLED"
        if command == "changeplan" and account["plan"] == "NP":
            return "ALREADY_NP"
        account.update({"status": "D"} if command == "disable" else {"plan": "NP"})
        account["count"] += 1
        return self.record(command, number)

    def file(self):
        return ACCOUNTS_HEADER + "".join(
            "%s,%s,%s,%s,%s,%d\n" % (number, a["owner"], a["status"], money(a["balance"]), a["plan"], a["count"])
            for number, a in sorted(self.accounts.items()))


def random_amount(rng):
    kind = rng.random()
    if kind < 0.12:
        return rng.choice(["", "abc", "-1", "1.234", "5.", ".5", "1,00", "1e3", "٣", " 1"])
    if kind < 0.22:
        return rng.choice(["0", "0.01", "500", "500.01", "1000", "2000", "99999.99", "100000", "9" * 60])
    return rng.choice(["%d", "%d.5", "%d.07"]) % rng.randrange(1, rng.choice([20, 400, 3000]))


def random_session(rng):
    accounts = {}
    for number in rng.sample(range(1, 9), 6):
        accounts["%05d" % number] = {
            "owner": rng.choice(OWNERS), "status": rng.choice("AAAAD"), "plan": rng.choice(["SP", "NP"]),
            "balance": rng.choice([0, 4, 5, 50005, 9999990, rng.randrange(1000000)]), "count": rng.randrange(5)}
    active = sorted({a["owner"] for a in accounts.values() if a["status"] == "A"})
    owner = rng.choice(active) if active and rng.random() < 0.6 else None
    model = Model(accounts, owner)
    lines = ["login", "standard", owner] if owner else ["login", "admin"]
    expected = ["OK"]

    def pick():
        if rng.random() < 0.06:
            return rng.choice(["", "1", "00000", "12X45", "000001"])
        own = [n for n, a in model.accounts.items() if owner and a["owner"] == owner]
        return rng.choice(own) if own and rng.random() < 0.6 else "%05d" % rng.randrange(1, 11)

    for _ in range(rng.randrange(5, 25)):
        command = rng.choice(["withdrawal", "transfer", "paybill", "deposit"] * 2 +
                             ["create", "delete", "disable", "changeplan", "login", "Deposit", "", "x" * 300])
        lines.append(command)
        if command == "login":
            expected.append("ALREADY_LOGGED_IN")
            continue
        if command not in ("withdrawal", "transfer", "paybill", "deposit",
                           "create", "delete", "disable", "changeplan"):
            expected.append("UNKNOWN_COMMAND")
            continue
        admin_only = command in ("create", "delete", "disable", "changeplan")
        if admin_only and owner:
            expected.append("PERMISSION")
            continue

        number, name, target, company, amount = pick(), "", "", "", ""
        errors = [] if re.fullmatch(r"[0-9]{5}", number) and number != "00000" else ["BAD_ACCOUNT"]
        lines.append(number)
        if not owner:
            known = model.accounts.get(number, {}).get("owner", "Ali")
            name = rng.choice([known] * 6 + OWNERS + ["", "a,b", "  ", "ş" * 21])
            lines.append(name)
            if not 1 <= len(name) <= 20 or not name.strip(" ") or "," in name:
                errors.append("BAD_NAME")
        if command == "transfer":
            target = pick()
            lines.append(target)
            if not re.fullmatch(r"[0-9]{5}", target) or target == "00000":
                errors.append("BAD_ACCOUNT")
        if command == "paybill":
            company = rng.choice(["EC", "CQ", "FI"] * 4 + ["ec", ""])
            lines.append(company)
            if company not in ("EC", "CQ", "FI"):
                errors.append("BAD_COMPANY")
        kurus = 0
        if not admin_only or command == "create":
            amount = random_amount(rng)
            lines.append(amount)
            kurus = to_kurus(amount)
            if kurus is None:
                errors.append("BAD_AMOUNT")

        if errors:
            expected.append(errors[0])
        elif command == "create":
            expected.append(model.create(number, name, kurus))
        elif admin_only:
            expected.append(model.manage(command, number, name))
        else:
            expected.append(model.monetary(command, number, name, kurus, target, company))
    return Model(accounts, owner).file(), lines + ["logout"], expected + ["OK"], model


rng = random.Random(SEED)
failed, commands, seen = 0, 0, {}
for index in range(SESSIONS):
    start, lines, expected, model = random_session(rng)
    result = run(*lines, accounts=start)
    good = (result.code == 0 and result.answers == expected and result.accounts == model.file() and
            result.history == HISTORY_HEADER + "".join(row + "\n" for row in model.rows))
    commands += len(expected)
    for answer in expected:
        seen[answer] = seen.get(answer, 0) + 1
    if not good:
        failed += 1
        print("Session %d failed. Accounts:\n%sTyped lines: %r\nExpected: %s\nActual:   %s" % (
            index, start, lines, expected, result.answers))

print("Seed %d, %d sessions, %d answers compared, %d failed sessions" % (SEED, SESSIONS, commands, failed))
print("Answers: " + ", ".join("%s %d" % item for item in sorted(seen.items())))
check(failed == 0, "RT-01", "%d random sessions agree with the model (seed %d)" % (SESSIONS, SEED))
finish()
