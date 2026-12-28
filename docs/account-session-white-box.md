# White box analysis of the account and session modules

Statement and decision coverage (specification section 6.1) of `src/account.c` and
`src/session.c`, and a control flow graph with the basic blocks and paths of
`account_create`. This is the second function analysed by the team. The first,
`parse_amount`, is in [whitebox-person1.md](whitebox-person1.md). Condition and data flow
coverage are in [transactions-white-box.md](transactions-white-box.md), and the measurement
of all files is in [coverage.md](coverage.md).

Line numbers and results refer to commit `c2ce129`. An earlier version of this document
described `parse_initial_balance` and `accumulate_capped`. Both functions were removed in
`6ea60da` after review finding R2-03.

## How to reproduce

From the repository root, with a C11 `gcc` that includes `gcov`:

```bash
mkdir -p build/cov
for m in account deposit file_io session transactions validation; do
  gcc -std=c11 --coverage -Iinclude -c src/$m.c -o build/cov/$m.o
done
for t in tests/unit/test_*.c; do
  gcc -std=c11 --coverage -Iinclude "$t" build/cov/*.o -o build/cov-test && ./build/cov-test
done
gcov -b -o build/cov src/account.c src/session.c
```

All test programs use the same object files, so their counts are added up. Git ignores
`build/` and the files that gcov writes.

## Statement coverage

| File | Executable lines | Executed | Percentage |
|---|---|---|---|
| `src/session.c` | 111 | 111 | 100% |
| `src/account.c` | 114 | 114 | 100% |

## Decision coverage

**Completion criterion.** Every decision takes both outcomes at least once.

| File | Decisions | Outcomes | Taken by unit tests |
|---|---|---|---|
| `src/session.c` | 30 | 60 | 59 |
| `src/account.c` | 30 | 60 | 60 |

**Gap.** `session.c` line 110, `if (error == BANK_OK)` in `session_logout`, never has the
outcome false in the automated tests: no test makes the save fail during a logout. The
recorded session EV-07 in [evidence/](evidence/README.md) does this. TC-RV-04 to TC-RV-06 test
the failed save itself.

## Control flow graph, basic blocks and paths: `account_create`

`account_create` (FR-06) has eight decisions and no loop. Seven of them return an error when
they are true. The decision on `overflow` only changes `balance` and then continues.

```mermaid
flowchart TD
    B1["B1 (57-61): D1 invalid account number?"]
    B2["B2 (64): D2 invalid owner name?"]
    B3["B3 (67): D3 invalid amount?"]
    B4["B4 (70): D4 overflow?"]
    B5["B5 (71): balance = maximum + 1"]
    B6["B6 (73): D5 number exists?"]
    B7["B7 (76): D6 number was deleted?"]
    B8["B8 (79): D7 balance above maximum?"]
    B9["B9 (82-83): D8 accounts or history full?"]
    B10["B10 (87-97): create account and record, return BANK_OK"]
    R1["R1 (62): ERR_INVALID_ACCOUNT_ID"]
    R2["R2 (65): ERR_INVALID_OWNER_NAME"]
    R3["R3 (68): ERR_INVALID_AMOUNT"]
    R4["R4 (74): ERR_DUPLICATE_ACCOUNT"]
    R5["R5 (77): ERR_DELETED_ID_REUSED"]
    R6["R6 (80): ERR_BALANCE_OVERFLOW"]
    R7["R7 (84): ERR_CAPACITY_EXCEEDED"]
    EXIT(["EXIT"])

    B1 -->|T| R1
    B1 -->|F| B2
    B2 -->|T| R2
    B2 -->|F| B3
    B3 -->|T| R3
    B3 -->|F| B4
    B4 -->|T| B5
    B4 -->|F| B6
    B5 --> B6
    B6 -->|T| R4
    B6 -->|F| B7
    B7 -->|T| R5
    B7 -->|F| B8
    B8 -->|T| R6
    B8 -->|F| B9
    B9 -->|T| R7
    B9 -->|F| B10
    R1 --> EXIT
    R2 --> EXIT
    R3 --> EXIT
    R4 --> EXIT
    R5 --> EXIT
    R6 --> EXIT
    R7 --> EXIT
    B10 --> EXIT
```

- Nodes: 18 (B1 to B10, R1 to R7, EXIT). Edges: 25.
- Cyclomatic complexity: `25 - 18 + 2 = 9`, which equals `8 decisions + 1`.

D8 is a compound decision, `account_count == MAX_ACCOUNTS || transaction_count ==
MAX_TRANSACTIONS`. The graph shows it as one node.

### Basic blocks

| Block | Visited by |
|---|---|
| B1, R1 | `test_create_invalid_account_id` |
| B2, R2 | `test_create_invalid_owner_name` |
| B3, R3 | `test_create_invalid_amount` |
| B4, B6, R4 | `test_create_duplicate_account` |
| B5 | `test_create_huge_amount_overflow` |
| B7, R5 | `test_create_deleted_id_reused` |
| B8, R6 | `test_create_balance_overflow` |
| B9, R7 | `test_create_capacity_exceeded`, `test_create_transaction_capacity_exceeded` |
| B10 | `test_create_success` |

**Achieved: 17 of 17 blocks visited.**

### Independent paths

| Path | Decisions | Test |
|---|---|---|
| P1 | D1 true | `test_create_invalid_account_id` |
| P2 | D2 true | `test_create_invalid_owner_name` |
| P3 | D3 true | `test_create_invalid_amount` |
| P4 | D4 false, D5 true | `test_create_duplicate_account` |
| P5 | D4 to D5 false, D6 true | `test_create_deleted_id_reused` |
| P6 | D4 to D6 false, D7 true | `test_create_balance_overflow` |
| P7 | D4 to D7 false, D8 true | `test_create_capacity_exceeded` |
| P8 | All false | `test_create_success`, `test_create_balance_boundary_accepted` |
| P9 | D4 true, D5 and D6 false, D7 true | `test_create_huge_amount_overflow` |

Decisions that are not named are false when they are reached.

**Achieved: 9 of 9 independent paths.** All nine are feasible. One combination outside this
set is infeasible: D4 true with D7 false, because D4 sets the balance above the maximum. D4
true with D5 or D6 true is feasible and not tested, for example a huge amount for a number
that already exists.

## Limits of this evidence

- Coverage shows that code ran, not that it is correct. Correctness rests on the expected
  values, which come from the specification.
- The unit tests of rejected account commands check the returned error. That the accounts stay
  unchanged is checked by the fuzz test and session EV-02, not by these unit tests.
- Defect R2-01, the missing check for a full history, was found by the code review and not by
  coverage. See [defects.md](defects.md).

## CFG check, path selection criteria, and stopping criterion

- **CFG check (`account_create`):** Verified against the current `account_create` guard order (`D1`–`D8`: seven guards with early `return` on error, the `overflow` decision `D4`, and fall-through to `B10`), `V(G) = 9`, and all 9 independent paths (`P1`–`P9`) remain feasible and mapped to existing unit tests.
- **Test selection criteria for path analysis:**
  1. **Basis-path coverage:** Select at least one test per independent path in the CFG (`P1`–`P9`).
  2. **Boundary & equivalence partitioning:** Cover valid/invalid equivalence classes and boundary values (e.g., `BALANCE_MAX_KURUS`, `MAX_ACCOUNTS`, deleted-ID reuse vs. non-match).
  3. **Feasibility & non-redundancy:** Prefer feasible paths tied to distinct error/outcome codes; defer duplicate system-level tests (`delete`, `disable`, `changeplan`) unless scope and RTM counts are updated together.
- **Stopping (exit) criterion:** Stop adding path-driven tests when:
  - 100% of feasible independent paths (`9/9` for `account_create`) are exercised by passing tests,
  - All decision outcomes in scope are covered (excluding structurally infeasible/dead lines documented above), and
  - No new defects or unmapped requirements remain in `docs/rtm.md` for Person 2 scope.
