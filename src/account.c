#include "account.h"

#include <string.h>

#include "file_io.h"
#include "session.h"

#define SATURATE_LIRA ((int64_t)1000000000000LL)

Account *find_account(BankState *state, const char *id)
{
    for (size_t i = 0; i < state->account_count; i++) {
        if (strcmp(state->accounts[i].id, id) == 0) {
            return &state->accounts[i];
        }
    }
    return NULL;
}

static bool account_was_deleted(const BankState *state, const char *id)
{
    for (size_t i = 0; i < state->deleted_id_count; i++) {
        if (strcmp(state->deleted_ids[i], id) == 0) {
            return true;
        }
    }
    return false;
}

static bool accumulate_capped(const char *text, size_t length, int64_t cap,
                               int64_t *value)
{
    if (length == 0) {
        return false;
    }
    for (size_t i = 0; i < length; i++) {
        int digit = text[i] - '0';

        if (digit < 0 || digit > 9) {
            return false;
        }
        if (*value < cap) {
            *value = *value * 10 + digit;
            if (*value > cap) {
                *value = cap;
            }
        }
    }
    return true;
}

bool parse_initial_balance(const char *text, Kurus *out)
{
    const char *point = strchr(text, '.');
    size_t int_len = point != NULL ? (size_t)(point - text) : strlen(text);
    int64_t lira = 0;
    int64_t frac = 0;

    if (text[0] == '\0' || int_len == 0) {
        return false;
    }
    if (!accumulate_capped(text, int_len, SATURATE_LIRA, &lira)) {
        return false;
    }
    if (point != NULL) {
        size_t frac_len = strlen(point + 1);

        if (frac_len < 1 || frac_len > 2) {
            return false;
        }
        if (!accumulate_capped(point + 1, frac_len, 99, &frac)) {
            return false;
        }
        if (frac_len == 1) {
            frac *= 10;
        }
    }
    *out = (Kurus)(lira * 100 + frac);
    return true;
}

static void record_create(BankState *state, const char *id, const char *owner,
                           Kurus balance)
{
    Transaction *entry = &state->transactions[state->transaction_count++];

    entry->command = CMD_CREATE;
    strcpy(entry->account_id, id);
    entry->target_id[0] = '\0';
    strcpy(entry->owner, owner);
    entry->amount = balance;
    entry->has_amount = true;
    entry->company = COMPANY_NONE;
}

static void record_simple(BankState *state, CommandType command, const char *id)
{
    Transaction *entry = &state->transactions[state->transaction_count++];

    entry->command = command;
    strcpy(entry->account_id, id);
    entry->target_id[0] = '\0';
    entry->owner[0] = '\0';
    entry->has_amount = false;
    entry->company = COMPANY_NONE;
}

BankError account_create(BankState *state, const char *id, const char *owner,
                          const char *balance_text)
{
    Kurus balance;
    Account *account;

    if (!is_valid_account_id(id)) {
        return ERR_INVALID_ACCOUNT_ID;
    }
    if (!is_valid_owner_name(owner)) {
        return ERR_INVALID_OWNER_NAME;
    }
    if (!parse_initial_balance(balance_text, &balance)) {
        return ERR_INVALID_AMOUNT;
    }
    if (find_account(state, id) != NULL) {
        return ERR_DUPLICATE_ACCOUNT;
    }
    if (account_was_deleted(state, id)) {
        return ERR_DELETED_ID_REUSED;
    }
    if (balance > BALANCE_MAX_KURUS) {
        return ERR_BALANCE_OVERFLOW;
    }
    if (state->account_count == MAX_ACCOUNTS) {
        return ERR_CAPACITY_EXCEEDED;
    }

    account = &state->accounts[state->account_count++];
    strcpy(account->id, id);
    strcpy(account->owner, owner);
    account->status = STATUS_ACTIVE;
    account->balance = balance;
    account->plan = PLAN_SP;
    account->transaction_count = 1;
    account->created_in_session = true;

    record_create(state, id, owner, balance);
    return BANK_OK;
}

BankError account_delete(BankState *state, const char *id, const char *owner)
{
    Account *account;
    BankError error;
    size_t index;

    if (!is_valid_account_id(id)) {
        return ERR_INVALID_ACCOUNT_ID;
    }
    if (!is_valid_owner_name(owner)) {
        return ERR_INVALID_OWNER_NAME;
    }

    error = session_resolve_account(state, id, owner, &account);
    if (error != BANK_OK) {
        return error;
    }
    if (account->created_in_session) {
        return ERR_NEW_ACCOUNT_LOCKED;
    }
    if (state->deleted_id_count == MAX_DELETED_IDS) {
        return ERR_CAPACITY_EXCEEDED;
    }

    strcpy(state->deleted_ids[state->deleted_id_count++], id);
    index = (size_t)(account - state->accounts);
    state->accounts[index] = state->accounts[--state->account_count];

    record_simple(state, CMD_DELETE, id);
    return BANK_OK;
}

BankError account_disable(BankState *state, const char *id, const char *owner)
{
    Account *account;
    BankError error;

    if (!is_valid_account_id(id)) {
        return ERR_INVALID_ACCOUNT_ID;
    }
    if (!is_valid_owner_name(owner)) {
        return ERR_INVALID_OWNER_NAME;
    }

    error = session_resolve_account(state, id, owner, &account);
    if (error != BANK_OK) {
        return error;
    }
    if (account->status == STATUS_DISABLED) {
        return ERR_ACCOUNT_DISABLED;
    }
    if (account->created_in_session) {
        return ERR_NEW_ACCOUNT_LOCKED;
    }

    account->status = STATUS_DISABLED;
    account->transaction_count++;
    record_simple(state, CMD_DISABLE, id);
    return BANK_OK;
}

BankError account_change_plan(BankState *state, const char *id, const char *owner)
{
    Account *account;
    BankError error;

    if (!is_valid_account_id(id)) {
        return ERR_INVALID_ACCOUNT_ID;
    }
    if (!is_valid_owner_name(owner)) {
        return ERR_INVALID_OWNER_NAME;
    }

    error = session_resolve_account(state, id, owner, &account);
    if (error != BANK_OK) {
        return error;
    }
    if (account->status == STATUS_DISABLED) {
        return ERR_ACCOUNT_DISABLED;
    }
    if (account->created_in_session) {
        return ERR_NEW_ACCOUNT_LOCKED;
    }
    if (account->plan == PLAN_NP) {
        return ERR_ALREADY_NP;
    }

    account->plan = PLAN_NP;
    account->transaction_count++;
    record_simple(state, CMD_CHANGEPLAN, id);
    return BANK_OK;
}
