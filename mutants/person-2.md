# Mutants of Person 2

Three mutants for specification section 7.1: one value, one decision and one
statement mutation. Each patch is one change made to the same original program.

| Item | Value |
|---|---|
| Baseline commit | `d30a520cc05ba3e6dbd269b1200089452f30f3c40eeface4c3a8a03e5f0117aa` |
| Baseline result | `make test` passes: all unit suites and all system tests |
| Compiler | Apple clang version 17.0.0 (clang-1700.6.4.2), as `gcc` |
| Flags | `-std=c11 -Wall -Wextra -Wpedantic -Werror` |

## Changes

| ID | Type | Function or constant | Original | Mutant |
|---|---|---|---|---|
| [P2-V1](P2-V1.patch) | Value | `account_create`, `src/account.c` | `account->transaction_count = 1;` | `account->transaction_count = 0;` |
| [P2-D1](P2-D1.patch) | Decision | `session_check_withdrawal_limit`, `src/session.c` | `withdrawn_total + amount > LIMIT_WITHDRAWAL_KURUS` | `>=` |
| [P2-S1](P2-S1.patch) | Statement | `session_add_withdrawal`, `src/session.c` | `session->limits.withdrawn_total += amount;` | Statement removed (empty body) |

These are the three mutations suggested for Person 2 in the team's task
sharing document (Section 4). P2-D1 is the planned `total + amount > limit`
to `>=` mutation, written in the form the code uses.

## Predicted and actual results

The predicted tests were chosen from the requirements before the mutants ran.

| ID | Predicted to fail | Actually failed | Result |
|---|---|---|---|
| P2-V1 | `test_account_create.c` (new account counter check) | `test_account_create.c`, 1 check | Killed |
| P2-D1 | `test_limits.c` (exact-limit and cumulative withdrawal checks) | `test_limits.c`, 2 checks | Killed |
| P2-S1 | `test_limits.c` (cumulative withdrawal check) | `test_limits.c`, 1 check | Killed |

## Observable differences

| ID | Requirement | Scenario | Original | Mutant |
|---|---|---|---|---|
| P2-V1 | FS-02 | `create` a new account | Transaction count 1 | Transaction count 0, so the account's first real operation also shows count 1 instead of 2 |
| P2-D1 | GR-04 | Withdraw exactly 500.00 TL in one request from a fresh session | Accepted | `ERR_WITHDRAWAL_LIMIT`, a correctly formatted request at the limit is wrongly rejected |
| P2-S1 | GR-04 | Withdraw 200.00, then 300.01, from the same session | Second request rejected (total would be 500.01) | Second request accepted, the session limit is never enforced after the first withdrawal |

Each difference breaks a stated requirement for a permitted input, so none of
the three mutants is equivalent.

## Score

These are partial figures: 3 valid mutants, 0 equivalent, 3 killed. The team's
initial mutation score needs all nine mutants and one shared run, so it is not
reported here.

## How to repeat one mutant

Use a separate clone so that the original program is never changed. From the
root of that clone:

```bash
git checkout d30a520cc05ba3e6dbd269b1200089452f30f3c40eeface4c3a8a03e5f0117aa
git apply <path to the repository>/mutants/P2-V1.patch
mkdir -p build
gcc -std=c11 -Wall -Wextra -Wpedantic -Werror -Iinclude tests/unit/test_account_create.c src/account.c src/file_io.c src/session.c src/validation.c -o build/mutant
./build/mutant
```

Replace the test file and patch to run another mutant:

- P2-D1 and P2-S1 both use `tests/unit/test_limits.c src/session.c src/file_io.c src/account.c src/validation.c`.

`git apply -R` with the same patch restores the original.
