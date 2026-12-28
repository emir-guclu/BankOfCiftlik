# Test cases and results

All 374 automated test cases with the fields of specification section 8.1.
331 are run by the C programs in `tests/unit/` and 43 by the Python programs in
`tests/system/`.

| Result | Test cases |
|---|---|
| Executed | 374 |
| Passed | 374 |
| Failed | 0 |

The results come from one run of `make test` on commit `c2ce129` with gcc 13.3.0 on
Ubuntu 24.04. The complete log is [evidence/make-test-log.txt](evidence/make-test-log.txt).
The random scenarios are reported in [fuzz-report.md](fuzz-report.md) and are not
counted here.

## How to read the tables

- **ID.** TC-WD, TC-TR, TC-PB, TC-CORE, TC-RV and TC-SM are printed or named by the tests
  themselves. The other tests have no ID in the code. For them, this document assigns an
  ID and names the test function, so the function is the name to search for in the code
  and the log.
- **Actual result.** Every test compares the actual value with the expected value in the
  same row and fails if they differ. "As expected" therefore means that the actual values
  equal the values in the Expected column.
- **Technique.** EP is equivalence partitioning, BVA is boundary value analysis. Gray box
  means that knowledge of the code was used to choose the test, for example the size of a
  fixed array.
- **Money** is in TL. Session "Ahmet" is a standard session of Ahmet, "Admin" is an
  administrator session. "After TC-..." means that the test continues in the state left
  by that test. All other tests start from a fresh state.

Standard starting accounts of TC-WD, TC-TR and TC-PB, called F1:

| Account | Owner | Status | Balance | Plan | Count |
|---|---|---|---|---|---|
| 00001 | Ahmet | A | 1500.00 | SP | 0 |
| 00002 | Mehmet | A | 300.00 | NP | 0 |
| 00003 | Ayse | D | 50.00 | SP | 0 |
| 00004 | Ahmet | A | 1000.00 | NP | 0 |
| 00005 | Ahmet | D | 1000.00 | SP | 0 |

TC-CORE uses F2: accounts 00001, 00002 and 00003 of F1, all with owner Ahmet and plan SP.
System tests start from the accounts file of specification section 4.1, which contains
the first three accounts of F1, unless another balance is given.

## Summary

| Group | File | Component | Level | Passed / executed |
|---|---|---|---|---|
| TC-VL | `test_validation.c` | validation.c | unit | 12/12 |
| TC-AC | `test_account.c` | find_account in account.c | unit | 3/3 |
| TC-CR | `test_account_create.c` | account_create in account.c | unit | 12/12 |
| TC-DL | `test_account_delete.c` | account_delete in account.c | unit | 10/10 |
| TC-DS | `test_account_disable.c` | account_disable in account.c | unit | 9/9 |
| TC-CP | `test_account_changeplan.c` | account_change_plan in account.c | unit | 10/10 |
| TC-LM | `test_limits.c` | limit functions in session.c | unit | 11/11 |
| TC-SS | `test_session.c` | session.c with file_io.c and account.c | unit, integration | 22/22 |
| TC-SR | `test_session_review.c` | session.c, review of Person 2's module | unit, integration | 7/7 |
| TC-DP | `test_deposit.c` | execute_deposit in deposit.c | unit | 6/6 |
| TC-CORE | `test_transaction_core.c` | shared functions of transactions.c | unit | 40/40 |
| TC-WD | `test_withdrawal.c` | transaction_withdraw in transactions.c | unit | 55/55 |
| TC-TR | `test_transfer.c` | transaction_transfer in transactions.c | unit | 60/60 |
| TC-PB | `test_paybill.c` | transaction_paybill in transactions.c | unit | 56/56 |
| TC-FI | `test_file_io.c` | file_io.c with CSV files | integration | 10/10 |
| TC-RV | `test_review_person1.c` | deposit.c and file_io.c, review of Person 1's modules | unit, integration | 8/8 |
| TC-SM | `test_monetary_commands.py` | whole program, monetary commands | system, acceptance | 18/18 |
| TC-DC | `test_deposit_cli.py` | whole program, deposit | system | 13/13 |
| TC-MN | `test_menu_navigation.py` | whole program, menu | system | 12/12 |
| **Total** | | | | **374/374** |

## TC-VL: validation.c

File `tests/unit/test_validation.c`, level: unit.

| ID | Test function | Requirement | Technique | Objective | Preconditions | Inputs | Expected | Actual | Result |
|---|---|---|---|---|---|---|---|---|---|
| TC-VL-01 | `test_account_id_valid` | GR-01 | BVA | Smallest, typical, largest number | None | 00001, 00042, 99999 | Accepted | As expected | Pass |
| TC-VL-02 | `test_account_id_invalid` | GR-01 | EP, BVA | Zero, wrong length, letter, spaces | None | 00000, 0001, 000001, 12X45, 000009, " 00001", "00001 ", "" | Rejected | As expected | Pass |
| TC-VL-03 | `test_owner_name_valid` | GR-01 | BVA | 1 and 20 characters, inner space, Turkish letters | None | A; A to T; Zeynep Kaya; 20 characters with 12 two-byte letters | Accepted | As expected | Pass |
| TC-VL-04 | `test_owner_name_invalid_length_and_whitespace` | GR-01 | BVA | 0 and 21 characters, only blanks | None | ""; A to U; three spaces; two tabs; space, tab, space | Rejected | As expected | Pass |
| TC-VL-05 | `test_owner_name_invalid_chars_and_utf8` | GR-01 | EP, robustness | Forbidden characters and broken UTF-8 | None | Comma, double quote, LF, CR; bytes FF, C3, C0 AF, E2 28 A1 | Rejected | As expected | Pass |
| TC-VL-06 | `test_company_code_valid` | FR-04 | EP, all values | All three codes | None | EC, CQ, FI | Accepted with the matching value | As expected | Pass |
| TC-VL-07 | `test_company_code_invalid` | FR-04 | EP | Unknown code, case, length, space | None | XX, ec, Ec, ECC, "EC ", "" | Rejected | As expected | Pass |
| TC-VL-08 | `test_parse_amount_command_valid` | GR-02 | EP, BVA | 0, 1 and 2 fractional digits, leading zeros | None | 0.01, 10, 10.5, 10.50, 0010.50 | 1, 1000, 1050, 1050, 1050 kurus | As expected | Pass |
| TC-VL-09 | `test_parse_amount_zero_rules` | GR-02 | BVA | Zero for a command and for an initial balance | None | 0, 0.0, 0.00 without and with allow_zero; 100000.00 | Rejected without, 0 with allow_zero; 10000000 kurus | As expected | Pass |
| TC-VL-10 | `test_parse_amount_invalid_format` | GR-02 | EP | Malformed amounts | None | 10.555, 10., .50, -5, +5, abc, 1e3, "10,50", " 10", "10 ", "" | Rejected, with and without allow_zero | As expected | Pass |
| TC-VL-11 | `test_parse_amount_overflow_and_loops` | GR-02 | Loop, robustness | 1, 2, 6 and 20 digits | None | 5, 12, 123456.78, 99999999999999999999.99 | 500, 1200, 12345678 kurus; overflow reported | As expected | Pass |
| TC-VL-12 | `test_parse_amount_cfg_extra_paths` | GR-02 | Path | Paths P2, P6, P12, P17 | None | 10 without an overflow pointer; 9999999999999999999; 92233720368547758.08; 10 without a result pointer | 1000 kurus; overflow; overflow; accepted | As expected | Pass |

## TC-AC: find_account in account.c

File `tests/unit/test_account.c`, level: unit.

| ID | Test function | Requirement | Technique | Objective | Preconditions | Inputs | Expected | Actual | Result |
|---|---|---|---|---|---|---|---|---|---|
| TC-AC-01 | `test_find_account_found` | FS-01 | EP | Find an existing account | 00001 Ahmet and 00002 Mehmet in memory | find 00002 | The account of Mehmet | As expected | Pass |
| TC-AC-02 | `test_find_account_not_found` | FS-01 | EP | Unknown number | 00001 in memory | find 00099 | NULL | As expected | Pass |
| TC-AC-03 | `test_find_account_empty_state` | FS-01 | Loop, zero iterations | Search with no accounts | No accounts | find 00001 | NULL | As expected | Pass |

## TC-CR: account_create in account.c

File `tests/unit/test_account_create.c`, level: unit.

| ID | Test function | Requirement | Technique | Objective | Preconditions | Inputs | Expected | Actual | Result |
|---|---|---|---|---|---|---|---|---|---|
| TC-CR-01 | `test_create_success` | FR-06, FS-02, FS-03 | EP | Create an account | No accounts | 00010, Zeynep Kaya, "0" | BANK_OK; active, SP, count 1, locked for this session, one `create` record | As expected | Pass |
| TC-CR-02 | `test_create_invalid_account_id` | FR-06, GR-01 | EP | Malformed number | No accounts | 12X45, Ahmet, "0" | ERR_INVALID_ACCOUNT_ID | As expected | Pass |
| TC-CR-03 | `test_create_invalid_owner_name` | FR-06, GR-01 | BVA | Name of length 0 | No accounts | 00010, "", "0" | ERR_INVALID_OWNER_NAME | As expected | Pass |
| TC-CR-04 | `test_create_invalid_amount` | FR-06, GR-02 | BVA | Three fractional digits | No accounts | 00010, Ahmet, "10.555" | ERR_INVALID_AMOUNT | As expected | Pass |
| TC-CR-05 | `test_create_duplicate_account` | FR-06 | EP | Number already in use | 00001 exists | 00001, Ahmet, "0" | ERR_DUPLICATE_ACCOUNT | As expected | Pass |
| TC-CR-06 | `test_create_deleted_id_reused` | FR-07 | EP | Number deleted in this session | 00003 in the deleted list | 00003, Ayse, "0" | ERR_DELETED_ID_REUSED | As expected | Pass |
| TC-CR-07 | `test_create_deleted_ids_not_matched` | FR-07 | Loop, no match | Another deleted number does not block | 00003 in the deleted list | 00010, Ahmet, "0" | BANK_OK | As expected | Pass |
| TC-CR-08 | `test_create_balance_overflow` | FR-06, GR-03 | BVA | Just above the largest balance | No accounts | 00010, Ahmet, "100000.00" | ERR_BALANCE_OVERFLOW | As expected | Pass |
| TC-CR-09 | `test_create_balance_boundary_accepted` | FR-06, GR-03 | BVA | Largest balance | No accounts | 00010, Ahmet, "99999.99" | BANK_OK | As expected | Pass |
| TC-CR-10 | `test_create_capacity_exceeded` | GR-06 | Gray box | Account table full | account_count = 1024 | 00010, Ahmet, "0" | ERR_CAPACITY_EXCEEDED | As expected | Pass |
| TC-CR-11 | `test_create_transaction_capacity_exceeded` | GR-06 | Gray box, defect R2-01 | History full | transaction_count = 2048 | 00010, Ahmet, "0" | ERR_CAPACITY_EXCEEDED | As expected | Pass |
| TC-CR-12 | `test_create_huge_amount_overflow` | GR-02, GR-06 | Robustness | Amount larger than int64_t | No accounts | 00010, Ahmet, "99999999999999999999.00" | ERR_BALANCE_OVERFLOW | As expected | Pass |

## TC-DL: account_delete in account.c

File `tests/unit/test_account_delete.c`, level: unit.

| ID | Test function | Requirement | Technique | Objective | Preconditions | Inputs | Expected | Actual | Result |
|---|---|---|---|---|---|---|---|---|---|
| TC-DL-01 | `test_delete_active_success` | FR-07, FS-03 | EP | Delete an active account | Admin; 00001 Ahmet active | 00001, Ahmet | BANK_OK; no accounts left, 00001 in the deleted list, one `delete` record | As expected | Pass |
| TC-DL-02 | `test_delete_disabled_success` | FR-07 | EP | Delete a disabled account | Admin; 00003 Ayse disabled | 00003, Ayse | BANK_OK | As expected | Pass |
| TC-DL-03 | `test_delete_not_found` | FR-07 | EP | Unknown number | Admin; 00001 exists | 00099, Ahmet | ERR_ACCOUNT_NOT_FOUND | As expected | Pass |
| TC-DL-04 | `test_delete_owner_mismatch` | FR-07 | EP | Wrong owner | Admin; 00001 Ahmet | 00001, Mehmet | ERR_OWNER_MISMATCH | As expected | Pass |
| TC-DL-05 | `test_delete_invalid_account_id` | FR-07, GR-01 | EP | Malformed number | Admin | 12X45, Ahmet | ERR_INVALID_ACCOUNT_ID | As expected | Pass |
| TC-DL-06 | `test_delete_invalid_owner_name` | FR-07, GR-01 | BVA | Name of length 0 | Admin | 00001, "" | ERR_INVALID_OWNER_NAME | As expected | Pass |
| TC-DL-07 | `test_delete_new_account_locked` | FR-06 | EP | Account created in this session | Admin; 00010 created in this session | 00010, Zeynep Kaya | ERR_NEW_ACCOUNT_LOCKED | As expected | Pass |
| TC-DL-08 | `test_delete_capacity_exceeded` | GR-06 | Gray box | Deleted list full | Admin; deleted_id_count at its maximum | 00001, Ahmet | ERR_CAPACITY_EXCEEDED | As expected | Pass |
| TC-DL-09 | `test_delete_transaction_capacity_exceeded` | GR-06 | Gray box, defect R2-01 | History full | Admin; transaction_count = 2048 | 00001, Ahmet | ERR_CAPACITY_EXCEEDED | As expected | Pass |
| TC-DL-10 | `test_delete_then_recreate_rejected` | FR-07 | State transition | Reuse a number after deleting it | Admin; 00003 deleted in this session | create 00003, Ayse, "0" | ERR_DELETED_ID_REUSED | As expected | Pass |

## TC-DS: account_disable in account.c

File `tests/unit/test_account_disable.c`, level: unit.

| ID | Test function | Requirement | Technique | Objective | Preconditions | Inputs | Expected | Actual | Result |
|---|---|---|---|---|---|---|---|---|---|
| TC-DS-01 | `test_disable_active_success` | FR-08, FS-02, FS-03 | EP | Disable an active account | Admin; 00002 Mehmet active | 00002, Mehmet | BANK_OK; status D, count 1, one `disable` record | As expected | Pass |
| TC-DS-02 | `test_disable_already_disabled` | FR-08 | EP | Disable twice | Admin; 00003 Ayse disabled | 00003, Ayse | ERR_ACCOUNT_DISABLED | As expected | Pass |
| TC-DS-03 | `test_disable_not_found` | FR-08 | EP | Unknown number | Admin; 00001 exists | 00099, Ahmet | ERR_ACCOUNT_NOT_FOUND | As expected | Pass |
| TC-DS-04 | `test_disable_owner_mismatch` | FR-08 | EP | Wrong owner | Admin; 00001 Ahmet | 00001, Mehmet | ERR_OWNER_MISMATCH | As expected | Pass |
| TC-DS-05 | `test_disable_new_account_locked` | FR-06 | EP | Account created in this session | Admin; 00010 created in this session | 00010, Zeynep Kaya | ERR_NEW_ACCOUNT_LOCKED | As expected | Pass |
| TC-DS-06 | `test_disable_transaction_capacity_exceeded` | GR-06 | Gray box, defect R2-01 | History full | Admin; transaction_count = 2048 | 00002, Mehmet | ERR_CAPACITY_EXCEEDED | As expected | Pass |
| TC-DS-07 | `test_disable_invalid_account_id` | FR-08, GR-01 | EP | Malformed number | Admin | 12X45, Ahmet | ERR_INVALID_ACCOUNT_ID | As expected | Pass |
| TC-DS-08 | `test_disable_invalid_owner_name` | FR-08, GR-01 | BVA | Name of length 0 | Admin | 00001, "" | ERR_INVALID_OWNER_NAME | As expected | Pass |
| TC-DS-09 | `test_disable_then_delete_allowed` | FR-07, FR-08 | State transition | Delete after disabling | Admin; 00002 disabled in this session | delete 00002, Mehmet | BANK_OK | As expected | Pass |

## TC-CP: account_change_plan in account.c

File `tests/unit/test_account_changeplan.c`, level: unit.

| ID | Test function | Requirement | Technique | Objective | Preconditions | Inputs | Expected | Actual | Result |
|---|---|---|---|---|---|---|---|---|---|
| TC-CP-01 | `test_changeplan_success` | FR-09, FS-02, FS-03 | EP | Change SP to NP | Admin; 00001 Ahmet, SP | 00001, Ahmet | BANK_OK; plan NP, count 1, one `changeplan` record | As expected | Pass |
| TC-CP-02 | `test_changeplan_already_np` | FR-09 | EP | Account already on NP | Admin; 00002 Mehmet, NP | 00002, Mehmet | ERR_ALREADY_NP | As expected | Pass |
| TC-CP-03 | `test_changeplan_disabled_account` | FR-09 | EP | Disabled account | Admin; 00003 Ayse disabled | 00003, Ayse | ERR_ACCOUNT_DISABLED | As expected | Pass |
| TC-CP-04 | `test_changeplan_not_found` | FR-09 | EP | Unknown number | Admin; 00001 exists | 00099, Ahmet | ERR_ACCOUNT_NOT_FOUND | As expected | Pass |
| TC-CP-05 | `test_changeplan_owner_mismatch` | FR-09 | EP | Wrong owner | Admin; 00001 Ahmet | 00001, Mehmet | ERR_OWNER_MISMATCH | As expected | Pass |
| TC-CP-06 | `test_changeplan_new_account_locked` | FR-06 | EP | Account created in this session | Admin; 00010 created in this session | 00010, Zeynep Kaya | ERR_NEW_ACCOUNT_LOCKED | As expected | Pass |
| TC-CP-07 | `test_changeplan_transaction_capacity_exceeded` | GR-06 | Gray box, defect R2-01 | History full | Admin; transaction_count = 2048 | 00001, Ahmet | ERR_CAPACITY_EXCEEDED | As expected | Pass |
| TC-CP-08 | `test_changeplan_invalid_account_id` | FR-09, GR-01 | EP | Malformed number | Admin | 12X45, Ahmet | ERR_INVALID_ACCOUNT_ID | As expected | Pass |
| TC-CP-09 | `test_changeplan_invalid_owner_name` | FR-09, GR-01 | BVA | Name of length 0 | Admin | 00001, "" | ERR_INVALID_OWNER_NAME | As expected | Pass |
| TC-CP-10 | `test_changeplan_repeat_rejected` | FR-09 | State transition | Repeat the change | Admin; 00001 changed to NP in this session | 00001, Ahmet | ERR_ALREADY_NP | As expected | Pass |

## TC-LM: limit functions in session.c

File `tests/unit/test_limits.c`, level: unit.

| ID | Test function | Requirement | Technique | Objective | Preconditions | Inputs | Expected | Actual | Result |
|---|---|---|---|---|---|---|---|---|---|
| TC-LM-01 | `test_withdrawal_exact_limit_accepted` | GR-04 | BVA | Exactly at the limit | Standard; total 0.00 | check 500.00 | BANK_OK | As expected | Pass |
| TC-LM-02 | `test_withdrawal_one_kurus_over_rejected` | GR-04 | BVA | One kurus above | Standard; total 0.00 | check 500.01 | ERR_WITHDRAWAL_LIMIT | As expected | Pass |
| TC-LM-03 | `test_withdrawal_cumulative` | GR-04 | BVA | Limit reached in two steps | Standard | add 200.00; check 300.01; check 300.00 | ERR_WITHDRAWAL_LIMIT, then BANK_OK | As expected | Pass |
| TC-LM-04 | `test_withdrawal_admin_exempt` | GR-04 | EP | Administrator exempt | Admin | check 50000.00 | BANK_OK | As expected | Pass |
| TC-LM-05 | `test_transfer_exact_limit_accepted` | GR-04 | BVA | Exactly at the limit | Standard; total 0.00 | check 1000.00 | BANK_OK | As expected | Pass |
| TC-LM-06 | `test_transfer_one_kurus_over_rejected` | GR-04 | BVA | One kurus above | Standard; total 0.00 | check 1000.01 | ERR_TRANSFER_LIMIT | As expected | Pass |
| TC-LM-07 | `test_transfer_admin_exempt` | GR-04 | EP | Administrator exempt | Admin | check 50000.00 | BANK_OK | As expected | Pass |
| TC-LM-08 | `test_transfer_add_accumulates` | GR-04 | BVA | Limit reached in two steps | Standard | add 600.00; check 400.00; check 400.01 | BANK_OK, then ERR_TRANSFER_LIMIT | As expected | Pass |
| TC-LM-09 | `test_paybill_per_company_separate` | GR-04, FR-04 | BVA | Separate total for each company | Standard | add EC 2000.00; check EC 0.01, CQ 2000.00, FI 2000.00 | ERR_PAYBILL_LIMIT, BANK_OK, BANK_OK | As expected | Pass |
| TC-LM-10 | `test_paybill_cq_and_fi_add_accumulate` | GR-04, FR-04 | BVA | CQ and FI totals accumulate | Standard | add CQ 2000.00; check CQ 0.01; the same for FI | ERR_PAYBILL_LIMIT for both | As expected | Pass |
| TC-LM-11 | `test_paybill_admin_exempt` | GR-04 | EP | Administrator exempt | Admin | check EC 50000.00 | BANK_OK | As expected | Pass |

## TC-SS: session.c with file_io.c and account.c

File `tests/unit/test_session.c`, level: unit, integration.

| ID | Test function | Requirement | Technique | Objective | Preconditions | Inputs | Expected | Actual | Result |
|---|---|---|---|---|---|---|---|---|---|
| TC-SS-01 | `test_parse_command` | FR-01, GR-06 | EP | Ten command names and malformed names | None | The ten names; Deposit, DEPOSIT, " deposit", "deposit ", withdraw, "" | Matching command; CMD_UNKNOWN for each malformed name | As expected | Pass |
| TC-SS-02 | `test_parse_role` | FR-01 | EP | Roles | None | standard, admin; Admin, ADMIN, administrator, "admin ", "" | Matching role; ERR_LOGIN_FAILED for the others | As expected | Pass |
| TC-SS-03 | `test_check_command_no_session` | FR-01 | EP | Only login before login | No session | login, logout, withdrawal, unknown | BANK_OK, then ERR_NO_SESSION three times | As expected | Pass |
| TC-SS-04 | `test_check_command_already_logged_in` | FR-01 | EP | Second login | Standard session | login | ERR_ALREADY_LOGGED_IN | As expected | Pass |
| TC-SS-05 | `test_check_command_standard_rejects_admin_commands` | FR-06 to FR-09, GR-06 | EP | Admin commands in standard mode | Standard session | create, delete, disable, changeplan; deposit, logout | ERR_UNAUTHORIZED four times; BANK_OK twice | As expected | Pass |
| TC-SS-06 | `test_check_command_admin_allows_admin_commands` | FR-06 to FR-09 | EP | Admin commands in admin mode | Admin session | create, delete, disable, changeplan | BANK_OK | As expected | Pass |
| TC-SS-07 | `test_check_command_unknown_in_active_session` | GR-06 | EP | Unknown command | Admin session | unknown command | ERR_INVALID_COMMAND | As expected | Pass |
| TC-SS-08 | `test_login_standard_success` | FR-01 | EP | Standard login | accounts_basic.csv | standard, Ahmet | BANK_OK; owner Ahmet, limit totals 0, 3 accounts loaded | As expected | Pass |
| TC-SS-09 | `test_login_standard_name_mismatch` | FR-01, GR-01 | EP | Name differs in case | accounts_basic.csv | standard, ahmet | ERR_LOGIN_FAILED; no session | As expected | Pass |
| TC-SS-10 | `test_login_standard_only_disabled_account` | FR-01 | EP | Owner without an active account | accounts_basic.csv | standard, Ayse | ERR_LOGIN_FAILED | As expected | Pass |
| TC-SS-11 | `test_login_standard_malformed_owner` | FR-01, GR-01 | BVA | Empty and blank names | accounts_basic.csv | standard, ""; standard, three spaces | ERR_INVALID_OWNER_NAME | As expected | Pass |
| TC-SS-12 | `test_login_admin_success` | FR-01 | EP | Admin login | accounts_basic.csv | admin | BANK_OK; admin session, 3 accounts loaded | As expected | Pass |
| TC-SS-13 | `test_login_missing_file` | FS-01 | EP | No accounts file | File does not exist | admin | ERR_FILE_MISSING | As expected | Pass |
| TC-SS-14 | `test_second_login_rejected_by_command_stage` | FR-01 | State transition | Login during a session | Admin session after a login | login | ERR_ALREADY_LOGGED_IN | As expected | Pass |
| TC-SS-15 | `test_logout_saves_files_and_clears_session` | FR-10, GR-04 | Integration | Logout writes both files | Standard session of Ahmet, withdrawn total 123.45 | logout | BANK_OK; no session, total 0, both files exist | As expected | Pass |
| TC-SS-16 | `test_abort_leaves_files_untouched` | FR-10 | Integration | End of input | Standard session of Ahmet | abort | ERR_EOF_ABORT; no session, accounts file byte-identical | As expected | Pass |
| TC-SS-17 | `test_resolve_account_admin_match` | FR-01 | EP | Owner matches | Admin; 00001 Ahmet | 00001, Ahmet | BANK_OK; account 00001 | As expected | Pass |
| TC-SS-18 | `test_resolve_account_admin_mismatch` | FR-01 | EP | Owner does not match | Admin; 00001 Ahmet | 00001, Mehmet | ERR_OWNER_MISMATCH | As expected | Pass |
| TC-SS-19 | `test_resolve_account_not_found` | FR-01 | EP | Unknown number | Admin; 00001 Ahmet | 00099, Ahmet | ERR_ACCOUNT_NOT_FOUND | As expected | Pass |
| TC-SS-20 | `test_resolve_account_standard_own` | FR-01 | EP | Own account | Session of Ahmet; 00001 Ahmet | 00001 | BANK_OK; account returned | As expected | Pass |
| TC-SS-21 | `test_resolve_account_standard_other_owner` | FR-01 | EP | Another customer's account | Session of Ahmet; 00002 Mehmet | 00002 | ERR_UNAUTHORIZED | As expected | Pass |
| TC-SS-22 | `test_is_admin` | FR-01 | EP | Role query | None | admin session; standard session | true; false | As expected | Pass |

## TC-SR: session.c, review of Person 2's module

File `tests/unit/test_session_review.c`, level: unit, integration.

| ID | Test function | Requirement | Technique | Objective | Preconditions | Inputs | Expected | Actual | Result |
|---|---|---|---|---|---|---|---|---|---|
| TC-SR-01 | `test_login_standard_utf8_owner_20_chars` | FR-01, GR-01 | BVA | Name of 20 UTF-8 characters | File with this owner | standard, 12 Turkish letters and "abcdefgh" | BANK_OK; owner stored unchanged | As expected | Pass |
| TC-SR-02 | `test_login_standard_owner_21_chars_rejected` | FR-01, GR-01 | BVA | Name of 21 characters | File with 00001 Ahmet | standard, 123456789012345678901 | ERR_INVALID_OWNER_NAME; no session | As expected | Pass |
| TC-SR-03 | `test_login_standard_disabled_account_plus_active_account` | FR-01 | EP | One disabled and one active account | 00001 disabled, 00002 active, both Zeynep | standard, Zeynep | BANK_OK; 2 accounts loaded | As expected | Pass |
| TC-SR-04 | `test_limit_checks_exact_remaining` | GR-04 | BVA | Last kurus of a limit | Withdrawn 499.99, transferred 1000.00 | withdrawal check 0.01 and 0.02; transfer check 0.01 | BANK_OK, ERR_WITHDRAWAL_LIMIT, ERR_TRANSFER_LIMIT | As expected | Pass |
| TC-SR-05 | `test_paybill_limit_cumulative_per_company` | GR-04, FR-04 | BVA | CQ total does not affect EC and FI | CQ paid 1200.00 and 800.00 | check CQ 0.01, EC 2000.00, FI 2000.00 | ERR_PAYBILL_LIMIT, BANK_OK, BANK_OK | As expected | Pass |
| TC-SR-06 | `test_logout_and_relogin_resets_counters` | FR-10, GR-04 | Integration | Counters after a new login | Session with withdrawal, transfer and bill totals | logout; login Ahmet | BANK_OK; history, deleted list and totals are 0 | As expected | Pass |
| TC-SR-07 | `test_resolve_account_disabled_account_returns_owner_check` | FR-01 | Gray box | Status is not checked here | Session of Ahmet; 00005 Ahmet disabled | 00005 | BANK_OK; account returned with status D | As expected | Pass |

## TC-DP: execute_deposit in deposit.c

File `tests/unit/test_deposit.c`, level: unit.

| ID | Test function | Requirement | Technique | Objective | Preconditions | Inputs | Expected | Actual | Result |
|---|---|---|---|---|---|---|---|---|---|
| TC-DP-01 | `test_sp_lower_boundary` | FR-05, GR-03, GR-05, FS-03 | BVA | Balance after the SP fee around 0.00 | Ahmet; 00004 SP, 0.00 | deposit 0.04; deposit 0.05 | ERR_INSUFFICIENT_FUNDS, nothing changes; BANK_OK, balance 0.00, count 1, one `deposit` record | As expected | Pass |
| TC-DP-02 | `test_sp_upper_boundary` | FR-05, GR-03 | BVA | Balance around 99999.99 | Ahmet; 00007 SP, 99000.00 | deposit 1000.05; deposit 1000.04 | ERR_BALANCE_OVERFLOW, nothing changes; BANK_OK, balance 99999.99 | As expected | Pass |
| TC-DP-03 | `test_np_fee` | FR-05, GR-05 | BVA, EP | NP fee | 00006 NP, 0.00; 00002 NP, 300.00 | deposit 0.09; 0.10; 100.00 | ERR_INSUFFICIENT_FUNDS; balance 0.00; balance 399.90 | As expected | Pass |
| TC-DP-04 | `test_authorization_and_status` | FR-05, GR-03, GR-06 | EP | Roles, owners and account status | No session, session of Ahmet, admin session | Ten rejected requests; admin deposit of 50.00 to 00001 | NO_SESSION, UNAUTHORIZED, ACCOUNT_NOT_FOUND, ACCOUNT_DISABLED, NEW_ACCOUNT_LOCKED, OWNER_MISMATCH as listed in the code; balance 1549.95 | As expected | Pass |
| TC-DP-05 | `test_format_overflow_and_capacity` | FR-05, GR-02, GR-06 | EP, robustness | Malformed values, huge amount, full history | Session of Ahmet, admin session | Fourteen rejected requests | INVALID_AMOUNT, INVALID_ACCOUNT_ID, BALANCE_OVERFLOW, INVALID_OWNER_NAME, CAPACITY_EXCEEDED; nothing changes | As expected | Pass |
| TC-DP-06 | `test_error_priority` | GR-06 | Error priority | Two rules broken at once | Admin session, session of Ahmet | Mismatch and bad amount; mismatch and disabled; other's account and bad amount; unknown and bad amount; disabled and zero | OWNER_MISMATCH twice, UNAUTHORIZED, INVALID_AMOUNT twice | As expected | Pass |

## TC-CORE: shared functions of transactions.c

File `tests/unit/test_transaction_core.c`, level: unit.

| ID | Requirement | Technique | Objective | Preconditions | Inputs | Expected | Actual | Result |
|---|---|---|---|---|---|---|---|---|
| TC-CORE-01 | GR-05 | EP, all values | SP fee is 5 | None | `calculate_fee(PLAN_SP)` | 5 | As expected | Pass |
| TC-CORE-02 | GR-05 | EP, all values | NP fee is 10 | None | `calculate_fee(PLAN_NP)` | 10 | As expected | Pass |
| TC-CORE-03 | GR-03 | BVA | balance -1 invalid | None | balance -0.01 | invalid | As expected | Pass |
| TC-CORE-04 | GR-03 | BVA | balance 0 valid | None | balance 0.00 | valid | As expected | Pass |
| TC-CORE-05 | GR-03 | BVA | balance 9999999 valid | None | balance 99999.99 | valid | As expected | Pass |
| TC-CORE-06 | GR-03 | BVA | balance 10000000 invalid | None | balance 100000.00 | invalid | As expected | Pass |
| TC-CORE-07 | GR-03, GR-05 | BVA | 500.05 minus 500.00 SP | None | balance 500.05, change -500.00, fee 0.05 | BANK_OK; new balance 0.00 | As expected | Pass |
| TC-CORE-08 | GR-03, GR-05 | BVA | 500.04 minus 500.00 SP | None | balance 500.04, change -500.00, fee 0.05 | ERR_INSUFFICIENT_FUNDS; result not written | As expected | Pass |
| TC-CORE-09 | GR-03, GR-05 | BVA | 300.00 minus 100.00 NP | None | balance 300.00, change -100.00, fee 0.10 | BANK_OK; new balance 199.90 | As expected | Pass |
| TC-CORE-10 | GR-03, GR-05 | BVA | 0.00 plus 0.05 SP | None | balance 0.00, change 0.05, fee 0.05 | BANK_OK; new balance 0.00 | As expected | Pass |
| TC-CORE-11 | GR-03, GR-05 | BVA | 0.00 plus 0.04 SP | None | balance 0.00, change 0.04, fee 0.05 | ERR_INSUFFICIENT_FUNDS; result not written | As expected | Pass |
| TC-CORE-12 | GR-03, GR-05 | BVA | 99000.00 plus 1000.04 SP | None | balance 99000.00, change 1000.04, fee 0.05 | BANK_OK; new balance 99999.99 | As expected | Pass |
| TC-CORE-13 | GR-03, GR-05 | BVA | 99000.00 plus 1000.05 SP | None | balance 99000.00, change 1000.05, fee 0.05 | ERR_BALANCE_OVERFLOW; result not written | As expected | Pass |
| TC-CORE-14 | GR-03, GR-05 | BVA | credit without fee to maximum | None | balance 99999.98, change 0.01, fee 0.00 | BANK_OK; new balance 99999.99 | As expected | Pass |
| TC-CORE-15 | GR-03, GR-05 | BVA | credit without fee above maximum | None | balance 99999.99, change 0.01, fee 0.00 | ERR_BALANCE_OVERFLOW; result not written | As expected | Pass |
| TC-CORE-16 | GR-03 | Robustness, gray box | largest credit | None | balance 99999.99, change INT64_MAX, fee 0.05 | ERR_BALANCE_OVERFLOW; result not written | As expected | Pass |
| TC-CORE-17 | GR-03 | Robustness, gray box | largest debit | None | balance 0.00, change INT64_MIN, fee 0.10 | ERR_INSUFFICIENT_FUNDS; result not written | As expected | Pass |
| TC-CORE-18 | GR-03 | Robustness, gray box | negative starting balance | None | balance INT64_MIN, change -0.01, fee 0.05 | ERR_INSUFFICIENT_FUNDS; result not written | As expected | Pass |
| TC-CORE-19 | GR-03 | Robustness, gray box | excessive starting balance | None | balance INT64_MAX, change 0.01, fee 0.05 | ERR_BALANCE_OVERFLOW; result not written | As expected | Pass |
| TC-CORE-20 | GR-03, FR-06 | EP | find first account | F2 | `find_account("00001")` | account 00001 | As expected | Pass |
| TC-CORE-21 | GR-03, FR-06 | EP | find last account | F2 | `find_account("00003")` | account 00003 | As expected | Pass |
| TC-CORE-22 | GR-03, FR-06 | EP | unknown account | F2 | `find_account("00009")` | NULL | As expected | Pass |
| TC-CORE-23 | GR-03, FR-06 | EP | active account | F2 | `check_account_active(state.accounts[0])` | BANK_OK | As expected | Pass |
| TC-CORE-24 | GR-03, FR-06 | EP | disabled account | F2 | `check_account_active(state.accounts[2])` | ERR_ACCOUNT_DISABLED | As expected | Pass |
| TC-CORE-25 | GR-03, FR-06 | EP | existing account unlocked | F2 | `check_account_unlocked(state.accounts[0])` | BANK_OK | As expected | Pass |
| TC-CORE-26 | GR-03, FR-06 | EP | new account locked | F2; 00001 created in this session | `check_account_unlocked(state.accounts[0])` | ERR_NEW_ACCOUNT_LOCKED | As expected | Pass |
| TC-CORE-27 | GR-06, FS-03 | Gray box | last free record accepted | F2; history 2047 records | `append_transaction(record)` | BANK_OK; 2048 history records; target_id 00002; last record amount 100.00 | As expected | Pass |
| TC-CORE-28 | GR-06, FS-03 | Gray box | record above capacity rejected | F2; history 2047 records; after TC-CORE-27 | `append_transaction(record)` | ERR_CAPACITY_EXCEEDED | As expected | Pass |
| TC-CORE-29 | GR-06, FS-03 | Gray box | state unchanged after full append | F2; history 2047 records; after TC-CORE-28 | State after TC-CORE-28 | state unchanged | As expected | Pass |
| TC-CORE-30 | FS-02 | Gray box | two-account commit | F2 | commit transfer, 00001 to 1399.95, 00002 to 400.00 | BANK_OK; 00001 = 1399.95; 00001 count 1; 00002 = 400.00; 00002 count 1; 1 history record | As expected | Pass |
| TC-CORE-31 | FS-02 | Gray box | one-account commit | F2 | commit withdrawal, 00001 to 1399.95 | BANK_OK; 00001 = 1399.95; 00001 count 1; 00002 = 300.00; 00002 count 0; 1 history record; record 1 command CMD_WITHDRAWAL; account_id 00001; target_id empty; record 1 amount 100.00 | As expected | Pass |
| TC-CORE-40 | FS-02 | Gray box | boundary balances committed | F2 | commit transfer, 00001 to 0.00, 00002 to 99999.99 | BANK_OK; 00001 = 0.00; 00002 = 99999.99 | As expected | Pass |
| TC-CORE-32 | GR-06, FS-02 | Gray box | full history rejects commit unchanged | F2; history full (2048) | commit transfer 00001 to 00002, new balances 1399.95 and 400.00 | ERR_CAPACITY_EXCEEDED; state unchanged | As expected | Pass |
| TC-CORE-33 | GR-06, FS-02 | Gray box | source counter limit rejects unchanged | F2; 00001 count INT_MAX | commit transfer 00001 to 00002, new balances 1399.95 and 400.00 | ERR_CAPACITY_EXCEEDED; state unchanged | As expected | Pass |
| TC-CORE-34 | GR-06, FS-02 | Gray box | target counter limit rejects unchanged | F2; 00002 count INT_MAX | commit transfer 00001 to 00002, new balances 1399.95 and 400.00 | ERR_CAPACITY_EXCEEDED; state unchanged | As expected | Pass |
| TC-CORE-35 | GR-06, FS-02 | Gray box | same account rejects unchanged | F2 | commit transfer 00001 to 00001, new balances 1399.95 and 1600.00 | ERR_SAME_ACCOUNT; state unchanged | As expected | Pass |
| TC-CORE-36 | GR-06, FS-02 | Gray box | source below minimum rejects unchanged | F2 | commit transfer 00001 to 00002, new balances -0.01 and 400.00 | ERR_INSUFFICIENT_FUNDS; state unchanged | As expected | Pass |
| TC-CORE-37 | GR-06, FS-02 | Gray box | source above maximum rejects unchanged | F2 | commit transfer 00001 to 00002, new balances 100000.00 and 400.00 | ERR_BALANCE_OVERFLOW; state unchanged | As expected | Pass |
| TC-CORE-38 | GR-06, FS-02 | Gray box | target below minimum rejects unchanged | F2 | commit transfer 00001 to 00002, new balances 1399.95 and -0.01 | ERR_INSUFFICIENT_FUNDS; state unchanged | As expected | Pass |
| TC-CORE-39 | GR-06, FS-02 | Gray box | target above maximum rejects unchanged | F2 | commit transfer 00001 to 00002, new balances 1399.95 and 100000.00 | ERR_BALANCE_OVERFLOW; state unchanged | As expected | Pass |

## TC-WD: transaction_withdraw in transactions.c

File `tests/unit/test_withdrawal.c`, level: unit.

| ID | Requirement | Technique | Objective | Preconditions | Inputs | Expected | Actual | Result |
|---|---|---|---|---|---|---|---|---|
| TC-WD-01 | FR-02 | EP | specification example | Ahmet | withdraw 200.00 from 00001 | BANK_OK; 00001 = 1299.95, count 1 | As expected | Pass |
| TC-WD-02 | FR-02 | EP | one complete history record | Ahmet; after TC-WD-01 | State after TC-WD-01 | 1 history record; command CMD_WITHDRAWAL; account_id 00001; target_id empty; owner empty; amount 200.00; company COMPANY_NONE | As expected | Pass |
| TC-WD-03 | FR-02 | EP | only the withdrawal total grows, without the fee | Ahmet; after TC-WD-02 | State after TC-WD-02 | withdrawn total 200.00; transferred total 0.00; paybill_ec total 0.00; paybill_cq total 0.00; paybill_fi total 0.00 | As expected | Pass |
| TC-WD-04 | FR-02 | EP | other accounts untouched | Ahmet; after TC-WD-03 | State after TC-WD-03 | 00002 = 300.00; 00002 count 0; 00004 = 1000.00; 00004 count 0 | As expected | Pass |
| TC-WD-05 | FR-02 | EP | NP fee: 300.00 - 100.00 - 0.10 | Mehmet | withdraw 100.00 from 00002 | BANK_OK; 00002 = 199.90, count 1 | As expected | Pass |
| TC-WD-06 | FR-02 | EP | smallest amount 0.01 | Ahmet | withdraw 0.01 from 00001 | BANK_OK; 00001 = 1499.94, count 1 | As expected | Pass |
| TC-WD-07 | FR-02, GR-03, GR-05 | BVA | 500.05 covers 500.00 plus fee | Ahmet; 00001 balance 500.05 | withdraw 500.00 from 00001 | BANK_OK; 00001 = 0.00, count 1 | As expected | Pass |
| TC-WD-08 | FR-02, GR-03, GR-05 | BVA | 500.04 does not cover 500.00 plus fee | Ahmet; 00001 balance 500.04 | withdraw 500.00 from 00001 | ERR_INSUFFICIENT_FUNDS; state unchanged | As expected | Pass |
| TC-WD-09 | FR-02, GR-03, GR-05 | BVA | NP 100.09 does not cover 100.00 plus fee | Ahmet; 00004 balance 100.09 | withdraw 100.00 from 00004 | ERR_INSUFFICIENT_FUNDS; state unchanged | As expected | Pass |
| TC-WD-10 | FR-02, GR-04 | BVA | total 499.99 | Ahmet | withdraw 499.99 from 00001 | BANK_OK; 00001 = 999.96, count 1 | As expected | Pass |
| TC-WD-11 | FR-02, GR-04 | BVA | total exactly 500.00 | Ahmet; after TC-WD-10 | withdraw 0.01 from 00001 | BANK_OK; 00001 = 999.90, count 2 | As expected | Pass |
| TC-WD-12 | FR-02, GR-04 | BVA | total 500.01 | Ahmet; after TC-WD-11 | withdraw 0.01 from 00001 | ERR_WITHDRAWAL_LIMIT; state unchanged | As expected | Pass |
| TC-WD-13 | FR-02, GR-04 | BVA | single 500.01 | Ahmet | withdraw 500.01 from 00001 | ERR_WITHDRAWAL_LIMIT; state unchanged | As expected | Pass |
| TC-WD-14 | FR-02, GR-04 | BVA | 200.00 accepted | Ahmet | withdraw 200.00 from 00001 | BANK_OK; 00001 = 1299.95, count 1 | As expected | Pass |
| TC-WD-15 | FR-02, GR-04 | BVA | then 300.01 rejected | Ahmet; after TC-WD-14 | withdraw 300.01 from 00001 | ERR_WITHDRAWAL_LIMIT; state unchanged | As expected | Pass |
| TC-WD-16 | FR-02, GR-04 | BVA | rejection does not use up the limit | Ahmet; after TC-WD-14 | withdraw 300.00 from 00001 | BANK_OK; 00001 = 999.90, count 2 | As expected | Pass |
| TC-WD-17 | FR-02, GR-04 | BVA | first of two own accounts | Ahmet | withdraw 300.00 from 00001 | BANK_OK; 00001 = 1199.95, count 1 | As expected | Pass |
| TC-WD-18 | FR-02, GR-04 | BVA | limit is shared by own accounts | Ahmet; after TC-WD-17 | withdraw 200.01 from 00004 | ERR_WITHDRAWAL_LIMIT; state unchanged | As expected | Pass |
| TC-WD-19 | FR-02, GR-04 | BVA | second account up to the shared limit | Ahmet; after TC-WD-17 | withdraw 200.00 from 00004 | BANK_OK; 00004 = 799.90, count 1 | As expected | Pass |
| TC-WD-20 | FR-02, GR-04, GR-05 | EP | admin exempt from limit, SP fee charged | Admin | withdraw 500.01 from 00001, owner Ahmet | BANK_OK; 00001 = 999.94, count 1 | As expected | Pass |
| TC-WD-21 | FR-02, GR-04, GR-05 | EP | admin exempt from cumulative limit | Admin; after TC-WD-20 | withdraw 500.01 from 00001, owner Ahmet | BANK_OK; 00001 = 499.88, count 2 | As expected | Pass |
| TC-WD-22 | FR-02, GR-04, GR-05 | EP | admin pays NP fee | Admin; after TC-WD-21 | withdraw 100.00 from 00002, owner Mehmet | BANK_OK; 00002 = 199.90, count 1 | As expected | Pass |
| TC-WD-23 | FR-02, GR-04, GR-05 | EP | admin owner mismatch | Admin; after TC-WD-22 | withdraw 1.00 from 00001, owner Mehmet | ERR_OWNER_MISMATCH; state unchanged | As expected | Pass |
| TC-WD-24 | FR-02, GR-04, GR-05 | EP | owner comparison is case-sensitive | Admin; after TC-WD-22 | withdraw 1.00 from 00001, owner ahmet | ERR_OWNER_MISMATCH; state unchanged | As expected | Pass |
| TC-WD-25 | FR-02, GR-04, GR-05 | EP | admin still bound by balance | Admin; after TC-WD-22 | withdraw 199.81 from 00002, owner Mehmet | ERR_INSUFFICIENT_FUNDS; state unchanged | As expected | Pass |
| TC-WD-26 | FR-02, GR-01, GR-02 | EP | account 00000 | Ahmet | withdraw 1.00 from 00000 | ERR_INVALID_ACCOUNT_ID; state unchanged | As expected | Pass |
| TC-WD-27 | FR-02, GR-01, GR-02 | EP | account 12X45 | Ahmet | withdraw 1.00 from 12X45 | ERR_INVALID_ACCOUNT_ID; state unchanged | As expected | Pass |
| TC-WD-28 | FR-02, GR-01, GR-02 | EP | empty account | Ahmet | withdraw 1.00 from empty | ERR_INVALID_ACCOUNT_ID; state unchanged | As expected | Pass |
| TC-WD-29 | FR-02, GR-01, GR-02 | EP | zero amount | Ahmet | withdraw 0.00 from 00001 | ERR_INVALID_AMOUNT; state unchanged | As expected | Pass |
| TC-WD-30 | FR-02, GR-01, GR-02 | EP | negative amount | Ahmet | withdraw -0.01 from 00001 | ERR_INVALID_AMOUNT; state unchanged | As expected | Pass |
| TC-WD-31 | FR-02, GR-01, GR-02 | EP | admin empty owner | Admin | withdraw 1.00 from 00001, owner empty | ERR_INVALID_OWNER_NAME; state unchanged | As expected | Pass |
| TC-WD-32 | FR-02, GR-03 | EP | unknown account | Ahmet | withdraw 1.00 from 00009 | ERR_ACCOUNT_NOT_FOUND; state unchanged | As expected | Pass |
| TC-WD-33 | FR-02, GR-03 | EP | another customer's account | Ahmet | withdraw 1.00 from 00002 | ERR_UNAUTHORIZED; state unchanged | As expected | Pass |
| TC-WD-34 | FR-02, GR-03 | EP | own disabled account | Ahmet | withdraw 1.00 from 00005 | ERR_ACCOUNT_DISABLED; state unchanged | As expected | Pass |
| TC-WD-35 | FR-02, GR-03 | EP | admin disabled account | Admin | withdraw 1.00 from 00003, owner Ayse | ERR_ACCOUNT_DISABLED; state unchanged | As expected | Pass |
| TC-WD-36 | FR-02, GR-03 | EP | account created in this session | Admin; 00001 created in this session | withdraw 1.00 from 00001, owner Ahmet | ERR_NEW_ACCOUNT_LOCKED; state unchanged | As expected | Pass |
| TC-WD-37 | FR-02, GR-06 | Error priority | rank 1 before 2: mismatch, bad amount | Admin | withdraw 0.00 from 00001, owner Mehmet | ERR_OWNER_MISMATCH; state unchanged | As expected | Pass |
| TC-WD-38 | FR-02, GR-06 | Error priority | prompt order: bad account, bad owner | Admin | withdraw 0.00 from 12X45, owner empty | ERR_INVALID_ACCOUNT_ID; state unchanged | As expected | Pass |
| TC-WD-39 | FR-02, GR-06 | Error priority | prompt order: bad owner, bad amount | Admin | withdraw 0.00 from 00001, owner empty | ERR_INVALID_OWNER_NAME; state unchanged | As expected | Pass |
| TC-WD-40 | FR-02, GR-06 | Error priority | rank 1 before 3: mismatch, disabled | Admin | withdraw 1.00 from 00003, owner Ahmet | ERR_OWNER_MISMATCH; state unchanged | As expected | Pass |
| TC-WD-41 | FR-02, GR-06 | Error priority | rank 1 before 2: other's account, bad amount | Ahmet | withdraw 0.00 from 00002 | ERR_UNAUTHORIZED; state unchanged | As expected | Pass |
| TC-WD-42 | FR-02, GR-06 | Error priority | rank 2 before 3: bad amount, unknown account | Ahmet | withdraw 0.00 from 00009 | ERR_INVALID_AMOUNT; state unchanged | As expected | Pass |
| TC-WD-43 | FR-02, GR-06 | Error priority | rank 2 before 3: bad amount, disabled | Ahmet | withdraw 0.00 from 00005 | ERR_INVALID_AMOUNT; state unchanged | As expected | Pass |
| TC-WD-44 | FR-02, GR-06 | Error priority | rank 3 before 4: unknown account, over limit | Ahmet | withdraw 500.01 from 00009 | ERR_ACCOUNT_NOT_FOUND; state unchanged | As expected | Pass |
| TC-WD-45 | FR-02, GR-06 | Error priority | rank 3 before 4: disabled, over limit | Ahmet | withdraw 500.01 from 00005 | ERR_ACCOUNT_DISABLED; state unchanged | As expected | Pass |
| TC-WD-46 | FR-02, GR-06 | Error priority | rank 4 before 5: over limit and balance | Ahmet | withdraw 1500.00 from 00001 | ERR_WITHDRAWAL_LIMIT; state unchanged | As expected | Pass |
| TC-WD-47 | FR-02, GR-06 | Error priority | rank 5 before capacity | Ahmet; 00001 balance 1.00; history full (2048) | withdraw 1.00 from 00001 | ERR_INSUFFICIENT_FUNDS; state unchanged | As expected | Pass |
| TC-WD-48 | FR-02, GR-06 | Robustness, gray box | non-zero limit total | Ahmet | withdraw 200.00 from 00001 | BANK_OK; 00001 = 1299.95, count 1 | As expected | Pass |
| TC-WD-49 | FR-02, GR-06 | Robustness, gray box | largest amount does not overflow the limit sum | Ahmet; after TC-WD-48 | withdraw INT64_MAX from 00001 | ERR_WITHDRAWAL_LIMIT; state unchanged | As expected | Pass |
| TC-WD-50 | FR-02, GR-06 | Robustness, gray box | most negative amount | Ahmet; after TC-WD-48 | withdraw INT64_MIN from 00001 | ERR_INVALID_AMOUNT; state unchanged | As expected | Pass |
| TC-WD-51 | FR-02, GR-06 | Robustness, gray box | admin largest amount | Admin | withdraw INT64_MAX from 00001, owner Ahmet | ERR_INSUFFICIENT_FUNDS; state unchanged | As expected | Pass |
| TC-WD-52 | FR-02, GR-06 | Robustness, gray box | admin largest possible withdrawal | Admin; 00001 balance 99999.99 | withdraw 99999.94 from 00001, owner Ahmet | BANK_OK; 00001 = 0.00, count 1 | As expected | Pass |
| TC-WD-53 | FR-02, GR-06 | Robustness, gray box | one kurus above the largest possible | Admin; 00001 balance 99999.99; 00001 balance 99999.99; after TC-WD-52 | withdraw 99999.95 from 00001, owner Ahmet | ERR_INSUFFICIENT_FUNDS; state unchanged | As expected | Pass |
| TC-WD-54 | FR-02, GR-06 | Robustness, gray box | full history | Ahmet; history full (2048) | withdraw 1.00 from 00001 | ERR_CAPACITY_EXCEEDED; state unchanged | As expected | Pass |
| TC-WD-55 | FR-02, GR-06 | Robustness, gray box | account counter at its maximum | Ahmet; 00001 count INT_MAX | withdraw 1.00 from 00001 | ERR_CAPACITY_EXCEEDED; state unchanged | As expected | Pass |

## TC-TR: transaction_transfer in transactions.c

File `tests/unit/test_transfer.c`, level: unit.

| ID | Requirement | Technique | Objective | Preconditions | Inputs | Expected | Actual | Result |
|---|---|---|---|---|---|---|---|---|
| TC-TR-01 | FR-03 | EP | source pays amount and fee, target gets full amount | Ahmet | transfer 100.00 from 00001 to 00002 | BANK_OK; 00001 = 1399.95, count 1; 00002 = 400.00, count 1 | As expected | Pass |
| TC-TR-02 | FR-03 | EP | one complete history record | Ahmet; after TC-TR-01 | State after TC-TR-01 | 1 history record; command CMD_TRANSFER; account_id 00001; target_id 00002; owner empty; amount 100.00; company COMPANY_NONE | As expected | Pass |
| TC-TR-03 | FR-03 | EP | only the transfer total grows, without the fee | Ahmet; after TC-TR-02 | State after TC-TR-02 | transferred total 100.00; withdrawn total 0.00; paybill_ec total 0.00; paybill_cq total 0.00; paybill_fi total 0.00 | As expected | Pass |
| TC-TR-04 | FR-03 | EP | other accounts untouched | Ahmet; after TC-TR-03 | State after TC-TR-03 | 00003 = 50.00, count 0; 00004 = 1000.00, count 0; 00005 = 1000.00, count 0 | As expected | Pass |
| TC-TR-05 | FR-03 | EP | fee follows the source plan (NP to SP) | Ahmet | transfer 100.00 from 00004 to 00001 | BANK_OK; 00004 = 899.90, count 1; 00001 = 1600.00, count 1 | As expected | Pass |
| TC-TR-06 | FR-03 | EP | smallest amount 0.01 | Ahmet | transfer 0.01 from 00001 to 00002 | BANK_OK; 00001 = 1499.94, count 1; 00002 = 300.01, count 1 | As expected | Pass |
| TC-TR-07 | FR-03 | EP | received money is available in the same session | Admin | transfer 1000.00 from 00001 (Ahmet) to 00002; transfer 1299.90 from 00002 (Mehmet) to 00001 | BANK_OK; 00002 = 0.00, count 2; 00001 = 1799.85, count 2 | As expected | Pass |
| TC-TR-08 | FR-03, GR-03, GR-05 | BVA | 1000.05 covers 1000.00 plus fee | Ahmet; 00001 balance 1000.05 | transfer 1000.00 from 00001 to 00002 | BANK_OK; 00001 = 0.00, count 1; 00002 = 1300.00, count 1 | As expected | Pass |
| TC-TR-09 | FR-03, GR-03, GR-05 | BVA | 1000.04 does not cover 1000.00 plus fee | Ahmet; 00001 balance 1000.04 | transfer 1000.00 from 00001 to 00002 | ERR_INSUFFICIENT_FUNDS; state unchanged | As expected | Pass |
| TC-TR-10 | FR-03, GR-03, GR-05 | BVA | NP 100.09 does not cover 100.00 plus fee | Ahmet; 00004 balance 100.09 | transfer 100.00 from 00004 to 00002 | ERR_INSUFFICIENT_FUNDS; state unchanged | As expected | Pass |
| TC-TR-11 | FR-03, GR-03, GR-05 | BVA | target reaches exactly 99999.99 | Ahmet; 00002 balance 99899.99 | transfer 100.00 from 00001 to 00002 | BANK_OK; 00001 = 1399.95, count 1; 00002 = 99999.99, count 1 | As expected | Pass |
| TC-TR-12 | FR-03, GR-03, GR-05 | BVA | target would reach 100000.00 | Ahmet; 00002 balance 99900.00 | transfer 100.00 from 00001 to 00002 | ERR_BALANCE_OVERFLOW; state unchanged | As expected | Pass |
| TC-TR-13 | FR-03, GR-04 | BVA | total 999.99 | Ahmet | transfer 999.99 from 00001 to 00002 | BANK_OK; 00001 = 499.96, count 1 | As expected | Pass |
| TC-TR-14 | FR-03, GR-04 | BVA | total exactly 1000.00 | Ahmet; after TC-TR-13 | transfer 0.01 from 00001 to 00002 | BANK_OK; 00001 = 499.90, count 2; 00002 = 1300.00, count 2 | As expected | Pass |
| TC-TR-15 | FR-03, GR-04 | BVA | total 1000.01 | Ahmet; after TC-TR-14 | transfer 0.01 from 00001 to 00002 | ERR_TRANSFER_LIMIT; state unchanged | As expected | Pass |
| TC-TR-16 | FR-03, GR-04 | BVA | withdrawal limit is separate | Ahmet; after TC-TR-14 | withdraw 00004, 500.00 | BANK_OK; 00004 = 499.90, count 1 | As expected | Pass |
| TC-TR-17 | FR-03, GR-04 | BVA | single 1000.01 | Ahmet | transfer 1000.01 from 00001 to 00002 | ERR_TRANSFER_LIMIT; state unchanged | As expected | Pass |
| TC-TR-18 | FR-03, GR-04 | BVA | first of two own accounts | Ahmet | transfer 600.00 from 00001 to 00002 | BANK_OK | As expected | Pass |
| TC-TR-19 | FR-03, GR-04 | BVA | limit is shared by own accounts | Ahmet; after TC-TR-18 | transfer 400.01 from 00004 to 00002 | ERR_TRANSFER_LIMIT; state unchanged | As expected | Pass |
| TC-TR-20 | FR-03, GR-04 | BVA | rejection does not use up the shared limit | Ahmet; after TC-TR-18 | transfer 400.00 from 00004 to 00002 | BANK_OK; 00004 = 599.90, count 1; 00002 = 1300.00, count 2 | As expected | Pass |
| TC-TR-21 | FR-03, GR-04 | BVA | transfer between own accounts | Ahmet | transfer 1000.00 from 00001 to 00004 | BANK_OK; 00004 = 2000.00, count 1 | As expected | Pass |
| TC-TR-22 | FR-03, GR-04 | BVA | own-account transfers count toward the limit | Ahmet; after TC-TR-21 | transfer 0.01 from 00004 to 00001 | ERR_TRANSFER_LIMIT; state unchanged | As expected | Pass |
| TC-TR-23 | FR-03, GR-04, GR-05 | EP | admin exempt from limit, SP fee charged | Admin | transfer 1000.01 from 00001 (Ahmet) to 00002 | BANK_OK; 00001 = 499.94, count 1; 00002 = 1300.01, count 1 | As expected | Pass |
| TC-TR-24 | FR-03, GR-04, GR-05 | EP | admin pays NP fee, still exempt | Admin; after TC-TR-23 | transfer 100.00 from 00002 (Mehmet) to 00001 | BANK_OK; 00002 = 1199.91, count 2; 00001 = 599.94, count 2 | As expected | Pass |
| TC-TR-25 | FR-03, GR-04, GR-05 | EP | owner must match the source, not the target | Admin; after TC-TR-24 | transfer 1.00 from 00001 to 00002, owner Mehmet | ERR_OWNER_MISMATCH; state unchanged | As expected | Pass |
| TC-TR-26 | FR-03, GR-04, GR-05 | EP | admin still bound by balance | Admin; after TC-TR-24 | transfer 599.90 from 00001 to 00002, owner Ahmet | ERR_INSUFFICIENT_FUNDS; state unchanged | As expected | Pass |
| TC-TR-27 | FR-03, GR-01, GR-02 | EP | malformed source | Ahmet | transfer 1.00 from 12X45 to 00002 | ERR_INVALID_ACCOUNT_ID; state unchanged | As expected | Pass |
| TC-TR-28 | FR-03, GR-01, GR-02 | EP | malformed target | Ahmet | transfer 1.00 from 00001 to 0002 | ERR_INVALID_ACCOUNT_ID; state unchanged | As expected | Pass |
| TC-TR-29 | FR-03, GR-01, GR-02 | EP | zero amount | Ahmet | transfer 0.00 from 00001 to 00002 | ERR_INVALID_AMOUNT; state unchanged | As expected | Pass |
| TC-TR-30 | FR-03, GR-01, GR-02 | EP | negative amount | Ahmet | transfer -0.01 from 00001 to 00002 | ERR_INVALID_AMOUNT; state unchanged | As expected | Pass |
| TC-TR-31 | FR-03, GR-01, GR-02 | EP | admin empty owner | Admin | transfer 1.00 from 00001 to 00002, owner empty | ERR_INVALID_OWNER_NAME; state unchanged | As expected | Pass |
| TC-TR-32 | FR-03, GR-03 | EP | unknown source | Ahmet | transfer 1.00 from 00009 to 00002 | ERR_ACCOUNT_NOT_FOUND; state unchanged | As expected | Pass |
| TC-TR-33 | FR-03, GR-03 | EP | unknown target | Ahmet | transfer 1.00 from 00001 to 00009 | ERR_ACCOUNT_NOT_FOUND; state unchanged | As expected | Pass |
| TC-TR-34 | FR-03, GR-03 | EP | disabled source | Ahmet | transfer 1.00 from 00005 to 00002 | ERR_ACCOUNT_DISABLED; state unchanged | As expected | Pass |
| TC-TR-35 | FR-03, GR-03 | EP | disabled target | Ahmet | transfer 1.00 from 00001 to 00003 | ERR_ACCOUNT_DISABLED; state unchanged | As expected | Pass |
| TC-TR-36 | FR-03, GR-03 | EP | same account | Ahmet | transfer 1.00 from 00001 to 00001 | ERR_SAME_ACCOUNT; state unchanged | As expected | Pass |
| TC-TR-37 | FR-03, GR-03 | EP | another customer's source | Ahmet | transfer 1.00 from 00002 to 00001 | ERR_UNAUTHORIZED; state unchanged | As expected | Pass |
| TC-TR-38 | FR-03, GR-03 | EP | source created in this session | Admin; 00001 created in this session | transfer 1.00 from 00001 to 00002, owner Ahmet | ERR_NEW_ACCOUNT_LOCKED; state unchanged | As expected | Pass |
| TC-TR-39 | FR-03, GR-03 | EP | target created in this session | Admin; 00001 created in this session | transfer 1.00 from 00002 to 00001, owner Mehmet | ERR_NEW_ACCOUNT_LOCKED; state unchanged | As expected | Pass |
| TC-TR-40 | FR-03, GR-06 | Error priority | rank 1 before 2: mismatch, bad target | Admin | transfer 0.00 from 00001 to 12X45, owner Mehmet | ERR_OWNER_MISMATCH; state unchanged | As expected | Pass |
| TC-TR-41 | FR-03, GR-06 | Error priority | rank 1 before 3: mismatch, same account | Admin | transfer 10.00 from 00001 to 00001, owner Mehmet | ERR_OWNER_MISMATCH; state unchanged | As expected | Pass |
| TC-TR-42 | FR-03, GR-06 | Error priority | prompt order: bad owner, bad target | Admin | transfer 0.00 from 00001 to 12X45, owner empty | ERR_INVALID_OWNER_NAME; state unchanged | As expected | Pass |
| TC-TR-43 | FR-03, GR-06 | Error priority | prompt order: bad target, bad amount | Admin | transfer 0.00 from 00001 to 12X45, owner Ahmet | ERR_INVALID_ACCOUNT_ID; state unchanged | As expected | Pass |
| TC-TR-44 | FR-03, GR-06 | Error priority | rank 2 before 3: bad amount, unknown target | Ahmet | transfer 0.00 from 00001 to 00099 | ERR_INVALID_AMOUNT; state unchanged | As expected | Pass |
| TC-TR-45 | FR-03, GR-06 | Error priority | disabled source, unknown target | Ahmet | transfer 1.00 from 00005 to 00009 | ERR_ACCOUNT_NOT_FOUND; state unchanged | As expected | Pass |
| TC-TR-46 | FR-03, GR-06 | Error priority | disabled before same account | Ahmet | transfer 1.00 from 00005 to 00005 | ERR_ACCOUNT_DISABLED; state unchanged | As expected | Pass |
| TC-TR-47 | FR-03, GR-06 | Error priority | rank 3 before 4: same account, over limit | Ahmet | transfer 1000.01 from 00001 to 00001 | ERR_SAME_ACCOUNT; state unchanged | As expected | Pass |
| TC-TR-48 | FR-03, GR-06 | Error priority | rank 3 before 4: disabled target, over limit | Ahmet | transfer 1000.01 from 00001 to 00003 | ERR_ACCOUNT_DISABLED; state unchanged | As expected | Pass |
| TC-TR-49 | FR-03, GR-06 | Error priority | rank 4 before 5: over limit and balance | Ahmet | transfer 1500.00 from 00001 to 00002 | ERR_TRANSFER_LIMIT; state unchanged | As expected | Pass |
| TC-TR-50 | FR-03, GR-06 | Error priority | same account before new-account lock | Ahmet; 00001 created in this session | transfer 1.00 from 00001 to 00001 | ERR_SAME_ACCOUNT; state unchanged | As expected | Pass |
| TC-TR-51 | FR-03, GR-06 | Error priority | disabled target before new-account lock | Ahmet; 00001 created in this session | transfer 1.00 from 00001 to 00003 | ERR_ACCOUNT_DISABLED; state unchanged | As expected | Pass |
| TC-TR-52 | FR-03, GR-06 | Error priority | source funds before target maximum | Ahmet; 00001 balance 1.00; 00002 balance 99999.99 | transfer 1.00 from 00001 to 00002 | ERR_INSUFFICIENT_FUNDS; state unchanged | As expected | Pass |
| TC-TR-53 | FR-03, GR-06 | Error priority | rank 5 before capacity | Ahmet; 00002 balance 99999.99; history full (2048) | transfer 1.00 from 00001 to 00002 | ERR_BALANCE_OVERFLOW; state unchanged | As expected | Pass |
| TC-TR-54 | FR-03, GR-06 | Robustness, gray box | non-zero limit total | Ahmet | transfer 100.00 from 00001 to 00002 | BANK_OK | As expected | Pass |
| TC-TR-55 | FR-03, GR-06 | Robustness, gray box | largest amount does not overflow the limit sum | Ahmet; after TC-TR-54 | transfer INT64_MAX from 00001 to 00002 | ERR_TRANSFER_LIMIT; state unchanged | As expected | Pass |
| TC-TR-56 | FR-03, GR-06 | Robustness, gray box | most negative amount | Ahmet; after TC-TR-54 | transfer INT64_MIN from 00001 to 00002 | ERR_INVALID_AMOUNT; state unchanged | As expected | Pass |
| TC-TR-57 | FR-03, GR-06 | Robustness, gray box | admin largest amount | Admin | transfer INT64_MAX from 00001 to 00002, owner Ahmet | ERR_INSUFFICIENT_FUNDS; state unchanged | As expected | Pass |
| TC-TR-58 | FR-03, GR-06 | Robustness, gray box | full history | Ahmet; history full (2048) | transfer 1.00 from 00001 to 00002 | ERR_CAPACITY_EXCEEDED; state unchanged | As expected | Pass |
| TC-TR-59 | FR-03, GR-06 | Robustness, gray box | source counter at its maximum | Ahmet; 00001 count INT_MAX | transfer 1.00 from 00001 to 00002 | ERR_CAPACITY_EXCEEDED; state unchanged | As expected | Pass |
| TC-TR-60 | FR-03, GR-06 | Robustness, gray box | target counter at its maximum | Ahmet; 00002 count INT_MAX | transfer 1.00 from 00001 to 00002 | ERR_CAPACITY_EXCEEDED; state unchanged | As expected | Pass |

## TC-PB: transaction_paybill in transactions.c

File `tests/unit/test_paybill.c`, level: unit.

| ID | Requirement | Technique | Objective | Preconditions | Inputs | Expected | Actual | Result |
|---|---|---|---|---|---|---|---|---|
| TC-PB-01 | FR-04 | EP | EC 50.00 | Ahmet | pay 50.00 to EC from 00001 | BANK_OK; 00001 = 1449.95, count 1 | As expected | Pass |
| TC-PB-02 | FR-04 | EP | one complete history record | Ahmet; after TC-PB-01 | State after TC-PB-01 | 1 history record; command CMD_PAYBILL; account_id 00001; target_id empty; owner empty; amount 50.00; company COMPANY_EC | As expected | Pass |
| TC-PB-03 | FR-04 | EP | only the EC total grows, without the fee | Ahmet; after TC-PB-02 | State after TC-PB-02 | totals EC 50.00, CQ 0.00, FI 0.00; withdrawn total 0.00; transferred total 0.00 | As expected | Pass |
| TC-PB-04 | FR-04 | EP | other accounts untouched | Ahmet; after TC-PB-03 | State after TC-PB-03 | 00002 = 300.00; 00002 count 0; 00004 = 1000.00; 00004 count 0 | As expected | Pass |
| TC-PB-05 | FR-04 | EP | CQ accepted | Ahmet; after TC-PB-04 | pay 10.00 to CQ from 00001 | BANK_OK; 00001 = 1439.90, count 2 | As expected | Pass |
| TC-PB-06 | FR-04 | EP | FI accepted | Ahmet; after TC-PB-05 | pay 20.00 to FI from 00001 | BANK_OK; 00001 = 1419.85, count 3 | As expected | Pass |
| TC-PB-07 | FR-04 | EP | each company has its own total and record | Ahmet; after TC-PB-06 | State after TC-PB-06 | totals EC 50.00, CQ 10.00, FI 20.00; 3 history records; record 2 company COMPANY_CQ; record 3 company COMPANY_FI | As expected | Pass |
| TC-PB-08 | FR-04 | EP | NP fee: 300.00 - 100.00 - 0.10 | Mehmet | pay 100.00 to EC from 00002 | BANK_OK; 00002 = 199.90, count 1 | As expected | Pass |
| TC-PB-09 | FR-04 | EP | smallest amount 0.01 | Ahmet | pay 0.01 to FI from 00001 | BANK_OK; 00001 = 1499.94, count 1 | As expected | Pass |
| TC-PB-10 | FR-04, GR-03, GR-05 | BVA | 2000.05 covers 2000.00 plus fee | Ahmet; 00001 balance 2000.05 | pay 2000.00 to EC from 00001 | BANK_OK; 00001 = 0.00, count 1 | As expected | Pass |
| TC-PB-11 | FR-04, GR-03, GR-05 | BVA | 2000.04 does not cover 2000.00 plus fee | Ahmet; 00001 balance 2000.04 | pay 2000.00 to EC from 00001 | ERR_INSUFFICIENT_FUNDS; state unchanged | As expected | Pass |
| TC-PB-12 | FR-04, GR-03, GR-05 | BVA | NP 100.09 does not cover 100.00 plus fee | Ahmet; 00004 balance 100.09 | pay 100.00 to CQ from 00004 | ERR_INSUFFICIENT_FUNDS; state unchanged | As expected | Pass |
| TC-PB-13 | FR-04, GR-04 | BVA | EC total 1999.99 | Ahmet, 00001 balance 10000.00 | pay 1999.99 to EC from 00001 | BANK_OK; 00001 = 7999.96, count 1 | As expected | Pass |
| TC-PB-14 | FR-04, GR-04 | BVA | EC total exactly 2000.00 | Ahmet, 00001 balance 10000.00; after TC-PB-13 | pay 0.01 to EC from 00001 | BANK_OK; 00001 = 7999.90, count 2 | As expected | Pass |
| TC-PB-15 | FR-04, GR-04 | BVA | EC total 2000.01 | Ahmet, 00001 balance 10000.00; after TC-PB-14 | pay 0.01 to EC from 00001 | ERR_PAYBILL_LIMIT; state unchanged | As expected | Pass |
| TC-PB-16 | FR-04, GR-04 | BVA | CQ limit is separate from EC | Ahmet, 00001 balance 10000.00; after TC-PB-14 | pay 2000.00 to CQ from 00001 | BANK_OK; 00001 = 5999.85, count 3 | As expected | Pass |
| TC-PB-17 | FR-04, GR-04 | BVA | FI limit is separate from EC and CQ | Ahmet, 00001 balance 10000.00; after TC-PB-16 | pay 2000.00 to FI from 00001 | BANK_OK; 00001 = 3999.80, count 4 | As expected | Pass |
| TC-PB-18 | FR-04, GR-04 | BVA | CQ total 2000.01 | Ahmet, 00001 balance 10000.00; after TC-PB-17 | pay 0.01 to CQ from 00001 | ERR_PAYBILL_LIMIT; state unchanged | As expected | Pass |
| TC-PB-19 | FR-04, GR-04 | BVA | FI total 2000.01 | Ahmet, 00001 balance 10000.00; after TC-PB-17 | pay 0.01 to FI from 00001 | ERR_PAYBILL_LIMIT; state unchanged | As expected | Pass |
| TC-PB-20 | FR-04, GR-04 | BVA | withdrawal limit is separate | Ahmet, 00001 balance 10000.00; after TC-PB-17 | withdraw 00001, 500.00 | BANK_OK | As expected | Pass |
| TC-PB-21 | FR-04, GR-04 | BVA | single 2000.01 | Ahmet, 00001 balance 10000.00 | pay 2000.01 to EC from 00001 | ERR_PAYBILL_LIMIT; state unchanged | As expected | Pass |
| TC-PB-22 | FR-04, GR-04 | BVA | first of two own accounts | Ahmet, 00001 balance 10000.00 | pay 1500.00 to EC from 00001 | BANK_OK; 00001 = 8499.95, count 1 | As expected | Pass |
| TC-PB-23 | FR-04, GR-04 | BVA | company limit is shared by own accounts | Ahmet, 00001 balance 10000.00; after TC-PB-22 | pay 500.01 to EC from 00004 | ERR_PAYBILL_LIMIT; state unchanged | As expected | Pass |
| TC-PB-24 | FR-04, GR-04 | BVA | rejection does not use up the shared limit | Ahmet, 00001 balance 10000.00; after TC-PB-22 | pay 500.00 to EC from 00004 | BANK_OK; 00004 = 499.90, count 1 | As expected | Pass |
| TC-PB-25 | FR-04, GR-04, GR-05 | EP | admin exempt from limit, SP fee charged | Admin; 00001 balance 10000.00 | pay 2000.01 to EC from 00001, owner Ahmet | BANK_OK; 00001 = 7999.94, count 1 | As expected | Pass |
| TC-PB-26 | FR-04, GR-04, GR-05 | EP | admin exempt from cumulative limit | Admin; 00001 balance 10000.00; after TC-PB-25 | pay 2000.01 to EC from 00001, owner Ahmet | BANK_OK; 00001 = 5999.88, count 2 | As expected | Pass |
| TC-PB-27 | FR-04, GR-04, GR-05 | EP | admin pays NP fee | Admin; 00001 balance 10000.00; after TC-PB-26 | pay 100.00 to FI from 00002, owner Mehmet | BANK_OK; 00002 = 199.90, count 1 | As expected | Pass |
| TC-PB-28 | FR-04, GR-04, GR-05 | EP | admin owner mismatch | Admin; 00001 balance 10000.00; after TC-PB-27 | pay 1.00 to EC from 00001, owner Mehmet | ERR_OWNER_MISMATCH; state unchanged | As expected | Pass |
| TC-PB-29 | FR-04, GR-04, GR-05 | EP | admin still bound by balance | Admin; 00001 balance 10000.00; after TC-PB-27 | pay 199.81 to EC from 00002, owner Mehmet | ERR_INSUFFICIENT_FUNDS; state unchanged | As expected | Pass |
| TC-PB-30 | FR-04, GR-01, GR-02 | EP | malformed account | Ahmet | pay 1.00 to EC from 12X45 | ERR_INVALID_ACCOUNT_ID; state unchanged | As expected | Pass |
| TC-PB-31 | FR-04, GR-01, GR-02 | EP | no valid company | Ahmet | pay 1.00 to NONE from 00001 | ERR_INVALID_COMPANY; state unchanged | As expected | Pass |
| TC-PB-32 | FR-04, GR-01, GR-02 | EP | value outside the company list | Ahmet | pay 1.00 to value 4 from 00001 | ERR_INVALID_COMPANY; state unchanged | As expected | Pass |
| TC-PB-33 | FR-04, GR-01, GR-02 | EP | zero amount | Ahmet | pay 0.00 to EC from 00001 | ERR_INVALID_AMOUNT; state unchanged | As expected | Pass |
| TC-PB-34 | FR-04, GR-01, GR-02 | EP | negative amount | Ahmet | pay -0.01 to EC from 00001 | ERR_INVALID_AMOUNT; state unchanged | As expected | Pass |
| TC-PB-35 | FR-04, GR-01, GR-02 | EP | admin empty owner | Admin | pay 1.00 to EC from 00001, owner empty | ERR_INVALID_OWNER_NAME; state unchanged | As expected | Pass |
| TC-PB-36 | FR-04, GR-03 | EP | unknown account | Ahmet | pay 1.00 to EC from 00009 | ERR_ACCOUNT_NOT_FOUND; state unchanged | As expected | Pass |
| TC-PB-37 | FR-04, GR-03 | EP | another customer's account | Ahmet | pay 1.00 to EC from 00002 | ERR_UNAUTHORIZED; state unchanged | As expected | Pass |
| TC-PB-38 | FR-04, GR-03 | EP | own disabled account | Ahmet | pay 1.00 to EC from 00005 | ERR_ACCOUNT_DISABLED; state unchanged | As expected | Pass |
| TC-PB-39 | FR-04, GR-03 | EP | account created in this session | Ahmet; 00001 created in this session | pay 1.00 to EC from 00001 | ERR_NEW_ACCOUNT_LOCKED; state unchanged | As expected | Pass |
| TC-PB-40 | FR-04, GR-06 | Error priority | rank 1 before 2: mismatch, bad company | Admin | pay 0.00 to NONE from 00001, owner Mehmet | ERR_OWNER_MISMATCH; state unchanged | As expected | Pass |
| TC-PB-41 | FR-04, GR-06 | Error priority | prompt order: bad owner, bad company | Admin | pay 0.00 to NONE from 00001, owner empty | ERR_INVALID_OWNER_NAME; state unchanged | As expected | Pass |
| TC-PB-42 | FR-04, GR-06 | Error priority | prompt order: bad company, bad amount | Admin | pay 0.00 to NONE from 00001, owner Ahmet | ERR_INVALID_COMPANY; state unchanged | As expected | Pass |
| TC-PB-43 | FR-04, GR-06 | Error priority | rank 2 before 3: bad company, unknown account | Ahmet | pay 1.00 to NONE from 00009 | ERR_INVALID_COMPANY; state unchanged | As expected | Pass |
| TC-PB-44 | FR-04, GR-06 | Error priority | rank 2 before 3: bad amount, disabled | Ahmet | pay 0.00 to EC from 00005 | ERR_INVALID_AMOUNT; state unchanged | As expected | Pass |
| TC-PB-45 | FR-04, GR-06 | Error priority | rank 3 before 4: disabled, over limit | Ahmet | pay 2000.01 to EC from 00005 | ERR_ACCOUNT_DISABLED; state unchanged | As expected | Pass |
| TC-PB-46 | FR-04, GR-06 | Error priority | rank 4 before 5: over limit and balance | Ahmet | pay 2000.01 to EC from 00001 | ERR_PAYBILL_LIMIT; state unchanged | As expected | Pass |
| TC-PB-47 | FR-04, GR-06 | Error priority | rank 5 before capacity | Ahmet; 00001 balance 1.00; history full (2048) | pay 1.00 to EC from 00001 | ERR_INSUFFICIENT_FUNDS; state unchanged | As expected | Pass |
| TC-PB-48 | FR-04, GR-06 | Robustness, gray box | non-zero limit total | Ahmet | pay 100.00 to EC from 00001 | BANK_OK; 00001 = 1399.95, count 1 | As expected | Pass |
| TC-PB-49 | FR-04, GR-06 | Robustness, gray box | largest amount does not overflow the limit sum | Ahmet; after TC-PB-48 | pay INT64_MAX to EC from 00001 | ERR_PAYBILL_LIMIT; state unchanged | As expected | Pass |
| TC-PB-50 | FR-04, GR-06 | Robustness, gray box | most negative amount | Ahmet; after TC-PB-48 | pay INT64_MIN to EC from 00001 | ERR_INVALID_AMOUNT; state unchanged | As expected | Pass |
| TC-PB-51 | FR-04, GR-06 | Robustness, gray box | admin largest amount | Admin | pay INT64_MAX to EC from 00001, owner Ahmet | ERR_INSUFFICIENT_FUNDS; state unchanged | As expected | Pass |
| TC-PB-52 | FR-04, GR-06 | Robustness, gray box | full history | Ahmet; history full (2048) | pay 1.00 to EC from 00001 | ERR_CAPACITY_EXCEEDED; state unchanged | As expected | Pass |
| TC-PB-53 | FR-04, GR-06 | Robustness, gray box | account counter at its maximum | Ahmet; 00001 count INT_MAX | pay 1.00 to EC from 00001 | ERR_CAPACITY_EXCEEDED; state unchanged | As expected | Pass |
| TC-PB-54 | FR-04, FR-02, FR-03 | Scenario | specification 4.3 command results | Ahmet | withdraw 00001, 200.00; withdraw 00001, 300.01; transfer 00001, 00002, 100.00; paybill 00001, COMPANY_EC, 50.00 | BANK_OK; ERR_WITHDRAWAL_LIMIT; BANK_OK; BANK_OK | As expected | Pass |
| TC-PB-55 | FR-04, FR-02, FR-03 | Scenario | specification 4.3 final accounts | Ahmet; after TC-PB-54 | State after TC-PB-54 | 00001 = 1149.85; 00001 count 3; 00002 = 400.00; 00002 count 1; 00003 = 50.00; 00003 count 0 | As expected | Pass |
| TC-PB-56 | FR-04, FR-02, FR-03 | Scenario | specification 4.3 history order | Ahmet; after TC-PB-55 | State after TC-PB-55 | 3 history records; record 1 command CMD_WITHDRAWAL; record 2 command CMD_TRANSFER; record 3 command CMD_PAYBILL | As expected | Pass |

## TC-FI: file_io.c with CSV files

File `tests/unit/test_file_io.c`, level: integration.

| ID | Test function | Requirement | Technique | Objective | Preconditions | Inputs | Expected | Actual | Result |
|---|---|---|---|---|---|---|---|---|---|
| TC-FI-01 | `test_load_missing_file` | FS-01 | EP | File does not exist | No file | load | ERR_FILE_MISSING; no file is created | As expected | Pass |
| TC-FI-02 | `test_load_corrupt_files` | FS-01, GR-01, GR-02 | EP | One fixture for each kind of bad record | Nine files `accounts_bad_*`, `missing_col`, `extra_col`, `duplicate_id` | load each file | ERR_FILE_CORRUPT; no accounts, file byte-identical | As expected | Pass |
| TC-FI-03 | `test_load_empty_zero_records` | FS-01 | Loop, zero iterations | Header only | accounts_empty.csv | load | BANK_OK; 0 accounts | As expected | Pass |
| TC-FI-04 | `test_load_one_record` | FS-01 | Loop, one iteration | One record | accounts_one.csv | load | BANK_OK; all six fields of 00001 | As expected | Pass |
| TC-FI-05 | `test_load_two_records` | FS-01 | Loop, two iterations | Two records | accounts_two.csv | load | BANK_OK; all fields of both accounts | As expected | Pass |
| TC-FI-06 | `test_load_many_records_with_utf8` | FS-01, GR-01 | Loop, many iterations | Six records, Turkish name | accounts_many.csv | load | BANK_OK; 6 accounts with the listed values | As expected | Pass |
| TC-FI-07 | `test_save_sorts_accounts_ascending` | FS-01 | EP | Order of the saved accounts | Accounts 00050, 00002, 00999, 00010 | save | File equals the expected text, ascending numbers | As expected | Pass |
| TC-FI-08 | `test_save_empty_transactions_header_only` | FS-03 | Loop, zero iterations | No accepted changes | One account, no history | save | Header only | As expected | Pass |
| TC-FI-09 | `test_save_all_transaction_types_in_order` | FS-03 | EP, all values | All eight record types | Eight records | save | File equals the expected eight rows | As expected | Pass |
| TC-FI-10 | `test_save_and_reload_round_trip` | FS-01 | Integration | Save, then load | Accounts 00099, 00001, 00012 | save, load | All fields equal the saved values | As expected | Pass |

## TC-RV: deposit.c and file_io.c, review of Person 1's modules

File `tests/unit/test_review_person1.c`, level: unit, integration.

| ID | Requirement | Technique | Objective | Preconditions | Inputs | Expected | Actual | Result |
|---|---|---|---|---|---|---|---|---|
| TC-RV-01 | FR-05, GR-06 | BVA, gray box | Deposit up to the largest transaction count | Ahmet; 00001 count 2147483646 | deposit 10.00 to 00001 | BANK_OK; count 2147483647 | As expected | Pass |
| TC-RV-02 | FR-05, GR-06 | BVA, defect RV-1 | Deposit beyond the largest transaction count | Ahmet; 00001 count 2147483647 | deposit 10.00 to 00001 | ERR_CAPACITY_EXCEEDED; state unchanged | As expected | Pass |
| TC-RV-03 | FR-10 | Integration | Setup of the save failure | Old history file; accounts path is a directory | deposit 10.00 to 00001 | BANK_OK | As expected | Pass |
| TC-RV-04 | FR-10 | Integration | A failed save is reported | After TC-RV-03 | save | ERR_FILE_WRITE | As expected | Pass |
| TC-RV-05 | FR-10, FS-03 | Integration, defect RV-2 | A failed save keeps the old history | After TC-RV-04 | read the history file | File equals the old history | As expected | Pass |
| TC-RV-06 | FR-10 | Integration | A failed save leaves no temporary files | After TC-RV-04 | look for the .tmp files | No .tmp files | As expected | Pass |
| TC-RV-07 | FS-01 | BVA | Exactly 1024 accounts | File with 1024 accounts | load | BANK_OK; 1024 accounts, last number 01024 | As expected | Pass |
| TC-RV-08 | FS-01, GR-06 | BVA | 1025 accounts | File with 1025 accounts | load | ERR_CAPACITY_EXCEEDED; no account kept | As expected | Pass |

## TC-SM: whole program, monetary commands

File `tests/system/test_monetary_commands.py`, level: system, acceptance.

| ID | Requirement | Technique | Objective | Preconditions | Inputs | Expected | Actual | Result |
|---|---|---|---|---|---|---|---|---|
| TC-SM-01 | FR-01 to FR-04, FR-10, GR-04, GR-05, FS-01 to FS-03 | Scenario, acceptance | Specification 4.3 session: full console, both files, status | Session of Ahmet | withdraw 200.00; withdraw 300.01; transfer 100.00 to 00002; pay EC 50.00; logout | Full console as specified; 00001 = 1149.85 count 3, 00002 = 400.00 count 1; three history rows; status 0 | As expected | Pass |
| TC-SM-02 | FR-02 to FR-04 | EP | The same session with CRLF input | Session of Ahmet | The input of TC-SM-01 with CRLF | Same console and files | As expected | Pass |
| TC-SM-03 | FR-02, GR-04, GR-05, GR-06 | BVA, acceptance | Specification 8.1 example TC-W02: 200.00 then 300.01 | Session of Ahmet | withdraw 200.00; withdraw 300.01 | ERR_WITHDRAWAL_LIMIT; 00001 = 1299.95 count 1; one history row | As expected | Pass |
| TC-SM-04 | FR-10, GR-04, FS-01, FS-03 | State transition | Next session reloads balances, resets limits and history | Two runs, session of Ahmet | withdraw 500.00 in each run | 999.95, then 499.90 count 2; history of the second run only | As expected | Pass |
| TC-SM-05 | FR-01 to FR-04, GR-04, GR-05 | Scenario, acceptance | Admin session: owner prompts, limit exemption, plan fees | Admin session | withdraw 500.01 from 00001; transfer 100 from 00002 to 00001; pay FI 0.5 from 00002 | Full console; 00001 = 1099.94 count 2, 00002 = 199.30 count 2; three history rows | As expected | Pass |
| TC-SM-06 | FR-10 | EP | Input ends at the menu or a prompt: status 1, files byte-identical | One accepted withdrawal | Input ends at the menu or at each prompt, 25 cases | ERR_EOF_ABORT; status 1; both files byte-identical | As expected | Pass |
| TC-SM-07 | FR-02, GR-04 | BVA | Withdrawal total 499.99, 500.00, then 500.01 | Session of Ahmet | withdraw 499.99; 0.01; 0.01 | Accepted twice, then ERR_WITHDRAWAL_LIMIT | As expected | Pass |
| TC-SM-08 | FR-03, GR-04 | BVA | Transfer total 999.99, 1000.00, then 1000.01 | Session of Ahmet | transfer 999.99; 0.01; 0.01 | Accepted twice, then ERR_TRANSFER_LIMIT | As expected | Pass |
| TC-SM-09 | FR-04, GR-04 | BVA | Bill limit of 2000.00 is separate for each company | 00001 starts at 9000.00 | pay EC 2000.00; EC 0.01; CQ 2000.00; FI 2000.00 | Accepted, ERR_PAYBILL_LIMIT, accepted, accepted; 2999.85 | As expected | Pass |
| TC-SM-10 | FR-02, GR-04 | BVA | Two accounts of one owner share the withdrawal limit | Also 00004 of Ahmet, 1000.00 NP | withdraw 300.00 from 00001; 200.01 and 200.00 from 00004 | Accepted, ERR_WITHDRAWAL_LIMIT, accepted | As expected | Pass |
| TC-SM-11 | FR-02, GR-03, GR-05 | BVA | 500.05 is just enough to withdraw 500.00, 500.04 is not | 00001 starts at 500.05 or 500.04 | withdraw 500.00 | Balance 0.00 TL; ERR_INSUFFICIENT_FUNDS | As expected | Pass |
| TC-SM-12 | FR-03, GR-03 | BVA | Target may reach 99999.99 but not 100000.00 | 00002 starts at 99900.00 | transfer 99.99; transfer 100.00 | 00002 = 99999.99; ERR_BALANCE_OVERFLOW | As expected | Pass |
| TC-SM-13 | GR-01, GR-02, GR-06, FR-04 | EP, robustness | Malformed input | Session of Ahmet | Three bad account numbers, two bad companies, 13 bad amounts | The matching format error; files unchanged, header only | As expected | Pass |
| TC-SM-14 | FR-02 to FR-04, GR-03, GR-06 | EP | Account does not exist, is disabled, foreign or identical | Session of Ahmet, admin session | Unknown, disabled, identical, foreign account; wrong owner; nine cases | The matching error; files unchanged, header only | As expected | Pass |
| TC-SM-15 | GR-02, GR-06 | Robustness | Amounts too large for the program are rejected safely | Session of Ahmet, admin session | A 200-digit amount for each command | Limit errors in standard mode, ERR_INSUFFICIENT_FUNDS for admin; files unchanged | As expected | Pass |
| TC-SM-16 | GR-06 | Error priority | Error priority of docs/error-priority.md (EX-07) | Session of Ahmet, admin session | Five requests that break two rules | The error of the higher rank | As expected | Pass |
| TC-SM-17 | FR-01 | EP | No monetary command before login, by number or by name | No session | Eight selections before login, by number and name | "Invalid selection. Try again."; files byte-identical | As expected | Pass |
| TC-SM-18 | FR-06 | EP | An account created in this session is locked | Admin session | create 00010; withdraw from it; transfer to it; pay from it | ERR_NEW_ACCOUNT_LOCKED three times; only the `create` row | As expected | Pass |

## TC-DC: whole program, deposit

File `tests/system/test_deposit_cli.py`, level: system.

| ID | Test function | Requirement | Technique | Objective | Preconditions | Inputs | Expected | Actual | Result |
|---|---|---|---|---|---|---|---|---|---|
| TC-DC-01 | `test_ex08_successful_deposit` | FR-05, FS-01, FS-03 | Scenario | Full console and both files | Session of Ahmet | 4, 00001, 100.00; logout | Balance 1599.95 TL; count 1; one `deposit` row | As expected | Pass |
| TC-DC-02 | `test_ex08_crlf_input` | FR-05 | EP | Input lines end with CRLF | Session of Ahmet | 4, 00001, 100.00; logout | Same result as DC-01 | As expected | Pass |
| TC-DC-03 | `test_ex06d_zero_amount_rejected` | FR-05, GR-02 | BVA | Zero amount | Session of Ahmet | 4, 00001, 0 | ERR_INVALID_AMOUNT; files unchanged, header only | As expected | Pass |
| TC-DC-04 | `test_ex06i_balance_overflow_rejected` | FR-05, GR-03 | BVA | New balance 100000.00 | Session of Ahmet | 4, 00001, 98500.05 | ERR_BALANCE_OVERFLOW; files unchanged, header only | As expected | Pass |
| TC-DC-05 | `test_sp_lower_boundary` | FR-05, GR-05 | BVA | SP fee at balance 0.00 | 00001 starts at 0.00 | 0.04; 0.05 | ERR_INSUFFICIENT_FUNDS; balance 0.00 TL, count 1 | As expected | Pass |
| TC-DC-06 | `test_sp_upper_boundary` | FR-05, GR-03 | BVA | Largest balance | 00001 starts at 99000.00 | 1000.05; 1000.04 | ERR_BALANCE_OVERFLOW; balance 99999.99 TL | As expected | Pass |
| TC-DC-07 | `test_np_fee_lower_boundary` | FR-05, GR-05 | BVA | NP fee at balance 0.00 | 00002 starts at 0.00 | 0.09; 0.10 | ERR_INSUFFICIENT_FUNDS; balance 0.00 TL, count 1 | As expected | Pass |
| TC-DC-08 | `test_admin_deposit_prompts_and_messages` | FR-05, GR-05 | EP | Admin prompts and two rejections | Admin session | 00001 Ahmet 25.5; 00001 Mehmet 10.00; 00003 Ayse 10.00 | Balance 1525.45 TL; ERR_OWNER_MISMATCH; ERR_ACCOUNT_DISABLED | As expected | Pass |
| TC-DC-09 | `test_deposit_locked_new_account` | FR-06 | EP | Account created in this session | Admin; 00010 created | 4, 00010, Zeynep Kaya, 10.00 | ERR_NEW_ACCOUNT_LOCKED; only the `create` row | As expected | Pass |
| TC-DC-10 | `test_deposit_auth_priority_and_huge_amount` | GR-06, GR-02 | Error priority, robustness | Priority and a 200-digit amount | Session of Ahmet, admin session | Other's account; mismatch and abc; unknown and abc; unknown; 200 digits | UNAUTHORIZED; OWNER_MISMATCH; INVALID_AMOUNT; ACCOUNT_NOT_FOUND; BALANCE_OVERFLOW | As expected | Pass |
| TC-DC-11 | `test_invalid_selection_before_login` | FR-01 | EP | Command before login | No session | deposit | "Invalid selection. Try again."; status 0 | As expected | Pass |
| TC-DC-12 | `test_exit_before_login` | FR-01, FR-10 | EP | Exit without login | No session | 0 | Both files byte-identical; status 0 | As expected | Pass |
| TC-DC-13 | `test_eof_during_deposit_discards_changes` | FR-10 | EP | End of input at each deposit prompt | One accepted deposit, then a second one begins | Input ends at a prompt, four cases | ERR_EOF_ABORT; status 1; both files byte-identical | As expected | Pass |

## TC-MN: whole program, menu

File `tests/system/test_menu_navigation.py`, level: system.

| ID | Test function | Requirement | Technique | Objective | Preconditions | Inputs | Expected | Actual | Result |
|---|---|---|---|---|---|---|---|---|---|
| TC-MN-01 | `test_banner_and_pre_login_menu_shown_first` | FR-01 | EP | First screen | Default accounts | 0 | Banner and login menu; status 0 | As expected | Pass |
| TC-MN-02 | `test_pre_login_invalid_selection_repeats_menu` | FR-01, GR-06 | EP | Unknown selection | Default accounts | 9; 0 | "Invalid selection. Try again.", menu shown twice; status 0 | As expected | Pass |
| TC-MN-03 | `test_pre_login_exit_is_clean` | FR-01 | EP | Exit before login | Default accounts | 0 | No login prompt; status 0 | As expected | Pass |
| TC-MN-04 | `test_pre_login_numeric_one_starts_login` | FR-01 | EP | Login by number | Default accounts | 1, standard, Ahmet; 0 | Login confirmed; status 0 | As expected | Pass |
| TC-MN-05 | `test_pre_login_eof_exits_cleanly` | FR-10 | EP | End of input before login | Default accounts | No input | No error; status 0 | As expected | Pass |
| TC-MN-06 | `test_standard_menu_numeric_one_routes_to_withdrawal` | FR-02 | EP | Withdrawal by number | Session of Ahmet | 1, 00001, 10.00 | Balance 1489.95 TL | As expected | Pass |
| TC-MN-07 | `test_standard_menu_admin_only_number_is_invalid_command` | GR-06 | EP | Admin number in standard mode | Session of Ahmet | 5 | ERR_INVALID_COMMAND | As expected | Pass |
| TC-MN-08 | `test_standard_menu_admin_only_name_is_unauthorized` | FR-06, GR-06 | EP | Admin name in standard mode | Session of Ahmet | create | ERR_UNAUTHORIZED | As expected | Pass |
| TC-MN-09 | `test_admin_menu_numeric_five_routes_to_create` | FR-06 | EP | Create by number | Admin session | 5, 00010, Zeynep Kaya, 0 | Account 00010 created, plan SP, balance 0.00 TL | As expected | Pass |
| TC-MN-10 | `test_name_input_still_works_at_post_login_menu` | FR-02 | EP | Withdrawal by name | Session of Ahmet | withdrawal, 00001, 10.00 | Balance 1489.95 TL | As expected | Pass |
| TC-MN-11 | `test_post_login_eof_at_select_aborts` | FR-10 | EP | End of input at the menu | Session of Ahmet | End of input | ERR_EOF_ABORT; status 1 | As expected | Pass |
| TC-MN-12 | `test_post_login_eof_leaves_files_untouched` | FR-10 | EP | Files after an aborted session | Session of Ahmet | End of input | Both files unchanged | As expected | Pass |
