# Copyright (c) 2018 - 2023 Marcel Walter
# Copyright (c) 2023 - present Chair for Design Automation, Technical University of Munich
# All rights reserved.
#
# SPDX-License-Identifier: MIT
#
# Licensed under the MIT License

"""Value equality and hashing of the native classes agree."""

from __future__ import annotations

from importlib import import_module
from inspect import getattr_static
from types import ModuleType

import mnt.pyfiction

_OBJECT_EQ = vars(object)["__eq__"]
_OBJECT_HASH = vars(object)["__hash__"]


def _native_classes() -> dict[str, type]:
    """Collects every class of every `mnt.pyfiction` module, including nested submodules.

    Returns:
        The classes, keyed by their qualified names.
    """
    classes: dict[str, type] = {}
    pending = [import_module(f"mnt.pyfiction.{name}") for name in mnt.pyfiction.__all__ if name != "__version__"]
    seen: set[str] = set()
    while pending:
        module = pending.pop()
        if module.__name__ in seen:
            continue
        seen.add(module.__name__)
        for value in vars(module).values():
            if isinstance(value, ModuleType) and value.__name__.startswith("mnt.pyfiction."):
                pending.append(value)
            elif isinstance(value, type) and value.__module__.startswith("mnt.pyfiction."):
                classes[f"{value.__module__}.{value.__qualname__}"] = value
    return classes


def test_value_equality_never_keeps_identity_hashing() -> None:
    """A class with value equality defines a consistent hash or is unhashable.

    Python requires equal hashable objects to have equal hashes. A class that overrides
    `__eq__` but inherits `object.__hash__` breaks sets and dictionary lookups.
    """
    classes = _native_classes()
    assert classes
    violations = sorted(
        name
        for name, cls in classes.items()
        if getattr_static(cls, "__eq__") is not _OBJECT_EQ and getattr_static(cls, "__hash__") is _OBJECT_HASH
    )
    assert violations == []
