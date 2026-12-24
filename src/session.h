#ifndef SESSION_H
#define SESSION_H

#include "models.h"

ErrorCode session_check_command(const Session *session, Command command);

ErrorCode session_login(Session *session, const Bank *bank, Role role, const char *owner);

void session_clear(Session *session);

ErrorCode session_check_limit(const Session *session, Money total,
                              Money amount, Money limit);

ErrorCode session_reserve_record(Session *session);
void session_add_record(Session *session, const Record *record);

#endif
