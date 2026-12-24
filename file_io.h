#ifndef FILE_IO_H
#define FILE_IO_H

#include <stdio.h>
#include "models.h"

typedef enum { LINE_OK, LINE_BAD, LINE_END } LineStatus;

LineStatus read_line(FILE *file, char *buffer, size_t size);
ErrorCode load_accounts(Bank *bank, const char *path, int *bad_line);
ErrorCode save_session(const Bank *bank, const Session *session, const char *accounts_path, const char *history_path);

#endif
