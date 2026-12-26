#ifndef SESSION_H
#define SESSION_H

#include "bank.h"

/* Session rules only: no prompts and no printing. */

CommandType parse_command(const char *line);

/* Command-stage checks (console-rules 3.2). */
BankError session_check_command(const BankState *state, CommandType command);

/* Accepts exactly "standard" or "admin"; otherwise ERR_LOGIN_FAILED. */
BankError session_parse_role(const char *text, SessionMode *mode);

/* Loads accounts.csv and starts a session. owner is ignored for admins. */
BankError session_login(BankState *state, SessionMode mode, const char *owner);

/* Saves both files, then clears the session. */
BankError session_logout(BankState *state);

/* Input ended before logout: discards the session without touching files.
 * Always returns ERR_EOF_ABORT. */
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
