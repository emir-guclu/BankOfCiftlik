# Final report: Person 3 sections (Emin Duran)

| Item | Value |
|---|---|
| Name | Emin Duran |
| Student number | 439194 |
| Requirements | FR-02, FR-03, FR-04, GR-03, GR-05, FS-02; GR-06 shared by the team |
| Main module | `src/transactions.c`, `include/transactions.h` |

## 1. Implementation and design

| Function group | Responsibility | Requirements |
|---|---|---|
| `calculate_fee`, `calculate_new_balance` | Plan fee; final balance checked before any change | GR-05, GR-03 |
| `commit_transaction`, `append_transaction` | Balances, counters and history record changed together or not at all | FS-02, GR-06 |
| `transaction_withdraw`, `transaction_transfer`, `transaction_paybill` | The three commands | FR-02, FR-03, FR-04 |
| Console handlers in `src/main.c` | Prompts and messages of the three commands | FR-02 to FR-04 |

Design decisions:

- **Integer kuruş only.** Ranges are compared before adding or subtracting, and very
  large amounts are capped, so the arithmetic cannot overflow.
- **Check first, change last.** Checks follow `docs/error-priority.md`. A transfer
  calculates both new balances before it changes either account.
- **Shared session rules.** Authorization and limit totals come from Person 2's
  `session.c`. A total grows only after the transaction has been accepted.

Person 3 also wrote the first console conventions (`docs/console-rules.md`, `cc4bcd5`)
and the minimum working session (`cd9d5c7`). Both were later changed by the team.

## 2. Tests

Results from `docs/test-results.log`. A second run on Linux is in
`docs/evidence/make-test-log.txt`. Every test case is described in `docs/test-cases.md`.

| Test file | Subject | Result |
|---|---|---|
| `tests/unit/test_transaction_core.c` | Fees, balance range, counters, history | 40/40 |
| `tests/unit/test_withdrawal.c` | FR-02 | 55/55 |
| `tests/unit/test_transfer.c` | FR-03 | 60/60 |
| `tests/unit/test_paybill.c` | FR-04 | 56/56 |
| **Transaction module** | | **211/211** |
| `tests/unit/test_review_person1.c` | Review of Person 1 | 8/8 |

`tests/system/test_monetary_commands.py` adds 18 system tests, TC-SM-01 to TC-SM-18. The
whole team suite has 755 unit checks and 43 system tests, and all pass.

Expected values come from the specification. TC-SM-01 replays the session of section
4.3: account 00001 ends with 1,149.85 TL and count 3, account 00002 with 400.00 TL and
count 1. TC-SM-03 is the example TC-W02 of section 8.1.

| Boundary | Accepted | Rejected | Tests |
|---|---|---|---|
| Withdrawal total | 499.99, 500.00 | 500.01 | TC-SM-07 |
| Transfer total | 999.99, 1000.00 | 1000.01 | TC-SM-08 |
| SP balance for withdrawing 500.00 | 500.05 | 500.04 | TC-SM-11 |
| Target balance after a transfer | 99,999.99 | 100,000.00 | TC-SM-12 |

The bill payment limit of 2,000.00 TL is counted separately for each company (TC-SM-09).

## 3. White box and data flow analysis

Details are in `docs/transactions-white-box.md` and
`docs/transactions-coverage-results.md`. `scripts/coverage_transactions.py` repeats the
measurement.

| Technique | Selection and criterion | Achieved | Gaps |
|---|---|---|---|
| Condition coverage | All 5 compound decisions; each condition true and false | 22 of 22 outcomes | None; short-circuit skips are listed separately |
| Data flow coverage | `transaction_transfer`, variables `error` and `amount`; all five criteria | 29 of 29 definition-use pairs | None |
| Lines of `transactions.c` | All unit tests of the module | 194 of 194 | None |
| Decisions of `transactions.c` | Same tests, counted in `docs/coverage.md` | 104 of 104 outcomes | None |

## 4. Mutation testing

| ID | Type | Change | Requirement | Result |
|---|---|---|---|---|
| P3-V1 | Value | SP fee 5 to 6 kuruş | GR-05 | Killed, 74 failing checks |
| P3-D1 | Decision | `<` to `<=` in the minimum balance check | GR-03 | Killed, 8 failing checks |
| P3-S1 | Statement | Credit to the transfer target removed | FR-03 | Killed, 18 failing checks |

Person 3 also wrote `scripts/run_mutants.py`, which runs the same suite on all nine team
mutants. Team scores from `mutants/results.md`:

| Suite | M | E | K | Survived | Score |
|---|---|---|---|---|---|
| Initial (`tests/` of `6d33ce7`) | 9 | 0 | 9 | 0 | 100 x 9 / (9 - 0) = 100.0% |
| Improved (present `tests/`) | 9 | 0 | 9 | 0 | 100 x 9 / (9 - 0) = 100.0% |

The score did not change, because the initial suite left no survivors. No test had to be
added for a surviving mutant. Nine mutants are a small sample, so 100% does not prove
that the tests find every fault.

## 5. Regression demonstration

On the branch `regression/withdrawal-limit-750`, the withdrawal limit was changed from
500.00 to 750.00 TL (`docs/regression-demonstration.md`):

- With the original tests, exactly the 19 affected tests failed: 12 unit checks and 7
  system tests.
- After updating them, all 755 unit checks and 43 system tests passed.
- `main` keeps the specified limits: 500.00 TL for withdrawals, 1,000.00 TL for
  transfers and 2,000.00 TL per company for bill payments.

## 6. Reviews and defects

Person 3 reviewed Person 1's modules (`docs/review-person1.md`) and added TC-RV-01 to
TC-RV-08. All team defects are in `docs/defects.md`.

| ID | Finding | Evidence | Status |
|---|---|---|---|
| RV-1 | Deposit could overflow the transaction counter and make `accounts.csv` unreadable | TC-RV-02 failed before the fix and passes now | Fixed, `3c49c8d` |
| RV-2 | A failed save could change the history but not the accounts | TC-RV-05 failed before the fix and passes now | Fixed, `3c49c8d` |
| RV-3 | The fuzz test accepts the program's own decision as correct | Mutants P2-D1, P2-S1 and P3-D1 give 0 failures | Open |
| RV-4 | The Windows build command in the README did not link | Manual build | Fixed, `3c49c8d` |
| RV-5 | `deposit.c` has its own account search and fee function | Code reading | Open; accepted without a change |

Mert reviewed `transactions.c` (`docs/review-person3.md`) and found no behavioral
defect. R3-01, a format check that runs twice, was left unchanged because it does not
affect results. R3-02 is a remark about a second safety check.

## 7. Teamwork

- **Pair programming:** one session with Emir Güçlü on 2026-12-26 about deposit fees,
  balance limits and console messages (`docs/pairing-logs.md`, session 2).
- **Not done:** no pair programming session between Mert and Emin is recorded. Limits and
  monetary commands were connected through the shared `session.h` interface and Git.

## 8. Known limitations

- The fuzz test finds crashes, protocol errors and wrong saved data, but not requests
  that are wrongly accepted or rejected. It does not detect P2-D1, P2-S1 and P3-D1. The
  unit and system tests detect all three.
- `disable` and `changeplan` do not check for a full transaction counter. At
  2,147,483,647 the saved count becomes negative and the next login fails. This was
  reported in `docs/review-person1.md` and is open as OP-1 in `docs/defects.md`.
- One session can hold at most 2,048 accepted changes, and the file at most 1,024
  accounts. The specification has no such limits.
- The data flow analysis covers one function, `transaction_transfer`.

## 9. Individual contribution

| Area | Files | Main commits |
|---|---|---|
| Transaction core and commands | `transactions.h`, `transactions.c`, handlers in `main.c` | `2031c0f`, `ff8d178`, `1e82011`, `b72b27a`, `c4c7096` |
| Unit and system tests | Four transaction suites, `test_monetary_commands.py` | Same commits, `a9978f0`, `6d33ce7` |
| Condition and data flow analysis | `coverage_transactions.py`, two reports | `117bdc1` |
| Mutation testing | P3 patches, `run_mutants.py`, `results.md` | `5a0ad89`, `8627861`, `c10328c`, `a623c70` |
| Regression demonstration | Regression branch and report | `6db4e6a`, `8dbc9c3` |
| Review of Person 1 | `review-person1.md`, `test_review_person1.c` | `634eeb6` |
| First conventions and session skeleton | `console-rules.md`, `main.c`, `session.c`, `file_io.c` | `cc4bcd5`, `cd9d5c7` |
