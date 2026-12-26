"""Condition and data flow coverage of src/transactions.c.

Run from any directory:  python scripts/coverage_transactions.py [--cc gcc]

1. Builds the unmodified module with gcov and runs its four unit test suites.
2. Copies the module to build/, adds probes to the copy, and runs the same
   suites again. A probe event belongs to the test ID printed right after it.
3. Writes docs/transactions-coverage-results.md.

Exit status: 0 when every test passes and every obligation is met, else 1.
The production source is only read. Temporary files stay in
build/coverage-transactions/, which Git ignores.
"""
import argparse
import os
import re
import shutil
import subprocess
import sys
from collections import OrderedDict
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
SOURCE = "src/transactions.c"
SUPPORT = ["src/account.c", "src/file_io.c", "src/session.c", "src/validation.c"]
SUITES = ["test_transaction_core", "test_withdrawal", "test_transfer", "test_paybill"]
BUILD = "build/coverage-transactions"
REPORT = "docs/transactions-coverage-results.md"
FLAGS = ["-std=c11", "-Wall", "-Wextra", "-Wpedantic", "-Werror", "-O0", "-Iinclude"]
SHOWN_IDS = 4

# id, function, exact source text, atomic conditions in evaluation order
DECISIONS = [
    ("CD-1", "is_balance_in_range",
     "balance >= BALANCE_MIN_KURUS && balance <= BALANCE_MAX_KURUS",
     ["balance >= BALANCE_MIN_KURUS", "balance <= BALANCE_MAX_KURUS"]),
    ("CD-2", "commit_transaction",
     "target != NULL && target->transaction_count == INT_MAX",
     ["target != NULL", "target->transaction_count == INT_MAX"]),
    ("CD-3", "check_initiator_format",
     "session_is_admin(&state->session) && !is_valid_owner_name(owner)",
     ["session_is_admin(&state->session)", "!is_valid_owner_name(owner)"]),
    ("CD-4", "check_transfer_accounts",
     "source == NULL || target == NULL",
     ["source == NULL", "target == NULL"]),
    ("CD-5", "is_known_company",
     "company == COMPANY_EC || company == COMPANY_CQ\n        || company == COMPANY_FI",
     ["company == COMPANY_EC", "company == COMPANY_CQ", "company == COMPANY_FI"]),
]

DATA_FLOW_FUNCTION = "transaction_transfer"
ERROR_DEFINITIONS = 7
# The statements of the function that compute with amount, in order.
AMOUNT_C_USES = [
    "amount = cap_amount(amount);",
    "error = session_check_transfer_limit(&state->session, amount);",
    "error = calculate_new_balance(source->balance, -amount,",
    "error = calculate_new_balance(target->balance, amount, 0,",
    "record.amount = amount;",
    "session_add_transfer(&state->session, amount);",
]

PROBES = r"""
#include <stdbool.h>
#include <stdio.h>
static char cov_values[8] = "---";
static int cov_def[2];
static inline bool cov_cond(int index, bool value)
{
    cov_values[index] = value ? 'T' : 'F';
    return value;
}
static inline bool cov_decision(int id, int count, bool value)
{
    printf("@C %d %.*s %c\n", id, count, cov_values, value ? 'T' : 'F');
    cov_values[0] = cov_values[1] = cov_values[2] = '-';
    return value;
}
static inline void cov_define(int variable, int line)
{
    cov_def[variable] = line;
}
static inline void cov_use(int variable, int line, const char *kind)
{
    printf("@D %d %d %d %s\n", variable, cov_def[variable], line, kind);
}
static inline bool cov_predicate(int variable, int line, bool value)
{
    cov_use(variable, line, value ? "P-true" : "P-false");
    return value;
}
"""

commands = []
environment = dict(os.environ)


def stop(message):
    sys.exit("coverage_transactions: " + message)


def run(arguments, cwd=ROOT, record=True):
    if record:
        commands.append(" ".join(arguments))
    program = arguments
    if arguments[0].startswith("build/"):
        program = [str(ROOT / arguments[0])] + arguments[1:]
    return subprocess.run(program, cwd=cwd, env=environment, text=True,
                          encoding="utf-8", capture_output=True, timeout=60)


def must_run(arguments, record=True):
    result = run(arguments, record=record)
    if result.returncode != 0:
        stop("failed: %s\n%s%s" % (" ".join(arguments), result.stdout, result.stderr))
    return result.stdout


def replace_once(text, old, new):
    if text.count(old) != 1:
        stop("expected exactly one %r in %s; update this script" % (old, SOURCE))
    return text.replace(old, new)


def line_of(text, offset):
    return text.count("\n", 0, offset) + 1


def function_span(text, name):
    match = re.search(r"^(?:static )?\w+ \*?%s\([^;{]*\)\n\{\n.*?^\}" % name,
                      text, re.M | re.S)
    if match is None:
        stop("function %s not found; update this script" % name)
    return match.span()


def instrument_data_flow(source):
    """Adds probes without adding lines. Returns the text and the obligations."""
    start, end = function_span(source, DATA_FLOW_FUNCTION)
    body = source[start:end]
    edits = []          # (offset in body, removed length, inserted text)
    required = []       # (variable, definition line, use line, kind)

    def line(offset):
        return line_of(source, start + offset)

    block = re.compile(r"error = [^;]*;\n    (if \((error != BANK_OK)\)) \{\n"
                       r"        (return error;)\n")
    blocks = list(block.finditer(body))
    if not (len(blocks) == len(re.findall(r"\berror = ", body)) == ERROR_DEFINITIONS
            and len(re.findall(r"\berror\b", body)) == 3 * ERROR_DEFINITIONS + 1):
        stop("uses of error in %s changed; update this script" % DATA_FLOW_FUNCTION)
    for match in blocks:
        definition, test, leave = line(match.start()), line(match.start(1)), line(match.start(3))
        edits.append((match.start(1), 0, "cov_define(0, %d); " % definition))
        edits.append((match.start(2), len(match.group(2)),
                      "cov_predicate(0, %d, %s)" % (test, match.group(2))))
        edits.append((match.start(3), 0, 'cov_use(0, %d, "C"); ' % leave))
        required += [("error", definition, test, "P-true"),
                     ("error", definition, test, "P-false"),
                     ("error", definition, leave, "C")]

    # amount: parameter, one predicate, and one redefinition
    if len(re.findall(r"\bamount\b(?! = )", body.replace("record.amount", ""))) \
            != 2 + len(AMOUNT_C_USES):
        stop("uses of amount in %s changed; update this script" % DATA_FLOW_FUNCTION)
    parameter = body.index("Kurus amount)")
    first = body.index("    error = authorize_account(") + 4
    edits.append((first, 0, "cov_define(1, %d); " % line(parameter)))
    predicate = "amount <= 0"
    replace_once(body, predicate, predicate)
    at = body.index(predicate)
    edits.append((at, len(predicate), "cov_predicate(1, %d, %s)" % (line(at), predicate)))
    required += [("amount", line(parameter), line(at), "P-true"),
                 ("amount", line(parameter), line(at), "P-false")]
    definition = line(parameter)
    for statement in AMOUNT_C_USES:
        replace_once(body, statement, statement)
        at = body.index(statement)
        required.append(("amount", definition, line(at), "C"))
        edits.append((at, 0, 'cov_use(1, %d, "C"); ' % line(at)))
        if statement.startswith("amount = "):
            definition = line(at)
            edits.append((at + len(statement), 0, " cov_define(1, %d);" % definition))

    for offset, removed, text in sorted(edits, reverse=True):
        body = body[:offset] + text + body[offset + removed:]
    return source[:start] + body + source[end:], required


def instrument_conditions(text):
    for number, (_, _, expression, atoms) in enumerate(DECISIONS):
        probed = expression
        for index, atom in enumerate(atoms):
            probed = replace_once(probed, atom, "cov_cond(%d, %s)" % (index, atom))
        text = replace_once(text, expression, "cov_decision(%d, %d, %s)"
                            % (number, len(atoms), probed))
    return text


def compile_object(cc, source, name, extra=()):
    target = "%s/%s.o" % (BUILD, name)
    must_run([cc] + FLAGS + list(extra) + ["-c", source, "-o", target])
    return target


def run_suites(cc, module, kind, extra=()):
    """Returns the console output of each suite linked with the given object."""
    outputs = OrderedDict()
    support = ["%s/%s.o" % (BUILD, Path(path).stem) for path in SUPPORT]
    for suite in SUITES:
        program = "%s/%s-%s.exe" % (BUILD, kind, suite)
        must_run([cc] + FLAGS + list(extra)
                 + ["tests/unit/%s.c" % suite, module] + support + ["-o", program])
        result = run([program])
        if result.returncode not in (0, 1):
            stop("%s ended with status %d" % (program, result.returncode))
        outputs[suite] = result.stdout
        (ROOT / BUILD / ("%s-%s.log" % (kind, suite))).write_text(
            result.stdout, encoding="utf-8", newline="\n")
    return outputs


def verdicts(output):
    return re.findall(r"^(PASS|FAIL) (TC-[A-Z]+-\d+) (.*)$", output, re.M)


def collect(outputs):
    conditions = OrderedDict()   # (decision, values, outcome) -> test IDs
    pairs = OrderedDict()        # (variable, definition, use, kind) -> test IDs
    for output in outputs.values():
        events = []
        for text in output.splitlines():
            match = re.match(r"(?:PASS|FAIL) (TC-\S+) ", text)
            if text.startswith("@"):
                events.append(text.split())
            elif match:
                for event in events:
                    if event[0] == "@C":
                        store, key = conditions, (int(event[1]), event[2], event[3])
                    else:
                        store = pairs
                        key = (("error", "amount")[int(event[1])],
                               int(event[2]), int(event[3]), event[4])
                    ids = store.setdefault(key, [])
                    if match.group(1) not in ids:
                        ids.append(match.group(1))
                events = []
    return conditions, pairs


def show_ids(ids):
    text = ", ".join(ids[:SHOWN_IDS])
    if len(ids) > SHOWN_IDS:
        text += " (+%d)" % (len(ids) - SHOWN_IDS)
    return text or "**none**"


def yes(flag):
    return "Met" if flag else "**NOT MET**"


def condition_section(source, conditions):
    lines, met, total = [], 0, 0
    for number, (name, function, expression, atoms) in enumerate(DECISIONS):
        start = source.index(expression)
        lines += ["### %s `%s`, line %d" % (name, function, line_of(source, start)), "",
                  "`%s`" % " ".join(expression.split()), ""]
        letters = "ABC"[:len(atoms)]
        lines += ["- %s: `%s`" % pair for pair in zip(letters, atoms)] + [""]
        lines += ["| %s | Decision | Tests |" % " | ".join(letters),
                  "|" + "---|" * (len(atoms) + 2)]
        rows = sorted((key, ids) for key, ids in conditions.items() if key[0] == number)
        for (_, values, outcome), ids in rows:
            cells = [value if value != "-" else "skipped" for value in values]
            lines.append("| %s | %s | %s |" % (" | ".join(cells), outcome, show_ids(ids)))
        lines += ["", "| Condition | True | False | Skipped by short circuit | Result |",
                  "|---|---|---|---|---|"]
        for index, letter in enumerate(letters):
            found = {}
            for (_, values, _), ids in rows:
                found.setdefault(values[index], []).extend(ids)
            covered = [bool(found.get(value)) for value in "TF"]
            met += sum(covered)
            total += 2
            skipped = show_ids(found["-"]) if "-" in found else "never"
            lines.append("| %s | %s | %s | %s | %s |" % (
                letter, show_ids(found.get("T", [])), show_ids(found.get("F", [])),
                skipped, yes(all(covered))))
        lines.append("")
    return lines, met, total


def criteria_section(required, pairs):
    """Evaluates the five criteria of specification section 6.2."""
    definitions = OrderedDict()
    for pair in required:
        definitions.setdefault(pair[:2], []).append(pair)
    names = ["All-Defs", "All-Uses", "All C-Uses / Some P-Uses",
             "All P-Uses / Some C-Uses", "All P-Uses"]
    counts = [0] * 5
    lines = ["| Definition | %s |" % " | ".join(names), "|" + "---|" * 6]
    for (variable, line), uses in definitions.items():
        c_uses = [use in pairs for use in uses if use[3] == "C"]
        p_uses = [use in pairs for use in uses if use[3] != "C"]
        results = [any(c_uses + p_uses), all(c_uses + p_uses),
                   all(c_uses) if c_uses else any(p_uses),
                   all(p_uses) if p_uses else any(c_uses),
                   all(p_uses)]
        cells = [yes(result) for result in results]
        if not p_uses:
            cells[4] = "Met (no P-Use)"
        counts = [count + result for count, result in zip(counts, results)]
        lines.append("| `%s` at line %d | %s |" % (variable, line, " | ".join(cells)))
    lines.append("| **Definitions satisfied** | %s |" % " | ".join(
        "%d/%d" % (count, len(definitions)) for count in counts))
    return lines


def gcov_counts(text):
    rows = [row.split(":", 2) for row in text.splitlines() if row.count(":") >= 2]
    code = [(row[0].strip(), row[1].strip()) for row in rows if row[1].strip().isdigit()]
    code = [row for row in code if row[1] != "0" and row[0] != "-"]
    missed = [row[1] for row in code if row[0].startswith(("#", "="))]
    branches = re.findall(r"^branch +\d+ (taken (\d+)|never executed)", text, re.M)
    taken = sum(1 for branch in branches if branch[1] not in ("", "0"))
    return len(code), missed, len(branches), taken


def main():
    parser = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    parser.add_argument("--cc", default="gcc", help="C compiler (default: gcc)")
    options = parser.parse_args()
    cc = options.cc
    compiler = shutil.which(cc)
    if compiler is None:
        stop("compiler %s not found" % cc)
    environment["PATH"] = str(Path(compiler).parent) + os.pathsep + environment["PATH"]
    environment["LC_ALL"] = "C"
    gcov = re.sub(r"gcc(?=[^/\\]*$)", "gcov", cc)

    build = ROOT / BUILD
    shutil.rmtree(build, ignore_errors=True)
    build.mkdir(parents=True)
    source = (ROOT / SOURCE).read_text(encoding="utf-8")

    # 1. unmodified module with gcov
    for path in SUPPORT:
        compile_object(cc, path, Path(path).stem)
    module = compile_object(cc, SOURCE, "transactions", ["--coverage"])
    baseline = run_suites(cc, module, "gcov", ["--coverage"])
    listing = must_run([gcov, "-b", "-c", "-t", "%s/transactions.gcda" % BUILD])
    (build / "transactions.c.gcov").write_text(listing, encoding="utf-8", newline="\n")
    code_lines, missed, branches, taken = gcov_counts(listing)
    if code_lines == 0 or branches == 0:
        stop("could not read the gcov listing")

    # 2. probed copy
    probed, required = instrument_data_flow(source)
    probed = instrument_conditions(probed)
    (build / "transactions_probed.c").write_text(
        '#include "probes.h"\n#line 1 "%s"\n%s' % (SOURCE, probed),
        encoding="utf-8", newline="\n")
    (build / "probes.h").write_text(PROBES, encoding="utf-8", newline="\n")
    module = compile_object(cc, "%s/transactions_probed.c" % BUILD, "transactions_probed")
    outputs = run_suites(cc, module, "probed")
    conditions, pairs = collect(outputs)
    same = all(verdicts(baseline[suite]) == verdicts(outputs[suite]) for suite in SUITES)

    # 3. report
    results = OrderedDict((suite, verdicts(baseline[suite])) for suite in SUITES)
    failed = sum(row[0] == "FAIL" for rows in results.values() for row in rows)
    executed = sum(len(rows) for rows in results.values())
    condition_lines, met, total = condition_section(source, conditions)
    pairs_met = sum(pair in pairs for pair in required)
    unexpected = [pair for pair in pairs if pair not in required]
    if unexpected:
        stop("unplanned definition-use pairs: %r" % unexpected)

    def git(*arguments):
        return must_run(["git"] + list(arguments), record=False).strip()

    measured = [SOURCE] + SUPPORT + ["tests/unit/%s.c" % suite for suite in SUITES]
    changed = git("status", "--porcelain", "--", "src", "include", "tests/unit")
    version = must_run([cc, "--version"], record=False).splitlines()[0].strip()
    ok = (failed == 0 and executed > 0 and same and met == total
          and pairs_met == len(required))

    out = ["# Transaction module coverage results", "",
           "Generated by `python scripts/coverage_transactions.py`. Do not edit by hand.",
           "The analysis is explained in "
           "[transactions-white-box.md](transactions-white-box.md).", "",
           "## Summary", "", "| Item | Result |", "|---|---|",
           "| Verdict | %s |" % ("PASS" if ok else "**FAIL**"),
           "| Tests executed / passed / failed | %d / %d / %d |"
           % (executed, executed - failed, failed),
           "| Same verdicts with and without probes | %s |" % ("Yes" if same else "**No**"),
           "| Condition outcomes covered | %d/%d |" % (met, total),
           "| Definition-use pairs covered | %d/%d |" % (pairs_met, len(required)),
           "| gcov executable lines run | %d/%d |" % (code_lines - len(missed), code_lines),
           "| gcov branch outcomes taken | %d/%d |" % (taken, branches), "",
           "## Environment", "", "| Item | Value |", "|---|---|",
           "| Source commit (HEAD) | `%s` |" % git("rev-parse", "HEAD"),
           "| `src`, `include`, `tests/unit` equal to that commit | %s |"
           % ("Yes" if not changed else "**No, there are uncommitted changes**"),
           "| Compiler | `%s` |" % version, "",
           "Git blob hashes of the measured files (`git hash-object <file>`):", "",
           "| File | Blob |", "|---|---|"]
    out += ["| `%s` | `%s` |" % (path, git("hash-object", path)) for path in measured]
    out += ["", "## Condition coverage", ""] + condition_lines
    out += ["## Data flow coverage of `%s`" % DATA_FLOW_FUNCTION, "",
            "Each row was observed at run time: the definition shown was the latest one",
            "when the use ran, so the path between them is definition-clear.", "",
            "| Variable | Definition line | Use line | Use | Tests |", "|---|---|---|---|---|"]
    out += ["| `%s` | %d | %d | %s | %s |" % (pair[0], pair[1], pair[2],
            pair[3].replace("P-", "P-Use, ").replace("C", "C-Use"),
            show_ids(pairs.get(pair, []))) for pair in required]
    out += ["", "### Criteria", ""] + criteria_section(required, pairs)
    out += ["", "## Executed tests", ""]
    for suite, rows in results.items():
        out += ["### `tests/unit/%s.c`" % suite, "", "| Test ID | Result | Objective |",
                "|---|---|---|"]
        out += ["| %s | %s | %s |" % (test, verdict, name.replace("|", "\\|"))
                for verdict, test, name in rows] + [""]
    out += ["## Commands", "", "Run by the script from the repository root, in this order.",
            "", "```text"] + commands + ["```", ""]
    (ROOT / REPORT).write_text("\n".join(out), encoding="utf-8", newline="\n")

    print("compiler: %s" % version)
    print("tests: %d executed, %d failed" % (executed, failed))
    print("condition outcomes: %d/%d" % (met, total))
    print("definition-use pairs: %d/%d" % (pairs_met, len(required)))
    print("gcov lines: %d/%d, branches: %d/%d"
          % (code_lines - len(missed), code_lines, taken, branches))
    print("report: %s" % REPORT)
    print("RESULT: %s" % ("PASS" if ok else "FAIL"))
    return 0 if ok else 1


if __name__ == "__main__":
    sys.exit(main())
