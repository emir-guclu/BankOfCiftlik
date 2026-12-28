# Execution evidence

Logs and output files of runs on commit `c2ce129`, made on 28 December 2026 with gcc 13.3.0
on Ubuntu 24.04. File paths in the logs were shortened to the repository root.

| File | Contents | Command |
|---|---|---|
| `make-test-log.txt` | Build, 16 unit test programs and 43 system tests: all pass | `make test` |
| `fuzz-log.txt` | 150 random scenarios, 0 failures | `python3 tests/fuzz/fuzz_runner.py --seed 20261226 --exe build/bank` |
| `sessions/` | Eight recorded sessions of the real program | See below |

The mutation run is in [../../mutants/results.md](../../mutants/results.md) and the run of the
transaction tests with coverage in
[../transactions-coverage-results.md](../transactions-coverage-results.md).

## Recorded sessions

Each folder contains the input (`input.txt`), the accounts file before the session, the
expected messages and files, and the actual console output and files. The expected results
were written from the specification and [../console-rules.md](../console-rules.md) before the
session was run. All eight sessions match.

| ID | Session | Requirements | Exit status | Result |
|---|---|---|---|---|
| EV-01 | Worked example of specification 4.3 | FR-02 to FR-04, FR-10, GR-04, GR-05, FS-01 to FS-03 | 0 | Pass |
| EV-02 | create, changeplan, disable and delete with their rejections | FR-06 to FR-09, GR-05, GR-06, FS-01, FS-03 | 0 | Pass |
| EV-03 | Three failed logins, a second login, unknown commands | FR-01, GR-06, FS-03 | 0 | Pass |
| EV-04 | Input ends before logout | FR-10 | 1 | Pass |
| EV-05 | Missing accounts file | FS-01 | 2 | Pass |
| EV-06 | Unreadable accounts file | FS-01 | 2 | Pass |
| EV-07 | Files cannot be saved | FR-10 | 2 | Pass |
| EV-08 | 1025 accounts, one more than the program holds | FS-01, GR-06 | 2 | Pass |

Before every session, `transactions.csv` contains one old deposit record, so a replaced
history can be told apart from an unchanged one. In EV-07, saving fails because a folder has
the name of the temporary file, `accounts.csv.tmp`. The accounts file of EV-08 has the
numbers 00001 to 01025, all with owner Ahmet and balance 1.00, and is not stored here.

To repeat a session, copy its `accounts-before.csv` to `data/accounts.csv` in an empty
folder and run the program there:

    bank < input.txt
