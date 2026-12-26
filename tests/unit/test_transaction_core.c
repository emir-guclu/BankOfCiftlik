#include <limits.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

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

static void add_account(const char *id, AccountStatus status, Kurus balance)
{
    Account *account = &state.accounts[state.account_count];

    strcpy(account->id, id);
    strcpy(account->owner, "Ahmet");
    account->status = status;
    account->balance = balance;
    account->plan = PLAN_SP;
    state.account_count++;
}

static void reset_state(void)
{
    memset(&state, 0, sizeof state);
    add_account("00001", STATUS_ACTIVE, 150000);
    add_account("00002", STATUS_ACTIVE, 30000);
    add_account("00003", STATUS_DISABLED, 5000);
}

static void save_state(void)
{
    memcpy(&before, &state, sizeof state);
}

static bool state_unchanged(void)
{
    return memcmp(&before, &state, sizeof state) == 0;
}

static Transaction make_transfer(void)
{
    Transaction record;

    memset(&record, 0, sizeof record);
    record.command = CMD_TRANSFER;
    strcpy(record.account_id, "00001");
    strcpy(record.target_id, "00002");
    record.amount = 10000;
    record.has_amount = true;
    return record;
}

static Transaction make_withdrawal(void)
{
    Transaction record;

    memset(&record, 0, sizeof record);
    record.command = CMD_WITHDRAWAL;
    strcpy(record.account_id, "00001");
    record.amount = 10000;
    record.has_amount = true;
    return record;
}

static void check_balance(const char *name, Kurus balance, Kurus change,
                          Kurus fee, BankError expected_error,
                          Kurus expected_balance)
{
    Kurus result = -777;
    BankError error = calculate_new_balance(balance, change, fee, &result);

    check(name, error == expected_error && result == expected_balance);
}

static void test_fees(void)
{
    check("TC-CORE-01 SP fee is 5", calculate_fee(PLAN_SP) == 5);
    check("TC-CORE-02 NP fee is 10", calculate_fee(PLAN_NP) == 10);
}

static void test_balance_range(void)
{
    check("TC-CORE-03 balance -1 invalid", !is_balance_in_range(-1));
    check("TC-CORE-04 balance 0 valid", is_balance_in_range(0));
    check("TC-CORE-05 balance 9999999 valid", is_balance_in_range(9999999));
    check("TC-CORE-06 balance 10000000 invalid", !is_balance_in_range(10000000));
}

static void test_new_balance(void)
{
    check_balance("TC-CORE-07 500.05 minus 500.00 SP", 50005, -50000, 5,
                  BANK_OK, 0);
    check_balance("TC-CORE-08 500.04 minus 500.00 SP", 50004, -50000, 5,
                  ERR_INSUFFICIENT_FUNDS, -777);
    check_balance("TC-CORE-09 300.00 minus 100.00 NP", 30000, -10000, 10,
                  BANK_OK, 19990);
    check_balance("TC-CORE-10 0.00 plus 0.05 SP", 0, 5, 5, BANK_OK, 0);
    check_balance("TC-CORE-11 0.00 plus 0.04 SP", 0, 4, 5,
                  ERR_INSUFFICIENT_FUNDS, -777);
    check_balance("TC-CORE-12 99000.00 plus 1000.04 SP", 9900000, 100004, 5,
                  BANK_OK, 9999999);
    check_balance("TC-CORE-13 99000.00 plus 1000.05 SP", 9900000, 100005, 5,
                  ERR_BALANCE_OVERFLOW, -777);
    check_balance("TC-CORE-14 credit without fee to maximum", 9999998, 1, 0,
                  BANK_OK, 9999999);
    check_balance("TC-CORE-15 credit without fee above maximum", 9999999, 1, 0,
                  ERR_BALANCE_OVERFLOW, -777);
}

static void test_overflow(void)
{
    check_balance("TC-CORE-16 largest credit", 9999999, INT64_MAX, 5,
                  ERR_BALANCE_OVERFLOW, -777);
    check_balance("TC-CORE-17 largest debit", 0, INT64_MIN, 10,
                  ERR_INSUFFICIENT_FUNDS, -777);
    check_balance("TC-CORE-18 negative starting balance", INT64_MIN, -1, 5,
                  ERR_INSUFFICIENT_FUNDS, -777);
    check_balance("TC-CORE-19 excessive starting balance", INT64_MAX, 1, 5,
                  ERR_BALANCE_OVERFLOW, -777);
}

static void test_accounts(void)
{
    reset_state();
    check("TC-CORE-20 find first account",
          find_account(&state, "00001") == &state.accounts[0]);
    check("TC-CORE-21 find last account",
          find_account(&state, "00003") == &state.accounts[2]);
    check("TC-CORE-22 unknown account", find_account(&state, "00009") == NULL);
    check("TC-CORE-23 active account",
          check_account_active(&state.accounts[0]) == BANK_OK);
    check("TC-CORE-24 disabled account",
          check_account_active(&state.accounts[2]) == ERR_ACCOUNT_DISABLED);
    check("TC-CORE-25 existing account unlocked",
          check_account_unlocked(&state.accounts[0]) == BANK_OK);
    state.accounts[0].created_in_session = true;
    check("TC-CORE-26 new account locked",
          check_account_unlocked(&state.accounts[0]) == ERR_NEW_ACCOUNT_LOCKED);
}

static void test_append(void)
{
    Transaction record = make_transfer();

    reset_state();
    state.transaction_count = MAX_TRANSACTIONS - 1;
    check("TC-CORE-27 last free record accepted",
          append_transaction(&state, &record) == BANK_OK
          && state.transaction_count == MAX_TRANSACTIONS
          && strcmp(state.transactions[MAX_TRANSACTIONS - 1].target_id, "00002") == 0
          && state.transactions[MAX_TRANSACTIONS - 1].amount == 10000);
    save_state();
    check("TC-CORE-28 record above capacity rejected",
          append_transaction(&state, &record) == ERR_CAPACITY_EXCEEDED);
    check("TC-CORE-29 state unchanged after full append", state_unchanged());
}

static void test_commit(void)
{
    Transaction transfer = make_transfer();
    Transaction withdrawal = make_withdrawal();
    BankError error;

    reset_state();
    error = commit_transaction(&state, &transfer, &state.accounts[0], 139995,
                               &state.accounts[1], 40000);
    check("TC-CORE-30 two-account commit",
          error == BANK_OK
          && state.accounts[0].balance == 139995
          && state.accounts[0].transaction_count == 1
          && state.accounts[1].balance == 40000
          && state.accounts[1].transaction_count == 1
          && state.transaction_count == 1);

    reset_state();
    error = commit_transaction(&state, &withdrawal, &state.accounts[0], 139995,
                               NULL, 0);
    check("TC-CORE-31 one-account commit",
          error == BANK_OK
          && state.accounts[0].balance == 139995
          && state.accounts[0].transaction_count == 1
          && state.accounts[1].balance == 30000
          && state.accounts[1].transaction_count == 0
          && state.transaction_count == 1
          && state.transactions[0].command == CMD_WITHDRAWAL
          && strcmp(state.transactions[0].account_id, "00001") == 0
          && strcmp(state.transactions[0].target_id, "") == 0
          && state.transactions[0].amount == 10000);

    reset_state();
    error = commit_transaction(&state, &transfer, &state.accounts[0], 0,
                               &state.accounts[1], 9999999);
    check("TC-CORE-40 boundary balances committed",
          error == BANK_OK
          && state.accounts[0].balance == 0
          && state.accounts[1].balance == 9999999);
}

static void check_rejected_commit(const char *name, Account *target,
                                  Kurus new_balance, Kurus new_target_balance,
                                  BankError expected_error)
{
    Transaction record = make_transfer();
    BankError error;

    save_state();
    error = commit_transaction(&state, &record, &state.accounts[0], new_balance,
                               target, new_target_balance);
    check(name, error == expected_error && state_unchanged());
}

static void test_rejected_commit(void)
{
    reset_state();
    state.transaction_count = MAX_TRANSACTIONS;
    check_rejected_commit("TC-CORE-32 full history rejects commit unchanged",
                          &state.accounts[1], 139995, 40000,
                          ERR_CAPACITY_EXCEEDED);

    reset_state();
    state.accounts[0].transaction_count = INT_MAX;
    check_rejected_commit("TC-CORE-33 source counter limit rejects unchanged",
                          &state.accounts[1], 139995, 40000,
                          ERR_CAPACITY_EXCEEDED);

    reset_state();
    state.accounts[1].transaction_count = INT_MAX;
    check_rejected_commit("TC-CORE-34 target counter limit rejects unchanged",
                          &state.accounts[1], 139995, 40000,
                          ERR_CAPACITY_EXCEEDED);

    reset_state();
    check_rejected_commit("TC-CORE-35 same account rejects unchanged",
                          &state.accounts[0], 139995, 160000,
                          ERR_SAME_ACCOUNT);
    check_rejected_commit("TC-CORE-36 source below minimum rejects unchanged",
                          &state.accounts[1], -1, 40000,
                          ERR_INSUFFICIENT_FUNDS);
    check_rejected_commit("TC-CORE-37 source above maximum rejects unchanged",
                          &state.accounts[1], 10000000, 40000,
                          ERR_BALANCE_OVERFLOW);
    check_rejected_commit("TC-CORE-38 target below minimum rejects unchanged",
                          &state.accounts[1], 139995, -1,
                          ERR_INSUFFICIENT_FUNDS);
    check_rejected_commit("TC-CORE-39 target above maximum rejects unchanged",
                          &state.accounts[1], 139995, 10000000,
                          ERR_BALANCE_OVERFLOW);
}

int main(void)
{
    test_fees();
    test_balance_range();
    test_new_balance();
    test_overflow();
    test_accounts();
    test_append();
    test_commit();
    test_rejected_commit();
    printf("%d passed, %d failed\n", passed, failed);
    return failed == 0 ? 0 : 1;
}