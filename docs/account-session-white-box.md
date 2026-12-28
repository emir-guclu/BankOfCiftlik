# White box analysis of the account and session modules

Statement coverage and decision coverage (specification section 6.1) of
`src/account.c` and `src/session.c`, plus a control flow graph, basic block
and path analysis of `account_create` (the team's second analysed
function; the first, `parse_amount`, is in
[whitebox-person1.md](whitebox-person1.md)). Condition coverage and data
flow coverage of the transaction module are in
[transactions-white-box.md](transactions-white-box.md) (Person 3's
technique). Loop coverage (zero/one/two/many iterations) is Person 1's
technique and is not repeated here.

## How to reproduce

From the repository root, with a C11 `gcc` that includes `gcov`:

```bash
mkdir -p build/cov
gcc -std=c11 -Wall -Wextra --coverage -Iinclude -c src/account.c -o build/cov/account.o
gcc -std=c11 -Wall -Wextra --coverage -Iinclude -c src/session.c -o build/cov/session.o
gcc -std=c11 -Wall -Wextra --coverage -Iinclude -c src/file_io.c -o build/cov/file_io.o
gcc -std=c11 -Wall -Wextra --coverage -Iinclude -c src/validation.c -o build/cov/validation.o

for t in test_session test_account test_limits test_account_create \
         test_account_delete test_account_disable test_account_changeplan; do
  gcc -std=c11 -Wall -Wextra --coverage -Iinclude tests/unit/$t.c \
      build/cov/account.o build/cov/session.o build/cov/file_io.o \
      build/cov/validation.o -o build/cov/$t
  ./build/cov/$t
done

gcov -o build/cov src/account.c
gcov -o build/cov src/session.c
```

All test binaries are linked against the same four compiled object files, so
their coverage counters accumulate into the same `.gcda` files. Temporary
files go under `build/`, which Git ignores.

## Statement coverage

| File | Executable lines | Executed | Percentage |
|---|---|---|---|
| `src/session.c` | 127 | 127 | 100.00% |
| `src/account.c` | 151 | 150 | 99.34% |

**Gap.** `src/account.c:34`, the `return false;` for a zero-length input
inside `accumulate_capped`, never runs. `accumulate_capped` has exactly two
call sites (lines 62 and 71). The caller, `parse_initial_balance`, rejects an
empty integer part at line 59 (`int_len == 0`) and an empty or oversized
fraction at line 68 (`frac_len < 1 || frac_len > 2`) before either call, so
`length == 0` can never hold when `accumulate_capped` runs. This is
infeasible given the current call sites, not an untested case; it would only
become reachable if a future caller stopped pre-checking the length.

## Decision coverage

**Completion criterion.** Every decision (`if`, `else if`, the one ternary)
takes both outcomes at least once.

Every guard in both files has the form `if (condition) { return error; }`
followed immediately by the next check or statement, with no other way to
reach that next line. So for every such guard, the statement coverage above
already proves both outcomes: the `return` line's count proves the true
outcome, and the following line's nonzero count proves the false outcome.
This holds for all guards in `account_create`, `account_delete`,
`account_disable`, `account_change_plan`, `session_login`, `session_logout`
and `session_check_command`.

Three places need a separate argument because they are not simple
guard-and-fall-through:

| Decision | Function | True outcome | False outcome |
|---|---|---|---|
| `command == CMD_LOGIN ? BANK_OK : ERR_NO_SESSION` | `session_check_command` | `CMD_LOGIN` with no session (`test_check_command_no_session`) | `CMD_LOGOUT`/`CMD_WITHDRAWAL`/`CMD_UNKNOWN` with no session (same test) |
| `if (digit < 0 \|\| digit > 9)` | `accumulate_capped` | a non-digit byte (`"10.5a"`, `test_parse_initial_balance`) | every digit of every accepted amount |
| `if (*value < cap)` | `accumulate_capped` | every digit before the cap is reached | a digit after the cap is already reached: line 42 runs 82 times, the accumulation at line 43 only 75, so the skip (false outcome) ran 7 times, from `"99999999999999999999.00"` in `test_parse_initial_balance` |

The company `if`/`else if` chains (`session.c:176-182`, `209-214`) and the
`for` loops in `find_account`, `account_was_deleted` and
`accumulate_capped` also take every branch: each loop both exits by
exhausting its bound (count reaches the end with no match, e.g.
`test_create_deleted_ids_not_matched`) and exits early on a match
(`find_account`'s existing tests, `test_create_deleted_id_reused`). Iteration
counts (zero/one/two/many) are not re-derived here; that is loop coverage,
Person 1's technique.

**Achieved: every decision outcome in scope, except the one infeasible
statement above, which has no decision to cover since it is never reached.**

## Control flow graph, basic blocks and paths: `account_create`

`account_create` (FR-06) has no loop and seven sequential guards, each a
single condition with an unconditional `return` on true and fall-through on
false. This gives eight basic blocks and exactly eight independent paths;
McCabe's cyclomatic complexity is `7 decisions + 1 = 8`, matching the path
count exactly because no guard's false branch rejoins before the next
guard.

```
 B0: entry, declare balance/account
   |
 B1: if (!is_valid_account_id(id))        -- D1
   |-- true --> return ERR_INVALID_ACCOUNT_ID         [P1]
   | false
 B2: if (!is_valid_owner_name(owner))      -- D2
   |-- true --> return ERR_INVALID_OWNER_NAME         [P2]
   | false
 B3: if (!parse_initial_balance(...))      -- D3
   |-- true --> return ERR_INVALID_AMOUNT              [P3]
   | false
 B4: if (find_account(state, id) != NULL)  -- D4
   |-- true --> return ERR_DUPLICATE_ACCOUNT           [P4]
   | false
 B5: if (account_was_deleted(state, id))   -- D5
   |-- true --> return ERR_DELETED_ID_REUSED           [P5]
   | false
 B6: if (balance > BALANCE_MAX_KURUS)      -- D6
   |-- true --> return ERR_BALANCE_OVERFLOW            [P6]
   | false
 B7: if (account_count == MAX_ACCOUNTS)    -- D7
   |-- true --> return ERR_CAPACITY_EXCEEDED           [P7]
   | false
 B8: create the account, record the transaction, return BANK_OK   [P8]
```

| Path | Decisions taken | Test |
|---|---|---|
| P1 | D1 true | `test_create_invalid_account_id` |
| P2 | D1 false, D2 true | `test_create_invalid_owner_name` |
| P3 | D1-D2 false, D3 true | `test_create_invalid_amount` |
| P4 | D1-D3 false, D4 true | `test_create_duplicate_account` |
| P5 | D1-D4 false, D5 true | `test_create_deleted_id_reused` |
| P6 | D1-D5 false, D6 true | `test_create_balance_overflow` |
| P7 | D1-D6 false, D7 true | `test_create_capacity_exceeded` |
| P8 | D1-D7 false | `test_create_success`, `test_create_balance_boundary_accepted` |

**Achieved: 8 of 8 independent paths, all feasible, all linked to a test.**
No path is infeasible: the guards check independent facts (format, three
different account-table lookups, a balance comparison, a capacity check),
so every combination that reaches a later guard with all earlier guards
false is reachable by constructing the matching input.

## Limits of this evidence

- Coverage shows that code ran, not that it is correct; correctness rests on
  the expected values worked out from the specification.
- `gcov` counts lines, not decisions; the guard-and-return argument above is
  what turns the line counts into decision coverage for this file's style.
- Only `account.c` and `session.c` are measured here. `validation.c` and
  `transactions.c` are covered by their own authors.
- No defect was found by this analysis, and the production code was not
  changed; three small unit tests were added (`test_create_capacity_exceeded`,
  `test_create_deleted_ids_not_matched`, `test_delete_capacity_exceeded`,
  plus two `parse_initial_balance` cases and two session limit cases) to
  close gaps the first measurement found.

## CFG check, path selection criteria, and stopping criterion

- **CFG check (`account_create`):** Verified against the current `account_create` guard order (`D1`–`D7` sequential guards with early `return` on error and fall-through to `B8`), `V(G) = 8`, and all 8 independent paths (`P1`–`P8`) remain feasible and mapped to existing unit tests.
- **Test selection criteria for path analysis:**
  1. **Basis-path coverage:** Select at least one test per independent path in the CFG (`P1`–`P8`).
  2. **Boundary & equivalence partitioning:** Cover valid/invalid equivalence classes and boundary values (e.g., `BALANCE_MAX_KURUS`, `MAX_ACCOUNTS`, deleted-ID reuse vs. non-match).
  3. **Feasibility & non-redundancy:** Prefer feasible paths tied to distinct error/outcome codes; defer duplicate system-level tests (`delete`, `disable`, `changeplan`) unless scope and RTM counts are updated together.
- **Stopping (exit) criterion:** Stop adding path-driven tests when:
  - 100% of feasible independent paths (`8/8` for `account_create`) are exercised by passing tests,
  - All decision outcomes in scope are covered (excluding structurally infeasible/dead lines documented above), and
  - No new defects or unmapped requirements remain in `docs/rtm.md` for Person 2 scope.
