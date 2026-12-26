#include <string.h>

#include "../../include/account.h"
#include "test_framework.h"

static BankState state;

static void reset_state(void)
{
    memset(&state, 0, sizeof state);
}

static void add_account(const char *id, const char *owner, AccountStatus status)
{
    Account *account = &state.accounts[state.account_count++];

    strcpy(account->id, id);
    strcpy(account->owner, owner);
    account->status = status;
    account->balance = 0;
    account->plan = PLAN_SP;
    account->transaction_count = 0;
    account->created_in_session = false;
}

static void test_find_account_found(void)
{
    reset_state();
    add_account("00001", "Ahmet", STATUS_ACTIVE);
    add_account("00002", "Mehmet", STATUS_ACTIVE);

    Account *found = find_account(&state, "00002");

    CHECK(found != NULL);
    CHECK(strcmp(found->owner, "Mehmet") == 0);
}

static void test_find_account_not_found(void)
{
    reset_state();
    add_account("00001", "Ahmet", STATUS_ACTIVE);

    CHECK(find_account(&state, "00099") == NULL);
}

static void test_find_account_empty_state(void)
{
    reset_state();
    CHECK(find_account(&state, "00001") == NULL);
}

int main(void)
{
    test_find_account_found();
    test_find_account_not_found();
    test_find_account_empty_state();

    TEST_SUMMARY();
}
