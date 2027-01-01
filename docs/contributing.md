# Contributing

Use [GitHub issues][issues] to report problems or propose changes. Use [pull requests][pulls] to submit fixes,
features, and documentation. See {doc}`support` for help and the
[code of conduct](https://github.com/cda-tum/.github/blob/main/CODE_OF_CONDUCT.md)
for community standards.

(types-of-contributions)=

## Types of contributions

- Report a bug with the [bug report form], a minimal reproducer, and the expected and actual results.
- Propose a feature with the [feature request form]. Describe the use case and discuss substantial changes before starting.
- For a first contribution, look for issues labeled `good first issue` or `help wanted`. Documentation fixes,
  reproducing bugs, and answering questions in [Discussions][discussions] are also welcome.

(first-contributions)=

## Get started

[Fork the repository](https://docs.github.com/en/get-started/quickstart/fork-a-repo) if you lack write access to the project repository.
Clone it, create a branch, and follow the {ref}`development setup <development-setup>`.
See {doc}`tooling` for the tools and their configuration.

(core-guidelines)=

## Core guidelines

- Keep each PR focused. Put directly related cleanups in separate commits and dependency updates in their own PRs.
- Test observable behavior. Add a regression test when existing coverage misses the defect.
- Document user-facing changes and [update the changelog](#release-documentation) in the PR.
- Run the affected tests and `prek run -a`. Start commits and PR titles with one [gitmoji](https://gitmoji.dev).
- Follow the root [AGENTS.md](https://github.com/cda-tum/fiction/blob/main/AGENTS.md) and any instructions for the
  directories you edit.

## C++ file headers

Keep the copyright block managed by `license-tools` at the start of each C++ source and header. Follow it with
a Doxygen block that gives the file's purpose and lists human contributors in order. Use full names and GitHub
handles and keep existing attribution.

```cpp
/**
 * @file
 * @brief SMT-based exact placement and routing of FCN gate-level layouts.
 * @author Full Name (handle)
 */
```

## Running C++ tests

Build with a {ref}`test preset <building-tests>` and run CTest with the same preset. This command runs the Debug tests.

```console
$ ctest --preset debug --output-on-failure
```

Use `-R <pattern>` to run a subset and confirm that the intended tests ran. Use `ci-debug` for tests that
need Z3.

(cpp-static-analysis)=

## C++ static analysis

Run Clang-Tidy on the C++ changes with the same configuration as CI.

```console
$ uvx nox -s cpp_lint
```

The session checks staged C++ changes or the last commit. Pass `-- --diff-base origin/main` to check a branch
or `-- --all` to check every eligible file.

## Writing Catch2 tests

Use the smallest inputs that exercise the contract. Extend an existing workflow when it observes the behavior
clearly. Keep separate cases for boundaries, invalid inputs, and failure recovery when they protect distinct behavior.

### Choose the test structure

Use sections for independent operations that need fresh shared setup. Use generators for independent inputs
that share a contract, and template tests for types that exercise different supported paths.

### Choose the assertion

Use `REQUIRE` for prerequisites, `CHECK` for independent observations, and an exception matcher when the exception
type is part of the contract. Compare complete results when order or membership matters.

### Examples and verification

Use case names and diagnostics that identify the failing input. See the
[gate-layout tests](https://github.com/cda-tum/fiction/blob/main/test/layouts/test_gate_layout.cpp)
and the [Catch2 guide](https://catch2-temp.readthedocs.io/en/latest/tutorial.html) for examples.

(selecting-python-tests)=

## Selecting Python tests

After developer setup, use pytest to run a test file or filter by marker.

```console
$ uv run pytest -m simulation
```

Run `uvx nox -s tests` for the full Python suite. Use `uv run pytest --markers` to list markers.

## Python coverage

Run the Python suite with coverage after developer setup.

```console
$ uv run pytest --cov --cov-config=pyproject.toml --cov-report=term-missing
```

The Python report measures Python source, including subprocesses. The C++ report measures library headers through
the C++ tests. On Codecov, check the `python` or `cpp` flag that reported the drop.

## Pull request workflow

1. Open a draft PR early. Follow the [PR template](https://github.com/cda-tum/fiction/blob/main/.github/pull_request_template.md)
   and reference the issue if there is one. Explain the problem, user-facing change, and any decision the diff cannot
   explain in up to three sentences.
2. Run the required checks and request a maintainer review. If `🚦 Check` fails, open its log to find the failed
   or unexpectedly skipped job.
3. Address feedback on the same branch and request another review. Leave thread resolution to the reviewer.
   Apply GitHub code suggestions in the UI when possible to preserve attribution.

The change detection job compares the pull request merge commit with its first parent and selects jobs using the
`run-*` rules in `.gitattributes`. Both names of a renamed file select jobs. Pushes to `main`, merge groups, and
manual runs enable every job.

CI runs the C++ tests in Release mode and checks the installed package on Linux, macOS, and Windows.
The C++ coverage job keeps assertions enabled. The optimized builds run the exhaustive cases that require
`NDEBUG`. Each platform combines Python coverage from both Nox sessions.
Nox tests source builds on Python 3.11 with minimum dependencies and on Python 3.15 with
current dependencies. The Linux x64 source runner also checks types and regenerates the stubs when
the change requires Python linting. The Linux x64 wheel runner checks the source distribution.
Pull requests test the installed wheels on Python 3.11, 3.15, and free-threaded 3.15
on each platform. Linux x64 also tests Python 3.12 through 3.14. Merge groups, pushes to `main`, manual runs,
and releases test the wheels on every supported interpreter on each platform.

Open the `🚨 Clang-Tidy` job summary for inline diagnostic locations and the Codecov report for uncovered lines.

(code-review)=

## Code review

Check each finding against the current diff. Reply with the fix, the commit that already addressed it, or a brief
reason it does not apply. Combine duplicate findings into one reply.

Fix findings from `🚨 Clang-Tidy` or suppress the specific check with a `// NOLINT(check-name)` comment
that explains the reason.

### Working with CodeRabbit

On a ready PR, comment `@coderabbitai full review` for an initial review or `@coderabbitai review` for another pass.
Evaluate its suggestions before applying them. Use `.coderabbit.yaml` for recurring configuration changes.

## AI-assisted contributions

Contributors are responsible for reviewing and understanding all submitted changes. Agents may work only within the
scope a human has authorized. Use an `Assisted-by: <Model Name> via <Tool Name>` trailer on agent-authored commits.
Disclose AI assistance in every public body an agent writes or edits and state what a human checked. Titles are exempt.
An automated CodeRabbit review does not itself make the PR AI-assisted.

(building-documentation)=
(building-the-documentation)=

## Working on the documentation

The MyST Markdown sources live in `docs/`. Install Doxygen and the {ref}`native dependencies for the development CLI
<development-cli>`.
Use the documentation session to build the Python package, execute examples, and render HTML in `docs/_build/html`.

```console
$ uvx nox --non-interactive -s docs
```

Run `uvx nox -s docs` for a live preview or add `-- -b linkcheck` to the command above to verify links.
Write executable Python examples as top-level
`{code-cell} ipython3` blocks with the setup, output, and assertions readers need. Use the {doc}`Getting Started notebook
<getting_started>` and the {ref}`PLANE fixture setup <plane>` as examples.

For APIs exposed in both languages, update the Doxygen comments in `include/fiction/` and the Python docstrings
in `bindings/` together, whichever you edit first. Check that units, defaults, limits, and failure conditions
agree. Describe any conversions made by the binding in Python terms and regenerate the stubs with
`uvx nox -s stubs`.

Keep installation and environment instructions in project guides such as {doc}`getting_started`. Usage pages
describe inputs, results, and how to use the feature.

(citing-publications)=

### Citing publications

Add publication metadata to `docs/references.bib` and preserve existing citation keys. Cite with MyST roles such
as `` {cite:p}`fiction` ``. Keep algorithm and experiment links beside the citations and run
`prek run bibtex-tidy --all-files` after editing the bibliography.

## Contract audits

Use [SpecAudit](https://github.com/cda-tum/fiction/blob/main/.agent/AUDITS.md) to check which contracts tests protect.
Start with a bounded concern, trace the callers, and reproduce the behavior before recommending a change.

## Release documentation

### Recording changes

Describe user impact, limitations and migration steps in the PR description. Add or update entries for noteworthy
changes under **Unreleased** in the root {doc}`changelog <CHANGELOG>` as part of the PR. Group entries by change
category and component. Start each standalone bullet with a gitmoji and an imperative verb. Use one or two
sentences per entry. Aim for 90 characters and keep the text within 350 characters, excluding source and author links.

For example, with the link definitions at the end of the changelog:

```markdown
- 🐛 Warn when GCC cannot enable MemorySanitizer. ([#1682]) ([**@marcelwa**])

[#1682]: https://github.com/cda-tum/fiction/pull/1682
[**@marcelwa**]: https://github.com/marcelwa
```

Add PR links once their numbers are assigned, before merge, and credit all contributing human authors.
Fold refinements to unreleased features into their existing entries and omit routine maintenance that does not
affect users. Apply the project labels that describe the change. Release Drafter lists each PR under its
first matching category.

Maintainers edit the root {doc}`upgrade guide <UPGRADING>` during release preparation or on explicit request.
The upgrade guide covers only published versions between releases.

### Preparing release notes

1. Compare the target commit with the last published tag. Check the Git history, merged PR descriptions and
   release draft against the diff. Account for backports, reverts and changes released on other branches.
   Fold fixes to unreleased features into their entries. Omit routine maintenance unless it affects users.
2. Reconcile **Unreleased** in `CHANGELOG.md` with the diff. Rename it to a dated heading linked to the release tag
   and add an empty **Unreleased** section above it. At the end of the file, add the link for the new version and
   change the base of the `[Unreleased]` comparison to the new tag. Group entries under Added, Changed,
   Deprecated, Removed, Fixed or Security. Within each group, sort entries under component subheadings such as
   Algorithms or CLI.
   Keep each bullet short and self-contained. One PR can warrant several entries.
3. Verify that each linked PR implements the change and that the release includes it. Check the PR author,
   commit authors and `Co-authored-by` trailers against GitHub profiles. End each bullet with linked PR numbers
   and the linked handles of all human contributors. Define the links at the end of the file.
4. For migrations, add a linked version heading in `UPGRADING.md` and link to it from the changelog.
   Explain replacements, changed defaults and how to check the result. Verify examples against both versions.
   Preview both files on GitHub and in Sphinx.
5. Check labels, including those on dependency PRs, and verify the proposed version. Release Drafter uses the
   `major`, `minor` and `patch` labels and defaults to a patch increment. A maintainer verifies the release notes,
   links and credits before accepting an AI-assisted draft.

## Publishing to PyPI

Publishing a GitHub release triggers the [CD workflow](https://github.com/cda-tum/fiction/blob/main/.github/workflows/cd.yml).
Configure [trusted publishing](https://docs.pypi.org/trusted-publishers/using-a-publisher/) for owner `cda-tum`,
repository `fiction`, workflow filename `cd.yml`, and environment `pypi`. A manual run builds the distributions for verification. After publishing a release,
verify the distributions and attestations on [PyPI](https://pypi.org/project/mnt.pyfiction/).

This guide draws on the contribution guides from [Matplotlib](https://matplotlib.org/stable/devel/coding_guide.html),
[Creative Commons](https://opensource.creativecommons.org/contributing-code/pr-guidelines/),
[Yeoman](https://yeoman.io/contributing/pull-request.html), and [scikit-build](https://github.com/scikit-build/scikit-build).

[issues]: https://github.com/cda-tum/fiction/issues
[pulls]: https://github.com/cda-tum/fiction/pulls
[bug report form]: https://github.com/cda-tum/fiction/issues/new?template=bug-report.yml
[feature request form]: https://github.com/cda-tum/fiction/issues/new?template=feature-request.yml
[discussions]: https://github.com/cda-tum/fiction/discussions
