#ifndef TRANSACTION_H
#define TRANSACTION_H

#include "models.h"

Money calculate_fee(const Account *account);

ErrorCode process_withdrawal(Bank *bank, Session *session, int id,
                             const char *owner, Money amount);
ErrorCode process_transfer(Bank *bank, Session *session, int source_id,
                           const char *owner, int target_id, Money amount);
ErrorCode process_paybill(Bank *bank, Session *session, int id,
                          const char *owner, Company company, Money amount);
ErrorCode process_deposit(Bank *bank, Session *session, int id,
                          const char *owner, Money amount);

#endif
