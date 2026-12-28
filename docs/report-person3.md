# Final report: sections of Person 3 (Emin)

> **DRAFT.** This text was put together from the Git history and from Emin's own documents.
> Emin has not confirmed it yet. Correct it where needed, then remove this note.

## Responsibility

Withdrawal, transfer and bill payment (FR-02 to FR-04), fees and the balance range (GR-03,
GR-05), transaction counts (FS-02), condition and data flow coverage, and the automation of
the mutation tests.

## Contributions in the Git history

| Area | Files | Commits |
|---|---|---|
| Console conventions, first session skeleton | `docs/console-rules.md`, `src/main.c` | `cc4bcd5`, `cd9d5c7` |
| Transaction module | `include/transactions.h`, `src/transactions.c` | `2031c0f`, `ff8d178`, `1e82011`, `b72b27a` |
| Console connection of the monetary commands | `src/main.c` | `c4c7096` |
| Unit tests, TC-CORE, TC-WD, TC-TR, TC-PB (211 cases) | `tests/unit/test_transaction_core.c`, `test_withdrawal.c`, `test_transfer.c`, `test_paybill.c` | With the module |
| System tests, TC-SM (18 cases) | `tests/system/test_monetary_commands.py` | `a9978f0`, `6d33ce7` |
| Condition and data flow coverage | `scripts/coverage_transactions.py`, `docs/transactions-white-box.md`, `docs/transactions-coverage-results.md` | `117bdc1` |
| Mutants P3-V1, P3-D1, P3-S1 and the mutation script | `scripts/run_mutants.py`, `mutants/` | `5a0ad89`, `8627861`, `c10328c` |
| Regression demonstration | Branch `regression/withdrawal-limit-750`, `docs/regression-demonstration.md` | `8dbc9c3` |
| Code review of Person 1 | `docs/review-person1.md`, `tests/unit/test_review_person1.c` (TC-RV, 8 cases) | `634eeb6` |

## Results

- Condition coverage: 22 of 22 outcomes in five compound decisions.
- Data flow coverage of `transaction_transfer`: 29 of 29 definition-use pairs, all five
  criteria met.
- Statement coverage of `src/transactions.c`: 194 of 194 lines.
- Mutants: 3 of 3 killed.
- Review: two defects in Person 1's modules, RV-1 and RV-2, both fixed.

## Teamwork

Pair session with Emir on 26 December 2026 about deposit, fees and the balance range
([pairing-logs.md](pairing-logs.md), session 2). Mert reviewed the transaction module
([review-person3.md](review-person3.md)).
