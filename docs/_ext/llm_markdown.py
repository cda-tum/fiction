# Copyright (c) 2018 - 2023 Marcel Walter
# Copyright (c) 2023 - present Chair for Design Automation, Technical University of Munich
# All rights reserved.
#
# SPDX-License-Identifier: MIT
#
# Licensed under the MIT License

"""Preserve documentation nodes unsupported by the Markdown exporter."""

from __future__ import annotations

import sys
from typing import TYPE_CHECKING

from docutils import nodes
from sphinx_llm.markdown_builder import SphinxLlmMarkdownTranslator

if sys.version_info >= (3, 12):
    from typing import override
else:
    from typing_extensions import override

if TYPE_CHECKING:
    from sphinx.application import Sphinx
    from sphinx.util.typing import ExtensionMetadata


class FictionMarkdownTranslator(SphinxLlmMarkdownTranslator):
    """Render inline syntax, quote authors, and bibliography entries."""

    def visit_abbreviation(self, _node: nodes.Element) -> None:
        """Keep abbreviation text, including Python's keyword-only marker."""

    def visit_desc_inline(self, _node: nodes.Element) -> None:
        """Keep inline C++ expressions and their child links."""

    @override
    def visit_desc_signature(self, node: nodes.Node) -> None:
        """Preserve Breathe's Doxygen target aliases before the signature heading.

        Args:
            node: The API signature containing the Doxygen targets.
        """
        if self.config.markdown_anchor_signatures:
            for target in node.findall(nodes.target):
                for anchor in target["ids"]:
                    self._add_anchor(anchor)
        super().visit_desc_signature(node)

    visit_attribution = SphinxLlmMarkdownTranslator.visit_paragraph
    visit_citation = SphinxLlmMarkdownTranslator.visit_footnote


def setup(app: Sphinx) -> ExtensionMetadata:
    """Install the Markdown writer without changing HTML rendering.

    Returns:
        Parallel-build support for the stateless translator.
    """
    app.set_translator("llms-markdown", FictionMarkdownTranslator, override=True)
    return {"parallel_read_safe": True, "parallel_write_safe": True}
