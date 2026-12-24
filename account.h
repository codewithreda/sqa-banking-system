#ifndef ACCOUNT_H
#define ACCOUNT_H

#include "models.h"

ErrorCode authorize_account(const Bank *bank, const Session *session,
                            int id, const char *owner);

ErrorCode create_account(Bank *bank, Session *session, int id,
                         const char *owner, Money initial_balance);
ErrorCode delete_account(Bank *bank, Session *session, int id, const char *owner);
ErrorCode disable_account(Bank *bank, Session *session, int id, const char *owner);
ErrorCode change_plan(Bank *bank, Session *session, int id, const char *owner);

#endif
