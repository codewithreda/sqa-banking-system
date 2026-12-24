#include "transactions.h"

#include "accounts.h"
#include "session.h"

Money transaction_fee(const Account *account)
{
    return account->plan == PLAN_SP ? FEE_SP : FEE_NP;
}

static ErrorCode check_initiator(const Bank *bank, const Session *session,
                                 int id, const char *owner)
{
    ErrorCode error = account_authorize(bank, session, id, owner);
    if (error != OK) {
        return error;
    }
    if (!bank->slots[id].active) {
        return ERR_DISABLED;
    }
    return OK;
}

static ErrorCode check_target(const Bank *bank, int id)
{
    const Account *target = &bank->slots[id];
    if (target->state != SLOT_USED) {
        return ERR_TARGET_NOT_FOUND;
    }
    if (target->created_this_session) {
        return ERR_TARGET_NEW;
    }
    if (!target->active) {
        return ERR_TARGET_DISABLED;
    }
    return OK;
}

ErrorCode transaction_withdraw(Bank *bank, Session *session, int id,
                               const char *owner, Money amount)
{
    if (amount <= 0) {
        return ERR_ZERO_AMOUNT;
    }
    ErrorCode error = check_initiator(bank, session, id, owner);
    if (error != OK) {
        return error;
    }
    error = session_check_limit(session, session->withdrawn, amount, WITHDRAWAL_LIMIT);
    if (error != OK) {
        return error;
    }
    Account *account = &bank->slots[id];
    Money new_balance = account->balance - amount - transaction_fee(account);
    if (new_balance < 0) {
        return ERR_FUNDS;
    }
    if (session_reserve_record(session) != OK) {
        return ERR_MEMORY;
    }

    account->balance = new_balance;
    account->transaction_count++;
    session->withdrawn += amount;

    Record record = {0};
    record.command = CMD_WITHDRAWAL;
    record.account_id = id;
    record.amount = amount;
    session_add_record(session, &record);
    return OK;
}

ErrorCode transaction_transfer(Bank *bank, Session *session, int source_id,
                               const char *owner, int target_id, Money amount)
{
    if (amount <= 0) {
        return ERR_ZERO_AMOUNT;
    }
    if (source_id == target_id) {
        return ERR_SAME_ACCOUNT;
    }
    ErrorCode error = check_initiator(bank, session, source_id, owner);
    if (error != OK) {
        return error;
    }
    error = check_target(bank, target_id);
    if (error != OK) {
        return error;
    }
    error = session_check_limit(session, session->transferred, amount, TRANSFER_LIMIT);
    if (error != OK) {
        return error;
    }
    Account *source = &bank->slots[source_id];
    Account *target = &bank->slots[target_id];
    Money new_source = source->balance - amount - transaction_fee(source);
    Money new_target = target->balance + amount;
    if (new_source < 0) {
        return ERR_FUNDS;
    }
    if (new_target > MAX_BALANCE) {
        return ERR_MAX_BALANCE;
    }
    if (session_reserve_record(session) != OK) {
        return ERR_MEMORY;
    }

    source->balance = new_source;
    target->balance = new_target;
    source->transaction_count++;
    target->transaction_count++;
    session->transferred += amount;

    Record record = {0};
    record.command = CMD_TRANSFER;
    record.account_id = source_id;
    record.target_id = target_id;
    record.amount = amount;
    session_add_record(session, &record);
    return OK;
}

ErrorCode transaction_paybill(Bank *bank, Session *session, int id,
                              const char *owner, Company company, Money amount)
{
    if (amount <= 0) {
        return ERR_ZERO_AMOUNT;
    }
    ErrorCode error = check_initiator(bank, session, id, owner);
    if (error != OK) {
        return error;
    }
    error = session_check_limit(session, session->billed[company], amount, PAYBILL_LIMIT);
    if (error != OK) {
        return error;
    }
    Account *account = &bank->slots[id];
    Money new_balance = account->balance - amount - transaction_fee(account);
    if (new_balance < 0) {
        return ERR_FUNDS;
    }
    if (session_reserve_record(session) != OK) {
        return ERR_MEMORY;
    }

    account->balance = new_balance;
    account->transaction_count++;
    session->billed[company] += amount;

    Record record = {0};
    record.command = CMD_PAYBILL;
    record.account_id = id;
    record.amount = amount;
    record.company = company;
    session_add_record(session, &record);
    return OK;
}

ErrorCode transaction_deposit(Bank *bank, Session *session, int id,
                              const char *owner, Money amount)
{
    if (amount <= 0) {
        return ERR_ZERO_AMOUNT;
    }
    ErrorCode error = check_initiator(bank, session, id, owner);
    if (error != OK) {
        return error;
    }
    Account *account = &bank->slots[id];
    Money new_balance = account->balance + amount - transaction_fee(account);
    if (new_balance < 0) {
        return ERR_FUNDS;
    }
    if (new_balance > MAX_BALANCE) {
        return ERR_MAX_BALANCE;
    }
    if (session_reserve_record(session) != OK) {
        return ERR_MEMORY;
    }

    account->balance = new_balance;
    account->transaction_count++;

    Record record = {0};
    record.command = CMD_DEPOSIT;
    record.account_id = id;
    record.amount = amount;
    session_add_record(session, &record);
    return OK;
}
