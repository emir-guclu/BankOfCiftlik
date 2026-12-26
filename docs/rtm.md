# Requirements Traceability Matrix (RTM)

Maps every FR/GR/FS requirement to the test cases that exercise it. One row
per requirement; each owner lists their own test case IDs (course brief
Section 5.2). Pass/fail counts are reported separately per Section 5.2:
a failing test still exercises a rule.

| Requirement | Owner | Test cases | Status |
|---|---|---|---|
| FR-01 Login | Person 2 | `test_login_standard_success`, `test_login_standard_name_mismatch`, `test_login_standard_only_disabled_account`, `test_login_standard_malformed_owner`, `test_login_admin_success`, `test_login_missing_file`, `test_second_login_rejected_by_command_stage`, `test_check_command_no_session`, `test_check_command_already_logged_in`, TC-SM-01, TC-SM-05, TC-SM-17 (`test_session.c`, `test_monetary_commands.py`) | All pass |
| FR-02 withdrawal | Person 3 | TC-WD-01 to TC-WD-55 (`test_withdrawal.c`) | All pass |
| FR-03 transfer | Person 3 | TC-TR-01 to TC-TR-60 (`test_transfer.c`) | All pass |
| FR-04 paybill | Person 3 | TC-PB-01 to TC-PB-56 (`test_paybill.c`) | All pass |
| FR-05 deposit | Person 1 | `test_sp_lower_boundary`, `test_sp_upper_boundary`, `test_np_fee`, `test_authorization_and_status`, `test_format_overflow_and_capacity`, `test_error_priority` (`test_deposit.c`); `test_ex08_successful_deposit`, `test_ex08_crlf_input`, `test_ex06d_zero_amount_rejected`, `test_ex06i_balance_overflow_rejected`, `test_admin_deposit_prompts_and_messages`, `test_deposit_locked_new_account`, `test_deposit_auth_priority_and_huge_amount`, `test_deposit_before_login`, `test_eof_during_deposit_discards_changes` (`test_deposit_cli.py`) | All pass |
| FR-06 create | Person 2 | `test_create_success`, `test_create_invalid_account_id`, `test_create_invalid_owner_name`, `test_create_invalid_amount`, `test_create_duplicate_account`, `test_create_deleted_id_reused`, `test_create_deleted_ids_not_matched`, `test_create_balance_overflow`, `test_create_balance_boundary_accepted`, `test_create_capacity_exceeded`, `test_parse_initial_balance` (`test_account_create.c`) | All pass |
| FR-07 delete | Person 2 | `test_delete_active_success`, `test_delete_disabled_success`, `test_delete_not_found`, `test_delete_owner_mismatch`, `test_delete_invalid_account_id`, `test_delete_invalid_owner_name`, `test_delete_new_account_locked`, `test_delete_capacity_exceeded`, `test_delete_then_recreate_rejected` (`test_account_delete.c`) | All pass |
| FR-08 disable | Person 2 | `test_disable_active_success`, `test_disable_already_disabled`, `test_disable_not_found`, `test_disable_owner_mismatch`, `test_disable_new_account_locked`, `test_disable_invalid_account_id`, `test_disable_invalid_owner_name`, `test_disable_then_delete_allowed` (`test_account_disable.c`) | All pass |
| FR-09 changeplan | Person 2 | `test_changeplan_success`, `test_changeplan_already_np`, `test_changeplan_disabled_account`, `test_changeplan_not_found`, `test_changeplan_owner_mismatch`, `test_changeplan_new_account_locked`, `test_changeplan_invalid_account_id`, `test_changeplan_invalid_owner_name`, `test_changeplan_repeat_rejected` (`test_account_changeplan.c`) | All pass |
| FR-10 Logout and EOF | Person 2 | `test_logout_saves_files_and_clears_session`, `test_abort_leaves_files_untouched`, TC-SM-04, TC-SM-06 (`test_session.c`, `test_monetary_commands.py`) | All pass |
| GR-01 Accounts | Person 1 | `test_account_id_valid`, `test_account_id_invalid`, `test_owner_name_valid`, `test_owner_name_invalid_length_and_whitespace`, `test_owner_name_invalid_chars_and_utf8` (`test_validation.c`) | All pass |
| GR-02 Money | Person 1 | `test_parse_amount_command_valid`, `test_parse_amount_zero_rules`, `test_parse_amount_invalid_format`, `test_parse_amount_overflow_and_loops` (`test_validation.c`) | All pass |
| GR-03 Balances | Person 3 | TC-CORE-03 to TC-CORE-19 (`test_transaction_core.c`) | All pass |
| GR-04 Limits | Person 2 | `test_withdrawal_exact_limit_accepted`, `test_withdrawal_one_kurus_over_rejected`, `test_withdrawal_cumulative`, `test_withdrawal_admin_exempt`, `test_transfer_exact_limit_accepted`, `test_transfer_one_kurus_over_rejected`, `test_transfer_admin_exempt`, `test_transfer_add_accumulates`, `test_paybill_per_company_separate`, `test_paybill_cq_and_fi_add_accumulate`, `test_paybill_admin_exempt` (`test_limits.c`) | All pass |
| GR-05 Fees | Person 3 | TC-CORE-01, TC-CORE-02, TC-WD-05, TC-TR-05, TC-PB-08 (`test_transaction_core.c` and command suites) | All pass |
| GR-06 Rejection | All three | EX-07 series in `test_monetary_commands.py` (TC-SM-16); `test_check_command_standard_rejects_admin_commands`; each command's own invalid-input tests above | All pass |
| FS-01 accounts.csv | Person 1 | `test_load_missing_file`, `test_load_corrupt_files`, `test_load_empty_zero_records`, `test_load_one_record`, `test_load_two_records`, `test_load_many_records_with_utf8`, `test_save_sorts_accounts_ascending`, `test_save_and_reload_round_trip` (`test_file_io.c`) | All pass |
| FS-02 Transaction counts | Person 3 | TC-CORE-20 to TC-CORE-26 (`test_transaction_core.c`) | All pass |
| FS-03 transactions.csv | Person 1 | `test_save_empty_transactions_header_only`, `test_save_all_transaction_types_in_order` (`test_file_io.c`) | All pass |

## Coverage

19 of 19 requirements have at least one passing test: **19/19 exercised**.
No requirement is currently untested. No failing test is recorded at the
time of writing; a failing test would still count as "exercised" per
Section 5.2 and would be listed here with its own row noting the failure.

## Notes

- Test case IDs above are at the FR/GR/FS level. Each owner may further
  break their own row into the finer testable rules Section 5.2 asks for
  (equivalence classes, roles, boundaries) in their part of the final
  report; this matrix is the merged, requirement-level view.
- GR-06 is a cross-cutting rule every command implements and tests in its
  own module, per the team's task sharing document.
- System-level test IDs (`TC-SM-*`) are in `tests/system/test_monetary_commands.py`;
  CLI-level deposit tests are in `tests/system/test_deposit_cli.py`.
