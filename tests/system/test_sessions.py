from session import ACCOUNTS_HEADER, HISTORY_HEADER, SAMPLE, check, finish, run

COMMANDS = ["logout", "withdrawal", "transfer", "paybill", "deposit",
            "create", "delete", "disable", "changeplan"]

result = run(*COMMANDS, "login", "standard", "Ahmet", "logout")
check(result.answers == ["NOT_LOGGED_IN"] * 9 + ["OK", "OK"], "ST-01",
      "every command except login is rejected before login")
result = run("login", "standard", "Nobody", "deposit", "login", "standard", "Ayse",
             "login", "standard", "Ahmet", "logout")
check(result.answers == ["LOGIN_FAILED", "NOT_LOGGED_IN", "LOGIN_FAILED", "OK", "OK"], "ST-02",
      "a failed login leaves the user logged out and may be repeated")
result = run("login", "standard", "Ahmet", "login", "deposit", "00001", "10", "logout")
check(result.answers == ["OK", "ALREADY_LOGGED_IN", "OK", "OK"], "ST-03",
      "a second login is rejected and the session continues")
result = run("login", "standard", "Ahmet", "create", "delete", "disable", "changeplan", "logout")
check(result.answers == ["OK"] + ["PERMISSION"] * 4 + ["OK"], "ST-04",
      "admin commands are rejected in a standard session")

result = run("login", "standard", "Ahmet", "logout", history="old content\n")
check(result.code == 0 and result.history == HISTORY_HEADER, "ST-05",
      "a session without changes replaces the old history with the header")
check(result.accounts == SAMPLE, "ST-05", "accounts stay the same")
mixed = ACCOUNTS_HEADER + "00030,C,A,3.00,SP,0\r\n00010,A,A,1.00,SP,0\r\n00020,B,D,2.00,NP,5\r\n"
result = run("login", "admin", "logout", accounts=mixed)
check(result.accounts == ACCOUNTS_HEADER + "00010,A,A,1.00,SP,0\n00020,B,D,2.00,NP,5\n00030,C,A,3.00,SP,0\n",
      "ST-06", "accounts are saved in ascending order")

for lines in (["login", "admin", "delete", "00003", "Ayse"],
              ["login", "admin", "delete", "00003"], ["login", "standard"], ["login"], []):
    result = run(*lines, history="old content\n")
    check(result.code == 2 and "INCOMPLETE SESSION" in result.output and
          result.accounts == SAMPLE and result.history == "old content\n", "ST-07",
          "input ends after %d lines: files are untouched" % len(lines))

result = run("login", "admin", accounts=None)
check(result.code == 1 and result.answers == ["FILE_OPEN"] and result.history is None, "ST-08",
      "missing accounts file is reported and nothing is written")
for name, text in {
        "wrong header": "id,owner\n",
        "missing field": SAMPLE + "00004,Can,A,1.00,SP\n",
        "bad status": SAMPLE + "00004,Can,X,1.00,SP,0\n",
        "one decimal": SAMPLE + "00004,Can,A,1.0,SP,0\n",
        "duplicate number": SAMPLE + "00001,Can,A,1.00,SP,0\n",
        "blank line": SAMPLE + "\n"}.items():
    result = run("login", "admin", "logout", accounts=text, history="old content\n")
    unchanged = result.accounts == text and result.history == "old content\n"
    check(result.code == 1 and result.answers == ["FILE_RECORD"] and unchanged, "ST-09",
          "damaged file (%s): stop without changes" % name)

result = run("login", "admin", "create", "00010", "Şükrü Işık", "12.5",
             "deposit", "00010", "Şükrü Işık", "5",
             "disable", "00002", "Mehmet", "delete", "00003", "Ayse",
             "create", "00003", "Can", "1", "changeplan", "00001", "Ahmet", "logout")
check(result.answers == ["OK", "OK", "NEW_ACCOUNT", "OK", "OK", "NUMBER_DELETED", "OK", "OK"], "ST-10",
      "admin commands and their rejections")
check(result.accounts == ACCOUNTS_HEADER + "00001,Ahmet,A,1500.00,NP,1\n"
      "00002,Mehmet,D,300.00,NP,1\n00010,Şükrü Işık,A,12.50,SP,1\n", "ST-10", "accounts file")
check(result.history == HISTORY_HEADER + "create,00010,,Şükrü Işık,12.50,\ndisable,00002,,,,\n"
      "delete,00003,,,,\nchangeplan,00001,,,,\n", "ST-10", "history file")

second = run("login", "standard", "Şükrü Işık", "deposit", "00010", "5", "logout", accounts=result.accounts)
check(second.answers == ["OK", "OK", "OK"] and second.row("00010") == "00010,Şükrü Işık,A,17.45,SP,2", "ST-11",
      "an account created in one session works in the next")
result = run("login", "standard", "Ahmet", "withdrawal", "00001", "500", "logout")
second = run("login", "standard", "Ahmet", "withdrawal", "00001", "500", "logout", accounts=result.accounts)
check(second.answers == ["OK", "OK", "OK"] and second.row("00001") == "00001,Ahmet,A,499.90,SP,2", "ST-12",
      "limits start again at the next login")

result = run("login", "standard", "Ahmet", "transfer", "00001", "00001", "0",
             "transfer", "1", "x", "y", "transfer", "00009", "00003", "9999",
             "transfer", "00001", "00003", "9999", "transfer", "00001", "00002", "1500", "logout")
check(result.answers == ["OK", "ZERO_AMOUNT", "BAD_ACCOUNT", "NOT_FOUND", "TARGET_DISABLED", "LIMIT", "OK"],
      "ST-13", "only the first error in the documented order is reported")
result = run("login", "standard", "Ahmet", "withdraw", "Logout", "", "x" * 400, "logout")
check(result.answers == ["OK"] + ["UNKNOWN_COMMAND"] * 4 + ["OK"], "ST-14",
      "unknown, empty and very long commands are rejected without a crash")
result = run("login", "boss", "login", "standard", "a,b", "login", "admin", "logout")
check(result.answers == ["BAD_MODE", "BAD_NAME", "OK", "OK"], "ST-15", "malformed login values")
finish()
