# Contributing

Use [GitHub issues][issues] to report problems or propose changes. Use [pull requests][pulls] to submit fixes,
features, and documentation.

(types-of-contributions)=

## Types of contributions

- When reporting a bug, include what you expected, what happened, and the smallest example that reproduces it.
- For a feature request, describe the use case and coordinate substantial changes in the issue before starting.
- To find work, look for issues labeled `good first issue`, `help wanted`, or `documentation`.

(first-contributions)=

## Get started

[Fork the repository](https://docs.github.com/en/get-started/quickstart/fork-a-repo) if you lack write access to the project repository.
Clone it, create a branch, and follow the {ref}`development setup <development-setup>`.
See {doc}`tooling` for the tools and their configuration.

(core-guidelines)=

## Core guidelines

- Keep each PR focused. Put directly related cleanups in separate commits and dependency updates in their own PRs.
- Test observable behavior. Add a regression test when existing coverage misses the defect.
- Document user-facing changes and record them under [Unreleased](changelog.md#unreleased).
- Run the affected tests and `prek run -a`. Start commits and PR titles with one [gitmoji](https://gitmoji.dev).
- Follow the root [AGENTS.md](https://github.com/cda-tum/fiction/blob/main/AGENTS.md) and any instructions for the
  directories you edit.

## C++ file headers

Keep the copyright block managed by `license-tools` at the start of each C++ source and header. Follow it with
a Doxygen block that gives the file's purpose and lists human contributors in order. Use full names and GitHub
handles and keep existing attribution. The docstring generator manages the generated header.

(cpp-static-analysis)=

## C++ static analysis

Run Clang-Tidy on the C++ changes with the same configuration as CI.

```console
$ uvx nox -s cpp_lint
```

The session checks staged C++ changes or the last commit. Pass `-- --diff-base origin/main` to check a branch
or `-- --all` to check every eligible file.

(selecting-python-tests)=

## Selecting Python tests

After developer setup, use pytest to run a test file or filter by marker.

```console
$ uv run pytest -m simulation
```

Run `uvx nox -s tests` for the full Python suite. Use `uv run pytest --markers` to list markers.

## Writing Catch2 tests

Use the smallest inputs that exercise the contract. Extend an existing workflow when it observes the behavior
clearly. Keep separate cases for boundaries, invalid inputs, and failure recovery when they protect distinct behavior.

Use `REQUIRE` for prerequisites and `CHECK` for independent observations. Use sections for operations with
fresh shared setup and generators for independent cases that share a contract. Assert complete results when order
or membership matters, and include enough context to identify a failing case.

See the [gate-layout tests](https://github.com/cda-tum/fiction/blob/main/test/layouts/test_gate_layout.cpp)
and the [Catch2 guide](https://catch2-temp.readthedocs.io/en/latest/tutorial.html) for examples.

## Pull request workflow

1. Open a draft PR early. Follow the [PR template](https://github.com/cda-tum/fiction/blob/main/.github/pull_request_template.md)
   and reference the issue if there is one. Explain the problem, user-facing change, and any decision the diff cannot
   explain in up to three sentences.
2. Run the required checks and request a maintainer review. If `🚦 Check` fails, open its log to find the failed
   or unexpectedly skipped job.
3. Address feedback on the same branch and request another review. Leave thread resolution to the reviewer.
   Apply GitHub code suggestions in the UI when possible to preserve attribution.

The change detection job selects CI jobs by changed paths. When `🐍 Docstrings` reports a stale header, replace it
with the `pyfiction-docstrings` artifact for the latest source changes. The
[binding developer guide](https://github.com/cda-tum/fiction/tree/main/bindings) identifies the header.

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
Use the documentation session to build the Python package, execute examples, and render HTML.

```console
$ uvx nox --non-interactive -s docs
```

Run `uvx nox -s docs` for a live preview. Write executable Python examples as top-level
`{code-cell} ipython3` blocks with the setup, output, and assertions readers need. Use the {doc}`Getting Started notebook
<getting_started>` and the {ref}`PLANE fixture setup <plane>` as examples.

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

## Publishing to PyPI

Publishing a GitHub release triggers the [CD workflow](https://github.com/cda-tum/fiction/blob/main/.github/workflows/cd.yml).
The `publish-to-pypi` job uses the `pypi` environment and
[trusted publishing](https://docs.pypi.org/trusted-publishers/using-a-publisher/) for `cda-tum/fiction` and `cd.yml`.
Verify the distributions and attestations on [PyPI](https://pypi.org/project/mnt.pyfiction/) after the job succeeds.

This guide draws on the contribution guides from [Matplotlib](https://matplotlib.org/stable/devel/coding_guide.html),
[Creative Commons](https://opensource.creativecommons.org/contributing-code/pr-guidelines/),
[Yeoman](https://yeoman.io/contributing/pull-request.html), and [scikit-build](https://github.com/scikit-build/scikit-build).

[issues]: https://github.com/cda-tum/fiction/issues
[pulls]: https://github.com/cda-tum/fiction/pulls
