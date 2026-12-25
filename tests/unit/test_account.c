#include <string.h>

#include "account.h"
#include "check.h"
#include "session.h"

static Bank bank;
static Session session;

static void reset(void)
{
    static const char *const owners[] = {"", "Ali", "Veli", "Ayse"};
    session_clear(&session);
    session.role = ROLE_ADMIN;
    memset(&bank, 0, sizeof bank);
    for (int id = 1; id <= 3; id++) {
        bank.slots[id].state = SLOT_USED;
        bank.slots[id].active = id != 3;
        bank.slots[id].plan = id == 2 ? PLAN_NP : PLAN_SP;
        bank.slots[id].balance = 1000;
        strcpy(bank.slots[id].owner, owners[id]);
    }
}

static void test_create(void)
{
    reset();
    check(create_account(&bank, &session, 10, "Can", 12345) == OK, "UT-A01", "create accepted");
    const Account *account = &bank.slots[10];
    check(account->state == SLOT_USED && account->active && account->plan == PLAN_SP &&
          account->balance == 12345 && account->transaction_count == 1 &&
          strcmp(account->owner, "Can") == 0, "UT-A01", "active SP account with count 1");
    check(session.history_count == 1 && session.history[0].command == CMD_CREATE &&
          session.history[0].amount == 12345 && strcmp(session.history[0].owner, "Can") == 0,
          "UT-A01", "history record holds owner and initial balance");

    check(create_account(&bank, &session, 1, "Can", 0) == ERR_NUMBER_IN_USE, "UT-A02", "number in use");
    check(create_account(&bank, &session, 3, "Can", 0) == ERR_NUMBER_IN_USE,
          "UT-A02", "the number of a disabled account is in use");
    check(create_account(&bank, &session, 11, "Can", 10000000) == ERR_MAX_BALANCE,
          "UT-A03", "100000.00 is rejected");
    check(bank.slots[11].state == SLOT_EMPTY, "UT-A03", "rejected create leaves the slot empty");
    check(create_account(&bank, &session, 11, "Can", 9999999) == OK, "UT-A03", "99999.99 is accepted");
    check(create_account(&bank, &session, 12, "Can", 0) == OK, "UT-A03", "0.00 is accepted");
}

static void test_new_account_is_locked(void)
{
    reset();
    create_account(&bank, &session, 10, "Can", 500);
    check(delete_account(&bank, &session, 10, "Can") == ERR_NEW_ACCOUNT &&
          disable_account(&bank, &session, 10, "Can") == ERR_NEW_ACCOUNT &&
          change_plan(&bank, &session, 10, "Can") == ERR_NEW_ACCOUNT,
          "UT-A04", "no command may use an account created this session");
}

static void test_delete(void)
{
    reset();
    check(delete_account(&bank, &session, 1, "Ali") == OK && bank.slots[1].state == SLOT_DELETED,
          "UT-A05", "active account with a balance is deleted");
    check(delete_account(&bank, &session, 3, "Ayse") == OK && bank.slots[3].state == SLOT_DELETED,
          "UT-A05", "disabled account is deleted");
    check(delete_account(&bank, &session, 1, "Ali") == ERR_NOT_FOUND, "UT-A05", "second delete is rejected");
    check(create_account(&bank, &session, 1, "Ali", 0) == ERR_NUMBER_DELETED,
          "UT-A06", "a deleted number is not reused in the session");
}

static void test_disable(void)
{
    reset();
    check(disable_account(&bank, &session, 1, "Ali") == OK && !bank.slots[1].active &&
          bank.slots[1].transaction_count == 1, "UT-A07", "disable changes status and count");
    check(disable_account(&bank, &session, 1, "Ali") == ERR_DISABLED &&
          bank.slots[1].transaction_count == 1, "UT-A07", "second disable is rejected");
}

static void test_change_plan(void)
{
    reset();
    check(change_plan(&bank, &session, 1, "Ali") == OK && bank.slots[1].plan == PLAN_NP &&
          bank.slots[1].transaction_count == 1, "UT-A08", "SP becomes NP and count increases");
    check(change_plan(&bank, &session, 1, "Ali") == ERR_ALREADY_NP, "UT-A08", "repeat is rejected");
    check(change_plan(&bank, &session, 2, "Veli") == ERR_ALREADY_NP, "UT-A08", "NP account is rejected");
    check(change_plan(&bank, &session, 3, "Ayse") == ERR_DISABLED && bank.slots[3].plan == PLAN_SP,
          "UT-A08", "disabled account is rejected");
    check(change_plan(&bank, &session, 9, "Ali") == ERR_NOT_FOUND, "UT-A08", "missing account is rejected");
}

static void test_authorize(void)
{
    reset();
    check(authorize_account(&bank, &session, 1, "Ali") == OK, "UT-A09", "admin with the right name");
    check(authorize_account(&bank, &session, 1, "ali") == ERR_OWNER_MISMATCH, "UT-A09", "names are case-sensitive");
    check(authorize_account(&bank, &session, 9, "Ali") == ERR_NOT_FOUND, "UT-A09", "missing account");
    check(delete_account(&bank, &session, 1, "Veli") == ERR_OWNER_MISMATCH &&
          disable_account(&bank, &session, 1, "Veli") == ERR_OWNER_MISMATCH &&
          change_plan(&bank, &session, 1, "Veli") == ERR_OWNER_MISMATCH,
          "UT-A10", "all three commands need the right owner");
    check(session.history_count == 0, "UT-A10", "rejected commands leave no record");

    session.role = ROLE_STANDARD;
    strcpy(session.owner, "Veli");
    check(authorize_account(&bank, &session, 2, "Ali") == OK &&
          authorize_account(&bank, &session, 1, "Ali") == ERR_OWNER_MISMATCH,
          "UT-A09", "a standard session uses the name given at login");
}

int main(void)
{
    test_create();
    test_new_account_is_locked();
    test_delete();
    test_disable();
    test_change_plan();
    test_authorize();
    session_clear(&session);
    return check_result();
}
