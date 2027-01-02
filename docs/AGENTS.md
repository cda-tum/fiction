# AGENTS.md — documentation

`docs/` is MyST Markdown built by Sphinx, plus Doxygen for the C++ API. Run
`uvx nox -s docs` for a live preview or `uvx nox --non-interactive -s docs` for a
build that exits. Read the Docs uses the same session for pull request previews.

## Adding a page

- A new page needs a `.md` file **and** a line in the matching `{toctree}` in
  `docs/index.md`. A page that is not in a `toctree` builds without an error and is
  unreachable.
- API documentation comes from the C++ sources through Doxygen directives —
  `{doxygenfunction}`, `{doxygenclass}`, `{doxygenstruct}`, `{doxygenenum}`.
  Do not retype a signature or a parameter description into the `.md` file; fix the
  Doxygen comment in the header instead.
- Where a feature exists in both C++ and Python, use `{tab-set}` with
  `:sync-group: language` and `{tab-item}` with `:sync: cpp` or `:sync: python`,
  following `technology/sidb/generators/design_gates.md`.
- Follow [Working on the Documentation](contributing.md#working-on-the-documentation)
  for executable Python examples, including examples shown in language tabs.

## Prose

- Write _fiction_ in italics when referring to the project.
- Use single backticks for code literals and fenced MyST directives for Sphinx features.
- Preserve explicit labels and use `{ref}` and `{doc}` roles for internal links.
- Put Python autodoc directives in `{eval-rst}` fences: Sphinx emits their content
  as reStructuredText. Keep prose and C++ directives in MyST.
- Use rumdl's MyST-aware checks.

## Publications

- Keep publication metadata in `docs/references.bib`. Preserve existing citation keys.
- Cite entries with `{cite:p}` or `{cite:t}` roles. `docs/publications.md` renders the
  bibliography and provides its BibTeX download.
- Keep algorithm and experiment links beside the corresponding citations. Related
  publications do not imply that their methods are implemented in the library.
- Run `prek run bibtex-tidy --all-files` after changing the bibliography.

## Release documentation

PRs describe user impact, limitations, and migration steps in the PR body. Add
or update entries for noteworthy changes under `Unreleased` in
[CHANGELOG.md](../CHANGELOG.md), using the appropriate change category and
component subheading. Fold refinements to unreleased features into their
existing entries. Omit routine maintenance that does not affect users.

Start each standalone bullet with a gitmoji and an imperative verb. Use one or
two sentences per entry. Aim for 90 characters and keep the text within 350
characters, excluding source and author links. Add the PR link once its number
is assigned, before merge.

[UPGRADING.md](../UPGRADING.md) covers only published versions between releases;
edit it during release preparation or on explicit request. The uppercase pages
here only include the root files. Use GitHub Markdown in both files and check
links in the rendered Sphinx pages.

Follow the [release checklist](contributing.md#release-documentation). Compare
the target with the last published release, account for backports, and fold
refinements into the feature that ships. Check each PR against the included
diff. Verify human authors and co-authors against the PR, commits, and trailers.
End entries with links to the source PRs and all contributing human authors.
