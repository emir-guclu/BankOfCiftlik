#include "transactions.h"

#include <limits.h>
#include <string.h>

Kurus calculate_fee(AccountPlan plan)
{
    if (plan == PLAN_NP) {
        return FEE_NP_KURUS;
    }
    return FEE_SP_KURUS;
}

bool is_balance_in_range(Kurus balance)
{
    return balance >= BALANCE_MIN_KURUS && balance <= BALANCE_MAX_KURUS;
}

static BankError check_balance_range(Kurus balance)
{
    if (is_balance_in_range(balance)) {
        return BANK_OK;
    }
    if (balance < BALANCE_MIN_KURUS) {
        return ERR_INSUFFICIENT_FUNDS;
    }
    return ERR_BALANCE_OVERFLOW;
}

BankError calculate_new_balance(Kurus balance, Kurus change, Kurus fee,
                                Kurus *new_balance)
{
    BankError error = check_balance_range(balance);

    if (error != BANK_OK) {
        return error;
    }
    if (change < BALANCE_MIN_KURUS - balance + fee) {
        return ERR_INSUFFICIENT_FUNDS;
    }
    if (change > BALANCE_MAX_KURUS - balance + fee) {
        return ERR_BALANCE_OVERFLOW;
    }
    *new_balance = balance + change - fee;
    return BANK_OK;
}

Account *find_account(BankState *state, const char *id)
{
    for (size_t i = 0; i < state->account_count; i++) {
        if (strcmp(state->accounts[i].id, id) == 0) {
            return &state->accounts[i];
        }
    }
    return NULL;
}

BankError check_account_active(const Account *account)
{
    if (account->status != STATUS_ACTIVE) {
        return ERR_ACCOUNT_DISABLED;
    }
    return BANK_OK;
}

BankError check_account_unlocked(const Account *account)
{
    if (account->created_in_session) {
        return ERR_NEW_ACCOUNT_LOCKED;
    }
    return BANK_OK;
}

BankError append_transaction(BankState *state, const Transaction *record)
{
    if (state->transaction_count >= MAX_TRANSACTIONS) {
        return ERR_CAPACITY_EXCEEDED;
    }
    state->transactions[state->transaction_count] = *record;
    state->transaction_count++;
    return BANK_OK;
}

BankError commit_transaction(BankState *state, const Transaction *record,
                             Account *account, Kurus new_balance,
                             Account *target, Kurus new_target_balance)
{
    BankError error;

    if (account == target) {
        return ERR_SAME_ACCOUNT;
    }
    error = check_balance_range(new_balance);
    if (error != BANK_OK) {
        return error;
    }
    if (target != NULL) {
        error = check_balance_range(new_target_balance);
        if (error != BANK_OK) {
            return error;
        }
    }
    if (account->transaction_count == INT_MAX) {
        return ERR_CAPACITY_EXCEEDED;
    }
    if (target != NULL && target->transaction_count == INT_MAX) {
        return ERR_CAPACITY_EXCEEDED;
    }
    error = append_transaction(state, record);
    if (error != BANK_OK) {
        return error;
    }
    account->balance = new_balance;
    account->transaction_count++;
    if (target != NULL) {
        target->balance = new_target_balance;
        target->transaction_count++;
    }
    return BANK_OK;
}