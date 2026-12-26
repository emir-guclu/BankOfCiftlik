# Mutation testing

[`scripts/run_mutants.py`](../scripts/run_mutants.py) runs the same unit and system
tests against every mutant in [`mutants.csv`](mutants.csv) and calculates the
score. The latest output is in [`results.md`](results.md).

## Running

From the repository root, with Python 3.12 or later, Git and gcc:

    python scripts/run_mutants.py --report mutants/results.md

To compare the initial and the improved test suite, name the commit whose
`tests/` folder is the initial suite:

    python scripts/run_mutants.py --initial-tests COMMIT --report mutants/results.md

Both suites run on the same sources and mutants. The initial suite must compile
with the present sources and pass on the original program.

The program is built in a temporary folder. The sources in the repository and the
Git branches are not changed.

## Adding a mutant

1. Start from an up-to-date `main` without local changes in `src/` or `include/`.
2. Make one change in one file of `src/` or `include/`.
3. Save it and restore the original, here for P1-V1 in `src/deposit.c`. Use Git
   Bash, because older PowerShell versions write the patch in another encoding:

       git diff -- src/deposit.c > mutants/P1-V1.patch
       git restore src/deposit.c

4. In `mutants.csv`, fill in your row: your name as `author`, and in `change` the
   effect of the mutation. Put text that contains a comma in double quotes.
5. Run the script. Never commit the mutated source file.

Everyone needs one `value`, one `decision` and one `statement` mutant. A row with
an empty `change` is pending. If the original line changes later, the patch no
longer applies and must be made again.

## Results

| Result | Meaning | Counted in |
|---|---|---|
| KILLED | At least one test fails, crashes or does not finish | M, K |
| SURVIVED | All tests pass and no justification is given | M |
| EQUIVALENT | All tests pass and `equivalent_because` explains why no input can show a difference | M, E |
| INVALID | The patch does not apply, the program does not compile, or a test detects a mutant listed as equivalent | Nothing |
| PENDING | Not received yet | Nothing |

Score = 100 x K / (M - E). It is the team score only when the status is
"complete set of mutants": 9 valid mutants, one of each type from 3 authors.

For a survivor, first add a test that detects it. Fill in `equivalent_because` only
if no such test can exist; the script cannot check the reason, so another team
member should.

[`person-3.md`](person-3.md) records an earlier run of P3-V1, P3-D1 and P3-S1 on
commit 7ff8e91. The test counts there are lower because tests were added later.
