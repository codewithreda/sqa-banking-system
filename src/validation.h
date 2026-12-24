#ifndef VALIDATION_H
#define VALIDATION_H

#include "models.h"

bool parse_command(const char *text, Command *command);
const char *command_name(Command command);
bool parse_mode(const char *text, Role *role);
bool parse_account_id(const char *text, int *id);
bool is_valid_name(const char *name);
bool parse_company(const char *text, Company *company);
const char *company_name(Company company);
bool parse_amount(const char *text, Money *amount);

#endif
