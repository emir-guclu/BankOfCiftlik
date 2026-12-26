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
                         bool created_in_session)
{
    Account *account = &state.accounts[state.account_count++];

    strcpy(account->id, id);
    strcpy(account->owner, owner);
    account->status = status;
    account->balance = 0;
    account->plan = PLAN_SP;
    account->transaction_count = 0;
    account->created_in_session = created_in_session;
}

static void test_disable_active_success(void)
{
    reset_state(MODE_ADMIN);
    add_account("00002", "Mehmet", STATUS_ACTIVE, false);

    BankError error = account_disable(&state, "00002", "Mehmet");

    CHECK_EQ_INT(error, BANK_OK);
    CHECK_EQ_INT(state.accounts[0].status, STATUS_DISABLED);
    CHECK_EQ_INT(state.accounts[0].transaction_count, 1);
    CHECK_EQ_INT(state.transaction_count, 1);
    CHECK_EQ_INT(state.transactions[0].command, CMD_DISABLE);
}

static void test_disable_already_disabled(void)
{
    reset_state(MODE_ADMIN);
    add_account("00003", "Ayse", STATUS_DISABLED, false);

    CHECK_EQ_INT(account_disable(&state, "00003", "Ayse"), ERR_ACCOUNT_DISABLED);
}

static void test_disable_not_found(void)
{
    reset_state(MODE_ADMIN);
    add_account("00001", "Ahmet", STATUS_ACTIVE, false);

    CHECK_EQ_INT(account_disable(&state, "00099", "Ahmet"), ERR_ACCOUNT_NOT_FOUND);
}

static void test_disable_owner_mismatch(void)
{
    reset_state(MODE_ADMIN);
    add_account("00001", "Ahmet", STATUS_ACTIVE, false);

    CHECK_EQ_INT(account_disable(&state, "00001", "Mehmet"), ERR_OWNER_MISMATCH);
}

static void test_disable_new_account_locked(void)
{
    reset_state(MODE_ADMIN);
    add_account("00010", "Zeynep Kaya", STATUS_ACTIVE, true);

    CHECK_EQ_INT(account_disable(&state, "00010", "Zeynep Kaya"), ERR_NEW_ACCOUNT_LOCKED);
}

static void test_disable_transaction_capacity_exceeded(void)
{
    reset_state(MODE_ADMIN);
    add_account("00002", "Mehmet", STATUS_ACTIVE, false);
    state.transaction_count = MAX_TRANSACTIONS;

    CHECK_EQ_INT(account_disable(&state, "00002", "Mehmet"), ERR_CAPACITY_EXCEEDED);
}

static void test_disable_invalid_account_id(void)
{
    reset_state(MODE_ADMIN);
    CHECK_EQ_INT(account_disable(&state, "12X45", "Ahmet"), ERR_INVALID_ACCOUNT_ID);
}

static void test_disable_invalid_owner_name(void)
{
    reset_state(MODE_ADMIN);
    CHECK_EQ_INT(account_disable(&state, "00001", ""), ERR_INVALID_OWNER_NAME);
}

static void test_disable_then_delete_allowed(void)
{
    reset_state(MODE_ADMIN);
    add_account("00002", "Mehmet", STATUS_ACTIVE, false);
    account_disable(&state, "00002", "Mehmet");

    CHECK_EQ_INT(account_delete(&state, "00002", "Mehmet"), BANK_OK);
}

int main(void)
{
    test_disable_active_success();
    test_disable_already_disabled();
    test_disable_not_found();
    test_disable_owner_mismatch();
    test_disable_new_account_locked();
    test_disable_transaction_capacity_exceeded();
    test_disable_invalid_account_id();
    test_disable_invalid_owner_name();
    test_disable_then_delete_allowed();

    TEST_SUMMARY();
}
