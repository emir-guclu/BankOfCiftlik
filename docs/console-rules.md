# BankOfCiftlik Console Rules

| Item | Value |
|---|---|
| Location | `docs/console-rules.md` |
| Status | Draft. All **[C]** rules are proposals until the team approves them (section 11.3) |
| Primary source | SQA Final Project PDF ("the specification") |
| Other inputs | `include/bank.h`, `docs/error-priority.md`, team task allocation |
| Header check | Codes, values and constants checked against the `bank.h` copy supplied for the 2026-12-26 review. Repeat the check if the header changes. |
| Audience | Implementers of all modules, authors of system tests |

## 1. Purpose and rule status

This document fixes the console protocol before implementation, so that a
recorded session can be replayed and its output compared exactly.

Every rule carries one of these labels:

| Label | Meaning | Can the team change it? |
|---|---|---|
| **[M]** | Mandatory. Stated in the specification; requirement ID given. | No |
| **[P]** | Agreed error priority, from `docs/error-priority.md`. GR-06 requires the team to document it. | Only by changing that file |
| **[C]** | Proposed team convention, pending approval. The specification leaves it open. | Yes, by team approval |

If anything here conflicts with the specification, the specification wins.

The specification also requires prompt order, accepted input formats and
messages to be documented in the README **[M, §2, §8.2]**. This file is the
source text for that README section, not a replacement for it.

## 2. General console conventions

### 2.1 Session model

| ID | Rule | Status |
|---|---|---|
| CR-01 | One program run handles one session. | [M] §2 |
| CR-02 | Commands are read from the console, and the program prompts for their parameters. | [M] §2 |
| CR-03 | Each successful operation is confirmed. | [M] §2 |
| CR-04 | A rejected request explains the error and allows another command. No balance, account detail, counter or transaction record changes, and no fee is charged. | [M] GR-06 |
| CR-05 | The user selects a command by its menu number at the `Select:` prompt. The full command name is also accepted for backward compatibility. Parameters are entered on later lines, one per prompt. | [C] |
| CR-06 | A banner (`=== Bank of Ciftlik ===`) is printed at startup. Before login, a menu shows `[1] Login` and `[0] Exit`. After login, a numbered menu lists available commands (standard: 1-4 + 0; admin: 1-8 + 0). The menu is reprinted after each command completes. | [C] |

### 2.2 Input lines

| ID | Rule | Status |
|---|---|---|
| CR-07 | A line ends at LF. One CR directly before the LF is removed, so LF and CRLF input behave the same. | [C] |
| CR-08 | Nothing else is trimmed. Leading and trailing spaces are part of the value. | [C] |
| CR-09 | All input is case-sensitive: commands and roles are lowercase, company codes uppercase. For owner names, case sensitivity is mandatory. | [C]; names [M] GR-01 |
| CR-10 | A final line without LF, followed by EOF, is processed as a complete line. | [C] |
| CR-11 | EOF with no pending characters is end of input, not an empty line. | [C] |
| CR-12 | A line is always consumed up to its LF, however long it is. Excess characters never become the next input. | [C], supports GR-06 |
| CR-13 | A line longer than 255 bytes (excluding its terminator), or containing a NUL byte, is malformed for the field being read. | [C] |

### 2.3 Output

| ID | Rule | Status |
|---|---|---|
| CR-14 | All prompts and messages go to stdout. Nothing is written to stderr. | [C] |
| CR-15 | Every prompt and message is one full line ending in a newline. The user types on the line below the prompt. | [C] |
| CR-16 | stdout is flushed after each prompt and before exit. | [C] |
| CR-17 | Success lines start with `OK: `. Error lines start with `ERROR [<code>]: `, where `<code>` is the `BankError` name in `bank.h`. | [C] |
| CR-18 | Each request produces exactly one success or error line. | One error: [P]; one line: [C] |
| CR-19 | Money is printed with a decimal point, exactly two decimals and no thousands separator, followed by ` TL`. Example: `1299.95 TL`. | [C], matches CSV format in §4 |
| CR-20 | Output has no timestamps, colors, file paths, random values or locale-dependent text. Fixed message text is ASCII. | [C] |
| CR-21 | Input is not echoed by the program. | [C] |

CR-15 matters for testing: with redirected input nothing is echoed, so
same-line prompts would run together in captured output.

On Windows, the test harness converts CRLF to LF in captured output before
comparison. **[C]**

### 2.4 Exit status

| Exit status | Situation | Status |
|---|---|---|
| `0` | Successful `logout` | [C] |
| `1` | Input ended before `logout` | [C] |
| `2` | Program stopped because of a file or load-capacity error | [C] |

## 3. Request processing

### 3.1 Processing steps

This order applies the priority in `docs/error-priority.md` to a prompted
console. Collecting all parameters before validating them is a convention
**[C]**. It gives each accepted command a fixed number of input lines.

1. Print the appropriate menu and `Select:` prompt, then read one line.
   Before login: pre-login menu (`[1] Login`, `[0] Exit`).
   After login: standard or admin command menu.
   The input may be a menu number or a command name (backward compatible).
2. Apply the **command-stage checks** (section 3.2). On failure, print the error
   (or "Invalid selection. Try again." for unrecognized pre-login input)
   and return to step 1. No parameter prompt is shown.
3. Print **all** parameter prompts in order, reading one line after each. Do not
   report errors between prompts.
4. Apply the **request-stage checks** (section 3.3). Report only the first
   failure and return to step 1.
5. Apply the change in memory, print the success line and return to step 1.
   After a successful `logout` (menu number `0`), exit.

`login` differs because its second prompt depends on the role. See section 5.1.

### 3.2 Command-stage checks

| Order | Condition | Error | Basis |
|---|---|---|---|
| 1 | No session, and the line is not exactly `login`. This includes `logout`, unknown text and an empty line. | `ERR_NO_SESSION` | [M] FR-01; [P] rank 1 before 2 |
| 2 | Session active, and the line is `login` | `ERR_ALREADY_LOGGED_IN` | [M] FR-01; rank 1 [C] |
| 3 | Standard session, and the line is `create`, `delete`, `disable` or `changeplan` | `ERR_UNAUTHORIZED` | [M] §2.3; [P] rank 1 |
| 4 | Session active, and the line is not a command name | `ERR_INVALID_COMMAND` | [P] rank 2 |

### 3.3 Request-stage checks

Ranks 1 to 5 and their order come from `error-priority.md` **[P]** and are not
changed here. That file does not order checks within a rank, and it does not
mention some checks (gaps E-2 to E-4). The order inside each rank, and the
placement of unlisted checks, are proposed **[C]**.

**A check runs only when the data it needs is usable [C].** For example, an owner
mismatch can be detected only if the initiating account number is well formed
and exists, and the entered owner name is well formed. Otherwise the check is
skipped and evaluation continues.

| Rank | Order | Check | Error |
|---|---|---|---|
| 1 Authorization | 1.1 | Admin (except `create`): entered owner differs from the initiating account's owner | `ERR_OWNER_MISMATCH` |
| | 1.2 | Standard: initiating account belongs to another owner (placement [C]) | `ERR_UNAUTHORIZED` |
| 2 Format | 2.1 | First malformed parameter, in prompt order | `ERR_INVALID_ACCOUNT_ID`, `ERR_INVALID_OWNER_NAME`, `ERR_INVALID_COMPANY` or `ERR_INVALID_AMOUNT` |
| 3 Existence and status | 3.1 | Account not found (source, then target) | `ERR_ACCOUNT_NOT_FOUND` |
| | 3.2 | Account disabled (source, then target); not checked for `delete` | `ERR_ACCOUNT_DISABLED` |
| | 3.3 | `create`: number already exists | `ERR_DUPLICATE_ACCOUNT` |
| | 3.4 | `transfer`: source equals target | `ERR_SAME_ACCOUNT` |
| | 3.5 | Account created in this session (source, then target) (placement [C]) | `ERR_NEW_ACCOUNT_LOCKED` |
| | 3.6 | `create`: number deleted in this session (placement [C]) | `ERR_DELETED_ID_REUSED` |
| | 3.7 | `changeplan`: account is already NP (placement [C]) | `ERR_ALREADY_NP` |
| 4 Session limit | 4.1 | Standard only: cumulative limit would be exceeded | `ERR_WITHDRAWAL_LIMIT`, `ERR_TRANSFER_LIMIT` or `ERR_PAYBILL_LIMIT` |
| 5 Balance range | 5.1 | Initiating account's result is below 0.00 | `ERR_INSUFFICIENT_FUNDS` |
| | 5.2 | A resulting balance is above 99,999.99 (initiating account, then target) | `ERR_BALANCE_OVERFLOW` |
| After 5 [C] | 6.1 | A fixed-size table in `bank.h` is full | `ERR_CAPACITY_EXCEEDED` |

## 4. Accepted and rejected input

### 4.1 Commands

Accepted by menu number **[C]**: `1` (withdrawal), `2` (transfer), `3` (paybill),
`4` (deposit), `5` (create), `6` (delete), `7` (disable), `8` (changeplan),
`0` (logout). Numbers `5`-`8` are accepted only in admin mode.

Also accepted by full name (backward compatible) **[M, §2]**: `login`, `logout`,
`withdrawal`, `transfer`, `paybill`, `deposit`, `create`, `delete`, `disable`,
`changeplan`.

| Input during an active session | Result | Status |
|---|---|---|
| `4` or `deposit` | Accepted (deposit) | [C] / [M] |
| `Deposit`, `DEPOSIT` | `ERR_INVALID_COMMAND` | [C] CR-09 |
| ` deposit`, `deposit ` | `ERR_INVALID_COMMAND` | [C] CR-08 |
| `withdraw`, `change plan` | `ERR_INVALID_COMMAND` | [M] §2 names |
| `withdrawal 00001 50.00` | `ERR_INVALID_COMMAND` | [C] CR-05 |
| `9`, empty line | `ERR_INVALID_COMMAND` | [C] |

### 4.2 Roles

The two roles are mandatory **[M, FR-01]**. The words typed to select them are
proposed **[C]**.

| Accepted | Rejected with `ERR_LOGIN_FAILED` |
|---|---|
| `standard`, `admin` | `Standard`, `ADMIN`, `administrator`, `1`, `admin `, empty line |

### 4.3 Account numbers

Exactly five ASCII digits, from `00001` to `99999`. Leading zeros are preserved.
**[M, GR-01]**

| Accepted | Rejected with `ERR_INVALID_ACCOUNT_ID` |
|---|---|
| `00001`, `00042`, `99999` | `00000`, `0001`, `000001`, `12X45`, `-0001`, ` 00001`, `00001 `, empty line |

### 4.4 Owner names

| Rule | Status |
|---|---|
| 1 to 20 characters, at least one of them not a space | [M] GR-01 |
| Internal spaces allowed | [M] GR-01 |
| Commas, double quotes and line breaks excluded | [M] GR-01 |
| Exact comparison, including case | [M] GR-01 |
| Leading and trailing spaces are kept and count toward length and comparison | [C] CR-08 |
| A name made only of spaces and tabs is rejected | Spaces [M]; tabs [C] |
| A character is one UTF-8 code point; invalid UTF-8 is rejected | [C]; see gap B-2 |

| Accepted | Rejected with `ERR_INVALID_OWNER_NAME` |
|---|---|
| `A`, `Ahmet`, `Zeynep Kaya`, `ABCDEFGHIJKLMNOPQRST` (20) | Empty line, spaces only, `ABCDEFGHIJKLMNOPQRSTU` (21), `Kaya,Zeynep`, `Ali "Can"` |

`ahmet` is well formed but does not match `Ahmet`. It therefore leads to
`ERR_LOGIN_FAILED` at login or `ERR_OWNER_MISMATCH` in an admin request.

### 4.5 Monetary amounts

Format: one or more digits, optionally followed by a decimal point and one or
two digits. Values are stored as integer kuruş **[M, GR-02]**, using the
`bank.h` type `Kurus` (`int64_t`).

| Input | Monetary command | Initial balance | Status |
|---|---|---|---|
| `0.01` | Accepted | Accepted | [M] |
| `10`, `10.5`, `10.50` | Accepted | Accepted | [M] |
| `0010.50` | Accepted as 10.50 | Accepted as 10.50 | [M]: format does not exclude leading zeros |
| `0`, `0.0`, `0.00` | `ERR_INVALID_AMOUNT` | Accepted | Rule [M]; code and rank 2 [C] |
| `10.555`, `10.`, `.50` | `ERR_INVALID_AMOUNT` | `ERR_INVALID_AMOUNT` | [M] |
| `-5`, `+5`, `abc`, `1e3` | `ERR_INVALID_AMOUNT` | `ERR_INVALID_AMOUNT` | [M] |
| `10,50`, `1,000.00`, `10 TL` | `ERR_INVALID_AMOUNT` | `ERR_INVALID_AMOUNT` | [M] |
| ` 10`, `10 `, empty line | `ERR_INVALID_AMOUNT` | `ERR_INVALID_AMOUNT` | Empty [M]; spaces [C] CR-08 |

Constants in `bank.h`, all consistent with GR-03 to GR-05:

| Constant | Kuruş | TL |
|---|---|---|
| `BALANCE_MIN_KURUS` / `BALANCE_MAX_KURUS` | 0 / 9999999 | 0.00 / 99,999.99 |
| `FEE_SP_KURUS` / `FEE_NP_KURUS` | 5 / 10 | 0.05 / 0.10 |
| `LIMIT_WITHDRAWAL_KURUS` | 50000 | 500.00 |
| `LIMIT_TRANSFER_KURUS` | 100000 | 1,000.00 |
| `LIMIT_PAYBILL_KURUS` (per company) | 200000 | 2,000.00 |

**Very large amounts [C].** A well-formed amount too large for `Kurus` is not
malformed. It is treated as larger than every limit and balance, so it is
rejected at rank 4 or 5 and must never cause integer overflow.

An initial balance of `100000.00` is well formed but out of range, so it gives
`ERR_BALANCE_OVERFLOW`. **[M, GR-03; code C]**

### 4.6 Company codes

Accepted **[M, FR-04]**: `EC` (electricity), `CQ` (credit card), `FI`
(internet).

| Rejected with `ERR_INVALID_COMPANY` | Status |
|---|---|
| `XX`, `ECC`, `E`, empty line | [M] |
| `ec`, `Ec`, `EC ` | [C] CR-08, CR-09 |

## 5. Prompts and parameter order

Prompt wording and parameter order are proposed **[C]**. The set of parameters
is mandatory **[M, §2]**.

| Prompt ID | Exact text |
|---|---|
| PR-CMD | `Enter command:` |
| PR-ROLE | `Enter role (standard/admin):` |
| PR-OWNER | `Enter owner name:` |
| PR-ACC | `Enter account number:` |
| PR-SRC | `Enter source account number:` |
| PR-TGT | `Enter target account number:` |
| PR-COMP | `Enter company code (EC/CQ/FI):` |
| PR-AMT | `Enter amount:` |
| PR-INIT | `Enter initial balance:` |

| Command | Req. | Standard session | Admin session |
|---|---|---|---|
| `login` | FR-01 | PR-ROLE, PR-OWNER | PR-ROLE |
| `logout` | FR-10 | None | None |
| `withdrawal` | FR-02 | PR-ACC, PR-AMT | PR-ACC, PR-OWNER, PR-AMT |
| `transfer` | FR-03 | PR-SRC, PR-TGT, PR-AMT | PR-SRC, PR-OWNER, PR-TGT, PR-AMT |
| `paybill` | FR-04 | PR-ACC, PR-COMP, PR-AMT | PR-ACC, PR-OWNER, PR-COMP, PR-AMT |
| `deposit` | FR-05 | PR-ACC, PR-AMT | PR-ACC, PR-OWNER, PR-AMT |
| `create` | FR-06 | Rejected, no prompts | PR-ACC, PR-OWNER, PR-INIT |
| `delete` | FR-07 | Rejected, no prompts | PR-ACC, PR-OWNER |
| `disable` | FR-08 | Rejected, no prompts | PR-ACC, PR-OWNER |
| `changeplan` | FR-09 | Rejected, no prompts | PR-ACC, PR-OWNER |

In an admin session the owner prompt always follows the initiating account
number.

### 5.1 Login sequence

| Step | Action | On failure |
|---|---|---|
| 1 | Prompt PR-ROLE and check the role | `ERR_LOGIN_FAILED`; no owner prompt |
| 2 | Standard only: prompt PR-OWNER and check its format | `ERR_INVALID_OWNER_NAME` |
| 3 | Load `accounts.csv` | File or capacity error; the program stops (section 7.4) |
| 4 | Standard only: match the name to at least one active account | `ERR_LOGIN_FAILED` |
| 5 | Start the session with all limit totals at zero | - |

Loading the file at login, matching an active account and staying logged out
after a failure are mandatory **[M, FR-01, FS-01]**. The step order is proposed
**[C]**. Each attempt that reaches step 3 reads the file again **[C]**.

## 6. Standard and admin sessions

| Topic | Standard | Admin | Status |
|---|---|---|---|
| Login | Owner name of at least one active account | Role only; no password or name | [M] FR-01 |
| Initiating account | Only own active accounts | Any eligible account | [M] FR-01 |
| Owner name in monetary commands | Not asked; the session owner is used | Required; must match the initiating account (the source for a transfer) | [M] FR-01 |
| Transfer target | Any other active account | Any other active account | [M] FR-01, FR-03 |
| Target owner's name | Never asked | Never asked | [C] |
| Admin commands | Rejected | Allowed | [M] §2.3 |
| Owner name in `delete`, `disable`, `changeplan` | - | Required; must match | [M] §2.3 |
| Owner name in `create` | - | Name of the new owner; nothing to match | [M] FR-06 |
| Session limits | Apply across all accounts with the same owner name | Exempt | [M] GR-04 |
| Fees on monetary commands | Charged | Charged | [M] GR-05 |

An account created in this session accepts no further operation until the next
session, including as a transfer target. **[M, FR-06]**

## 7. Messages

The existence of each confirmation and error explanation is mandatory
**[M, §2, GR-06]**. The exact wording is proposed **[C]**. Text in `<...>` is
replaced; everything else is literal.

### 7.1 Success messages (`BANK_OK`)

| ID | Command | Template |
|---|---|---|
| MS-01 | `login` (standard) | `OK: Logged in as standard user <owner>.` |
| MS-02 | `login` (admin) | `OK: Logged in as administrator.` |
| MS-03 | `logout` | `OK: Logged out. Files saved.` |
| MS-04 | `withdrawal` | `OK: Withdrew <amount> TL from account <id>. Fee: <fee> TL. Balance: <balance> TL.` |
| MS-05 | `transfer` | `OK: Transferred <amount> TL from account <source> to account <target>. Fee: <fee> TL. Balance: <balance> TL.` |
| MS-06 | `paybill` | `OK: Paid <amount> TL to <company> from account <id>. Fee: <fee> TL. Balance: <balance> TL.` |
| MS-07 | `deposit` | `OK: Deposited <amount> TL to account <id>. Fee: <fee> TL. Balance: <balance> TL.` |
| MS-08 | `create` | `OK: Created account <id> for <owner>. Plan: SP. Balance: <balance> TL.` |
| MS-09 | `delete` | `OK: Deleted account <id>.` |
| MS-10 | `disable` | `OK: Disabled account <id>.` |
| MS-11 | `changeplan` | `OK: Changed account <id> to plan NP.` |

- `<balance>` is the initiating account's balance after the fee. The target's
  balance is never shown.
- MS-03 is printed only after both files have been saved.

### 7.2 Error messages

The numbers are the values that result from the enum in `bank.h`. Only the
symbolic name is printed. Ranks 1 to 5 are those of `error-priority.md`.

| Value | Code | Rank | Exact output | Req. |
|---|---|---|---|---|
| 100 | `ERR_NO_SESSION` | 1 | `ERROR [ERR_NO_SESSION]: No active session. Log in first.` | FR-01 |
| 101 | `ERR_ALREADY_LOGGED_IN` | 1 | `ERROR [ERR_ALREADY_LOGGED_IN]: A session is already active.` | FR-01 |
| 102 | `ERR_LOGIN_FAILED` | Login | `ERROR [ERR_LOGIN_FAILED]: Login failed. Check the role and owner name.` | FR-01 |
| 103 | `ERR_UNAUTHORIZED` | 1 | `ERROR [ERR_UNAUTHORIZED]: You are not authorized to perform this operation.` | FR-01, §2.3 |
| 104 | `ERR_OWNER_MISMATCH` | 1 | `ERROR [ERR_OWNER_MISMATCH]: Owner name does not match the account.` | FR-01, §2.3 |
| 200 | `ERR_INVALID_COMMAND` | 2 | `ERROR [ERR_INVALID_COMMAND]: Unknown or malformed command.` | GR-06 |
| 201 | `ERR_INVALID_ACCOUNT_ID` | 2 | `ERROR [ERR_INVALID_ACCOUNT_ID]: Invalid account number. Use five digits from 00001 to 99999.` | GR-01 |
| 202 | `ERR_INVALID_OWNER_NAME` | 2 | `ERROR [ERR_INVALID_OWNER_NAME]: Invalid owner name. Use 1-20 characters, not all spaces, without commas or double quotes.` | GR-01 |
| 203 | `ERR_INVALID_AMOUNT` | 2 | `ERROR [ERR_INVALID_AMOUNT]: Invalid amount. Use digits with at most two decimals. Monetary commands require a positive amount.` | GR-02 |
| 204 | `ERR_INVALID_COMPANY` | 2 | `ERROR [ERR_INVALID_COMPANY]: Invalid company code. Use EC, CQ or FI.` | FR-04 |
| 300 | `ERR_ACCOUNT_NOT_FOUND` | 3 | `ERROR [ERR_ACCOUNT_NOT_FOUND]: Account not found.` | FR-02 to FR-05, FR-07 to FR-09 |
| 301 | `ERR_ACCOUNT_DISABLED` | 3 | `ERROR [ERR_ACCOUNT_DISABLED]: Account is disabled.` | GR-03, FR-08, FR-09 |
| 302 | `ERR_DUPLICATE_ACCOUNT` | 3 | `ERROR [ERR_DUPLICATE_ACCOUNT]: Account number already exists.` | FR-06 |
| 303 | `ERR_SAME_ACCOUNT` | 3 | `ERROR [ERR_SAME_ACCOUNT]: Source and target accounts must be different.` | FR-03 |
| 304 | `ERR_NEW_ACCOUNT_LOCKED` | 3 [C] | `ERROR [ERR_NEW_ACCOUNT_LOCKED]: Account was created in this session and is locked until the next session.` | FR-06 |
| 305 | `ERR_DELETED_ID_REUSED` | 3 [C] | `ERROR [ERR_DELETED_ID_REUSED]: Account number was deleted in this session and cannot be reused.` | FR-07 |
| 306 | `ERR_ALREADY_NP` | 3 [C] | `ERROR [ERR_ALREADY_NP]: Account is already on plan NP.` | FR-09 |
| 400 | `ERR_WITHDRAWAL_LIMIT` | 4 | `ERROR [ERR_WITHDRAWAL_LIMIT]: Session withdrawal limit of 500.00 TL would be exceeded.` | GR-04 |
| 401 | `ERR_TRANSFER_LIMIT` | 4 | `ERROR [ERR_TRANSFER_LIMIT]: Session transfer limit of 1000.00 TL would be exceeded.` | GR-04 |
| 402 | `ERR_PAYBILL_LIMIT` | 4 | `ERROR [ERR_PAYBILL_LIMIT]: Session bill payment limit of 2000.00 TL for this company would be exceeded.` | GR-04 |
| 500 | `ERR_INSUFFICIENT_FUNDS` | 5 | `ERROR [ERR_INSUFFICIENT_FUNDS]: Insufficient balance after amount and fee.` | GR-03, GR-05 |
| 501 | `ERR_BALANCE_OVERFLOW` | 5 | `ERROR [ERR_BALANCE_OVERFLOW]: Resulting balance would exceed 99999.99 TL.` | GR-03 |
| 600 | `ERR_FILE_MISSING` | File | `ERROR [ERR_FILE_MISSING]: Accounts file is missing or cannot be opened.` | FS-01 |
| 601 | `ERR_FILE_CORRUPT` | File | `ERROR [ERR_FILE_CORRUPT]: Accounts file contains an unreadable record.` | FS-01 |
| 602 | `ERR_FILE_WRITE` | File | `ERROR [ERR_FILE_WRITE]: Session files could not be saved.` | FR-10, FS-01, FS-03 |
| 603 | `ERR_CAPACITY_EXCEEDED` | After 5 [C] | `ERROR [ERR_CAPACITY_EXCEEDED]: Program capacity exceeded.` | Design limit |
| 604 | `ERR_EOF_ABORT` | End of input | `ERROR [ERR_EOF_ABORT]: Input ended before logout. Changes discarded; files not modified.` | FR-10 |

### 7.3 Special situations

| Situation | Behavior | Status |
|---|---|---|
| Unknown command, no session | `ERR_NO_SESSION` | [M] FR-01; [P] |
| Unknown command, active session | `ERR_INVALID_COMMAND` | [M] GR-06; code [C] |
| Any command except `login` before login, including `logout` | `ERR_NO_SESSION`; no prompts; files untouched | [M] FR-01 |
| Repeated `login` | `ERR_ALREADY_LOGGED_IN`; no prompts; active session and limit totals unchanged | [M] FR-01; no prompts [C] |
| Failed login | User stays logged out and may try again | [M] FR-01 |
| Malformed parameter | Remaining prompts are still shown, then one error | Rejection [M] GR-06; timing [C] |
| Missing parameter (empty line) | Treated as a malformed value for that field | [C] |
| Missing parameter (EOF) | Treated as EOF before `logout` | [M] FR-10 |

### 7.4 File errors, capacity and EOF

| Situation | Output | Effect on files | Next step |
|---|---|---|---|
| `accounts.csv` missing or cannot be opened | `ERR_FILE_MISSING` | Unchanged [M] FS-01 | Stop [M]; exit 2 [C] |
| A record in `accounts.csv` cannot be read | `ERR_FILE_CORRUPT` | Unchanged [M] FS-01 | Stop [M]; exit 2 [C] |
| More accounts than `MAX_ACCOUNTS` (1024) at load | `ERR_CAPACITY_EXCEEDED` [C] | Unchanged [C] | Stop; exit 2 [C] |
| In-session table is full | `ERR_CAPACITY_EXCEEDED` [C] | Unchanged | Request rejected; session continues [C] |
| Saving fails at `logout` | `ERR_FILE_WRITE` instead of MS-03 [C] | Original files should be preserved where possible [C] | Stop; exit 2 [C] |
| EOF at any prompt before a successful `logout`, including before login | `ERR_EOF_ABORT` | Both files untouched [M] FR-10 | Exit 1 [C] |

- On EOF inside a command, the incomplete request is dropped. The error line
  follows the last prompt.
- `transactions.csv` is not read at login, so its absence is not an error. **[C]**

## 8. Example sessions for system tests

> **These are expected results, not executed test results.** They were derived
> from the specification and the proposed conventions before implementation.
> Record actual output and pass/fail verdicts separately, after running the tests.

**Notation.** Lines starting with `<< ` are stdin, without the marker. All other
lines are the expected stdout. A harness can split each block mechanically.

**Fixture F1**, used by every example unless stated (from specification §4.1):

```csv
account_id,owner,status,balance,plan,transaction_count
00001,Ahmet,A,1500.00,SP,0
00002,Mehmet,A,300.00,NP,0
00003,Ayse,D,50.00,SP,0
```

### EX-01 Standard session from specification §4.3

Covers FR-01, FR-02, FR-03, FR-04, FR-10, GR-04, GR-05, GR-06, FS-01 to FS-03.

```text
Enter command:
<< login
Enter role (standard/admin):
<< standard
Enter owner name:
<< Ahmet
OK: Logged in as standard user Ahmet.
Enter command:
<< withdrawal
Enter account number:
<< 00001
Enter amount:
<< 200.00
OK: Withdrew 200.00 TL from account 00001. Fee: 0.05 TL. Balance: 1299.95 TL.
Enter command:
<< withdrawal
Enter account number:
<< 00001
Enter amount:
<< 300.01
ERROR [ERR_WITHDRAWAL_LIMIT]: Session withdrawal limit of 500.00 TL would be exceeded.
Enter command:
<< transfer
Enter source account number:
<< 00001
Enter target account number:
<< 00002
Enter amount:
<< 100.00
OK: Transferred 100.00 TL from account 00001 to account 00002. Fee: 0.05 TL. Balance: 1199.90 TL.
Enter command:
<< paybill
Enter account number:
<< 00001
Enter company code (EC/CQ/FI):
<< EC
Enter amount:
<< 50.00
OK: Paid 50.00 TL to EC from account 00001. Fee: 0.05 TL. Balance: 1149.85 TL.
Enter command:
<< logout
OK: Logged out. Files saved.
```

Expected exit status: `0`. Expected `accounts.csv`:

```csv
account_id,owner,status,balance,plan,transaction_count
00001,Ahmet,A,1149.85,SP,3
00002,Mehmet,A,400.00,NP,1
00003,Ayse,D,50.00,SP,0
```

Expected `transactions.csv`:

```csv
command,account_id,target_id,owner,amount,company
withdrawal,00001,,,200.00,
transfer,00001,00002,,100.00,
paybill,00001,,,50.00,EC
```

### EX-02 Admin session

Covers FR-01, FR-02, FR-05 (rejected), FR-06 to FR-10, GR-04 exemption, GR-05,
GR-06, FS-01 to FS-03.

```text
Enter command:
<< login
Enter role (standard/admin):
<< admin
OK: Logged in as administrator.
Enter command:
<< create
Enter account number:
<< 00010
Enter owner name:
<< Zeynep Kaya
Enter initial balance:
<< 0
OK: Created account 00010 for Zeynep Kaya. Plan: SP. Balance: 0.00 TL.
Enter command:
<< deposit
Enter account number:
<< 00010
Enter owner name:
<< Zeynep Kaya
Enter amount:
<< 10.00
ERROR [ERR_NEW_ACCOUNT_LOCKED]: Account was created in this session and is locked until the next session.
Enter command:
<< delete
Enter account number:
<< 00003
Enter owner name:
<< Ayse
OK: Deleted account 00003.
Enter command:
<< create
Enter account number:
<< 00003
Enter owner name:
<< Ayse
Enter initial balance:
<< 0.00
ERROR [ERR_DELETED_ID_REUSED]: Account number was deleted in this session and cannot be reused.
Enter command:
<< changeplan
Enter account number:
<< 00001
Enter owner name:
<< Ahmet
OK: Changed account 00001 to plan NP.
Enter command:
<< changeplan
Enter account number:
<< 00001
Enter owner name:
<< Ahmet
ERROR [ERR_ALREADY_NP]: Account is already on plan NP.
Enter command:
<< withdrawal
Enter account number:
<< 00001
Enter owner name:
<< Ahmet
Enter amount:
<< 500.01
OK: Withdrew 500.01 TL from account 00001. Fee: 0.10 TL. Balance: 999.89 TL.
Enter command:
<< disable
Enter account number:
<< 00002
Enter owner name:
<< Mehmet
OK: Disabled account 00002.
Enter command:
<< logout
OK: Logged out. Files saved.
```

Expected exit status: `0`. Expected `accounts.csv`:

```csv
account_id,owner,status,balance,plan,transaction_count
00001,Ahmet,A,999.89,NP,2
00002,Mehmet,D,300.00,NP,1
00010,Zeynep Kaya,A,0.00,SP,1
```

Expected `transactions.csv`:

```csv
command,account_id,target_id,owner,amount,company
create,00010,,Zeynep Kaya,0.00,
delete,00003,,,,
changeplan,00001,,,,
withdrawal,00001,,,500.01,
disable,00002,,,,
```

### EX-03 Commands before login, failed login, repeated login

Covers FR-01, FR-10, GR-06, FS-03.

```text
Enter command:
<< logout
ERROR [ERR_NO_SESSION]: No active session. Log in first.
Enter command:
<< hello
ERROR [ERR_NO_SESSION]: No active session. Log in first.
Enter command:
<< login
Enter role (standard/admin):
<< Admin
ERROR [ERR_LOGIN_FAILED]: Login failed. Check the role and owner name.
Enter command:
<< login
Enter role (standard/admin):
<< standard
Enter owner name:
<< Ayse
ERROR [ERR_LOGIN_FAILED]: Login failed. Check the role and owner name.
Enter command:
<< login
Enter role (standard/admin):
<< standard
Enter owner name:
<< Ahmet
OK: Logged in as standard user Ahmet.
Enter command:
<< login
ERROR [ERR_ALREADY_LOGGED_IN]: A session is already active.
Enter command:
<< delete
ERROR [ERR_UNAUTHORIZED]: You are not authorized to perform this operation.
Enter command:
<< hello
ERROR [ERR_INVALID_COMMAND]: Unknown or malformed command.
Enter command:
<< logout
OK: Logged out. Files saved.
```

Expected exit status: `0`. `Ayse` fails because her only account is disabled.
The `accounts.csv` records should equal F1, and `transactions.csv` should contain
only its header.

### EX-04 EOF inside a command

Covers FR-10, GR-06. Input ends after the last `00001`.

```text
Enter command:
<< login
Enter role (standard/admin):
<< standard
Enter owner name:
<< Ahmet
OK: Logged in as standard user Ahmet.
Enter command:
<< withdrawal
Enter account number:
<< 00001
Enter amount:
<< 100.00
OK: Withdrew 100.00 TL from account 00001. Fee: 0.05 TL. Balance: 1399.95 TL.
Enter command:
<< transfer
Enter source account number:
<< 00001
Enter target account number:
ERROR [ERR_EOF_ABORT]: Input ended before logout. Changes discarded; files not modified.
```

Expected exit status: `1`. Both files should be byte-identical to their state
before the run.

### EX-05 Missing accounts file

Covers FS-01. Precondition: `accounts.csv` does not exist.

```text
Enter command:
<< login
Enter role (standard/admin):
<< admin
ERROR [ERR_FILE_MISSING]: Accounts file is missing or cannot be opened.
```

Expected exit status: `2`. No file should be created or changed.

### EX-06 Single rejected requests

Each row is an independent test on F1, run after a standard login as `Ahmet`.
Values are entered at successive prompts.

| ID | Command | Values entered | Expected error |
|---|---|---|---|
| EX-06a | `withdrawal` | `12X45`, `10.00` | `ERR_INVALID_ACCOUNT_ID` |
| EX-06b | `withdrawal` | `00001`, `10.555` | `ERR_INVALID_AMOUNT` |
| EX-06c | `withdrawal` | `00001`, empty line | `ERR_INVALID_AMOUNT` |
| EX-06d | `deposit` | `00001`, `0` | `ERR_INVALID_AMOUNT` |
| EX-06e | `paybill` | `00001`, `ec`, `50.00` | `ERR_INVALID_COMPANY` |
| EX-06f | `withdrawal` | `00002`, `10.00` | `ERR_UNAUTHORIZED` |
| EX-06g | `transfer` | `00001`, `00001`, `10.00` | `ERR_SAME_ACCOUNT` |
| EX-06h | `transfer` | `00001`, `00003`, `10.00` | `ERR_ACCOUNT_DISABLED` |
| EX-06i | `deposit` | `00001`, `98500.05` | `ERR_BALANCE_OVERFLOW` (result would be 100,000.00) |

### EX-07 Error-priority tests

These cover the adjacent-rank pairs required by `error-priority.md`. Each row is
an independent test on F1.

| ID | Ranks | Session | Input | Rules broken | Expected error |
|---|---|---|---|---|---|
| EX-07a | 1 vs 2 | None | Command line `withdrawal 12X45 50.00` | No session; malformed command | `ERR_NO_SESSION` |
| EX-07b | 1 vs 2 | Admin | `withdrawal`: `00001`, `Mehmet`, `abc` | Owner mismatch; malformed amount | `ERR_OWNER_MISMATCH` |
| EX-07c | 2 vs 3 | Ahmet | `transfer`: `00001`, `00099`, `abc` | Malformed amount; target not found | `ERR_INVALID_AMOUNT` |
| EX-07d | 3 vs 4 | Ahmet, after withdrawing `500.00` from `00001` | `withdrawal`: `00009`, `50.00` | Account not found; limit exceeded | `ERR_ACCOUNT_NOT_FOUND` |
| EX-07e | 4 vs 5 | Ahmet | `withdrawal`: `00001`, `1500.00` | Limit exceeded; insufficient funds | `ERR_WITHDRAWAL_LIMIT` |
| EX-07f | 1 vs 3 | Admin | `transfer`: `00001`, `Mehmet`, `00001`, `10.00` | Owner mismatch; same account | `ERR_OWNER_MISMATCH` |

### EX-08 Successful deposit

Covers FR-01, FR-05, FR-10, GR-03, GR-05, FS-01 to FS-03.

```text
Enter command:
<< login
Enter role (standard/admin):
<< standard
Enter owner name:
<< Ahmet
OK: Logged in as standard user Ahmet.
Enter command:
<< deposit
Enter account number:
<< 00001
Enter amount:
<< 100.00
OK: Deposited 100.00 TL to account 00001. Fee: 0.05 TL. Balance: 1599.95 TL.
Enter command:
<< logout
OK: Logged out. Files saved.
```

Calculation: 1,500.00 + 100.00 − 0.05 (SP fee) = 1,599.95 TL. The transaction
count of `00001` rises from 0 to 1; the fee is not counted separately (FS-02).

Expected exit status: `0`. Expected `accounts.csv`:

```csv
account_id,owner,status,balance,plan,transaction_count
00001,Ahmet,A,1599.95,SP,1
00002,Mehmet,A,300.00,NP,0
00003,Ayse,D,50.00,SP,0
```

Expected `transactions.csv` (the amount excludes the fee):

```csv
command,account_id,target_id,owner,amount,company
deposit,00001,,,100.00,
```

## 9. Rules for automated tests

All rules in this section are **[C]** unless marked.

1. Supply input through redirected stdin and capture stdout and exit status.
2. Reset both CSV files before each independent test. **[M, §7.3]**
3. Compare full stdout, both CSV files and the exit status. Comparing console
   and CSV output is mandatory **[M, §7.3]**.
4. After a rejected request, continue to `logout` and check that the saved data
   shows no effect from it.
5. For EOF and load errors, compare files byte for byte with copies taken before
   the run.
6. Take expected results from the specification and this document, never from
   program output.
7. A change to any prompt or message text must update this file, the README and
   the expected outputs in the same commit.

## 10. Requirement traceability

| Requirement | Sections | Examples |
|---|---|---|
| FR-01 Login | 3.2, 4.2, 5.1, 6, 7.3 | EX-01 to EX-05, EX-08 |
| FR-02 withdrawal | 5, 7.1 | EX-01, EX-02, EX-06, EX-07 |
| FR-03 transfer | 3.3, 5, 6, 7.1 | EX-01, EX-06, EX-07 |
| FR-04 paybill | 4.6, 5, 7.1 | EX-01, EX-06e |
| FR-05 deposit | 5, 7.1 | EX-08; rejections in EX-02, EX-06d, EX-06i |
| FR-06 create | 5, 6, 7.1 | EX-02 |
| FR-07 delete | 3.3, 5, 7.1 | EX-02 |
| FR-08 disable | 5, 7.1 | EX-02 |
| FR-09 changeplan | 3.3, 5, 7.1 | EX-02 |
| FR-10 Logout and EOF | 2.4, 7.3, 7.4 | EX-01 to EX-04, EX-08 |
| GR-01 Accounts | 4.3, 4.4 | EX-06a |
| GR-02 Money | 4.5 | EX-06b to EX-06d |
| GR-03 Balances | 3.3, 4.5 | EX-06h, EX-06i, EX-08 |
| GR-04 Limits | 3.3, 4.5, 6 | EX-01, EX-02, EX-07d, EX-07e |
| GR-05 Fees | 4.5, 6, 7.1 | EX-01, EX-02, EX-08 |
| GR-06 Rejection | 2.1, 3, 7 | EX-01 to EX-04, EX-06, EX-07 |
| FS-01 accounts.csv | 5.1, 7.4 | EX-01, EX-02, EX-05, EX-08 |
| FS-02 Counts | 8 | EX-01, EX-02, EX-08 |
| FS-03 transactions.csv | 7.4, 8 | EX-01, EX-02, EX-03, EX-08 |

These examples illustrate the protocol. They are not the complete test suite.

## 11. Gaps and open decisions

No shared file was changed. Each interim rule is a proposed convention **[C]**.

### 11.1 `include/bank.h`

| ID | Gap | Interim rule | Suggested follow-up |
|---|---|---|---|
| B-1 | No error code for an invalid role | Use `ERR_LOGIN_FAILED` | Consider `ERR_INVALID_ROLE` |
| B-2 | `OWNER_NAME_BUF` was originally 21 bytes (ASCII only), whereas GR-01 allows 20 UTF-8 characters. **Resolved in `f70203e`:** `OWNER_NAME_BUF` is now `OWNER_NAME_MAX_LEN * 4 + 1` (81 bytes). | Count UTF-8 code points (1–20); reject invalid UTF-8 sequences. | Resolved (`f70203e`) |
| B-3 | No separate code for a file that exists but cannot be opened | Use `ERR_FILE_MISSING` | None required |
| B-4 | `MAX_ACCOUNTS` (1024), `MAX_TRANSACTIONS` (2048) and `MAX_DELETED_IDS` (256) impose limits that the specification does not | Reject with `ERR_CAPACITY_EXCEEDED` | Record as a known limitation in the report, or use dynamic storage |
| B-5 | `ERR_UNAUTHORIZED` covers both admin-only commands and another customer's account | One shared message | None required |

### 11.2 `docs/error-priority.md`

The agreed five-rank order is used unchanged. These points are not covered by it.

| ID | Gap | Interim rule |
|---|---|---|
| E-1 | Examples use inline requests such as `withdrawal 00009 50.00`, but the specification requires prompts | Read them as shorthand for values entered at prompts |
| E-2 | No order for several failures within one rank | Section 3.3 |
| E-3 | Not listed: repeated login, standard user using another customer's account, new-account lock, deleted-number reuse, repeated `changeplan` | Rank 1 for the first two; rank 3 for the others |
| E-4 | Login, file and capacity errors have no rank | Sections 5.1, 3.3 and 7.4 |
| E-5 | An owner mismatch has rank 1 but depends on rank 2 and 3 facts | Check it first, but only when its data is usable (section 3.3) |

### 11.3 Decisions pending team approval

| ID | Proposed decision | Reference |
|---|---|---|
| D-1 | Resolve the owner-name buffer size before implementation (resolved in `f70203e`, 81 bytes) | B-2 |
| D-2 | Newline-terminated prompts; no parameters on the command line | CR-05, CR-15, E-1 |
| D-3 | Collect all parameters, then report one error | 3.1 |
| D-4 | No trimming; case-sensitive commands, roles and company codes; 255-byte line limit | CR-08, CR-09, CR-13 |
| D-5 | Check order within ranks and placement of unlisted checks | 3.3, E-2 to E-5 |
| D-6 | `ERR_UNAUTHORIZED` when a standard user uses another customer's account | 3.3 |
| D-7 | `ERR_LOGIN_FAILED` for an invalid role | B-1 |
| D-8 | Zero in a monetary command is a rank 2 error | 4.5 |
| D-9 | Stop after a failed save at `logout`, rather than allow a retry | 7.4 |
| D-10 | Reject requests beyond the fixed table sizes | B-4 |
| D-11 | Exact prompt and message texts, symbolic codes in output, exit statuses | 2.4, 5, 7 |