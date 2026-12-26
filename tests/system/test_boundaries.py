"""Black box tests: equivalence classes, boundary values and output classes."""
from session import ACCOUNTS_HEADER, SAMPLE, check, finish, run


def standard(*lines, accounts=SAMPLE):
    """Answers of a standard session for Ahmet, without login and logout."""
    return run("login", "standard", "Ahmet", *lines, "logout", accounts=accounts).answers[1:-1]


def admin(*lines, accounts=SAMPLE):
    return run("login", "admin", *lines, "logout", accounts=accounts).answers[1:-1]


def one_account(balance, plan="SP"):
    return ACCOUNTS_HEADER + "00001,Ahmet,A,%s,%s,0\n00002,Mehmet,A,300.00,NP,0\n" % (balance, plan)


# Equivalence partitioning: one representative of each class
for value, expected in [("00001", "OK"), ("1", "BAD_ACCOUNT"), ("000001", "BAD_ACCOUNT"),
                        ("12X45", "BAD_ACCOUNT"), ("", "BAD_ACCOUNT"), ("-0001", "BAD_ACCOUNT"),
                        ("00009", "NOT_FOUND"), ("00002", "OWNER_MISMATCH")]:
    check(standard("deposit", value, "10") == [expected], "EP-01", "account number '%s': %s" % (value, expected))
for value, expected in [("10", "OK"), ("10.5", "OK"), ("10.55", "OK"), ("0010", "OK"), ("0", "ZERO_AMOUNT"),
                        ("abc", "BAD_AMOUNT"), ("-5", "BAD_AMOUNT"), ("1.234", "BAD_AMOUNT"),
                        ("5.", "BAD_AMOUNT"), (".5", "BAD_AMOUNT"), ("1,5", "BAD_AMOUNT"),
                        (" 5", "BAD_AMOUNT"), ("", "BAD_AMOUNT"), ("9" * 200, "MAX_BALANCE")]:
    check(standard("deposit", "00001", value) == [expected], "EP-02",
          "amount '%s': %s" % (value[:12], expected))
for value, expected in [("EC", "OK"), ("CQ", "OK"), ("FI", "OK"), ("ec", "BAD_COMPANY"),
                        ("XX", "BAD_COMPANY"), ("", "BAD_COMPANY")]:
    check(standard("paybill", "00001", value, "10") == [expected], "EP-03",
          "company '%s': %s" % (value, expected))
for value, expected in [("Can", "OK"), ("Ali Can", "OK"), ("   ", "BAD_NAME"), ("", "BAD_NAME"),
                        ("a,b", "BAD_NAME"), ('a"b', "BAD_NAME")]:
    check(admin("create", "00010", value, "1") == [expected], "EP-04", "owner name '%s': %s" % (value, expected))

# Boundary values: account number and name length
check(admin("create", "00000", "Can", "1") == ["BAD_ACCOUNT"], "BV-01", "00000 is rejected")
check(admin("create", "99999", "Can", "1", "create", "99998", "Can", "1") == ["OK", "OK"], "BV-01",
      "99998 and 99999 are accepted")
for length, expected in [(1, "OK"), (19, "OK"), (20, "OK"), (21, "BAD_NAME")]:
    check(admin("create", "00010", "ş" * length, "1") == [expected], "BV-02",
          "name of %d characters: %s" % (length, expected))

# Boundary values: limits reached through several commands
check(standard("withdrawal", "00001", "200", "withdrawal", "00001", "299.99", "withdrawal", "00001", "0.01",
               "withdrawal", "00001", "0.01") == ["OK", "OK", "OK", "LIMIT"], "BV-03",
      "withdrawals of 499.99, 500.00 and 500.01 in total")
check(standard("transfer", "00001", "00002", "999.99", "transfer", "00001", "00002", "0.01",
               "transfer", "00001", "00002", "0.01") == ["OK", "OK", "LIMIT"], "BV-04",
      "transfers of 999.99, 1000.00 and 1000.01 in total")
rich = one_account("9000.00")
check(standard("paybill", "00001", "EC", "1999.99", "paybill", "00001", "EC", "0.01",
               "paybill", "00001", "EC", "0.01", "paybill", "00001", "CQ", "2000", accounts=rich) ==
      ["OK", "OK", "LIMIT", "OK"], "BV-05", "2000.00 for each company")
check(standard("withdrawal", "00001", "400", "withdrawal", "00001", "200", "withdrawal", "00001", "100",
               accounts=rich) == ["OK", "LIMIT", "OK"], "BV-06",
      "a rejected withdrawal does not use up the limit")

# Boundary values: balance after the fee
for balance, plan, expected in [("500.04", "SP", "FUNDS"), ("500.05", "SP", "OK"), ("500.06", "SP", "OK"),
                                ("500.09", "NP", "FUNDS"), ("500.10", "NP", "OK")]:
    check(standard("withdrawal", "00001", "500", accounts=one_account(balance, plan)) == [expected], "BV-07",
          "withdraw 500.00 from %s on %s: %s" % (balance, plan, expected))
for amount, expected in [("1.03", "OK"), ("1.04", "OK"), ("1.05", "MAX_BALANCE")]:
    check(standard("deposit", "00001", amount, accounts=one_account("99999.00")) == [expected], "BV-08",
          "deposit %s to 99999.00 on SP: %s" % (amount, expected))
for amount, expected in [("0.04", "FUNDS"), ("0.05", "OK"), ("0.06", "OK")]:
    check(standard("deposit", "00001", amount, accounts=one_account("0.00")) == [expected], "BV-09",
          "deposit %s to an empty SP account: %s" % (amount, expected))
for amount, expected in [("0", "OK"), ("99999.98", "OK"), ("99999.99", "OK"), ("100000", "MAX_BALANCE")]:
    check(admin("create", "00010", "Can", amount) == [expected], "BV-10",
          "initial balance %s: %s" % (amount, expected))
near_full = ACCOUNTS_HEADER + "00001,Ahmet,A,500.00,SP,0\n00002,Mehmet,A,99990.00,NP,0\n"
for amount, expected in [("9.98", "OK"), ("9.99", "OK"), ("10", "MAX_BALANCE")]:
    check(standard("transfer", "00001", "00002", amount, accounts=near_full) == [expected], "BV-11",
          "transfer %s to an account with 99990.00: %s" % (amount, expected))

# Output coverage: both status values, both plans and the message formats
result = run("login", "admin", "disable", "00001", "Ahmet", "logout")
statuses = {line.split(",")[2] for line in result.accounts.splitlines()[1:]}
plans = {line.split(",")[4] for line in result.accounts.splitlines()[1:]}
check(statuses == {"A", "D"} and plans == {"SP", "NP"}, "OUT-01", "all status and plan values are written")
result = run("login", "standard", "Ahmet", "withdrawal", "00001", "200", "withdrawal", "00001", "300.01", "logout")
check("OK: withdrawal accepted for account 00001. Fee 0.05 TL. Balance 1299.95 TL." in result.output,
      "OUT-02", "success message shows fee and balance")
check("ERROR [LIMIT]: Session limit exceeded." in result.output, "OUT-02", "error message format")
finish()
