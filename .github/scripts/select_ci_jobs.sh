#!/usr/bin/env bash
set -euo pipefail

# Treat a rename as a removal and an addition so both paths select their jobs.
git diff --no-renames --name-only -z "$@" -- |
  git check-attr --stdin -z --all |
  while IFS= read -r -d '' _path && IFS= read -r -d '' attribute && IFS= read -r -d '' value; do
    if [[ ${attribute} == run-* && ${value} == set ]]; then
      printf '%s=true\n' "${attribute}"
    fi
  done | LC_ALL=C sort -u
