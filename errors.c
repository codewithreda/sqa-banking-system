#include "errors.h"

typedef struct {
    const char *name;
    const char *message;
} ErrorText;

static const ErrorText TEXTS[ERR_COUNT] = {
    [OK]                    = {"OK", "Success."},
    [ERR_UNKNOWN_COMMAND]   = {"UNKNOWN_COMMAND", "Unknown command."},
    [ERR_NOT_LOGGED_IN]     = {"NOT_LOGGED_IN", "Log in first."},
    [ERR_ALREADY_LOGGED_IN] = {"ALREADY_LOGGED_IN", "A session is already active."},
    [ERR_PERMISSION]        = {"PERMISSION", "This command requires an admin session."},
    [ERR_BAD_MODE]          = {"BAD_MODE", "Mode must be standard or admin."},
    [ERR_BAD_ACCOUNT]       = {"BAD_ACCOUNT", "Account number must be five digits from 00001 to 99999."},
    [ERR_BAD_NAME]          = {"BAD_NAME", "Name must be 1-20 characters without commas or double quotes, and not only spaces."},
    [ERR_BAD_COMPANY]       = {"BAD_COMPANY", "Company code must be EC, CQ or FI."},
    [ERR_BAD_AMOUNT]        = {"BAD_AMOUNT", "Amount must be digits with at most two decimals, such as 125 or 125.50."},
    [ERR_LOGIN_FAILED]      = {"LOGIN_FAILED", "No active account belongs to this name."},
    [ERR_ZERO_AMOUNT]       = {"ZERO_AMOUNT", "Amount must be greater than zero."},
    [ERR_SAME_ACCOUNT]      = {"SAME_ACCOUNT", "Source and target accounts must be different."},
    [ERR_NOT_FOUND]         = {"NOT_FOUND", "Account does not exist."},
    [ERR_NEW_ACCOUNT]       = {"NEW_ACCOUNT", "This account was created in this session and cannot be used until the next one."},
    [ERR_OWNER_MISMATCH]    = {"OWNER_MISMATCH", "The account does not belong to this owner."},
    [ERR_DISABLED]          = {"DISABLED", "Account is disabled."},
    [ERR_TARGET_NOT_FOUND]  = {"TARGET_NOT_FOUND", "Target account does not exist."},
    [ERR_TARGET_NEW]        = {"TARGET_NEW", "Target account was created in this session and cannot be used until the next one."},
    [ERR_TARGET_DISABLED]   = {"TARGET_DISABLED", "Target account is disabled."},
    [ERR_LIMIT]             = {"LIMIT", "Session limit exceeded."},
    [ERR_FUNDS]             = {"FUNDS", "Insufficient balance for the amount and fee."},
    [ERR_MAX_BALANCE]       = {"MAX_BALANCE", "Balance would exceed 99999.99 TL."},
    [ERR_NUMBER_IN_USE]     = {"NUMBER_IN_USE", "Account number is already in use."},
    [ERR_NUMBER_DELETED]    = {"NUMBER_DELETED", "This number was deleted in this session and cannot be reused yet."},
    [ERR_ALREADY_NP]        = {"ALREADY_NP", "Account is already on the NP plan."},
    [ERR_MEMORY]            = {"MEMORY", "Out of memory; the command was not applied."},
    [ERR_FILE_OPEN]         = {"FILE_OPEN", "Accounts file cannot be opened."},
    [ERR_FILE_RECORD]       = {"FILE_RECORD", "Accounts file contains an unreadable record."},
    [ERR_FILE_SAVE]         = {"FILE_SAVE", "Session files could not be saved."},
};

const char *error_name(ErrorCode code)
{
    return TEXTS[code].name;
}

const char *error_message(ErrorCode code)
{
    return TEXTS[code].message;
}
