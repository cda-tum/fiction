# Copyright (c) 2018 - 2023 Marcel Walter
# Copyright (c) 2023 - present Chair for Design Automation, Technical University of Munich
# All rights reserved.
#
# SPDX-License-Identifier: MIT
#
# Licensed under the MIT License

"""Export molecular QCA layouts as SVG drawings."""

from collections.abc import Callable

import mnt.pyfiction.mol_qca

def write_mol_qca_layout_svg(
    layout: mnt.pyfiction.mol_qca.mol_qca_layout,
    filename: str,
    *,
    on_progress: Callable[[str, int, int], None] | None = None,
    simple: bool = False,
) -> None:
    """
    Draw a molecular QCA layout as an SVG file, coloring regular cells by clock phase.

    Args:
        layout: Molecular QCA layout to draw.
        filename: Output path, conventionally ending in .svg.
        on_progress: Optional callback receiving (task, completed, total). None disables progress reports.
        simple: Reduce drawing detail for a smaller file. Defaults to False.

    Raises:
        RuntimeError: A cell type cannot be drawn or the output file cannot be created, written, closed, or replaced.
    """
