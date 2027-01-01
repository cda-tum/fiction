# Copyright (c) 2018 - 2023 Marcel Walter
# Copyright (c) 2023 - present Chair for Design Automation, Technical University of Munich
# All rights reserved.
#
# SPDX-License-Identifier: MIT
#
# Licensed under the MIT License

"""Exercise the published Markdown export of a nested notebook."""

from __future__ import annotations

import json
import re
from importlib.metadata import version
from pathlib import Path

import pytest


@pytest.mark.parametrize("builder", ["html", "dirhtml"])
@pytest.mark.parametrize("full_build", [False, True])
@pytest.mark.parametrize("html_alternative", [False, True])
def test_markdown_export(tmp_path: Path, builder: str, *, html_alternative: bool, full_build: bool) -> None:
    """Preserve version, section and API anchors, figures, and download targets."""
    sphinx_build = pytest.importorskip("sphinx.cmd.build")
    pytest.importorskip("sphinx_llm")
    pytest.importorskip("myst_nb")
    conf = Path(__file__).resolve().parents[2] / "docs" / "conf.py"
    source = tmp_path / "source"
    nested = source / "nested"
    nested.mkdir(parents=True)
    (source / "conf.py").write_text(
        f"import runpy\nglobals().update(runpy.run_path({str(conf)!r}))\n"
        "extensions = [ext for ext in extensions if ext in "
        "('myst_nb', 'sphinx_llm.txt', 'sphinx_design', 'llm_markdown')]\n"
        "html_theme = 'alabaster'\nhtml_theme_options = {}\n"
        "html_static_path = []\nhtml_css_files = []\nhtml_js_files = []\n"
        "source_suffix = {'.md': 'myst-nb', '.ipynb': 'myst-nb'}\n"
        "nb_execution_mode = 'off'\nnitpicky = False\n"
        "from docutils import nodes\nfrom sphinx import addnodes\n"
        "project_setup = setup\n"
        "def setup(app):\n"
        "    project_setup(app)\n"
        # Breathe inserts Doxygen aliases as target nodes inside API signatures.
        "    def add_alias(app, doctree, docname):\n"
        "        for signature in doctree.findall(addnodes.desc_signature):\n"
        "            signature.insert(0, nodes.target('', ids=['legacy-api-anchor']))\n"
        "    app.connect('doctree-resolved', add_alias)\n",
        encoding="utf-8",
    )
    (source / "index.md").write_text("# Home\n\n```{toctree}\nnested/example\n```\n", encoding="utf-8")
    (nested / "asset.txt").write_text("download fixture", encoding="utf-8")
    svg = '<svg xmlns="http://www.w3.org/2000/svg" width="10" height="10"><circle cx="5" cy="5" r="3"/></svg>'
    representations = {"image/svg+xml": svg, "text/plain": "<Graph>"}
    if html_alternative:
        representations["text/html"] = "<strong>Graph</strong>"
    notebook = {
        "nbformat": 4,
        "nbformat_minor": 5,
        "metadata": {"kernelspec": {"name": "python3", "display_name": "Python 3", "language": "python"}},
        "cells": [
            {
                "id": "description",
                "cell_type": "markdown",
                "metadata": {},
                "source": "# Example\n\n(named-section)=\n## Section title\n\n[Jump](#named-section)\n\n"
                "{download}`Download <asset.txt>`\n\n```{py:function} sample(arg)\nA function.\n```\n\n"
                "{py:func}`sample`\n",
            },
            {
                "id": "graph",
                "cell_type": "code",
                "metadata": {},
                "source": "display(graph)",
                "execution_count": 1,
                "outputs": [
                    {
                        "output_type": "display_data",
                        "data": representations,
                        "metadata": {},
                    },
                ],
            },
        ],
    }
    (nested / "example.ipynb").write_text(json.dumps(notebook), encoding="utf-8")
    output = tmp_path / "output"
    assert (
        sphinx_build.main([
            "-b",
            builder,
            "-W",
            "-D",
            f"llms_txt_full_build={int(full_build)}",
            str(source),
            str(output),
        ])
        == 0
    )
    page = output / "nested" / ("example.html.md" if builder == "html" else "example/index.html.md")
    markdown = page.read_text(encoding="utf-8")
    release = version("mnt-pyfiction").split("+")[0]
    assert f'<meta name="version" content="{release}"/>' in markdown
    assert release in (output / "llms.txt").read_text(encoding="utf-8")
    assert '<a id="section-title"></a>' in markdown
    assert '<a id="sample"></a>' in markdown
    assert '<a id="legacy-api-anchor"></a>' in markdown
    assert "[Jump](#named-section)" in markdown
    exports = [page]
    if builder == "dirhtml":
        exports.extend([output / "nested/example.md", output / "nested/example/index.md"])
    if full_build:
        exports.append(output / "llms-full.txt")
    for export in exports:
        content = export.read_text(encoding="utf-8")
        for pattern in (r"!\[[^]]*\]\(([^)]+\.svg)\)", r"\]\(([^)]+asset\.txt)\)"):
            match = re.search(pattern, content)
            assert match is not None, content
            assert (export.parent / match[1]).is_file(), match[1]
