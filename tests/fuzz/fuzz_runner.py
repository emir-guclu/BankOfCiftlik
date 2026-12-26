import argparse
import random
import re
import subprocess
import sys
import tempfile
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
DEFAULT_EXE = ROOT / "build" / "bank.exe"
DEFAULT_SEED = 20261226
DEFAULT_SCENARIOS = 150

ACCOUNTS_HEADER = "account_id,owner,status,balance,plan,transaction_count\n"
TRANSACTIONS_HEADER = "command,account_id,target_id,owner,amount,company\n"
OLD_TRANSACTIONS = TRANSACTIONS_HEADER + "withdrawal,00001,,,1.00,\n"

VALID_COMMANDS = [
    "withdrawal",
    "transfer",
    "paybill",
    "deposit",
    "create",
    "delete",
    "disable",
    "changeplan",
]

OWNER_POOL = [
    "Ahmet",
    "Mehmet",
    "Ayse",
    "Zeynep Kaya",
    "Ali",
    "Ömer",
    "Çağla",
    "Deniz",
    "Can",
    "Ece",
]

BAD_OWNERS = [
    "",
    " ",
    "   ",
    "\t",
    "A,B",
    'Ali "Can"',
    "ABCDEFGHIJKLMNOPQRSTU",
    "ahmet",
    "WrongOwner",
    "X" * 300,
]

BAD_IDS = [
    "",
    "00000",
    "0001",
    "000001",
    "12X45",
    "-0001",
    " 00001",
    "00001 ",
    "99999",
    "00099",
    "0" * 300,
]

BAD_AMOUNTS = [
    "",
    "0",
    "0.0",
    "0.00",
    "-5",
    "+5",
    "10.",
    ".50",
    "10.555",
    "abc",
    "1e3",
    "10,50",
    " 10",
    "10 ",
    "9" * 40,
    "100000.00",
    "99999.99",
    "1000.05",
    "0.04",
    "0.05",
    "0.09",
    "0.10",
    "500.00",
    "500.01",
    "2000.01",
]

BAD_COMPANIES = ["", "XX", "ec", "Ec", "ECC", "E", "EC ", " CQ", "fi"]

COMPANIES = ["EC", "CQ", "FI"]

BAD_COMMANDS = [
    "",
    "hello",
    "Deposit",
    "DEPOSIT",
    " deposit",
    "deposit ",
    "withdraw",
    "change plan",
    "withdrawal 00001 50.00",
    "login",
    "Z" * 300,
]

COMMAND_NUMBER = {
    "withdrawal": "1",
    "transfer": "2",
    "paybill": "3",
    "deposit": "4",
    "create": "5",
    "delete": "6",
    "disable": "7",
    "changeplan": "8",
}


def to_selection(cmd):
    """Sends the menu number for a real command, the literal text otherwise
    (BAD_COMMANDS entries stay literal to keep testing name-based input)."""
    return COMMAND_NUMBER.get(cmd, cmd)


MENU_CHROME = {
    "=== Bank of Ciftlik ===",
    "",
    "[1] Login",
    "[0] Exit",
    "[1] Withdrawal",
    "[2] Transfer",
    "[3] Pay Bill",
    "[4] Deposit",
    "[0] Logout",
    "--- Admin Menu ---",
    "[1] Withdrawal    [5] Create Account",
    "[2] Transfer      [6] Delete Account",
    "[3] Pay Bill      [7] Disable Account",
    "[4] Deposit       [8] Change Plan",
    "Select:",
    "Invalid selection. Try again.",
}

STANDARD_MENU_HEADER_RE = re.compile(r"^--- .+'s Menu ---$")


def is_allowed_line(line):
    if line in PROMPTS or line.startswith("OK: ") or line.startswith("ERROR ["):
        return True
    if line in MENU_CHROME:
        return True
    return bool(STANDARD_MENU_HEADER_RE.match(line))


PROMPTS = {
    "Select:",
    "Enter role (standard/admin):",
    "Enter owner name:",
    "Enter account number:",
    "Enter source account number:",
    "Enter target account number:",
    "Enter company code (EC/CQ/FI):",
    "Enter amount:",
    "Enter initial balance:",
}


def format_kurus(kurus):
    return f"{kurus // 100}.{kurus % 100:02d}"


def parse_kurus_exact(text):
    if "." in text:
        left, right = text.split(".", 1)
        if len(right) == 1:
            right += "0"
        return int(left) * 100 + int(right)
    return int(text) * 100


def serialize_accounts(accounts):
    lines = [ACCOUNTS_HEADER]
    for acc_id in sorted(accounts.keys()):
        acc = accounts[acc_id]
        lines.append(
            f"{acc_id},{acc['owner']},{acc['status']},"
            f"{format_kurus(acc['balance'])},{acc['plan']},{acc['count']}\n"
        )
    return "".join(lines)


def serialize_transactions(tx_list):
    lines = [TRANSACTIONS_HEADER]
    for tx in tx_list:
        lines.append(",".join(tx) + "\n")
    return "".join(lines)


def make_initial_accounts(rng, scenario_index):
    if scenario_index % 4 == 0:
        return {
            "00001": {"owner": "Ahmet", "status": "A", "balance": 150000, "plan": "SP", "count": 0},
            "00002": {"owner": "Mehmet", "status": "A", "balance": 30000, "plan": "NP", "count": 0},
            "00003": {"owner": "Ayse", "status": "D", "balance": 5000, "plan": "SP", "count": 0},
        }
    count = rng.randint(2, 6)
    accounts = {}
    boundary_balances = [0, 4, 5, 9, 10, 5000, 30000, 150000, 9990000, 9999994, 9999995, 9999999]
    used_ids = set()
    for i in range(count):
        if i == 0:
            acc_id = "00001"
        else:
            acc_id = f"{rng.randint(1, 50):05d}"
            while acc_id in used_ids:
                acc_id = f"{rng.randint(1, 99):05d}"
        used_ids.add(acc_id)
        owner = rng.choice(OWNER_POOL)
        status = "A" if i == 0 else rng.choice(["A", "A", "A", "D"])
        if rng.random() < 0.45:
            balance = rng.choice(boundary_balances)
        else:
            balance = rng.randint(0, 500000)
        plan = rng.choice(["SP", "NP"])
        accounts[acc_id] = {
            "owner": owner,
            "status": status,
            "balance": balance,
            "plan": plan,
            "count": rng.randint(0, 5),
        }
    return accounts


def pick_account_id(rng, accounts, mostly_valid=True):
    if accounts and rng.random() < (0.7 if mostly_valid else 0.3):
        return rng.choice(list(accounts.keys()))
    if rng.random() < 0.5:
        return rng.choice(BAD_IDS)
    return f"{rng.randint(1, 99999):05d}"


def pick_owner(rng, accounts, preferred=None):
    roll = rng.random()
    if preferred is not None and roll < 0.65:
        return preferred
    if accounts and roll < 0.8:
        return rng.choice(list(accounts.values()))["owner"]
    if roll < 0.9:
        return rng.choice(BAD_OWNERS)
    return rng.choice(OWNER_POOL)


def pick_amount(rng, allow_zero=False):
    roll = rng.random()
    if roll < 0.45:
        return rng.choice(BAD_AMOUNTS)
    if roll < 0.65 and allow_zero:
        return rng.choice(["0", "0.0", "0.00"])
    if roll < 0.85:
        whole = rng.randint(0, 1200)
        frac = rng.randint(0, 99)
        if whole == 0 and frac == 0:
            frac = 1
        fmt = rng.choice(["two", "one", "none"])
        if fmt == "two":
            return f"{whole}.{frac:02d}"
        if fmt == "one" and frac % 10 == 0:
            return f"{whole}.{frac // 10}"
        if fmt == "none" and frac == 0:
            return f"{whole}"
        return f"{whole}.{frac:02d}"
    return f"{rng.randint(0, 120000)}.{rng.randint(0, 99):02d}"


def pick_company(rng):
    if rng.random() < 0.65:
        return rng.choice(COMPANIES)
    return rng.choice(BAD_COMPANIES)


def fee_of(plan):
    return 5 if plan == "SP" else 10


def build_command_step(rng, role, session_owner, accounts, only_bad=False):
    if only_bad:
        cmd = rng.choice(VALID_COMMANDS + BAD_COMMANDS)
    else:
        roll = rng.random()
        if roll < 0.15:
            cmd = rng.choice(BAD_COMMANDS)
        elif role == "standard":
            cmd = rng.choice(["withdrawal", "transfer", "paybill", "deposit", "withdrawal", "deposit", "create", "delete"])
        else:
            cmd = rng.choice(VALID_COMMANDS)

    if cmd not in VALID_COMMANDS:
        return cmd, []

    if role == "standard" and cmd in ("create", "delete", "disable", "changeplan"):
        return cmd, []

    acc_id = pick_account_id(rng, accounts, mostly_valid=not only_bad)
    preferred_owner = accounts[acc_id]["owner"] if acc_id in accounts else session_owner
    if only_bad and cmd in ("withdrawal", "transfer", "paybill", "deposit"):
        if rng.random() < 0.5:
            amount = rng.choice(["0", "-5", "abc", "10.555", "10.", ".50", "", "9" * 40, "100000.00"])
        else:
            amount = pick_amount(rng, allow_zero=False)
            acc_id = rng.choice(BAD_IDS)
    else:
        amount = pick_amount(rng, allow_zero=(cmd == "create"))

    if cmd == "withdrawal":
        if role == "admin":
            return cmd, [acc_id, pick_owner(rng, accounts, preferred_owner if not only_bad else None), amount]
        return cmd, [acc_id, amount]

    if cmd == "deposit":
        if role == "admin":
            return cmd, [acc_id, pick_owner(rng, accounts, preferred_owner if not only_bad else None), amount]
        return cmd, [acc_id, amount]

    if cmd == "transfer":
        target_id = pick_account_id(rng, accounts, mostly_valid=not only_bad)
        if role == "admin":
            return cmd, [acc_id, pick_owner(rng, accounts, preferred_owner if not only_bad else None), target_id, amount]
        return cmd, [acc_id, target_id, amount]

    if cmd == "paybill":
        company = pick_company(rng)
        if role == "admin":
            return cmd, [acc_id, pick_owner(rng, accounts, preferred_owner if not only_bad else None), company, amount]
        return cmd, [acc_id, company, amount]

    if cmd == "create":
        new_id = f"{rng.randint(100, 999):05d}" if not only_bad and rng.random() < 0.6 else acc_id
        owner = rng.choice(BAD_OWNERS) if only_bad else rng.choice(OWNER_POOL)
        init_bal = pick_amount(rng, allow_zero=True)
        if only_bad and rng.random() < 0.6:
            init_bal = rng.choice(["-1", "abc", "100000.00", "10.555", ""])
        return cmd, [new_id, owner, init_bal]

    owner = pick_owner(rng, accounts, preferred_owner if not only_bad else None)
    if only_bad and rng.random() < 0.6:
        acc_id = rng.choice(BAD_IDS)
    return cmd, [acc_id, owner]


def apply_accepted_to_shadow(cmd, args, role, accounts, tx_list):
    if cmd == "withdrawal":
        acc_id = args[0]
        amount_text = args[2] if role == "admin" else args[1]
        amount = parse_kurus_exact(amount_text)
        acc = accounts[acc_id]
        fee = fee_of(acc["plan"])
        acc["balance"] -= amount + fee
        acc["count"] += 1
        tx_list.append(["withdrawal", acc_id, "", "", format_kurus(amount), ""])
    elif cmd == "deposit":
        acc_id = args[0]
        amount_text = args[2] if role == "admin" else args[1]
        amount = parse_kurus_exact(amount_text)
        acc = accounts[acc_id]
        fee = fee_of(acc["plan"])
        acc["balance"] += amount - fee
        acc["count"] += 1
        tx_list.append(["deposit", acc_id, "", "", format_kurus(amount), ""])
    elif cmd == "transfer":
        src_id = args[0]
        tgt_id = args[2] if role == "admin" else args[1]
        amount_text = args[3] if role == "admin" else args[2]
        amount = parse_kurus_exact(amount_text)
        src = accounts[src_id]
        tgt = accounts[tgt_id]
        fee = fee_of(src["plan"])
        src["balance"] -= amount + fee
        tgt["balance"] += amount
        src["count"] += 1
        tgt["count"] += 1
        tx_list.append(["transfer", src_id, tgt_id, "", format_kurus(amount), ""])
    elif cmd == "paybill":
        acc_id = args[0]
        company = args[2] if role == "admin" else args[1]
        amount_text = args[3] if role == "admin" else args[2]
        amount = parse_kurus_exact(amount_text)
        acc = accounts[acc_id]
        fee = fee_of(acc["plan"])
        acc["balance"] -= amount + fee
        acc["count"] += 1
        tx_list.append(["paybill", acc_id, "", "", format_kurus(amount), company])
    elif cmd == "create":
        acc_id, owner, amount_text = args
        amount = parse_kurus_exact(amount_text)
        accounts[acc_id] = {
            "owner": owner,
            "status": "A",
            "balance": amount,
            "plan": "SP",
            "count": 1,
        }
        tx_list.append(["create", acc_id, "", owner, format_kurus(amount), ""])
    elif cmd == "delete":
        acc_id = args[0]
        del accounts[acc_id]
        tx_list.append(["delete", acc_id, "", "", "", ""])
    elif cmd == "disable":
        acc_id = args[0]
        accounts[acc_id]["status"] = "D"
        accounts[acc_id]["count"] += 1
        tx_list.append(["disable", acc_id, "", "", "", ""])
    elif cmd == "changeplan":
        acc_id = args[0]
        accounts[acc_id]["plan"] = "NP"
        accounts[acc_id]["count"] += 1
        tx_list.append(["changeplan", acc_id, "", "", "", ""])


def extract_messages(output_lines):
    return [line for line in output_lines if line.startswith("OK: ") or line.startswith("ERROR [")]


def clone_accounts(accounts):
    return {k: dict(v) for k, v in accounts.items()}


def run_bank(exe_path, cwd, stdin_lines, newline="\n"):
    payload = "".join(line + newline for line in stdin_lines).encode("utf-8")
    result = subprocess.run(
        [str(exe_path)],
        input=payload,
        capture_output=True,
        cwd=cwd,
        timeout=10,
    )
    stdout = result.stdout.decode("utf-8", errors="replace").replace("\r\n", "\n")
    return result.returncode, stdout, result.stderr


def run_scenario(rng, exe_path, scenario_index):
    mode = scenario_index % 5
    accounts = make_initial_accounts(rng, scenario_index)
    initial_csv = serialize_accounts(accounts)
    active_owners = [a["owner"] for a in accounts.values() if a["status"] == "A"]
    if not active_owners:
        first = next(iter(accounts.values()))
        first["status"] = "A"
        active_owners = [first["owner"]]
        initial_csv = serialize_accounts(accounts)

    newline = "\r\n" if rng.random() < 0.2 else "\n"
    stdin_lines = []
    steps = []
    expect_eof = False
    kind = "mixed"

    if mode == 0:
        kind = "prelogin-and-eof"
        for _ in range(rng.randint(1, 3)):
            bad = rng.choice(["logout", "deposit", "withdrawal", "hello", ""])
            stdin_lines.append(bad)
        for _ in range(rng.randint(0, 2)):
            bad_role = rng.choice(["Admin", "root", "", "standard "])
            stdin_lines.extend(["1", bad_role])
        if rng.random() < 0.5:
            expect_eof = True
        else:
            stdin_lines.extend(["1", "admin", "0"])
    elif mode == 1:
        kind = "eof-mid-command"
        expect_eof = True
        role = rng.choice(["standard", "admin"])
        owner = rng.choice(active_owners)
        stdin_lines.append("1")
        stdin_lines.append(role)
        if role == "standard":
            stdin_lines.append(owner)
        cmd, args = build_command_step(rng, role, owner if role == "standard" else None, accounts)
        stdin_lines.append(to_selection(cmd))
        if args:
            cut = rng.randint(0, len(args) - 1)
            stdin_lines.extend(args[:cut])
    elif mode == 2:
        kind = "rejection-only"
        role = rng.choice(["standard", "admin"])
        owner = rng.choice(active_owners)
        stdin_lines.extend(["1", role])
        if role == "standard":
            stdin_lines.append(owner)
        for _ in range(rng.randint(2, 6)):
            cmd, args = build_command_step(rng, role, owner if role == "standard" else None, accounts, only_bad=True)
            steps.append((cmd, args, role))
            stdin_lines.append(to_selection(cmd))
            stdin_lines.extend(args)
        stdin_lines.append("0")
    else:
        kind = "standard-mixed" if mode == 3 else "admin-mixed"
        role = "standard" if mode == 3 else "admin"
        owner = rng.choice(active_owners)
        stdin_lines.extend(["1", role])
        if role == "standard":
            stdin_lines.append(owner)
        for _ in range(rng.randint(3, 8)):
            cmd, args = build_command_step(rng, role, owner if role == "standard" else None, accounts, only_bad=False)
            steps.append((cmd, args, role))
            stdin_lines.append(to_selection(cmd))
            stdin_lines.extend(args)
        stdin_lines.append("0")

    stats = {
        "kind": kind,
        "requests": 0,
        "accepted": 0,
        "rejected": 0,
        "error": None,
        "stdin": stdin_lines,
        "exit_code": None,
    }

    with tempfile.TemporaryDirectory(prefix="bank-fuzz-") as tmpdir:
        tmp_path = Path(tmpdir)
        data_dir = tmp_path / "data"
        data_dir.mkdir()
        acc_path = data_dir / "accounts.csv"
        tx_path = data_dir / "transactions.csv"
        acc_path.write_bytes(initial_csv.encode("utf-8"))
        tx_path.write_bytes(OLD_TRANSACTIONS.encode("utf-8"))

        try:
            exit_code, stdout, stderr = run_bank(exe_path, tmp_path, stdin_lines, newline=newline)
        except subprocess.TimeoutExpired:
            stats["error"] = "timeout expired"
            return stats

        stats["exit_code"] = exit_code

        if exit_code not in (0, 1, 2):
            stats["error"] = f"unexpected exit code: {exit_code}"
            return stats

        if stderr:
            stats["error"] = f"non-empty stderr: {stderr!r}"
            return stats

        out_lines = stdout.splitlines()
        messages = extract_messages(out_lines)

        for line in out_lines:
            if not is_allowed_line(line):
                stats["error"] = f"unexpected output line: {line!r}"
                return stats

        if expect_eof:
            expected_exit = 0 if kind == "prelogin-and-eof" else 1
            if exit_code != expected_exit:
                stats["error"] = f"expected exit code {expected_exit} on EOF, got {exit_code}"
                return stats
            if acc_path.read_bytes() != initial_csv.encode("utf-8"):
                stats["error"] = "GR-06 violation: accounts.csv modified after EOF abort"
                return stats
            if tx_path.read_bytes() != OLD_TRANSACTIONS.encode("utf-8"):
                stats["error"] = "GR-06 violation: transactions.csv modified after EOF abort"
                return stats
            return stats

        if exit_code != 0:
            stats["error"] = f"expected exit code 0 on logout scenario, got {exit_code}"
            return stats

        if not messages or messages[-1] != "OK: Logged out. Files saved.":
            stats["error"] = f"missing logout confirmation message: {messages[-1:]}"
            return stats

        if kind == "prelogin-and-eof":
            invalid_selection_count = out_lines.count("Invalid selection. Try again.")
            login_failure_count = len(messages) - 2
            stats["requests"] = invalid_selection_count + login_failure_count
            stats["rejected"] = stats["requests"]
            actual_acc = acc_path.read_bytes().decode("utf-8").replace("\r\n", "\n")
            actual_tx = tx_path.read_bytes().decode("utf-8").replace("\r\n", "\n")
            if actual_acc != initial_csv or actual_tx != TRANSACTIONS_HEADER:
                stats["error"] = "GR-06 violation: files changed after rejected pre-login commands"
            return stats

        try:
            login_idx = next(i for i, m in enumerate(messages) if m.startswith("OK: Logged in "))
        except StopIteration:
            stats["error"] = "missing login success message"
            return stats

        cmd_messages = messages[login_idx + 1:-1]
        if len(cmd_messages) != len(steps):
            stats["error"] = f"message count mismatch: expected {len(steps)}, got {len(cmd_messages)}"
            return stats

        shadow = clone_accounts(accounts)
        shadow_tx = []
        for (cmd, args, role), msg in zip(steps, cmd_messages):
            stats["requests"] += 1
            if msg.startswith("OK: "):
                stats["accepted"] += 1
                try:
                    apply_accepted_to_shadow(cmd, args, role, shadow, shadow_tx)
                except Exception as exc:
                    stats["error"] = f"shadow model error on accepted {cmd} {args} ({msg}): {exc}"
                    return stats
            else:
                stats["rejected"] += 1

        expected_acc = serialize_accounts(shadow)
        expected_tx = serialize_transactions(shadow_tx)
        actual_acc = acc_path.read_bytes().decode("utf-8").replace("\r\n", "\n")
        actual_tx = tx_path.read_bytes().decode("utf-8").replace("\r\n", "\n")

        if actual_acc != expected_acc:
            stats["error"] = "GR-06/state mismatch in accounts.csv"
            return stats
        if actual_tx != expected_tx:
            stats["error"] = "GR-06/state mismatch in transactions.csv"
            return stats

    return stats


def write_report(report_path, seed, exe_path, total_scenarios, total_requests, total_accepted, total_rejected, kind_counts, failures):
    try:
        exe_label = exe_path.relative_to(ROOT).as_posix()
    except ValueError:
        exe_label = exe_path.as_posix()
    lines = [
        "# Deterministic Fuzz Test Report",
        "",
        "## Summary",
        "",
        f"- **Seed:** `{seed}`",
        "- **Generator:** `Python random.Random`",
        f"- **Executable:** `{exe_label}`",
        f"- **Total scenarios:** {total_scenarios}",
        f"- **Total requests evaluated:** {total_requests}",
        f"- **Accepted requests:** {total_accepted}",
        f"- **Rejected requests:** {total_rejected}",
        f"- **Failures found:** {len(failures)}",
        "",
        "## Scenario Breakdown",
        "",
        "| Scenario Category | Count |",
        "|---|---|",
    ]
    for kind in sorted(kind_counts.keys()):
        lines.append(f"| `{kind}` | {kind_counts[kind]} |")
    lines.extend([
        "",
        "## Checks Performed",
        "",
        "- Exit code restricted to `0`, `1`, or `2` (no crashes or abnormal termination).",
        "- Empty `stderr` and valid prompt/message line structure on every run.",
        "- Timeout guard (`10s` per scenario) to detect hangs or infinite loops.",
        "- Byte-for-byte CSV preservation after EOF (`exit 1` mid-session abort, "
        "`exit 0` clean exit at the pre-login menu).",
        "- `GR-06` invariance via a Python shadow model confirming rejected requests never alter balances, plans, statuses, counters, or `transactions.csv`.",
        "",
        "## Reproduction",
        "",
        "```powershell",
        f"python tests/fuzz/fuzz_runner.py --seed {seed} --scenarios {total_scenarios}",
        "```",
        "",
        "## Findings",
        "",
    ])
    if not failures:
        lines.append("No crashes, hangs, protocol violations, or GR-06 invariance violations were found.")
    else:
        for idx, kind, err, stdin_lines in failures:
            lines.append(f"### Failure in scenario {idx} (`{kind}`)")
            lines.append(f"- **Error:** {err}")
            lines.append(f"- **Stdin:** `{stdin_lines}`")
            lines.append("")
    report_path.parent.mkdir(parents=True, exist_ok=True)
    report_path.write_text("\n".join(lines) + "\n", encoding="utf-8")


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--seed", type=int, default=DEFAULT_SEED)
    parser.add_argument("--scenarios", type=int, default=DEFAULT_SCENARIOS)
    parser.add_argument("--exe", type=Path, default=DEFAULT_EXE)
    parser.add_argument("--report", type=Path, default=None)
    args = parser.parse_args()

    exe_path = args.exe.resolve()
    if not exe_path.exists():
        print(f"ERROR: executable not found: {exe_path}")
        return 2

    rng = random.Random(args.seed)
    total_requests = 0
    total_accepted = 0
    total_rejected = 0
    kind_counts = {}
    failures = []

    for i in range(args.scenarios):
        stats = run_scenario(rng, exe_path, i)
        kind = stats["kind"]
        kind_counts[kind] = kind_counts.get(kind, 0) + 1
        total_requests += stats["requests"]
        total_accepted += stats["accepted"]
        total_rejected += stats["rejected"]
        if stats["error"] is not None:
            failures.append((i, kind, stats["error"], stats["stdin"]))

    print(f"Seed: {args.seed}")
    print(f"Generator: Python random.Random")
    print(f"Scenarios: {args.scenarios}")
    print(f"Requests: {total_requests} (accepted: {total_accepted}, rejected: {total_rejected})")
    print(f"Failures: {len(failures)}")

    for idx, kind, err, stdin_lines in failures[:10]:
        print(f"FAIL scenario={idx} kind={kind}: {err}")
        print(f"  stdin={stdin_lines}")

    if args.report is not None:
        write_report(
            args.report,
            args.seed,
            exe_path,
            args.scenarios,
            total_requests,
            total_accepted,
            total_rejected,
            kind_counts,
            failures,
        )

    return 1 if failures else 0


if __name__ == "__main__":
    sys.exit(main())
