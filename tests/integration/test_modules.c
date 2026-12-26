/* Integration tests: file_io, session, account and transaction working together. */
#include <stdio.h>
#include <string.h>

#include "account.h"
#include "check.h"
#include "file_io.h"
#include "session.h"
#include "transaction.h"

#define ACCOUNTS "accounts.csv"
#define HISTORY  "transactions.csv"
#define ACCOUNTS_HEADER "account_id,owner,status,balance,plan,transaction_count\n"
#define HISTORY_HEADER  "command,account_id,target_id,owner,amount,company\n"

static Bank bank;
static Session session;

static void start(Role role, const char *owner)
{
    int line = 0;
    FILE *file = fopen(ACCOUNTS, "wb");
    if (file != NULL) {
        fputs(ACCOUNTS_HEADER
              "00002,Mehmet,A,300.00,NP,7\n"
              "00001,Ahmet,A,1500.00,SP,0\n"
              "00003,Ayse,D,50.00,SP,0\n", file);
        fclose(file);
    }
    session_clear(&session);
    check(load_accounts(&bank, ACCOUNTS, &line) == OK &&
          session_login(&session, &bank, role, owner) == OK, "IT-01", "load the file and log in");
}

static bool file_is(const char *path, const char *expected)
{
    char data[2048];
    FILE *file = fopen(path, "rb");
    if (file == NULL) return false;
    size_t size = fread(data, 1, sizeof data - 1, file);
    fclose(file);
    data[size] = '\0';
    return strcmp(data, expected) == 0;
}

static void test_transfer(void)
{
    start(ROLE_STANDARD, "Ahmet");
    check(process_transfer(&bank, &session, 1, "", 2, 10000) == OK &&
          save_session(&bank, &session, ACCOUNTS, HISTORY) == OK, "IT-02", "transfer and save");
    check(file_is(ACCOUNTS, ACCOUNTS_HEADER
                  "00001,Ahmet,A,1399.95,SP,1\n"
                  "00002,Mehmet,A,400.00,NP,8\n"
                  "00003,Ayse,D,50.00,SP,0\n"), "IT-02", "both accounts and both counts are saved");
    check(file_is(HISTORY, HISTORY_HEADER "transfer,00001,00002,,100.00,\n"),
          "IT-02", "a transfer gives exactly one history row");
}

static void test_rejection(void)
{
    start(ROLE_STANDARD, "Ahmet");
    check(process_transfer(&bank, &session, 1, "", 3, 10000) == ERR_TARGET_DISABLED &&
          process_withdrawal(&bank, &session, 2, "", 100) == ERR_OWNER_MISMATCH,
          "IT-03", "account status and owner reach the transaction module");
    save_session(&bank, &session, ACCOUNTS, HISTORY);
    check(file_is(HISTORY, HISTORY_HEADER), "IT-03", "rejected commands leave the history empty");
}

static void test_plan_and_fee(void)
{
    start(ROLE_ADMIN, "");
    process_withdrawal(&bank, &session, 1, "Ahmet", 10000);
    change_plan(&bank, &session, 1, "Ahmet");
    process_withdrawal(&bank, &session, 1, "Ahmet", 10000);
    check(bank.slots[1].balance == 150000 - 10005 - 10010, "IT-04", "the fee follows the plan at that moment");
    check(bank.slots[1].transaction_count == 3, "IT-04", "changeplan is counted, the fee is not");
}

static void test_admin_changes(void)
{
    int line = 0;
    start(ROLE_ADMIN, "");
    check(create_account(&bank, &session, 10, "Can", 2500) == OK &&
          process_deposit(&bank, &session, 10, "Can", 100) == ERR_NEW_ACCOUNT &&
          process_transfer(&bank, &session, 1, "Ahmet", 10, 100) == ERR_TARGET_NEW,
          "IT-05", "a new account is locked for the transaction module");
    check(disable_account(&bank, &session, 2, "Mehmet") == OK &&
          process_deposit(&bank, &session, 2, "Mehmet", 100) == ERR_DISABLED,
          "IT-05", "disable takes effect at once");
    check(delete_account(&bank, &session, 3, "Ayse") == OK &&
          save_session(&bank, &session, ACCOUNTS, HISTORY) == OK, "IT-05", "delete and save");
    check(file_is(HISTORY, HISTORY_HEADER
                  "create,00010,,Can,25.00,\ndisable,00002,,,,\ndelete,00003,,,,\n"),
          "IT-05", "history keeps the order");

    session_clear(&session);
    check(load_accounts(&bank, ACCOUNTS, &line) == OK && bank.slots[3].state == SLOT_EMPTY &&
          !bank.slots[2].active, "IT-06", "saved changes are read back");
    session_login(&session, &bank, ROLE_STANDARD, "Can");
    check(process_deposit(&bank, &session, 10, "", 100) == OK && bank.slots[10].balance == 2595,
          "IT-06", "the new account works in the next session");
}

int main(void)
{
    test_transfer();
    test_rejection();
    test_plan_and_fee();
    test_admin_changes();
    session_clear(&session);
    remove(ACCOUNTS);
    remove(HISTORY);
    return check_result();
}
