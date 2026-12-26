/* Tests added while reviewing Person 1's modules (deposit.c, file_io.c).
 * docs/review-person1.md explains the findings behind them. */
#include <limits.h>
#include <stdio.h>
#include <string.h>

#ifdef _WIN32
#include <direct.h>
#define MKDIR(path) _mkdir(path)
#else
#include <sys/stat.h>
#define MKDIR(path) mkdir(path, 0755)
#endif

#include "../../include/deposit.h"
#include "../../include/file_io.h"

#define TEMP_ACCOUNTS "tests/tmp/review_accounts.csv"
#define TEMP_HISTORY  "tests/tmp/review_transactions.csv"
#define OLD_HISTORY   "command,account_id,target_id,owner,amount,company\n" \
                      "deposit,00002,,,1.00,\n"

static BankState state;
static BankState before;
static int passed;
static int failed;

static void check(const char *name, bool condition)
{
    if (condition) {
        passed++;
    } else {
        failed++;
        printf("FAIL %s\n", name);
    }
}

static void reset_state(void)
{
    Account *account = &state.accounts[0];

    memset(&state, 0, sizeof state);
    strcpy(account->id, "00001");
    strcpy(account->owner, "Ahmet");
    account->status = STATUS_ACTIVE;
    account->balance = 150000;
    account->plan = PLAN_SP;
    state.account_count = 1;
    state.session.mode = MODE_STANDARD;
    strcpy(state.session.owner, "Ahmet");
}

static bool write_text(const char *path, const char *text)
{
    FILE *file = fopen(path, "wb");

    if (file == NULL) {
        return false;
    }
    fputs(text, file);
    return fclose(file) == 0;
}

static bool file_contains(const char *path, const char *expected)
{
    char text[512];
    size_t length;
    FILE *file = fopen(path, "rb");

    if (file == NULL) {
        return false;
    }
    length = fread(text, 1, sizeof text - 1, file);
    fclose(file);
    text[length] = '\0';
    return strcmp(text, expected) == 0;
}

static bool file_exists(const char *path)
{
    FILE *file = fopen(path, "rb");

    if (file != NULL) {
        fclose(file);
    }
    return file != NULL;
}

/* load_accounts accepts counts up to INT_MAX, so a deposit can meet one. */
static void test_deposit_counter_limit(void)
{
    BankError error;

    reset_state();
    state.accounts[0].transaction_count = INT_MAX - 1;
    error = execute_deposit(&state, "00001", "", "10.00", NULL);
    check("TC-RV-01 deposit up to the largest transaction count",
          error == BANK_OK && state.accounts[0].transaction_count == INT_MAX);

    reset_state();
    state.accounts[0].transaction_count = INT_MAX;
    memcpy(&before, &state, sizeof state);
    error = execute_deposit(&state, "00001", "", "10.00", NULL);
    check("TC-RV-02 deposit beyond the largest transaction count is rejected",
          error == ERR_CAPACITY_EXCEEDED
          && memcmp(&before, &state, sizeof state) == 0);
}

/* A folder cannot be replaced by a file, on Windows or elsewhere. It stands for
 * an accounts.csv that another program keeps open. */
static void test_failed_save_keeps_history(void)
{
    BankError error;

    reset_state();
    strcpy(state.accounts_path, "tests/fixtures");
    strcpy(state.transactions_path, TEMP_HISTORY);
    check("TC-RV-03 setup: old history written",
          write_text(TEMP_HISTORY, OLD_HISTORY)
          && execute_deposit(&state, "00001", "", "10.00", NULL) == BANK_OK);

    error = save_session_files(&state);
    check("TC-RV-04 failed save is reported", error == ERR_FILE_WRITE);
    check("TC-RV-05 failed save keeps the old history",
          file_contains(TEMP_HISTORY, OLD_HISTORY));
    check("TC-RV-06 failed save leaves no temporary files",
          !file_exists("tests/fixtures.tmp") && !file_exists(TEMP_HISTORY ".tmp"));
    remove(TEMP_HISTORY);
}

static bool write_many_accounts(int count)
{
    FILE *file = fopen(TEMP_ACCOUNTS, "wb");

    if (file == NULL) {
        return false;
    }
    fputs("account_id,owner,status,balance,plan,transaction_count\n", file);
    for (int i = 1; i <= count; i++) {
        fprintf(file, "%05d,Ahmet,A,1.00,SP,0\n", i);
    }
    return fclose(file) == 0;
}

static void test_load_capacity(void)
{
    reset_state();
    strcpy(state.accounts_path, TEMP_ACCOUNTS);
    check("TC-RV-07 load exactly 1024 accounts",
          write_many_accounts(1024) && load_accounts(&state) == BANK_OK
          && state.account_count == 1024
          && strcmp(state.accounts[1023].id, "01024") == 0);
    check("TC-RV-08 1025 accounts are rejected and none is kept",
          write_many_accounts(1025)
          && load_accounts(&state) == ERR_CAPACITY_EXCEEDED
          && state.account_count == 0);
    remove(TEMP_ACCOUNTS);
}

int main(void)
{
    MKDIR("tests/tmp");     /* fails harmlessly if it exists */
    test_deposit_counter_limit();
    test_failed_save_keeps_history();
    test_load_capacity();
    printf("%d passed, %d failed\n", passed, failed);
    return failed == 0 ? 0 : 1;
}
