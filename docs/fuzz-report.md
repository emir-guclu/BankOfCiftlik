# Deterministic Fuzz Test Report

## Summary

- **Seed:** `20261226`
- **Generator:** `Python random.Random`
- **Executable:** `build/bank.exe`
- **Total scenarios:** 150
- **Total requests evaluated:** 507
- **Accepted requests:** 44
- **Rejected requests:** 463
- **Failures found:** 0

## Scenario Breakdown

| Scenario Category | Count |
|---|---|
| `admin-mixed` | 30 |
| `eof-mid-command` | 30 |
| `prelogin-and-eof` | 30 |
| `rejection-only` | 30 |
| `standard-mixed` | 30 |

## Checks Performed

- Exit code restricted to `0`, `1`, or `2` (no crashes or abnormal termination).
- Empty `stderr` and valid prompt/message line structure on every run.
- Timeout guard (`10s` per scenario) to detect hangs or infinite loops.
- Byte-for-byte CSV preservation after EOF (`exit 1` mid-session abort, `exit 0` clean exit at the pre-login menu).
- `GR-06` invariance via a Python shadow model confirming rejected requests never alter balances, plans, statuses, counters, or `transactions.csv`.

## Reproduction

```powershell
python tests/fuzz/fuzz_runner.py --seed 20261226 --scenarios 150
```

## Findings

No crashes, hangs, protocol violations, or GR-06 invariance violations were found.
