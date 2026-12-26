#ifndef FILE_IO_H
#define FILE_IO_H

#include <stdio.h>

#include "bank.h"

/* Input checks shared by the CSV loader and the console commands (GR-01). */
bool is_valid_account_id(const char *text);
bool is_valid_owner_name(const char *text);

/* Prints kurus as TL with two decimals, e.g. 129995 -> 1299.95. */
void print_kurus(FILE *out, Kurus amount);

/* Replaces the accounts in memory with the contents of accounts_path.
 * Returns BANK_OK, ERR_FILE_MISSING, ERR_FILE_CORRUPT or
 * ERR_CAPACITY_EXCEEDED. Never writes to disk. */
BankError load_accounts(BankState *state);

/* Writes accounts.csv (ascending account number) and transactions.csv
 * (accepted order). Returns BANK_OK or ERR_FILE_WRITE. */
BankError save_session_files(BankState *state);

#endif
