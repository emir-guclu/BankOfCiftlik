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

static void test_delete_active_success(void)
{
    reset_state(MODE_ADMIN);
    add_account("00001", "Ahmet", STATUS_ACTIVE, false);

    BankError error = account_delete(&state, "00001", "Ahmet");

    CHECK_EQ_INT(error, BANK_OK);
    CHECK_EQ_INT(state.account_count, 0);
    CHECK_EQ_INT(state.deleted_id_count, 1);
    CHECK(strcmp(state.deleted_ids[0], "00001") == 0);
    CHECK_EQ_INT(state.transaction_count, 1);
    CHECK_EQ_INT(state.transactions[0].command, CMD_DELETE);
}

static void test_delete_disabled_success(void)
{
    reset_state(MODE_ADMIN);
    add_account("00003", "Ayse", STATUS_DISABLED, false);

    CHECK_EQ_INT(account_delete(&state, "00003", "Ayse"), BANK_OK);
}

static void test_delete_not_found(void)
{
    reset_state(MODE_ADMIN);
    add_account("00001", "Ahmet", STATUS_ACTIVE, false);

    CHECK_EQ_INT(account_delete(&state, "00099", "Ahmet"), ERR_ACCOUNT_NOT_FOUND);
}

static void test_delete_owner_mismatch(void)
{
    reset_state(MODE_ADMIN);
    add_account("00001", "Ahmet", STATUS_ACTIVE, false);

    CHECK_EQ_INT(account_delete(&state, "00001", "Mehmet"), ERR_OWNER_MISMATCH);
}

static void test_delete_invalid_account_id(void)
{
    reset_state(MODE_ADMIN);
    CHECK_EQ_INT(account_delete(&state, "12X45", "Ahmet"), ERR_INVALID_ACCOUNT_ID);
}

static void test_delete_invalid_owner_name(void)
{
    reset_state(MODE_ADMIN);
    CHECK_EQ_INT(account_delete(&state, "00001", ""), ERR_INVALID_OWNER_NAME);
}

static void test_delete_new_account_locked(void)
{
    reset_state(MODE_ADMIN);
    add_account("00010", "Zeynep Kaya", STATUS_ACTIVE, true);

    CHECK_EQ_INT(account_delete(&state, "00010", "Zeynep Kaya"), ERR_NEW_ACCOUNT_LOCKED);
}

static void test_delete_capacity_exceeded(void)
{
    reset_state(MODE_ADMIN);
    add_account("00001", "Ahmet", STATUS_ACTIVE, false);
    state.deleted_id_count = MAX_DELETED_IDS;

    CHECK_EQ_INT(account_delete(&state, "00001", "Ahmet"), ERR_CAPACITY_EXCEEDED);
}

static void test_delete_transaction_capacity_exceeded(void)
{
    reset_state(MODE_ADMIN);
    add_account("00001", "Ahmet", STATUS_ACTIVE, false);
    state.transaction_count = MAX_TRANSACTIONS;

    CHECK_EQ_INT(account_delete(&state, "00001", "Ahmet"), ERR_CAPACITY_EXCEEDED);
}

static void test_delete_then_recreate_rejected(void)
{
    reset_state(MODE_ADMIN);
    add_account("00003", "Ayse", STATUS_DISABLED, false);
    account_delete(&state, "00003", "Ayse");

    CHECK_EQ_INT(account_create(&state, "00003", "Ayse", "0"), ERR_DELETED_ID_REUSED);
}

int main(void)
{
    test_delete_active_success();
    test_delete_disabled_success();
    test_delete_not_found();
    test_delete_owner_mismatch();
    test_delete_invalid_account_id();
    test_delete_invalid_owner_name();
    test_delete_new_account_locked();
    test_delete_capacity_exceeded();
    test_delete_transaction_capacity_exceeded();
    test_delete_then_recreate_rejected();

    TEST_SUMMARY();
}
