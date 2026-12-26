#include <stdio.h>
#include <string.h>

#include "../../include/file_io.h"
#include "test_framework.h"

static BankState state;
static BankState reloaded;

static void init_state_path(const char *path)
{
    memset(&state, 0, sizeof(state));
    strncpy(state.accounts_path, path, BANK_PATH_MAX - 1);
    state.accounts_path[BANK_PATH_MAX - 1] = '\0';
}

static void init_save_paths(const char *accounts_path, const char *transactions_path)
{
    memset(&state, 0, sizeof(state));
    strncpy(state.accounts_path, accounts_path, BANK_PATH_MAX - 1);
    state.accounts_path[BANK_PATH_MAX - 1] = '\0';
    strncpy(state.transactions_path, transactions_path, BANK_PATH_MAX - 1);
    state.transactions_path[BANK_PATH_MAX - 1] = '\0';
}

static bool read_file_bytes(const char *path, unsigned char *buf, size_t max_len, size_t *out_len)
{
    FILE *file = fopen(path, "rb");
    size_t n;

    if (file == NULL) {
        return false;
    }
    n = fread(buf, 1, max_len, file);
    if (ferror(file)) {
        fclose(file);
        return false;
    }
    if (fgetc(file) != EOF) {
        fclose(file);
        return false;
    }
    fclose(file);
    *out_len = n;
    return true;
}

static void check_corrupt_file(const char *path)
{
    unsigned char before[1024];
    unsigned char after[1024];
    size_t before_len = 0;
    size_t after_len = 0;
    BankError err;

    CHECK(read_file_bytes(path, before, sizeof(before), &before_len));

    init_state_path(path);
    state.account_count = 3;
    err = load_accounts(&state);

    CHECK_EQ_INT(err, ERR_FILE_CORRUPT);
    CHECK_EQ_INT(state.account_count, 0);

    CHECK(read_file_bytes(path, after, sizeof(after), &after_len));
    CHECK_EQ_INT(after_len, before_len);
    if (after_len == before_len) {
        CHECK(memcmp(before, after, before_len) == 0);
    }
}

static void test_load_missing_file(void)
{
    const char *path = "tests/fixtures/does_not_exist.csv";
    FILE *check;
    BankError err;

    check = fopen(path, "rb");
    CHECK(check == NULL);

    init_state_path(path);
    state.account_count = 2;
    err = load_accounts(&state);

    CHECK_EQ_INT(err, ERR_FILE_MISSING);
    CHECK_EQ_INT(state.account_count, 0);

    check = fopen(path, "rb");
    CHECK(check == NULL);
}

static void test_load_corrupt_files(void)
{
    const char *paths[] = {
        "tests/fixtures/accounts_bad_header.csv",
        "tests/fixtures/accounts_missing_col.csv",
        "tests/fixtures/accounts_extra_col.csv",
        "tests/fixtures/accounts_bad_id.csv",
        "tests/fixtures/accounts_bad_utf8.csv",
        "tests/fixtures/accounts_bad_status.csv",
        "tests/fixtures/accounts_bad_plan.csv",
        "tests/fixtures/accounts_bad_balance.csv",
        "tests/fixtures/accounts_duplicate_id.csv"
    };
    size_t count = sizeof(paths) / sizeof(paths[0]);

    for (size_t i = 0; i < count; i++) {
        check_corrupt_file(paths[i]);
    }
}

static void test_load_empty_zero_records(void)
{
    BankError err;

    init_state_path("tests/fixtures/accounts_empty.csv");
    err = load_accounts(&state);

    CHECK_EQ_INT(err, BANK_OK);
    CHECK_EQ_INT(state.account_count, 0);
}

static void test_load_one_record(void)
{
    BankError err;

    init_state_path("tests/fixtures/accounts_one.csv");
    err = load_accounts(&state);

    CHECK_EQ_INT(err, BANK_OK);
    CHECK_EQ_INT(state.account_count, 1);
    CHECK(strcmp(state.accounts[0].id, "00001") == 0);
    CHECK(strcmp(state.accounts[0].owner, "Ahmet") == 0);
    CHECK_EQ_INT(state.accounts[0].status, STATUS_ACTIVE);
    CHECK_EQ_INT(state.accounts[0].balance, 150000);
    CHECK_EQ_INT(state.accounts[0].plan, PLAN_SP);
    CHECK_EQ_INT(state.accounts[0].transaction_count, 0);
}

static void test_load_two_records(void)
{
    BankError err;

    init_state_path("tests/fixtures/accounts_two.csv");
    err = load_accounts(&state);

    CHECK_EQ_INT(err, BANK_OK);
    CHECK_EQ_INT(state.account_count, 2);

    CHECK(strcmp(state.accounts[0].id, "00001") == 0);
    CHECK(strcmp(state.accounts[0].owner, "Ahmet") == 0);
    CHECK_EQ_INT(state.accounts[0].balance, 150000);
    CHECK_EQ_INT(state.accounts[0].plan, PLAN_SP);
    CHECK_EQ_INT(state.accounts[0].transaction_count, 0);

    CHECK(strcmp(state.accounts[1].id, "00002") == 0);
    CHECK(strcmp(state.accounts[1].owner, "Mehmet") == 0);
    CHECK_EQ_INT(state.accounts[1].status, STATUS_ACTIVE);
    CHECK_EQ_INT(state.accounts[1].balance, 30050);
    CHECK_EQ_INT(state.accounts[1].plan, PLAN_NP);
    CHECK_EQ_INT(state.accounts[1].transaction_count, 2);
}

static void test_load_many_records_with_utf8(void)
{
    BankError err;
    const char *utf8_name = "\xC3\x87" "a" "\xC4\x9F" "la " "\xC3\x96" "zt" "\xC3\xBC" "rk";

    init_state_path("tests/fixtures/accounts_many.csv");
    err = load_accounts(&state);

    CHECK_EQ_INT(err, BANK_OK);
    CHECK_EQ_INT(state.account_count, 6);

    CHECK(strcmp(state.accounts[0].id, "00001") == 0);
    CHECK_EQ_INT(state.accounts[0].balance, 0);

    CHECK(strcmp(state.accounts[2].id, "00003") == 0);
    CHECK_EQ_INT(state.accounts[2].status, STATUS_DISABLED);
    CHECK_EQ_INT(state.accounts[2].transaction_count, 3);

    CHECK(strcmp(state.accounts[3].id, "00010") == 0);
    CHECK(strcmp(state.accounts[3].owner, utf8_name) == 0);
    CHECK_EQ_INT(state.accounts[3].status, STATUS_ACTIVE);
    CHECK_EQ_INT(state.accounts[3].balance, 9999999);
    CHECK_EQ_INT(state.accounts[3].plan, PLAN_NP);
    CHECK_EQ_INT(state.accounts[3].transaction_count, 5);

    CHECK(strcmp(state.accounts[4].id, "00025") == 0);
    CHECK(strcmp(state.accounts[4].owner, "Deniz Kaya") == 0);
    CHECK_EQ_INT(state.accounts[4].balance, 123456);

    CHECK(strcmp(state.accounts[5].id, "00999") == 0);
    CHECK_EQ_INT(state.accounts[5].status, STATUS_DISABLED);
    CHECK_EQ_INT(state.accounts[5].balance, 1005);
    CHECK_EQ_INT(state.accounts[5].plan, PLAN_NP);
    CHECK_EQ_INT(state.accounts[5].transaction_count, 12);
}

static bool read_text_file(const char *path, char *buf, size_t max_len)
{
    size_t len = 0;

    if (max_len == 0) {
        return false;
    }
    if (!read_file_bytes(path, (unsigned char *)buf, max_len - 1, &len)) {
        return false;
    }
    buf[len] = '\0';
    return true;
}

static void set_account(Account *account, const char *id, const char *owner,
                        AccountStatus status, Kurus balance, AccountPlan plan,
                        int tx_count)
{
    memset(account, 0, sizeof(*account));
    strcpy(account->id, id);
    strcpy(account->owner, owner);
    account->status = status;
    account->balance = balance;
    account->plan = plan;
    account->transaction_count = tx_count;
}

static void set_transaction(Transaction *tx, CommandType command,
                            const char *account_id, const char *target_id,
                            const char *owner, bool has_amount, Kurus amount,
                            CompanyCode company)
{
    memset(tx, 0, sizeof(*tx));
    tx->command = command;
    strcpy(tx->account_id, account_id);
    strcpy(tx->target_id, target_id);
    strcpy(tx->owner, owner);
    tx->has_amount = has_amount;
    tx->amount = amount;
    tx->company = company;
}

static void test_save_sorts_accounts_ascending(void)
{
    const char *acc_path = "tests/fixtures/_tmp_sorted_accounts.csv";
    const char *tx_path = "tests/fixtures/_tmp_sorted_transactions.csv";
    const char *utf8_name = "\xC3\x87" "a" "\xC4\x9F" "la " "\xC3\x96" "zt" "\xC3\xBC" "rk";
    const char *expected =
        "account_id,owner,status,balance,plan,transaction_count\n"
        "00002,Mehmet,A,300.50,NP,2\n"
        "00010,\xC3\x87" "a" "\xC4\x9F" "la " "\xC3\x96" "zt" "\xC3\xBC" "rk,A,99999.99,NP,5\n"
        "00050,Ahmet,A,0.00,SP,0\n"
        "00999,Deniz Kaya,D,10.05,NP,12\n";
    char content[1024];
    BankError err;

    remove(acc_path);
    remove(tx_path);
    init_save_paths(acc_path, tx_path);

    set_account(&state.accounts[0], "00050", "Ahmet", STATUS_ACTIVE, 0, PLAN_SP, 0);
    set_account(&state.accounts[1], "00002", "Mehmet", STATUS_ACTIVE, 30050, PLAN_NP, 2);
    set_account(&state.accounts[2], "00999", "Deniz Kaya", STATUS_DISABLED, 1005, PLAN_NP, 12);
    set_account(&state.accounts[3], "00010", utf8_name, STATUS_ACTIVE, 9999999, PLAN_NP, 5);
    state.account_count = 4;

    err = save_session_files(&state);
    CHECK_EQ_INT(err, BANK_OK);

    CHECK(read_text_file(acc_path, content, sizeof(content)));
    CHECK(strcmp(content, expected) == 0);

    remove(acc_path);
    remove(tx_path);
}

static void test_save_empty_transactions_header_only(void)
{
    const char *acc_path = "tests/fixtures/_tmp_empty_tx_accounts.csv";
    const char *tx_path = "tests/fixtures/_tmp_empty_tx_transactions.csv";
    const char *expected = "command,account_id,target_id,owner,amount,company\n";
    char content[256];
    BankError err;

    remove(acc_path);
    remove(tx_path);
    init_save_paths(acc_path, tx_path);

    set_account(&state.accounts[0], "00001", "Ahmet", STATUS_ACTIVE, 150000, PLAN_SP, 0);
    state.account_count = 1;
    state.transaction_count = 0;

    err = save_session_files(&state);
    CHECK_EQ_INT(err, BANK_OK);

    CHECK(read_text_file(tx_path, content, sizeof(content)));
    CHECK(strcmp(content, expected) == 0);

    remove(acc_path);
    remove(tx_path);
}

static void test_save_all_transaction_types_in_order(void)
{
    const char *acc_path = "tests/fixtures/_tmp_all_tx_accounts.csv";
    const char *tx_path = "tests/fixtures/_tmp_all_tx_transactions.csv";
    const char *expected =
        "command,account_id,target_id,owner,amount,company\n"
        "withdrawal,00001,,,100.50,\n"
        "deposit,00001,,,25.00,\n"
        "transfer,00001,00002,,50.00,\n"
        "paybill,00002,,,120.75,EC\n"
        "create,00003,,Zeynep,0.00,\n"
        "delete,00003,,,,\n"
        "disable,00002,,,,\n"
        "changeplan,00001,,,,\n";
    char content[1024];
    BankError err;

    remove(acc_path);
    remove(tx_path);
    init_save_paths(acc_path, tx_path);

    set_account(&state.accounts[0], "00001", "Ahmet", STATUS_ACTIVE, 150000, PLAN_SP, 0);
    state.account_count = 1;

    set_transaction(&state.transactions[0], CMD_WITHDRAWAL, "00001", "", "", true, 10050, COMPANY_NONE);
    set_transaction(&state.transactions[1], CMD_DEPOSIT, "00001", "", "", true, 2500, COMPANY_NONE);
    set_transaction(&state.transactions[2], CMD_TRANSFER, "00001", "00002", "", true, 5000, COMPANY_NONE);
    set_transaction(&state.transactions[3], CMD_PAYBILL, "00002", "", "", true, 12075, COMPANY_EC);
    set_transaction(&state.transactions[4], CMD_CREATE, "00003", "", "Zeynep", true, 0, COMPANY_NONE);
    set_transaction(&state.transactions[5], CMD_DELETE, "00003", "", "", false, 0, COMPANY_NONE);
    set_transaction(&state.transactions[6], CMD_DISABLE, "00002", "", "", false, 0, COMPANY_NONE);
    set_transaction(&state.transactions[7], CMD_CHANGEPLAN, "00001", "", "", false, 0, COMPANY_NONE);
    state.transaction_count = 8;

    err = save_session_files(&state);
    CHECK_EQ_INT(err, BANK_OK);

    CHECK(read_text_file(tx_path, content, sizeof(content)));
    CHECK(strcmp(content, expected) == 0);

    remove(acc_path);
    remove(tx_path);
}

static void test_save_and_reload_round_trip(void)
{
    const char *acc_path = "tests/fixtures/_tmp_rt_accounts.csv";
    const char *tx_path = "tests/fixtures/_tmp_rt_transactions.csv";
    const char *utf8_name = "\xC3\x87" "a" "\xC4\x9F" "la " "\xC3\x96" "zt" "\xC3\xBC" "rk";
    BankError err;

    remove(acc_path);
    remove(tx_path);
    init_save_paths(acc_path, tx_path);

    set_account(&state.accounts[0], "00099", "Zeynep Kaya", STATUS_DISABLED, 9999999, PLAN_NP, 7);
    set_account(&state.accounts[1], "00001", "Ahmet", STATUS_ACTIVE, 0, PLAN_SP, 0);
    set_account(&state.accounts[2], "00012", utf8_name, STATUS_ACTIVE, 123456, PLAN_NP, 4);
    state.account_count = 3;

    err = save_session_files(&state);
    CHECK_EQ_INT(err, BANK_OK);

    memset(&reloaded, 0, sizeof(reloaded));
    strncpy(reloaded.accounts_path, acc_path, BANK_PATH_MAX - 1);
    reloaded.accounts_path[BANK_PATH_MAX - 1] = '\0';

    err = load_accounts(&reloaded);
    CHECK_EQ_INT(err, BANK_OK);
    CHECK_EQ_INT(reloaded.account_count, 3);

    CHECK(strcmp(reloaded.accounts[0].id, "00001") == 0);
    CHECK(strcmp(reloaded.accounts[0].owner, "Ahmet") == 0);
    CHECK_EQ_INT(reloaded.accounts[0].status, STATUS_ACTIVE);
    CHECK_EQ_INT(reloaded.accounts[0].balance, 0);
    CHECK_EQ_INT(reloaded.accounts[0].plan, PLAN_SP);
    CHECK_EQ_INT(reloaded.accounts[0].transaction_count, 0);

    CHECK(strcmp(reloaded.accounts[1].id, "00012") == 0);
    CHECK(strcmp(reloaded.accounts[1].owner, utf8_name) == 0);
    CHECK_EQ_INT(reloaded.accounts[1].status, STATUS_ACTIVE);
    CHECK_EQ_INT(reloaded.accounts[1].balance, 123456);
    CHECK_EQ_INT(reloaded.accounts[1].plan, PLAN_NP);
    CHECK_EQ_INT(reloaded.accounts[1].transaction_count, 4);

    CHECK(strcmp(reloaded.accounts[2].id, "00099") == 0);
    CHECK(strcmp(reloaded.accounts[2].owner, "Zeynep Kaya") == 0);
    CHECK_EQ_INT(reloaded.accounts[2].status, STATUS_DISABLED);
    CHECK_EQ_INT(reloaded.accounts[2].balance, 9999999);
    CHECK_EQ_INT(reloaded.accounts[2].plan, PLAN_NP);
    CHECK_EQ_INT(reloaded.accounts[2].transaction_count, 7);

    remove(acc_path);
    remove(tx_path);
}

int main(void)
{
    test_load_missing_file();
    test_load_corrupt_files();
    test_load_empty_zero_records();
    test_load_one_record();
    test_load_two_records();
    test_load_many_records_with_utf8();
    test_save_sorts_accounts_ascending();
    test_save_empty_transactions_header_only();
    test_save_all_transaction_types_in_order();
    test_save_and_reload_round_trip();

    TEST_SUMMARY();
}
