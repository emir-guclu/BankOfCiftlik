# Input and output coverage

Equivalence classes, boundary values, robustness and output partitions (specification
sections 5.3 and 5.4), and the use of gray box knowledge (section 5.1). The test cases are
described in [test-cases.md](test-cases.md); EV-01 to EV-08 are recorded sessions in
[evidence/](evidence/README.md). IDs without a prefix start with TC-.

**Test selection.** One representative was chosen for each class, with the smallest value or
the example of the specification where possible. An invalid class breaks one rule only, so
the reported error shows which rule was checked. Requests that break two rules are tested
separately (error priority).

**Completion criterion.** Every class has at least one passing test, and every boundary is
tested at the last permitted and the first forbidden value.

## Equivalence classes

| Input | Class | Valid | Representative | Tests |
|---|---|---|---|---|
| Command | The ten command names, menu numbers | Yes | `withdrawal`, `1` | SS-01, MN-06, MN-10 |
| Command | Unknown name, other case, extra spaces | No | `withdraw`, `DEPOSIT`, `" deposit"` | SS-01, SS-07, EV-03 |
| Command | Name with parameters on the same line | No | `withdrawal 12X45 50.00` | SM-17, EV-03 |
| Command | Permitted command, but no session | No | `logout`, `transfer` | SS-03, SM-17 |
| Command | Admin command in a standard session | No | `create`, `5` | SS-05, MN-07, MN-08 |
| Role | `standard`, `admin` | Yes | Both | SS-02 |
| Role | Other text, other case, extra space | No | `Admin`, `administrator`, `"admin "` | SS-02, EV-03 |
| Owner name | Letters, inner space, UTF-8 letters | Yes | `Zeynep Kaya`, 20 Turkish letters | VL-03, SR-01 |
| Owner name | Empty or only spaces and tabs | No | `""`, three spaces | VL-04, SS-11 |
| Owner name | Comma, double quote or line break | No | `Kaya,Zeynep` | VL-05 |
| Owner name | Broken UTF-8 | No | Byte `FF`, `C3` without its second byte | VL-05 |
| Owner name | Well formed, but not the owner | No | `ahmet` for `Ahmet` | SS-09, WD-24 |
| Account number | 00001 to 99999, exists | Yes | `00001` | WD-01 |
| Account number | Wrong length, letter, space, 00000 | No | `0001`, `12X45`, `" 00001"` | VL-02, SM-13 |
| Account number | Well formed, but unknown | No | `00009` | WD-32, SM-14 |
| Account status | Active | Yes | 00001 | WD-01 |
| Account status | Disabled, or created in this session | No | 00003, 00010 | WD-35, SM-18 |
| Account status | Belongs to another customer | No | 00002 for Ahmet | WD-33, SM-14 |
| Amount | 0, 1 or 2 fractional digits, leading zeros | Yes | `10`, `10.5`, `10.50`, `0010.50` | VL-08 |
| Amount | Zero for a monetary command | No | `0`, `0.00` | VL-09, SM-13 |
| Amount | Zero as the initial balance | Yes | `0` | CR-01, MN-09 |
| Amount | Sign, letter, comma, space, missing digits | No | `-5`, `abc`, `10,50`, `10.`, `.50` | VL-10, SM-13 |
| Amount | More than two fractional digits | No | `10.555` | VL-10, SM-13 |
| Amount | Too large for the integer type | No | 20 and 200 digits | VL-11, SM-15 |
| Company code | EC, CQ, FI (all values) | Yes | All three | VL-06, PB-01, PB-05, PB-06 |
| Company code | Unknown, lower case, wrong length | No | `XX`, `ec`, `ECC` | VL-07, SM-13 |
| Accounts file | 0, 1, 2 or many valid records | Yes | Four fixtures | FI-03 to FI-06 |
| Accounts file | Missing | No | No file | FI-01, EV-05 |
| Accounts file | Bad header, field count, value, duplicate number | No | Nine fixtures, one for each kind | FI-02, EV-06 |
| Accounts file | CRLF, line too long, NUL byte, bad transaction count | - | None | **Not tested**, see Gaps |

**Achieved: 29 of 30 classes.**

## Boundary values

| Boundary | Below | At | Above | Tests |
|---|---|---|---|---|
| Owner name, minimum 1 | 0 rejected | 1 accepted | 11 accepted | VL-03, VL-04 |
| Owner name, maximum 20 | 11 accepted | 20 accepted | 21 rejected | VL-03, VL-04, SR-01, SR-02 |
| Account number, minimum | 00000 rejected | 00001 accepted | 00042 accepted | VL-01, VL-02 |
| Account number, maximum | 00042 accepted | 99999 accepted | A sixth digit is rejected | VL-01, VL-02 |
| Fractional digits, 1 and 2 | `10.` rejected | `10.5`, `10.50` accepted | `10.555` rejected | VL-08, VL-10 |
| Smallest amount of a command | 0.00 rejected | 0.01 accepted | 0.05 accepted | WD-06, WD-29, DP-01 |
| Balance after the fee, minimum 0.00 | 500.04 - 500.00 - 0.05 rejected | 500.05 - 500.00 - 0.05 accepted | 1500.00 - 200.00 - 0.05 accepted | WD-07, WD-08, SM-11 |
| The same for deposit, SP and NP | 0.04 and 0.09 rejected | 0.05 and 0.10 accepted | 100.00 accepted | DP-01, DP-03, DC-05, DC-07 |
| Balance, maximum 99999.99 | 1550.00 accepted | 99999.99 accepted | 100000.00 rejected | DP-02, TR-11, TR-12, CR-08, CR-09, DC-06 |
| Withdrawal total 500.00 | 499.99 accepted | 500.00 accepted | 500.01 rejected | WD-10 to WD-12, SM-07 |
| Transfer total 1000.00 | 999.99 accepted | 1000.00 accepted | 1000.01 rejected | TR-13 to TR-15, SM-08 |
| Bill total 2000.00 for each company | 1999.99 accepted | 2000.00 accepted | 2000.01 rejected | PB-13 to PB-15, PB-18, PB-19, SM-09 |
| Accounts, maximum 1024 | 6 accepted | 1024 accepted | 1025 rejected | FI-06, RV-07, RV-08 |
| History, maximum 2048 records | 1 accepted | The last record is accepted | Rejected | CORE-27, CORE-28, WD-54 |
| Transaction count, maximum 2147483647 | 2147483646 accepted | Rejected | - | RV-01, RV-02, WD-55 |

The three session limits are reached through several commands and through several accounts of
the same customer (WD-14 to WD-19, TR-18 to TR-20, PB-22 to PB-24, SM-10).

**Achieved: all listed boundaries.** The balance maximum of an account loaded from the file
is only tested at 99999.99, not above.

## Robustness and random tests

| Item | Value |
|---|---|
| Program | `tests/fuzz/fuzz_runner.py`, generator Python `random.Random` |
| Seed | 20261226 |
| Scenarios | 150, of five kinds with 30 each |
| Requests | 507: 44 accepted, 463 rejected |
| Failures | 0 |

Invariants: a permitted exit status, no output on `stderr`, no time limit exceeded, only known
output lines, and files equal to those of a model after every session. Rejected requests must
change nothing. The model takes the program's answer for accepted requests, so it does not
notice a request that should have been rejected (RV-3 in [defects.md](defects.md)).

Fixed robustness cases are SM-13, SM-15, VL-05, VL-11, VL-12, WD-49 to WD-53 and TR-55 to
TR-57.

## Output coverage

### Console messages

| Class | Messages | Observed in system tests | In the fuzz test or sessions | Not observed |
|---|---|---|---|---|
| Success | 11 | 8 | 3: delete, disable, changeplan (EV-02) | 0 |
| Error codes | 27 | 16 | 10, all in EV-02, EV-03 and EV-05 to EV-08 | 1 |
| Menus, banner, "Invalid selection" | 5 | 5 | - | 0 |

The error codes that the system tests do not show are:

| Error code | Observed in | Unit test |
|---|---|---|
| ERR_ALREADY_LOGGED_IN | EV-03 | SS-04 |
| ERR_LOGIN_FAILED | EV-03 | SS-09 |
| ERR_INVALID_OWNER_NAME | EV-02 | CR-03 |
| ERR_DUPLICATE_ACCOUNT | EV-02 | CR-05 |
| ERR_DELETED_ID_REUSED | EV-02 | CR-06 |
| ERR_ALREADY_NP | EV-02 | CP-02 |
| ERR_FILE_MISSING | EV-05 | FI-01 |
| ERR_FILE_CORRUPT | EV-06 | FI-02 |
| ERR_FILE_WRITE | EV-07 | RV-04 |
| ERR_CAPACITY_EXCEEDED | EV-08 | RV-08 |
| ERR_NO_SESSION | Cannot appear on the console: before login the menu answers "Invalid selection" | SS-03 |

All 27 codes are returned in at least one unit or system test (`ERR_INVALID_COMMAND` in SS-07,
`ERR_EOF_ABORT` in SS-16).

### Account records

The fields with few values are tested completely. For the others, one record of each class was
chosen.

| Field | Partitions | Tests |
|---|---|---|
| status | `A` and `D` (all values) | FI-07, FI-10, EV-02 |
| plan | `SP` and `NP` (all values) | FI-07, FI-10, EV-02 |
| balance | 0.00; between; 99999.99 | FI-07, SM-11, SM-12 |
| transaction_count | 0; 1; more than 1 | SM-01 |
| owner | ASCII; Turkish letters; inner space | FI-07 |
| Order | Already sorted; not sorted in memory | SM-01, FI-07 |
| Number of records | More, the same or fewer than before the session | SM-18, SM-01, EV-02 |

### Transaction history

| Partition | Tests |
|---|---|
| All eight record types: withdrawal, transfer, paybill, deposit, create, delete, disable, changeplan | FI-09; through the console SM-01, DC-01, EV-02 |
| Company EC, CQ, FI | EC in FI-09 and SM-01, FI in SM-05, CQ in PB-07 and the fuzz test |
| No records, only the header | FI-08, SM-13, EV-03 |
| One record; several records in the accepted order | SM-03, SM-01 |
| Old history replaced | SM-04, SM-13 |
| Old history unchanged | SM-06, RV-05, EV-04, EV-07 |

## Gray box testing

These tests exist because of knowledge about the code. A tester with only the specification
would not have chosen them.

| Knowledge | Tests |
|---|---|
| Accounts, history and deleted numbers are arrays with 1024, 2048 and 256 places | CR-10, CR-11, DL-08, DL-09, DS-06, CP-07, WD-54, TR-58, PB-52, RV-07, RV-08 |
| The transaction count is an `int` | WD-55, TR-59, TR-60, PB-53, RV-01, RV-02 |
| Money is an `int64_t`, and sums could overflow | WD-49 to WD-51, TR-55 to TR-57, PB-49 to PB-51, CORE-16 to CORE-19, VL-12 |
| `CompanyCode` can hold a value outside its list | PB-32 |
| A transfer calculates both balances before it changes one | TR-12, TR-52, CORE-32 to CORE-39 |
| The files are replaced one after the other | RV-05, RV-06 |

## Gaps

- Accounts files with CRLF, a line that is too long, a NUL byte or a bad transaction count are
  not tested. The code has branches for them ([coverage.md](coverage.md)).
- The success messages of delete, disable and changeplan and ten error messages are not
  compared by `make test`. The recorded sessions show them, and unit tests check the returned
  codes.
