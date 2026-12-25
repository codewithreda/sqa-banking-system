/* Unit tests for transaction.c: fees, limits, balances and accepted changes. */
#include <string.h>

#include "check.h"
#include "session.h"
#include "transaction.h"

static Bank bank;
static Session session;

static void put(int id, const char *owner, Money balance, Plan plan)
{
    Account *account = &bank.slots[id];
    account->state = SLOT_USED;
    account->active = true;
    account->plan = plan;
    account->balance = balance;
    strcpy(account->owner, owner);
}

/* 1 and 2 belong to Ali, 3 to Veli, 4 is disabled, 5 was created this session. */
static void reset(Role role)
{
    session_clear(&session);
    memset(&bank, 0, sizeof bank);
    put(1, "Ali", 1000000, PLAN_SP);
    put(2, "Ali", 1000000, PLAN_NP);
    put(3, "Veli", 5000, PLAN_SP);
    put(4, "Ali", 5000, PLAN_SP);
    bank.slots[4].active = false;
    put(5, "Ali", 5000, PLAN_SP);
    bank.slots[5].created_this_session = true;
    session.role = role;
    if (role == ROLE_STANDARD) {
        strcpy(session.owner, "Ali");
    }
}

static bool account_is(int id, Money balance, long long count)
{
    return bank.slots[id].balance == balance && bank.slots[id].transaction_count == count;
}

static bool nothing_changed(void)
{
    return account_is(1, 1000000, 0) && account_is(2, 1000000, 0) && account_is(3, 5000, 0) &&
           account_is(4, 5000, 0) && account_is(5, 5000, 0) && session.history_count == 0 &&
           session.withdrawn == 0 && session.transferred == 0 && session.billed[COMPANY_EC] == 0;
}

static void test_fee(void)
{
    reset(ROLE_STANDARD);
    check(calculate_fee(&bank.slots[1]) == 5, "UT-T01", "SP fee is 5 kurus");
    check(calculate_fee(&bank.slots[2]) == 10, "UT-T01", "NP fee is 10 kurus");
}

static void test_accepted(void)
{
    reset(ROLE_STANDARD);
    check(process_withdrawal(&bank, &session, 1, "", 20000) == OK, "UT-T02", "withdrawal accepted");
    check(account_is(1, 979995, 1), "UT-T02", "amount and fee deducted, count is 1");
    check(session.withdrawn == 20000, "UT-T02", "the limit counter excludes the fee");

    reset(ROLE_STANDARD);
    check(process_deposit(&bank, &session, 2, "", 20000) == OK, "UT-T03", "deposit accepted");
    check(account_is(2, 1019990, 1), "UT-T03", "amount added and NP fee deducted");

    reset(ROLE_STANDARD);
    check(process_transfer(&bank, &session, 1, "", 3, 10000) == OK, "UT-T04", "transfer accepted");
    check(account_is(1, 989995, 1), "UT-T04", "source pays the amount and the fee");
    check(account_is(3, 15000, 1), "UT-T04", "target receives the full amount");
    check(session.transferred == 10000, "UT-T04", "transfer counter updated");

    reset(ROLE_STANDARD);
    check(process_paybill(&bank, &session, 1, "", COMPANY_CQ, 5000) == OK, "UT-T05", "paybill accepted");
    check(account_is(1, 994995, 1), "UT-T05", "amount and fee deducted");
    check(session.billed[COMPANY_CQ] == 5000 && session.billed[COMPANY_EC] == 0,
          "UT-T05", "only the counter of this company changes");
}

static void test_records(void)
{
    reset(ROLE_STANDARD);
    process_transfer(&bank, &session, 1, "", 3, 10000);
    process_paybill(&bank, &session, 1, "", COMPANY_FI, 5000);
    check(session.history_count == 2, "UT-T06", "one record for each accepted change");
    check(session.history[0].command == CMD_TRANSFER && session.history[0].account_id == 1 &&
          session.history[0].target_id == 3 && session.history[0].amount == 10000,
          "UT-T06", "transfer record");
    check(session.history[1].command == CMD_PAYBILL && session.history[1].company == COMPANY_FI,
          "UT-T06", "paybill record");
}

static void test_limits(void)
{
    reset(ROLE_STANDARD);
    check(process_withdrawal(&bank, &session, 1, "", 30000) == OK &&
          process_withdrawal(&bank, &session, 2, "", 20000) == OK,
          "UT-T07", "500.00 over two accounts of one owner is accepted");
    check(process_withdrawal(&bank, &session, 1, "", 1) == ERR_LIMIT, "UT-T07", "500.01 is rejected");

    reset(ROLE_STANDARD);
    check(process_transfer(&bank, &session, 1, "", 3, 100000) == OK, "UT-T08", "1000.00 is accepted");
    check(process_transfer(&bank, &session, 1, "", 3, 1) == ERR_LIMIT, "UT-T08", "1000.01 is rejected");

    reset(ROLE_STANDARD);
    check(process_paybill(&bank, &session, 1, "", COMPANY_EC, 200000) == OK, "UT-T09", "EC 2000.00 is accepted");
    check(process_paybill(&bank, &session, 1, "", COMPANY_EC, 1) == ERR_LIMIT, "UT-T09", "EC 2000.01 is rejected");
    check(process_paybill(&bank, &session, 1, "", COMPANY_FI, 200000) == OK, "UT-T09", "FI has its own total");

    reset(ROLE_ADMIN);
    check(process_withdrawal(&bank, &session, 1, "Ali", 50001) == OK, "UT-T10", "an admin has no limit");
}

static void test_balance_limits(void)
{
    reset(ROLE_STANDARD);
    bank.slots[1].balance = 50005;
    check(process_withdrawal(&bank, &session, 1, "", 50000) == OK && bank.slots[1].balance == 0,
          "UT-T11", "500.05 is enough to withdraw 500.00");
    reset(ROLE_STANDARD);
    bank.slots[1].balance = 50004;
    check(process_withdrawal(&bank, &session, 1, "", 50000) == ERR_FUNDS, "UT-T11", "500.04 is not enough");
    check(process_transfer(&bank, &session, 1, "", 3, 50000) == ERR_FUNDS, "UT-T11", "same rule for transfer");
    check(process_paybill(&bank, &session, 1, "", COMPANY_EC, 50000) == ERR_FUNDS, "UT-T11", "same rule for paybill");
    check(bank.slots[1].balance == 50004 && session.history_count == 0, "UT-T11", "nothing changed");

    reset(ROLE_STANDARD);
    bank.slots[1].balance = 9999904;
    check(process_deposit(&bank, &session, 1, "", 100) == OK && bank.slots[1].balance == 9999999,
          "UT-T12", "a deposit may reach 99999.99 after the fee");
    check(process_deposit(&bank, &session, 1, "", 6) == ERR_MAX_BALANCE, "UT-T12", "one kurus more is rejected");
    bank.slots[1].balance = 0;
    check(process_deposit(&bank, &session, 1, "", 4) == ERR_FUNDS, "UT-T12", "a deposit must cover its fee");

    reset(ROLE_STANDARD);
    bank.slots[3].balance = 9999900;
    check(process_transfer(&bank, &session, 1, "", 3, 99) == OK, "UT-T13", "target may reach 99999.99");
    check(process_transfer(&bank, &session, 1, "", 3, 1) == ERR_MAX_BALANCE, "UT-T13", "target may not exceed it");
    check(account_is(1, 999896, 1), "UT-T13", "source is unchanged by the rejected transfer");
}

static void test_rejected(void)
{
    static const struct { int id; ErrorCode expected; const char *detail; } source[] = {
        {9, ERR_NOT_FOUND, "account does not exist"},
        {5, ERR_NEW_ACCOUNT, "account created this session"},
        {3, ERR_OWNER_MISMATCH, "account of another owner"},
        {4, ERR_DISABLED, "disabled account"}
    };
    static const struct { int id; ErrorCode expected; const char *detail; } target[] = {
        {9, ERR_TARGET_NOT_FOUND, "target does not exist"},
        {5, ERR_TARGET_NEW, "target created this session"},
        {4, ERR_TARGET_DISABLED, "target is disabled"},
        {1, ERR_SAME_ACCOUNT, "target equals source"}
    };

    reset(ROLE_STANDARD);
    for (size_t i = 0; i < sizeof source / sizeof *source; i++) {
        int id = source[i].id;
        check(process_withdrawal(&bank, &session, id, "", 100) == source[i].expected &&
              process_deposit(&bank, &session, id, "", 100) == source[i].expected &&
              process_paybill(&bank, &session, id, "", COMPANY_EC, 100) == source[i].expected &&
              process_transfer(&bank, &session, id, "", 2, 100) == source[i].expected,
              "UT-T14", source[i].detail);
    }
    for (size_t i = 0; i < sizeof target / sizeof *target; i++) {
        check(process_transfer(&bank, &session, 1, "", target[i].id, 100) == target[i].expected,
              "UT-T15", target[i].detail);
    }
    check(process_withdrawal(&bank, &session, 1, "", 0) == ERR_ZERO_AMOUNT &&
          process_deposit(&bank, &session, 1, "", 0) == ERR_ZERO_AMOUNT &&
          process_paybill(&bank, &session, 1, "", COMPANY_EC, 0) == ERR_ZERO_AMOUNT &&
          process_transfer(&bank, &session, 1, "", 3, 0) == ERR_ZERO_AMOUNT,
          "UT-T16", "zero amount is rejected by all four commands");
    check(nothing_changed(), "UT-T17", "no rejected command changed any data");

    reset(ROLE_ADMIN);
    check(process_withdrawal(&bank, &session, 3, "Ali", 100) == ERR_OWNER_MISMATCH,
          "UT-T18", "an admin must give the right owner name");
    check(process_withdrawal(&bank, &session, 3, "Veli", 100) == OK, "UT-T18", "right owner name is accepted");
}

int main(void)
{
    test_fee();
    test_accepted();
    test_records();
    test_limits();
    test_balance_limits();
    test_rejected();
    session_clear(&session);
    return check_result();
}
