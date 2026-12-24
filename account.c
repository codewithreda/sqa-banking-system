#include "account.h"

#include <string.h>

#include "session.h"

ErrorCode authorize_account(const Bank *bank, const Session *session,
                            int id, const char *owner)
{
    const Account *account = &bank->slots[id];
    const char *expected = session->role == ROLE_STANDARD ? session->owner : owner;

    if (account->state != SLOT_USED) {
        return ERR_NOT_FOUND;
    }
    if (account->created_this_session) {
        return ERR_NEW_ACCOUNT;
    }
    if (strcmp(account->owner, expected) != 0) {
        return ERR_OWNER_MISMATCH;
    }
    return OK;
}

static void add_simple_record(Session *session, Command command, int id)
{
    Record record = {0};
    record.command = command;
    record.account_id = id;
    session_add_record(session, &record);
}

ErrorCode create_account(Bank *bank, Session *session, int id,
                         const char *owner, Money initial_balance)
{
    Account *account = &bank->slots[id];

    if (account->state == SLOT_USED) {
        return ERR_NUMBER_IN_USE;
    }
    if (account->state == SLOT_DELETED) {
        return ERR_NUMBER_DELETED;
    }
    if (initial_balance > MAX_BALANCE) {
        return ERR_MAX_BALANCE;
    }
    if (session_reserve_record(session) != OK) {
        return ERR_MEMORY;
    }

    account->state = SLOT_USED;
    strcpy(account->owner, owner);
    account->active = true;
    account->created_this_session = true;
    account->plan = PLAN_SP;
    account->balance = initial_balance;
    account->transaction_count = 1;

    Record record = {0};
    record.command = CMD_CREATE;
    record.account_id = id;
    strcpy(record.owner, owner);
    record.amount = initial_balance;
    session_add_record(session, &record);
    return OK;
}

ErrorCode delete_account(Bank *bank, Session *session, int id, const char *owner)
{
    ErrorCode error = authorize_account(bank, session, id, owner);
    if (error != OK) {
        return error;
    }
    if (session_reserve_record(session) != OK) {
        return ERR_MEMORY;
    }

    bank->slots[id].state = SLOT_DELETED;
    add_simple_record(session, CMD_DELETE, id);
    return OK;
}

ErrorCode disable_account(Bank *bank, Session *session, int id, const char *owner)
{
    ErrorCode error = authorize_account(bank, session, id, owner);
    if (error != OK) {
        return error;
    }
    Account *account = &bank->slots[id];
    if (!account->active) {
        return ERR_DISABLED;
    }
    if (session_reserve_record(session) != OK) {
        return ERR_MEMORY;
    }

    account->active = false;
    account->transaction_count++;
    add_simple_record(session, CMD_DISABLE, id);
    return OK;
}

ErrorCode change_plan(Bank *bank, Session *session, int id, const char *owner)
{
    ErrorCode error = authorize_account(bank, session, id, owner);
    if (error != OK) {
        return error;
    }
    Account *account = &bank->slots[id];
    if (!account->active) {
        return ERR_DISABLED;
    }
    if (account->plan == PLAN_NP) {
        return ERR_ALREADY_NP;
    }
    if (session_reserve_record(session) != OK) {
        return ERR_MEMORY;
    }

    account->plan = PLAN_NP;
    account->transaction_count++;
    add_simple_record(session, CMD_CHANGEPLAN, id);
    return OK;
}
