# Test Plan — Banking System (SQA Course Project)

## 1. Scope

One modular C command-line banking simulator. One session per run: login →
commands → logout. Local CSV files (`accounts.csv`, `transactions.csv`), no
database, no network. This plan is written before any implementation code so
expected results can never be copied from the program's own output.

## 2. Risks

| Risk | Why it matters | Mitigation |
|---|---|---|
| Floating-point rounding on money | GR-02 requires integer kuruş; a `float`/`double` slip anywhere silently corrupts balances | Shared header (`include/money.h`) defines the single integer money type; no other file may declare its own monetary type |
| Fee/limit check ordering | GR-05/GR-06 require checking the *final* balance after fees before mutating any account; an early-return bug double-charges or under-charges | Dedicated unit tests per boundary (e.g. "needs 500.05 to withdraw 500.00") before the transaction code is reviewed |
| Partial writes on abrupt EOF | FR-10: if input ends before `logout`, both CSV files must stay untouched | System test that feeds EOF mid-session and diffs both files byte-for-byte against the pre-session copies |
| Error-priority ambiguity | GR-06: several rules can fail on the same input (e.g. malformed amount *and* wrong role) | A single documented priority order in the README; one test per ordered pair of competing rules |
| Session counters reset incorrectly | GR-04: limits are per-login, administrators exempt | Boundary tests at login-reset and a dedicated admin-exemption test |
| Mutant that cannot compile/run | Wastes a mutant slot | Each mutant is a single, minimal source change verified to build before counting toward M |
| Three people, one CSV format | Divergent assumptions about field order/emptiness break integration | `FS-01`–`FS-03` examples in the brief (Section 4) are the single source of truth; integration tests diff against those exact rows |

## 3. Test Levels

| Level | What it demonstrates | Completion criterion |
|---|---|---|
| Unit | Individual C functions: amount/account parsing, fee calculation, limit accumulation, account lookup | Every function listed in the RTM has at least one passing positive and one negative unit test |
| Integration | Modules exchange data correctly (e.g. a transfer updates both accounts and produces exactly one `transactions.csv` row) | Every cross-module data path in Section 2 of the brief (FR-02–FR-09) has at least one integration test |
| System | Full CLI sessions; compare console output and both CSV files against expected, then reload saved balances | The worked example in Section 4.3 of the brief reproduces exactly; at least one full standard and one full admin session pass |
| Acceptance | Customer and admin scenarios defined against the requirements *before* running them | Every FR-xx and GR-xx has a scripted acceptance scenario with a pre-written expected outcome |

Gray-box knowledge (e.g. knowing the limit counters are summed in kuruş, or
that a transfer validates both account checks before mutating either one) is
used to pick unit/integration tests that a pure black-box tester could not
derive — each such test says explicitly which internal detail motivated it.

## 4. Input Data Strategy

**Equivalence partitioning.** Valid/invalid classes per input: command name,
role (standard/admin), owner name (1–20 chars incl. non-space vs. 0 or 21+,
or containing `,`/`"`), account number (5 digits 00001–99999 vs.
malformed/out-of-range), amount (positive with ≤2 decimals vs. negative,
zero on a monetary command, >2 decimals, non-numeric), company code
(EC/CQ/FI vs. anything else), and file state (present & well-formed vs.
missing vs. corrupt record). One representative per class is chosen and
justified in the test cases, not invented ad hoc.

**Boundary value analysis.** Name length (0/1/20/21), account range
(00000/00001/99999/100000), balance range after fees (0.00/−0.01,
99,999.99/100,000.00), and cumulative session limits reached incrementally
across several commands (e.g. 499.99 → 500.00 → 500.01 total withdrawn).

**Robustness / shotgun testing.** A fixed-seed generator produces ≥100
random inputs/scenarios (malformed commands, out-of-range bytes, wrong
argument counts). Each run checks an invariant — a rejected request leaves
every balance, counter and file byte-for-byte unchanged — rather than a
specific expected string. The seed, generator, pass/fail totals and any
reproducible failure are recorded in one run summary.

## 5. Expected Results

Every test case records its expected console message, resulting balance(s),
counters and CSV rows **before** the corresponding code is written (Section
2, "Her özellikte izlenecek sıra" of the task brief). A test is not
considered written until this expected section is filled in from the
requirements document, not from a program run.

## 6. Output Coverage

Console messages, `accounts.csv` rows and `transactions.csv` rows are
partitioned separately. Small finite output sets (e.g. the two account
status values `A`/`D`, the two plans `SP`/`NP`) are covered exhaustively;
larger sets (e.g. all distinct rejection messages) are sampled by error
class, one representative per class, with the sampling rule stated next to
the test case.

## 7. White-Box Completion Criteria

| Technique | Completion criterion |
|---|---|
| Statement coverage | 100% of executable statements in the banking logic, or every unreached statement explicitly listed and justified |
| Decision coverage | Every branch outcome (incl. `switch` cases) taken at least once; missing outcomes listed |
| Condition coverage | For each of ≥2 compound decisions, every atomic condition shown true and false at least once; conditions skipped by short-circuit evaluation marked separately |
| Loop coverage | ≥2 loops exercised at 0, 1, 2 and many iterations where feasible; infeasible cases explained |
| Basic block / path coverage | CFG drawn for 2 nontrivial functions per person; every feasible independent path linked to a test, infeasible paths explained |
| Data-flow coverage | ≥2 variables (≥1 multiply-defined) in one function; all five criteria (All-Defs, All-Uses, All C-Uses/Some P-Uses, All P-Uses/Some C-Uses, All P-Uses) satisfied or gaps justified |

## 8. Mutation Testing Plan

3 mutants per person (1 value, 1 decision, 1 statement mutation) = 9 total.
Each mutant: single change from the same baseline, unique ID, recorded
author. Baseline suite must pass 100% on the original before any mutant is
scored. `Mutation score % = 100 × K / (M − E)` (K = killed, M = valid
mutants, E = justified equivalent mutants). Non-equivalent survivors get a
new test, which is first verified against the original program, then the
full 9-mutant run is repeated for a second score. Both scores are reported.

## 9. Regression and Failure Testing

Every defect found keeps the test that reproduces it, plus the fix commit
it was closed by. One controlled requirement change (lowering a limit) is
demonstrated on a separate branch, with its own updated tests, then
reverted before submission — the submitted copy always has the original
rules.

## 10. Completion Criteria Summary

A requirement (FR/GR/FS) counts as tested only when it has: a positive
case, a negative case, and — where applicable — a boundary case, all
present in the RTM with a test ID. A task counts as *done* only once it has
passed code review, has passing tests, and is documented in the README/RTM
(per the team's task-board rule), not merely once it compiles.

## 11. Error Priority (to be finalized with the team, placeholder order)

1. Pre-login / wrong-session-state rejection (FR-01)
2. Malformed input (wrong format)
3. Role / permission violation (GR applicable to admin vs. standard)
4. Account-state violation (inactive/disabled/nonexistent/duplicate)
5. Business-rule violation (balance, session limit)

This order will be confirmed against the shared header/README once all
three modules are integrated, and is binding for every test that pits two
rules against each other.
