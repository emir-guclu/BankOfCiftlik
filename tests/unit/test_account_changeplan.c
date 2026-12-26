#include <string.h>

#include "../../include/account.h"
#include "test_framework.h"

static BankState state;

static void reset_state(SessionMode mode)
{
    memset(&state, 0, sizeof state);
    state.session.mode = mode;
}

static void add_account(const char *id, const char *owner, AccountStatus status,
                         AccountPlan plan, bool created_in_session)
{
    Account *account = &state.accounts[state.account_count++];

    strcpy(account->id, id);
    strcpy(account->owner, owner);
    account->status = status;
    account->balance = 0;
    account->plan = plan;
    account->transaction_count = 0;
    account->created_in_session = created_in_session;
}

static void test_changeplan_success(void)
{
    reset_state(MODE_ADMIN);
    add_account("00001", "Ahmet", STATUS_ACTIVE, PLAN_SP, false);

    BankError error = account_change_plan(&state, "00001", "Ahmet");

    CHECK_EQ_INT(error, BANK_OK);
    CHECK_EQ_INT(state.accounts[0].plan, PLAN_NP);
    CHECK_EQ_INT(state.accounts[0].transaction_count, 1);
    CHECK_EQ_INT(state.transaction_count, 1);
    CHECK_EQ_INT(state.transactions[0].command, CMD_CHANGEPLAN);
}

static void test_changeplan_already_np(void)
{
    reset_state(MODE_ADMIN);
    add_account("00002", "Mehmet", STATUS_ACTIVE, PLAN_NP, false);

    CHECK_EQ_INT(account_change_plan(&state, "00002", "Mehmet"), ERR_ALREADY_NP);
}

static void test_changeplan_disabled_account(void)
{
    reset_state(MODE_ADMIN);
    add_account("00003", "Ayse", STATUS_DISABLED, PLAN_SP, false);

    CHECK_EQ_INT(account_change_plan(&state, "00003", "Ayse"), ERR_ACCOUNT_DISABLED);
}

static void test_changeplan_not_found(void)
{
    reset_state(MODE_ADMIN);
    add_account("00001", "Ahmet", STATUS_ACTIVE, PLAN_SP, false);

    CHECK_EQ_INT(account_change_plan(&state, "00099", "Ahmet"), ERR_ACCOUNT_NOT_FOUND);
}

static void test_changeplan_owner_mismatch(void)
{
    reset_state(MODE_ADMIN);
    add_account("00001", "Ahmet", STATUS_ACTIVE, PLAN_SP, false);

    CHECK_EQ_INT(account_change_plan(&state, "00001", "Mehmet"), ERR_OWNER_MISMATCH);
}

static void test_changeplan_new_account_locked(void)
{
    reset_state(MODE_ADMIN);
    add_account("00010", "Zeynep Kaya", STATUS_ACTIVE, PLAN_SP, true);

    CHECK_EQ_INT(account_change_plan(&state, "00010", "Zeynep Kaya"), ERR_NEW_ACCOUNT_LOCKED);
}

static void test_changeplan_transaction_capacity_exceeded(void)
{
    reset_state(MODE_ADMIN);
    add_account("00001", "Ahmet", STATUS_ACTIVE, PLAN_SP, false);
    state.transaction_count = MAX_TRANSACTIONS;

    CHECK_EQ_INT(account_change_plan(&state, "00001", "Ahmet"), ERR_CAPACITY_EXCEEDED);
}

static void test_changeplan_invalid_account_id(void)
{
    reset_state(MODE_ADMIN);
    CHECK_EQ_INT(account_change_plan(&state, "12X45", "Ahmet"), ERR_INVALID_ACCOUNT_ID);
}

static void test_changeplan_invalid_owner_name(void)
{
    reset_state(MODE_ADMIN);
    CHECK_EQ_INT(account_change_plan(&state, "00001", ""), ERR_INVALID_OWNER_NAME);
}

static void test_changeplan_repeat_rejected(void)
{
    reset_state(MODE_ADMIN);
    add_account("00001", "Ahmet", STATUS_ACTIVE, PLAN_SP, false);
    account_change_plan(&state, "00001", "Ahmet");

    CHECK_EQ_INT(account_change_plan(&state, "00001", "Ahmet"), ERR_ALREADY_NP);
}

int main(void)
{
    test_changeplan_success();
    test_changeplan_already_np();
    test_changeplan_disabled_account();
    test_changeplan_not_found();
    test_changeplan_owner_mismatch();
    test_changeplan_new_account_locked();
    test_changeplan_transaction_capacity_exceeded();
    test_changeplan_invalid_account_id();
    test_changeplan_invalid_owner_name();
    test_changeplan_repeat_rejected();

    TEST_SUMMARY();
}
