#include <string.h>

#include "../../include/validation.h"
#include "test_framework.h"

static void test_account_id_valid(void)
{
    CHECK(is_valid_account_id("00001"));
    CHECK(is_valid_account_id("00042"));
    CHECK(is_valid_account_id("99999"));
}

static void test_account_id_invalid(void)
{
    CHECK(!is_valid_account_id("00000"));
    CHECK(!is_valid_account_id("0001"));
    CHECK(!is_valid_account_id("000001"));
    CHECK(!is_valid_account_id("12X45"));
    CHECK(!is_valid_account_id("000009"));
    CHECK(!is_valid_account_id(" 00001"));
    CHECK(!is_valid_account_id("00001 "));
    CHECK(!is_valid_account_id(""));
}

static void test_owner_name_valid(void)
{
    CHECK(is_valid_owner_name("A"));
    CHECK(is_valid_owner_name("ABCDEFGHIJKLMNOPQRST"));
    CHECK(is_valid_owner_name("Zeynep Kaya"));
    CHECK(is_valid_owner_name("\xC3\x87\xC4\x9E" "I" "\xC4\xB0\xC3\x96\xC5\x9E\xC3\x9C\xC3\xA7\xC4\x9F\xC4\xB1" "i" "\xC3\xB6\xC5\x9F\xC3\xBC" "ABCDEF"));
}

static void test_owner_name_invalid_length_and_whitespace(void)
{
    CHECK(!is_valid_owner_name(""));
    CHECK(!is_valid_owner_name("ABCDEFGHIJKLMNOPQRSTU"));
    CHECK(!is_valid_owner_name("   "));
    CHECK(!is_valid_owner_name("\t\t"));
    CHECK(!is_valid_owner_name(" \t "));
}

static void test_owner_name_invalid_chars_and_utf8(void)
{
    CHECK(!is_valid_owner_name("Kaya,Zeynep"));
    CHECK(!is_valid_owner_name("Ali \"Can\""));
    CHECK(!is_valid_owner_name("Ali\nCan"));
    CHECK(!is_valid_owner_name("Ali\rCan"));
    CHECK(!is_valid_owner_name("\xFF"));
    CHECK(!is_valid_owner_name("\xC3"));
    CHECK(!is_valid_owner_name("\xC0\xAF"));
    CHECK(!is_valid_owner_name("\xE2\x28\xA1"));
}

static void test_company_code_valid(void)
{
    CompanyCode code = COMPANY_NONE;

    CHECK(parse_company_code("EC", &code));
    CHECK_EQ_INT(code, COMPANY_EC);

    code = COMPANY_NONE;
    CHECK(parse_company_code("CQ", &code));
    CHECK_EQ_INT(code, COMPANY_CQ);

    code = COMPANY_NONE;
    CHECK(parse_company_code("FI", &code));
    CHECK_EQ_INT(code, COMPANY_FI);
}

static void test_company_code_invalid(void)
{
    CompanyCode code = COMPANY_NONE;

    CHECK(!parse_company_code("XX", &code));
    CHECK(!parse_company_code("ec", &code));
    CHECK(!parse_company_code("Ec", &code));
    CHECK(!parse_company_code("ECC", &code));
    CHECK(!parse_company_code("EC ", &code));
    CHECK(!parse_company_code("", &code));
}

int main(void)
{
    test_account_id_valid();
    test_account_id_invalid();
    test_owner_name_valid();
    test_owner_name_invalid_length_and_whitespace();
    test_owner_name_invalid_chars_and_utf8();
    test_company_code_valid();
    test_company_code_invalid();

    TEST_SUMMARY();
}
