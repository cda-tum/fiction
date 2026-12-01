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
    ("getting_started.md", 1): WIRE + NETWORK,
    ("utils/progress.md", 0): NETWORK,
    ("utils/progress.md", 1): NETWORK,
    ("technology/sidb/simulation/timeouts.md", 0): WIRE,
    ("technology/sidb/generators/design_gates.md", 0): WIRE
    + """from mnt.pyfiction.sidb.generators import design_sidb_gates
skeleton, specification = layout, spec
""",
    ("layouts/io/fgl.md", 0): """from mnt.pyfiction.layouts import arrangement, hexagonal_gate_layout
from mnt.pyfiction.layouts.io import write_fgl_layout
write_fgl_layout(hexagonal_gate_layout(arrangement.ODD_ROW, (3, 3)), "layout.fgl")
""",
}


def python_examples() -> Iterator[pytest.ParameterSet]:
    """Collect fenced Python examples from the guides.

    Yields:
        The page, block index, and source, identified by the opening fence's line number.
    """
    parser = MarkdownIt("commonmark")
    for page in sorted(DOCS.rglob("*.md")):
        relative = page.relative_to(DOCS)
        if page.name == "AGENTS.md" or {"_build", "doxyxml"}.intersection(relative.parts):
            continue
        blocks = parser.parse(page.read_text(encoding="utf-8"))
        examples = (block for block in blocks if block.type == "fence" and block.info.strip() == "python")
        for index, block in enumerate(examples):
            assert block.map is not None
            yield pytest.param(
                relative.as_posix(), index, block.content, id=f"{relative.as_posix()}:{block.map[0] + 1}"
            )


@pytest.mark.parametrize(("page", "index", "code"), list(python_examples()))
def test_python_example(page: str, index: int, code: str, tmp_path: Path) -> None:
    """Execute one example in a fresh interpreter and an isolated working directory."""
    (tmp_path / "network.v").write_text(
        "module top(a,b,f); input a,b; output f; assign f = a & b; endmodule\n", encoding="utf-8"
    )
    if page == "physical_design/plane.md":
        benchmark = Path("benchmarks/TOY/FA.v")
        (tmp_path / benchmark.parent).mkdir(parents=True)
        shutil.copyfile(ROOT / benchmark, tmp_path / benchmark)

    script = tmp_path / "example.py"
    script.write_text(SETUP.get((page, index), "") + code, encoding="utf-8")
    subprocess.run([sys.executable, str(script)], cwd=tmp_path, check=True, timeout=120)
