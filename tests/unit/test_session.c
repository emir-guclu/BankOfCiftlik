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
#include "../../include/session.h"
#include "../../include/file_io.h"
#include "test_framework.h"

#define FIXTURE_ACCOUNTS "tests/fixtures/accounts_basic.csv"
#define TMP_ACCOUNTS     "tests/tmp/accounts.csv"
#define TMP_TRANSACTIONS "tests/tmp/transactions.csv"

static BankState state;

static void ensure_tmp_dir(void)
{
    MKDIR("tests/tmp");
}

static bool copy_file(const char *src, const char *dst)
{
    FILE *in = fopen(src, "rb");
    FILE *out;
    char buffer[4096];
    size_t n;
    bool ok = true;

    if (in == NULL) {
        return false;
    }
    out = fopen(dst, "wb");
    if (out == NULL) {
        fclose(in);
        return false;
    }
    while ((n = fread(buffer, 1, sizeof buffer, in)) > 0) {
        if (fwrite(buffer, 1, n, out) != n) {
            ok = false;
            break;
        }
    }
    fclose(in);
    fclose(out);
    return ok;
}

static bool files_equal(const char *a, const char *b)
{
    FILE *fa = fopen(a, "rb");
    FILE *fb = fopen(b, "rb");
    int ca = 0;
    int cb = 0;
    bool equal = true;

    if (fa == NULL || fb == NULL) {
        if (fa != NULL) {
            fclose(fa);
        }
        if (fb != NULL) {
            fclose(fb);
        }
        return false;
    }
    do {
        ca = fgetc(fa);
        cb = fgetc(fb);
        if (ca != cb) {
            equal = false;
            break;
        }
    } while (ca != EOF);
    fclose(fa);
    fclose(fb);
    return equal;
}

static void reset_state(void)
{
    memset(&state, 0, sizeof state);
    strcpy(state.accounts_path, TMP_ACCOUNTS);
    strcpy(state.transactions_path, TMP_TRANSACTIONS);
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

static void test_parse_command(void)
{
    CHECK_EQ_INT(parse_command("login"), CMD_LOGIN);
    CHECK_EQ_INT(parse_command("logout"), CMD_LOGOUT);
    CHECK_EQ_INT(parse_command("withdrawal"), CMD_WITHDRAWAL);
    CHECK_EQ_INT(parse_command("transfer"), CMD_TRANSFER);
    CHECK_EQ_INT(parse_command("paybill"), CMD_PAYBILL);
    CHECK_EQ_INT(parse_command("deposit"), CMD_DEPOSIT);
    CHECK_EQ_INT(parse_command("create"), CMD_CREATE);
    CHECK_EQ_INT(parse_command("delete"), CMD_DELETE);
    CHECK_EQ_INT(parse_command("disable"), CMD_DISABLE);
    CHECK_EQ_INT(parse_command("changeplan"), CMD_CHANGEPLAN);

    CHECK_EQ_INT(parse_command("Deposit"), CMD_UNKNOWN);
    CHECK_EQ_INT(parse_command("DEPOSIT"), CMD_UNKNOWN);
    CHECK_EQ_INT(parse_command(" deposit"), CMD_UNKNOWN);
    CHECK_EQ_INT(parse_command("deposit "), CMD_UNKNOWN);
    CHECK_EQ_INT(parse_command("withdraw"), CMD_UNKNOWN);
    CHECK_EQ_INT(parse_command(""), CMD_UNKNOWN);
}

static void test_parse_role(void)
{
    SessionMode mode;

    CHECK_EQ_INT(session_parse_role("standard", &mode), BANK_OK);
    CHECK_EQ_INT(mode, MODE_STANDARD);
    CHECK_EQ_INT(session_parse_role("admin", &mode), BANK_OK);
    CHECK_EQ_INT(mode, MODE_ADMIN);

    CHECK_EQ_INT(session_parse_role("Admin", &mode), ERR_LOGIN_FAILED);
    CHECK_EQ_INT(session_parse_role("ADMIN", &mode), ERR_LOGIN_FAILED);
    CHECK_EQ_INT(session_parse_role("administrator", &mode), ERR_LOGIN_FAILED);
    CHECK_EQ_INT(session_parse_role("admin ", &mode), ERR_LOGIN_FAILED);
    CHECK_EQ_INT(session_parse_role("", &mode), ERR_LOGIN_FAILED);
}

static void test_check_command_no_session(void)
{
    reset_state();
    CHECK_EQ_INT(session_check_command(&state, CMD_LOGIN), BANK_OK);
    CHECK_EQ_INT(session_check_command(&state, CMD_LOGOUT), ERR_NO_SESSION);
    CHECK_EQ_INT(session_check_command(&state, CMD_WITHDRAWAL), ERR_NO_SESSION);
    CHECK_EQ_INT(session_check_command(&state, CMD_UNKNOWN), ERR_NO_SESSION);
}

static void test_check_command_already_logged_in(void)
{
    reset_state();
    state.session.mode = MODE_STANDARD;
    CHECK_EQ_INT(session_check_command(&state, CMD_LOGIN), ERR_ALREADY_LOGGED_IN);
}

static void test_check_command_standard_rejects_admin_commands(void)
{
    reset_state();
    state.session.mode = MODE_STANDARD;
    CHECK_EQ_INT(session_check_command(&state, CMD_CREATE), ERR_UNAUTHORIZED);
    CHECK_EQ_INT(session_check_command(&state, CMD_DELETE), ERR_UNAUTHORIZED);
    CHECK_EQ_INT(session_check_command(&state, CMD_DISABLE), ERR_UNAUTHORIZED);
    CHECK_EQ_INT(session_check_command(&state, CMD_CHANGEPLAN), ERR_UNAUTHORIZED);
    CHECK_EQ_INT(session_check_command(&state, CMD_DEPOSIT), BANK_OK);
    CHECK_EQ_INT(session_check_command(&state, CMD_LOGOUT), BANK_OK);
}

static void test_check_command_admin_allows_admin_commands(void)
{
    reset_state();
    state.session.mode = MODE_ADMIN;
    CHECK_EQ_INT(session_check_command(&state, CMD_CREATE), BANK_OK);
    CHECK_EQ_INT(session_check_command(&state, CMD_DELETE), BANK_OK);
    CHECK_EQ_INT(session_check_command(&state, CMD_DISABLE), BANK_OK);
    CHECK_EQ_INT(session_check_command(&state, CMD_CHANGEPLAN), BANK_OK);
}

static void test_check_command_unknown_in_active_session(void)
{
    reset_state();
    state.session.mode = MODE_ADMIN;
    CHECK_EQ_INT(session_check_command(&state, CMD_UNKNOWN), ERR_INVALID_COMMAND);
}

static void test_login_standard_success(void)
{
    reset_state();
    copy_file(FIXTURE_ACCOUNTS, TMP_ACCOUNTS);

    CHECK_EQ_INT(session_login(&state, MODE_STANDARD, "Ahmet"), BANK_OK);
    CHECK_EQ_INT(state.session.mode, MODE_STANDARD);
    CHECK(strcmp(state.session.owner, "Ahmet") == 0);
    CHECK_EQ_INT(state.session.limits.withdrawn_total, 0);
    CHECK_EQ_INT(state.account_count, 3);
}

static void test_login_standard_name_mismatch(void)
{
    reset_state();
    copy_file(FIXTURE_ACCOUNTS, TMP_ACCOUNTS);

    CHECK_EQ_INT(session_login(&state, MODE_STANDARD, "ahmet"), ERR_LOGIN_FAILED);
    CHECK_EQ_INT(state.session.mode, MODE_NONE);
}

static void test_login_standard_only_disabled_account(void)
{
    reset_state();
    copy_file(FIXTURE_ACCOUNTS, TMP_ACCOUNTS);

    CHECK_EQ_INT(session_login(&state, MODE_STANDARD, "Ayse"), ERR_LOGIN_FAILED);
}

static void test_login_standard_malformed_owner(void)
{
    reset_state();
    copy_file(FIXTURE_ACCOUNTS, TMP_ACCOUNTS);

    CHECK_EQ_INT(session_login(&state, MODE_STANDARD, ""), ERR_INVALID_OWNER_NAME);
    CHECK_EQ_INT(session_login(&state, MODE_STANDARD, "   "), ERR_INVALID_OWNER_NAME);
}

static void test_login_admin_success(void)
{
    reset_state();
    copy_file(FIXTURE_ACCOUNTS, TMP_ACCOUNTS);

    CHECK_EQ_INT(session_login(&state, MODE_ADMIN, ""), BANK_OK);
    CHECK_EQ_INT(state.session.mode, MODE_ADMIN);
    CHECK_EQ_INT(state.account_count, 3);
}

static void test_login_missing_file(void)
{
    reset_state();
    strcpy(state.accounts_path, "tests/tmp/does_not_exist.csv");
    remove(state.accounts_path);

    CHECK_EQ_INT(session_login(&state, MODE_ADMIN, ""), ERR_FILE_MISSING);
}

static void test_second_login_rejected_by_command_stage(void)
{
    reset_state();
    copy_file(FIXTURE_ACCOUNTS, TMP_ACCOUNTS);
    session_login(&state, MODE_ADMIN, "");
    CHECK_EQ_INT(session_check_command(&state, CMD_LOGIN), ERR_ALREADY_LOGGED_IN);
}

static void test_logout_saves_files_and_clears_session(void)
{
    reset_state();
    copy_file(FIXTURE_ACCOUNTS, TMP_ACCOUNTS);
    session_login(&state, MODE_STANDARD, "Ahmet");
    state.session.limits.withdrawn_total = 12345;

    CHECK_EQ_INT(session_logout(&state), BANK_OK);
    CHECK_EQ_INT(state.session.mode, MODE_NONE);
    CHECK_EQ_INT(state.session.limits.withdrawn_total, 0);
    CHECK(remove(TMP_ACCOUNTS) == 0);
    CHECK(remove(TMP_TRANSACTIONS) == 0);
}

static void test_abort_leaves_files_untouched(void)
{
    reset_state();
    copy_file(FIXTURE_ACCOUNTS, TMP_ACCOUNTS);
    copy_file(FIXTURE_ACCOUNTS, "tests/tmp/before_abort.csv");
    session_login(&state, MODE_STANDARD, "Ahmet");

    CHECK_EQ_INT(session_abort(&state), ERR_EOF_ABORT);
    CHECK_EQ_INT(state.session.mode, MODE_NONE);
    CHECK_EQ_INT(state.account_count, 0);
    CHECK(files_equal(TMP_ACCOUNTS, "tests/tmp/before_abort.csv"));
    remove(TMP_ACCOUNTS);
    remove("tests/tmp/before_abort.csv");
}

static void test_resolve_account_admin_match(void)
{
    reset_state();
    state.session.mode = MODE_ADMIN;
    add_account("00001", "Ahmet", STATUS_ACTIVE);

    Account *account = NULL;
    BankError error = session_resolve_account(&state, "00001", "Ahmet", &account);

    CHECK_EQ_INT(error, BANK_OK);
    CHECK(account != NULL);
    CHECK(strcmp(account->id, "00001") == 0);
}

static void test_resolve_account_admin_mismatch(void)
{
    reset_state();
    state.session.mode = MODE_ADMIN;
    add_account("00001", "Ahmet", STATUS_ACTIVE);

    Account *account = NULL;
    BankError error = session_resolve_account(&state, "00001", "Mehmet", &account);

    CHECK_EQ_INT(error, ERR_OWNER_MISMATCH);
}

static void test_resolve_account_not_found(void)
{
    reset_state();
    state.session.mode = MODE_ADMIN;
    add_account("00001", "Ahmet", STATUS_ACTIVE);

    Account *account = NULL;
    BankError error = session_resolve_account(&state, "00099", "Ahmet", &account);

    CHECK_EQ_INT(error, ERR_ACCOUNT_NOT_FOUND);
}

static void test_resolve_account_standard_own(void)
{
    reset_state();
    state.session.mode = MODE_STANDARD;
    strcpy(state.session.owner, "Ahmet");
    add_account("00001", "Ahmet", STATUS_ACTIVE);

    Account *account = NULL;
    BankError error = session_resolve_account(&state, "00001", NULL, &account);

    CHECK_EQ_INT(error, BANK_OK);
    CHECK(account != NULL);
}

static void test_resolve_account_standard_other_owner(void)
{
    reset_state();
    state.session.mode = MODE_STANDARD;
    strcpy(state.session.owner, "Ahmet");
    add_account("00002", "Mehmet", STATUS_ACTIVE);

    Account *account = NULL;
    BankError error = session_resolve_account(&state, "00002", NULL, &account);

    CHECK_EQ_INT(error, ERR_UNAUTHORIZED);
}

static void test_is_admin(void)
{
    Session session;

    session.mode = MODE_ADMIN;
    CHECK(session_is_admin(&session) == true);
    session.mode = MODE_STANDARD;
    CHECK(session_is_admin(&session) == false);
}

int main(void)
{
    ensure_tmp_dir();

    test_parse_command();
    test_parse_role();
    test_check_command_no_session();
    test_check_command_already_logged_in();
    test_check_command_standard_rejects_admin_commands();
    test_check_command_admin_allows_admin_commands();
    test_check_command_unknown_in_active_session();
    test_login_standard_success();
    test_login_standard_name_mismatch();
    test_login_standard_only_disabled_account();
    test_login_standard_malformed_owner();
    test_login_admin_success();
    test_login_missing_file();
    test_second_login_rejected_by_command_stage();
    test_logout_saves_files_and_clears_session();
    test_abort_leaves_files_untouched();
    test_resolve_account_admin_match();
    test_resolve_account_admin_mismatch();
    test_resolve_account_not_found();
    test_resolve_account_standard_own();
    test_resolve_account_standard_other_owner();
    test_is_admin();

    TEST_SUMMARY();
}
