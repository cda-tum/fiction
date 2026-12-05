# Copyright (c) 2018 - 2023 Marcel Walter
# Copyright (c) 2023 - present Chair for Design Automation, Technical University of Munich
# All rights reserved.
#
# SPDX-License-Identifier: MIT
#
# Licensed under the MIT License

"""Run the guides' Python examples with the bindings used for the documentation build."""

from __future__ import annotations

import shutil
import subprocess
import sys
from pathlib import Path
from typing import TYPE_CHECKING

import pytest
from markdown_it import MarkdownIt

if TYPE_CHECKING:
    from collections.abc import Iterator

ROOT = Path(__file__).resolve().parents[2]
DOCS = ROOT / "docs"

# Inputs assumed by the short API excerpts. Standalone examples run without this setup.
NETWORK = """from mnt.pyfiction.networks.io import read_network
network = read_network("network.v")
"""
WIRE = """from mnt.pyfiction.sidb import lattice_site, sidb_dot_tag, sidb_layout
from mnt.pyfiction.synthesis import create_id_tt
layout = sidb_layout()
for tag, xs in [(sidb_dot_tag.INPUT, (0, 2)), (sidb_dot_tag.NORMAL, (6, 8, 18)), (sidb_dot_tag.OUTPUT, (12, 14))]:
    for x in xs:
        layout.assign_sidb(lattice_site(x, 0, 0), tag)
spec = [create_id_tt()]
"""
SETUP = {
    ("getting_started.md", "Algorithm Options"): WIRE + NETWORK,
    ("utils/progress.md", "Progress Reporting"): NETWORK,
    ("technology/sidb/simulation/timeouts.md", "Timeouts"): WIRE,
    ("technology/sidb/generators/design_gates.md", "SiDB Gate Designer"): WIRE
    + """from mnt.pyfiction.sidb.generators import design_sidb_gates
skeleton, specification = layout, spec
""",
    ("layouts/io/fgl.md", "Gate-Level Layouts"): """from mnt.pyfiction.layouts import arrangement, hexagonal_gate_layout
from mnt.pyfiction.layouts.io import write_fgl_layout
write_fgl_layout(hexagonal_gate_layout(arrangement.ODD_ROW, (3, 3)), "layout.fgl")
""",
}


def python_examples() -> Iterator[pytest.ParameterSet]:
    """Collect fenced Python examples from the guides.

    Yields:
        The executable source, identified by its page and the opening fence's line number.
    """
    parser = MarkdownIt("commonmark")
    unused = set(SETUP)
    for page in sorted(DOCS.rglob("*.md")):
        relative = page.relative_to(DOCS)
        if page.name == "AGENTS.md" or {"_build", "doxyxml"}.intersection(relative.parts):
            continue
        blocks = parser.parse(page.read_text(encoding="utf-8"))
        section = ""
        for index, block in enumerate(blocks):
            if block.type == "heading_open":
                section = blocks[index + 1].content
            elif block.type == "fence" and block.info.strip() == "python":
                key = (relative.as_posix(), section)
                unused.discard(key)
                assert block.map is not None
                yield pytest.param(SETUP.get(key, "") + block.content, id=f"{relative.as_posix()}:{block.map[0] + 1}")
    assert not unused, f"No Python excerpts found for {sorted(unused)}"


@pytest.mark.parametrize("code", list(python_examples()))
def test_python_example(code: str, tmp_path: Path) -> None:
    """Execute one example in a fresh interpreter and an isolated working directory."""
    (tmp_path / "network.v").write_text(
        "module top(a,b,f); input a,b; output f; assign f = a & b; endmodule\n", encoding="utf-8"
    )
    benchmark = Path("benchmarks/TOY/FA.v")
    if benchmark.as_posix() in code:
        (tmp_path / benchmark.parent).mkdir(parents=True)
        shutil.copyfile(ROOT / benchmark, tmp_path / benchmark)

    script = tmp_path / "example.py"
    script.write_text(code, encoding="utf-8")
    subprocess.run([sys.executable, "-I", "-W", "error", str(script)], cwd=tmp_path, check=True, timeout=120)
