#include <stdio.h>
#include <string.h>

#include "../../include/file_io.h"
#include "test_framework.h"

static BankState state;

static void init_state_path(const char *path)
{
    memset(&state, 0, sizeof(state));
    strncpy(state.accounts_path, path, BANK_PATH_MAX - 1);
    state.accounts_path[BANK_PATH_MAX - 1] = '\0';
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

int main(void)
{
    test_load_missing_file();
    test_load_corrupt_files();
    test_load_empty_zero_records();
    test_load_one_record();
    test_load_two_records();
    test_load_many_records_with_utf8();

    TEST_SUMMARY();
}
