import os
import shutil
import subprocess
import tempfile
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
FLAGS = ["-std=c11", "-Wall", "-Wextra", "-Wpedantic", "-Werror"]

ACCOUNTS_HEADER = "account_id,owner,status,balance,plan,transaction_count\n"
HISTORY_HEADER = "command,account_id,target_id,owner,amount,company\n"
OLD_HISTORY = HISTORY_HEADER + "withdrawal,00001,,,1.00,\n"

ACCOUNTS_F1 = (ACCOUNTS_HEADER
               + "00001,Ahmet,A,1500.00,SP,0\n"
               + "00002,Mehmet,A,300.00,NP,0\n"
               + "00003,Ayse,D,50.00,SP,0\n")

AHMET = ["1", "standard", "Ahmet"]
MEHMET = ["1", "standard", "Mehmet"]
ADMIN = ["1", "admin"]

SAVED = "OK: Logged out. Files saved."
ABORTED = ("ERROR [ERR_EOF_ABORT]: Input ended before logout. "
           "Changes discarded; files not modified.")
NO_SESSION = "ERROR [ERR_NO_SESSION]: No active session. Log in first."
UNAUTHORIZED = ("ERROR [ERR_UNAUTHORIZED]: You are not authorized to perform "
                "this operation.")
OWNER_MISMATCH = "ERROR [ERR_OWNER_MISMATCH]: Owner name does not match the account."
BAD_AMOUNT = ("ERROR [ERR_INVALID_AMOUNT]: Invalid amount. Use digits with at "
              "most two decimals. Monetary commands require a positive amount.")
NOT_FOUND = "ERROR [ERR_ACCOUNT_NOT_FOUND]: Account not found."
DISABLED = "ERROR [ERR_ACCOUNT_DISABLED]: Account is disabled."
LOCKED = ("ERROR [ERR_NEW_ACCOUNT_LOCKED]: Account was created in this session "
          "and is locked until the next session.")
NO_FUNDS = "ERROR [ERR_INSUFFICIENT_FUNDS]: Insufficient balance after amount and fee."
OVERFLOW = "ERROR [ERR_BALANCE_OVERFLOW]: Resulting balance would exceed 99999.99 TL."

BANNER = ["=== Bank of Ciftlik ===", ""]
PRE_LOGIN = ["[1] Login", "[0] Exit", "Select:"]


def std_menu(owner):
    return [f"--- {owner}'s Menu ---",
            "[1] Withdrawal", "[2] Transfer", "[3] Pay Bill", "[4] Deposit",
            "[0] Logout", "Select:"]


ADMIN_MENU = ["--- Admin Menu ---",
              "[1] Withdrawal    [5] Create Account",
              "[2] Transfer      [6] Delete Account",
              "[3] Pay Bill      [7] Disable Account",
              "[4] Deposit       [8] Change Plan",
              "[0] Logout", "Select:"]

program = None
build_directory = None


def setUpModule():
    global program, build_directory
    if os.environ.get("BANK_EXE"):
        program = str(Path(os.environ["BANK_EXE"]).resolve())
        return
    build_directory = tempfile.mkdtemp(prefix="bank-deposit-build-")
    program = str(Path(build_directory) / "bank.exe")
    sources = sorted(str(path) for path in (ROOT / "src").glob("*.c"))
    result = subprocess.run(["gcc", *FLAGS, "-I", str(ROOT / "include"), *sources,
                             "-o", program], capture_output=True, text=True)
    if result.returncode != 0:
        tearDownModule()
        raise RuntimeError("build failed:\n" + result.stderr)


def tearDownModule():
    if build_directory is not None:
        shutil.rmtree(build_directory, ignore_errors=True)


class DepositCliTestCase(unittest.TestCase):
    maxDiff = None

    def setUp(self):
        directory = tempfile.TemporaryDirectory(prefix="bank-deposit-test-")
        self.addCleanup(directory.cleanup)
        self.directory = Path(directory.name)
        (self.directory / "data").mkdir()
        self.reset()

    def reset(self, accounts=ACCOUNTS_F1):
        self.write("accounts.csv", accounts)
        self.write("transactions.csv", OLD_HISTORY)

    def write(self, name, text):
        (self.directory / "data" / name).write_bytes(text.encode("utf-8"))

    def read(self, name):
        data = (self.directory / "data" / name).read_bytes()
        return data.decode("utf-8").replace("\r\n", "\n")

    def run_bank(self, lines, newline="\n"):
        text = "".join(line + newline for line in lines)
        result = subprocess.run([program], input=text.encode("utf-8"),
                                capture_output=True, cwd=self.directory, timeout=20)
        self.assertEqual(result.stderr, b"")
        output = result.stdout.decode("utf-8").replace("\r\n", "\n")
        self.assertTrue(output.endswith("\n"))
        return result.returncode, output.splitlines()

    def assert_files(self, accounts, history):
        self.assertEqual(self.read("accounts.csv"), accounts)
        self.assertEqual(self.read("transactions.csv"), history)

    def messages_of(self, lines):
        status, output = self.run_bank(lines + ["0"])
        messages = [line for line in output if line.startswith(("OK: ", "ERROR "))]
        self.assertEqual(status, 0)
        self.assertEqual(messages[-1], SAVED)
        return messages[1:-1]

    def test_ex08_successful_deposit(self):
        status, output = self.run_bank(
            AHMET + ["4", "00001", "100.00", "0"])
        self.assertEqual(status, 0)
        self.assertEqual(output,
            BANNER + PRE_LOGIN + [
                "Enter role (standard/admin):",
                "Enter owner name:",
                "OK: Logged in as standard user Ahmet.",
            ] + std_menu("Ahmet") + [
                "Enter account number:",
                "Enter amount:",
                "OK: Deposited 100.00 TL to account 00001. Fee: 0.05 TL. Balance: 1599.95 TL.",
            ] + std_menu("Ahmet") + [
                SAVED,
            ])
        self.assert_files(
            ACCOUNTS_HEADER
            + "00001,Ahmet,A,1599.95,SP,1\n"
            + "00002,Mehmet,A,300.00,NP,0\n"
            + "00003,Ayse,D,50.00,SP,0\n",
            HISTORY_HEADER + "deposit,00001,,,100.00,\n",
        )

    def test_ex08_crlf_input(self):
        status, output = self.run_bank(
            AHMET + ["4", "00001", "100.00", "0"],
            newline="\r\n",
        )
        self.assertEqual(status, 0)
        self.assertIn(
            "OK: Deposited 100.00 TL to account 00001. Fee: 0.05 TL. Balance: 1599.95 TL.",
            output,
        )
        self.assert_files(
            ACCOUNTS_F1.replace("1500.00,SP,0", "1599.95,SP,1"),
            HISTORY_HEADER + "deposit,00001,,,100.00,\n",
        )

    def test_ex06d_zero_amount_rejected(self):
        messages = self.messages_of(AHMET + ["4", "00001", "0"])
        self.assertEqual(messages, [BAD_AMOUNT])
        self.assert_files(ACCOUNTS_F1, HISTORY_HEADER)

    def test_ex06i_balance_overflow_rejected(self):
        messages = self.messages_of(AHMET + ["4", "00001", "98500.05"])
        self.assertEqual(messages, [OVERFLOW])
        self.assert_files(ACCOUNTS_F1, HISTORY_HEADER)

    def test_sp_lower_boundary(self):
        zero_sp = ACCOUNTS_F1.replace("1500.00,SP,0", "0.00,SP,0")
        self.reset(zero_sp)
        self.assertEqual(self.messages_of(AHMET + ["4", "00001", "0.04"]), [NO_FUNDS])
        self.assert_files(zero_sp, HISTORY_HEADER)

        self.reset(zero_sp)
        self.assertEqual(
            self.messages_of(AHMET + ["4", "00001", "0.05"]),
            ["OK: Deposited 0.05 TL to account 00001. Fee: 0.05 TL. Balance: 0.00 TL."],
        )
        self.assert_files(
            zero_sp.replace("00001,Ahmet,A,0.00,SP,0", "00001,Ahmet,A,0.00,SP,1"),
            HISTORY_HEADER + "deposit,00001,,,0.05,\n",
        )

    def test_sp_upper_boundary(self):
        near_max = ACCOUNTS_F1.replace("1500.00,SP,0", "99000.00,SP,0")
        self.reset(near_max)
        self.assertEqual(
            self.messages_of(AHMET + ["4", "00001", "1000.05"]),
            [OVERFLOW],
        )
        self.assert_files(near_max, HISTORY_HEADER)

        self.reset(near_max)
        self.assertEqual(
            self.messages_of(AHMET + ["4", "00001", "1000.04"]),
            ["OK: Deposited 1000.04 TL to account 00001. Fee: 0.05 TL. Balance: 99999.99 TL."],
        )
        self.assert_files(
            near_max.replace("99000.00,SP,0", "99999.99,SP,1"),
            HISTORY_HEADER + "deposit,00001,,,1000.04,\n",
        )

    def test_np_fee_lower_boundary(self):
        zero_np = ACCOUNTS_F1.replace("300.00,NP,0", "0.00,NP,0")
        self.reset(zero_np)
        self.assertEqual(self.messages_of(MEHMET + ["4", "00002", "0.09"]), [NO_FUNDS])
        self.assert_files(zero_np, HISTORY_HEADER)

        self.reset(zero_np)
        self.assertEqual(
            self.messages_of(MEHMET + ["4", "00002", "0.10"]),
            ["OK: Deposited 0.10 TL to account 00002. Fee: 0.10 TL. Balance: 0.00 TL."],
        )
        self.assert_files(
            zero_np.replace("0.00,NP,0", "0.00,NP,1"),
            HISTORY_HEADER + "deposit,00002,,,0.10,\n",
        )

    def test_admin_deposit_prompts_and_messages(self):
        status, output = self.run_bank(ADMIN + [
            "4", "00001", "Ahmet", "25.5",
            "4", "00001", "Mehmet", "10.00",
            "4", "00003", "Ayse", "10.00",
            "0",
        ])
        self.assertEqual(status, 0)
        self.assertEqual(output,
            BANNER + PRE_LOGIN + [
                "Enter role (standard/admin):",
                "OK: Logged in as administrator.",
            ] + ADMIN_MENU + [
                "Enter account number:",
                "Enter owner name:",
                "Enter amount:",
                "OK: Deposited 25.50 TL to account 00001. Fee: 0.05 TL. Balance: 1525.45 TL.",
            ] + ADMIN_MENU + [
                "Enter account number:",
                "Enter owner name:",
                "Enter amount:",
                OWNER_MISMATCH,
            ] + ADMIN_MENU + [
                "Enter account number:",
                "Enter owner name:",
                "Enter amount:",
                DISABLED,
            ] + ADMIN_MENU + [
                SAVED,
            ])
        self.assert_files(
            ACCOUNTS_F1.replace("1500.00,SP,0", "1525.45,SP,1"),
            HISTORY_HEADER + "deposit,00001,,,25.50,\n",
        )

    def test_deposit_locked_new_account(self):
        messages = self.messages_of(ADMIN + [
            "5", "00010", "Zeynep Kaya", "0",
            "4", "00010", "Zeynep Kaya", "10.00",
        ])
        self.assertEqual(messages[1], LOCKED)
        self.assert_files(
            ACCOUNTS_F1 + "00010,Zeynep Kaya,A,0.00,SP,1\n",
            HISTORY_HEADER + "create,00010,,Zeynep Kaya,0.00,\n",
        )

    def test_deposit_auth_priority_and_huge_amount(self):
        self.assertEqual(
            self.messages_of(AHMET + ["4", "00002", "10.00"]),
            [UNAUTHORIZED],
        )
        self.assert_files(ACCOUNTS_F1, HISTORY_HEADER)

        self.reset()
        self.assertEqual(
            self.messages_of(ADMIN + ["4", "00001", "Mehmet", "abc"]),
            [OWNER_MISMATCH],
        )
        self.assert_files(ACCOUNTS_F1, HISTORY_HEADER)

        self.reset()
        self.assertEqual(
            self.messages_of(AHMET + ["4", "00099", "abc"]),
            [BAD_AMOUNT],
        )
        self.assert_files(ACCOUNTS_F1, HISTORY_HEADER)

        self.reset()
        self.assertEqual(
            self.messages_of(AHMET + ["4", "00099", "10.00"]),
            [NOT_FOUND],
        )
        self.assert_files(ACCOUNTS_F1, HISTORY_HEADER)

        self.reset()
        self.assertEqual(
            self.messages_of(AHMET + ["4", "00001", "9" * 200]),
            [OVERFLOW],
        )
        self.assert_files(ACCOUNTS_F1, HISTORY_HEADER)

    def test_invalid_selection_before_login(self):
        status, output = self.run_bank(["deposit"])
        self.assertEqual(status, 0)
        self.assertEqual(output,
            BANNER + PRE_LOGIN + [
                "Invalid selection. Try again.",
            ] + PRE_LOGIN)

    def test_exit_before_login(self):
        status, output = self.run_bank(["0"])
        self.assertEqual(status, 0)
        self.assertEqual(
            (self.directory / "data/accounts.csv").read_bytes(),
            ACCOUNTS_F1.encode("utf-8"),
        )
        self.assertEqual(
            (self.directory / "data/transactions.csv").read_bytes(),
            OLD_HISTORY.encode("utf-8"),
        )

    def test_eof_during_deposit_discards_changes(self):
        cases = [
            AHMET + ["4", "00001", "50.00", "4"],
            AHMET + ["4", "00001", "50.00", "4", "00001"],
            ADMIN + ["4", "00001", "Ahmet", "50.00", "4", "00001"],
            ADMIN + ["4", "00001", "Ahmet", "50.00", "4", "00001", "Ahmet"],
        ]
        for lines in cases:
            with self.subTest(lines=lines):
                self.reset()
                status, output = self.run_bank(lines)
                self.assertEqual(status, 1)
                self.assertEqual(output[-1], ABORTED)
                self.assertEqual(
                    (self.directory / "data/accounts.csv").read_bytes(),
                    ACCOUNTS_F1.encode("utf-8"),
                )
                self.assertEqual(
                    (self.directory / "data/transactions.csv").read_bytes(),
                    OLD_HISTORY.encode("utf-8"),
                )


if __name__ == "__main__":
    unittest.main()
