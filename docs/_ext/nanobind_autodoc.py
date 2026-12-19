# Copyright (c) 2018 - 2023 Marcel Walter
# Copyright (c) 2023 - present Chair for Design Automation, Technical University of Munich
# All rights reserved.
#
# SPDX-License-Identifier: MIT
#
# Licensed under the MIT License

"""Render nanobind methods and Google-style docstrings with autodoc."""

from __future__ import annotations

import re
import sys
from typing import TYPE_CHECKING

from sphinx import addnodes
from sphinx.errors import PycodeError
from sphinx.ext.autodoc import AttributeDocumenter, ClassDocumenter, MethodDocumenter, ModuleDocumenter
from sphinx.pycode import ModuleAnalyzer
from sphinx.util.nodes import find_pending_xref_condition

from mnt import pyfiction

if sys.version_info >= (3, 12):
    from typing import override
else:
    from typing_extensions import override

if TYPE_CHECKING:
    from docutils import nodes
    from sphinx.application import Sphinx
    from sphinx.config import Config
    from sphinx.ext.autodoc import Documenter, Options
    from sphinx.util.typing import ExtensionMetadata


class NanobindMethodDocumenter(MethodDocumenter):
    """Prefer callable documentation over nanobind's attribute descriptor."""

    objtype = "nanobind_method"
    priority = AttributeDocumenter.priority + 1

    @classmethod
    @override
    def can_document_member(cls, member: object, membername: str, isattr: bool, parent: Documenter) -> bool:
        """Identify bound methods.

        Returns:
            Whether the member is a nanobind method on a class.
        """
        return type(member).__name__ == "nb_method" and not isinstance(parent, ModuleDocumenter)

    @override
    def format_signature(self, **kwargs: object) -> str:
        """Return bound-method overloads without the implicit receiver."""
        return re.sub(r"(?m)^\(self(?:,\s*|(?=\)))", "(", super().format_signature(**kwargs))


class NanobindClassDocumenter(ClassDocumenter):
    """Format constructor overloads exposed through nanobind docstrings."""

    @override
    def format_signature(self, **kwargs: object) -> str:
        """Return constructor overloads without the implicit receiver."""
        if type(self.object).__name__ == "nb_type":
            initializer = self.get_attr(self.object, "__init__")
            docstring = self.get_attr(initializer, "__doc__", "") or ""
            signatures = [
                line.removeprefix("__init__").removesuffix(" -> None")
                for line in docstring.split("\n\n", 1)[0].splitlines()
                if line.startswith("__init__(")
            ]
            if signatures:
                return re.sub(r"(?m)^\(self(?:,\s*|(?=\)))", "(", "\n".join(signatures))
        return super().format_signature(**kwargs)


def format_overloads(_app: Sphinx, _what: str, name: str, obj: object, _options: Options, lines: list[str]) -> None:
    """Show each distinct description once under its overload numbers."""
    if not name.startswith("mnt.pyfiction.") or "Overloaded function." not in lines:
        return
    callable_name = "__init__" if type(obj).__name__ == "nb_type" else name.rsplit(".", 1)[-1]
    start = lines.index("Overloaded function.")
    signature = rf"(?m)^(\d+)\. (?:``)?{re.escape(callable_name)}\(.*$"
    parts = re.split(signature, "\n".join(lines[start:]))
    if len(parts) == 1:
        return
    descriptions: dict[str, list[str]] = {}
    for number, body in zip(parts[1::2], parts[2::2], strict=True):
        descriptions.setdefault(body.strip(), []).append(number)
    del lines[start:]
    for body, numbers in descriptions.items():
        label = "Overload" if len(numbers) == 1 else "Overloads"
        lines.extend([f"**{label} {', '.join(numbers)}**", "", *body.splitlines(), ""])


def qualify_type_references(_app: Sphinx, doctree: nodes.document) -> None:
    """Keep Python's built-in type distinct from binding properties named type."""
    for signature in doctree.findall(addnodes.desc_signature):
        if not (signature.get("module") or "").startswith("mnt.pyfiction"):
            continue
        for reference in signature.findall(addnodes.pending_xref):
            if (
                reference.get("refdomain") == "py"
                and reference.get("reftype") == "class"
                and reference.get("reftarget") == "type"
            ):
                if content := find_pending_xref_condition(reference, "resolved"):
                    reference[:] = content.children
                reference["intersphinx"] = True
                reference["inventory"] = "python"


def remove_unavailable_sources(app: Sphinx) -> tuple[()]:
    """Keep the source index limited to modules with available source pages.

    Returns:
        No additional HTML pages.
    """
    modules = getattr(app.env, "_viewcode_modules", {})
    for name, entry in list(modules.items()):
        if entry is False:
            del modules[name]
    return ()


def release_source_tracebacks(_app: Sphinx, exception: Exception | None) -> None:
    """Release autodoc frames retaining native defaults after failed source lookups."""
    if exception is not None:
        return
    for entry in ModuleAnalyzer.cache.values():
        if isinstance(entry, PycodeError):
            entry.__traceback__ = None


def register_documenters(app: Sphinx, _config: Config) -> None:
    """Register nanobind renderers after Sphinx installs its default renderers."""
    app.add_autodocumenter(NanobindMethodDocumenter)
    app.add_autodocumenter(NanobindClassDocumenter, override=True)


def setup(app: Sphinx) -> ExtensionMetadata:
    """Register the nanobind documenters and overload formatting.

    Returns:
        Parallel-build support for the stateless extension.
    """
    # Load native modules before Sphinx can execute their .pyi overload declarations as dummy functions.
    for name in pyfiction.__all__:
        getattr(pyfiction, name)
    app.connect("config-inited", register_documenters, priority=800)
    app.connect("autodoc-process-docstring", format_overloads, priority=400)
    app.connect("doctree-read", qualify_type_references)
    app.connect("html-collect-pages", remove_unavailable_sources, priority=400)
    app.connect("build-finished", release_source_tracebacks)
    return {"parallel_read_safe": True, "parallel_write_safe": True}
