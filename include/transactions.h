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

/* FR-02. owner is the name entered in an admin session; a standard session
 * ignores it. An amount below 1 is ERR_INVALID_AMOUNT, so the console passes
 * 0 for malformed text and INT64_MAX for a well-formed amount that is too
 * large. Checks follow docs/error-priority.md; a rejection changes nothing. */
BankError transaction_withdraw(BankState *state, const char *id,
                               const char *owner, Kurus amount);

/* FR-03. owner belongs to the source account. owner and amount follow the
 * same rules as in transaction_withdraw. */
BankError transaction_transfer(BankState *state, const char *source_id,
                               const char *owner, const char *target_id,
                               Kurus amount);

/* FR-04. COMPANY_NONE stands for a malformed company code. owner and amount
 * follow the same rules as in transaction_withdraw. */
BankError transaction_paybill(BankState *state, const char *id,
                              const char *owner, CompanyCode company,
                              Kurus amount);

#endif
