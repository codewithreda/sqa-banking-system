#include "session.h"

#include <stdlib.h>
#include <string.h>

static bool is_admin_command(Command command)
{
    return command == CMD_CREATE || command == CMD_DELETE ||
           command == CMD_DISABLE || command == CMD_CHANGEPLAN;
}

ErrorCode session_check_command(const Session *session, Command command)
{
    if (command == CMD_LOGIN) {
        return session->role == ROLE_NONE ? OK : ERR_ALREADY_LOGGED_IN;
    }
    if (session->role == ROLE_NONE) {
        return ERR_NOT_LOGGED_IN;
    }
    if (is_admin_command(command) && session->role != ROLE_ADMIN) {
        return ERR_PERMISSION;
    }
    return OK;
}

static bool has_active_account(const Bank *bank, const char *owner)
{
    for (int id = 1; id <= MAX_ACCOUNT_ID; id++) {
        const Account *account = &bank->slots[id];
        if (account->state == SLOT_USED && account->active &&
            strcmp(account->owner, owner) == 0) {
            return true;
        }
    }
    return false;
}

ErrorCode session_login(Session *session, const Bank *bank, Role role, const char *owner)
{
    if (role == ROLE_STANDARD && !has_active_account(bank, owner)) {
        return ERR_LOGIN_FAILED;
    }
    session_clear(session);
    session->role = role;
    if (role == ROLE_STANDARD) {
        strcpy(session->owner, owner);
    }
    return OK;
}

void session_clear(Session *session)
{
    free(session->history);
    memset(session, 0, sizeof *session);
}

ErrorCode session_check_limit(const Session *session, Money total,
                              Money amount, Money limit)
{
    if (session->role == ROLE_ADMIN) {
        return OK;
    }
    if (total + amount > limit) {
        return ERR_LIMIT;
    }
    return OK;
}

ErrorCode session_reserve_record(Session *session)
{
    if (session->history_count < session->history_capacity) {
        return OK;
    }
    size_t capacity = session->history_capacity == 0 ? 16 : session->history_capacity * 2;
    Record *history = realloc(session->history, capacity * sizeof *history);
    if (history == NULL) {
        return ERR_MEMORY;
    }
    session->history = history;
    session->history_capacity = capacity;
    return OK;
}

void session_add_record(Session *session, const Record *record)
{
    session->history[session->history_count] = *record;
    session->history_count++;
}
