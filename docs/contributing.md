# Contributing

(types-of-contributions)=

## Reporting a problem

See {doc}`support` for help with a command or instructions for reporting a bug. For a new feature or redesign, start with the [feature request form](https://github.com/cda-tum/fiction/issues/new?template=feature-request.yml).

(first-contributions)=
(core-guidelines)=

## Preparing a change

If this is your first contribution, you can open a draft PR with a partial fix and a question about the next step.

1. Set up a checkout using {doc}`getting_started`. Install [prek](https://prek.j178.dev/) and run `prek install` to run formatting and lint checks when you commit. See {doc}`tooling` for individual tools and their configuration.
2. Keep the PR focused on one feature or fix. Put directly related cleanups in separate commits and dependency updates in their own PRs.
3. For a bug fix, add a test that fails on the original code. For a new feature, test the public behavior and document how to use it. If you edit the documentation, {ref}`build the HTML preview <building-documentation>` and check the page you changed.
4. Run the affected tests and `prek run -a`. See {ref}`selecting-python-tests` for Python changes and run the {ref}`C++ lint session <cpp-static-analysis>` for C++ changes. Start each commit subject and PR title with one plain [gitmoji](https://gitmoji.dev), such as 🐛 for a bug fix or 📝 for documentation.

## C++ file headers

Start each C++ source and header with the copyright block managed by the `license-tools` hook at offset zero. Place the Doxygen file block directly after it. The generated `pybind11_mkdoc_docstrings.hpp` gets its header from the generator.

```cpp
/**
 * @file
 * @brief SMT-based exact placement and routing of FCN gate-level layouts.
 * @author Marcel Walter (marcelwa)
 * @author Jan Drewniok (Drewniok)
 */
```

Use one line for `@brief` that describes what the file provides. List human contributors oldest first. Use `Full Name (handle)` without an `@` before the handle, or the name alone if the contributor has no handle. Human contributors append their own name when they edit a file. Preserve the existing attribution and use `git log --follow -- <file>` to trace history across renames. Automated edits do not add file authors.

(cpp-static-analysis)=

## C++ Static Analysis

The C++ lint session requires [uv](https://docs.astral.sh/uv/) and a C++ compiler. It installs
CMake, Ninja, Clang-Tidy, and the Python build dependencies in an isolated environment, then
generates the same compilation database and runs the same Clang-Tidy configuration as CI.

```console
$ uvx nox -s cpp_lint
$ uvx nox -s cpp_lint -- --diff-base origin/main
$ uvx nox -s cpp_lint -- --all
```

The first command checks staged C++ files when the index contains changes; otherwise, it checks
the last commit. The second checks files changed from the given Git revision. The third checks
every eligible C++ file.

## Pull Request Workflow

Follow the PR template. In up to three sentences, explain the problem, what changes for users, and any decision the diff cannot explain. Link the issue and include a reproduction or measurements when relevant. Put any AI disclosure after the description.

The `🔍 Change` job uses the changed paths to select CI jobs. For example, edits confined to Markdown under `docs/` skip the C++ test matrix. Check the results with `gh pr checks <PR>` or the GitHub **Checks** tab. If the required `🚦 Check` fails, open its log to find the failed or unexpectedly skipped job, then inspect that job's log.

- If `🐍 Docstrings` reports a stale header, edit the source documentation if needed. Never edit `bindings/include/pyfiction/pybind11_mkdoc_docstrings.hpp` by hand. Replace it with the generated header from the run's `pyfiction-docstrings` artifact and commit it.
- For C++ lint findings, open the `🚨 Clang-Tidy` job summary. On PRs from branches in this repository, the linter also updates a comment on the PR.
- If a Codecov project or patch status reports a coverage drop, inspect the uncovered lines. A failure in a coverage *job* can also come from building the code, running tests, or uploading the report.

Push fixes to the same branch and check CI again. When a draft is ready, mark it ready for review and request a maintainer review. After a changes-requested review, reply to the findings and re-request review.

(selecting-python-tests)=

## Selecting Python Tests

Tests inherit markers from their directories. Run `pytest -m simulation` to select
SiDB simulation tests, or `uvx nox -s tests-3.12 -- -m simulation` to build the bindings
and run that selection in an isolated environment. Use `pytest --markers` to list
the available groups.

Markers include `layouts`, `networks`, `physical_design`, `synthesis`, `verification`,
`fcn`, `inml`, `sidb`, `simulation`, `io`, and `generators`. Nested tests inherit every
matching ancestor marker: `pytest -m "sidb and io"` selects SiDB I/O tests, including
simulation I/O. New files in those directories need no marker annotations. Running
without `-m` executes the full suite.

## Python Coverage

Run the test suite with coverage on one supported Python version:

```sh
uvx nox -s tests-3.12 -- --cov --cov-config=pyproject.toml --cov-report=term-missing --cov-report=xml
```

Coverage measures the Python source in `mnt.pyfiction`, including Python subprocesses.
The report excludes the embedded test package and typing-only statements. Compiled C++
binding code is not measured by `pytest-cov`.

CI combines reports from the supported Python versions and platforms under Codecov's
`python` flag. The `cpp` flag measures C++ headers. Each flag has its own project and
patch status; Python project coverage is compared with the measured base revision.

(code-review)=

## Code Review

Before calling a PR complete, check unresolved review threads in the GitHub conversation or query [GitHub's GraphQL review threads](https://docs.github.com/en/graphql/reference/pulls#pullrequestreviewthread) and inspect `isResolved`. Verify each finding against the current diff. Reply with the commit hash for a finding already fixed, a brief explanation for one that does not apply, or the fix for a valid finding. Consolidate duplicate findings in one reply and leave thread resolution to the reviewer.

Two automated reviewers comment on every pull request, and they carry different weight.

- The `🚨 Lint` check posts `clang-tidy` findings. Treat these as **binding**: fix them, or suppress the specific check with a `// NOLINT(check-name)` comment that states the reason.
- [CodeRabbit](https://coderabbit.ai) performs the first substantive review pass, covering design, contracts, tests, and documentation. Treat its findings as **suggestions**.

When working with CodeRabbit:

- **Review the review.** Language models skew conservative and will sometimes push toward overcomplicated code. Verify each finding against the current code, and disagree in writing when it is wrong — that is a normal outcome, not a problem.
- **Re-request a pass** with `@coderabbitai review` after marking a draft ready or after a substantial push. Use `@coderabbitai full review` after a rebase. When you need a CodeRabbit response in a thread, mention `@coderabbitai`.
- **Do not enable a second AI reviewer** on the same pull request. CodeRabbit performs noticeably worse when another review bot is active on the same diff.
- **Apply reviewer code suggestions through GitHub's batch flow** ("Add suggestion to batch" → "Commit suggestions"). Each suggestion's author is recorded as a co-author of the resulting commit, and the person committing the batch is the committer and also a co-author.
- **Avoid force-pushing or squashing locally while a review is open.** It detaches existing comments from their lines. Maintainers squash on merge.

`.coderabbit.yaml` in the repository root configures which paths are reviewed and what CodeRabbit should not comment on. Update it rather than repeating the same correction by hand.

## Publishing to PyPI

The `CD` workflow publishes `mnt.pyfiction` when a GitHub release is published.
The `publish-to-pypi` job downloads the source distribution and wheels from the build jobs
and authenticates through [PyPI trusted publishing](https://docs.pypi.org/trusted-publishers/using-a-publisher/).
The job uses the `pypi` GitHub environment and requires `id-token: write` permission.
A manual workflow run builds the distributions but skips publishing.

The GitHub trusted publisher on the
[project's Publishing page](https://pypi.org/manage/project/mnt.pyfiction/settings/publishing/)
uses these values:

| Field | Value |
| --- | --- |
| Owner | `cda-tum` |
| Repository name | `fiction` |
| Workflow name | `cd.yml` |
| Environment name | `pypi` |

The workflow name is the filename, without `.github/workflows/`.
Configure any required reviewers or release-tag restrictions on the `pypi` GitHub environment.
After the next release, verify that `Deploy to PyPI` succeeds and that the release files
and their attestations appear on PyPI. Then revoke the old deployment token on PyPI and
remove the `PYPI_DEPLOY_TOKEN` GitHub secret if no other workflow uses that token.

## AI-Assisted Contributions

Contributions written with the help of an AI agent are welcome, under two conditions.

- **Disclose it.** Add an `Assisted-by: <Model Name> via <Tool Name>` trailer to any commit whose content an agent authored, and add a line disclosing AI assistance to every public text body an agent wrote or edited: pull request descriptions, issues, discussions, review comments, and replies. One line at the end is enough, and it should name what you actually checked. Titles are exempt, and having your PR reviewed by CodeRabbit does not make it an AI-assisted contribution.
- **Take responsibility for it.** Review and understand the content before you post it. If you cannot explain it, do not submit it. A contribution should be worth more than the effort it costs to review.

Agent instructions live in `AGENTS.md` at the repository root and in the subdirectories they apply to. Claude Code 2.1.277 and later can read `AGENTS.md` directly. Its default depends on whether a `CLAUDE.md` or `CLAUDE.local.md` takes precedence. If your setup requires a local `CLAUDE.md`, place `@AGENTS.md` in it and check `/memory` in a fresh session. See the [Claude Code instruction loading rules](https://code.claude.com/docs/en/memory#agentsmd) for supported versions and settings.

## Writing Catch2 tests

Test observable contracts with the smallest inputs that distinguish correct behavior from a plausible defect.
Keep boundary, invalid-input, ownership, and regression cases even when their setup looks similar.
Repeated checks before and after an operation can protect different state transitions.
Before deleting a test, identify the surviving oracle and explain which inputs and failures it covers.
Equal line coverage or one detected mutation does not establish redundancy; use the contract audit below.

### Choose the test structure

- Use `TEST_CASE` for one concrete behavior and `TEMPLATE_TEST_CASE` when the same contract applies to several
  types. Every type must represent a useful implementation or compatibility path.
- Use `SECTION` for independent operations with common setup. Catch2 re-enters the test case for each section
  path, so local setup is fresh. Put an assertion inside each leaf section: a check after the section does not
  satisfy `--warn NoAssertions`. Keep sequential operations together when their interaction is the contract.
- Use `TEST_CASE_METHOD` or `TEMPLATE_TEST_CASE_METHOD` when several cases need the same nontrivial setup or
  resource lifetime. Prefer an existing blueprint or a local setup expression for simple construction.
  Fixtures own per-test state; avoid shared mutable state and configurable fixture hierarchies.
  Catch2's typed fixture macros expand to C arrays flagged by clang-tidy; use `TEMPLATE_TEST_CASE` with
  a local fixture object for typed setup.
- Use `GENERATE` and table generators for independent input/expected-output rows. Keep related values in one
  row: separate generators create a Cartesian product. Place generators inside the section that needs them.
  Keep loops for state transitions and bounded failure sweeps whose next step depends on the previous result.
- Name cases and sections after behavior. Use `DYNAMIC_SECTION` for readable generated case names, `CAPTURE`
  for input values, and `INFO` for context that an assertion cannot show. Diagnostics must identify a failing
  row without requiring successful-assertion output.

See Catch2's [sections](https://catch2-temp.readthedocs.io/en/latest/test-cases-and-sections.html),
[fixtures](https://catch2-temp.readthedocs.io/en/latest/test-fixtures.html),
[generators](https://catch2-temp.readthedocs.io/en/latest/generators.html), and
[diagnostics](https://catch2-temp.readthedocs.io/en/latest/logging.html).

### Choose the assertion

- Use `REQUIRE` before dereferencing, indexing, or querying an object whose existence is a prerequisite.
  Use `CHECK` for independent observations so one failure does not hide other useful diagnostics.
- Use direct expressions and `CHECK_FALSE`/`REQUIRE_FALSE` for negative predicates. Separate independent
  conditions instead of hiding them inside a parenthesized `&&` expression.
- Use `CHECK_THROWS_AS` or `REQUIRE_THROWS_AS` for an exception-type contract. Check the state after a rejected
  mutation. Match exception text only when callers rely on that text.
- Compare complete collections. `RangeEquals` checks order; `UnorderedRangeEquals` ignores order but preserves
  multiplicity. Converting observations to a set hides duplicate visits; membership-only callbacks can miss
  omissions. For larger comparable collections, sort observations and expectations and use `RangeEquals` to
  avoid quadratic permutation matching. Keep direct equality when it already expresses the contract clearly.
- Use `STATIC_REQUIRE`, `STATIC_REQUIRE_FALSE`, or `static_assert` for compile-time contracts. Runtime cases
  should still exercise observable behavior. Do not weaken an exact result into approximate equality.
- Keep assertions, diagnostics, fixture construction, and generators outside active allocation-failure
  injection. Reset the budget before checking results, including on unexpected exceptions. Preserve the
  existing platform-specific `SKIP` and test the operation's rollback and recovery.

See Catch2's [assertions](https://catch2-temp.readthedocs.io/en/latest/assertions.html) and
[generic range matchers](https://catch2-temp.readthedocs.io/en/latest/matchers.html#generic-range-matchers).

### Examples and verification

The [gate-layout tests](https://github.com/cda-tum/fiction/blob/main/test/layouts/test_gate_layout.cpp)
demonstrate these choices using real contracts:

| Technique | Example |
| --- | --- |
| Typed local setup and independent sections | Object identity; copies isolating geometry, terminals, and connectivity |
| Named table rows and diagnostics | Elementary truth tables; clocked neighbor degrees |
| Complete unordered collections | Iteration over clocking zones; five-input objects and their sinks |
| Ordered collections | Five-input source ports; sorted observations of sparse object iteration |
| Compile-time assertions | Canonical layout aliases; borrowed clocking references; move exception specifications |
| Fatal prerequisites and exception checks | Geometry clone and assignment failures |
| Bounded fault sweeps and platform skips | Failed creation and name assignment |

Run the affected executable with `--order rand --rng-seed 17 --warn NoAssertions`, repeat with other recorded
seeds, and confirm that the intended cases ran. Use CTest for normal integration. Compare runtime and compilation
cost when adding type/value combinations, fixtures, or matchers. More assertions are not a quality target.
See Catch2's [execution guidance](https://catch2-temp.readthedocs.io/en/latest/usage-tips.html).

These examples do not cover every testing domain. Numerical tests need justified absolute, relative, or ULP
tolerances using [floating-point matchers](https://catch2-temp.readthedocs.io/en/latest/comparing-floating-point-numbers.html).
Parser tests need independent valid and malformed inputs; constructing every input with the matching writer
can conceal shared errors. Adopt these techniques through a separate contract audit of the relevant module.

## Contract Audits

Use the [SpecAudit method](https://github.com/cda-tum/fiction/blob/main/.agent/AUDITS.md)
to check whether tests protect intended behavior or constrain incidental choices.
Start with one concrete concern, inspect the contract and consumers, and support
behavioral claims with reproducible experiments. Preserve regression coverage,
numerical accuracy, input validation, and compatibility. Keep optional audit
records in ignored `.ai/audits/`; apply fixes and publish only within the scope
the maintainer authorized. The method includes a SiDB text-printer example request.

```{raw} html
<hr>
```

This document was inspired by and partially adapted from

- <https://matplotlib.org/stable/devel/coding_guide.html>
- <https://opensource.creativecommons.org/contributing-code/pr-guidelines/>
- <https://yeoman.io/contributing/pull-request.html>
- <https://github.com/scikit-build/scikit-build>

(building-documentation)=

## Building the Documentation

Install [uv](https://docs.astral.sh/uv/), Doxygen, and the C++ build prerequisites
listed in {doc}`getting_started`. The documentation session uses Python 3.12 and
builds the checkout's Python bindings. The session installs the Python build dependencies,
including `z3-solver`; CMake discovers Z3 from that environment.

Run these commands from the repository root:

```console
$ uvx nox -s docs
$ uvx nox --non-interactive -s docs
$ uvx nox -s docs -- -b linkcheck
```

The first command serves an HTML preview with live reload. The second writes
`docs/_build/html/index.html` and exits. The third checks external links and
writes its report to `docs/_build/linkcheck`. Additional arguments after `--`
are passed to Sphinx. Read the Docs uses the same non-interactive build.

The docs dependency group requires Python 3.12 or newer. `uv.lock` records the
versions used by local and hosted builds. HTML builds also produce `llms.txt`,
`llms-full.txt`, and a Markdown copy of each page alongside its HTML file.

(citing-publications)=

### Citing Publications

Add publication metadata to `docs/references.bib` and preserve existing citation keys.
Use MyST citation roles such as `` {cite:p}`fiction` `` in documentation pages.
The {doc}`publications` page renders the bibliography and provides a BibTeX download;
keep algorithm and experiment links beside their citations. Run
`prek run bibtex-tidy --all-files` to format entries and fields consistently.

HTML pages include OpenGraph titles, descriptions, canonical URLs, and the project logo.
Write a clear opening paragraph for each page's generated description. Keep the default
image in `docs/_static/mnt_social.png` aligned with the project logo.
