# Copyright (c) 2018 - 2023 Marcel Walter
# Copyright (c) 2023 - present Chair for Design Automation, Technical University of Munich
# All rights reserved.
#
# SPDX-License-Identifier: MIT
#
# Licensed under the MIT License

"""Check the compile flags supplied to the docstring generator."""

from __future__ import annotations

import importlib.util
import json
import runpy
import sys
from pathlib import Path
from types import SimpleNamespace

import pytest


@pytest.mark.parametrize(
    ("platform", "entry", "expected"),
    [
        pytest.param(
            "nt",
            {"command": r'cl /nologo -I"C:\Project Files\include" -external:I"C:\Vendor Files" /DWIN32'},
            [r"-IC:\Project Files\include", r"-isystemC:\Vendor Files", "-DWIN32"],
            id="windows-joined-paths",
        ),
        pytest.param(
            "nt",
            {
                "command": r'cl /I "C:\Project Files\include" /external:I"C:\Vendor Files" '
                r'/external:I "C:\Other Files" -DNAME=\"v\" -DLABEL="\"two words\""'
            },
            [
                r"-IC:\Project Files\include",
                r"-isystemC:\Vendor Files",
                r"-isystemC:\Other Files",
                '-DNAME="v"',
                '-DLABEL="two words"',
            ],
            id="windows-separated-paths-and-quotes",
        ),
        pytest.param(
            "posix",
            {"command": 'c++ -I "project includes" -isystem /usr/include -DVALUE=1 -DVALUE=1'},
            ["-Iproject includes", "-isystem/usr/include", "-DVALUE=1"],
            id="posix-deduplicate-flags",
        ),
        pytest.param(
            "posix",
            {"command": "c++ /Docs/input.cpp /Include/input.cpp -I/include"},
            ["-I/include"],
            id="posix-source-paths",
        ),
        pytest.param(
            "posix",
            {"arguments": ["c++", "/Docs/input.cpp", "/Include/input.cpp", "-I/include"]},
            ["-I/include"],
            id="argument-array",
        ),
    ],
)
def test_mkdoc_compile_flags(
    monkeypatch: pytest.MonkeyPatch, platform: str, entry: dict[str, str | list[str]], expected: list[str]
) -> None:
    """Preserve platform-specific include paths, definitions, and their order.

    Args:
        monkeypatch: Restore the simulated platform after each case.
        platform: Platform whose command-line syntax is exercised.
        entry: Compile database entry supplied to the extractor.
        expected: Complete flags, including quote handling and deduplication.
    """
    source = Path(__file__).resolve().parents[2] / ".github/scripts/mkdoc_compile_flags.py"
    if not source.is_file():
        pytest.skip("The docstring generator scripts are not part of the installed test tree.")
    spec = importlib.util.spec_from_file_location("mkdoc_compile_flags", source)
    assert spec is not None
    assert spec.loader is not None
    module = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(module)
    monkeypatch.setattr(module, "os", SimpleNamespace(name=platform))
    assert module.extract_flags(entry) == expected


def test_docstring_generator_arguments(tmp_path: Path, monkeypatch: pytest.MonkeyPatch) -> None:
    """Pass complete compiler arguments and sorted header names to mkdoc."""
    script = Path(__file__).resolve().parents[2] / ".github/scripts/generate_docstrings.py"
    if not script.is_file():
        pytest.skip("The docstring generator scripts are not part of the installed test tree.")
    monkeypatch.chdir(tmp_path)
    monkeypatch.syspath_prepend(str(script.parent))
    monkeypatch.setattr(sys, "argv", [str(script), "-std=c++20"])

    build = Path("build-pyfiction")
    build.mkdir()
    entries = [
        {"file": "other.cpp", "arguments": ["c++", "-DOTHER"]},
        {"file": "bindings/module.cpp", "arguments": ["c++", "-I", "project includes", "-DLABEL=two words"]},
    ]
    (build / "compile_commands.json").write_text(json.dumps(entries), encoding="utf-8")
    headers = Path("include/fiction")
    headers.mkdir(parents=True)
    (headers / "z.hpp").touch()
    (headers / "a b.hpp").touch()

    received: list[str] = []

    def generate() -> int:
        received.extend(sys.argv[1:])
        return 0

    imports = {
        "clang.cindex": SimpleNamespace(CursorKind=SimpleNamespace(from_id=lambda _kind: None)),
        "pybind11_mkdoc": SimpleNamespace(
            mkdoc_lib=SimpleNamespace(INLINE_DOXYGEN_REPLACEMENTS=[], IGNORED_DOXYGEN_COMMANDS=set()), main=generate
        ),
    }
    monkeypatch.setattr(importlib, "import_module", imports.__getitem__)
    with pytest.raises(SystemExit) as exit_info:
        runpy.run_path(str(script), run_name="__main__")
    assert exit_info.value.code == 0
    assert received == [
        "-std=c++20",
        "-Iproject includes",
        "-DLABEL=two words",
        "include/fiction/a b.hpp",
        "include/fiction/z.hpp",
    ]
