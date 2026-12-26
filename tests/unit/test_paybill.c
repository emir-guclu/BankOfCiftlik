/* Unit tests for transaction_paybill (FR-04, GR-01 to GR-06, FS-02).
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

/* Enough money in 00001 to reach the 2000.00 limit of several companies. */
static void rich_standard_session(void)
{
    standard_session();
    state.accounts[0].balance = 1000000;
}

/* The request must fail with the given error and change nothing at all. */
static void check_rejected(const char *name, const char *id, const char *owner,
                           CompanyCode company, Kurus amount,
                           BankError expected)
{
    BankError error;

    memcpy(&before, &state, sizeof state);
    error = transaction_paybill(&state, id, owner, company, amount);
    check(name, error == expected && memcmp(&before, &state, sizeof state) == 0);
}

static void check_accepted(const char *name, const char *id, const char *owner,
                           CompanyCode company, Kurus amount,
                           Kurus expected_balance, int expected_count)
{
    BankError error = transaction_paybill(&state, id, owner, company, amount);
    const Account *account = find_account(&state, id);

    check(name, error == BANK_OK
          && account->balance == expected_balance
          && account->transaction_count == expected_count);
}

static bool totals_are(Kurus ec, Kurus cq, Kurus fi)
{
    return state.session.limits.paybill_ec_total == ec
        && state.session.limits.paybill_cq_total == cq
        && state.session.limits.paybill_fi_total == fi;
}

static void test_accepted(void)
{
    const Transaction *record = &state.transactions[0];

    standard_session();
    /* 1500.00 - 50.00 - 0.05 = 1449.95 */
    check_accepted("TC-PB-01 EC 50.00", "00001", NULL, COMPANY_EC, 5000,
                   144995, 1);
    check("TC-PB-02 one complete history record",
          state.transaction_count == 1
          && record->command == CMD_PAYBILL
          && strcmp(record->account_id, "00001") == 0
          && strcmp(record->target_id, "") == 0
          && strcmp(record->owner, "") == 0
          && record->has_amount && record->amount == 5000
          && record->company == COMPANY_EC);
    check("TC-PB-03 only the EC total grows, without the fee",
          totals_are(5000, 0, 0)
          && state.session.limits.withdrawn_total == 0
          && state.session.limits.transferred_total == 0);
    check("TC-PB-04 other accounts untouched",
          state.accounts[1].balance == 30000
          && state.accounts[1].transaction_count == 0
          && state.accounts[3].balance == 100000
          && state.accounts[3].transaction_count == 0);
    check_accepted("TC-PB-05 CQ accepted", "00001", NULL, COMPANY_CQ, 1000,
                   143990, 2);
    check_accepted("TC-PB-06 FI accepted", "00001", NULL, COMPANY_FI, 2000,
                   141985, 3);
    check("TC-PB-07 each company has its own total and record",
          totals_are(5000, 1000, 2000)
          && state.transaction_count == 3
          && state.transactions[1].company == COMPANY_CQ
          && state.transactions[2].company == COMPANY_FI);

    reset_state(MODE_STANDARD, "Mehmet");
    check_accepted("TC-PB-08 NP fee: 300.00 - 100.00 - 0.10", "00002", NULL,
                   COMPANY_EC, 10000, 19990, 1);

    standard_session();
    check_accepted("TC-PB-09 smallest amount 0.01", "00001", NULL, COMPANY_FI,
                   1, 149994, 1);
}

static void test_balance_boundary(void)
{
    standard_session();
    state.accounts[0].balance = 200005;
    check_accepted("TC-PB-10 2000.05 covers 2000.00 plus fee", "00001", NULL,
                   COMPANY_EC, 200000, 0, 1);

    standard_session();
    state.accounts[0].balance = 200004;
    check_rejected("TC-PB-11 2000.04 does not cover 2000.00 plus fee", "00001",
                   NULL, COMPANY_EC, 200000, ERR_INSUFFICIENT_FUNDS);

    standard_session();
    state.accounts[3].balance = 10009;
    check_rejected("TC-PB-12 NP 100.09 does not cover 100.00 plus fee",
                   "00004", NULL, COMPANY_CQ, 10000, ERR_INSUFFICIENT_FUNDS);
}

static void test_limit(void)
{
    rich_standard_session();
    check_accepted("TC-PB-13 EC total 1999.99", "00001", NULL, COMPANY_EC,
                   199999, 799996, 1);
    check_accepted("TC-PB-14 EC total exactly 2000.00", "00001", NULL,
                   COMPANY_EC, 1, 799990, 2);
    check_rejected("TC-PB-15 EC total 2000.01", "00001", NULL, COMPANY_EC, 1,
                   ERR_PAYBILL_LIMIT);
    check_accepted("TC-PB-16 CQ limit is separate from EC", "00001", NULL,
                   COMPANY_CQ, 200000, 599985, 3);
    check_accepted("TC-PB-17 FI limit is separate from EC and CQ", "00001",
                   NULL, COMPANY_FI, 200000, 399980, 4);
    check_rejected("TC-PB-18 CQ total 2000.01", "00001", NULL, COMPANY_CQ, 1,
                   ERR_PAYBILL_LIMIT);
    check_rejected("TC-PB-19 FI total 2000.01", "00001", NULL, COMPANY_FI, 1,
                   ERR_PAYBILL_LIMIT);
    check("TC-PB-20 withdrawal limit is separate",
          transaction_withdraw(&state, "00001", NULL, 50000) == BANK_OK);

    rich_standard_session();
    check_rejected("TC-PB-21 single 2000.01", "00001", NULL, COMPANY_EC,
                   200001, ERR_PAYBILL_LIMIT);
    check_accepted("TC-PB-22 first of two own accounts", "00001", NULL,
                   COMPANY_EC, 150000, 849995, 1);
    check_rejected("TC-PB-23 company limit is shared by own accounts", "00004",
                   NULL, COMPANY_EC, 50001, ERR_PAYBILL_LIMIT);
    check_accepted("TC-PB-24 rejection does not use up the shared limit",
                   "00004", NULL, COMPANY_EC, 50000, 49990, 1);
}

static void test_admin(void)
{
    admin_session();
    state.accounts[0].balance = 1000000;
    check_accepted("TC-PB-25 admin exempt from limit, SP fee charged", "00001",
                   "Ahmet", COMPANY_EC, 200001, 799994, 1);
    check_accepted("TC-PB-26 admin exempt from cumulative limit", "00001",
                   "Ahmet", COMPANY_EC, 200001, 599988, 2);
    check_accepted("TC-PB-27 admin pays NP fee", "00002", "Mehmet", COMPANY_FI,
                   10000, 19990, 1);
    check_rejected("TC-PB-28 admin owner mismatch", "00001", "Mehmet",
                   COMPANY_EC, 100, ERR_OWNER_MISMATCH);
    check_rejected("TC-PB-29 admin still bound by balance", "00002", "Mehmet",
                   COMPANY_EC, 19981, ERR_INSUFFICIENT_FUNDS);
}

static void test_format(void)
{
    standard_session();
    check_rejected("TC-PB-30 malformed account", "12X45", NULL, COMPANY_EC,
                   100, ERR_INVALID_ACCOUNT_ID);
    check_rejected("TC-PB-31 no valid company", "00001", NULL, COMPANY_NONE,
                   100, ERR_INVALID_COMPANY);
    check_rejected("TC-PB-32 value outside the company list", "00001", NULL,
                   (CompanyCode)4, 100, ERR_INVALID_COMPANY);
    check_rejected("TC-PB-33 zero amount", "00001", NULL, COMPANY_EC, 0,
                   ERR_INVALID_AMOUNT);
    check_rejected("TC-PB-34 negative amount", "00001", NULL, COMPANY_EC, -1,
                   ERR_INVALID_AMOUNT);
    admin_session();
    check_rejected("TC-PB-35 admin empty owner", "00001", "", COMPANY_EC, 100,
                   ERR_INVALID_OWNER_NAME);
}

static void test_account_state(void)
{
    standard_session();
    check_rejected("TC-PB-36 unknown account", "00009", NULL, COMPANY_EC, 100,
                   ERR_ACCOUNT_NOT_FOUND);
    check_rejected("TC-PB-37 another customer's account", "00002", NULL,
                   COMPANY_EC, 100, ERR_UNAUTHORIZED);
    check_rejected("TC-PB-38 own disabled account", "00005", NULL, COMPANY_EC,
                   100, ERR_ACCOUNT_DISABLED);
    state.accounts[0].created_in_session = true;
    check_rejected("TC-PB-39 account created in this session", "00001", NULL,
                   COMPANY_EC, 100, ERR_NEW_ACCOUNT_LOCKED);
}

/* Each request breaks at least two rules; the documented first one wins. */
static void test_priority(void)
{
    admin_session();
    check_rejected("TC-PB-40 rank 1 before 2: mismatch, bad company", "00001",
                   "Mehmet", COMPANY_NONE, 0, ERR_OWNER_MISMATCH);
    check_rejected("TC-PB-41 prompt order: bad owner, bad company", "00001",
                   "", COMPANY_NONE, 0, ERR_INVALID_OWNER_NAME);
    check_rejected("TC-PB-42 prompt order: bad company, bad amount", "00001",
                   "Ahmet", COMPANY_NONE, 0, ERR_INVALID_COMPANY);

    standard_session();
    check_rejected("TC-PB-43 rank 2 before 3: bad company, unknown account",
                   "00009", NULL, COMPANY_NONE, 100, ERR_INVALID_COMPANY);
    check_rejected("TC-PB-44 rank 2 before 3: bad amount, disabled", "00005",
                   NULL, COMPANY_EC, 0, ERR_INVALID_AMOUNT);
    check_rejected("TC-PB-45 rank 3 before 4: disabled, over limit", "00005",
                   NULL, COMPANY_EC, 200001, ERR_ACCOUNT_DISABLED);
    check_rejected("TC-PB-46 rank 4 before 5: over limit and balance", "00001",
                   NULL, COMPANY_EC, 200001, ERR_PAYBILL_LIMIT);

    state.accounts[0].balance = 100;
    state.transaction_count = MAX_TRANSACTIONS;
    check_rejected("TC-PB-47 rank 5 before capacity", "00001", NULL,
                   COMPANY_EC, 100, ERR_INSUFFICIENT_FUNDS);
}

static void test_extremes(void)
{
    standard_session();
    check_accepted("TC-PB-48 non-zero limit total", "00001", NULL, COMPANY_EC,
                   10000, 139995, 1);
    check_rejected("TC-PB-49 largest amount does not overflow the limit sum",
                   "00001", NULL, COMPANY_EC, INT64_MAX, ERR_PAYBILL_LIMIT);
    check_rejected("TC-PB-50 most negative amount", "00001", NULL, COMPANY_EC,
                   INT64_MIN, ERR_INVALID_AMOUNT);
    admin_session();
    check_rejected("TC-PB-51 admin largest amount", "00001", "Ahmet",
                   COMPANY_EC, INT64_MAX, ERR_INSUFFICIENT_FUNDS);

    standard_session();
    state.transaction_count = MAX_TRANSACTIONS;
    check_rejected("TC-PB-52 full history", "00001", NULL, COMPANY_EC, 100,
                   ERR_CAPACITY_EXCEEDED);
    standard_session();
    state.accounts[0].transaction_count = INT_MAX;
    check_rejected("TC-PB-53 account counter at its maximum", "00001", NULL,
                   COMPANY_EC, 100, ERR_CAPACITY_EXCEEDED);
}

/* Specification section 4.3, all three commands in one session. */
static void test_specification_session(void)
{
    standard_session();
    check("TC-PB-54 specification 4.3 command results",
          transaction_withdraw(&state, "00001", NULL, 20000) == BANK_OK
          && transaction_withdraw(&state, "00001", NULL, 55001)
             == ERR_WITHDRAWAL_LIMIT
          && transaction_transfer(&state, "00001", NULL, "00002", 10000)
             == BANK_OK
          && transaction_paybill(&state, "00001", NULL, COMPANY_EC, 5000)
             == BANK_OK);
    check("TC-PB-55 specification 4.3 final accounts",
          state.accounts[0].balance == 114985
          && state.accounts[0].transaction_count == 3
          && state.accounts[1].balance == 40000
          && state.accounts[1].transaction_count == 1
          && state.accounts[2].balance == 5000
          && state.accounts[2].transaction_count == 0);
    check("TC-PB-56 specification 4.3 history order",
          state.transaction_count == 3
          && state.transactions[0].command == CMD_WITHDRAWAL
          && state.transactions[1].command == CMD_TRANSFER
          && state.transactions[2].command == CMD_PAYBILL);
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
    test_specification_session();
    printf("%d passed, %d failed\n", passed, failed);
    return failed == 0 ? 0 : 1;
}
