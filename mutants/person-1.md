# Mutants of Person 1

Three mutants for specification section 7.1: one value, one decision and one
statement mutation. Each patch is one change made to the same original program.

| Item | Value |
|---|---|
| Baseline commit | `10a9076fdf74fabeb08a83ef1fdaf03addebcba4a3ef522203e789d96fca4bc4` |
| Baseline result | Original program passes all unit and system tests in `scripts/run_mutants.py` |
| Compiler | `gcc (Rev9, Built by MSYS2 project) 15.2.0` |
| Flags | `-std=c11 -Wall -Wextra -Wpedantic -Iinclude` |

## Changes

| ID | Type | Function or constant | Original | Mutant |
|---|---|---|---|---|
| [P1-V1](P1-V1.patch) | Value | `OWNER_NAME_MAX_LEN`, `include/bank.h` | `#define OWNER_NAME_MAX_LEN   20` | `#define OWNER_NAME_MAX_LEN   21` |
| [P1-D1](P1-D1.patch) | Decision | `is_valid_account_id`, `src/validation.c` | `if (len != ACCOUNT_ID_LEN) {` | `if (len < ACCOUNT_ID_LEN) {` |
| [P1-S1](P1-S1.patch) | Statement | `check_deposit_balance`, `src/deposit.c` | `*out_balance = balance + amount - fee;` | `*out_balance = balance + amount;` |

## Predicted and actual results

The predicted tests were chosen from the requirements before the mutants ran.

| ID | Predicted to fail | Actually failed | Result |
|---|---|---|---|
| P1-V1 | `test_validation.c` (21-character owner name check) | `test_validation.c:36` (1 check) | Killed |
| P1-D1 | `test_validation.c` (6-digit account ID checks, including `"000009"`) | `test_validation.c:17`, `19`, `21` (3 checks) | Killed |
| P1-S1 | `test_deposit.c` and `test_deposit_cli.py` (post-deposit balance checks) | 10 checks in `test_deposit.c` and 6 tests in `test_deposit_cli.py` (16 checks) | Killed |

## Observable differences

| ID | Requirement | Scenario | Original | Mutant |
|---|---|---|---|---|
| P1-V1 | GR-01 | Validate 21-character owner name `"ABCDEFGHIJKLMNOPQRSTU"` | Rejected (`false`) | Accepted (`true`), violating the 20-character maximum |
| P1-D1 | GR-01 | Validate 6-digit account IDs `"000001"`, `"000009"` and `"00001 "` | Rejected (`false`) | Accepted (`true`), because only the first 5 characters are checked after `len < 5` |
| P1-S1 | FR-05, GR-03 | Admin deposits `25.50` TL to SP account `00001` with balance `1500.00` TL | `OK: Deposited 25.50 TL to account 00001. Fee: 0.05 TL. Balance: 1525.45 TL.` | `OK: Deposited 25.50 TL to account 00001. Fee: 0.05 TL. Balance: 1525.50 TL.` |

Each difference breaks a stated requirement for a permitted input, so none of
the three mutants is equivalent.

## Score

All 9 team mutants ran together through `python scripts/run_mutants.py --report mutants/results.md`:

- **Person 1 mutants:** 3 valid, 0 equivalent, 3 killed
- **Team total (`mutants/results.md`):** 9 valid, 0 equivalent, 9 killed (`100 x 9 / (9 - 0) = 100.0%`, complete set of mutants)

## How to repeat

From the repository root:

```bash
python scripts/run_mutants.py --report mutants/results.md
```

To inspect a single mutant in a separate clone without modifying the working tree:

```bash
git checkout 10a9076fdf74fabeb08a83ef1fdaf03addebcba4a3ef522203e789d96fca4bc4
git apply <path to the repository>/mutants/P1-V1.patch
gcc -std=c11 -Wall -Wextra -Wpedantic -Iinclude tests/unit/test_validation.c src/validation.c -o build/mutant
./build/mutant
git apply -R <path to the repository>/mutants/P1-V1.patch
```
