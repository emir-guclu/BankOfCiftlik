#include <string.h>

#include "../../include/deposit.h"
#include "test_framework.h"

static BankState state;
static BankState before;

static void add_account(const char *id,
                        const char *owner,
                        AccountStatus status,
                        Kurus balance,
                        AccountPlan plan,
                        bool created_in_session)
{
    Account *acc = &state.accounts[state.account_count];

    memset(acc, 0, sizeof(*acc));
    strcpy(acc->id, id);
    strcpy(acc->owner, owner);
    acc->status = status;
    acc->balance = balance;
    acc->plan = plan;
    acc->transaction_count = 0;
    acc->created_in_session = created_in_session;
    state.account_count++;
}

static void reset_state(SessionMode mode, const char *session_owner)
{
    memset(&state, 0, sizeof(state));
    add_account("00001", "Ahmet", STATUS_ACTIVE, 150000, PLAN_SP, false);
    add_account("00002", "Mehmet", STATUS_ACTIVE, 30000, PLAN_NP, false);
    add_account("00003", "Ayse", STATUS_DISABLED, 5000, PLAN_SP, false);
    add_account("00004", "Ahmet", STATUS_ACTIVE, 0, PLAN_SP, false);
    add_account("00005", "Ahmet", STATUS_DISABLED, 10000, PLAN_SP, false);
    add_account("00006", "Ahmet", STATUS_ACTIVE, 0, PLAN_NP, false);
    add_account("00007", "Ahmet", STATUS_ACTIVE, 9900000, PLAN_SP, false);
    add_account("00008", "Ahmet", STATUS_ACTIVE, 10000, PLAN_SP, true);
    state.session.mode = mode;
    strcpy(state.session.owner, session_owner);
}

static void check_rejected(const char *id,
                           const char *owner,
                           const char *amount_text,
                           BankError expected)
{
    DepositReceipt receipt;
    BankError err;

    memset(&receipt, 0, sizeof(receipt));
    memcpy(&before, &state, sizeof(state));
    err = execute_deposit(&state, id, owner, amount_text, &receipt);
    CHECK_EQ_INT(err, expected);
    CHECK(memcmp(&before, &state, sizeof(state)) == 0);
}

static void test_sp_lower_boundary(void)
{
    DepositReceipt receipt;
    BankError err;

    reset_state(MODE_STANDARD, "Ahmet");
    check_rejected("00004", "", "0.04", ERR_INSUFFICIENT_FUNDS);

    memset(&receipt, 0, sizeof(receipt));
    err = execute_deposit(&state, "00004", "", "0.05", &receipt);
    CHECK_EQ_INT(err, BANK_OK);
    CHECK_EQ_INT(state.accounts[3].balance, 0);
    CHECK_EQ_INT(state.accounts[3].transaction_count, 1);
    CHECK_EQ_INT(receipt.amount, 5);
    CHECK_EQ_INT(receipt.fee, 5);
    CHECK_EQ_INT(receipt.new_balance, 0);
    CHECK(strcmp(receipt.account_id, "00004") == 0);
    CHECK_EQ_INT(state.transaction_count, 1);
    CHECK_EQ_INT(state.transactions[0].command, CMD_DEPOSIT);
    CHECK(strcmp(state.transactions[0].account_id, "00004") == 0);
    CHECK(strcmp(state.transactions[0].target_id, "") == 0);
    CHECK(state.transactions[0].has_amount);
    CHECK_EQ_INT(state.transactions[0].amount, 5);
    CHECK_EQ_INT(state.transactions[0].company, COMPANY_NONE);
}

static void test_sp_upper_boundary(void)
{
    DepositReceipt receipt;
    BankError err;

    reset_state(MODE_STANDARD, "Ahmet");
    check_rejected("00007", "", "1000.05", ERR_BALANCE_OVERFLOW);

    memset(&receipt, 0, sizeof(receipt));
    err = execute_deposit(&state, "00007", "", "1000.04", &receipt);
    CHECK_EQ_INT(err, BANK_OK);
    CHECK_EQ_INT(state.accounts[6].balance, 9999999);
    CHECK_EQ_INT(state.accounts[6].transaction_count, 1);
    CHECK_EQ_INT(receipt.amount, 100004);
    CHECK_EQ_INT(receipt.fee, 5);
    CHECK_EQ_INT(receipt.new_balance, 9999999);
    CHECK_EQ_INT(state.transaction_count, 1);
}

static void test_np_fee(void)
{
    DepositReceipt receipt;
    BankError err;

    reset_state(MODE_STANDARD, "Ahmet");
    check_rejected("00006", "", "0.09", ERR_INSUFFICIENT_FUNDS);

    memset(&receipt, 0, sizeof(receipt));
    err = execute_deposit(&state, "00006", "", "0.10", &receipt);
    CHECK_EQ_INT(err, BANK_OK);
    CHECK_EQ_INT(state.accounts[5].balance, 0);
    CHECK_EQ_INT(state.accounts[5].transaction_count, 1);
    CHECK_EQ_INT(receipt.amount, 10);
    CHECK_EQ_INT(receipt.fee, 10);
    CHECK_EQ_INT(receipt.new_balance, 0);

    reset_state(MODE_STANDARD, "Mehmet");
    memset(&receipt, 0, sizeof(receipt));
    err = execute_deposit(&state, "00002", "", "100.00", &receipt);
    CHECK_EQ_INT(err, BANK_OK);
    CHECK_EQ_INT(state.accounts[1].balance, 39990);
    CHECK_EQ_INT(state.accounts[1].transaction_count, 1);
    CHECK_EQ_INT(receipt.fee, 10);
    CHECK_EQ_INT(receipt.new_balance, 39990);
}

static void test_authorization_and_status(void)
{
    DepositReceipt receipt;
    BankError err;

    reset_state(MODE_NONE, "");
    check_rejected("00001", "", "10.00", ERR_NO_SESSION);

    reset_state(MODE_STANDARD, "Ahmet");
    check_rejected("00002", "", "10.00", ERR_UNAUTHORIZED);
    check_rejected("00009", "", "10.00", ERR_ACCOUNT_NOT_FOUND);
    check_rejected("00005", "", "10.00", ERR_ACCOUNT_DISABLED);
    check_rejected("00008", "", "10.00", ERR_NEW_ACCOUNT_LOCKED);

    reset_state(MODE_ADMIN, "");
    check_rejected("00001", "Mehmet", "10.00", ERR_OWNER_MISMATCH);
    check_rejected("00001", "ahmet", "10.00", ERR_OWNER_MISMATCH);
    check_rejected("00009", "Ahmet", "10.00", ERR_ACCOUNT_NOT_FOUND);
    check_rejected("00003", "Ayse", "10.00", ERR_ACCOUNT_DISABLED);
    check_rejected("00008", "Ahmet", "10.00", ERR_NEW_ACCOUNT_LOCKED);

    memset(&receipt, 0, sizeof(receipt));
    err = execute_deposit(&state, "00001", "Ahmet", "50.00", &receipt);
    CHECK_EQ_INT(err, BANK_OK);
    CHECK_EQ_INT(state.accounts[0].balance, 154995);
    CHECK_EQ_INT(state.accounts[0].transaction_count, 1);
    CHECK_EQ_INT(receipt.amount, 5000);
    CHECK_EQ_INT(receipt.fee, 5);
    CHECK_EQ_INT(receipt.new_balance, 154995);
    CHECK_EQ_INT(state.transaction_count, 1);
}

static void test_format_overflow_and_capacity(void)
{
    reset_state(MODE_STANDARD, "Ahmet");
    check_rejected("00001", "", "0", ERR_INVALID_AMOUNT);
    check_rejected("00001", "", "0.0", ERR_INVALID_AMOUNT);
    check_rejected("00001", "", "0.00", ERR_INVALID_AMOUNT);
    check_rejected("00001", "", "-5", ERR_INVALID_AMOUNT);
    check_rejected("00001", "", "abc", ERR_INVALID_AMOUNT);
    check_rejected("00001", "", "10.555", ERR_INVALID_AMOUNT);
    check_rejected("00001", "", "", ERR_INVALID_AMOUNT);
    check_rejected("00000", "", "10.00", ERR_INVALID_ACCOUNT_ID);
    check_rejected("12X45", "", "10.00", ERR_INVALID_ACCOUNT_ID);
    check_rejected("", "", "10.00", ERR_INVALID_ACCOUNT_ID);
    check_rejected("00001", "", "99999999999999999999.99", ERR_BALANCE_OVERFLOW);

    reset_state(MODE_ADMIN, "");
    check_rejected("00001", "", "10.00", ERR_INVALID_OWNER_NAME);
    check_rejected("00001", "   ", "10.00", ERR_INVALID_OWNER_NAME);

    reset_state(MODE_STANDARD, "Ahmet");
    state.transaction_count = MAX_TRANSACTIONS;
    check_rejected("00001", "", "10.00", ERR_CAPACITY_EXCEEDED);
}

static void test_error_priority(void)
{
    reset_state(MODE_ADMIN, "");
    check_rejected("00001", "Mehmet", "abc", ERR_OWNER_MISMATCH);
    check_rejected("00003", "Ahmet", "10.00", ERR_OWNER_MISMATCH);

    reset_state(MODE_STANDARD, "Ahmet");
    check_rejected("00002", "", "abc", ERR_UNAUTHORIZED);
    check_rejected("00009", "", "abc", ERR_INVALID_AMOUNT);
    check_rejected("00005", "", "0", ERR_INVALID_AMOUNT);
}

int main(void)
{
    test_sp_lower_boundary();
    test_sp_upper_boundary();
    test_np_fee();
    test_authorization_and_status();
    test_format_overflow_and_capacity();
    test_error_priority();
    TEST_SUMMARY();
}
