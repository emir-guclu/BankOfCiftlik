#ifndef FILE_IO_H
#define FILE_IO_H

#include <stdio.h>

#include "bank.h"
#include "validation.h"

void print_kurus(FILE *out, Kurus amount);

BankError load_accounts(BankState *state);

BankError save_session_files(BankState *state);

#endif
