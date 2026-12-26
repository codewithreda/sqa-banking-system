from session import ACCOUNTS_HEADER, HISTORY_HEADER, check, finish, run

result = run("login", "standard", "Ahmet",
             "withdrawal", "00001", "200.00",
             "withdrawal", "00001", "300.01",
             "transfer", "00001", "00002", "100.00",
             "paybill", "00001", "EC", "50.00",
             "logout")
check(result.code == 0 and result.answers == ["OK", "OK", "LIMIT", "OK", "OK", "OK"], "AT-01",
      "customer: only the second withdrawal is rejected")
check(result.history == HISTORY_HEADER +
      "withdrawal,00001,,,200.00,\ntransfer,00001,00002,,100.00,\npaybill,00001,,,50.00,EC\n", "AT-01",
      "customer: transactions.csv matches the assignment")
check(result.accounts == ACCOUNTS_HEADER +
      "00001,Ahmet,A,1149.85,SP,3\n00002,Mehmet,A,400.00,NP,1\n00003,Ayse,D,50.00,SP,0\n", "AT-01",
      "customer: accounts.csv matches the assignment")

result = run("login", "admin",
             "create", "00004", "Zeynep", "250",
             "withdrawal", "00001", "Ahmet", "600",
             "changeplan", "00001", "Ahmet",
             "withdrawal", "00001", "Ahmet", "100",
             "withdrawal", "00001", "Mehmet", "100",
             "disable", "00002", "Mehmet",
             "delete", "00003", "Ayse",
             "logout")
check(result.code == 0 and
      result.answers == ["OK", "OK", "OK", "OK", "OK", "OWNER_MISMATCH", "OK", "OK", "OK"], "AT-02",
      "admin: no session limit, but the owner name must match")
check(result.accounts == ACCOUNTS_HEADER +
      "00001,Ahmet,A,799.85,NP,3\n00002,Mehmet,D,300.00,NP,1\n00004,Zeynep,A,250.00,SP,1\n", "AT-02",
      "admin: accounts.csv")
check(result.history == HISTORY_HEADER +
      "create,00004,,Zeynep,250.00,\nwithdrawal,00001,,,600.00,\nchangeplan,00001,,,,\n"
      "withdrawal,00001,,,100.00,\ndisable,00002,,,,\ndelete,00003,,,,\n", "AT-02",
      "admin: transactions.csv")
finish()
