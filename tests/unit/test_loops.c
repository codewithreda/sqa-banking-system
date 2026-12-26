#include <stdio.h>
#include <string.h>

#include "check.h"
#include "file_io.h"

#define PATH "loop_input.tmp"
#define HEADER "account_id,owner,status,balance,plan,transaction_count\n"

static Bank bank;

static void write_text(const char *text)
{
    FILE *file = fopen(PATH, "wb");
    if (file != NULL) {
        fputs(text, file);
        fclose(file);
    }
}

static void check_line(const char *id, const char *text, const char *expected)
{
    char buffer[LINE_SIZE] = "";
    write_text(text);
    FILE *file = fopen(PATH, "rb");
    LineStatus status = file == NULL ? LINE_END : read_line(file, buffer, sizeof buffer);
    if (file != NULL) fclose(file);
    check(status == LINE_OK && strcmp(buffer, expected) == 0, id, expected);
}

static void check_load(const char *id, int records)
{
    char text[4096] = HEADER;
    int line = 0, used = 0;
    for (int i = 1; i <= records; i++) {
        char record[64];
        snprintf(record, sizeof record, "%05d,Ali,A,1.00,SP,0\n", i);
        strcat(text, record);
    }
    write_text(text);
    ErrorCode error = load_accounts(&bank, PATH, &line);
    for (int i = 1; i <= MAX_ACCOUNT_ID; i++) {
        used += bank.slots[i].state == SLOT_USED;
    }
    check(error == OK && used == records, id, "every record is loaded");
}

int main(void)
{
    check_line("LP-01", "\n", "");
    check_line("LP-02", "a\n", "a");
    check_line("LP-03", "ab\n", "ab");
    check_line("LP-04", "withdrawal\n", "withdrawal");
    check_load("LP-05", 0);
    check_load("LP-06", 1);
    check_load("LP-07", 2);
    check_load("LP-08", 50);
    remove(PATH);
    return check_result();
}
