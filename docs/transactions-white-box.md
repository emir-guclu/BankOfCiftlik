# White box analysis of the transaction module

Condition coverage (specification section 6.1) and data flow coverage
(section 6.2) of `src/transactions.c`. Measured results, test IDs, commands,
compiler version and commit hash are in
[transactions-coverage-results.md](transactions-coverage-results.md). Line
numbers below refer to the commit and blob hash recorded there.

## How to reproduce

From the repository root, with Python 3, Git and a C11 `gcc` that includes `gcov`:

```powershell
python scripts/coverage_transactions.py
```

The script builds everything again, rewrites the results file and exits with 0
only if all tests pass and every obligation below is met. Another compiler can be
chosen with `--cc <path to gcc>`. Temporary files go to
`build/coverage-transactions/`, which Git ignores. To repeat a recorded run,
check out the recorded commit first; the script and the reports themselves are
not part of the measured files.

## Method

`gcov` measures lines and branches of the unmodified module. It cannot say which
test covered a condition or which definition reached a use. For that, the script
adds probes to a temporary copy of the module and runs the same tests again.
Probes only record values. The script also checks that every test has the same
verdict with and without them. It stops with an error if the analysed code no
longer matches the analysis.

A probe event belongs to the test ID printed next. If a test runs setup commands
before its check, their events count for that test ID.

**Test selection.** The four unit suites were designed from the requirements
(equivalence classes, boundaries, error priority). Gray box knowledge added
`TC-PB-32` (a value outside the `CompanyCode` list), the counter and history
capacity tests, and the tests of short circuit order. No test had to be added for
this analysis, because the existing suites already met both completion criteria.

## Condition coverage

**Completion criterion.** Every atomic condition is true at least once and false at
least once. Conditions skipped by short circuit evaluation are listed separately
and never counted as evaluated.

The module has five compound decisions, and all five are included.

| ID | Function | Decision | Meaning |
|---|---|---|---|
| CD-1 | `is_balance_in_range` | `A && B` | Balance is at least 0.00 and at most 99,999.99 |
| CD-2 | `commit_transaction` | `A && B` | There is a target and its counter is full |
| CD-3 | `check_initiator_format` | `A && B` | Admin session and malformed owner name |
| CD-4 | `check_transfer_accounts` | `A \|\| B` | Source or target account is unknown |
| CD-5 | `is_known_company` | `A \|\| B \|\| C` | Company is EC, CQ or FI |

**Achieved: 22 of 22 condition outcomes. No gaps.**

Short circuit evaluation matters for correctness in two places. In CD-2 it
prevents reading the counter of a missing target. In CD-3 it prevents reading the
owner name in a standard session, where the tests pass `NULL`.

Combinations that do not appear in the results:

| Decision | Combination | Reason |
|---|---|---|
| CD-1 | A false, B false | Infeasible: no balance is both below the minimum and above the maximum |
| CD-5 | Two conditions true | Infeasible: `company` has one value |
| All | A decides, B evaluated | Impossible in C because of short circuit evaluation |

## Data flow coverage

**Function.** `transaction_transfer`, because it updates two accounts and has the
most checks. **Variables:** `error` with seven definitions and `amount` with two.

**Completion criterion.** All five criteria of section 6.2 hold for each of the nine
definitions. Both outcomes of a predicate count as separate P-Uses.

**Classification.** An assignment is a Def. A use in an `if` condition is a P-Use. A
use in a calculation, an argument or a `return` is a C-Use. The parameter `amount`
is defined on function entry. Statements spanning several lines are numbered by
their first line.

| Variable | Def | P-Use | C-Use |
|---|---|---|---|
| `error` | 257 authorization | 258 | 259 |
| `error` | 261 source and owner format | 262 | 263 |
| `error` | 272 account checks | 273 | 274 |
| `error` | 277 session limit | 278 | 279 |
| `error` | 281 source balance | 284 | 285 |
| `error` | 287 target balance | 289 | 290 |
| `error` | 298 commit | 300 | 301 |
| `amount` | 248 parameter | 268 | 276 |
| `amount` | 276 capped amount | none | 277, 281, 287, 296, 303 |

The function has no loop, so every path runs forward only. Each `error`
definition is checked at once and replaced by the next one, so it reaches only its
own `if` and `return`. The parameter value of `amount` ends at line 276, where
`cap_amount` defines it again.

**Achieved: 29 of 29 definition-use pairs.**

| Criterion | Definitions satisfied |
|---|---|
| All-Defs | 9/9 |
| All-Uses | 9/9 |
| All C-Uses / Some P-Uses | 9/9 |
| All P-Uses / Some C-Uses | 9/9 |
| All P-Uses | 9/9 |

The definition of `amount` at line 276 has no P-Use. It satisfies All P-Uses
trivially, and All P-Uses / Some C-Uses through its C-Uses. There are no
infeasible pairs and no feasible pair is untested.

## Limits of this evidence

- Coverage shows that code ran, not that it is correct. Correctness rests on the
  expected values, which were worked out from the specification.
- `gcov` counts lines and compiler branches. A compound decision produces a branch
  pair for each condition, so its branch figure is not decision coverage.
- Only the transaction module is measured here. Statement and decision coverage of
  all banking logic is in [coverage.md](coverage.md).
- The console handlers in `src/main.c` are not included. They are measured in
  [coverage.md](coverage.md).
- No defect in `src/transactions.c` was found by this analysis, and the production
  code was not changed.
