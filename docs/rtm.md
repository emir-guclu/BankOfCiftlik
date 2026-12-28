# Requirements Traceability Matrix (RTM)

Maps each requirement and its testable rules to test cases (specification section 5.2).
The test case IDs are explained in [test-cases.md](test-cases.md), which gives the inputs,
the expected and the actual result of each test and, for tests without an ID in the code,
the name of the test function.

## Result

| Measure | Result |
|---|---|
| Requirements exercised | 19 of 19 |
| Testable rules exercised | 82 of 82 |
| Rules with at least one test in `make test` | 81 of 82 |
| Test cases passed | 374 |
| Test cases failed | 0 |

A failing test would still exercise its rule, so passes and failures are counted
separately from the rules.

**Gap.** GR-05.4 (all other commands are free) has no test in `make test`.
It is exercised by the recorded session EV-02 and by the fuzz test, which compares all
balances with its own model.

**Weaker evidence.** The console handlers of delete, disable and changeplan are not run by
the system tests. Their rules are tested by unit tests, and through the console only by the
fuzz test and by session EV-02.

## Requirements

"Test cases" counts the cases in [test-cases.md](test-cases.md) that name the requirement.
A case can belong to several requirements.

| Requirement | Owner | Rules | Exercised | Test cases | Passed | Failed |
|---|---|---|---|---|---|---|
| FR-01 Login | Person 2 | 9 | 9 | 29 | 29 | 0 |
| FR-02 withdrawal | Person 3 | 3 | 3 | 68 | 68 | 0 |
| FR-03 transfer | Person 3 | 4 | 4 | 69 | 69 | 0 |
| FR-04 paybill | Person 3 | 2 | 2 | 67 | 67 | 0 |
| FR-05 deposit | Person 1 | 2 | 2 | 15 | 15 | 0 |
| FR-06 create | Person 2 | 4 | 4 | 23 | 23 | 0 |
| FR-07 delete | Person 2 | 4 | 4 | 12 | 12 | 0 |
| FR-08 disable | Person 2 | 4 | 4 | 9 | 9 | 0 |
| FR-09 changeplan | Person 2 | 4 | 4 | 10 | 10 | 0 |
| FR-10 Logout and end of input | Person 2 | 4 | 4 | 15 | 15 | 0 |
| GR-01 Accounts | Person 1 | 6 | 6 | 37 | 37 | 0 |
| GR-02 Money | Person 1 | 5 | 5 | 30 | 30 | 0 |
| GR-03 Balances | Person 3 | 4 | 4 | 62 | 62 | 0 |
| GR-04 Session limits | Person 2 | 7 | 7 | 70 | 70 | 0 |
| GR-05 Fees | Person 3 | 5 | 5 | 46 | 46 | 0 |
| GR-06 Rejection | All three | 5 | 5 | 90 | 90 | 0 |
| FS-01 accounts.csv | Person 1 | 4 | 4 | 17 | 17 | 0 |
| FS-02 Transaction counts | Person 3 | 3 | 3 | 15 | 15 | 0 |
| FS-03 transactions.csv | Person 1 | 3 | 3 | 14 | 14 | 0 |

## Testable rules

Positive tests show that a permitted request is accepted, negative tests that a request
breaking the rule is rejected. A dash means that the rule has only one of the two sides, or
that the other side belongs to another rule. The tests are selected examples, not a complete
list. EV-01 to EV-08 are recorded sessions in [evidence/](evidence/README.md), "fuzz" is the
test in [fuzz-report.md](fuzz-report.md).

| Rule | Description | Positive tests | Negative tests |
|---|---|---|---|
| FR-01.1 | Login loads the accounts and starts a standard or an admin session | TC-SS-08, TC-SS-12, TC-MN-04 | TC-SS-13 |
| FR-01.2 | Every other command before login is rejected, including logout | TC-SS-03 | TC-SS-03, TC-SM-17, TC-DC-11 |
| FR-01.3 | A failed first login leaves the user logged out | - | TC-SS-09, TC-SR-02, EV-03 |
| FR-01.4 | A second login is rejected and the session continues | - | TC-SS-04, TC-SS-14, EV-03 |
| FR-01.5 | A standard user needs an exact name with at least one active account | TC-SS-08, TC-SR-01, TC-SR-03 | TC-SS-09, TC-SS-10, TC-SS-11, TC-SR-02 |
| FR-01.6 | A standard user operates only on own accounts | TC-SS-20 | TC-SS-21, TC-WD-33, TC-TR-37, TC-PB-37, TC-SM-14 |
| FR-01.7 | Accounts with identical owner names belong to one customer | TC-WD-17, TC-WD-19, TC-SM-10, TC-SR-03 | TC-WD-18 |
| FR-01.8 | An administrator logs in without a password and may use any eligible account | TC-SS-12, TC-SM-05 | - |
| FR-01.9 | Monetary commands of an administrator need the owner of the initiating account | TC-SS-17, TC-WD-20, TC-TR-23, TC-PB-25, TC-DC-08 | TC-SS-18, TC-WD-23, TC-WD-24, TC-TR-25, TC-PB-28 |
| FR-02.1 | A withdrawal deducts the amount and the fee | TC-WD-01, TC-WD-05, TC-WD-06, TC-MN-06, TC-SM-01 | TC-WD-08 |
| FR-02.2 | Only the chosen account changes | TC-WD-04 | - |
| FR-02.3 | Unknown, malformed and disabled accounts are rejected | - | TC-WD-26, TC-WD-27, TC-WD-28, TC-WD-32, TC-WD-34, TC-WD-35 |
| FR-03.1 | A transfer debits the amount and the fee and credits the full amount | TC-TR-01, TC-TR-05, TC-TR-06, TC-SM-01 | TC-TR-09 |
| FR-03.2 | Source and target must be different | - | TC-TR-36, TC-SM-14 |
| FR-03.3 | Transfers may credit any other active account | TC-TR-01, TC-TR-21 | TC-TR-33, TC-TR-35 |
| FR-03.4 | A rejected transfer changes neither account | - | TC-TR-12, TC-TR-52, TC-CORE-32, TC-CORE-34 |
| FR-04.1 | A bill payment deducts the amount and the fee | TC-PB-01, TC-PB-08, TC-PB-09, TC-SM-01 | TC-PB-11 |
| FR-04.2 | EC, CQ and FI are accepted, everything else is rejected | TC-VL-06, TC-PB-01, TC-PB-05, TC-PB-06 | TC-VL-07, TC-PB-31, TC-PB-32, TC-SM-13 |
| FR-05.1 | A deposit credits the amount and deducts the fee | TC-DP-03, TC-DP-04, TC-DC-01 | TC-DP-01, TC-DP-02 |
| FR-05.2 | A deposit has no session limit, only the balance range | TC-DC-06, TC-DP-02 | TC-DC-04 |
| FR-06.1 | Create needs a unique number, an owner name and an initial balance | TC-CR-01, TC-MN-09 | TC-CR-02, TC-CR-03, TC-CR-04, TC-CR-05 |
| FR-06.2 | A new account is active and on plan SP | TC-CR-01, TC-MN-09 | - |
| FR-06.3 | A new account is locked until the next session | TC-WD-01 | TC-WD-36, TC-TR-38, TC-TR-39, TC-PB-39, TC-DL-07, TC-DS-05, TC-CP-06, TC-SM-18, TC-DC-09 |
| FR-06.4 | Create is rejected in standard mode | TC-SS-06 | TC-SS-05, TC-MN-08 |
| FR-07.1 | Delete removes an active or a disabled account | TC-DL-01, TC-DL-02, EV-02 | TC-DL-03 |
| FR-07.2 | A deleted number cannot be used again in the session | TC-CR-07 | TC-CR-06, TC-DL-10, EV-02 |
| FR-07.3 | Delete needs the matching owner name | TC-DL-01 | TC-DL-04, TC-DL-06 |
| FR-07.4 | Delete is rejected in standard mode | TC-SS-06 | TC-SS-05 |
| FR-08.1 | Disable changes an active account to disabled | TC-DS-01, EV-02 | TC-DS-02, TC-DS-03 |
| FR-08.2 | A disabled account can be deleted | TC-DS-09 | - |
| FR-08.3 | Disable needs the matching owner name | TC-DS-01 | TC-DS-04, TC-DS-08 |
| FR-08.4 | Disable is rejected in standard mode | TC-SS-06 | TC-SS-05 |
| FR-09.1 | Changeplan changes an active SP account to NP | TC-CP-01, EV-02 | TC-CP-03, TC-CP-04 |
| FR-09.2 | A repeated change is rejected | - | TC-CP-02, TC-CP-10, EV-02 |
| FR-09.3 | Changeplan needs the matching owner name | TC-CP-01 | TC-CP-05, TC-CP-09 |
| FR-09.4 | Changeplan is rejected in standard mode | TC-SS-06 | TC-SS-05 |
| FR-10.1 | Logout saves both files and ends the program | TC-SS-15, TC-SM-01, TC-DC-01 | TC-RV-04, EV-07 |
| FR-10.2 | Logout clears the session counters | TC-SS-15, TC-SR-06, TC-SM-04 | - |
| FR-10.3 | Input that ends early is reported, the files stay untouched | - | TC-SS-16, TC-SM-06, TC-DC-13, TC-MN-11, TC-MN-12 |
| FR-10.4 | A failed save changes neither file | - | TC-RV-05, TC-RV-06, EV-07 |
| GR-01.1 | Account numbers have five digits from 00001 to 99999 | TC-VL-01 | TC-VL-02, TC-DP-05, TC-SM-13 |
| GR-01.2 | Leading zeros are preserved | TC-FI-04, TC-FI-07, TC-FI-10 | - |
| GR-01.3 | Owner names have 1 to 20 characters | TC-VL-03, TC-SR-01 | TC-VL-04, TC-SR-02 |
| GR-01.4 | Owner names need a non-space character, inner spaces are allowed | TC-VL-03 | TC-VL-04, TC-SS-11 |
| GR-01.5 | Commas, double quotes and line breaks are rejected in names | TC-VL-03 | TC-VL-05 |
| GR-01.6 | Names are compared exactly, including case | TC-SS-08 | TC-SS-09, TC-DP-04, TC-WD-24 |
| GR-02.1 | Amounts are digits with an optional point and one or two digits | TC-VL-08 | TC-VL-10, TC-SM-13 |
| GR-02.2 | Money is stored as integer kurus | TC-VL-08, TC-VL-11 | - |
| GR-02.3 | Monetary commands need a positive amount | TC-WD-06, TC-TR-06, TC-PB-09 | TC-VL-09, TC-WD-29, TC-WD-30, TC-TR-29, TC-TR-30, TC-PB-33, TC-PB-34, TC-DC-03 |
| GR-02.4 | An initial balance may be zero | TC-VL-09, TC-CR-01 | - |
| GR-02.5 | Amounts too large for the program are rejected safely | TC-VL-11, TC-VL-12 | TC-WD-49, TC-TR-55, TC-PB-49, TC-CR-12, TC-SM-15, TC-DC-10 |
| GR-03.1 | Only active accounts send or receive money | TC-CORE-23 | TC-CORE-24, TC-WD-34, TC-TR-34, TC-TR-35, TC-PB-38, TC-DP-04 |
| GR-03.2 | Accepted changes are available in the same session | TC-TR-07 | - |
| GR-03.3 | No balance falls below 0.00 | TC-WD-07, TC-TR-08, TC-PB-10, TC-SM-11, TC-CORE-07 | TC-WD-08, TC-TR-09, TC-PB-11, TC-CORE-08, TC-DP-01 |
| GR-03.4 | No balance exceeds 99999.99, including the initial balance | TC-TR-11, TC-DP-02, TC-CR-09, TC-SM-12, TC-CORE-12 | TC-TR-12, TC-CR-08, TC-CORE-13, TC-DC-06 |
| GR-04.1 | Withdrawals are limited to 500.00 in one session | TC-LM-01, TC-LM-03, TC-WD-11, TC-SM-07 | TC-LM-02, TC-WD-12, TC-WD-13, TC-WD-15, TC-SM-03 |
| GR-04.2 | Transfers are limited to 1000.00 in one session | TC-LM-05, TC-LM-08, TC-TR-14, TC-SM-08 | TC-LM-06, TC-TR-15, TC-TR-17 |
| GR-04.3 | Bill payments are limited to 2000.00 for each company separately | TC-LM-09, TC-PB-14, TC-PB-16, TC-PB-17, TC-SM-09 | TC-PB-15, TC-PB-18, TC-PB-19, TC-LM-10 |
| GR-04.4 | All accounts of the customer share a limit | TC-WD-19, TC-TR-20, TC-PB-24, TC-SM-10 | TC-WD-18, TC-TR-19, TC-PB-23 |
| GR-04.5 | Fees and rejected requests do not use up a limit | TC-WD-03, TC-WD-16, TC-TR-03, TC-PB-03 | - |
| GR-04.6 | Limits start again at the next login | TC-SR-06, TC-SM-04 | - |
| GR-04.7 | Administrators are exempt | TC-LM-04, TC-LM-07, TC-LM-11, TC-WD-20, TC-WD-21, TC-TR-23, TC-PB-25, TC-PB-26 | - |
| GR-05.1 | The fee is 0.05 for SP and 0.10 for NP | TC-CORE-01, TC-CORE-02, TC-WD-01, TC-WD-05, TC-DP-03 | - |
| GR-05.2 | The plan of the initiating account decides the fee | TC-TR-05 | - |
| GR-05.3 | Administrators pay the fee too | TC-WD-20, TC-WD-22, TC-TR-24, TC-PB-27, TC-SM-05 | - |
| GR-05.4 | All other commands are free | EV-02, fuzz | - |
| GR-05.5 | The balance is checked after the fee, before any account changes | TC-WD-07, TC-SM-11 | TC-WD-08, TC-WD-09, TC-TR-10, TC-PB-12 |
| GR-06.1 | The error is explained and another command is accepted | EV-02, EV-03 | TC-SM-13, TC-SM-14, TC-DC-08 |
| GR-06.2 | A rejection changes no balance, detail, counter or record | - | TC-WD-08, TC-TR-12, TC-PB-11, TC-DP-01, TC-CORE-29, TC-SM-13, fuzz |
| GR-06.3 | One error is reported, by the documented priority | - | TC-WD-37, TC-WD-42, TC-WD-44, TC-WD-46, TC-TR-40, TC-TR-47, TC-PB-40, TC-DP-06, TC-SM-16 |
| GR-06.4 | Unexpected input does not crash the program | - | TC-VL-05, TC-SM-13, TC-SM-15, fuzz |
| GR-06.5 | Full tables are rejected without damage | TC-CORE-27, TC-RV-07 | TC-CR-10, TC-CR-11, TC-DL-08, TC-DL-09, TC-DS-06, TC-CP-07, TC-WD-54, TC-RV-02, TC-RV-08 |
| FS-01.1 | Accounts are read at login with all fields | TC-FI-04, TC-FI-05, TC-FI-06, TC-SS-08 | TC-FI-02 |
| FS-01.2 | A missing file stops the program | - | TC-FI-01, TC-SS-13, EV-05 |
| FS-01.3 | An unreadable record stops the program without a change to the file | - | TC-FI-02, EV-06 |
| FS-01.4 | Accounts are saved in ascending order with A or D | TC-FI-07, TC-FI-10, TC-SM-01, EV-02 | - |
| FS-02.1 | Each successful change to an account is counted | TC-WD-11, TC-DS-01, TC-CP-01, TC-CORE-31, TC-SM-01 | TC-SM-13 |
| FS-02.2 | A new account has the count 1 | TC-CR-01, TC-SM-18, EV-02 | - |
| FS-02.3 | A transfer counts for both accounts | TC-TR-01, TC-CORE-30, TC-SM-01 | - |
| FS-03.1 | Accepted changes are saved in order and replace the old history | TC-FI-09, TC-SM-01, TC-SM-04, TC-PB-56 | TC-SM-13 |
| FS-03.2 | Only the header is written if there were no changes | TC-FI-08, EV-03 | - |
| FS-03.3 | Every record type has the specified fields | TC-FI-09, TC-WD-02, TC-TR-02, TC-PB-02, EV-02 | - |

GR-06 applies to every command. Person 1 describes the tests of the own requirements in more
detail in [rtm-person1.md](rtm-person1.md).
