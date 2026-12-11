# Copyright (c) 2018 - 2023 Marcel Walter
# Copyright (c) 2023 - present Chair for Design Automation, Technical University of Munich
# All rights reserved.
#
# SPDX-License-Identifier: MIT
#
# Licensed under the MIT License

"""Exercise CI job selection against changes in a temporary Git repository."""

from __future__ import annotations

import os
import shutil
import subprocess
import tempfile
from pathlib import Path


def main() -> None:
    """Check the selected jobs for a rename, documentation changes, and generated bindings."""
    root = Path(__file__).resolve().parents[2]
    with tempfile.TemporaryDirectory() as temporary:
        work = Path(temporary)

        def run(*args: str) -> str:
            """Run a command in the test repository.

            Args:
                *args: Executable and its arguments.

            Returns:
                The command's standard output without surrounding whitespace.
            """
            return subprocess.check_output(args, cwd=work, text=True).strip()

        run("git", "init", "--quiet")
        shutil.copyfile(root / ".gitattributes", work / ".gitattributes")
        source = work / "include/fiction/layout.hpp"
        source.parent.mkdir(parents=True)
        source.touch()
        run("git", "add", ".")
        base = run("git", "write-tree")
        select = ("bash", (root / ".github/scripts/select_ci_jobs.sh").as_posix(), "--cached", base)

        docs = work / "docs"
        docs.mkdir()
        for index in range(301):
            (docs / f"guide-{index}.md").touch()
        run("git", "add", "docs")
        assert not run(*select)

        generated = work / "bindings/include/pyfiction/pybind11_mkdoc_docstrings.hpp"
        generated.parent.mkdir(parents=True)
        generated.touch()
        run("git", "add", "bindings")
        assert run(*select).splitlines() == ["run-docstrings=true", "run-python-linter=true"]

        # A rename out of include/fiction still changes the library.
        destination = "docs/old layout.md" if os.name == "nt" else "docs/old layout\nname.md"
        run("git", "mv", "include/fiction/layout.hpp", destination)
        assert set(run(*select).splitlines()) == {
            "run-codeql=true",
            "run-cpp-linter=true",
            "run-cpp-tests=true",
            "run-docstrings=true",
            "run-docker=true",
            "run-packaging=true",
            "run-python-linter=true",
            "run-python-tests=true",
        }


if __name__ == "__main__":
    main()
