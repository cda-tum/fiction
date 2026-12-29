# Copyright (c) 2018 - 2023 Marcel Walter
# Copyright (c) 2023 - present Chair for Design Automation, Technical University of Munich
# All rights reserved.
#
# SPDX-License-Identifier: MIT
#
# Licensed under the MIT License

"""Check that public Python docstrings describe the arguments callers can pass."""

from __future__ import annotations

import ast
import re
from pathlib import Path


def test_python_parameter_docstrings() -> None:
    """Match every Args section to its Python signature, including keyword-only options."""
    package = Path(__file__).resolve().parents[2] / "python/mnt/pyfiction"
    stubs = sorted(package.rglob("*.pyi"))
    assert stubs
    for path in stubs:
        tree = ast.parse(path.read_text(encoding="utf-8"))
        for scope in ast.walk(tree):
            if not isinstance(scope, (ast.Module, ast.ClassDef)):
                continue
            # Stubgen keeps shared help on the last overload that uses it.
            documented = set()
            for node in reversed(scope.body):
                if not isinstance(node, ast.FunctionDef):
                    continue
                if any(isinstance(d, ast.Attribute) and d.attr == "setter" for d in node.decorator_list):
                    continue
                args = node.args
                names = tuple(a.arg for a in (*args.posonlyargs, *args.args, *args.kwonlyargs) if a.arg != "self")
                doc = ast.get_docstring(node)
                location = f"{path.relative_to(package)}:{node.lineno}: {node.name}"
                if doc is None:
                    assert (node.name, names) in documented, location
                    continue
                section = doc.partition("Args:\n")[2].split("\n\n", 1)[0]
                assert tuple(re.findall(r"(?m)^    (\w+):", section)) == names, location
                documented.add((node.name, names))
