#include "validation.h"
#include <string.h>

#define MAX_LIRA 1000000000LL

static const char *const COMMAND_NAMES[CMD_COUNT] = {
    [CMD_LOGIN]      = "login",
    [CMD_LOGOUT]     = "logout",
    [CMD_WITHDRAWAL] = "withdrawal",
    [CMD_TRANSFER]   = "transfer",
    [CMD_PAYBILL]    = "paybill",
    [CMD_DEPOSIT]    = "deposit",
    [CMD_CREATE]     = "create",
    [CMD_DELETE]     = "delete",
    [CMD_DISABLE]    = "disable",
    [CMD_CHANGEPLAN] = "changeplan",
};

static const char *const COMPANY_NAMES[COMPANY_COUNT] = {
    [COMPANY_EC] = "EC",
    [COMPANY_CQ] = "CQ",
    [COMPANY_FI] = "FI",
};

static bool is_digit(char c)
{
    return c >= '0' && c <= '9';
}

bool parse_command(const char *text, Command *command)
{
    for (int i = 0; i < CMD_COUNT; i++) {
        if (strcmp(text, COMMAND_NAMES[i]) == 0) {
            *command = (Command)i;
            return true;
        }
    }
    return false;
}

const char *command_name(Command command)
{
    return COMMAND_NAMES[command];
}

bool parse_mode(const char *text, Role *role)
{
    if (strcmp(text, "standard") == 0) {
        *role = ROLE_STANDARD;
        return true;
    }
    if (strcmp(text, "admin") == 0) {
        *role = ROLE_ADMIN;
        return true;
    }
    return false;
}

bool parse_account_id(const char *text, int *id)
{
    int value = 0;

    if (strlen(text) != 5) {
        return false;
    }
    for (int i = 0; i < 5; i++) {
        if (!is_digit(text[i])) {
            return false;
        }
        value = value * 10 + (text[i] - '0');
    }
    if (value == 0) {
        return false;
    }
    *id = value;
    return true;
}

static int utf8_char_length(const unsigned char *s)
{
    int length;

    if (s[0] < 0x80) return 1;
    if (s[0] >= 0xC2 && s[0] <= 0xDF) length = 2;
    else if (s[0] >= 0xE0 && s[0] <= 0xEF) length = 3;
    else if (s[0] >= 0xF0 && s[0] <= 0xF4) length = 4;
    else return 0;

    for (int i = 1; i < length; i++) {
        if ((s[i] & 0xC0) != 0x80) return 0;
    }
    if (s[0] == 0xE0 && s[1] < 0xA0) return 0;  
    if (s[0] == 0xED && s[1] > 0x9F) return 0;  
    if (s[0] == 0xF0 && s[1] < 0x90) return 0; 
    if (s[0] == 0xF4 && s[1] > 0x8F) return 0;  
    return length;
}

bool is_valid_name(const char *name)
{
    const unsigned char *s = (const unsigned char *)name;
    int characters = 0;
    bool has_non_space = false;

    while (*s != '\0') {
        int length = utf8_char_length(s);
        if (length == 0 || *s == ',' || *s == '"' || *s == '\n' || *s == '\r') { return false; }
        if (*s != ' ') { has_non_space = true; }

        characters++;

        if (characters > MAX_NAME_CHARS) { return false; }
        s += length;
    }
    return has_non_space;
}

bool parse_company(const char *text, Company *company)
{
    for (int i = 0; i < COMPANY_COUNT; i++) {
        if (strcmp(text, COMPANY_NAMES[i]) == 0) {
            *company = (Company)i;
            return true;
        }
    }
    return false;
}

const char *company_name(Company company)
{
    return COMPANY_NAMES[company];
}

bool parse_amount(const char *text, Money *amount)
{
    Money lira = 0;
    Money kurus = 0;

    if (!is_digit(*text)) {
        return false;
    }
    while (is_digit(*text)) {
        lira = lira * 10 + (*text - '0');
        if (lira > MAX_LIRA) {
            lira = MAX_LIRA;
        }
        text++;
    }
    if (*text == '.') {
        text++;
        if (!is_digit(*text)) {
            return false;
        }
        kurus = (*text - '0') * 10;
        text++;
        if (is_digit(*text)) {
            kurus += *text - '0';
            text++;
        }
    }
    if (*text != '\0') {
        return false;
    }
    *amount = lira * 100 + kurus;
    return true;
}
