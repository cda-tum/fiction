# Copyright (c) 2018 - 2023 Marcel Walter
# Copyright (c) 2023 - present Chair for Design Automation, Technical University of Munich
# All rights reserved.
#
# SPDX-License-Identifier: MIT
#
# Licensed under the MIT License

"""Export QCA layouts to QCADesigner and SVG files."""

from collections.abc import Callable

import mnt.pyfiction.qca

def write_qca_layout(
    layout: mnt.pyfiction.qca.qca_layout,
    filename: str,
    *,
    on_progress: Callable[[str, int, int], None] | None = None,
    create_inter_layer_via_cells: bool = True,
) -> None:
    """
    Export a QCA layout for QCADesigner.

    Cells outside the layout bounds are skipped. Within each layer, cells are
    written in row order, then by column.

    Args:
        layout: QCA layout to save.
        filename: Output path, conventionally ending in .qca.
        on_progress: Optional callback receiving (task, completed, total). None disables progress reports.
        create_inter_layer_via_cells: Insert via cells between layers. Defaults to True.

    Raises:
        ValueError: The layout name or a serialized cell name contains a line break or null byte.
        RuntimeError: The output file cannot be created, written, closed, or replaced.
    """

def write_qca_layout_svg(
    layout: mnt.pyfiction.qca.qca_layout,
    filename: str,
    *,
    on_progress: Callable[[str, int, int], None] | None = None,
    simple: bool = False,
) -> None:
    """
    Draw a QCA layout as an SVG file using QCADesigner colors.

    The drawing supports individual cells and clock zones of 5 by 5 cells.
    It skips cells outside the layout bounds and draws lower layers first.

    Args:
        layout: QCA layout to draw.
        filename: Output path, conventionally ending in .svg.
        on_progress: Optional callback receiving (task, completed, total). None disables progress reports.
        simple: Reduce drawing detail for a smaller file. Defaults to False.

    Raises:
        RuntimeError: A cell type cannot be drawn or the output file cannot be created, written, closed, or replaced.
    """
