/* Unit tests for transaction_transfer (FR-03, GR-01 to GR-06, FS-02).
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
static void check_rejected(const char *name, const char *source,
                           const char *owner, const char *target, Kurus amount,
                           BankError expected)
{
    BankError error;

    memcpy(&before, &state, sizeof state);
    error = transaction_transfer(&state, source, owner, target, amount);
    check(name, error == expected && memcmp(&before, &state, sizeof state) == 0);
}

static bool account_is(const char *id, Kurus balance, int count)
{
    const Account *account = find_account(&state, id);

    return account->balance == balance && account->transaction_count == count;
}

static bool transfer_ok(const char *source, const char *owner,
                        const char *target, Kurus amount)
{
    return transaction_transfer(&state, source, owner, target, amount) == BANK_OK;
}

static void test_accepted(void)
{
    const Transaction *record = &state.transactions[0];

    standard_session();
    /* 1500.00 - 100.00 - 0.05 = 1399.95 and 300.00 + 100.00 = 400.00 */
    check("TC-TR-01 source pays amount and fee, target gets full amount",
          transfer_ok("00001", NULL, "00002", 10000)
          && account_is("00001", 139995, 1) && account_is("00002", 40000, 1));
    check("TC-TR-02 one complete history record",
          state.transaction_count == 1
          && record->command == CMD_TRANSFER
          && strcmp(record->account_id, "00001") == 0
          && strcmp(record->target_id, "00002") == 0
          && strcmp(record->owner, "") == 0
          && record->has_amount && record->amount == 10000
          && record->company == COMPANY_NONE);
    check("TC-TR-03 only the transfer total grows, without the fee",
          state.session.limits.transferred_total == 10000
          && state.session.limits.withdrawn_total == 0
          && state.session.limits.paybill_ec_total == 0
          && state.session.limits.paybill_cq_total == 0
          && state.session.limits.paybill_fi_total == 0);
    check("TC-TR-04 other accounts untouched",
          account_is("00003", 5000, 0) && account_is("00004", 100000, 0)
          && account_is("00005", 100000, 0));

    standard_session();
    check("TC-TR-05 fee follows the source plan (NP to SP)",
          transfer_ok("00004", NULL, "00001", 10000)
          && account_is("00004", 89990, 1) && account_is("00001", 160000, 1));

    standard_session();
    check("TC-TR-06 smallest amount 0.01",
          transfer_ok("00001", NULL, "00002", 1)
          && account_is("00001", 149994, 1) && account_is("00002", 30001, 1));

    admin_session();
    check("TC-TR-07 received money is available in the same session",
          transfer_ok("00001", "Ahmet", "00002", 100000)
          && transfer_ok("00002", "Mehmet", "00001", 129990)
          && account_is("00002", 0, 2) && account_is("00001", 179985, 2));
}

static void test_balance_boundary(void)
{
    standard_session();
    state.accounts[0].balance = 100005;
    check("TC-TR-08 1000.05 covers 1000.00 plus fee",
          transfer_ok("00001", NULL, "00002", 100000)
          && account_is("00001", 0, 1) && account_is("00002", 130000, 1));

    standard_session();
    state.accounts[0].balance = 100004;
    check_rejected("TC-TR-09 1000.04 does not cover 1000.00 plus fee", "00001",
                   NULL, "00002", 100000, ERR_INSUFFICIENT_FUNDS);

    standard_session();
    state.accounts[3].balance = 10009;
    check_rejected("TC-TR-10 NP 100.09 does not cover 100.00 plus fee",
                   "00004", NULL, "00002", 10000, ERR_INSUFFICIENT_FUNDS);

    standard_session();
    state.accounts[1].balance = 9989999;
    check("TC-TR-11 target reaches exactly 99999.99",
          transfer_ok("00001", NULL, "00002", 10000)
          && account_is("00001", 139995, 1) && account_is("00002", 9999999, 1));

    standard_session();
    state.accounts[1].balance = 9990000;
    check_rejected("TC-TR-12 target would reach 100000.00", "00001", NULL,
                   "00002", 10000, ERR_BALANCE_OVERFLOW);
}

static void test_limit(void)
{
    standard_session();
    check("TC-TR-13 total 999.99",
          transfer_ok("00001", NULL, "00002", 99999)
          && account_is("00001", 49996, 1));
    check("TC-TR-14 total exactly 1000.00",
          transfer_ok("00001", NULL, "00002", 1)
          && account_is("00001", 49990, 2) && account_is("00002", 130000, 2));
    check_rejected("TC-TR-15 total 1000.01", "00001", NULL, "00002", 1,
                   ERR_TRANSFER_LIMIT);
    check("TC-TR-16 withdrawal limit is separate",
          transaction_withdraw(&state, "00004", NULL, 50000) == BANK_OK
          && account_is("00004", 49990, 1));

    standard_session();
    check_rejected("TC-TR-17 single 1000.01", "00001", NULL, "00002", 100001,
                   ERR_TRANSFER_LIMIT);

    standard_session();
    check("TC-TR-18 first of two own accounts",
          transfer_ok("00001", NULL, "00002", 60000));
    check_rejected("TC-TR-19 limit is shared by own accounts", "00004", NULL,
                   "00002", 40001, ERR_TRANSFER_LIMIT);
    check("TC-TR-20 rejection does not use up the shared limit",
          transfer_ok("00004", NULL, "00002", 40000)
          && account_is("00004", 59990, 1) && account_is("00002", 130000, 2));

    standard_session();
    check("TC-TR-21 transfer between own accounts",
          transfer_ok("00001", NULL, "00004", 100000)
          && account_is("00004", 200000, 1));
    check_rejected("TC-TR-22 own-account transfers count toward the limit",
                   "00004", NULL, "00001", 1, ERR_TRANSFER_LIMIT);
}

static void test_admin(void)
{
    admin_session();
    check("TC-TR-23 admin exempt from limit, SP fee charged",
          transfer_ok("00001", "Ahmet", "00002", 100001)
          && account_is("00001", 49994, 1) && account_is("00002", 130001, 1));
    check("TC-TR-24 admin pays NP fee, still exempt",
          transfer_ok("00002", "Mehmet", "00001", 10000)
          && account_is("00002", 119991, 2) && account_is("00001", 59994, 2));
    check_rejected("TC-TR-25 owner must match the source, not the target",
                   "00001", "Mehmet", "00002", 100, ERR_OWNER_MISMATCH);
    check_rejected("TC-TR-26 admin still bound by balance", "00001", "Ahmet",
                   "00002", 59990, ERR_INSUFFICIENT_FUNDS);
}

static void test_format(void)
{
    standard_session();
    check_rejected("TC-TR-27 malformed source", "12X45", NULL, "00002", 100,
                   ERR_INVALID_ACCOUNT_ID);
    check_rejected("TC-TR-28 malformed target", "00001", NULL, "0002", 100,
                   ERR_INVALID_ACCOUNT_ID);
    check_rejected("TC-TR-29 zero amount", "00001", NULL, "00002", 0,
                   ERR_INVALID_AMOUNT);
    check_rejected("TC-TR-30 negative amount", "00001", NULL, "00002", -1,
                   ERR_INVALID_AMOUNT);
    admin_session();
    check_rejected("TC-TR-31 admin empty owner", "00001", "", "00002", 100,
                   ERR_INVALID_OWNER_NAME);
}

static void test_account_state(void)
{
    standard_session();
    check_rejected("TC-TR-32 unknown source", "00009", NULL, "00002", 100,
                   ERR_ACCOUNT_NOT_FOUND);
    check_rejected("TC-TR-33 unknown target", "00001", NULL, "00009", 100,
                   ERR_ACCOUNT_NOT_FOUND);
    check_rejected("TC-TR-34 disabled source", "00005", NULL, "00002", 100,
                   ERR_ACCOUNT_DISABLED);
    check_rejected("TC-TR-35 disabled target", "00001", NULL, "00003", 100,
                   ERR_ACCOUNT_DISABLED);
    check_rejected("TC-TR-36 same account", "00001", NULL, "00001", 100,
                   ERR_SAME_ACCOUNT);
    check_rejected("TC-TR-37 another customer's source", "00002", NULL,
                   "00001", 100, ERR_UNAUTHORIZED);
    admin_session();
    state.accounts[0].created_in_session = true;
    check_rejected("TC-TR-38 source created in this session", "00001", "Ahmet",
                   "00002", 100, ERR_NEW_ACCOUNT_LOCKED);
    check_rejected("TC-TR-39 target created in this session", "00002",
                   "Mehmet", "00001", 100, ERR_NEW_ACCOUNT_LOCKED);
}

/* Each request breaks at least two rules; the documented first one wins. */
static void test_priority(void)
{
    admin_session();
    check_rejected("TC-TR-40 rank 1 before 2: mismatch, bad target", "00001",
                   "Mehmet", "12X45", 0, ERR_OWNER_MISMATCH);
    check_rejected("TC-TR-41 rank 1 before 3: mismatch, same account", "00001",
                   "Mehmet", "00001", 1000, ERR_OWNER_MISMATCH);
    check_rejected("TC-TR-42 prompt order: bad owner, bad target", "00001", "",
                   "12X45", 0, ERR_INVALID_OWNER_NAME);
    check_rejected("TC-TR-43 prompt order: bad target, bad amount", "00001",
                   "Ahmet", "12X45", 0, ERR_INVALID_ACCOUNT_ID);

    standard_session();
    check_rejected("TC-TR-44 rank 2 before 3: bad amount, unknown target",
                   "00001", NULL, "00099", 0, ERR_INVALID_AMOUNT);
    check_rejected("TC-TR-45 disabled source, unknown target", "00005", NULL,
                   "00009", 100, ERR_ACCOUNT_NOT_FOUND);
    check_rejected("TC-TR-46 disabled before same account", "00005", NULL,
                   "00005", 100, ERR_ACCOUNT_DISABLED);
    check_rejected("TC-TR-47 rank 3 before 4: same account, over limit",
                   "00001", NULL, "00001", 100001, ERR_SAME_ACCOUNT);
    check_rejected("TC-TR-48 rank 3 before 4: disabled target, over limit",
                   "00001", NULL, "00003", 100001, ERR_ACCOUNT_DISABLED);
    check_rejected("TC-TR-49 rank 4 before 5: over limit and balance",
                   "00001", NULL, "00002", 150000, ERR_TRANSFER_LIMIT);

    state.accounts[0].created_in_session = true;
    check_rejected("TC-TR-50 same account before new-account lock", "00001",
                   NULL, "00001", 100, ERR_SAME_ACCOUNT);
    check_rejected("TC-TR-51 disabled target before new-account lock", "00001",
                   NULL, "00003", 100, ERR_ACCOUNT_DISABLED);

    standard_session();
    state.accounts[0].balance = 100;
    state.accounts[1].balance = 9999999;
    check_rejected("TC-TR-52 source funds before target maximum", "00001",
                   NULL, "00002", 100, ERR_INSUFFICIENT_FUNDS);

    standard_session();
    state.accounts[1].balance = 9999999;
    state.transaction_count = MAX_TRANSACTIONS;
    check_rejected("TC-TR-53 rank 5 before capacity", "00001", NULL, "00002",
                   100, ERR_BALANCE_OVERFLOW);
}

static void test_extremes(void)
{
    standard_session();
    check("TC-TR-54 non-zero limit total",
          transfer_ok("00001", NULL, "00002", 10000));
    check_rejected("TC-TR-55 largest amount does not overflow the limit sum",
                   "00001", NULL, "00002", INT64_MAX, ERR_TRANSFER_LIMIT);
    check_rejected("TC-TR-56 most negative amount", "00001", NULL, "00002",
                   INT64_MIN, ERR_INVALID_AMOUNT);
    admin_session();
    check_rejected("TC-TR-57 admin largest amount", "00001", "Ahmet", "00002",
                   INT64_MAX, ERR_INSUFFICIENT_FUNDS);

    standard_session();
    state.transaction_count = MAX_TRANSACTIONS;
    check_rejected("TC-TR-58 full history", "00001", NULL, "00002", 100,
                   ERR_CAPACITY_EXCEEDED);
    standard_session();
    state.accounts[0].transaction_count = INT_MAX;
    check_rejected("TC-TR-59 source counter at its maximum", "00001", NULL,
                   "00002", 100, ERR_CAPACITY_EXCEEDED);
    standard_session();
    state.accounts[1].transaction_count = INT_MAX;
    check_rejected("TC-TR-60 target counter at its maximum", "00001", NULL,
                   "00002", 100, ERR_CAPACITY_EXCEEDED);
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
