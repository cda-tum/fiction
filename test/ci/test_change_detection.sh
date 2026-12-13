#!/usr/bin/env bash
# Copyright (c) 2018 - 2023 Marcel Walter
# Copyright (c) 2023 - present Chair for Design Automation, Technical University of Munich
# All rights reserved.
#
# SPDX-License-Identifier: MIT
#
# Licensed under the MIT License

set -euo pipefail

root=$(cd "$(dirname "$0")/../.." && pwd)
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
cd "$work"
git init -q
cp "$root/.gitattributes" .
mkdir -p .github/workflows include/fiction docs bindings/include/pyfiction
touch include/fiction/layout.hpp
git add .
base=$(git write-tree)

expect_jobs() {
  local job
  for job in "$@"; do
    echo "run-$job=true"
  done | LC_ALL=C sort > expected
  bash "$root/.github/scripts/select_ci_jobs.sh" --cached "$base" | diff -u expected -
}

touch docs/guide-{1..301}.md
git add docs
expect_jobs

touch bindings/include/pyfiction/pybind11_mkdoc_docstrings.hpp
git add bindings
expect_jobs docstrings python-linter

# Only the old path selects C++ tests beyond file 300. Only the new path selects the workflow audit.
destination=$'old layout\nname.yml'
if [[ $OSTYPE == msys* || $OSTYPE == cygwin* ]]; then
  destination='old layout.yml'
fi
git mv include/fiction/layout.hpp ".github/workflows/$destination"
expect_jobs codeql cpp-linter cpp-tests docker docstrings packaging python-linter python-tests workflows
