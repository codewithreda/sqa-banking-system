#include <stdio.h>
#include <string.h>

#include "file_io.h"
#include "validation.h"

#define ACCOUNTS "test_accounts.tmp"
#define HISTORY  "test_history.tmp"
#define HEADER   "account_id,owner,status,balance,plan,transaction_count\n"

static Bank bank;
static int passed, failed;

static void check(bool condition, const char *id, const char *detail)
{
    if (condition) {
        passed++;
    } else {
        failed++;
        printf("FAIL %s: %s\n", id, detail);
    }
}

static void write_bytes(const char *path, const char *data, size_t size)
{
    FILE *file = fopen(path, "wb");
    if (file == NULL) return;
    fwrite(data, 1, size, file);
    fclose(file);
}

static bool file_equals(const char *path, const char *expected)
{
    char data[2048];
    FILE *file = fopen(path, "rb");
    if (file == NULL) return false;
    size_t size = fread(data, 1, sizeof data - 1, file);
    fclose(file);
    data[size] = '\0';
    return strcmp(data, expected) == 0;
}

static void test_words(void)
{
    static const char *const names[CMD_COUNT] = {
        "login", "logout", "withdrawal", "transfer", "paybill", "deposit",
        "create", "delete", "disable", "changeplan"
    };
    static const char *const bad[] = {"", "Login", "login ", " login", "log", "\n"};
    Command command;
    Role role;
    Company company;

    for (int i = 0; i < CMD_COUNT; i++) {
        check(parse_command(names[i], &command) && command == (Command)i, "UT-V01", names[i]);
        check(strcmp(command_name((Command)i), names[i]) == 0, "UT-V02", names[i]);
    }
    for (size_t i = 0; i < sizeof bad / sizeof *bad; i++) {
        check(!parse_command(bad[i], &command), "UT-V03", bad[i]);
        check(!parse_mode(bad[i], &role), "UT-V05", bad[i]);
        check(!parse_company(bad[i], &company), "UT-V07", bad[i]);
    }
    check(parse_mode("standard", &role) && role == ROLE_STANDARD, "UT-V04", "standard");
    check(parse_mode("admin", &role) && role == ROLE_ADMIN, "UT-V04", "admin");
    check(parse_company("EC", &company) && company == COMPANY_EC, "UT-V06", "EC");
    check(parse_company("CQ", &company) && company == COMPANY_CQ, "UT-V06", "CQ");
    check(parse_company("FI", &company) && company == COMPANY_FI, "UT-V06", "FI");
    check(!parse_company("ec", &company), "UT-V07", "ec");
}

static void test_account_id(void)
{
    static const char *const bad[] = {
        "", "00000", "0001", "000001", "12X45", "-0001", " 0001", "+0001", "1.000", "\n"
    };
    int id;

    check(parse_account_id("00001", &id) && id == 1, "UT-V08", "00001");
    check(parse_account_id("99999", &id) && id == 99999, "UT-V08", "99999");
    for (size_t i = 0; i < sizeof bad / sizeof *bad; i++) {
        check(!parse_account_id(bad[i], &id), "UT-V09", bad[i]);
    }
}

static void test_amount(void)
{
    static const struct { const char *text; Money kurus; } good[] = {
        {"0", 0}, {"0.00", 0}, {"0.01", 1}, {"0.1", 10}, {"125", 12500}, {"125.5", 12550},
        {"125.50", 12550}, {"007", 700}, {"99999.99", 9999999}, {"100000.00", 10000000}
    };
    static const char *const bad[] = {
        "", ".5", "5.", "1.234", "-5", "+5", "abc", "1,5", "1.2.3", " 5", "5 ", "1e3", "0x10", "\n",
        "99999999999999999999999999x"
    };
    Money amount;

    for (size_t i = 0; i < sizeof good / sizeof *good; i++) {
        check(parse_amount(good[i].text, &amount) && amount == good[i].kurus,
              "UT-V10", good[i].text);
    }
    for (size_t i = 0; i < sizeof bad / sizeof *bad; i++) {
        check(!parse_amount(bad[i], &amount), "UT-V11", bad[i]);
    }
    check(parse_amount("99999999999999999999999999.99", &amount) && amount > MAX_BALANCE,
          "UT-V12", "a huge amount must stay large and positive");
}

static void test_name(void)
{
    static const char *const good[] = {
        "A", "Ahmet", "Ali Veli", " Ali ", "12345678901234567890",
        "\xC5\x9E\xC5\x9E\xC5\x9E\xC5\x9E\xC5\x9E\xC5\x9E\xC5\x9E\xC5\x9E\xC5\x9E\xC5\x9E"
        "\xC5\x9E\xC5\x9E\xC5\x9E\xC5\x9E\xC5\x9E\xC5\x9E\xC5\x9E\xC5\x9E\xC5\x9E\xC5\x9E",
        "\xE2\x82\xAC", "\xF0\x9F\x98\x80"
    };
    static const char *const bad[] = {
        "", " ", "    ", "123456789012345678901", "a,b", "a\"b", "a\nb", "a\rb",
        "\xFF", "\xC5", "\xC5" "a", "\xC0\x80", "\xE0\x80\x80", "\xED\xA0\x80",
        "\xF0\x80\x80\x80", "\xF4\x90\x80\x80", "\xE2\x82"
    };

    for (size_t i = 0; i < sizeof good / sizeof *good; i++) {
        check(is_valid_name(good[i]), "UT-V13", good[i]);
    }
    for (size_t i = 0; i < sizeof bad / sizeof *bad; i++) {
        check(!is_valid_name(bad[i]), "UT-V14", bad[i]);
    }
}

static void test_read_line(void)
{
    static const char data[] = "abc\r\n\n12345678\n1234567\nx\0y\nlast";
    char buffer[8];

    write_bytes(ACCOUNTS, data, sizeof data - 1);
    FILE *file = fopen(ACCOUNTS, "rb");
    if (file == NULL) {
        check(false, "UT-F01", "cannot open test file");
        return;
    }
    check(read_line(file, buffer, 8) == LINE_OK && !strcmp(buffer, "abc"), "UT-F01", "CRLF");
    check(read_line(file, buffer, 8) == LINE_OK && !strcmp(buffer, ""), "UT-F01", "empty line");
    check(read_line(file, buffer, 8) == LINE_BAD, "UT-F02", "too long");
    check(read_line(file, buffer, 8) == LINE_OK && !strcmp(buffer, "1234567"), "UT-F01", "exact fit");
    check(read_line(file, buffer, 8) == LINE_BAD, "UT-F02", "NUL byte");
    check(read_line(file, buffer, 8) == LINE_OK && !strcmp(buffer, "last"), "UT-F01", "no newline");
    check(read_line(file, buffer, 8) == LINE_END, "UT-F03", "end");
    fclose(file);
}

static ErrorCode load_text(const char *text, int *line)
{
    write_bytes(ACCOUNTS, text, strlen(text));
    *line = 0;
    return load_accounts(&bank, ACCOUNTS, line);
}

static void test_load(void)
{
    static const char *const bad[] = {
        "1,Ali,A,1.00,SP,0", "00000,Ali,A,1.00,SP,0", "00002,,A,1.00,SP,0",
        "00002,Ali,X,1.00,SP,0", "00002,Ali,a,1.00,SP,0", "00002,Ali,A,1.0,SP,0",
        "00002,Ali,A,1,SP,0", "00002,Ali,A,-1.00,SP,0", "00002,Ali,A,100000.00,SP,0",
        "00002,Ali,A,1.00,XX,0", "00002,Ali,A,1.00,SP,", "00002,Ali,A,1.00,SP,-1",
        "00002,Ali,A,1.00,SP,1x", "00002,Ali,A,1.00,SP", "00002,Ali,A,1.00,SP,0,",
        "00002,Ali,A,1.00,SP,9999999999999999999", "", "00001,Ali,A,1.00,SP,0"
    };
    char text[512];
    int line;

    check(load_text(HEADER "00002,Ali Can,D,99999.99,NP,7\r\n00001,Ay\xC5\x9F" "e,A,0.00,SP,0", &line) == OK,
          "UT-F04", "valid file");
    const Account *a = &bank.slots[1], *b = &bank.slots[2];
    check(a->state == SLOT_USED && a->active && a->balance == 0 && a->plan == PLAN_SP
          && !strcmp(a->owner, "Ay\xC5\x9F" "e"), "UT-F04", "account 00001");
    check(b->state == SLOT_USED && !b->active && b->balance == 9999999 && b->plan == PLAN_NP
          && b->transaction_count == 7, "UT-F04", "account 00002");

    check(load_text(HEADER, &line) == OK && bank.slots[1].state == SLOT_EMPTY,
          "UT-F05", "reloading clears old accounts");

    for (size_t i = 0; i < sizeof bad / sizeof *bad; i++) {
        snprintf(text, sizeof text, HEADER "00001,Veli,A,1.00,SP,0\n%s\n", bad[i]);
        check(load_text(text, &line) == ERR_FILE_RECORD && line == 3, "UT-F06", bad[i]);
    }
    check(load_text("", &line) == ERR_FILE_RECORD && line == 1, "UT-F07", "empty file");
    check(load_text("id,owner\n", &line) == ERR_FILE_RECORD && line == 1, "UT-F07", "wrong header");
    check(load_accounts(&bank, "no_such_file.csv", &line) == ERR_FILE_OPEN, "UT-F08", "missing");
}

static void test_save(void)
{
    static const char start[] =
        HEADER "00003,Ayse,D,50.05,NP,4\n00001,Ahmet,A,1500.00,SP,0\n00002,Eski,A,1.00,SP,0\n";
    static const char sorted[] =
        HEADER "00001,Ahmet,A,1500.00,SP,0\n00003,Ayse,D,50.05,NP,4\n";
    static const char empty_history[] = "command,account_id,target_id,owner,amount,company\n";
    
    Record records[] = {
        {CMD_WITHDRAWAL, 1, 2, "X", 20000, COMPANY_FI}, {CMD_DEPOSIT, 1, 2, "X", 5, COMPANY_FI},
        {CMD_TRANSFER, 1, 2, "X", 10000, COMPANY_FI},   {CMD_PAYBILL, 1, 2, "X", 5000, COMPANY_CQ},
        {CMD_CREATE, 4, 2, "Can", 0, COMPANY_FI},       {CMD_DELETE, 2, 2, "X", 9, COMPANY_FI},
        {CMD_DISABLE, 3, 2, "X", 9, COMPANY_FI},        {CMD_CHANGEPLAN, 3, 2, "X", 9, COMPANY_FI}
    };
    Session session = {0};
    int line;

    check(load_text(start, &line) == OK, "UT-F09", "load");
    bank.slots[2].state = SLOT_DELETED;
    check(save_session(&bank, &session, ACCOUNTS, HISTORY) == OK, "UT-F09", "save");
    check(file_equals(ACCOUNTS, sorted), "UT-F09", "sorted, deleted account omitted");
    check(file_equals(HISTORY, empty_history), "UT-F10", "header only");

    session.history = records;
    session.history_count = sizeof records / sizeof *records;
    check(save_session(&bank, &session, ACCOUNTS, HISTORY) == OK, "UT-F11", "save");
    check(file_equals(HISTORY,
        "command,account_id,target_id,owner,amount,company\n"
        "withdrawal,00001,,,200.00,\ndeposit,00001,,,0.05,\n"
        "transfer,00001,00002,,100.00,\npaybill,00001,,,50.00,CQ\n"
        "create,00004,,Can,0.00,\ndelete,00002,,,,\ndisable,00003,,,,\nchangeplan,00003,,,,\n"),
        "UT-F11", "history rows");

    bank.slots[1].balance = 0;
    check(save_session(&bank, &session, ACCOUNTS, "no_such_folder/history.csv") == ERR_FILE_SAVE,
          "UT-F12", "unwritable history");
    check(file_equals(ACCOUNTS, sorted), "UT-F12", "accounts untouched after failure");
}

int main(void)
{
    test_words();
    test_account_id();
    test_amount();
    test_name();
    test_read_line();
    test_load();
    test_save();
    remove(ACCOUNTS);
    remove(HISTORY);
    printf("%d passed, %d failed\n", passed, failed);
    return failed == 0 ? 0 : 1;
}
