#include <stdio.h>
#include <string.h>

#include "account.h"
#include "models.h"
#include "errors.h"
#include "session.h"
#include "file_io.h"
#include "transaction.h"
#include "validation.h"

enum { EXIT_SAVED = 0, EXIT_FILE_ERROR = 1, EXIT_INCOMPLETE = 2 };

typedef enum { NEXT_COMMAND, STOP_SAVED, STOP_FILE_ERROR, STOP_END_OF_INPUT } Outcome;

typedef struct {
    int id;
    int target_id;
    char owner[LINE_SIZE];
    Company company;
    Money amount;
} Params;

static Bank bank;
static Session session;
static const char *accounts_path = "accounts.csv";
static const char *history_path = "transactions.csv";

static void print_error(ErrorCode code)
{
    printf("ERROR [%s]: %s\n", error_name(code), error_message(code));
}

static bool ask(const char *prompt, char *buffer)
{
    printf("%s", prompt);
    fflush(stdout);
    LineStatus status = read_line(stdin, buffer, LINE_SIZE);
    if (status == LINE_BAD) {
        strcpy(buffer, "\n");
    }
    return status != LINE_END;
}

static bool is_monetary(Command command)
{
    return command == CMD_WITHDRAWAL || command == CMD_TRANSFER ||
           command == CMD_PAYBILL || command == CMD_DEPOSIT;
}

static bool read_params(Command command, Params *params, ErrorCode *error)
{
    char id[LINE_SIZE], target[LINE_SIZE], company[LINE_SIZE], amount[LINE_SIZE];
    bool needs_owner = session.role == ROLE_ADMIN;
    bool needs_target = command == CMD_TRANSFER;
    bool needs_company = command == CMD_PAYBILL;
    bool needs_amount = is_monetary(command) || command == CMD_CREATE;

    memset(params, 0, sizeof *params);
    if (!ask("Account number: ", id)) return false;
    if (needs_owner && !ask("Owner name: ", params->owner)) return false;
    if (needs_target && !ask("Target account number: ", target)) return false;
    if (needs_company && !ask("Company code (EC/CQ/FI): ", company)) return false;
    if (needs_amount && !ask(command == CMD_CREATE ? "Initial balance: " : "Amount: ",
                             amount)) return false;

    *error = OK;
    if (!parse_account_id(id, &params->id)) {
        *error = ERR_BAD_ACCOUNT;
    } else if (needs_owner && !is_valid_name(params->owner)) {
        *error = ERR_BAD_NAME;
    } else if (needs_target && !parse_account_id(target, &params->target_id)) {
        *error = ERR_BAD_ACCOUNT;
    } else if (needs_company && !parse_company(company, &params->company)) {
        *error = ERR_BAD_COMPANY;
    } else if (needs_amount && !parse_amount(amount, &params->amount)) {
        *error = ERR_BAD_AMOUNT;
    }
    return true;
}

static ErrorCode execute(Command command, const Params *p)
{
    switch (command) {
    case CMD_WITHDRAWAL:
        return process_withdrawal(&bank, &session, p->id, p->owner, p->amount);
    case CMD_TRANSFER:
        return process_transfer(&bank, &session, p->id, p->owner,
                                    p->target_id, p->amount);
    case CMD_PAYBILL:
        return process_paybill(&bank, &session, p->id, p->owner,
                                   p->company, p->amount);
    case CMD_DEPOSIT:
        return process_deposit(&bank, &session, p->id, p->owner, p->amount);
    case CMD_CREATE:
        return create_account(&bank, &session, p->id, p->owner, p->amount);
    case CMD_DELETE:
        return delete_account(&bank, &session, p->id, p->owner);
    case CMD_DISABLE:
        return disable_account(&bank, &session, p->id, p->owner);
    case CMD_CHANGEPLAN:
        return change_plan(&bank, &session, p->id, p->owner);
    default:
        return ERR_UNKNOWN_COMMAND;
    }
}

static void print_success(Command command, const Params *p)
{
    printf("OK: %s accepted for account %05d.", command_name(command), p->id);
    if (is_monetary(command)) {
        const Account *account = &bank.slots[p->id];
        printf(" Fee 0.%02lld TL. Balance %lld.%02lld TL.", calculate_fee(account),
               account->balance / 100, account->balance % 100);
    }
    printf("\n");
}

static Outcome handle_login(void)
{
    char text[LINE_SIZE];
    char owner[LINE_SIZE] = "";
    Role role;
    int bad_line = 0;

    if (!ask("Mode (standard/admin): ", text)) return STOP_END_OF_INPUT;
    if (!parse_mode(text, &role)) {
        print_error(ERR_BAD_MODE);
        return NEXT_COMMAND;
    }
    if (role == ROLE_STANDARD) {
        if (!ask("Owner name: ", owner)) return STOP_END_OF_INPUT;
        if (!is_valid_name(owner)) {
            print_error(ERR_BAD_NAME);
            return NEXT_COMMAND;
        }
    }

    ErrorCode error = load_accounts(&bank, accounts_path, &bad_line);
    if (error != OK) {
        print_error(error);
        if (error == ERR_FILE_RECORD) printf("Problem at line %d.\n", bad_line);
        return STOP_FILE_ERROR;
    }
    error = session_login(&session, &bank, role, owner);
    if (error != OK) {
        print_error(error);
    } else {
        printf("OK: %s session started.\n", role == ROLE_ADMIN ? "admin" : "standard");
    }
    return NEXT_COMMAND;
}

static Outcome handle_logout(void)
{
    ErrorCode error = save_session(&bank, &session, accounts_path, history_path);
    session_clear(&session);
    if (error != OK) {
        print_error(error);
        return STOP_FILE_ERROR;
    }
    printf("OK: session saved. Goodbye.\n");
    return STOP_SAVED;
}

static Outcome handle_command(const char *text)
{
    Command command;
    Params params;
    ErrorCode error;

    if (!parse_command(text, &command)) {
        print_error(ERR_UNKNOWN_COMMAND);
        return NEXT_COMMAND;
    }
    error = session_check_command(&session, command);
    if (error != OK) {
        print_error(error);
        return NEXT_COMMAND;
    }
    if (command == CMD_LOGIN) return handle_login();
    if (command == CMD_LOGOUT) return handle_logout();

    if (!read_params(command, &params, &error)) return STOP_END_OF_INPUT;
    if (error == OK) error = execute(command, &params);
    if (error == OK) {
        print_success(command, &params);
    } else {
        print_error(error);
    }
    return NEXT_COMMAND;
}

static void print_menu(void)
{
    printf("Commands:");
    for (int i = 0; i < CMD_COUNT; i++) {
        if (session_check_command(&session, (Command)i) == OK) printf(" %s", command_name((Command)i));
    }
    printf("\n");
}

int main(int argc, char **argv)
{
    char text[LINE_SIZE];
    Outcome outcome = NEXT_COMMAND;

    if (argc > 1) accounts_path = argv[1];
    if (argc > 2) history_path = argv[2];

    printf("Banking System\n");
    while (outcome == NEXT_COMMAND) {
        print_menu();
        outcome = ask("> ", text) ? handle_command(text) : STOP_END_OF_INPUT;
    }

    if (outcome == STOP_SAVED) return EXIT_SAVED;
    if (outcome == STOP_FILE_ERROR) return EXIT_FILE_ERROR;
    printf("\nINCOMPLETE SESSION: input ended before logout. Changes discarded.\n");
    session_clear(&session);
    return EXIT_INCOMPLETE;
}
