#ifndef TRANSACTIONS_H
#define TRANSACTIONS_H

#include "account.h"
#include "bank.h"

Kurus calculate_fee(AccountPlan plan);

bool is_balance_in_range(Kurus balance);
BankError calculate_new_balance(Kurus balance, Kurus change, Kurus fee,
                                Kurus *new_balance);

BankError check_account_active(const Account *account);
BankError check_account_unlocked(const Account *account);

BankError append_transaction(BankState *state, const Transaction *record);
BankError commit_transaction(BankState *state, const Transaction *record,
                             Account *account, Kurus new_balance,
                             Account *target, Kurus new_target_balance);

BankError transaction_withdraw(BankState *state, const char *id,
                               const char *owner, Kurus amount);

BankError transaction_transfer(BankState *state, const char *source_id,
                               const char *owner, const char *target_id,
                               Kurus amount);

BankError transaction_paybill(BankState *state, const char *id,
                              const char *owner, CompanyCode company,
                              Kurus amount);

#endif
