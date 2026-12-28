# Regression demonstration: withdrawal limit 750.00

Specification section 7.3 asks for one controlled requirement change in a separate
version. The branch `regression/withdrawal-limit-750` is that version. It is never
merged: `main` keeps the specified limit of 500.00 TL and is what we submit.

| Item | Value |
|---|---|
| Changed rule | GR-04: standard withdrawal limit per session, 500.00 to 750.00 TL |
| Original version | `main` at `406c6d9`, with the numbered menu |
| Compiler | gcc (MinGW-W64 x86_64-ucrt-posix-seh, built by Brecht Sanders, r8) 13.2.0 |
| Test suite | 16 unit test programs (755 checks) and 43 system tests |

## Program change

- `include/bank.h`: `LIMIT_WITHDRAWAL_KURUS` from 50000 to 75000
- `src/main.c`: the amount in the text of `ERR_WITHDRAWAL_LIMIT`

The amount is written in both places, so changing only the constant would leave a
wrong message.

## Runs

| Step | Program | Tests | Result |
|---|---|---|---|
| 1 | Original | Original | All pass |
| 2 | Limit 750.00 | Original | 12 unit checks and 7 system tests fail |
| 3 | Limit 750.00 | Updated | All pass |
| 4 | Original | Updated | 8 unit checks and 7 system tests fail |
| 5 | `main`, specified rule | Original | All pass |

The fuzz test also reports 0 failures in 150 scenarios for the version with limit 750.00.

Step 4 shows that the updated tests check the new rule and do not simply pass on
every program.

## Affected tests

The demonstration was made twice, and the failures of step 2 were predicted before each
run:

- **First run**, on `8627861`, before the menu: all 17 predicted tests failed. TC-PB-56
  failed too and had not been predicted. It checks the history of the same session as
  TC-PB-54, which then contains an additional withdrawal.
- **Second run**, on `406c6d9`, with the menu: exactly the 19 predicted tests failed. These
  are the 18 of the first run and `test_session_review.c:110`, which was added later.

The menu changes how commands are selected, not the limit, so no other test is affected.

| Tests | Why they fail in step 2 | Update |
|---|---|---|
| `test_limits.c:26`, `:35`, `test_session_review.c:110` | 500.01 is now allowed | Boundary values 750.00 and 750.01 |
| TC-WD-12, 13, 15, 16, 18, 19 | Totals just above 500.00 are now allowed | Same cases around 750.00 |
| TC-PB-54, 55, 56, TC-SM-01, 02, 03 | The second withdrawal of 300.01 is now accepted | 550.01, total 750.01 |
| TC-SM-07, 10 | Totals just above 500.00 are now allowed | Same cases around 750.00 |
| TC-SM-15, 16 | The message names the new limit | Expected message |

Some tests still passed in step 2, but no longer tested what they are meant to. They
were updated as well:

| Tests | Lost purpose | Update |
|---|---|---|
| `test_limits.c:19`, `:36`, `test_session_review.c:109`, TC-WD-10, 11 | 500.00 is no longer the boundary | 749.99 and 750.00 |
| TC-WD-20, 21, TC-SM-05 | An administrator's 500.01 no longer exceeds the limit | 750.01 |
| TC-WD-44, 45, last case of TC-SM-16 | The request no longer breaks two rules, so the priority is not tested | Amounts above 750.00 |

On the branch, `docs/console-rules.md` has the new constant, message and examples
EX-01, EX-02 and EX-07d.

## Unrelated behavior

All other tests are unchanged and pass in steps 2 and 3. They cover fees, balance
limits, the transfer and bill payment limits, deposit, account commands, login and
files. Transfers and bill payments still do not use up the withdrawal limit
(TC-TR-16, TC-PB-20).

## Reproducing

In Git Bash, in a fresh clone:

    git switch regression/withdrawal-limit-750
    git checkout 406c6d9 -- tests       # only for step 2: the original tests

    mkdir -p build
    for t in tests/unit/test_*.c; do
        n=$(basename "$t" .c)
        gcc -std=c11 -Wall -Wextra -Wpedantic -Werror -Iinclude "$t" \
            $(ls src/*.c | grep -v main.c) -o "build/$n" && "./build/$n"
    done
    python -m unittest discover -s tests/system -v

    git checkout HEAD -- tests          # back to the updated tests
