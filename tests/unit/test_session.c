#include <string.h>

#include "check.h"
#include "errors.h"
#include "session.h"

static Bank bank;
static Session session;

static void test_permissions(void)
{
    session_clear(&session);
    for (int c = 0; c < CMD_COUNT; c++) {
        ErrorCode expected = c == CMD_LOGIN ? OK : ERR_NOT_LOGGED_IN;
        check(session_check_command(&session, (Command)c) == expected,
              "UT-S01", "before login only login is allowed");
    }
    session.role = ROLE_STANDARD;
    for (int c = 0; c < CMD_COUNT; c++) {
        bool admin_only = c == CMD_CREATE || c == CMD_DELETE || c == CMD_DISABLE || c == CMD_CHANGEPLAN;
        ErrorCode expected = c == CMD_LOGIN ? ERR_ALREADY_LOGGED_IN : admin_only ? ERR_PERMISSION : OK;
        check(session_check_command(&session, (Command)c) == expected, "UT-S02", "standard permissions");
    }
    session.role = ROLE_ADMIN;
    for (int c = 0; c < CMD_COUNT; c++) {
        ErrorCode expected = c == CMD_LOGIN ? ERR_ALREADY_LOGGED_IN : OK;
        check(session_check_command(&session, (Command)c) == expected, "UT-S03", "admin permissions");
    }
}

static void put(int id, const char *owner, bool active)
{
    bank.slots[id].state = SLOT_USED;
    bank.slots[id].active = active;
    strcpy(bank.slots[id].owner, owner);
}

static void test_login(void)
{
    put(1, "Ayse", false);
    put(2, "Ali", false);
    put(MAX_ACCOUNT_ID, "Ali", true);
    session_clear(&session);
    check(session_login(&session, &bank, ROLE_STANDARD, "Can") == ERR_LOGIN_FAILED &&
          session.role == ROLE_NONE, "UT-S04", "unknown name stays logged out");
    check(session_login(&session, &bank, ROLE_STANDARD, "Ayse") == ERR_LOGIN_FAILED,
          "UT-S04", "a name with only disabled accounts cannot log in");
    check(session_login(&session, &bank, ROLE_STANDARD, "ALI") == ERR_LOGIN_FAILED,
          "UT-S04", "names are case-sensitive");
    check(session_login(&session, &bank, ROLE_STANDARD, "Ali") == OK &&
          session.role == ROLE_STANDARD && strcmp(session.owner, "Ali") == 0,
          "UT-S05", "one active account is enough, even the last one");
    session_clear(&session);
    check(session_login(&session, &bank, ROLE_ADMIN, "") == OK && session.role == ROLE_ADMIN,
          "UT-S05", "admin needs no name");
}

static void test_limit(void)
{
    session_clear(&session);
    session.role = ROLE_STANDARD;
    check(session_check_limit(&session, 40000, 9999, 50000) == OK, "UT-S06", "just below the limit");
    check(session_check_limit(&session, 40000, 10000, 50000) == OK, "UT-S06", "exactly the limit");
    check(session_check_limit(&session, 40000, 10001, 50000) == ERR_LIMIT, "UT-S06", "just above the limit");
    session.role = ROLE_ADMIN;
    check(session_check_limit(&session, 40000, 99999, 50000) == OK, "UT-S06", "admin is exempt");
}

static void test_history(void)
{
    Record record = {0};
    bool ordered = true;

    session_clear(&session);
    for (int i = 0; i < 40; i++) {
        record.account_id = i;
        if (session_reserve_record(&session) != OK) break;
        session_add_record(&session, &record);
    }
    for (size_t i = 0; i < session.history_count; i++) {
        ordered = ordered && session.history[i].account_id == (int)i;
    }
    check(session.history_count == 40 && ordered, "UT-S07", "40 records are kept in order as the list grows");
    session.withdrawn = 5;
    session_clear(&session);
    check(session.history == NULL && session.history_count == 0 && session.withdrawn == 0 &&
          session.role == ROLE_NONE, "UT-S08", "clear resets counters, role and history");
}

static void test_error_texts(void)
{
    bool complete = true, unique = true;
    for (int i = 0; i < ERR_COUNT; i++) {
        const char *name = error_name((ErrorCode)i);
        if (name == NULL || *name == '\0' || error_message((ErrorCode)i) == NULL) {
            complete = false;
            continue;
        }
        for (int j = 0; j < i; j++) {
            unique = unique && strcmp(name, error_name((ErrorCode)j)) != 0;
        }
    }
    check(complete, "UT-S09", "every error code has a name and a message");
    check(unique, "UT-S09", "names are unique");
}

int main(void)
{
    test_permissions();
    test_login();
    test_limit();
    test_history();
    test_error_texts();
    return check_result();
}
