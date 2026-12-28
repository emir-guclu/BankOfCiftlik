# Bank of Ciftlik: final report

> **DRAFT.** Search for "TODO" before submission. Mert and Emin still have to confirm their
> parts.

| | |
|---|---|
| Course | Software Quality Assurance, final project (Banking System) |
| Team | Emir Güçlü (Person 1), Mert Can Şiran (Person 2), Emin **TODO surname** (Person 3) |
| Student numbers | Emir Güçlü 439176, Mert Can Şiran 439180, Emin **TODO** |
| Submission | 29 December 2026 |
| Measured version | Commit `c2ce129` of `main` |

## 1. Summary

Bank of Ciftlik is a console program in C that runs one banking session, from login to logout,
on two CSV files. All 19 requirements are implemented.

| Result | Value |
|---|---|
| Test cases in `make test` | 374 executed, 374 passed, 0 failed |
| Requirements and testable rules exercised | 19 of 19 and 82 of 82 |
| Random scenarios with a fixed seed | 150, no failure |
| Statement coverage, all tests | 1078 of 1111 (97.0%) |
| Decision coverage, all tests | 528 of 558 outcomes (94.6%) |
| Mutation score, initial and final | 9 of 9 (100%) and 9 of 9 (100%) |
| Defects fixed with a retained test | 3 |
| Known open problems | 3, see section 9 |

The coverage includes the random scenarios and eight recorded sessions. `make test` alone
reaches 91.4% of the statements and 89.2% of the decision outcomes.

## 2. Requirements

The program has ten commands (FR-01 to FR-10). A standard user enters an owner name and can
withdraw, transfer, pay bills and deposit with the own active accounts. An administrator can
use all accounts and can also create, delete, disable and change accounts. The rules GR-01 to
GR-06 define valid input, limits, fees and rejections. FS-01 to FS-03 define the files.

The 19 requirements were divided into 82 testable rules. [rtm.md](rtm.md) maps every rule to
its tests.

The specification lets the team decide which error has priority when a request breaks several
rules. We check in this order: session and authorization, input format, account status, session
limit, balance after fees. [error-priority.md](error-priority.md) gives the reasons.

## 3. Design

| Module | Task |
|---|---|
| `main.c` | Menu, prompts, messages, exit status |
| `session.c` | Login, logout, permissions, session limits |
| `account.c` | create, delete, disable, changeplan, account search |
| `transactions.c` | withdrawal, transfer, paybill, fees |
| `deposit.c` | deposit |
| `validation.c` | Account numbers, names, amounts, company codes |
| `file_io.c` | Reading and writing the CSV files |

Main decisions:

- **Money is an integer number of kurus** (`int64_t`), so there are no rounding errors.
- **Every check comes before the first change.** A rejected request cannot leave a half-changed
  account.
- **Changes stay in memory until logout.** If the input ends early, the files are untouched.
- **Both files are written to temporary files first.** If replacing the second file fails, the
  first one is restored.
- **Only `main.c` prints and reads the console.** All other modules can be tested without it.

The prompts, messages and exit codes are in the [README](../README.md) and, with all details,
in [console-rules.md](console-rules.md). The planning of the numbered menu is in
[ui-redesign-plan.md](ui-redesign-plan.md).

## 4. Agile practices

**Task board.** We used a Kanban board to track our tasks. The board was created on
December 28. Tasks completed before that date were added from the commits in our Git history,
and the remaining work was tracked on the board. **TODO:** add at least two dated snapshots of
the board to `docs/` and name the files here.

**Version control.** The code is in a Git repository with feature and fix commits of all three
members.

**Pair programming.** Two sessions on 26 December are recorded in
[pairing-logs.md](pairing-logs.md): Emir and Mert on the files, login and logout, and Emir and
Emin on deposit, fees and the balance range. Mert and Emin had no session of their own.
**TODO:** change this sentence only if a session takes place before submission.

**Code review.** Every member reviewed the module of another member.

| Reviewer | Module | Document | Findings |
|---|---|---|---|
| Emir | Mert: `session.c`, `account.c` | [review-person2.md](review-person2.md), [answer](review-person2-response.md) | 7 |
| Mert | Emin: `transactions.c` | [review-person3.md](review-person3.md) | 2 |
| Emin | Emir: `file_io.c`, `validation.c`, `deposit.c` | [review-person1.md](review-person1.md) | 5 |

The numbered menu (`1505bef`) was tested but has no written review.

## 5. Test strategy

The [test plan](test-plan.md) names the risks, the levels and a completion criterion for each
technique. Expected results come from the specification and not from the output of the program.

| Level | What was tested | Where |
|---|---|---|
| Unit | Single functions with a prepared state in memory | `tests/unit/`, 16 programs, 755 checks |
| Integration | Session with files, saving and loading, a failed save | `test_session.c`, `test_session_review.c`, `test_file_io.c`, `test_review_person1.c` |
| System | The compiled program with console input, comparing messages, exit status and both files | `tests/system/`, 43 tests |
| Acceptance | Complete customer and administrator sessions from the requirements | TC-SM-01, TC-SM-03, TC-SM-05, EV-01, EV-02 |

`make test` builds the program, runs all unit and system tests and stops at the first failure.
Every system test uses a new temporary folder with fresh files. All 374 test cases with their
inputs, expected results and actual results are in [test-cases.md](test-cases.md), and the
complete log is [evidence/make-test-log.txt](evidence/make-test-log.txt).

Black box tests use equivalence classes, boundary values and random scenarios. Classes,
boundaries, output partitions and the gray box tests are in
[input-output-coverage.md](input-output-coverage.md). 29 of 30 input classes are tested. The
open class is unusual line formats in the accounts file.

The random test uses seed 20261226 and Python's `random.Random`. It made 507 requests in 150
scenarios, 44 accepted and 463 rejected, without a failure ([fuzz-report.md](fuzz-report.md)).

## 6. White box and data flow results

| Technique | Object | Achieved | Gap | Document |
|---|---|---|---|---|
| Statement | All of `src/` | 1078 of 1111 | 33, listed | [coverage.md](coverage.md) |
| Decision | All of `src/` | 528 of 558 | 9 infeasible, 18 feasible, 3 need a disk failure | [coverage.md](coverage.md) |
| Basic block | `parse_amount`, `account_create` | 34 of 34, 17 of 17 | None | [whitebox-person1.md](whitebox-person1.md), [account-session-white-box.md](account-session-white-box.md) |
| Path | The same two functions | 13 of 13 feasible, 9 of 9 | 4 infeasible paths in `parse_amount`, explained | The same documents |
| Loop | `read_accounts`, two loops of `parse_amount` | 0, 1, 2 and many | 0 is infeasible for the first digit loop; the second loop ends at the third digit | [whitebox-person1.md](whitebox-person1.md) |
| Condition | Five compound decisions of `transactions.c` | 22 of 22 | None | [transactions-white-box.md](transactions-white-box.md) |
| Data flow | `error` and `amount` in `transaction_transfer` | 29 of 29 pairs, all five criteria | None | [transactions-coverage-results.md](transactions-coverage-results.md) |

Each document explains how the tests were selected and when the technique counts as complete.

## 7. Mutation testing

Every member made one value, one decision and one statement mutant, nine in total. All start
from the same program and change one statement ([mutants/README.md](../mutants/README.md)).

| | Initial suite | Final suite |
|---|---|---|
| Tests | `tests/` of commit `6d33ce7` | `tests/` of commit `c2ce129` |
| Valid mutants (M) | 9 | 9 |
| Equivalent mutants (E) | 0 | 0 |
| Killed (K) | 9 | 9 |
| Score | 100% | 100% |

The score did not change, because the initial suite already killed all nine mutants. There was
no survivor to add a test for. `6d33ce7` is the oldest suite that passes on the present
program, because the numbered menu changed the console input.
[mutants/results.md](../mutants/results.md) names the killing test and the observed difference
for each mutant.

A score of 100% holds for these nine mutants only. For example, the suite does not detect a
wrong constant for three-byte characters in `validation.c` (OP-2 in [defects.md](defects.md)).

## 8. Regression and failure testing

**Regression.** On the branch `regression/withdrawal-limit-750`, the withdrawal limit was
raised from 500.00 to 750.00 TL. With the original tests, 12 unit checks and 7 system tests
failed. After the affected tests were updated, all passed, and all other tests passed without a
change. The branch was not merged, so `main` has the specified limit.
[regression-demonstration.md](regression-demonstration.md) lists every affected test.

**Failure testing.** Three defects have a retained test:

| Defect | Test | Fix |
|---|---|---|
| RV-1: a deposit makes the transaction count overflow | TC-RV-02 | `3c49c8d` |
| RV-2: a failed save changes the history | TC-RV-05 | `3c49c8d` |
| R2-01: account commands write past the end of a full history | TC-CR-11, TC-DL-09, TC-DS-06, TC-CP-07 | `6ea60da` |

Each test fails when the fix is removed and passes with it. All other findings are in
[defects.md](defects.md).

## 9. Limitations

- **Transaction count (OP-1).** disable and changeplan do not check for the largest possible
  transaction count. With an edited file, the saved accounts file can become unreadable.
- **Random test (RV-3).** The model accepts the program's decision to accept a request. It does
  not find a request that is wrongly accepted.
- **Untested outcomes.** 18 feasible decision outcomes have no test. Most are in reading
  damaged accounts files.
- **Console of delete, disable and changeplan.** `make test` checks these commands with unit
  tests only. Through the console they run in the random test and in session EV-02.
- **Two files.** If the program or the computer stops between the two replacements, one file
  can be new and the other old. The program restores the first file only when it is still
  running.
- **Two copies.** `deposit.c` has its own account search and fee rule (RV-5).

## 10. Contributions

| Member | Main contributions | Details |
|---|---|---|
| Emir Güçlü | Validation, CSV files, deposit, numbered menu, random test, loop and path analysis of `parse_amount`, review of `session.c` and `account.c`, mutants P1 | [report-person1.md](report-person1.md) |
| Mert Can Şiran (439180) | Session, permissions, limits, account commands, `make test`, test plan, menu tests, path analysis of `account_create`, review of `transactions.c`, mutants P2 | [report-person2.md](report-person2.md) (confirmed) |
| Emin | Withdrawal, transfer, bill payment, monetary system tests, condition and data flow analysis, mutation script, regression demonstration, review of Emir's modules, mutants P3 | [report-person3.md](report-person3.md) (draft) |

**TODO:** Mert and Emin confirm their rows.

## Appendix: supporting files

| Content | File |
|---|---|
| Build, run and test commands | [README.md](../README.md) |
| Test plan, traceability, test cases | [test-plan.md](test-plan.md), [rtm.md](rtm.md), [test-cases.md](test-cases.md) |
| Input and output coverage | [input-output-coverage.md](input-output-coverage.md) |
| Logs and recorded sessions | [evidence/README.md](evidence/README.md) |
| Code coverage and data flow | [coverage.md](coverage.md) and the documents of section 6 |
| Mutants and results | [mutants/](../mutants/README.md) |
| Defects, regression | [defects.md](defects.md), [regression-demonstration.md](regression-demonstration.md) |
| Pairing and reviews | [pairing-logs.md](pairing-logs.md), `review-person1.md` to `review-person3.md` |
