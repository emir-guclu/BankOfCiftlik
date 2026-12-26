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

static void test_parse_amount_command_valid(void)
{
    Kurus value = -1;
    bool overflow = true;

    CHECK(parse_amount("0.01", false, &value, &overflow));
    CHECK_EQ_INT(value, 1);
    CHECK(!overflow);

    CHECK(parse_amount("10", false, &value, &overflow));
    CHECK_EQ_INT(value, 1000);
    CHECK(!overflow);

    CHECK(parse_amount("10.5", false, &value, &overflow));
    CHECK_EQ_INT(value, 1050);
    CHECK(!overflow);

    CHECK(parse_amount("10.50", false, &value, &overflow));
    CHECK_EQ_INT(value, 1050);
    CHECK(!overflow);

    CHECK(parse_amount("0010.50", false, &value, &overflow));
    CHECK_EQ_INT(value, 1050);
    CHECK(!overflow);
}

static void test_parse_amount_zero_rules(void)
{
    Kurus value = -1;
    bool overflow = true;

    CHECK(!parse_amount("0", false, &value, &overflow));
    CHECK(!parse_amount("0.0", false, &value, &overflow));
    CHECK(!parse_amount("0.00", false, &value, &overflow));

    CHECK(parse_amount("0", true, &value, &overflow));
    CHECK_EQ_INT(value, 0);
    CHECK(!overflow);

    CHECK(parse_amount("0.0", true, &value, &overflow));
    CHECK_EQ_INT(value, 0);
    CHECK(!overflow);

    CHECK(parse_amount("0.00", true, &value, &overflow));
    CHECK_EQ_INT(value, 0);
    CHECK(!overflow);

    CHECK(parse_amount("100000.00", true, &value, &overflow));
    CHECK_EQ_INT(value, 10000000);
    CHECK(!overflow);
}

static void test_parse_amount_invalid_format(void)
{
    const char *bad[] = {
        "10.555",
        "10.",
        ".50",
        "-5",
        "+5",
        "abc",
        "1e3",
        "10,50",
        " 10",
        "10 ",
        ""
    };
    size_t count = sizeof(bad) / sizeof(bad[0]);

    for (size_t i = 0; i < count; i++) {
        Kurus value = -1;
        bool overflow = true;

        CHECK(!parse_amount(bad[i], false, &value, &overflow));
        CHECK(!parse_amount(bad[i], true, &value, &overflow));
    }
}

static void test_parse_amount_overflow_and_loops(void)
{
    Kurus value = -1;
    bool overflow = false;

    CHECK(parse_amount("99999999999999999999.99", false, &value, &overflow));
    CHECK(overflow);

    overflow = false;
    CHECK(parse_amount("99999999999999999999.99", true, &value, &overflow));
    CHECK(overflow);

    CHECK(parse_amount("5", false, &value, &overflow));
    CHECK_EQ_INT(value, 500);
    CHECK(!overflow);

    CHECK(parse_amount("12", false, &value, &overflow));
    CHECK_EQ_INT(value, 1200);
    CHECK(!overflow);

    CHECK(parse_amount("123456.78", false, &value, &overflow));
    CHECK_EQ_INT(value, 12345678);
    CHECK(!overflow);
}

static void test_parse_amount_cfg_extra_paths(void)
{
    Kurus value = -1;
    bool overflow = false;

    CHECK(parse_amount("10", false, &value, NULL));
    CHECK_EQ_INT(value, 1000);

    overflow = false;
    CHECK(parse_amount("9999999999999999999", false, &value, &overflow));
    CHECK(overflow);

    overflow = false;
    CHECK(parse_amount("92233720368547758.08", false, &value, &overflow));
    CHECK(overflow);

    overflow = true;
    CHECK(parse_amount("10", false, NULL, &overflow));
    CHECK(!overflow);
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
    test_parse_amount_command_valid();
    test_parse_amount_zero_rules();
    test_parse_amount_invalid_format();
    test_parse_amount_overflow_and_loops();
    test_parse_amount_cfg_extra_paths();

    TEST_SUMMARY();
}
