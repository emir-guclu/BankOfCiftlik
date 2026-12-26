#ifndef SESSION_H
#define SESSION_H

#include "bank.h"

CommandType parse_command(const char *line);

BankError session_check_command(const BankState *state, CommandType command);

BankError session_parse_role(const char *text, SessionMode *mode);

BankError session_login(BankState *state, SessionMode mode, const char *owner);

BankError session_logout(BankState *state);

BankError session_abort(BankState *state);

bool session_is_admin(const Session *session);

BankError session_resolve_account(BankState *state, const char *id,
                                   const char *entered_owner, Account **out);

BankError session_check_withdrawal_limit(const Session *session, Kurus amount);
BankError session_check_transfer_limit(const Session *session, Kurus amount);
BankError session_check_paybill_limit(const Session *session, Kurus amount,
                                       CompanyCode company);

void session_add_withdrawal(Session *session, Kurus amount);
void session_add_transfer(Session *session, Kurus amount);
void session_add_paybill(Session *session, Kurus amount, CompanyCode company);

#endif
