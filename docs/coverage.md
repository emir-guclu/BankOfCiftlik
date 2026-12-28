# Statement and decision coverage of the whole program

Statement and decision coverage (specification section 6.1) of all seven files in `src/`,
measured on commit `c2ce129` with gcc and gcov 13.3.0. The other techniques are in:

| Technique | Document |
|---|---|
| Loop, basic block and path (`read_accounts`, `parse_amount`) | [whitebox-person1.md](whitebox-person1.md) |
| Basic block and path (`account_create`) | [account-session-white-box.md](account-session-white-box.md) |
| Condition and data flow (`transactions.c`) | [transactions-white-box.md](transactions-white-box.md) |

## Method

**Test selection.** No test was written for this measurement. The existing suites were run
in four steps, and each step adds to the previous one:

1. Unit: the 16 programs in `tests/unit/`
2. System: the 43 tests in `tests/system/`. Steps 1 and 2 together are `make test`.
3. Fuzz: 150 scenarios with seed 20261226
4. Recorded sessions EV-01 to EV-08 in [evidence/](evidence/README.md)

**Completion criterion** ([test-plan.md](test-plan.md), section 7). Every statement runs and
every decision takes both outcomes, or the gap is listed and explained.

**Statements.** gcov counts executable lines. In this code a line holds one statement, so
the line count is used as the statement count. Two exceptions were checked: a statement that
spans several lines can count more than once, for example the condition in `main.c` lines 176
and 177, and a `case` label shares a line with its `return`. In the second case the line runs
exactly when its one statement runs.

**Decisions.** gcov reports a branch for each condition, not for each decision. The decisions
were therefore counted in a temporary copy of the sources, in which every `if`, `while` and
`for` condition and every conditional expression records its result. There are 279 decisions
with 558 outcomes. The `switch` statements are listed separately. The files in the repository
were not changed.

## Statement coverage

| File | Statements | Unit | Unit + system | + fuzz | + sessions |
|---|---|---|---|---|---|
| `account.c` | 114 | 114 | 114 | 114 | 114 (100%) |
| `deposit.c` | 79 | 76 | 76 | 76 | 76 (96.2%) |
| `file_io.c` | 182 | 167 | 170 | 170 | 171 (94.0%) |
| `session.c` | 111 | 111 | 111 | 111 | 111 (100%) |
| `transactions.c` | 194 | 194 | 194 | 194 | 194 (100%) |
| `validation.c` | 108 | 102 | 102 | 102 | 102 (94.4%) |
| `main.c` | 323 | not linked | 249 | 298 | 310 (96.0%) |
| **Total** | **1111** | 764 of 788 | 1016 (91.4%) | 1065 (95.9%) | **1078 (97.0%)** |

## Decision coverage

| File | Outcomes | Unit | Unit + system | + fuzz | + sessions |
|---|---|---|---|---|---|
| `account.c` | 60 | 60 | 60 | 60 | 60 (100%) |
| `deposit.c` | 48 | 45 | 45 | 45 | 45 (93.8%) |
| `file_io.c` | 90 | 73 | 74 | 74 | 75 (83.3%) |
| `session.c` | 60 | 59 | 59 | 59 | 60 (100%) |
| `transactions.c` | 104 | 104 | 104 | 104 | 104 (100%) |
| `validation.c` | 76 | 71 | 71 | 71 | 71 (93.4%) |
| `main.c` | 120 | not linked | 85 | 109 | 113 (94.2%) |
| **Total** | **558** | 412 of 438 | 498 (89.2%) | 522 (93.5%) | **528 (94.6%)** |

**Switch statements.** All cases of `command_name` and `company_name` in `file_io.c` run. In
`main.c`, the cases of `selection_to_command` and `run_command` all run after step 3, with
two exceptions. An unknown single character after login, such as `9`, is feasible and not
tested. The `default` case of `run_command` is infeasible, because `session_check_command`
rejects unknown commands earlier. In `error_text`, 26 of the 27 error codes are printed after
step 4. The missing one is `ERR_NO_SESSION`: before login the menu answers every other input
itself.

## Outcomes that never occurred

After all four steps, 30 decision outcomes are missing.

### Infeasible in the program (9)

| Location | Missing outcome | Reason |
|---|---|---|
| `deposit.c` 66, 69, 72 | Argument is NULL | The only caller passes arrays |
| `validation.c` 9, 66, 167 | Text is NULL | The callers pass arrays or string literals |
| `validation.c` 179 | Result pointer is NULL | The callers always pass a variable |
| `file_io.c` 293, 323 | Path is too long | The program uses two short fixed paths |

### Feasible but not tested (18)

| Location | Missing outcome | A test would need |
|---|---|---|
| `file_io.c` 34 | A NUL byte or a line that is too long | A fixture with such a line |
| `file_io.c` 175 | A bad line after valid records | The same fixture |
| `file_io.c` 43 | An accounts file with CRLF line ends | A fixture with CRLF |
| `file_io.c` 72, 78, 138 | An empty or non-numeric transaction count | A fixture with such a count |
| `file_io.c` 96 | A balance such as `abc.00` | A fixture with such a balance |
| `file_io.c` 99 | A balance of `100000.00` | A fixture with this balance |
| `file_io.c` 297, 306 | The history file cannot be replaced; no old history exists | A folder in place of the file |
| `validation.c` 41 | A name with a 4-byte UTF-8 character | One more name, for example an emoji |
| `main.c` 161, 169, 216, 238, 241, 261, 284 | Input ends at the prompts of login, create, delete, disable and changeplan | More end-of-input cases |

### Need a read or disk failure (3)

`file_io.c` 31, 40 and 270 react to a failed read or to a failed `fclose`. They were not
provoked.

## Conclusion

The four modules with the banking rules (`account.c`, `session.c`, `transactions.c`,
`deposit.c`) reach every decision outcome that the program can produce. The feasible gaps are
in reading damaged files and in input that ends at some prompts.

`make test` alone does not run the console handlers of delete, disable and changeplan
(`main.c` 232 to 299). They run in the fuzz test and in session EV-02.

## Limits

Coverage shows that code ran, not that its result is correct. Correctness rests on the
expected values of the tests, which were taken from the specification.
