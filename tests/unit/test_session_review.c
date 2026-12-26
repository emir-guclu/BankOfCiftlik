#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>

#ifdef _WIN32
#include <direct.h>
#define MKDIR(path) _mkdir(path)
#else
#define MKDIR(path) mkdir(path, 0755)
#endif

#include "../../include/account.h"
#include "../../include/file_io.h"
#include "../../include/session.h"
#include "test_framework.h"

#define TMP_DIR          "tests/tmp"
#define TMP_ACCOUNTS     "tests/tmp/review_accounts.csv"
#define TMP_TRANSACTIONS "tests/tmp/review_transactions.csv"

static BankState state;

static void ensure_tmp_dir(void)
{
    MKDIR(TMP_DIR);
}

static void reset_state(void)
{
    memset(&state, 0, sizeof state);
    strcpy(state.accounts_path, TMP_ACCOUNTS);
    strcpy(state.transactions_path, TMP_TRANSACTIONS);
}

static bool write_text_file(const char *path, const char *content)
{
    FILE *fp = fopen(path, "wb");
    size_t len;

    if (fp == NULL) {
        return false;
    }
    len = strlen(content);
    if (fwrite(content, 1, len, fp) != len) {
        fclose(fp);
        return false;
    }
    fclose(fp);
    return true;
}

static void test_login_standard_utf8_owner_20_chars(void)
{
    const char *owner = "\xC3\xA7\xC4\x9F\xC4\xB1\xC3\xB6\xC5\x9F\xC3\xBC"
                        "\xC3\x87\xC4\x9E\xC4\xB0\xC3\x96\xC5\x9E\xC3\x9C"
                        "abcdefgh";
    char csv[256];

    reset_state();
    snprintf(csv, sizeof csv,
             "account_id,owner,status,balance,plan,transaction_count\n"
             "00001,%s,A,100.00,SP,0\n",
             owner);
    CHECK(write_text_file(TMP_ACCOUNTS, csv));

    CHECK_EQ_INT(session_login(&state, MODE_STANDARD, owner), BANK_OK);
    CHECK_EQ_INT(state.session.mode, MODE_STANDARD);
    CHECK(strcmp(state.session.owner, owner) == 0);
    remove(TMP_ACCOUNTS);
}

static void test_login_standard_owner_21_chars_rejected(void)
{
    const char *owner = "123456789012345678901";

    reset_state();
    CHECK(write_text_file(TMP_ACCOUNTS,
                          "account_id,owner,status,balance,plan,transaction_count\n"
                          "00001,Ahmet,A,100.00,SP,0\n"));

    CHECK_EQ_INT(session_login(&state, MODE_STANDARD, owner), ERR_INVALID_OWNER_NAME);
    CHECK_EQ_INT(state.session.mode, MODE_NONE);
    remove(TMP_ACCOUNTS);
}

static void test_login_standard_disabled_account_plus_active_account(void)
{
    reset_state();
    CHECK(write_text_file(TMP_ACCOUNTS,
                          "account_id,owner,status,balance,plan,transaction_count\n"
                          "00001,Zeynep,D,50.00,SP,0\n"
                          "00002,Zeynep,A,250.00,NP,1\n"));

    CHECK_EQ_INT(session_login(&state, MODE_STANDARD, "Zeynep"), BANK_OK);
    CHECK_EQ_INT(state.session.mode, MODE_STANDARD);
    CHECK_EQ_INT(state.account_count, 2);
    remove(TMP_ACCOUNTS);
}

static void test_limit_checks_exact_remaining(void)
{
    Session session;

    memset(&session, 0, sizeof session);
    session.mode = MODE_STANDARD;
    session_add_withdrawal(&session, 74999);

    CHECK_EQ_INT(session_check_withdrawal_limit(&session, 1), BANK_OK);
    CHECK_EQ_INT(session_check_withdrawal_limit(&session, 2), ERR_WITHDRAWAL_LIMIT);

    session_add_transfer(&session, 100000);
    CHECK_EQ_INT(session_check_transfer_limit(&session, 1), ERR_TRANSFER_LIMIT);
}

static void test_paybill_limit_cumulative_per_company(void)
{
    Session session;

    memset(&session, 0, sizeof session);
    session.mode = MODE_STANDARD;

    session_add_paybill(&session, 120000, COMPANY_CQ);
    session_add_paybill(&session, 80000, COMPANY_CQ);
    CHECK_EQ_INT(session_check_paybill_limit(&session, 1, COMPANY_CQ), ERR_PAYBILL_LIMIT);
    CHECK_EQ_INT(session_check_paybill_limit(&session, 200000, COMPANY_EC), BANK_OK);
    CHECK_EQ_INT(session_check_paybill_limit(&session, 200000, COMPANY_FI), BANK_OK);
}

static void test_logout_and_relogin_resets_counters(void)
{
    reset_state();
    CHECK(write_text_file(TMP_ACCOUNTS,
                          "account_id,owner,status,balance,plan,transaction_count\n"
                          "00001,Ahmet,A,500.00,SP,0\n"));

    CHECK_EQ_INT(session_login(&state, MODE_STANDARD, "Ahmet"), BANK_OK);
    session_add_withdrawal(&state.session, 10000);
    session_add_transfer(&state.session, 20000);
    session_add_paybill(&state.session, 30000, COMPANY_EC);
    state.transaction_count = 3;
    state.deleted_id_count = 1;

    CHECK_EQ_INT(session_logout(&state), BANK_OK);
    CHECK_EQ_INT(state.session.mode, MODE_NONE);

    CHECK_EQ_INT(session_login(&state, MODE_STANDARD, "Ahmet"), BANK_OK);
    CHECK_EQ_INT(state.transaction_count, 0);
    CHECK_EQ_INT(state.deleted_id_count, 0);
    CHECK_EQ_INT(state.session.limits.withdrawn_total, 0);
    CHECK_EQ_INT(state.session.limits.transferred_total, 0);
    CHECK_EQ_INT(state.session.limits.paybill_ec_total, 0);

    remove(TMP_ACCOUNTS);
    remove(TMP_TRANSACTIONS);
}

static void test_resolve_account_disabled_account_returns_owner_check(void)
{
    Account *account = NULL;

    reset_state();
    state.session.mode = MODE_STANDARD;
    strcpy(state.session.owner, "Ahmet");
    strcpy(state.accounts[0].id, "00005");
    strcpy(state.accounts[0].owner, "Ahmet");
    state.accounts[0].status = STATUS_DISABLED;
    state.account_count = 1;

    CHECK_EQ_INT(session_resolve_account(&state, "00005", NULL, &account), BANK_OK);
    CHECK(account != NULL);
    CHECK_EQ_INT(account->status, STATUS_DISABLED);
}

int main(void)
{
    ensure_tmp_dir();

    test_login_standard_utf8_owner_20_chars();
    test_login_standard_owner_21_chars_rejected();
    test_login_standard_disabled_account_plus_active_account();
    test_limit_checks_exact_remaining();
    test_paybill_limit_cumulative_per_company();
    test_logout_and_relogin_resets_counters();
    test_resolve_account_disabled_account_returns_owner_check();

    TEST_SUMMARY();
}
