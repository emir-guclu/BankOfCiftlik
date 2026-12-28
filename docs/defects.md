# Defects and failure testing

Specification section 7.3 asks for a retained test, the fix and a rerun for each defect. All
findings of the three code reviews and the other corrections in the Git history are listed
here. The review documents describe the state at the time of the review. Only the status of
the findings in [review-person1.md](review-person1.md) was updated on 28 December 2026.

## Fixed defects with a retained test

For each fix, the corrected lines were taken out again in a temporary copy and the retained
test was run. It fails without the fix and passes with it.

| ID | Defect | Found by | Fix | Retained test | Without the fix | With the fix |
|---|---|---|---|---|---|---|
| RV-1 | A deposit increases a transaction count of 2147483647, and the saved file can no longer be read | Review by Emin, [review-person1.md](review-person1.md) | `3c49c8d` | TC-RV-02 | Fails, signed integer overflow in `deposit.c` | Passes |
| RV-2 | A failed save replaces the history but not the accounts | Review by Emin | `3c49c8d` | TC-RV-05 | Fails, the old history is gone | Passes |
| R2-01 | create, delete, disable and changeplan write past the end of a full history | Review by Emir, [review-person2.md](review-person2.md); the crash was confirmed by Emin | `6ea60da` | TC-CR-11, TC-DL-09, TC-DS-06, TC-CP-07 | All four fail: 0 instead of `ERR_CAPACITY_EXCEEDED` | Pass |

## Fixed defects without a test of their own

| ID | Defect | Found by | Fix | Evidence |
|---|---|---|---|---|
| R2-04 | `session_resolve_account` passes a NULL owner to `strcmp` in an admin session | Review by Emir | `6ea60da` | No test. The console never passes NULL. |
| RV-4 | The Windows build command in the README does not link | Review by Emin | `3c49c8d` | README; the command now compiles all files in `src/` |
| - | `find_account` was defined in two modules, so the program did not link | Integration, Mert | `3c7993e` | Every build of `make test` |
| - | The name buffer was too small for 20 UTF-8 characters | Pair session 1 | `f70203e` | TC-SR-01 logs in with 12 two-byte letters |
| - | The fuzz test expected exit status 1 when input ends before login | Mert, during the menu change | `406c6d9` | Fuzz run; an error in the test, not in the program |

R2-03 (a second amount parser) and R2-06 (an indirect include) were cleaned up in `6ea60da`.
They were not wrong behavior.

## Accepted findings, not changed

| ID | Finding | Reason |
|---|---|---|
| R2-02 | The limit check adds before it compares | Amounts are capped before the call, so the sum cannot overflow. See [review-person2-response.md](review-person2-response.md). |
| R2-05 | A failed login leaves loaded accounts in memory | The next login loads them again |
| R2-07 | The format of an owner name is checked before the match | Documented in `error-priority.md`: a check runs only when its data can be used |
| R3-01 | The format of the initiator is checked twice | Same result, small extra work |
| R3-02 | `commit_transaction` checks again for the same account | Second protection |
| RV-5 | `deposit.c` has its own copies of the account search and the fee rule | Both copies give the same result today. A later change would have to be made twice. |

## Open

| ID | Problem | Effect |
|---|---|---|
| RV-3 | The fuzz test takes the program's answer for accepted requests instead of calculating the expected answer | It cannot notice a request that is wrongly accepted or rejected: it reports 0 failures for the mutants P2-D1, P2-S1 and P3-D1. The unit and system tests detect all three. |
| OP-1 | `account_disable` and `account_change_plan` increase the transaction count without a check (`account.c` lines 160 and 195) | With a count of 2147483647 the count becomes -2147483648, and the next login stops with `ERR_FILE_CORRUPT`. No test covers this. This is the same defect as RV-1, noted by Emin in [review-person1.md](review-person1.md). Confirmed on `c2ce129`. It needs an edited accounts file. |
| OP-2 | No test rejects a three-byte UTF-8 character written in too many bytes, such as `E0 82 80` | The program rejects it correctly. A change of the constant in `validation.c` line 40 would not be noticed. |
