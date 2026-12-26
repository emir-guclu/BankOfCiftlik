#include "transactions.h"

#include <limits.h>
#include <string.h>

#include "file_io.h"
#include "session.h"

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

/* Rank 1 check. It runs only when its inputs are usable: a malformed id or
 * owner, or an unknown account, leaves *account NULL for the later ranks. */
static BankError authorize_account(BankState *state, const char *id,
                                   const char *owner, Account **account)
{
    BankError error;

    *account = NULL;
    if (!is_valid_account_id(id)) {
        return BANK_OK;
    }
    if (session_is_admin(&state->session) && !is_valid_owner_name(owner)) {
        return BANK_OK;
    }
    error = session_resolve_account(state, id, owner, account);
    if (error == ERR_ACCOUNT_NOT_FOUND) {
        return BANK_OK;
    }
    return error;
}

BankError transaction_withdraw(BankState *state, const char *id,
                               const char *owner, Kurus amount)
{
    Transaction record = {0};
    Account *account;
    Kurus new_balance;
    BankError error;

    error = authorize_account(state, id, owner, &account);
    if (error != BANK_OK) {
        return error;
    }
    if (!is_valid_account_id(id)) {
        return ERR_INVALID_ACCOUNT_ID;
    }
    if (session_is_admin(&state->session) && !is_valid_owner_name(owner)) {
        return ERR_INVALID_OWNER_NAME;
    }
    if (amount <= 0) {
        return ERR_INVALID_AMOUNT;
    }
    if (account == NULL) {
        return ERR_ACCOUNT_NOT_FOUND;
    }
    error = check_account_active(account);
    if (error != BANK_OK) {
        return error;
    }
    error = check_account_unlocked(account);
    if (error != BANK_OK) {
        return error;
    }
    /* No account can hold more than the maximum balance, so capping keeps the
     * request rejected and stops the limit sum from overflowing. */
    if (amount > BALANCE_MAX_KURUS) {
        amount = BALANCE_MAX_KURUS + 1;
    }
    error = session_check_withdrawal_limit(&state->session, amount);
    if (error != BANK_OK) {
        return error;
    }
    error = calculate_new_balance(account->balance, -amount,
                                  calculate_fee(account->plan), &new_balance);
    if (error != BANK_OK) {
        return error;
    }

    record.command = CMD_WITHDRAWAL;
    strcpy(record.account_id, account->id);
    record.amount = amount;
    record.has_amount = true;
    error = commit_transaction(state, &record, account, new_balance, NULL, 0);
    if (error != BANK_OK) {
        return error;
    }
    session_add_withdrawal(&state->session, amount);
    return BANK_OK;
}
