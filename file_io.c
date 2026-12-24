#include "file_io.h"

#include <stdlib.h>
#include <string.h>

#ifdef _WIN32
#include <windows.h>
#endif

#include "validation.h"

#define ACCOUNTS_HEADER "account_id,owner,status,balance,plan,transaction_count"
#define HISTORY_HEADER  "command,account_id,target_id,owner,amount,company"
#define FIELD_COUNT 6
#define MAX_COUNT_DIGITS 18



LineStatus read_line(FILE *file, char *buffer, size_t size)
{
    size_t length = 0;
    bool bad = false;
    int c = fgetc(file);

    if (c == EOF) {
        return LINE_END;
    }
    while (c != EOF && c != '\n') {
        if (c == '\0' || length + 1 >= size) {
            bad = true;
        } else {
            buffer[length] = (char)c;
            length++;
        }
        c = fgetc(file);
    }
    if (length > 0 && buffer[length - 1] == '\r') {
        length--;
    }
    buffer[length] = '\0';
    return bad ? LINE_BAD : LINE_OK;
}

static bool split_fields(char *line, char *fields[FIELD_COUNT])
{
    int count = 1;

    fields[0] = line;
    for (char *c = line; *c != '\0'; c++) {
        if (*c == ',') {
            if (count == FIELD_COUNT) {
                return false;
            }
            *c = '\0';
            fields[count] = c + 1;
            count++;
        }
    }
    return count == FIELD_COUNT;
}

static bool parse_balance(const char *text, Money *balance)
{
    const char *point = strchr(text, '.');
    Money value;

    if (point == NULL || strlen(point) != 3) {
        return false;
    }
    if (!parse_amount(text, &value) || value > MAX_BALANCE) {
        return false;
    }
    *balance = value;
    return true;
}

static bool parse_count(const char *text, long long *count)
{
    size_t length = strlen(text);
    long long value = 0;

    if (length == 0 || length > MAX_COUNT_DIGITS) {
        return false;
    }
    for (size_t i = 0; i < length; i++) {
        if (text[i] < '0' || text[i] > '9') {
            return false;
        }
        value = value * 10 + (text[i] - '0');
    }
    *count = value;
    return true;
}

static bool parse_record(char *line, Bank *bank)
{
    char *fields[FIELD_COUNT];
    Account account = {0};
    int id;

    if (!split_fields(line, fields)) return false;
    if (!parse_account_id(fields[0], &id)) return false;
    if (bank->slots[id].state != SLOT_EMPTY) return false;
    if (!is_valid_name(fields[1])) return false;

    if (strcmp(fields[2], "A") == 0) account.active = true;
    else if (strcmp(fields[2], "D") == 0) account.active = false;
    else return false;

    if (!parse_balance(fields[3], &account.balance)) return false;

    if (strcmp(fields[4], "SP") == 0) account.plan = PLAN_SP;
    else if (strcmp(fields[4], "NP") == 0) account.plan = PLAN_NP;
    else return false;

    if (!parse_count(fields[5], &account.transaction_count)) return false;

    account.state = SLOT_USED;
    strcpy(account.owner, fields[1]);
    bank->slots[id] = account;
    return true;
}

ErrorCode load_accounts(Bank *bank, const char *path, int *bad_line)
{
    char line[LINE_SIZE];
    LineStatus status;
    int line_number = 1;
    ErrorCode error = OK;
    FILE *file = fopen(path, "rb");

    memset(bank, 0, sizeof *bank);
    if (file == NULL) {
        return ERR_FILE_OPEN;
    }

    status = read_line(file, line, sizeof line);
    if (status != LINE_OK || strcmp(line, ACCOUNTS_HEADER) != 0) {
        error = ERR_FILE_RECORD;
    }
    while (error == OK) {
        status = read_line(file, line, sizeof line);
        if (status == LINE_END) {
            break;
        }
        line_number++;
        if (status == LINE_BAD || !parse_record(line, bank)) {
            error = ERR_FILE_RECORD;
        }
    }

    if (ferror(file)) {
        error = ERR_FILE_OPEN;
    }
    fclose(file);
    if (error == ERR_FILE_RECORD) {
        *bad_line = line_number;
    }
    return error;
}

static void write_money(FILE *file, Money amount)
{
    fprintf(file, "%lld.%02lld", amount / 100, amount % 100);
}

static void write_accounts(FILE *file, const Bank *bank)
{
    fprintf(file, "%s\n", ACCOUNTS_HEADER);
    for (int id = 1; id <= MAX_ACCOUNT_ID; id++) {
        const Account *account = &bank->slots[id];
        if (account->state != SLOT_USED) {
            continue;
        }
        fprintf(file, "%05d,%s,%c,", id, account->owner, account->active ? 'A' : 'D');
        write_money(file, account->balance);
        fprintf(file, ",%s,%lld\n", account->plan == PLAN_SP ? "SP" : "NP",
                account->transaction_count);
    }
}

static void write_record(FILE *file, const Record *record)
{
    bool has_target = record->command == CMD_TRANSFER;
    bool has_owner = record->command == CMD_CREATE;
    bool has_company = record->command == CMD_PAYBILL;
    bool has_amount = has_target || has_owner || has_company ||
                      record->command == CMD_WITHDRAWAL || record->command == CMD_DEPOSIT;

    fprintf(file, "%s,%05d,", command_name(record->command), record->account_id);
    if (has_target) fprintf(file, "%05d", record->target_id);
    fprintf(file, ",%s,", has_owner ? record->owner : "");
    if (has_amount) write_money(file, record->amount);
    fprintf(file, ",%s\n", has_company ? company_name(record->company) : "");
}

static void write_history(FILE *file, const Session *session)
{
    fprintf(file, "%s\n", HISTORY_HEADER);
    for (size_t i = 0; i < session->history_count; i++) {
        write_record(file, &session->history[i]);
    }
}

static char *temporary_path(const char *path)
{
    size_t length = strlen(path);
    char *result = malloc(length + sizeof ".tmp");

    if (result != NULL) {
        memcpy(result, path, length);
        memcpy(result + length, ".tmp", sizeof ".tmp");
    }
    return result;
}

static bool close_file(FILE *file)
{
    bool written = !ferror(file);
    return fclose(file) == 0 && written;
}

static bool replace_file(const char *source, const char *destination)
{
#ifdef _WIN32
    return MoveFileExA(source, destination, MOVEFILE_REPLACE_EXISTING) != 0;
#else
    return rename(source, destination) == 0;
#endif
}

static bool write_accounts_file(const char *path, const Bank *bank)
{
    FILE *file = fopen(path, "wb");
    if (file == NULL) return false;
    write_accounts(file, bank);
    return close_file(file);
}

static bool write_history_file(const char *path, const Session *session)
{
    FILE *file = fopen(path, "wb");
    if (file == NULL) return false;
    write_history(file, session);
    return close_file(file);
}

ErrorCode save_session(const Bank *bank, const Session *session,
                       const char *accounts_path, const char *history_path)
{
    char *accounts_tmp = temporary_path(accounts_path);
    char *history_tmp = temporary_path(history_path);
    bool saved = false;

    if (accounts_tmp != NULL && history_tmp != NULL) {
        saved = write_accounts_file(accounts_tmp, bank) &&
                write_history_file(history_tmp, session) &&
                replace_file(history_tmp, history_path) &&
                replace_file(accounts_tmp, accounts_path);
        if (!saved) {
            remove(accounts_tmp);
            remove(history_tmp);
        }
    }
    free(accounts_tmp);
    free(history_tmp);
    return saved ? OK : ERR_FILE_SAVE;
}
