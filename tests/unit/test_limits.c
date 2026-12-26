#include <string.h>

#include "../../include/session.h"
#include "test_framework.h"

static Session new_session(SessionMode mode)
{
    Session session;

    memset(&session, 0, sizeof session);
    session.mode = mode;
    return session;
}

static void test_withdrawal_exact_limit_accepted(void)
{
    Session session = new_session(MODE_STANDARD);

    CHECK_EQ_INT(session_check_withdrawal_limit(&session, 75000), BANK_OK);
}

static void test_withdrawal_one_kurus_over_rejected(void)
{
    Session session = new_session(MODE_STANDARD);

    CHECK_EQ_INT(session_check_withdrawal_limit(&session, 75001), ERR_WITHDRAWAL_LIMIT);
}

static void test_withdrawal_cumulative(void)
{
    Session session = new_session(MODE_STANDARD);

    CHECK_EQ_INT(session_check_withdrawal_limit(&session, 20000), BANK_OK);
    session_add_withdrawal(&session, 20000);
    CHECK_EQ_INT(session_check_withdrawal_limit(&session, 55001), ERR_WITHDRAWAL_LIMIT);
    CHECK_EQ_INT(session_check_withdrawal_limit(&session, 55000), BANK_OK);
}

static void test_withdrawal_admin_exempt(void)
{
    Session session = new_session(MODE_ADMIN);

    CHECK_EQ_INT(session_check_withdrawal_limit(&session, 5000000), BANK_OK);
}

static void test_transfer_exact_limit_accepted(void)
{
    Session session = new_session(MODE_STANDARD);

    CHECK_EQ_INT(session_check_transfer_limit(&session, 100000), BANK_OK);
}

static void test_transfer_one_kurus_over_rejected(void)
{
    Session session = new_session(MODE_STANDARD);

    CHECK_EQ_INT(session_check_transfer_limit(&session, 100001), ERR_TRANSFER_LIMIT);
}

static void test_transfer_admin_exempt(void)
{
    Session session = new_session(MODE_ADMIN);

    CHECK_EQ_INT(session_check_transfer_limit(&session, 5000000), BANK_OK);
}

static void test_transfer_add_accumulates(void)
{
    Session session = new_session(MODE_STANDARD);

    session_add_transfer(&session, 60000);
    CHECK_EQ_INT(session_check_transfer_limit(&session, 40000), BANK_OK);
    CHECK_EQ_INT(session_check_transfer_limit(&session, 40001), ERR_TRANSFER_LIMIT);
}

static void test_paybill_per_company_separate(void)
{
    Session session = new_session(MODE_STANDARD);

    CHECK_EQ_INT(session_check_paybill_limit(&session, 200000, COMPANY_EC), BANK_OK);
    session_add_paybill(&session, 200000, COMPANY_EC);

    CHECK_EQ_INT(session_check_paybill_limit(&session, 1, COMPANY_EC), ERR_PAYBILL_LIMIT);
    CHECK_EQ_INT(session_check_paybill_limit(&session, 200000, COMPANY_CQ), BANK_OK);
    CHECK_EQ_INT(session_check_paybill_limit(&session, 200000, COMPANY_FI), BANK_OK);
}

static void test_paybill_cq_and_fi_add_accumulate(void)
{
    Session session = new_session(MODE_STANDARD);

    session_add_paybill(&session, 200000, COMPANY_CQ);
    CHECK_EQ_INT(session_check_paybill_limit(&session, 1, COMPANY_CQ), ERR_PAYBILL_LIMIT);

    session_add_paybill(&session, 200000, COMPANY_FI);
    CHECK_EQ_INT(session_check_paybill_limit(&session, 1, COMPANY_FI), ERR_PAYBILL_LIMIT);
}

static void test_paybill_admin_exempt(void)
{
    Session session = new_session(MODE_ADMIN);

    CHECK_EQ_INT(session_check_paybill_limit(&session, 5000000, COMPANY_EC), BANK_OK);
}

int main(void)
{
    test_withdrawal_exact_limit_accepted();
    test_withdrawal_one_kurus_over_rejected();
    test_withdrawal_cumulative();
    test_withdrawal_admin_exempt();
    test_transfer_exact_limit_accepted();
    test_transfer_one_kurus_over_rejected();
    test_transfer_admin_exempt();
    test_transfer_add_accumulates();
    test_paybill_per_company_separate();
    test_paybill_cq_and_fi_add_accumulate();
    test_paybill_admin_exempt();

    TEST_SUMMARY();
}
