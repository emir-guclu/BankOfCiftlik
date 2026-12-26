#ifndef TRANSACTIONS_H
#define TRANSACTIONS_H

#include "bank.h"

Kurus calculate_fee(AccountPlan plan);

bool is_balance_in_range(Kurus balance);
BankError calculate_new_balance(Kurus balance, Kurus change, Kurus fee,
                                Kurus *new_balance);

Account *find_account(BankState *state, const char *id);
BankError check_account_active(const Account *account);
BankError check_account_unlocked(const Account *account);

BankError append_transaction(BankState *state, const Transaction *record);
BankError commit_transaction(BankState *state, const Transaction *record,
                             Account *account, Kurus new_balance,
                             Account *target, Kurus new_target_balance);

#endif