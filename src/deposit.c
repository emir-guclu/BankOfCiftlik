#include "deposit.h"

#include <limits.h>
#include <string.h>

#include "validation.h"

static Account *find_account(BankState *state, const char *account_id)
{
    size_t i;

    for (i = 0; i < state->account_count; i++) {
        if (strcmp(state->accounts[i].id, account_id) == 0) {
            return &state->accounts[i];
        }
    }
    return NULL;
}

static Kurus calculate_deposit_fee(AccountPlan plan)
{
    if (plan == PLAN_NP) {
        return FEE_NP_KURUS;
    }
    return FEE_SP_KURUS;
}

static BankError check_deposit_balance(Kurus balance,
                                       Kurus amount,
                                       Kurus fee,
                                       bool overflow,
                                       Kurus *out_balance)
{
    if (overflow) {
        return ERR_BALANCE_OVERFLOW;
    }
    if (amount < BALANCE_MIN_KURUS - balance + fee) {
        return ERR_INSUFFICIENT_FUNDS;
    }
    if (amount > BALANCE_MAX_KURUS - balance + fee) {
        return ERR_BALANCE_OVERFLOW;
    }
    *out_balance = balance + amount - fee;
    return BANK_OK;
}

BankError execute_deposit(BankState *state,
                          const char *account_id,
                          const char *owner_input,
                          const char *amount_text,
                          DepositReceipt *out_receipt)
{
    bool valid_id;
    bool valid_owner;
    bool amount_overflow = false;
    Kurus amount = 0;
    Kurus fee;
    Kurus new_balance = 0;
    Account *account;
    Transaction *tx;
    BankError err;

    if (state == NULL || state->session.mode == MODE_NONE) {
        return ERR_NO_SESSION;
    }
    if (account_id == NULL) {
        account_id = "";
    }
    if (owner_input == NULL) {
        owner_input = "";
    }
    if (amount_text == NULL) {
        amount_text = "";
    }

    valid_id = is_valid_account_id(account_id);
    valid_owner = (state->session.mode == MODE_ADMIN)
                      ? is_valid_owner_name(owner_input)
                      : false;
    account = valid_id ? find_account(state, account_id) : NULL;

    if (state->session.mode == MODE_ADMIN) {
        if (account != NULL && valid_owner &&
            strcmp(account->owner, owner_input) != 0) {
            return ERR_OWNER_MISMATCH;
        }
    } else if (account != NULL &&
               strcmp(account->owner, state->session.owner) != 0) {
        return ERR_UNAUTHORIZED;
    }

    if (!valid_id) {
        return ERR_INVALID_ACCOUNT_ID;
    }
    if (state->session.mode == MODE_ADMIN && !valid_owner) {
        return ERR_INVALID_OWNER_NAME;
    }
    if (!parse_amount(amount_text, false, &amount, &amount_overflow)) {
        return ERR_INVALID_AMOUNT;
    }

    if (account == NULL) {
        return ERR_ACCOUNT_NOT_FOUND;
    }
    if (account->status != STATUS_ACTIVE) {
        return ERR_ACCOUNT_DISABLED;
    }
    if (account->created_in_session) {
        return ERR_NEW_ACCOUNT_LOCKED;
    }

    fee = calculate_deposit_fee(account->plan);
    err = check_deposit_balance(account->balance, amount, fee,
                                amount_overflow, &new_balance);
    if (err != BANK_OK) {
        return err;
    }

    if (state->transaction_count >= MAX_TRANSACTIONS
        || account->transaction_count == INT_MAX) {
        return ERR_CAPACITY_EXCEEDED;
    }

    account->balance = new_balance;
    account->transaction_count++;

    tx = &state->transactions[state->transaction_count];
    memset(tx, 0, sizeof(*tx));
    tx->command = CMD_DEPOSIT;
    strcpy(tx->account_id, account->id);
    tx->target_id[0] = '\0';
    tx->owner[0] = '\0';
    tx->amount = amount;
    tx->has_amount = true;
    tx->company = COMPANY_NONE;
    state->transaction_count++;

    if (out_receipt != NULL) {
        strcpy(out_receipt->account_id, account->id);
        out_receipt->amount = amount;
        out_receipt->fee = fee;
        out_receipt->new_balance = new_balance;
    }

    return BANK_OK;
}
