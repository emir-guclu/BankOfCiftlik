"""System tests of withdrawal, transfer and paybill (FR-02 to FR-04).

Run from the repository root:  python -m unittest discover -s tests/system -v

The program is compiled from src/ before the tests, so an old build is never
tested. Set BANK_EXE to test an existing program instead. Every test runs in
its own temporary directory with fresh CSV files.

Expected results come from the project specification, docs/console-rules.md and
the menu design in docs/ui-redesign-plan.md, never from program output.
"""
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
OLD_HISTORY = HISTORY_HEADER + "deposit,00002,,,1.00,\n"

# Specification section 4.1
ACCOUNTS = (ACCOUNTS_HEADER
            + "00001,Ahmet,A,1500.00,SP,0\n"
            + "00002,Mehmet,A,300.00,NP,0\n"
            + "00003,Ayse,D,50.00,SP,0\n")

# Menu selections, docs/ui-redesign-plan.md section 5
LOGIN = "1"
WITHDRAWAL = "1"
TRANSFER = "2"
PAYBILL = "3"
CREATE = "5"
LOGOUT = "0"

AHMET = [LOGIN, "standard", "Ahmet"]
ADMIN = [LOGIN, "admin"]

# Menus, docs/ui-redesign-plan.md sections 2.1, 2.3 and 2.4
BANNER = ["=== Bank of Ciftlik ===", ""]
LOGIN_MENU = ["[1] Login", "[0] Exit", "Select:"]
AHMET_MENU = [
    "--- Ahmet's Menu ---",
    "[1] Withdrawal",
    "[2] Transfer",
    "[3] Pay Bill",
    "[4] Deposit",
    "[0] Logout",
    "Select:"]
ADMIN_MENU = [
    "--- Admin Menu ---",
    "[1] Withdrawal    [5] Create Account",
    "[2] Transfer      [6] Delete Account",
    "[3] Pay Bill      [7] Disable Account",
    "[4] Deposit       [8] Change Plan",
    "[0] Logout",
    "Select:"]

SAVED = "OK: Logged out. Files saved."
ABORTED = ("ERROR [ERR_EOF_ABORT]: Input ended before logout. "
           "Changes discarded; files not modified.")
UNAUTHORIZED = ("ERROR [ERR_UNAUTHORIZED]: You are not authorized to perform "
                "this operation.")
OWNER_MISMATCH = "ERROR [ERR_OWNER_MISMATCH]: Owner name does not match the account."
BAD_ACCOUNT = ("ERROR [ERR_INVALID_ACCOUNT_ID]: Invalid account number. "
               "Use five digits from 00001 to 99999.")
BAD_AMOUNT = ("ERROR [ERR_INVALID_AMOUNT]: Invalid amount. Use digits with at "
              "most two decimals. Monetary commands require a positive amount.")
BAD_COMPANY = "ERROR [ERR_INVALID_COMPANY]: Invalid company code. Use EC, CQ or FI."
NOT_FOUND = "ERROR [ERR_ACCOUNT_NOT_FOUND]: Account not found."
DISABLED = "ERROR [ERR_ACCOUNT_DISABLED]: Account is disabled."
SAME_ACCOUNT = "ERROR [ERR_SAME_ACCOUNT]: Source and target accounts must be different."
LOCKED = ("ERROR [ERR_NEW_ACCOUNT_LOCKED]: Account was created in this session "
          "and is locked until the next session.")
WITHDRAWAL_LIMIT = ("ERROR [ERR_WITHDRAWAL_LIMIT]: Session withdrawal limit of "
                    "500.00 TL would be exceeded.")
TRANSFER_LIMIT = ("ERROR [ERR_TRANSFER_LIMIT]: Session transfer limit of "
                  "1000.00 TL would be exceeded.")
PAYBILL_LIMIT = ("ERROR [ERR_PAYBILL_LIMIT]: Session bill payment limit of "
                 "2000.00 TL for this company would be exceeded.")
NO_FUNDS = "ERROR [ERR_INSUFFICIENT_FUNDS]: Insufficient balance after amount and fee."
TOO_MUCH = "ERROR [ERR_BALANCE_OVERFLOW]: Resulting balance would exceed 99999.99 TL."

program = None
build_directory = None


def setUpModule():
    global program, build_directory
    if os.environ.get("BANK_EXE"):
        program = str(Path(os.environ["BANK_EXE"]).resolve())
        return
    build_directory = tempfile.mkdtemp(prefix="bank-build-")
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


class MonetaryTestCase(unittest.TestCase):
    maxDiff = None

    def setUp(self):
        directory = tempfile.TemporaryDirectory(prefix="bank-test-")
        self.addCleanup(directory.cleanup)
        self.directory = Path(directory.name)
        (self.directory / "data").mkdir()
        self.reset()

    def reset(self, accounts=ACCOUNTS):
        self.write("accounts.csv", accounts)
        self.write("transactions.csv", OLD_HISTORY)

    def write(self, name, text):
        (self.directory / "data" / name).write_bytes(text.encode("utf-8"))

    def read(self, name):
        data = (self.directory / "data" / name).read_bytes()
        return data.decode("utf-8").replace("\r\n", "\n")

    def run_bank(self, lines, newline="\n"):
        """Returns (exit status, console lines). Input ends after the lines."""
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

    def results(self, lines):
        """Runs a whole session and returns only its OK and ERROR lines,
        without the login and logout confirmations."""
        status, output = self.run_bank(lines + [LOGOUT])
        messages = [line for line in output if line.startswith(("OK: ", "ERROR "))]
        self.assertEqual(status, 0)
        self.assertEqual(messages[-1], SAVED)
        return messages[1:-1]

    def assert_rejected(self, login, request, message, accounts=ACCOUNTS):
        """The request gives exactly one error and leaves no trace in the files."""
        with self.subTest(request=[value[:20] for value in request]):
            self.reset(accounts)
            self.assertEqual(self.results(login + request), [message])
            self.assert_files(accounts, HISTORY_HEADER)


class SessionTests(MonetaryTestCase):
    SPECIFICATION_INPUT = AHMET + [
        WITHDRAWAL, "00001", "200.00",
        WITHDRAWAL, "00001", "300.01",
        TRANSFER, "00001", "00002", "100.00",
        PAYBILL, "00001", "EC", "50.00",
        LOGOUT]
    SPECIFICATION_OUTPUT = [
        *BANNER,
        *LOGIN_MENU,
        "Enter role (standard/admin):",
        "Enter owner name:",
        "OK: Logged in as standard user Ahmet.",
        *AHMET_MENU,
        "Enter account number:",
        "Enter amount:",
        "OK: Withdrew 200.00 TL from account 00001. Fee: 0.05 TL. Balance: 1299.95 TL.",
        *AHMET_MENU,
        "Enter account number:",
        "Enter amount:",
        WITHDRAWAL_LIMIT,
        *AHMET_MENU,
        "Enter source account number:",
        "Enter target account number:",
        "Enter amount:",
        "OK: Transferred 100.00 TL from account 00001 to account 00002. "
        "Fee: 0.05 TL. Balance: 1199.90 TL.",
        *AHMET_MENU,
        "Enter account number:",
        "Enter company code (EC/CQ/FI):",
        "Enter amount:",
        "OK: Paid 50.00 TL to EC from account 00001. Fee: 0.05 TL. Balance: 1149.85 TL.",
        *AHMET_MENU,
        SAVED]
    SPECIFICATION_ACCOUNTS = (ACCOUNTS_HEADER
                              + "00001,Ahmet,A,1149.85,SP,3\n"
                              + "00002,Mehmet,A,400.00,NP,1\n"
                              + "00003,Ayse,D,50.00,SP,0\n")
    SPECIFICATION_HISTORY = (HISTORY_HEADER
                             + "withdrawal,00001,,,200.00,\n"
                             + "transfer,00001,00002,,100.00,\n"
                             + "paybill,00001,,,50.00,EC\n")

    def test_sm_01(self):
        """TC-SM-01 specification 4.3 session: full console, both files, status"""
        status, output = self.run_bank(self.SPECIFICATION_INPUT)
        self.assertEqual(output, self.SPECIFICATION_OUTPUT)
        self.assertEqual(status, 0)
        self.assert_files(self.SPECIFICATION_ACCOUNTS, self.SPECIFICATION_HISTORY)

    def test_sm_02(self):
        """TC-SM-02 the same session with CRLF input"""
        status, output = self.run_bank(self.SPECIFICATION_INPUT, newline="\r\n")
        self.assertEqual((status, output), (0, self.SPECIFICATION_OUTPUT))
        self.assert_files(self.SPECIFICATION_ACCOUNTS, self.SPECIFICATION_HISTORY)

    def test_sm_03(self):
        """TC-SM-03 specification 8.1 example TC-W02: 200.00 then 300.01"""
        messages = self.results(AHMET + [WITHDRAWAL, "00001", "200.00",
                                         WITHDRAWAL, "00001", "300.01"])
        self.assertEqual(messages[1], WITHDRAWAL_LIMIT)
        self.assert_files(ACCOUNTS.replace("1500.00,SP,0", "1299.95,SP,1"),
                          HISTORY_HEADER + "withdrawal,00001,,,200.00,\n")

    def test_sm_04(self):
        """TC-SM-04 next session reloads balances, resets limits and history"""
        first = self.results(AHMET + [WITHDRAWAL, "00001", "500.00"])
        second = self.results(AHMET + [WITHDRAWAL, "00001", "500.00"])
        self.assertEqual(first, ["OK: Withdrew 500.00 TL from account 00001. "
                                 "Fee: 0.05 TL. Balance: 999.95 TL."])
        self.assertEqual(second, ["OK: Withdrew 500.00 TL from account 00001. "
                                  "Fee: 0.05 TL. Balance: 499.90 TL."])
        self.assert_files(ACCOUNTS.replace("1500.00,SP,0", "499.90,SP,2"),
                          HISTORY_HEADER + "withdrawal,00001,,,500.00,\n")

    def test_sm_05(self):
        """TC-SM-05 admin session: owner prompts, limit exemption, plan fees"""
        status, output = self.run_bank(ADMIN + [
            WITHDRAWAL, "00001", "Ahmet", "500.01",
            TRANSFER, "00002", "Mehmet", "00001", "100",
            PAYBILL, "00002", "Mehmet", "FI", "0.5",
            LOGOUT])
        self.assertEqual(output, [
            *BANNER,
            *LOGIN_MENU,
            "Enter role (standard/admin):",
            "OK: Logged in as administrator.",
            *ADMIN_MENU,
            "Enter account number:",
            "Enter owner name:",
            "Enter amount:",
            "OK: Withdrew 500.01 TL from account 00001. Fee: 0.05 TL. Balance: 999.94 TL.",
            *ADMIN_MENU,
            "Enter source account number:",
            "Enter owner name:",
            "Enter target account number:",
            "Enter amount:",
            "OK: Transferred 100.00 TL from account 00002 to account 00001. "
            "Fee: 0.10 TL. Balance: 199.90 TL.",
            *ADMIN_MENU,
            "Enter account number:",
            "Enter owner name:",
            "Enter company code (EC/CQ/FI):",
            "Enter amount:",
            "OK: Paid 0.50 TL to FI from account 00002. Fee: 0.10 TL. Balance: 199.30 TL.",
            *ADMIN_MENU,
            SAVED])
        self.assertEqual(status, 0)
        self.assert_files(ACCOUNTS_HEADER
                          + "00001,Ahmet,A,1099.94,SP,2\n"
                          + "00002,Mehmet,A,199.30,NP,2\n"
                          + "00003,Ayse,D,50.00,SP,0\n",
                          HISTORY_HEADER
                          + "withdrawal,00001,,,500.01,\n"
                          + "transfer,00002,00001,,100.00,\n"
                          + "paybill,00002,,,0.50,FI\n")

    def test_sm_06(self):
        """TC-SM-06 input ends at the menu or a prompt: status 1, files byte-identical"""
        requests = [
            (AHMET, [WITHDRAWAL, "00001"]),
            (AHMET, [TRANSFER, "00001", "00002"]),
            (AHMET, [PAYBILL, "00001", "EC"]),
            (ADMIN, [WITHDRAWAL, "00001", "Ahmet"]),
            (ADMIN, [TRANSFER, "00001", "Ahmet", "00002"]),
            (ADMIN, [PAYBILL, "00001", "Ahmet", "EC"])]
        for login, request in requests:
            accepted = [WITHDRAWAL, "00001", "10.00"]
            if login is ADMIN:
                accepted.insert(2, "Ahmet")
            for length in range(len(request) + 1):
                with self.subTest(login=login[1], request=request[:length]):
                    self.reset()
                    status, output = self.run_bank(login + accepted + request[:length])
                    self.assertEqual((status, output[-1]), (1, ABORTED))
                    self.assertEqual((self.directory / "data/accounts.csv").read_bytes(),
                                     ACCOUNTS.encode())
                    self.assertEqual((self.directory / "data/transactions.csv").read_bytes(),
                                     OLD_HISTORY.encode())


class LimitAndBalanceTests(MonetaryTestCase):
    RICH = ACCOUNTS.replace("1500.00", "9000.00")

    def test_sm_07(self):
        """TC-SM-07 withdrawal total 499.99, 500.00, then 500.01"""
        self.assertEqual(self.results(AHMET + [WITHDRAWAL, "00001", "499.99",
                                               WITHDRAWAL, "00001", "0.01",
                                               WITHDRAWAL, "00001", "0.01"]),
                         ["OK: Withdrew 499.99 TL from account 00001. "
                          "Fee: 0.05 TL. Balance: 999.96 TL.",
                          "OK: Withdrew 0.01 TL from account 00001. "
                          "Fee: 0.05 TL. Balance: 999.90 TL.",
                          WITHDRAWAL_LIMIT])

    def test_sm_08(self):
        """TC-SM-08 transfer total 999.99, 1000.00, then 1000.01"""
        self.assertEqual(self.results(AHMET + [TRANSFER, "00001", "00002", "999.99",
                                               TRANSFER, "00001", "00002", "0.01",
                                               TRANSFER, "00001", "00002", "0.01"]),
                         ["OK: Transferred 999.99 TL from account 00001 to account "
                          "00002. Fee: 0.05 TL. Balance: 499.96 TL.",
                          "OK: Transferred 0.01 TL from account 00001 to account "
                          "00002. Fee: 0.05 TL. Balance: 499.90 TL.",
                          TRANSFER_LIMIT])

    def test_sm_09(self):
        """TC-SM-09 bill limit of 2000.00 is separate for each company"""
        self.reset(self.RICH)
        self.assertEqual(self.results(AHMET + [PAYBILL, "00001", "EC", "2000.00",
                                               PAYBILL, "00001", "EC", "0.01",
                                               PAYBILL, "00001", "CQ", "2000.00",
                                               PAYBILL, "00001", "FI", "2000.00"]),
                         ["OK: Paid 2000.00 TL to EC from account 00001. "
                          "Fee: 0.05 TL. Balance: 6999.95 TL.",
                          PAYBILL_LIMIT,
                          "OK: Paid 2000.00 TL to CQ from account 00001. "
                          "Fee: 0.05 TL. Balance: 4999.90 TL.",
                          "OK: Paid 2000.00 TL to FI from account 00001. "
                          "Fee: 0.05 TL. Balance: 2999.85 TL."])

    def test_sm_10(self):
        """TC-SM-10 two accounts of one owner share the withdrawal limit"""
        self.reset(ACCOUNTS + "00004,Ahmet,A,1000.00,NP,0\n")
        self.assertEqual(self.results(AHMET + [WITHDRAWAL, "00001", "300.00",
                                               WITHDRAWAL, "00004", "200.01",
                                               WITHDRAWAL, "00004", "200.00"]),
                         ["OK: Withdrew 300.00 TL from account 00001. "
                          "Fee: 0.05 TL. Balance: 1199.95 TL.",
                          WITHDRAWAL_LIMIT,
                          "OK: Withdrew 200.00 TL from account 00004. "
                          "Fee: 0.10 TL. Balance: 799.90 TL."])

    def test_sm_11(self):
        """TC-SM-11 500.05 is just enough to withdraw 500.00, 500.04 is not"""
        self.reset(ACCOUNTS.replace("1500.00", "500.05"))
        self.assertEqual(self.results(AHMET + [WITHDRAWAL, "00001", "500.00"]),
                         ["OK: Withdrew 500.00 TL from account 00001. "
                          "Fee: 0.05 TL. Balance: 0.00 TL."])
        self.assert_rejected(AHMET, [WITHDRAWAL, "00001", "500.00"], NO_FUNDS,
                             ACCOUNTS.replace("1500.00", "500.04"))

    def test_sm_12(self):
        """TC-SM-12 target may reach 99999.99 but not 100000.00"""
        full = ACCOUNTS.replace("300.00", "99900.00")
        self.reset(full)
        self.assertEqual(self.results(AHMET + [TRANSFER, "00001", "00002", "99.99"]),
                         ["OK: Transferred 99.99 TL from account 00001 to account "
                          "00002. Fee: 0.05 TL. Balance: 1399.96 TL."])
        self.assertIn("00002,Mehmet,A,99999.99,NP,1\n", self.read("accounts.csv"))
        self.assert_rejected(AHMET, [TRANSFER, "00001", "00002", "100.00"],
                             TOO_MUCH, full)


class RejectionTests(MonetaryTestCase):
    def test_sm_13(self):
        """TC-SM-13 malformed input"""
        for request, message in [
                ([WITHDRAWAL, "12X45", "10.00"], BAD_ACCOUNT),
                ([WITHDRAWAL, "00000", "10.00"], BAD_ACCOUNT),
                ([TRANSFER, "00001", "0002", "10.00"], BAD_ACCOUNT),
                ([PAYBILL, "00001", "XX", "10.00"], BAD_COMPANY),
                ([PAYBILL, "00001", "ec", "50.00"], BAD_COMPANY)]:
            self.assert_rejected(AHMET, request, message)
        for amount in ["", "0", "0.00", "10.555", "10.", ".50", "-5", "+5", "abc",
                       "10,50", " 10", "10 ", "1" * 300]:
            self.assert_rejected(AHMET, [WITHDRAWAL, "00001", amount], BAD_AMOUNT)

    def test_sm_14(self):
        """TC-SM-14 account does not exist, is disabled, foreign or identical"""
        for request, message in [
                ([WITHDRAWAL, "00009", "10.00"], NOT_FOUND),
                ([TRANSFER, "00001", "00099", "10.00"], NOT_FOUND),
                ([TRANSFER, "00001", "00003", "10.00"], DISABLED),
                ([TRANSFER, "00001", "00001", "10.00"], SAME_ACCOUNT),
                ([WITHDRAWAL, "00002", "10.00"], UNAUTHORIZED),
                ([TRANSFER, "00002", "00001", "10.00"], UNAUTHORIZED),
                ([PAYBILL, "00002", "EC", "10.00"], UNAUTHORIZED)]:
            self.assert_rejected(AHMET, request, message)
        self.assert_rejected(ADMIN, [WITHDRAWAL, "00003", "Ayse", "10.00"], DISABLED)
        self.assert_rejected(ADMIN, [WITHDRAWAL, "00001", "ahmet", "10.00"],
                             OWNER_MISMATCH)

    def test_sm_15(self):
        """TC-SM-15 amounts too large for the program are rejected safely"""
        huge = "9" * 200
        for request, message in [
                ([WITHDRAWAL, "00001", huge], WITHDRAWAL_LIMIT),
                ([TRANSFER, "00001", "00002", huge], TRANSFER_LIMIT),
                ([PAYBILL, "00001", "EC", huge], PAYBILL_LIMIT)]:
            self.assert_rejected(AHMET, request, message)
        self.assert_rejected(ADMIN, [WITHDRAWAL, "00001", "Ahmet", huge], NO_FUNDS)

    def test_sm_16(self):
        """TC-SM-16 error priority of docs/error-priority.md (EX-07)"""
        self.assert_rejected(ADMIN, [WITHDRAWAL, "00001", "Mehmet", "abc"],
                             OWNER_MISMATCH)
        self.assert_rejected(ADMIN, [TRANSFER, "00001", "Mehmet", "00001", "10.00"],
                             OWNER_MISMATCH)
        self.assert_rejected(AHMET, [TRANSFER, "00001", "00099", "abc"], BAD_AMOUNT)
        self.assert_rejected(AHMET, [WITHDRAWAL, "00001", "1500.00"],
                             WITHDRAWAL_LIMIT)
        self.reset()
        self.assertEqual(self.results(AHMET + [WITHDRAWAL, "00001", "500.00",
                                               WITHDRAWAL, "00009", "50.00"])[1],
                         NOT_FOUND)

    def test_sm_17(self):
        """TC-SM-17 no monetary command before login, by number or by name"""
        for selection in [TRANSFER, PAYBILL, "4", "withdrawal", "transfer",
                          "paybill", "logout", "withdrawal 12X45 50.00"]:
            with self.subTest(selection=selection):
                self.reset()
                status, output = self.run_bank([selection])
                self.assertEqual(output, [
                    *BANNER,
                    *LOGIN_MENU,
                    "Invalid selection. Try again.",
                    *LOGIN_MENU])
                self.assertEqual(status, 0)
                self.assert_files(ACCOUNTS, OLD_HISTORY)

    def test_sm_18(self):
        """TC-SM-18 an account created in this session is locked"""
        messages = self.results(ADMIN + [
            CREATE, "00010", "Zeynep Kaya", "100.00",
            WITHDRAWAL, "00010", "Zeynep Kaya", "10.00",
            TRANSFER, "00001", "Ahmet", "00010", "10.00",
            PAYBILL, "00010", "Zeynep Kaya", "EC", "10.00"])
        self.assertEqual(messages[1:], [LOCKED, LOCKED, LOCKED])
        self.assert_files(ACCOUNTS + "00010,Zeynep Kaya,A,100.00,SP,1\n",
                          HISTORY_HEADER + "create,00010,,Zeynep Kaya,100.00,\n")


if __name__ == "__main__":
    unittest.main()
