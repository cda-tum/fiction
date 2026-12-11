# Contributing

Thank you for your interest in contributing to _fiction_! This document outlines
the development guidelines and how to contribute.

We use GitHub to [host code](https://github.com/cda-tum/fiction), to
[track issues and feature requests][issues], as well as accept
[pull requests](https://github.com/cda-tum/fiction/pulls). See
<https://docs.github.com/en/get-started/quickstart> for a general introduction
to working with GitHub and contributing to projects.

(types-of-contributions)=

## Types of Contributions

Pick the path that fits your time and interests:

- 🐛 Report bugs:

  Use the _🐛 Bug Report_ template at
  <https://github.com/cda-tum/fiction/issues>. Include steps to
  reproduce, expected vs. actual behavior, environment, and a minimal example.

- 🛠️ Fix bugs:

  Browse [issues][issues], especially those labeled "bug", "help wanted", or
  "good first issue". Open a draft PR early to get feedback.

- 💡 Propose features:

  Use the _✨ Feature request_ template at
  <https://github.com/cda-tum/fiction/issues>. Describe the
  motivation, alternatives considered, and (optionally) a small API sketch.

- ✨ Implement features:

  Pick items labeled "enhancement". Coordinate in the issue first
  if the change is substantial; start with a draft PR.

- 📝 Improve documentation:

  Add or refine docstrings, tutorials, and examples; fix typos; clarify
  explanations. Small documentation-only PRs are very welcome.

- ⚡️ Performance and reliability:

  Profile hot paths, add benchmarks, reduce allocations, deflake tests, and
  improve error messages.

- 📦 Packaging and tooling:

  Improve build configuration, type hints/stubs, CI workflows, and platform
  wheels. Incremental tooling fixes have a big impact.

- 🙌 Community support:

  Triage issues, reproduce reports, and answer questions in Discussions:
  <https://github.com/cda-tum/fiction/discussions>.

(first-contributions)=

## Get Started 🎉

Ready to contribute? We value contributions from people with all levels of
experience. In particular, if this is your first PR, not everything has to be
perfect. We will guide you through the process.

Set up a checkout using {doc}`getting_started`. Use `uv tool install --upgrade prek` to install or upgrade [prek](https://prek.j178.dev/) to 0.6.0 or later. Run `prek install` to run formatting and lint checks when you commit. See {doc}`tooling` for individual tools and their configuration.

(core-guidelines)=

## Core Guidelines

- Commit early and push often.
- Focus on a single feature or bug at a time and only touch relevant files.
  Split multiple features into separate contributions.
- Cover new features and fixes with behavior tests. Extend existing coverage
  where possible; follow the
  [testing priorities](#writing-catch2-tests).
- Document new features. Describe user-facing changes and required migrations in
  the PR description. Follow the [release documentation guidelines](#release-documentation).
- Document your code thoroughly and ensure it is readable.
- Keep your code clean by removing debug statements, leftover comments, and
  unrelated code.
- Check your code for style and linting errors before committing.
- Follow the project's coding standards and conventions.
- Be open to feedback and willing to make necessary changes based on code
  reviews.

Include directly related fixes and cleanups in separate commits when the same checks cover them. Report unrelated findings and discuss redesigns first. Keep dependency updates in separate pull requests. For a bug fix, add a test that fails on the original code.

Enable EditorConfig support in your editor to apply the repository's indentation, line endings, and final-newline settings. The formatter hooks check the full style.

Run the affected tests and `prek run -a`. See {ref}`selecting-python-tests` for Python changes and run the {ref}`C++ lint session <cpp-static-analysis>` for C++ changes. Start each commit subject and PR title with one plain [gitmoji](https://gitmoji.dev), such as 🐛 for a bug fix or 📝 for documentation.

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

- Create PRs early. Work-in-progress PRs are welcome; mark them as drafts on
  GitHub.
- Use a clear title, reference related issues by number, and describe the
  changes. Follow the PR template; only omit the issue reference if not
  applicable.
- After all applicable CI checks pass, request a review from a maintainer. If
  unsure, ask in the PR comments. If you are a first-time contributor, mention a
  maintainer in a comment to request a review.
- If your PR gets a "Changes requested" review, address the feedback and push
  updates to the same branch. Do not close and reopen a new PR. Respond to
  comments to signal that you have addressed the feedback. Do not resolve review
  comments yourself; the reviewer will do so once satisfied.
- If the reviewer suggested changes with explicit code suggestions as part of
  the comments, apply these directly using the GitHub UI. This attributes the
  changes to the reviewer and automatically resolves the respective comments
  (this is an exception to the rule above). If there are multiple suggestions
  that you want to apply at once, you can batch them into a single commit. Go to
  the "Files changed" tab of the PR, and then click "Add suggestion to batch"
  for each suggestion you want to include. Once you are done selecting
  suggestions, click "Commit suggestions". Only apply suggestions manually if
  using the GitHub UI is not feasible.
- Re-request a review after pushing changes that address feedback.
- Do not squash commits locally; maintainers typically squash on merge. Avoid force-pushing while a review is open.

Use the repository's PR template. Explain what changed and why, including any
dependencies, user-facing limitations, or migration details reviewers need. Omit
validation commands, test counts, and pass/fail summaries; CI reports these
results. Mention tests added or changed only when they help explain behavior or
regression coverage.

In up to three sentences, explain the problem, what changes for users, and any decision the diff cannot explain. Put any AI disclosure after the description.

The `🔍 Change` job uses the changed paths to select CI jobs. For example, edits confined to Markdown under `docs/` skip the C++ test matrix. Check the results with `gh pr checks <PR>` or the GitHub **Checks** tab. If the required `🚦 Check` fails, open its log to find the failed or unexpectedly skipped job, then inspect that job's log.

- If `🐍 Docstrings` reports a stale header, download the `pyfiction-docstrings` artifact from the run for your latest source changes. Use it to replace `bindings/include/pyfiction/pybind11_mkdoc_docstrings.hpp` and commit the header. Never edit it by hand.
- For C++ lint findings, open the `🚨 Clang-Tidy` job summary. On PRs from branches in this repository, the linter also updates a comment on the PR.
- If a Codecov project or patch status reports a coverage drop, inspect the uncovered lines. A failure in a coverage _job_ can also come from building the code, running tests, or uploading the report.

## Release Documentation

### Proposing changes

Describe user impact, limitations, and migration steps in the PR body. Under
**Proposed changelog entries**, write one standalone bullet per noteworthy
change. Start with a gitmoji and an imperative verb.

- 🐛 Preserve three-phase clocking when reading FGL layouts.

Write `Associate with <PR link>` when another PR's entry should cover the change.
Remove the section if no entry is needed. Apply the appropriate project labels
for Release Drafter.

Maintainers update the root {doc}`changelog <CHANGELOG>` and
{doc}`upgrade guide <UPGRADING>` during release preparation or on explicit
request. Keep only published releases in these files between releases.

### Preparing release notes

1. Compare the target commit with the last published tag. Check the Git history,
   merged PR descriptions, and Release Drafter draft against the actual diff.
   Account for backports, reverts, and changes already released on other branches.
   Fold fixes to never-released features into the feature entry. Omit routine
   CI, formatting, tests, and internal maintenance unless they affect users.
2. Add a dated heading linked to the release tag in `CHANGELOG.md`. Group changes
   under Added, Changed, Deprecated, Removed, Fixed, or Security. Use workflow
   headings such as Algorithms, CLI, or Python bindings when they help navigation.
   Keep each bullet short and self-contained. One PR can warrant several entries.
3. Verify that each linked PR implements the stated change and that the release
   contains it. Check the PR author, commit authors, and `Co-authored-by` trailers
   against GitHub profiles. Credit every contributing human, excluding bots and
   AI tools. End each bullet with linked PR numbers and linked contributor handles.
   Define the links at the bottom of the file.
4. For migrations, add a linked version heading in `UPGRADING.md` and link to it
   from the changelog. Explain replacements, changed defaults, and how to check
   the result. Verify examples against both versions. Preview both files on
   GitHub and in Sphinx.
5. Check the draft for missing labels and verify the proposed version before
   publishing. Release Drafter uses `major`, `minor`, and `patch` labels and
   defaults to a patch increment. Review dependency PR labels for their impact
   on _fiction_. A maintainer verifies the release notes, links, and credits
   before accepting an AI-assisted draft.

(selecting-python-tests)=

## Selecting Python Tests

Tests inherit markers from their directories. List them with `uv run pytest --markers`.
Use `uv run pytest -m simulation` to select simulation tests, or
`uvx nox -s tests-3.12 -- -m simulation` to run the selection in an isolated build.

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

The `🚨 Clang-Tidy` job reports static analysis findings. Fix them or suppress the specific check with a `// NOLINT(check-name)` comment that states the reason.

### Working with CodeRabbit

We often use [CodeRabbit](https://www.coderabbit.ai/) for the initial review of
PRs. We use this tool to ease the workload on our maintainers and to counteract
the trend of sloppy AI-assisted contributions.

Once your PR is ready, an initial review by CodeRabbit can be requested via
{code}`@coderabbitai full review`. Just post this command as a PR comment on
GitHub. Any subsequent reviews can be requested via
{code}`@coderabbitai review`.

To get the most out of it and help the project maintain its high ambitions for
code quality, please follow these practices:

- **Review the review**: Do not take CodeRabbit's suggestions as absolute truth.
  LLMs can be overly defensive and conservative, leading to overcomplicated
  code. Treat its comments as suggestions: consider them, but feel free to
  disagree and explain why.
- **Respond to comments**: Do not simply resolve CodeRabbit's comments without
  answering them. It learns from your replies and improves over time. If a
  suggestion does not apply, take a moment to explain why in a reply.
- **Avoid multiple AI review bots**: CodeRabbit performs significantly worse
  when other AI review bots (e.g., GitHub Copilot) are active on the same PR.
  For the best results, do not tag Copilot unless you have already iterated with
  CodeRabbit and want an extra pass.
- **Engage CodeRabbit in discussions**: When team members are discussing code in
  PR comments, CodeRabbit stays silent by default. Tag {code}`@coderabbitai` to
  engage it in the conversation and get its feedback on the specific points
  being discussed. In particular, when you tag another person in a comment,
  ensure to also tag CodeRabbit. Otherwise, you will just get an automatic "It
  seems like the humans are having a chat" response from CodeRabbit anyway,
  which does not add much value.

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

**You are responsible for every line of code you submit**, and a
**human must always be in the loop**. Agents may perform coding and GitHub tasks
within an explicitly authorized scope, but you must review their work and remain
accountable for the result.

Add an `Assisted-by: <Model Name> via <Tool Name>` trailer to any commit whose content an agent authored, and add a line disclosing AI assistance to every public text body an agent wrote or edited: pull request descriptions, issues, discussions, review comments, and replies. One line at the end is enough, and it should name what you actually checked. Titles are exempt.

Note that having your PR reviewed by CodeRabbit does **not** count as an
AI-assisted contribution for the purpose of the disclosure requirement mentioned
above.

Agent instructions live in `AGENTS.md` at the repository root and in the subdirectories they apply to. Claude Code 2.1.277 and later can read `AGENTS.md` directly. Its default depends on whether a `CLAUDE.md` or `CLAUDE.local.md` takes precedence. If your setup requires a local `CLAUDE.md`, place `@AGENTS.md` in it and check `/memory` in a fresh session. See the [Claude Code instruction loading rules](https://code.claude.com/docs/en/memory#agentsmd) for supported versions and settings.

## Writing Catch2 tests

Extend an existing workflow before adding a test. A regression is a reason to
improve an oracle or input, not automatically a new test function or file. Keep
direct unit tests when they protect a distinct contract that workflows cannot
observe clearly or cheaply, such as numerical limits, ownership, error recovery,
or bounded resource use. Do not fabricate impossible internal states merely to
increase coverage. Investigate whether unreachable branches should exist.

Existing tests are sufficient when they already protect the changed behavior. Do
not add tests solely for routine dependency or version bumps, metadata,
formatting, or documentation edits. Run the relevant existing checks instead.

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
(building-the-documentation)=

## Working on the Documentation

The [MyST Markdown](https://myst-parser.readthedocs.io/) sources live in `docs/`.
Install [uv](https://docs.astral.sh/uv/), Doxygen, and the {ref}`C++ build tools <cli-source>`.
On MSVC, install the {ref}`Z3 development package <z3-build-dependency>`.

Run `uvx nox -s docs` for a live preview. The command below builds HTML in
`docs/_build/html`, as Read the Docs does. Add `-- -b linkcheck` to check external links.

```console
uvx nox --non-interactive -s docs
```

Write runnable Python examples as top-level `{code-cell} ipython3` blocks. Include the
setup readers need, show useful output, and assert the result. Follow {doc}`getting_started`
for notebook front matter and {ref}`on_the_fly_design` for language tabs. For repository fixtures,
follow the {ref}`PLANE page <plane>` source. Set `execution_in_temp: false` in the MyST-NB front matter
and use a hidden setup cell to switch to the repository root.

After changing the bindings or a fixture, add `-- -E -D nb_execution_mode=force` to rerun the examples.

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

[issues]: https://github.com/cda-tum/fiction/issues
