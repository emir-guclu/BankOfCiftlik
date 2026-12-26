#include <string.h>

#include "../../include/account.h"
#include "test_framework.h"

static BankState state;

static void reset_state(void)
{
    memset(&state, 0, sizeof state);
}

static void add_account(const char *id, const char *owner)
{
    Account *account = &state.accounts[state.account_count++];

    strcpy(account->id, id);
    strcpy(account->owner, owner);
    account->status = STATUS_ACTIVE;
    account->balance = 0;
    account->plan = PLAN_SP;
    account->transaction_count = 0;
    account->created_in_session = false;
}

static void test_parse_initial_balance(void)
{
    Kurus value;

    CHECK(parse_initial_balance("0", &value) == true);
    CHECK_EQ_INT(value, 0);
    CHECK(parse_initial_balance("0.00", &value) == true);
    CHECK_EQ_INT(value, 0);
    CHECK(parse_initial_balance("10.5", &value) == true);
    CHECK_EQ_INT(value, 1050);
    CHECK(parse_initial_balance("0010.50", &value) == true);
    CHECK_EQ_INT(value, 1050);
    CHECK(parse_initial_balance("99999.99", &value) == true);
    CHECK_EQ_INT(value, 9999999);
    CHECK(parse_initial_balance("100000.00", &value) == true);
    CHECK_EQ_INT(value, 10000000);

    CHECK(parse_initial_balance("", &value) == false);
    CHECK(parse_initial_balance(".50", &value) == false);
    CHECK(parse_initial_balance("10.", &value) == false);
    CHECK(parse_initial_balance("10.555", &value) == false);
    CHECK(parse_initial_balance("-5", &value) == false);
    CHECK(parse_initial_balance("abc", &value) == false);
    CHECK(parse_initial_balance("10,50", &value) == false);
    CHECK(parse_initial_balance("10.5a", &value) == false);
    CHECK(parse_initial_balance("99999999999999999999.00", &value) == true);
}

static void test_create_success(void)
{
    reset_state();

    BankError error = account_create(&state, "00010", "Zeynep Kaya", "0");

    CHECK_EQ_INT(error, BANK_OK);
    CHECK_EQ_INT(state.account_count, 1);
    CHECK_EQ_INT(state.accounts[0].status, STATUS_ACTIVE);
    CHECK_EQ_INT(state.accounts[0].plan, PLAN_SP);
    CHECK_EQ_INT(state.accounts[0].transaction_count, 1);
    CHECK(state.accounts[0].created_in_session == true);
    CHECK_EQ_INT(state.transaction_count, 1);
    CHECK_EQ_INT(state.transactions[0].command, CMD_CREATE);
}

static void test_create_invalid_account_id(void)
{
    reset_state();
    CHECK_EQ_INT(account_create(&state, "12X45", "Ahmet", "0"), ERR_INVALID_ACCOUNT_ID);
}

static void test_create_invalid_owner_name(void)
{
    reset_state();
    CHECK_EQ_INT(account_create(&state, "00010", "", "0"), ERR_INVALID_OWNER_NAME);
}

static void test_create_invalid_amount(void)
{
    reset_state();
    CHECK_EQ_INT(account_create(&state, "00010", "Ahmet", "10.555"), ERR_INVALID_AMOUNT);
}

static void test_create_duplicate_account(void)
{
    reset_state();
    add_account("00001", "Ahmet");

    CHECK_EQ_INT(account_create(&state, "00001", "Ahmet", "0"), ERR_DUPLICATE_ACCOUNT);
}

static void test_create_deleted_id_reused(void)
{
    reset_state();
    strcpy(state.deleted_ids[0], "00003");
    state.deleted_id_count = 1;

    CHECK_EQ_INT(account_create(&state, "00003", "Ayse", "0"), ERR_DELETED_ID_REUSED);
}

static void test_create_deleted_ids_not_matched(void)
{
    reset_state();
    strcpy(state.deleted_ids[0], "00003");
    state.deleted_id_count = 1;

    CHECK_EQ_INT(account_create(&state, "00010", "Ahmet", "0"), BANK_OK);
}

static void test_create_balance_overflow(void)
{
    reset_state();
    CHECK_EQ_INT(account_create(&state, "00010", "Ahmet", "100000.00"), ERR_BALANCE_OVERFLOW);
}

static void test_create_balance_boundary_accepted(void)
{
    reset_state();
    CHECK_EQ_INT(account_create(&state, "00010", "Ahmet", "99999.99"), BANK_OK);
}

static void test_create_capacity_exceeded(void)
{
    reset_state();
    state.account_count = MAX_ACCOUNTS;

    CHECK_EQ_INT(account_create(&state, "00010", "Ahmet", "0"), ERR_CAPACITY_EXCEEDED);
}

int main(void)
{
    test_parse_initial_balance();
    test_create_success();
    test_create_invalid_account_id();
    test_create_invalid_owner_name();
    test_create_invalid_amount();
    test_create_duplicate_account();
    test_create_deleted_id_reused();
    test_create_deleted_ids_not_matched();
    test_create_balance_overflow();
    test_create_balance_boundary_accepted();
    test_create_capacity_exceeded();

    TEST_SUMMARY();
}
