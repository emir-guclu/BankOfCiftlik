#include "file_io.h"

#include <inttypes.h>
#include <limits.h>
#include <stdlib.h>
#include <string.h>

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#endif

#define ACCOUNTS_HEADER     "account_id,owner,status,balance,plan,transaction_count"
#define TRANSACTIONS_HEADER "command,account_id,target_id,owner,amount,company"
#define ACCOUNT_FIELDS      6
#define RECORD_BUF          256
#define TEMP_PATH_BUF       (BANK_PATH_MAX + 4)

typedef enum { RECORD_OK, RECORD_END, RECORD_BAD } RecordResult;

/* ---------- Validation ---------- */

bool is_valid_account_id(const char *text)
{
    if (strlen(text) != ACCOUNT_ID_LEN) {
        return false;
    }
    for (int i = 0; i < ACCOUNT_ID_LEN; i++) {
        if (text[i] < '0' || text[i] > '9') {
            return false;
        }
    }
    return strcmp(text, "00000") != 0;
}

/* Returns the byte length of the UTF-8 character at s, or 0 if invalid. */
static int utf8_char_length(const unsigned char *s)
{
    uint32_t code;
    uint32_t minimum;
    int length;

    if (s[0] < 0x80) {
        return 1;
    }
    if ((s[0] & 0xE0) == 0xC0) {
        length = 2;
        code = s[0] & 0x1Fu;
        minimum = 0x80;
    } else if ((s[0] & 0xF0) == 0xE0) {
        length = 3;
        code = s[0] & 0x0Fu;
        minimum = 0x800;
    } else if ((s[0] & 0xF8) == 0xF0) {
        length = 4;
        code = s[0] & 0x07u;
        minimum = 0x10000;
    } else {
        return 0;
    }
    for (int i = 1; i < length; i++) {
        if ((s[i] & 0xC0) != 0x80) {   /* also stops at the final NUL */
            return 0;
        }
        code = (code << 6) | (s[i] & 0x3Fu);
    }
    if (code < minimum || code > 0x10FFFF || (code >= 0xD800 && code <= 0xDFFF)) {
        return 0;
    }
    return length;
}

bool is_valid_owner_name(const char *text)
{
    const unsigned char *s = (const unsigned char *)text;
    int characters = 0;
    bool has_visible = false;

    while (*s != '\0') {
        int length = utf8_char_length(s);

        if (length == 0) {
            return false;
        }
        if (*s == ',' || *s == '"' || *s == '\r' || *s == '\n') {
            return false;
        }
        if (*s != ' ' && *s != '\t') {
            has_visible = true;
        }
        characters++;
        if (characters > OWNER_NAME_MAX_LEN) {
            return false;
        }
        s += length;
    }
    return characters >= OWNER_NAME_MIN_LEN && has_visible;
}

/* ---------- Loading ---------- */

/* Reads one record without its LF or CRLF. */
static RecordResult read_record(FILE *file, char *buffer, size_t size)
{
    size_t length = 0;
    int c = fgetc(file);

    if (c == EOF) {
        return ferror(file) ? RECORD_BAD : RECORD_END;
    }
    while (c != EOF && c != '\n') {
        if (c == '\0' || length + 1 >= size) {
            return RECORD_BAD;
        }
        buffer[length++] = (char)c;
        c = fgetc(file);
    }
    if (ferror(file)) {
        return RECORD_BAD;
    }
    if (length > 0 && buffer[length - 1] == '\r') {
        length--;
    }
    buffer[length] = '\0';
    return RECORD_OK;
}

/* Splits line in place. Returns false unless there are exactly count fields. */
static bool split_fields(char *line, char *fields[], int count)
{
    int found = 1;

    fields[0] = line;
    for (char *p = line; *p != '\0'; p++) {
        if (*p == ',') {
            if (found == count) {
                return false;
            }
            *p = '\0';
            fields[found++] = p + 1;
        }
    }
    return found == count;
}

/* Parses digits only, up to maximum. */
static bool parse_digits(const char *text, size_t length, int64_t maximum,
                         int64_t *value)
{
    int64_t result = 0;

    if (length == 0) {
        return false;
    }
    for (size_t i = 0; i < length; i++) {
        int digit = text[i] - '0';

        if (digit < 0 || digit > 9 || result > (maximum - digit) / 10) {
            return false;
        }
        result = result * 10 + digit;
    }
    *value = result;
    return true;
}

/* CSV balances always have exactly two decimals (specification, section 4). */
static bool parse_csv_balance(const char *text, Kurus *balance)
{
    const char *point = strchr(text, '.');
    int64_t lira;
    int64_t kurus;

    if (point == NULL || strlen(point + 1) != 2) {
        return false;
    }
    if (!parse_digits(text, (size_t)(point - text), BALANCE_MAX_KURUS / 100, &lira)
        || !parse_digits(point + 1, 2, 99, &kurus)) {
        return false;
    }
    *balance = lira * 100 + kurus;
    return true;
}

static bool parse_account(char *line, Account *account)
{
    char *fields[ACCOUNT_FIELDS];
    int64_t count;

    memset(account, 0, sizeof *account);
    if (!split_fields(line, fields, ACCOUNT_FIELDS)) {
        return false;
    }
    if (!is_valid_account_id(fields[0]) || !is_valid_owner_name(fields[1])) {
        return false;
    }
    strcpy(account->id, fields[0]);      /* lengths checked above */
    strcpy(account->owner, fields[1]);

    if (strcmp(fields[2], "A") == 0) {
        account->status = STATUS_ACTIVE;
    } else if (strcmp(fields[2], "D") == 0) {
        account->status = STATUS_DISABLED;
    } else {
        return false;
    }
    if (!parse_csv_balance(fields[3], &account->balance)) {
        return false;
    }
    if (strcmp(fields[4], "SP") == 0) {
        account->plan = PLAN_SP;
    } else if (strcmp(fields[4], "NP") == 0) {
        account->plan = PLAN_NP;
    } else {
        return false;
    }
    if (!parse_digits(fields[5], strlen(fields[5]), INT_MAX, &count)) {
        return false;
    }
    account->transaction_count = (int)count;
    return true;
}

static bool account_exists(const BankState *state, const char *id)
{
    for (size_t i = 0; i < state->account_count; i++) {
        if (strcmp(state->accounts[i].id, id) == 0) {
            return true;
        }
    }
    return false;
}

static BankError read_accounts(FILE *file, BankState *state)
{
    char line[RECORD_BUF];
    RecordResult result;

    if (read_record(file, line, sizeof line) != RECORD_OK
        || strcmp(line, ACCOUNTS_HEADER) != 0) {
        return ERR_FILE_CORRUPT;
    }
    while ((result = read_record(file, line, sizeof line)) == RECORD_OK) {
        Account account;

        if (!parse_account(line, &account) || account_exists(state, account.id)) {
            return ERR_FILE_CORRUPT;
        }
        if (state->account_count == MAX_ACCOUNTS) {
            return ERR_CAPACITY_EXCEEDED;
        }
        state->accounts[state->account_count++] = account;
    }
    return result == RECORD_END ? BANK_OK : ERR_FILE_CORRUPT;
}

BankError load_accounts(BankState *state)
{
    FILE *file;
    BankError error;

    state->account_count = 0;
    file = fopen(state->accounts_path, "rb");
    if (file == NULL) {
        return ERR_FILE_MISSING;
    }
    error = read_accounts(file, state);
    fclose(file);
    if (error != BANK_OK) {
        state->account_count = 0;
    }
    return error;
}

/* ---------- Saving ---------- */

void print_kurus(FILE *out, Kurus amount)
{
    fprintf(out, "%" PRId64 ".%02d", amount / 100, (int)(amount % 100));
}

static int compare_accounts(const void *left, const void *right)
{
    return strcmp(((const Account *)left)->id, ((const Account *)right)->id);
}

static void write_accounts(FILE *file, const BankState *state)
{
    fprintf(file, "%s\n", ACCOUNTS_HEADER);
    for (size_t i = 0; i < state->account_count; i++) {
        const Account *account = &state->accounts[i];

        fprintf(file, "%s,%s,%c,", account->id, account->owner, (char)account->status);
        print_kurus(file, account->balance);
        fprintf(file, ",%s,%d\n", account->plan == PLAN_SP ? "SP" : "NP",
                account->transaction_count);
    }
}

static const char *command_name(CommandType command)
{
    switch (command) {
    case CMD_WITHDRAWAL: return "withdrawal";
    case CMD_TRANSFER:   return "transfer";
    case CMD_PAYBILL:    return "paybill";
    case CMD_DEPOSIT:    return "deposit";
    case CMD_CREATE:     return "create";
    case CMD_DELETE:     return "delete";
    case CMD_DISABLE:    return "disable";
    case CMD_CHANGEPLAN: return "changeplan";
    default:             return "";
    }
}

static const char *company_name(CompanyCode company)
{
    switch (company) {
    case COMPANY_EC: return "EC";
    case COMPANY_CQ: return "CQ";
    case COMPANY_FI: return "FI";
    default:         return "";
    }
}

/* Commands must leave fields that FS-03 does not list empty or zero. */
static void write_transactions(FILE *file, const BankState *state)
{
    fprintf(file, "%s\n", TRANSACTIONS_HEADER);
    for (size_t i = 0; i < state->transaction_count; i++) {
        const Transaction *entry = &state->transactions[i];

        fprintf(file, "%s,%s,%s,%s,", command_name(entry->command),
                entry->account_id, entry->target_id, entry->owner);
        if (entry->has_amount) {
            print_kurus(file, entry->amount);
        }
        fprintf(file, ",%s\n", company_name(entry->company));
    }
}

static bool write_file(const char *path, const BankState *state,
                       void (*write)(FILE *, const BankState *))
{
    FILE *file = fopen(path, "wb");
    bool ok;

    if (file == NULL) {
        return false;
    }
    write(file, state);
    ok = !ferror(file);
    if (fclose(file) != 0) {
        ok = false;
    }
    return ok;
}

static bool replace_file(const char *source, const char *destination)
{
#ifdef _WIN32
    /* rename() does not overwrite an existing file on Windows. */
    return MoveFileExA(source, destination, MOVEFILE_REPLACE_EXISTING) != 0;
#else
    return rename(source, destination) == 0;
#endif
}

/* Both files are written in full to temporary files first, so a failed write
 * leaves the originals untouched. */
BankError save_session_files(BankState *state)
{
    char accounts_temp[TEMP_PATH_BUF];
    char transactions_temp[TEMP_PATH_BUF];

    snprintf(accounts_temp, sizeof accounts_temp, "%s.tmp", state->accounts_path);
    snprintf(transactions_temp, sizeof transactions_temp, "%s.tmp",
             state->transactions_path);

    qsort(state->accounts, state->account_count, sizeof state->accounts[0],
          compare_accounts);

    if (write_file(accounts_temp, state, write_accounts)
        && write_file(transactions_temp, state, write_transactions)
        && replace_file(transactions_temp, state->transactions_path)
        && replace_file(accounts_temp, state->accounts_path)) {
        return BANK_OK;
    }
    remove(accounts_temp);
    remove(transactions_temp);
    return ERR_FILE_WRITE;
}