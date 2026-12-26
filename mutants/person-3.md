# Mutants of Person 3 (Emin)

Three mutants for specification section 7.1: one value, one decision and one
statement mutation. Each patch is one change made to the same original program.

| Item | Value |
|---|---|
| Baseline commit | `7ff8e917ffc5157e52140a4ab72bcb41a4ffeee079855de7fea035d5c68e31e7` |
| Baseline result | All 12 unit test suites pass |
| Compiler | gcc (MinGW-W64 x86_64-ucrt-posix-seh, built by Brecht Sanders, r8) 13.2.0 |
| Flags | `-std=c11 -Wall -Wextra -Wpedantic -Werror` |

## Changes

| ID | Type | Function or constant | Original | Mutant |
|---|---|---|---|---|
| [P3-V1](P3-V1.patch) | Value | `FEE_SP_KURUS`, `include/bank.h` | `((Kurus)5)` | `((Kurus)6)` |
| [P3-D1](P3-D1.patch) | Decision | `calculate_new_balance`, `src/transactions.c` | `change < BALANCE_MIN_KURUS - balance + fee` | `change <= BALANCE_MIN_KURUS - balance + fee` |
| [P3-S1](P3-S1.patch) | Statement | `commit_transaction`, `src/transactions.c` | `target->balance = new_target_balance;` | Statement removed |

P3-D1 is the planned mutation `balance < amount + fee` to `<=`, written in the form
that the code uses.

## Predicted and actual results

The predicted tests were chosen from the requirements before the mutants ran. Every
suite ran against every mutant.

| ID | Predicted to fail | Actually failed | Result |
|---|---|---|---|
| P3-V1 | TC-CORE-01, TC-WD-01, TC-PB-55 | These and 33 more (36 in total) | Killed |
| P3-D1 | TC-CORE-07, TC-WD-07, TC-TR-08, TC-PB-10 | These and TC-CORE-10, TC-TR-07, TC-WD-52 (7 in total) | Killed |
| P3-S1 | TC-CORE-30, TC-TR-01, TC-PB-55 | These and 11 more (14 in total) | Killed |

All failures are in the four transaction suites. The other eight suites pass on
every mutant.

## Observable differences

| ID | Requirement | Scenario | Original | Mutant |
|---|---|---|---|---|
| P3-V1 | GR-05 | Specification 4.3 session | Account 00001 ends with 1149.85 | 1149.82, because three fees are 0.01 too high |
| P3-D1 | GR-03, GR-05 | Withdraw 500.00 from an SP account with 500.05 | Accepted, balance 0.00 | `ERR_INSUFFICIENT_FUNDS`, balance stays 500.05 |
| P3-S1 | FR-03 | Specification 4.3 session | Account 00002 ends with 400.00, count 1 | 300.00, count 1: the transferred money is lost |

Each difference breaks a stated requirement for a permitted input, so none of the
three mutants is equivalent.

## Score

These are partial figures: 3 valid mutants, 0 equivalent, 3 killed. The team's
initial mutation score needs all nine mutants and one shared run, so it is not
reported here.

## How to repeat one mutant

Use a separate clone so that the original program is never changed. From the root of
that clone:

```powershell
git checkout 7ff8e917ffc5157e52140a4ab72bcb41a4ffeee079855de7fea035d5c68e31e7
```

```powershell
git apply <path to the repository>/mutants/P3-V1.patch
```

```powershell
New-Item -ItemType Directory -Force build | Out-Null
```

```powershell
gcc -std=c11 -Wall -Wextra -Wpedantic -Werror -Iinclude tests/unit/test_transaction_core.c src/transactions.c src/account.c src/file_io.c src/session.c src/validation.c -o build/mutant.exe
```

```powershell
.\build\mutant.exe
```

Replace the suite name to run another test file. `git apply -R` with the same patch
restores the original.
