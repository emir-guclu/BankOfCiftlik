"""Runs the whole test suite against every mutant and reports the score.

    python scripts/run_mutants.py [--initial-tests COMMIT] [--report FILE] [--cc gcc]

Mutants are listed in mutants/mutants.csv; mutants/README.md explains how to add
one. Everything is built and run in a temporary copy outside the repository, so
the original sources and the Git branches are only read.

1. The original program must pass every unit and system test.
2. Each patch is applied to a fresh copy of the same original sources.
3. The same tests run on each mutant. One failing test kills it.

With --initial-tests the run is made twice on the same sources and mutants: with
the tests/ folder of that commit (initial suite) and with the present one
(improved suite). Without it, only the present suite runs.

Score = 100 * K / (M - E): K killed, M valid, E justified equivalent mutants.
A row without a change is PENDING and never counted.
Exit status: 0 after a complete run, also when mutants survive. 1 when the
original program fails, the list is wrong or a mutant is invalid.
"""
import argparse
import csv
import os
import re
import shutil
import signal
import subprocess
import sys
import tarfile
import tempfile
import threading
from collections import namedtuple
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
MANIFEST = ROOT / "mutants" / "mutants.csv"
COLUMNS = ["id", "author", "type", "change", "equivalent_because"]
TYPES = ["value", "decision", "statement"]
REQUIRED_MUTANTS = 9
REQUIRED_AUTHORS = 3
# No -Werror: a removed statement may leave an unused variable behind, and a
# warning does not make a mutant invalid.
FLAGS = ["-std=c11", "-Wall", "-Wextra", "-Wpedantic", "-Iinclude"]
UNIT_TIMEOUT = 20
SYSTEM_TIMEOUT = 60

Failure = namedtuple("Failure", "test detail")
Verdict = namedtuple("Verdict", "name failures note")
Suite = namedtuple("Suite", "name description verdicts")
Result = namedtuple("Result", "status output")
# Limits compilers and tests to half of the processors.
slots = threading.Semaphore(max(2, (os.cpu_count() or 2) // 2))


class Problem(Exception):
    pass


def kill_tree(process):
    if os.name == "nt":
        subprocess.run(["taskkill", "/F", "/T", "/PID", str(process.pid)],
                       capture_output=True)
    else:
        os.killpg(process.pid, signal.SIGKILL)


def run(arguments, cwd, timeout=120, text=None, extra=None):
    """Returns the status, or None after a timeout, and the joined output."""
    environment = dict(os.environ, LC_ALL="C", PYTHONDONTWRITEBYTECODE="1",
                       **(extra or {}))
    with slots:
        process = subprocess.Popen(
            [str(value) for value in arguments], cwd=cwd, env=environment,
            stdin=subprocess.PIPE, stdout=subprocess.PIPE, stderr=subprocess.STDOUT,
            start_new_session=os.name != "nt")
        try:
            data, _ = process.communicate((text or "").encode("utf-8"), timeout)
            status = process.returncode
        except subprocess.TimeoutExpired:
            kill_tree(process)
            data, _ = process.communicate()
            status = None
    return Result(status, data.decode("utf-8", "replace").replace("\r\n", "\n"))


# ---------- Mutant list ----------

def read_patch(name):
    path = ROOT / "mutants" / (name + ".patch")
    if not path.is_file():
        raise Problem("%s: %s is missing" % (name, path.name))
    patch = path.read_bytes().decode("utf-8").replace("\r\n", "\n")
    files = re.findall(r"^\+\+\+ b/(\S+)$", patch, re.M)
    if len(files) != 1 or len(re.findall(r"^@@ ", patch, re.M)) != 1:
        raise Problem("%s: a mutant must change one place in one file" % name)
    if not re.match(r"(src/\w+\.c|include/\w+\.h)$", files[0]):
        raise Problem("%s: only src/*.c or include/*.h may be mutated" % name)
    marks = "".join(line[:1] for line in patch[patch.index("@@ "):].splitlines()[1:])
    if len(re.findall(r"[-+]+", marks)) != 1:
        raise Problem("%s: a mutant must be one change, not several or none" % name)
    return files[0], patch


def read_mutants():
    with open(MANIFEST, encoding="utf-8", newline="") as file:
        reader = csv.DictReader(file)
        if reader.fieldnames != COLUMNS:
            raise Problem("mutants.csv must have the columns " + ",".join(COLUMNS))
        rows = list(reader)
    seen = {}
    for row in rows:
        name = row["id"] or ""
        if None in row or None in row.values():
            raise Problem("%s: wrong number of columns; quote text with commas" % name)
        if not re.match(r"[A-Za-z0-9-]+$", name):
            raise Problem("invalid mutant ID %r" % name)
        if row["type"] not in TYPES or not row["author"]:
            raise Problem("%s: an author and a type of %s are required"
                          % (name, "/".join(TYPES)))
        row["pending"] = not row["change"]
        if row["pending"]:
            if (ROOT / "mutants" / (name + ".patch")).exists():
                raise Problem("%s: has a patch, so describe the change" % name)
            if name in seen:
                raise Problem("%s: same ID twice" % name)
            seen[name] = None
            continue
        row["file"], row["patch"] = read_patch(name)
        body = row["patch"][row["patch"].index("@@ "):]
        for other, earlier in seen.items():
            if other == name or earlier == (row["file"], body):
                raise Problem("%s: same ID or same change as %s" % (name, other))
        seen[name] = (row["file"], body)
    listed = {row["id"] for row in rows}
    for path in sorted((ROOT / "mutants").glob("*.patch")):
        if path.stem not in listed:
            raise Problem("%s is not listed in mutants.csv" % path.name)
    if not rows:
        raise Problem("mutants.csv lists no mutants")
    return rows


def changed_statement(patch):
    """The removed and added source lines, for example `a < b` -> `a <= b`."""
    body = patch[patch.index("@@ "):]
    old, new = (" ".join(" ".join(re.findall(pattern, body, re.M)).split())
                for pattern in (r"^-(.*)$", r"^\+(.*)$"))
    return "`%s` -> %s" % (old, "`%s`" % new if new else "removed") if old \
        else "added `%s`" % new


# ---------- Building and testing one program ----------

def take_snapshot(target):
    """Copies the original sources once; every program of the run starts here."""
    for folder in ("src", "include"):
        shutil.copytree(ROOT / folder, target / folder)
        for path in (target / folder).iterdir():    # LF, so that patches apply
            path.write_bytes(path.read_bytes().replace(b"\r\n", b"\n"))


def take_tests(target, commit):
    """Copies tests/ from the working tree, or from a commit if one is given."""
    if commit is None:
        shutil.copytree(ROOT / "tests", target / "tests",
                        ignore=shutil.ignore_patterns("tmp", "__pycache__"))
        return
    target.mkdir()
    archive = target / "tests.tar"
    git("archive", "--format=tar", "-o", str(archive), commit, "tests")
    with tarfile.open(archive) as file:
        file.extractall(target, filter="data")


def make_tree(target, snapshot, tests):
    for folder in ("src", "include"):
        shutil.copytree(snapshot / folder, target / folder)
    shutil.copytree(tests / "tests", target / "tests")
    (target / "obj").mkdir()
    (target / "temp").mkdir()


def build(cc, tree, pool, changed=None, original=None):
    """Compiles the program and the unit tests; returns the compiler errors.

    A change in one .c file affects one object file only, so the others are
    taken from the original build. A changed header rebuilds everything."""
    sources = sorted((tree / "src").glob("*.c"))
    tests = sorted((tree / "tests/unit").glob("test_*.c"))

    def compile_one(path):
        name = path.relative_to(tree).as_posix()
        target = "obj/%s.o" % path.stem
        if changed and changed.endswith(".c") and name != changed:
            shutil.copyfile(original / target, tree / target)
            return Result(0, "")
        return run([cc] + FLAGS + ["-c", name, "-o", target], tree)

    def link_one(task):
        name, objects = task
        return run([cc] + ["obj/%s.o" % item for item in objects]
                   + ["-o", "obj/%s.exe" % name], tree)

    modules = [path.stem for path in sources]
    library = [name for name in modules if name != "main"]
    links = [("bank", modules)] + [(path.stem, [path.stem] + library) for path in tests]
    for work, items in ((compile_one, sources + tests), (link_one, links)):
        errors = [result.output for result in pool.map(work, items)
                  if result.status != 0]
        if errors:
            return "\n".join(errors)
    return ""


def one_line(text, limit=230):
    text = " ".join(text.split())
    return text if len(text) <= limit else text[:limit - 3] + "..."


def run_unit(tree, name):
    """Runs a unit test program in its own directory with fresh fixtures."""
    directory = tree / "run" / name
    shutil.copytree(tree / "tests/fixtures", directory / "tests/fixtures")
    (directory / "tests/tmp").mkdir()
    result = run([tree / "obj" / (name + ".exe")], directory, UNIT_TIMEOUT)
    failures = []
    for line in result.output.splitlines():
        match = re.match(r"FAIL (TC-\S+) (.*)", line) \
            or re.match(r"FAIL (?:\S*/)?(\w+\.c:\d+): (.*)", line)
        if match:
            failures.append(Failure(match.group(1), one_line(match.group(2))))
    if result.status is None:
        failures.append(Failure(name, "did not finish in %d s" % UNIT_TIMEOUT))
    elif result.status != 0 and (not failures or result.status != 1):
        failures.append(Failure(name, "ended with status %d" % result.status))
    return failures


def difference(block):
    """The first difference that unittest shows for a failed test, in the order
    of the assertion's arguments (actual value first in this project)."""
    found = re.search(r"^First differing element \d+:\n(.*)\n(.*)$", block, re.M)
    if found is None:
        found = re.search(r"^- (.*)\n(?:\?.*\n)?\+ (.*)$", block, re.M)
    if found:
        return one_line("%s instead of %s" % (found.group(1), found.group(2)))
    reason = re.search(r"^\w*(?:Error|Exception|Expired)\b.*", block, re.M)
    return one_line(reason.group(0) if reason else "failed")


def run_system(tree):
    """Runs all system tests against the program that is already built."""
    temporary = str(tree / "temp")
    result = run([sys.executable, "-m", "unittest", "discover", "-s", "tests/system", "-v"],
                 tree, SYSTEM_TIMEOUT,
                 extra={"BANK_EXE": str(tree / "obj/bank.exe"),
                        "TEMP": temporary, "TMP": temporary, "TMPDIR": temporary})
    if result.status is None:
        return [Failure("tests/system", "did not finish in %d s" % SYSTEM_TIMEOUT)]
    failures = {}
    for block in result.output.split("\n" + "=" * 70 + "\n")[1:]:
        match = re.match(r"(?:FAIL|ERROR): (\S+)[^\n]*\n(?:(TC-\S+) )?", block)
        if match is None or match.group(1) in ("setUpModule", "setUpClass"):
            raise Problem("system tests could not start:\n" + block)
        failures.setdefault(match.group(2) or match.group(1), difference(block))
    if result.status != 0 and not failures:
        raise Problem("system tests could not run:\n" + result.output[-2000:])
    return [Failure(*item) for item in failures.items()]


def test(tree, pool):
    names = [path.stem for path in sorted((tree / "tests/unit").glob("test_*.c"))]
    has_system = any((tree / "tests/system").glob("test*.py"))
    system = pool.submit(run_system, tree) if has_system else None
    failures = [failure for found in pool.map(lambda name: run_unit(tree, name), names)
                for failure in found]
    return failures + (system.result() if system else [])


def run_mutant(cc, mutant, work, snapshot, tests, original, pool):
    if mutant["pending"]:
        return Verdict("PENDING", [], "not received yet")
    tree = work / mutant["id"]
    make_tree(tree, snapshot, tests)
    before = (tree / mutant["file"]).read_bytes()
    applied = run(["git", "apply", "-"], tree, text=mutant["patch"])
    if applied.status != 0 or (tree / mutant["file"]).read_bytes() == before:
        return Verdict("INVALID", [], "patch does not apply: " + one_line(applied.output))
    errors = build(cc, tree, pool, mutant["file"], original)
    if errors:
        found = re.search(r"error: .*|undefined reference.*", errors)
        return Verdict("INVALID", [], "does not compile: "
                       + one_line(found.group(0) if found else errors))
    failures = test(tree, pool)
    if failures and mutant["equivalent_because"]:
        return Verdict("INVALID", failures, "listed as equivalent, but a test detects it")
    if failures:
        return Verdict("KILLED", failures, "")
    if mutant["equivalent_because"]:
        return Verdict("EQUIVALENT", [], mutant["equivalent_because"])
    return Verdict("SURVIVED", [], "no test detects it: add a test or justify equivalence")


def run_suite(cc, name, commit, mutants, work, snapshot, pool):
    """Checks the original program, then runs one test suite on all mutants."""
    folder = work / name
    folder.mkdir()
    tests = folder / "suite"
    take_tests(tests, commit)
    original = folder / "original"
    make_tree(original, snapshot, tests)
    errors = build(cc, original, pool)
    if errors:
        raise Problem("the original program does not compile (%s suite):\n%s" % (name, errors))
    failures = test(original, pool)
    if failures:
        raise Problem("the original program fails the %s suite, so no mutant was run:\n%s"
                      % (name, "\n".join("%s: %s" % failure for failure in failures)))
    print("original program: passes all tests of the %s suite" % name, flush=True)
    with ThreadPoolExecutor(4) as mutant_pool:
        verdicts = list(mutant_pool.map(
            lambda row: run_mutant(cc, row, folder, snapshot, tests, original, pool),
            mutants))
    description = "`tests/` of commit `%s`" % commit if commit else "present `tests/`"
    return Suite(name, description, verdicts)


# ---------- Report ----------

def count_results(verdicts):
    """Returns the summary rows for one suite."""
    count = {name: sum(verdict.name == name for verdict in verdicts)
             for name in ("KILLED", "SURVIVED", "EQUIVALENT", "INVALID", "PENDING")}
    valid = len(verdicts) - count["INVALID"] - count["PENDING"]
    base = valid - count["EQUIVALENT"]
    score = "undefined (M equals E)" if base == 0 else "100 x %d / (%d - %d) = %.1f%%" % (
        count["KILLED"], valid, count["EQUIVALENT"], 100 * count["KILLED"] / base)
    return [("Valid mutants (M)", valid), ("Equivalent (E)", count["EQUIVALENT"]),
            ("Killed (K)", count["KILLED"]), ("Survived", count["SURVIVED"]),
            ("Invalid", count["INVALID"]), ("Pending", count["PENDING"]),
            ("Mutation score", score)]


def missing_for_team_score(mutants, verdicts):
    valid = [row for row, verdict in zip(mutants, verdicts)
             if verdict.name not in ("INVALID", "PENDING")]
    authors = {}
    for row in valid:
        authors.setdefault(row["author"], set()).add(row["type"])
    missing = []
    if len(valid) < REQUIRED_MUTANTS:
        missing.append("%d of %d mutants" % (len(valid), REQUIRED_MUTANTS))
    if len(authors) < REQUIRED_AUTHORS:
        missing.append("%d of %d authors" % (len(authors), REQUIRED_AUTHORS))
    for author, types in authors.items():
        absent = [name for name in TYPES if name not in types]
        if absent:
            missing.append("%s has no %s mutant" % (author, "/".join(absent)))
    return missing


def git(*arguments):
    result = run(["git"] + list(arguments), ROOT)
    if result.status != 0:
        raise Problem("git failed: " + result.output)
    return result.output.strip()


def cell(text):
    return str(text).replace("|", "\\|")


def shown_failure(failures):
    """Prefers a system test, because it shows what the user would see."""
    system = [failure for failure in failures if re.match(r"TC-SM-|test_\w+$", failure.test)]
    lines = [failure for failure in system if " instead of " in failure.detail]
    return (lines or system or failures)[0]


def make_report(cc, mutants, suites, status, command):
    version = run([cc, "--version"], ROOT).output.splitlines()[0].strip()
    changed = git("status", "--porcelain", "--", "src", "include", "tests",
                  "mutants/*.patch")
    lines = ["# Mutation test results", "",
             "Generated by `%s`. Do not edit by hand." % command, "",
             "**Status: %s**" % status, "",
             "## Score", "",
             "| | %s |" % " | ".join("%s suite" % suite.name.capitalize() for suite in suites),
             "|" + "---|" * (len(suites) + 1),
             "| Tests | %s |" % " | ".join(suite.description for suite in suites),
             "| Original program | %s |" % " | ".join("All tests pass" for _ in suites)]
    for rows in zip(*(count_results(suite.verdicts) for suite in suites)):
        lines.append("| %s | %s |" % (rows[0][0], " | ".join(str(row[1]) for row in rows)))
    lines += ["", "## Baseline", "", "| Item | Value |", "|---|---|",
              "| Commit (HEAD) | `%s` |" % git("rev-parse", "HEAD"),
              "| Sources, tests and patches equal to that commit | %s |"
              % ("**No, there are uncommitted changes**" if changed else "Yes"),
              "| Compiler | `%s` |" % version,
              "| Flags | `%s` |" % " ".join(FLAGS), "",
              "## Mutants", "", "| ID | Author | Type | File | Changed statement | Effect |",
              "|---|---|---|---|---|---|"]
    for row in mutants:
        if row["pending"]:
            lines.append("| %s | %s | %s | pending | pending | pending |"
                         % (row["id"], cell(row["author"]), row["type"]))
        else:
            lines.append("| [%s](%s.patch) | %s | %s | `%s` | %s | %s |" % (
                row["id"], row["id"], cell(row["author"]), row["type"], row["file"],
                cell(changed_statement(row["patch"])), cell(row["change"])))
    for suite in suites:
        lines += ["", "## Results of the %s suite" % suite.name, "",
                  "| ID | Result | Failing checks | Killing test | Observable difference |",
                  "|---|---|---|---|---|"]
        for row, verdict in zip(mutants, suite.verdicts):
            test_id, detail = shown_failure(verdict.failures) if verdict.failures else ("-", "")
            lines.append("| %s | %s | %d | %s | %s |" % (
                row["id"], verdict.name, len(verdict.failures), test_id,
                cell(". ".join(filter(None, [verdict.note, detail])))))
        lines += ["", "All tests that failed (C checks without a test ID appear as file:line):", ""]
        for row, verdict in zip(mutants, suite.verdicts):
            if verdict.name != "PENDING":
                names = ", ".join(dict.fromkeys(failure.test for failure in verdict.failures))
                lines.append("- **%s:** %s" % (row["id"], names or "none"))
    return "\n".join(lines) + "\n"


def main():
    parser = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    parser.add_argument("--cc", default="gcc", help="C compiler (default: gcc)")
    parser.add_argument("--initial-tests", metavar="COMMIT",
                        help="also run the tests/ folder of this commit as the initial suite")
    parser.add_argument("--report", metavar="FILE",
                        help="also write a Markdown report to this file, relative to the "
                             "repository root")
    options = parser.parse_args()
    if shutil.which(options.cc) is None:
        raise Problem("compiler %s not found" % options.cc)
    if os.name == "nt":      # crashing mutants must not open a dialog
        import ctypes
        ctypes.windll.kernel32.SetErrorMode(0x8003)

    mutants = read_mutants()
    runs = [("present", None)]
    if options.initial_tests:
        commit = git("rev-parse", "--verify", options.initial_tests + "^{commit}")
        runs = [("initial", commit), ("improved", None)]
    with tempfile.TemporaryDirectory(prefix="bank-mutants-") as directory, \
            ThreadPoolExecutor(32) as pool:
        work = Path(directory).resolve()
        snapshot = work / "snapshot"
        take_snapshot(snapshot)
        suites = [run_suite(options.cc, name, commit, mutants, work, snapshot, pool)
                  for name, commit in runs]

    for suite in suites:
        print("\n%s suite" % suite.name)
        for row, verdict in zip(mutants, suite.verdicts):
            text = verdict.note
            if verdict.failures:
                text = " | ".join(filter(None, [text, "%d failing, for example %s: %s" % (
                    (len(verdict.failures),) + shown_failure(verdict.failures))]))
            print("  %-7s %-10s %s" % (row["id"], verdict.name, text))
        for name, value in count_results(suite.verdicts):
            print("  %s: %s" % (name, value))
    missing = missing_for_team_score(mutants, suites[-1].verdicts)
    status = "PARTIAL, not the team score: " + "; ".join(missing) if missing \
        else "complete set of mutants"
    print("\nstatus: " + status)
    if options.report:
        command = "python scripts/run_mutants.py"
        if options.initial_tests:
            command += " --initial-tests " + options.initial_tests
        (ROOT / options.report).write_text(
            make_report(options.cc, mutants, suites, status,
                        command + " --report " + options.report),
            encoding="utf-8", newline="\n")
        print("report: " + options.report)
    invalid = any(verdict.name == "INVALID" for suite in suites for verdict in suite.verdicts)
    return 1 if invalid else 0


if __name__ == "__main__":
    try:
        sys.exit(main())
    except Problem as problem:
        sys.exit("run_mutants: %s" % problem)
