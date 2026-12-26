/* Unit tests for transaction_withdraw (FR-02, GR-01 to GR-06, FS-02).
 * Expected values are worked out by hand from the project specification and
 * written as literal kurus, not taken from bank.h or from program output. */
#include <limits.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "session.h"
#include "transactions.h"

static BankState state;
static BankState before;
static int passed = 0;
static int failed = 0;

static void check(const char *name, bool condition)
{
    if (condition) {
        passed++;
        printf("PASS %s\n", name);
    } else {
        failed++;
        printf("FAIL %s\n", name);
    }
}

static void add_account(const char *id, const char *owner, AccountStatus status,
                        Kurus balance, AccountPlan plan)
{
    Account *account = &state.accounts[state.account_count];

    strcpy(account->id, id);
    strcpy(account->owner, owner);
    account->status = status;
    account->balance = balance;
    account->plan = plan;
    state.account_count++;
}

/* Accounts 1 to 3 are the specification's example; 4 and 5 are extra
 * accounts of Ahmet (one active, one disabled). */
static void reset_state(SessionMode mode, const char *owner)
{
    memset(&state, 0, sizeof state);
    add_account("00001", "Ahmet", STATUS_ACTIVE, 150000, PLAN_SP);
    add_account("00002", "Mehmet", STATUS_ACTIVE, 30000, PLAN_NP);
    add_account("00003", "Ayse", STATUS_DISABLED, 5000, PLAN_SP);
    add_account("00004", "Ahmet", STATUS_ACTIVE, 100000, PLAN_NP);
    add_account("00005", "Ahmet", STATUS_DISABLED, 100000, PLAN_SP);
    state.session.mode = mode;
    strcpy(state.session.owner, owner);
}

static void standard_session(void)
{
    reset_state(MODE_STANDARD, "Ahmet");
}

static void admin_session(void)
{
    reset_state(MODE_ADMIN, "");
}

/* The request must fail with the given error and change nothing at all. */
static void check_rejected(const char *name, const char *id, const char *owner,
                           Kurus amount, BankError expected)
{
    BankError error;

    memcpy(&before, &state, sizeof state);
    error = transaction_withdraw(&state, id, owner, amount);
    check(name, error == expected && memcmp(&before, &state, sizeof state) == 0);
}

static void check_accepted(const char *name, const char *id, const char *owner,
                           Kurus amount, Kurus expected_balance,
                           int expected_count)
{
    BankError error = transaction_withdraw(&state, id, owner, amount);
    const Account *account = find_account(&state, id);

    check(name, error == BANK_OK
          && account->balance == expected_balance
          && account->transaction_count == expected_count);
}

static void test_accepted(void)
{
    const Transaction *record = &state.transactions[0];

    standard_session();
    /* 1500.00 - 200.00 - 0.05 = 1299.95 */
    check_accepted("TC-WD-01 specification example", "00001", NULL, 20000,
                   129995, 1);
    check("TC-WD-02 one complete history record",
          state.transaction_count == 1
          && record->command == CMD_WITHDRAWAL
          && strcmp(record->account_id, "00001") == 0
          && strcmp(record->target_id, "") == 0
          && strcmp(record->owner, "") == 0
          && record->has_amount && record->amount == 20000
          && record->company == COMPANY_NONE);
    check("TC-WD-03 only the withdrawal total grows, without the fee",
          state.session.limits.withdrawn_total == 20000
          && state.session.limits.transferred_total == 0
          && state.session.limits.paybill_ec_total == 0
          && state.session.limits.paybill_cq_total == 0
          && state.session.limits.paybill_fi_total == 0);
    check("TC-WD-04 other accounts untouched",
          state.accounts[1].balance == 30000
          && state.accounts[1].transaction_count == 0
          && state.accounts[3].balance == 100000
          && state.accounts[3].transaction_count == 0);

    reset_state(MODE_STANDARD, "Mehmet");
    check_accepted("TC-WD-05 NP fee: 300.00 - 100.00 - 0.10", "00002", NULL,
                   10000, 19990, 1);

    standard_session();
    check_accepted("TC-WD-06 smallest amount 0.01", "00001", NULL, 1, 149994, 1);
}

static void test_balance_boundary(void)
{
    standard_session();
    state.accounts[0].balance = 50005;
    check_accepted("TC-WD-07 500.05 covers 500.00 plus fee", "00001", NULL,
                   50000, 0, 1);

    standard_session();
    state.accounts[0].balance = 50004;
    check_rejected("TC-WD-08 500.04 does not cover 500.00 plus fee", "00001",
                   NULL, 50000, ERR_INSUFFICIENT_FUNDS);

    standard_session();
    state.accounts[3].balance = 10009;
    check_rejected("TC-WD-09 NP 100.09 does not cover 100.00 plus fee",
                   "00004", NULL, 10000, ERR_INSUFFICIENT_FUNDS);
}

static void test_limit(void)
{
    standard_session();
    check_accepted("TC-WD-10 total 749.99", "00001", NULL, 74999, 74996, 1);
    check_accepted("TC-WD-11 total exactly 750.00", "00001", NULL, 1, 74990, 2);
    check_rejected("TC-WD-12 total 750.01", "00001", NULL, 1,
                   ERR_WITHDRAWAL_LIMIT);

    standard_session();
    check_rejected("TC-WD-13 single 750.01", "00001", NULL, 75001,
                   ERR_WITHDRAWAL_LIMIT);

    standard_session();
    check_accepted("TC-WD-14 200.00 accepted", "00001", NULL, 20000, 129995, 1);
    check_rejected("TC-WD-15 then 550.01 rejected", "00001", NULL, 55001,
                   ERR_WITHDRAWAL_LIMIT);
    check_accepted("TC-WD-16 rejection does not use up the limit", "00001",
                   NULL, 55000, 74990, 2);

    standard_session();
    check_accepted("TC-WD-17 first of two own accounts", "00001", NULL, 30000,
                   119995, 1);
    check_rejected("TC-WD-18 limit is shared by own accounts", "00004", NULL,
                   45001, ERR_WITHDRAWAL_LIMIT);
    check_accepted("TC-WD-19 second account up to the shared limit", "00004",
                   NULL, 45000, 54990, 1);
}

static void test_admin(void)
{
    admin_session();
    check_accepted("TC-WD-20 admin exempt from limit, SP fee charged", "00001",
                   "Ahmet", 75001, 74994, 1);
    check_accepted("TC-WD-21 admin exempt from cumulative limit", "00001",
                   "Ahmet", 50001, 24988, 2);
    check_accepted("TC-WD-22 admin pays NP fee", "00002", "Mehmet", 10000,
                   19990, 1);
    check_rejected("TC-WD-23 admin owner mismatch", "00001", "Mehmet", 100,
                   ERR_OWNER_MISMATCH);
    check_rejected("TC-WD-24 owner comparison is case-sensitive", "00001",
                   "ahmet", 100, ERR_OWNER_MISMATCH);
    check_rejected("TC-WD-25 admin still bound by balance", "00002", "Mehmet",
                   19981, ERR_INSUFFICIENT_FUNDS);
}

static void test_format(void)
{
    standard_session();
    check_rejected("TC-WD-26 account 00000", "00000", NULL, 100,
                   ERR_INVALID_ACCOUNT_ID);
    check_rejected("TC-WD-27 account 12X45", "12X45", NULL, 100,
                   ERR_INVALID_ACCOUNT_ID);
    check_rejected("TC-WD-28 empty account", "", NULL, 100,
                   ERR_INVALID_ACCOUNT_ID);
    check_rejected("TC-WD-29 zero amount", "00001", NULL, 0,
                   ERR_INVALID_AMOUNT);
    check_rejected("TC-WD-30 negative amount", "00001", NULL, -1,
                   ERR_INVALID_AMOUNT);
    admin_session();
    check_rejected("TC-WD-31 admin empty owner", "00001", "", 100,
                   ERR_INVALID_OWNER_NAME);
}

static void test_account_state(void)
{
    standard_session();
    check_rejected("TC-WD-32 unknown account", "00009", NULL, 100,
                   ERR_ACCOUNT_NOT_FOUND);
    check_rejected("TC-WD-33 another customer's account", "00002", NULL, 100,
                   ERR_UNAUTHORIZED);
    check_rejected("TC-WD-34 own disabled account", "00005", NULL, 100,
                   ERR_ACCOUNT_DISABLED);
    admin_session();
    check_rejected("TC-WD-35 admin disabled account", "00003", "Ayse", 100,
                   ERR_ACCOUNT_DISABLED);
    state.accounts[0].created_in_session = true;
    check_rejected("TC-WD-36 account created in this session", "00001",
                   "Ahmet", 100, ERR_NEW_ACCOUNT_LOCKED);
}

/* Each request breaks at least two rules; the higher rank must win. */
static void test_priority(void)
{
    admin_session();
    check_rejected("TC-WD-37 rank 1 before 2: mismatch, bad amount", "00001",
                   "Mehmet", 0, ERR_OWNER_MISMATCH);
    check_rejected("TC-WD-38 prompt order: bad account, bad owner", "12X45",
                   "", 0, ERR_INVALID_ACCOUNT_ID);
    check_rejected("TC-WD-39 prompt order: bad owner, bad amount", "00001",
                   "", 0, ERR_INVALID_OWNER_NAME);
    check_rejected("TC-WD-40 rank 1 before 3: mismatch, disabled", "00003",
                   "Ahmet", 100, ERR_OWNER_MISMATCH);

    standard_session();
    check_rejected("TC-WD-41 rank 1 before 2: other's account, bad amount",
                   "00002", NULL, 0, ERR_UNAUTHORIZED);
    check_rejected("TC-WD-42 rank 2 before 3: bad amount, unknown account",
                   "00009", NULL, 0, ERR_INVALID_AMOUNT);
    check_rejected("TC-WD-43 rank 2 before 3: bad amount, disabled", "00005",
                   NULL, 0, ERR_INVALID_AMOUNT);
    check_rejected("TC-WD-44 rank 3 before 4: unknown account, over limit",
                   "00009", NULL, 75001, ERR_ACCOUNT_NOT_FOUND);
    check_rejected("TC-WD-45 rank 3 before 4: disabled, over limit", "00005",
                   NULL, 75001, ERR_ACCOUNT_DISABLED);
    check_rejected("TC-WD-46 rank 4 before 5: over limit and balance", "00001",
                   NULL, 150000, ERR_WITHDRAWAL_LIMIT);

    standard_session();
    state.accounts[0].balance = 100;
    state.transaction_count = MAX_TRANSACTIONS;
    check_rejected("TC-WD-47 rank 5 before capacity", "00001", NULL, 100,
                   ERR_INSUFFICIENT_FUNDS);
}

static void test_extremes(void)
{
    standard_session();
    check_accepted("TC-WD-48 non-zero limit total", "00001", NULL, 20000,
                   129995, 1);
    check_rejected("TC-WD-49 largest amount does not overflow the limit sum",
                   "00001", NULL, INT64_MAX, ERR_WITHDRAWAL_LIMIT);
    check_rejected("TC-WD-50 most negative amount", "00001", NULL, INT64_MIN,
                   ERR_INVALID_AMOUNT);

    admin_session();
    check_rejected("TC-WD-51 admin largest amount", "00001", "Ahmet",
                   INT64_MAX, ERR_INSUFFICIENT_FUNDS);
    state.accounts[0].balance = 9999999;
    check_accepted("TC-WD-52 admin largest possible withdrawal", "00001",
                   "Ahmet", 9999994, 0, 1);
    state.accounts[0].balance = 9999999;
    check_rejected("TC-WD-53 one kurus above the largest possible", "00001",
                   "Ahmet", 9999995, ERR_INSUFFICIENT_FUNDS);

    standard_session();
    state.transaction_count = MAX_TRANSACTIONS;
    check_rejected("TC-WD-54 full history", "00001", NULL, 100,
                   ERR_CAPACITY_EXCEEDED);
    standard_session();
    state.accounts[0].transaction_count = INT_MAX;
    check_rejected("TC-WD-55 account counter at its maximum", "00001", NULL,
                   100, ERR_CAPACITY_EXCEEDED);
}

int main(void)
{
    test_accepted();
    test_balance_boundary();
    test_limit();
    test_admin();
    test_format();
    test_account_state();
    test_priority();
    test_extremes();
    printf("%d passed, %d failed\n", passed, failed);
    return failed == 0 ? 0 : 1;
}
