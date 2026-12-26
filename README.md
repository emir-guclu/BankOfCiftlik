# BankOfCiftlik

Console-based banking application written in C for Software Quality Assurance (SQA) coursework.

---

## Project Layout

```text
include/          Shared headers (bank.h, file_io.h, session.h, ...)
src/              Source files (main.c, file_io.c, session.c, ...)
data/             Default runtime data directory (accounts.csv, transactions.csv)
docs/             Shared specifications and conventions
  console-rules.md   Exact prompts, formats, messages, and example sessions
  error-priority.md  5-level error precedence rules (GR-06)
  test-plan.md       Team test plan
tests/
  unit/           C unit tests
  system/         End-to-end CLI tests (Python)
  fuzz/           Deterministic randomized scenario runner (Python)
  fixtures/       CSV test fixtures
mutants/          Mutation testing artifacts
```

---

## Build

Requires a C11-capable `gcc` compiler (tested with MSYS2 `gcc` 15.2.0 on Windows).

### Windows (PowerShell)

```powershell
New-Item -ItemType Directory -Force -Path build | Out-Null
gcc -std=c11 -Wall -Wextra -Wpedantic -Iinclude src/main.c src/session.c src/file_io.c -o build/bank.exe
```

### Linux / macOS

```bash
mkdir -p build
gcc -std=c11 -Wall -Wextra -Wpedantic -Iinclude src/*.c -o build/bank
```

> As new modules are added under `src/` (e.g. `validation.c`, `deposit.c`), include them in the Windows command as well (or pass `(Get-ChildItem src/*.c).FullName`).

---

## Run

Run from the repository root so the program can locate the default data files:

- **Accounts file:** `data/accounts.csv` (read on login, written on successful `logout`)
- **Transactions file:** `data/transactions.csv` (written on successful `logout`; absence at login is not an error)

### Windows (PowerShell)

```powershell
.\build\bank.exe
```

### Linux / macOS

```bash
./build/bank
```

---

## Tests

### Run Everything With One Command

```bash
make test
```

Builds `build/bank`, compiles and runs every `tests/unit/test_*.c` file
against the modules it needs, then runs the Python system tests in
`tests/system/`. Any failure stops the run. On Windows, use MSYS2's `make`
or run the manual commands below.

### Unit Tests (C)

Compile and run a unit test file with the modules it tests. Examples once the test suites are added:

```powershell
# Windows (PowerShell)
gcc -std=c11 -Wall -Wextra -Wpedantic -Iinclude tests/unit/test_validation.c src/validation.c -o build/test_validation.exe
.\build\test_validation.exe
```

```bash
# Linux / macOS
gcc -std=c11 -Wall -Wextra -Wpedantic -Iinclude tests/unit/test_validation.c src/validation.c -o build/test_validation
./build/test_validation
```

### System Tests (Python CLI)

System tests drive the compiled executable via redirected stdin/stdout and compare console output, CSV files, and exit status against `docs/console-rules.md`.

```powershell
# Windows (PowerShell)
python -m unittest discover -s tests/system -v
```

```bash
# Linux / macOS
python3 -m unittest discover -s tests/system -v
```

### Deterministic Fuzz / Randomized Tests

```powershell
# Windows (PowerShell)
python tests/fuzz/fuzz_runner.py --seed 20261226
```

```bash
# Linux / macOS
python3 tests/fuzz/fuzz_runner.py --seed 20261226
```

---

## Console Rules Summary

Full specification: [docs/console-rules.md](docs/console-rules.md) and [docs/error-priority.md](docs/error-priority.md).

### Input & Session Model
- One run handles one session. No banner, menu, or blank line is printed; the first line is `Enter command:`.
- Command lines contain only the command name; parameters are prompted one per line.
- Lines accept both LF and CRLF. Nothing else is trimmed (leading/trailing spaces are significant). Lines over 255 bytes or containing NUL bytes are treated as malformed.
- All input is case-sensitive: commands and roles are lowercase; company codes are uppercase; owner names are compared verbatim (UTF-8, 1–20 code points, no `,`, `"`, or line breaks, not all spaces/tabs).
- Monetary amounts use integer kurus (`Kurus` / `int64_t`), formatted with a decimal point and at most 2 decimals on input (e.g. `10`, `10.5`, `10.50`). Positive required for monetary commands; `0.00` allowed for initial balance.
- Account numbers are exactly 5 ASCII digits from `00001` to `99999`.
- Company codes: `EC` (electricity), `CQ` (credit card), `FI` (internet).

### Prompt Order

| Command | Standard Session | Admin Session |
|---|---|---|
| `login` | `Enter role (standard/admin):`, `Enter owner name:` | `Enter role (standard/admin):` |
| `logout` | *(none)* | *(none)* |
| `withdrawal` | `Enter account number:`, `Enter amount:` | `Enter account number:`, `Enter owner name:`, `Enter amount:` |
| `transfer` | `Enter source account number:`, `Enter target account number:`, `Enter amount:` | `Enter source account number:`, `Enter owner name:`, `Enter target account number:`, `Enter amount:` |
| `paybill` | `Enter account number:`, `Enter company code (EC/CQ/FI):`, `Enter amount:` | `Enter account number:`, `Enter owner name:`, `Enter company code (EC/CQ/FI):`, `Enter amount:` |
| `deposit` | `Enter account number:`, `Enter amount:` | `Enter account number:`, `Enter owner name:`, `Enter amount:` |
| `create` | *(rejected, no prompts)* | `Enter account number:`, `Enter owner name:`, `Enter initial balance:` |
| `delete` | *(rejected, no prompts)* | `Enter account number:`, `Enter owner name:` |
| `disable` | *(rejected, no prompts)* | `Enter account number:`, `Enter owner name:` |
| `changeplan` | *(rejected, no prompts)* | `Enter account number:`, `Enter owner name:` |

### Output Format
- Every prompt and message is written to `stdout` as a single newline-terminated line (`stderr` is unused).
- Success lines start with `OK: ` (e.g. `OK: Logged in as administrator.`, `OK: Logged out. Files saved.`).
- Error lines start with `ERROR [<code>]: `, where `<code>` is the `BankError` enum name from `include/bank.h`.
- Money in output always uses two decimal places and no thousands separator followed by ` TL` (e.g. `1299.95 TL`).
- When a request breaks multiple rules, exactly one error is reported using the 5-level priority in [docs/error-priority.md](docs/error-priority.md):
  1. Session / authorization
  2. Input format
  3. Account existence / status
  4. Session limit
  5. Balance range after fees

### Exit Codes

| Code | Meaning |
|---|---|
| `0` | Successful `logout` (files saved) |
| `1` | Input ended (EOF) before `logout` (changes discarded; files untouched) |
| `2` | File or load-capacity error (or save failure at `logout`) |
