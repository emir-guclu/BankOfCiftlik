#include "session.h"

#include <string.h>

#include "account.h"
#include "file_io.h"

CommandType parse_command(const char *line)
{
    static const struct {
        const char *name;
        CommandType command;
    } commands[] = {
        {"login", CMD_LOGIN},           {"logout", CMD_LOGOUT},
        {"withdrawal", CMD_WITHDRAWAL}, {"transfer", CMD_TRANSFER},
        {"paybill", CMD_PAYBILL},       {"deposit", CMD_DEPOSIT},
        {"create", CMD_CREATE},         {"delete", CMD_DELETE},
        {"disable", CMD_DISABLE},       {"changeplan", CMD_CHANGEPLAN},
    };

    for (size_t i = 0; i < sizeof commands / sizeof commands[0]; i++) {
        if (strcmp(line, commands[i].name) == 0) {
            return commands[i].command;
        }
    }
    return CMD_UNKNOWN;
}

static bool is_admin_only_command(CommandType command)
{
    return command == CMD_CREATE || command == CMD_DELETE
        || command == CMD_DISABLE || command == CMD_CHANGEPLAN;
}

BankError session_check_command(const BankState *state, CommandType command)
{
    if (state->session.mode == MODE_NONE) {
        return command == CMD_LOGIN ? BANK_OK : ERR_NO_SESSION;
    }
    if (command == CMD_LOGIN) {
        return ERR_ALREADY_LOGGED_IN;
    }
    if (state->session.mode == MODE_STANDARD && is_admin_only_command(command)) {
        return ERR_UNAUTHORIZED;
    }
    if (command == CMD_UNKNOWN) {
        return ERR_INVALID_COMMAND;
    }
    return BANK_OK;
}

BankError session_parse_role(const char *text, SessionMode *mode)
{
    if (strcmp(text, "standard") == 0) {
        *mode = MODE_STANDARD;
        return BANK_OK;
    }
    if (strcmp(text, "admin") == 0) {
        *mode = MODE_ADMIN;
        return BANK_OK;
    }
    return ERR_LOGIN_FAILED;
}

static bool owner_has_active_account(const BankState *state, const char *owner)
{
    for (size_t i = 0; i < state->account_count; i++) {
        if (state->accounts[i].status == STATUS_ACTIVE
            && strcmp(state->accounts[i].owner, owner) == 0) {
            return true;
        }
    }
    return false;
}

/* Resets the owner, the mode and every limit total. */
static void clear_session(BankState *state)
{
    memset(&state->session, 0, sizeof state->session);
}

BankError session_login(BankState *state, SessionMode mode, const char *owner)
{
    BankError error;

    if (mode == MODE_STANDARD && !is_valid_owner_name(owner)) {
        return ERR_INVALID_OWNER_NAME;
    }
    error = load_accounts(state);
    if (error != BANK_OK) {
        return error;
    }
    if (mode == MODE_STANDARD && !owner_has_active_account(state, owner)) {
        return ERR_LOGIN_FAILED;
    }

    clear_session(state);
    state->transaction_count = 0;
    state->deleted_id_count = 0;
    state->session.mode = mode;
    if (mode == MODE_STANDARD) {
        strcpy(state->session.owner, owner);   /* length checked above */
    }
    return BANK_OK;
}

BankError session_logout(BankState *state)
{
    BankError error = save_session_files(state);

    if (error == BANK_OK) {
        clear_session(state);
    }
    return error;
}

BankError session_abort(BankState *state)
{
    clear_session(state);
    state->account_count = 0;
    state->transaction_count = 0;
    state->deleted_id_count = 0;
    return ERR_EOF_ABORT;
}

bool session_is_admin(const Session *session)
{
    return session->mode == MODE_ADMIN;
}

BankError session_resolve_account(BankState *state, const char *id,
                                   const char *entered_owner, Account **out)
{
    Account *account = find_account(state, id);

    if (account == NULL) {
        return ERR_ACCOUNT_NOT_FOUND;
    }
    if (session_is_admin(&state->session)) {
        if (entered_owner == NULL || strcmp(entered_owner, account->owner) != 0) {
            return ERR_OWNER_MISMATCH;
        }
    } else {
        if (strcmp(state->session.owner, account->owner) != 0) {
            return ERR_UNAUTHORIZED;
        }
    }
    *out = account;
    return BANK_OK;
}

BankError session_check_withdrawal_limit(const Session *session, Kurus amount)
{
    if (session_is_admin(session)) {
        return BANK_OK;
    }
    if (session->limits.withdrawn_total + amount > LIMIT_WITHDRAWAL_KURUS) {
        return ERR_WITHDRAWAL_LIMIT;
    }
    return BANK_OK;
}

BankError session_check_transfer_limit(const Session *session, Kurus amount)
{
    if (session_is_admin(session)) {
        return BANK_OK;
    }
    if (session->limits.transferred_total + amount > LIMIT_TRANSFER_KURUS) {
        return ERR_TRANSFER_LIMIT;
    }
    return BANK_OK;
}

static Kurus paybill_total(const Session *session, CompanyCode company)
{
    if (company == COMPANY_EC) {
        return session->limits.paybill_ec_total;
    }
    if (company == COMPANY_CQ) {
        return session->limits.paybill_cq_total;
    }
    return session->limits.paybill_fi_total;
}

BankError session_check_paybill_limit(const Session *session, Kurus amount,
                                       CompanyCode company)
{
    if (session_is_admin(session)) {
        return BANK_OK;
    }
    if (paybill_total(session, company) + amount > LIMIT_PAYBILL_KURUS) {
        return ERR_PAYBILL_LIMIT;
    }
    return BANK_OK;
}

void session_add_withdrawal(Session *session, Kurus amount)
{
    session->limits.withdrawn_total += amount;
}

void session_add_transfer(Session *session, Kurus amount)
{
    session->limits.transferred_total += amount;
}

void session_add_paybill(Session *session, Kurus amount, CompanyCode company)
{
    if (company == COMPANY_EC) {
        session->limits.paybill_ec_total += amount;
    } else if (company == COMPANY_CQ) {
        session->limits.paybill_cq_total += amount;
    } else {
        session->limits.paybill_fi_total += amount;
    }
}
