#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "account.h"
#include "bank.h"
#include "deposit.h"
#include "file_io.h"
#include "session.h"
#include "transactions.h"
#include "validation.h"

#define DATA_DIR       "data/"
#define LINE_MAX_BYTES 255
#define LINE_BUF       (LINE_MAX_BYTES + 2)   /* room for a CR and the NUL */

#define EXIT_LOGOUT     0
#define EXIT_INPUT_END  1
#define EXIT_FILE_ERROR 2
#define KEEP_RUNNING    (-1)

/* ---------- Console input and output ---------- */

/* Reads one line without its LF or CRLF. Returns false at end of input.
 * A line that is too long or contains a NUL byte becomes an empty string,
 * which every field rejects as malformed (CR-12, CR-13). */
static bool read_line(char line[LINE_BUF])
{
    size_t length = 0;
    bool malformed = false;
    int c = getchar();

    if (c == EOF) {
        return false;
    }
    while (c != EOF && c != '\n') {
        if (c == '\0' || length == LINE_BUF - 1) {
            malformed = true;
        } else {
            line[length++] = (char)c;
        }
        c = getchar();
    }
    if (c == '\n' && length > 0 && line[length - 1] == '\r') {
        length--;
    }
    if (malformed || length > LINE_MAX_BYTES) {
        length = 0;
    }
    line[length] = '\0';
    return true;
}

static bool prompt(const char *text, char line[LINE_BUF])
{
    puts(text);
    fflush(stdout);
    return read_line(line);
}

static const char *error_text(BankError error)
{
#define ERROR_CASE(code, text) case code: return "ERROR [" #code "]: " text
    switch (error) {
    ERROR_CASE(ERR_NO_SESSION, "No active session. Log in first.");
    ERROR_CASE(ERR_ALREADY_LOGGED_IN, "A session is already active.");
    ERROR_CASE(ERR_LOGIN_FAILED, "Login failed. Check the role and owner name.");
    ERROR_CASE(ERR_UNAUTHORIZED, "You are not authorized to perform this operation.");
    ERROR_CASE(ERR_OWNER_MISMATCH, "Owner name does not match the account.");
    ERROR_CASE(ERR_INVALID_COMMAND, "Unknown or malformed command.");
    ERROR_CASE(ERR_INVALID_ACCOUNT_ID, "Invalid account number. Use five digits from 00001 to 99999.");
    ERROR_CASE(ERR_INVALID_OWNER_NAME, "Invalid owner name. Use 1-20 characters, not all spaces, without commas or double quotes.");
    ERROR_CASE(ERR_INVALID_AMOUNT, "Invalid amount. Use digits with at most two decimals. Monetary commands require a positive amount.");
    ERROR_CASE(ERR_INVALID_COMPANY, "Invalid company code. Use EC, CQ or FI.");
    ERROR_CASE(ERR_ACCOUNT_NOT_FOUND, "Account not found.");
    ERROR_CASE(ERR_ACCOUNT_DISABLED, "Account is disabled.");
    ERROR_CASE(ERR_DUPLICATE_ACCOUNT, "Account number already exists.");
    ERROR_CASE(ERR_SAME_ACCOUNT, "Source and target accounts must be different.");
    ERROR_CASE(ERR_NEW_ACCOUNT_LOCKED, "Account was created in this session and is locked until the next session.");
    ERROR_CASE(ERR_DELETED_ID_REUSED, "Account number was deleted in this session and cannot be reused.");
    ERROR_CASE(ERR_ALREADY_NP, "Account is already on plan NP.");
    ERROR_CASE(ERR_WITHDRAWAL_LIMIT, "Session withdrawal limit of 500.00 TL would be exceeded.");
    ERROR_CASE(ERR_TRANSFER_LIMIT, "Session transfer limit of 1000.00 TL would be exceeded.");
    ERROR_CASE(ERR_PAYBILL_LIMIT, "Session bill payment limit of 2000.00 TL for this company would be exceeded.");
    ERROR_CASE(ERR_INSUFFICIENT_FUNDS, "Insufficient balance after amount and fee.");
    ERROR_CASE(ERR_BALANCE_OVERFLOW, "Resulting balance would exceed 99999.99 TL.");
    ERROR_CASE(ERR_FILE_MISSING, "Accounts file is missing or cannot be opened.");
    ERROR_CASE(ERR_FILE_CORRUPT, "Accounts file contains an unreadable record.");
    ERROR_CASE(ERR_FILE_WRITE, "Session files could not be saved.");
    ERROR_CASE(ERR_CAPACITY_EXCEEDED, "Program capacity exceeded.");
    ERROR_CASE(ERR_EOF_ABORT, "Input ended before logout. Changes discarded; files not modified.");
    case BANK_OK: break;
    }
#undef ERROR_CASE
    return "";
}

static void print_error(BankError error)
{
    puts(error_text(error));
}

/* ---------- Menu display ---------- */

static void show_banner(void)
{
    puts("=== Bank of Ciftlik ===");
    puts("");
}

static void show_pre_login_menu(void)
{
    puts("[1] Login");
    puts("[0] Exit");
}

static void show_standard_menu(const char *owner)
{
    printf("--- %s's Menu ---\n", owner);
    puts("[1] Withdrawal");
    puts("[2] Transfer");
    puts("[3] Pay Bill");
    puts("[4] Deposit");
    puts("[0] Logout");
}

static void show_admin_menu(void)
{
    puts("--- Admin Menu ---");
    puts("[1] Withdrawal    [5] Create Account");
    puts("[2] Transfer      [6] Delete Account");
    puts("[3] Pay Bill      [7] Disable Account");
    puts("[4] Deposit       [8] Change Plan");
    puts("[0] Logout");
}

static CommandType selection_to_command(const char *input, bool is_admin)
{
    if (input[0] != '\0' && input[1] == '\0') {
        switch (input[0]) {
        case '0': return CMD_LOGOUT;
        case '1': return CMD_WITHDRAWAL;
        case '2': return CMD_TRANSFER;
        case '3': return CMD_PAYBILL;
        case '4': return CMD_DEPOSIT;
        case '5': return is_admin ? CMD_CREATE     : CMD_UNKNOWN;
        case '6': return is_admin ? CMD_DELETE      : CMD_UNKNOWN;
        case '7': return is_admin ? CMD_DISABLE     : CMD_UNKNOWN;
        case '8': return is_admin ? CMD_CHANGEPLAN  : CMD_UNKNOWN;
        }
    }
    return parse_command(input);
}

/* ---------- Command handlers ----------
 * Each handler returns KEEP_RUNNING or the exit status of the program. */

static int handle_end_of_input(BankState *state)
{
    print_error(session_abort(state));
    return EXIT_INPUT_END;
}

static int handle_login(BankState *state)
{
    char role[LINE_BUF];
    char owner[LINE_BUF] = "";
    SessionMode mode;
    BankError error;

    if (!prompt("Enter role (standard/admin):", role)) {
        return handle_end_of_input(state);
    }
    error = session_parse_role(role, &mode);
    if (error != BANK_OK) {
        print_error(error);
        return KEEP_RUNNING;
    }
    if (mode == MODE_STANDARD && !prompt("Enter owner name:", owner)) {
        return handle_end_of_input(state);
    }

    error = session_login(state, mode, owner);
    if (error != BANK_OK) {
        print_error(error);
        if (error == ERR_FILE_MISSING || error == ERR_FILE_CORRUPT
            || error == ERR_CAPACITY_EXCEEDED) {
            return EXIT_FILE_ERROR;
        }
        return KEEP_RUNNING;
    }

    if (mode == MODE_ADMIN) {
        puts("OK: Logged in as administrator.");
    } else {
        printf("OK: Logged in as standard user %s.\n", state->session.owner);
    }
    return KEEP_RUNNING;
}

static int handle_logout(BankState *state)
{
    BankError error = session_logout(state);

    if (error != BANK_OK) {
        print_error(error);
        return EXIT_FILE_ERROR;
    }
    puts("OK: Logged out. Files saved.");
    return EXIT_LOGOUT;
}

static int handle_create(BankState *state)
{
    char id[LINE_BUF];
    char owner[LINE_BUF];
    char balance_text[LINE_BUF];
    BankError error;

    if (!prompt("Enter account number:", id)) {
        return handle_end_of_input(state);
    }
    if (!prompt("Enter owner name:", owner)) {
        return handle_end_of_input(state);
    }
    if (!prompt("Enter initial balance:", balance_text)) {
        return handle_end_of_input(state);
    }

    error = account_create(state, id, owner, balance_text);
    if (error != BANK_OK) {
        print_error(error);
        return KEEP_RUNNING;
    }

    printf("OK: Created account %s for %s. Plan: SP. Balance: ", id, owner);
    print_kurus(stdout, state->accounts[state->account_count - 1].balance);
    puts(" TL.");
    return KEEP_RUNNING;
}

static int handle_delete(BankState *state)
{
    char id[LINE_BUF];
    char owner[LINE_BUF];
    BankError error;

    if (!prompt("Enter account number:", id)) {
        return handle_end_of_input(state);
    }
    if (!prompt("Enter owner name:", owner)) {
        return handle_end_of_input(state);
    }

    error = account_delete(state, id, owner);
    if (error != BANK_OK) {
        print_error(error);
        return KEEP_RUNNING;
    }

    printf("OK: Deleted account %s.\n", id);
    return KEEP_RUNNING;
}

static int handle_disable(BankState *state)
{
    char id[LINE_BUF];
    char owner[LINE_BUF];
    BankError error;

    if (!prompt("Enter account number:", id)) {
        return handle_end_of_input(state);
    }
    if (!prompt("Enter owner name:", owner)) {
        return handle_end_of_input(state);
    }

    error = account_disable(state, id, owner);
    if (error != BANK_OK) {
        print_error(error);
        return KEEP_RUNNING;
    }

    printf("OK: Disabled account %s.\n", id);
    return KEEP_RUNNING;
}

static int handle_changeplan(BankState *state)
{
    char id[LINE_BUF];
    char owner[LINE_BUF];
    BankError error;

    if (!prompt("Enter account number:", id)) {
        return handle_end_of_input(state);
    }
    if (!prompt("Enter owner name:", owner)) {
        return handle_end_of_input(state);
    }

    error = account_change_plan(state, id, owner);
    if (error != BANK_OK) {
        print_error(error);
        return KEEP_RUNNING;
    }

    printf("OK: Changed account %s to plan NP.\n", id);
    return KEEP_RUNNING;
}

static bool prompt_monetary_owner(const BankState *state, char owner[LINE_BUF])
{
    owner[0] = '\0';
    if (!session_is_admin(&state->session)) {
        return true;
    }
    return prompt("Enter owner name:", owner);
}

static Kurus amount_from_text(const char *text)
{
    Kurus amount;
    bool overflow;

    if (!parse_amount(text, false, &amount, &overflow)) {
        return 0;
    }
    if (overflow) {
        return INT64_MAX;
    }
    return amount;
}

static void print_fee_and_balance(BankState *state, const char *id)
{
    const Account *account = find_account(state, id);

    printf(" Fee: ");
    print_kurus(stdout, calculate_fee(account->plan));
    printf(" TL. Balance: ");
    print_kurus(stdout, account->balance);
    puts(" TL.");
}

static int handle_withdrawal(BankState *state)
{
    char id[LINE_BUF];
    char owner[LINE_BUF];
    char amount_text[LINE_BUF];
    Kurus amount;
    BankError error;

    if (!prompt("Enter account number:", id)) {
        return handle_end_of_input(state);
    }
    if (!prompt_monetary_owner(state, owner)) {
        return handle_end_of_input(state);
    }
    if (!prompt("Enter amount:", amount_text)) {
        return handle_end_of_input(state);
    }

    amount = amount_from_text(amount_text);
    error = transaction_withdraw(state, id, owner, amount);
    if (error != BANK_OK) {
        print_error(error);
        return KEEP_RUNNING;
    }

    printf("OK: Withdrew ");
    print_kurus(stdout, amount);
    printf(" TL from account %s.", id);
    print_fee_and_balance(state, id);
    return KEEP_RUNNING;
}

static int handle_transfer(BankState *state)
{
    char source_id[LINE_BUF];
    char owner[LINE_BUF];
    char target_id[LINE_BUF];
    char amount_text[LINE_BUF];
    Kurus amount;
    BankError error;

    if (!prompt("Enter source account number:", source_id)) {
        return handle_end_of_input(state);
    }
    if (!prompt_monetary_owner(state, owner)) {
        return handle_end_of_input(state);
    }
    if (!prompt("Enter target account number:", target_id)) {
        return handle_end_of_input(state);
    }
    if (!prompt("Enter amount:", amount_text)) {
        return handle_end_of_input(state);
    }

    amount = amount_from_text(amount_text);
    error = transaction_transfer(state, source_id, owner, target_id, amount);
    if (error != BANK_OK) {
        print_error(error);
        return KEEP_RUNNING;
    }

    printf("OK: Transferred ");
    print_kurus(stdout, amount);
    printf(" TL from account %s to account %s.", source_id, target_id);
    print_fee_and_balance(state, source_id);
    return KEEP_RUNNING;
}

static int handle_deposit(BankState *state)
{
    char id[LINE_BUF];
    char owner[LINE_BUF];
    char amount_text[LINE_BUF];
    DepositReceipt receipt;
    BankError error;

    if (!prompt("Enter account number:", id)) {
        return handle_end_of_input(state);
    }
    if (!prompt_monetary_owner(state, owner)) {
        return handle_end_of_input(state);
    }
    if (!prompt("Enter amount:", amount_text)) {
        return handle_end_of_input(state);
    }

    error = execute_deposit(state, id, owner, amount_text, &receipt);
    if (error != BANK_OK) {
        print_error(error);
        return KEEP_RUNNING;
    }

    printf("OK: Deposited ");
    print_kurus(stdout, receipt.amount);
    printf(" TL to account %s. Fee: ", receipt.account_id);
    print_kurus(stdout, receipt.fee);
    printf(" TL. Balance: ");
    print_kurus(stdout, receipt.new_balance);
    puts(" TL.");
    return KEEP_RUNNING;
}

static int handle_paybill(BankState *state)
{
    char id[LINE_BUF];
    char owner[LINE_BUF];
    char company_text[LINE_BUF];
    char amount_text[LINE_BUF];
    CompanyCode company = COMPANY_NONE;
    Kurus amount;
    BankError error;

    if (!prompt("Enter account number:", id)) {
        return handle_end_of_input(state);
    }
    if (!prompt_monetary_owner(state, owner)) {
        return handle_end_of_input(state);
    }
    if (!prompt("Enter company code (EC/CQ/FI):", company_text)) {
        return handle_end_of_input(state);
    }
    if (!prompt("Enter amount:", amount_text)) {
        return handle_end_of_input(state);
    }

    if (!parse_company_code(company_text, &company)) {
        company = COMPANY_NONE;
    }
    amount = amount_from_text(amount_text);
    error = transaction_paybill(state, id, owner, company, amount);
    if (error != BANK_OK) {
        print_error(error);
        return KEEP_RUNNING;
    }

    printf("OK: Paid ");
    print_kurus(stdout, amount);
    printf(" TL to %s from account %s.", company_text, id);
    print_fee_and_balance(state, id);
    return KEEP_RUNNING;
}

static int run_command(BankState *state, CommandType command)
{
    BankError error = session_check_command(state, command);

    if (error != BANK_OK) {
        print_error(error);
        return KEEP_RUNNING;
    }
    switch (command) {
    case CMD_LOGIN:
        return handle_login(state);
    case CMD_LOGOUT:
        return handle_logout(state);
    case CMD_WITHDRAWAL:
        return handle_withdrawal(state);
    case CMD_TRANSFER:
        return handle_transfer(state);
    case CMD_PAYBILL:
        return handle_paybill(state);
    case CMD_DEPOSIT:
        return handle_deposit(state);
    case CMD_CREATE:
        return handle_create(state);
    case CMD_DELETE:
        return handle_delete(state);
    case CMD_DISABLE:
        return handle_disable(state);
    case CMD_CHANGEPLAN:
        return handle_changeplan(state);
    default:
        print_error(ERR_INVALID_COMMAND);   /* not implemented yet */
        return KEEP_RUNNING;
    }
}

int main(void)
{
    static BankState state;   /* static: too large for the stack, zeroed */
    char line[LINE_BUF];
    int status = KEEP_RUNNING;
    bool is_admin;

    strcpy(state.accounts_path, DATA_DIR DEFAULT_ACCOUNTS_FILE);
    strcpy(state.transactions_path, DATA_DIR DEFAULT_TRANSACTIONS_FILE);

    show_banner();

    while (status == KEEP_RUNNING) {
        if (state.session.mode == MODE_NONE) {
            /* Pre-login menu */
            show_pre_login_menu();
            if (!prompt("Select:", line)) {
                fflush(stdout);
                return EXIT_LOGOUT;
            }
            if (strcmp(line, "0") == 0) {
                fflush(stdout);
                return EXIT_LOGOUT;
            }
            if (strcmp(line, "1") == 0 || strcmp(line, "login") == 0) {
                status = run_command(&state, CMD_LOGIN);
            } else {
                puts("Invalid selection. Try again.");
            }
        } else {
            /* Post-login menu */
            is_admin = session_is_admin(&state.session);
            if (is_admin) {
                show_admin_menu();
            } else {
                show_standard_menu(state.session.owner);
            }
            if (!prompt("Select:", line)) {
                status = handle_end_of_input(&state);
            } else {
                CommandType cmd = selection_to_command(line, is_admin);
                status = run_command(&state, cmd);
            }
        }
    }
    fflush(stdout);
    return status;
}
