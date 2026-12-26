#ifndef ACCOUNT_H
#define ACCOUNT_H

#include "bank.h"

Account *find_account(BankState *state, const char *id);

bool parse_initial_balance(const char *text, Kurus *out);

BankError account_create(BankState *state, const char *id, const char *owner,
                          const char *balance_text);

BankError account_delete(BankState *state, const char *id, const char *owner);

BankError account_disable(BankState *state, const char *id, const char *owner);

BankError account_change_plan(BankState *state, const char *id, const char *owner);

#endif
