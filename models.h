#ifndef MODELS_H
#define MODELS_H

#include <stdbool.h>
#include <stddef.h>

typedef long long Money;

#define MAX_BALANCE      9999999LL
#define WITHDRAWAL_LIMIT 50000LL
#define TRANSFER_LIMIT   100000LL
#define PAYBILL_LIMIT    200000LL
#define FEE_SP           5LL
#define FEE_NP           10LL

#define MAX_ACCOUNT_ID   99999
#define MAX_NAME_CHARS   20
#define NAME_SIZE        (MAX_NAME_CHARS * 4 + 1)
#define LINE_SIZE        256

typedef enum { ROLE_NONE, ROLE_STANDARD, ROLE_ADMIN } Role;
typedef enum { PLAN_SP, PLAN_NP } Plan;
typedef enum { COMPANY_EC, COMPANY_CQ, COMPANY_FI, COMPANY_COUNT } Company;

typedef enum {
    CMD_LOGIN, CMD_LOGOUT,
    CMD_WITHDRAWAL, CMD_TRANSFER, CMD_PAYBILL, CMD_DEPOSIT,
    CMD_CREATE, CMD_DELETE, CMD_DISABLE, CMD_CHANGEPLAN,
    CMD_COUNT
} Command;

typedef enum { SLOT_EMPTY, SLOT_USED, SLOT_DELETED } SlotState;

typedef struct {
    SlotState state;
    char owner[NAME_SIZE];
    bool active;
    bool created_this_session;
    Plan plan;
    Money balance;
    long long transaction_count;
} Account;

typedef struct {
    Account slots[MAX_ACCOUNT_ID + 1];
} Bank;

typedef struct {
    Command command;
    int account_id;
    int target_id;
    char owner[NAME_SIZE];
    Money amount;
    Company company;
} Record;

typedef struct {
    Role role;
    char owner[NAME_SIZE];
    Money withdrawn;
    Money transferred;
    Money billed[COMPANY_COUNT];
    Record *history;
    size_t history_count;
    size_t history_capacity;
} Session;

typedef enum {
    OK,
    ERR_UNKNOWN_COMMAND, ERR_NOT_LOGGED_IN, ERR_ALREADY_LOGGED_IN, ERR_PERMISSION,
    ERR_BAD_MODE, ERR_BAD_ACCOUNT, ERR_BAD_NAME, ERR_BAD_COMPANY, ERR_BAD_AMOUNT,
    ERR_LOGIN_FAILED, ERR_ZERO_AMOUNT, ERR_SAME_ACCOUNT,
    ERR_NOT_FOUND, ERR_NEW_ACCOUNT, ERR_OWNER_MISMATCH, ERR_DISABLED,
    ERR_TARGET_NOT_FOUND, ERR_TARGET_NEW, ERR_TARGET_DISABLED,
    ERR_LIMIT, ERR_FUNDS, ERR_MAX_BALANCE,
    ERR_NUMBER_IN_USE, ERR_NUMBER_DELETED, ERR_ALREADY_NP,
    ERR_MEMORY, ERR_FILE_OPEN, ERR_FILE_RECORD, ERR_FILE_SAVE,
    ERR_COUNT
} ErrorCode;

#endif
