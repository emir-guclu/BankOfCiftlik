# Code review: Person 1's modules

| Item | Value |
|---|---|
| Reviewer | Emin (Person 3) |
| Author of the code | Emir Guclu (Person 1) |
| Reviewed version | `main` at `923a792`, 2026-12-26 |
| Files | `src/file_io.c`, `src/validation.c`, `src/deposit.c`, `handle_deposit` in `src/main.c`, `README.md`, `tests/fuzz/fuzz_runner.py` |
| Compared with | Project specification, `docs/console-rules.md`, `docs/error-priority.md` |
| Tests added | `tests/unit/test_review_person1.c`, TC-RV-01 to TC-RV-08 |

## Result

Two defects, both reproduced with the compiled program. In the reviewed version,
TC-RV-02 and TC-RV-05 failed and the other six new tests passed.

**Update 2026-12-28:** the author fixed RV-1, RV-2 and RV-4 in commit `3c49c8d`. All
eight tests pass since then. RV-3 and RV-5 are still open. The descriptions below refer
to the reviewed version.

| ID | Severity | Finding | Requirement | Test | Status |
|---|---|---|---|---|---|
| RV-1 | High | A deposit can make `accounts.csv` unreadable | GR-06, FS-01 | TC-RV-02 | Fixed (`3c49c8d`) |
| RV-2 | Medium | A failed save can leave the two files inconsistent | FR-10, console rules 7.4 | TC-RV-05 | Fixed (`3c49c8d`) |
| RV-3 | Medium | The fuzz test does not notice wrongly accepted or rejected requests | Specification 5.3 | See below | Open |
| RV-4 | Low | The Windows build command in the README does not link | Specification 8.2 | See below | Fixed (`3c49c8d`) |
| RV-5 | Low | `deposit.c` has its own copies of `find_account` and the fee rule | Maintainability | - | Open |

## Defects

### RV-1 Transaction count overflow in `execute_deposit`

`load_accounts` accepts a transaction count up to 2147483647, but `execute_deposit`
increments it without a check. Withdrawal, transfer and paybill reject this case with
`ERR_CAPACITY_EXCEEDED`.

- **Steps:** account 00001 has the count 2147483647. Deposit 10.00 and log out.
- **Expected:** `ERR_CAPACITY_EXCEEDED`, nothing changes.
- **Actual:** the deposit is accepted and the file contains the count `-2147483648`.
  The next login stops with `ERR_FILE_CORRUPT`, for every customer.

Such a count needs an edited file or a very old account, but the result is a bank that
no longer opens.

### RV-2 Failed save changes the history

`save_session_files` replaces `transactions.csv` first and `accounts.csv` second. If
the second replacement fails, the first is not undone.

- **Steps (Windows):** keep `data/accounts.csv` open in another program that blocks
  replacing it, deposit 10.00 and log out.
- **Expected:** `ERR_FILE_WRITE` and both files unchanged.
- **Actual:** `ERR_FILE_WRITE`, the old balance, but the history contains the deposit.

## Other findings

**RV-3.** The shadow model of the fuzz runner takes the program's own answer as correct
and only checks the resulting files. With seed 20261226 and 150 scenarios, it reports
0 failures for the original program and also for the mutants P2-D1, P2-S1 and P3-D1,
which break the withdrawal limit and the balance limit. It does detect P2-V1, P3-V1
and P3-S1. Suggestion: calculate the expected acceptance for each request in the model.
The runner also uses an existing `build/bank.exe`, which may be out of date, and
`make test` builds `build/bank` without the `.exe`.

**RV-4.** The PowerShell command compiles only three source files and ends with
undefined references. Suggestion: `(Get-ChildItem src/*.c).FullName`, which the note
below the command already mentions.

**RV-5.** A later change of the shared fee function or account search would not reach
deposits. Suggestion: use `find_account` and `calculate_fee`.

## Checked without findings

- Account numbers, owner names (length in characters, UTF-8, commas, quotes), amounts
  and company codes follow GR-01, GR-02 and FR-04. Large amounts do not overflow.
- Missing file, bad header, wrong number of fields, bad values and duplicate numbers
  stop the program without changing the files. LF, CRLF and a missing final line break
  are accepted.
- Accounts are saved in ascending order and the history has the fields of FS-03.
- Deposit fees, balance limits after the fee, error priority and messages.
- Capacity at load: 1024 accounts are accepted and 1025 rejected (TC-RV-07, 08). The
  white-box report of Person 1 lists this case as untested.

A file saved as "CSV UTF-8" by Excel starts with a byte order mark and is rejected as
corrupt. This agrees with FS-01, but is good to know before the demonstration.

## Related findings in Person 2's module

Found while checking RV-1, in `src/account.c`:

- `disable` and `changeplan` have the same count overflow as RV-1. **Still open on
  2026-12-28.**
- `create` and `disable` do not check whether the history is full. After 2048 accepted
  changes in one session, one more of them was confirmed, and then the program crashed
  before saving, so the whole session was lost. `delete` and `changeplan` use the same
  unchecked function.
  Person 1 had already reported the missing check as R2-01 in
  `docs/review-person2.md`; the crash was confirmed here. **Fixed in `6ea60da`.**

## Proposed fix for RV-1 and RV-2

Tried only in a separate copy: all 15 unit test programs and 30 system tests pass, and
both scenarios above give the expected result. The author adopted it with small changes
in `3c49c8d`.

```diff
diff --git a/src/deposit.c b/src/deposit.c
index 03e840c..eaa79e9 100644
--- a/src/deposit.c
+++ b/src/deposit.c
@@ -1,5 +1,6 @@
 #include "deposit.h"

+#include <limits.h>
 #include <string.h>

 #include "validation.h"
@@ -115,7 +116,8 @@ BankError execute_deposit(BankState *state,
         return err;
     }

-    if (state->transaction_count >= MAX_TRANSACTIONS) {
+    if (state->transaction_count >= MAX_TRANSACTIONS
+        || account->transaction_count == INT_MAX) {
         return ERR_CAPACITY_EXCEEDED;
     }

diff --git a/src/file_io.c b/src/file_io.c
index ad2ea51..3a1e2cf 100644
--- a/src/file_io.c
+++ b/src/file_io.c
@@ -282,6 +282,28 @@ static bool replace_file(const char *source, const char *destination)
 #endif
 }

+/* Replaces both files or, if one replacement fails, neither of them. */
+static bool replace_both(const char *accounts_temp, const char *accounts_path,
+                         const char *history_temp, const char *history_path)
+{
+    char backup[TEMP_PATH_BUF];
+    bool has_backup;
+
+    snprintf(backup, sizeof backup, "%s.bak", history_path);
+    has_backup = replace_file(history_path, backup);   /* false on a first run */
+    if (replace_file(history_temp, history_path)) {
+        if (replace_file(accounts_temp, accounts_path)) {
+            remove(backup);
+            return true;
+        }
+        remove(history_path);
+    }
+    if (has_backup) {
+        replace_file(backup, history_path);
+    }
+    return false;
+}
+
 BankError save_session_files(BankState *state)
 {
     char accounts_temp[TEMP_PATH_BUF];
@@ -303,8 +325,8 @@ BankError save_session_files(BankState *state)

     if (write_file(accounts_temp, state, write_accounts)
         && write_file(transactions_temp, state, write_transactions)
-        && replace_file(transactions_temp, state->transactions_path)
-        && replace_file(accounts_temp, state->accounts_path)) {
+        && replace_both(accounts_temp, state->accounts_path,
+                        transactions_temp, state->transactions_path)) {
         return BANK_OK;
     }
     remove(accounts_temp);
```
