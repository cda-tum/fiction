# Copyright (c) 2018 - 2023 Marcel Walter
# Copyright (c) 2023 - present Chair for Design Automation, Technical University of Munich
# All rights reserved.
#
# SPDX-License-Identifier: MIT
#
# Licensed under the MIT License

r"""Design and simulate field-coupled nanotechnologies with fiction.

Import the submodules you need. Each loads on first access.
"""

from __future__ import annotations

import os
import sys
from importlib import import_module
from pathlib import Path
from typing import TYPE_CHECKING

# The native utils module needs the SDK DLLs when loading an unrepaired Windows build.
if sys.platform == "win32":
    if "Z3_ROOT" in os.environ:
        for _name in ("lib", "bin"):
            _directory = Path(os.environ["Z3_ROOT"]) / _name
            if _directory.is_dir():
                os.add_dll_directory(str(_directory))
    if "ALGLIB_DIR" in os.environ:
        os.add_dll_directory(os.environ["ALGLIB_DIR"])

from mnt.pyfiction.utils import __version__

if TYPE_CHECKING:
    from mnt.pyfiction import (
        fcn,
        inml,
        layouts,
        mol_qca,
        networks,
        physical_design,
        qca,
        sidb,
        synthesis,
        utils,
        verification,
    )

_LAZY_SUBMODULES = {
    "fcn",
    "inml",
    "layouts",
    "mol_qca",
    "networks",
    "physical_design",
    "qca",
    "sidb",
    "synthesis",
    "utils",
    "verification",
}

__all__ = [
    "__version__",
    "fcn",
    "inml",
    "layouts",
    "mol_qca",
    "networks",
    "physical_design",
    "qca",
    "sidb",
    "synthesis",
    "utils",
    "verification",
]


def __getattr__(name: str) -> object:
    r"""Load a public submodule on first access.

    Args:
        name: Attribute to look up.

    Returns:
        The requested submodule.

    Raises:
        AttributeError: The name is not a public submodule.
    """
    if name in _LAZY_SUBMODULES:
        module = import_module(f"{__name__}.{name}")
        globals()[name] = module
        return module
    msg = f"module {__name__!r} has no attribute {name!r}"
    raise AttributeError(msg)


def __dir__() -> list[str]:
    r"""Return the sorted package attributes, including unloaded submodules."""
    return sorted(set(globals()) | _LAZY_SUBMODULES)
