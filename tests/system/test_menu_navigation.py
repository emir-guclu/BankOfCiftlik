"""System tests of the numbered console menu added by docs/ui-redesign-plan.md.

Run from the repository root:  python -m unittest discover -s tests/system -v

The program is compiled from src/ before the tests, so an old build is never
tested. Set BANK_EXE to test an existing program instead. Every test runs in
its own temporary directory with fresh CSV files.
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

ACCOUNTS = (ACCOUNTS_HEADER
            + "00001,Ahmet,A,1500.00,SP,0\n"
            + "00002,Mehmet,A,300.00,NP,0\n"
            + "00003,Ayse,D,50.00,SP,0\n")

BANNER = ["=== Bank of Ciftlik ===", ""]
PRE_LOGIN_MENU = ["[1] Login", "[0] Exit"]
INVALID_SELECTION = "Invalid selection. Try again."
INVALID_COMMAND = "ERROR [ERR_INVALID_COMMAND]: Unknown or malformed command."
UNAUTHORIZED = ("ERROR [ERR_UNAUTHORIZED]: You are not authorized to perform "
                "this operation.")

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


class MenuTestCase(unittest.TestCase):
    maxDiff = None

    def setUp(self):
        directory = tempfile.TemporaryDirectory(prefix="bank-test-")
        self.addCleanup(directory.cleanup)
        self.directory = Path(directory.name)
        (self.directory / "data").mkdir()
        self.write("accounts.csv", ACCOUNTS)
        self.write("transactions.csv", HISTORY_HEADER)

    def write(self, name, text):
        (self.directory / "data" / name).write_bytes(text.encode("utf-8"))

    def run_bank(self, lines):
        text = "".join(line + "\n" for line in lines)
        result = subprocess.run([program], input=text.encode("utf-8"),
                                capture_output=True, cwd=self.directory, timeout=20)
        self.assertEqual(result.stderr, b"")
        output = result.stdout.decode("utf-8").replace("\r\n", "\n")
        return result.returncode, output.splitlines()

    def test_banner_and_pre_login_menu_shown_first(self):
        status, output = self.run_bank(["0"])
        self.assertEqual(output[:4], BANNER + PRE_LOGIN_MENU)
        self.assertEqual(status, 0)

    def test_pre_login_invalid_selection_repeats_menu(self):
        status, output = self.run_bank(["9", "0"])
        self.assertIn(INVALID_SELECTION, output)
        self.assertEqual(output.count("[1] Login"), 2)
        self.assertEqual(status, 0)

    def test_pre_login_exit_is_clean(self):
        status, output = self.run_bank(["0"])
        self.assertEqual(status, 0)
        self.assertNotIn("Enter role (standard/admin):", output)

    def test_pre_login_numeric_one_starts_login(self):
        status, output = self.run_bank(["1", "standard", "Ahmet", "0"])
        self.assertIn("OK: Logged in as standard user Ahmet.", output)
        self.assertEqual(status, 0)

    def test_pre_login_eof_exits_cleanly(self):
        status, output = self.run_bank([])
        self.assertEqual(status, 0)
        self.assertNotIn("ERROR", "\n".join(output))

    def test_standard_menu_numeric_one_routes_to_withdrawal(self):
        status, output = self.run_bank(
            ["1", "standard", "Ahmet", "1", "00001", "10.00", "0"])
        self.assertIn("OK: Withdrew 10.00 TL from account 00001."
                      " Fee: 0.05 TL. Balance: 1489.95 TL.", output)
        self.assertEqual(status, 0)

    def test_standard_menu_admin_only_number_is_invalid_command(self):
        status, output = self.run_bank(["1", "standard", "Ahmet", "5", "0"])
        self.assertIn(INVALID_COMMAND, output)
        self.assertNotIn(UNAUTHORIZED, output)
        self.assertEqual(status, 0)

    def test_standard_menu_admin_only_name_is_unauthorized(self):
        status, output = self.run_bank(["1", "standard", "Ahmet", "create", "0"])
        self.assertIn(UNAUTHORIZED, output)
        self.assertNotIn(INVALID_COMMAND, output)
        self.assertEqual(status, 0)

    def test_admin_menu_numeric_five_routes_to_create(self):
        status, output = self.run_bank(
            ["1", "admin", "5", "00010", "Zeynep Kaya", "0", "0"])
        self.assertIn(
            "OK: Created account 00010 for Zeynep Kaya. Plan: SP. Balance: 0.00 TL.",
            output)
        self.assertEqual(status, 0)

    def test_name_input_still_works_at_post_login_menu(self):
        status, output = self.run_bank(
            ["1", "standard", "Ahmet", "withdrawal", "00001", "10.00", "0"])
        self.assertIn("OK: Withdrew 10.00 TL from account 00001."
                      " Fee: 0.05 TL. Balance: 1489.95 TL.", output)
        self.assertEqual(status, 0)

    def test_post_login_eof_at_select_aborts(self):
        status, output = self.run_bank(["1", "standard", "Ahmet"])
        self.assertEqual(status, 1)
        self.assertIn(
            "ERROR [ERR_EOF_ABORT]: Input ended before logout. "
            "Changes discarded; files not modified.", output)

    def test_post_login_eof_leaves_files_untouched(self):
        self.run_bank(["1", "standard", "Ahmet"])
        self.assertEqual(self.read("accounts.csv"), ACCOUNTS)
        self.assertEqual(self.read("transactions.csv"), HISTORY_HEADER)

    def read(self, name):
        data = (self.directory / "data" / name).read_bytes()
        return data.decode("utf-8").replace("\r\n", "\n")


if __name__ == "__main__":
    unittest.main()
