# Copyright (c) 2018 - 2023 Marcel Walter
# Copyright (c) 2023 - present Chair for Design Automation, Technical University of Munich
# All rights reserved.
#
# SPDX-License-Identifier: MIT
#
# Licensed under the MIT License

"""Sphinx configuration for the fiction documentation."""

from __future__ import annotations

import os
import re
import sys
import warnings
from importlib.metadata import metadata
from pathlib import Path
from posixpath import relpath
from shutil import copyfile
from typing import TYPE_CHECKING
from urllib.parse import quote

from docutils import nodes
from sphinx import addnodes
from sphinx_llm.txt import resolve_markdown_targets

if TYPE_CHECKING:
    from sphinx.application import Sphinx

sys.path.insert(0, str(Path(__file__).parent / "_ext"))

project = "fiction"
copyright = "2018-2023: Marcel Walter. 2023-present: Chair for Design Automation, TUM"
author = "Marcel Walter, Jan Drewniok, Simon Hofmann, Benjamin Hien, Willem Lambooy"
package_metadata = metadata("mnt-pyfiction")
release = package_metadata["Version"].split("+")[0]
version = release
llms_txt_description = f"{project} {release}: {package_metadata['Summary']}"
llms_txt_markdown_docinfo = True
markdown_anchor_sections = True
markdown_anchor_signatures = True
# Export after HTML so notebook outputs and published assets are ready.
llms_txt_build_parallel = False

extensions = [
    "breathe",
    "myst_nb",
    "sphinx_copybutton",
    "sphinx_design",
    "sphinx_llm.txt",
    "llm_markdown",
    "sphinx.ext.autodoc",
    "sphinx.ext.intersphinx",
    "sphinx.ext.napoleon",
    "sphinx.ext.viewcode",
    "sphinxcontrib.bibtex",
    "sphinxext.opengraph",
    "nanobind_autodoc",
]
source_suffix = [".md"]
exclude_patterns = ["_build", "doxyxml", "**/AGENTS.md", "AGENTS.md"]
myst_enable_extensions = ["amsmath", "colon_fence", "deflist", "dollarmath", "substitution"]
myst_heading_anchors = 3

nb_execution_mode = "cache"
nb_execution_raise_on_error = True
nb_execution_in_temp = True
nb_execution_timeout = 120
nb_mime_priority_overrides = [
    ("llms-markdown", "text/markdown", 0),
    ("llms-markdown", "image/svg+xml", 1),
    ("llms-markdown", "image/png", 2),
    ("llms-markdown", "text/plain", 3),
]

bibtex_bibfiles = ["references.bib"]
bibtex_default_style = "unsrt"

ogp_site_url = os.environ.get("READTHEDOCS_CANONICAL_URL", "https://fiction.readthedocs.io/en/latest/")
ogp_image = "_static/mnt_social.png"
ogp_image_alt = "Munich Nanotech Toolkit logo"

breathe_projects = {"fiction": "doxyxml/xml"}
breathe_default_project = "fiction"
# Doxygen's <conceptparts> repeats the <initializer> Breathe already reads, with syntax highlighting.
warnings.filterwarnings(
    "ignore", message=r'^Warning on line \d+: unexpected element "conceptparts"$', module=r"^breathe\._parser$"
)
autodoc_member_order = "bysource"
# The nanobind extension uses Sphinx's class-based documenter API.
autodoc_use_legacy_class_based = True
add_module_names = False
python_use_unqualified_type_names = True
toc_object_entries_show_parents = "hide"
modindex_common_prefix = ["mnt.pyfiction."]
napoleon_numpy_docstring = False
intersphinx_mapping = {
    "kitty": ("https://libkitty.readthedocs.io/en/stable/", None),
    "mockturtle": ("https://mockturtle.readthedocs.io/en/stable/", None),
    "python": ("https://docs.python.org/3", None),
    "numpy": ("https://numpy.org/doc/stable/", None),
}

copybutton_prompt_text = r"(?:\[.*\] )?\$ "
copybutton_prompt_is_regexp = True
copybutton_line_continuation_character = "\\"

html_theme = "furo"
templates_path = ["_templates"]
html_static_path = ["_static"]
html_css_files = [
    "custom.css",
    "https://cdnjs.cloudflare.com/ajax/libs/font-awesome/6.0.0/css/fontawesome.min.css",
    "https://cdnjs.cloudflare.com/ajax/libs/font-awesome/6.0.0/css/solid.min.css",
    "https://cdnjs.cloudflare.com/ajax/libs/font-awesome/6.0.0/css/brands.min.css",
]
html_js_files = ["tabs.js"]
pygments_style = "colorful"
pygments_dark_style = "monokai"
html_theme_options = {
    "light_logo": "mnt_dark.svg",
    "dark_logo": "mnt_light.svg",
    "source_repository": "https://github.com/cda-tum/fiction/",
    "source_branch": os.environ.get("READTHEDOCS_GIT_COMMIT_HASH", "main"),
    "source_directory": "docs/",
    "navigation_with_keys": True,
    "footer_icons": [
        {
            "name": "GitHub",
            "url": "https://github.com/cda-tum/fiction",
            "html": "",
            "class": "fa-brands fa-solid fa-github fa-2x",
        },
        {
            "name": "PyPI",
            "url": "https://pypi.org/project/mnt-pyfiction/",
            "html": "",
            "class": "fa-brands fa-solid fa-python fa-2x",
        },
    ],
}


def normalize_llms_sitemap(app: Sphinx, exception: Exception | None) -> None:
    """Keep portable page links without truncated Markdown descriptions."""
    sitemap = Path(app.outdir) / "llms.txt"
    if exception or not sitemap.is_file():
        return
    content = sitemap.read_text(encoding="utf8")
    content = re.sub(
        r"^(- \[.*?\]\()([^)\n]+)\):.*$",
        lambda match: match[1] + match[2].replace("\\", "/") + ")",
        content,
        flags=re.MULTILINE,
    )
    sitemap.write_text(content, encoding="utf8")


def resolve_markdown_links(app: Sphinx, doctree: nodes.document, _docname: str) -> None:
    """Point exported Markdown at its anchors and the HTML build's assets.

    Args:
        app: The Sphinx application.
        doctree: The resolved document tree.
        _docname: The document's path relative to the source directory.
    """
    if app.builder.name != "llms-markdown":
        return

    for link in doctree.findall(nodes.reference):
        if "refid" in link:
            link["internal"] = True
    for image in doctree.findall(nodes.image):
        asset = app.env.images.get(image["uri"])
        if asset is not None:
            image["uri"] = "sphinx-local-asset:" + quote(f"_images/{asset[1]}")
    for download in doctree.findall(addnodes.download_reference):
        if "filename" in download:
            download["refuri"] = "sphinx-local-asset:" + quote(f"_downloads/{download['filename']}")


def publish_markdown_assets(app: Sphinx, exception: Exception | None) -> None:
    """Publish missing images and resolve asset URLs at each Markdown output location.

    Args:
        app: The Sphinx application.
        exception: The build failure, if any.
    """
    output = Path(app.outdir)
    if exception or app.builder.name not in {"html", "dirhtml"} or not (output / "llms.txt").is_file():
        return

    # The exporter materializes document links separately but leaves asset URLs untouched.
    # Resolve only the asset destinations marked by the Markdown doctree hook.
    pages = {output / "llms.txt", output / "llms-full.txt"}
    for docname in app.env.found_docs:
        targets, _ = resolve_markdown_targets(app.builder.name, docname, app.config.llms_txt_suffix_mode, output)
        pages.update(targets.values())

    for page in pages:
        if not page.is_file():
            continue
        content = page.read_text(encoding="utf-8")
        directory = page.parent.relative_to(output).as_posix()
        updated = re.sub(
            r"(?<=\]\()sphinx-local-asset:(_(?:images|downloads)/[^\s)]+)",
            lambda match, directory=directory: relpath(match[1], directory),
            content,
        )
        if updated != content:
            page.write_text(updated, encoding="utf-8")

    for uri, (_, name) in app.env.images.items():
        source = Path(app.srcdir) / uri
        target = output / "_images" / name
        if source.is_file() and not target.exists():
            target.parent.mkdir(parents=True, exist_ok=True)
            copyfile(source, target)


def setup(app: Sphinx) -> None:
    """Configure links and normalize the exported sitemap."""
    app.connect("doctree-resolved", resolve_markdown_links)
    app.connect("build-finished", publish_markdown_assets, priority=110)
    app.connect("build-finished", normalize_llms_sitemap, priority=900)
