# Copyright (c) 2018 - 2023 Marcel Walter
# Copyright (c) 2023 - present Chair for Design Automation, Technical University of Munich
# All rights reserved.
#
# SPDX-License-Identifier: MIT
#
# Licensed under the MIT License

"""Write cell layouts in QLL format for ToPoliNano and MagCAD."""

from collections.abc import Callable
from typing import overload

import mnt.pyfiction.inml
import mnt.pyfiction.mol_qca
import mnt.pyfiction.qca

@overload
def write_qll_layout(
    layout: mnt.pyfiction.qca.qca_layout, filename: str, on_progress: Callable[[str, int, int], None] | None = None
) -> None: ...
@overload
def write_qll_layout(
    layout: mnt.pyfiction.inml.inml_layout, filename: str, on_progress: Callable[[str, int, int], None] | None = None
) -> None: ...
@overload
def write_qll_layout(
    layout: mnt.pyfiction.mol_qca.mol_qca_layout,
    filename: str,
    on_progress: Callable[[str, int, int], None] | None = None,
) -> None:
    """
    Write a QLL file for ToPoliNano, MagCAD, or the molQCA simulator SCERPA.

    Args:
        layout: QCA, molQCA, or iNML layout to save. For iNML, inputs must be in the
            leftmost occupied column. Counting from that column as zero, outputs
            must be in column ``max(0, layout.width() - 1)``.
        filename: Output path, conventionally ending in .qll.
        on_progress: Optional callback receiving (task, completed, total). None disables progress reports.

    Raises:
        ValueError: An iNML pin is on the wrong border or a pin name contains invalid XML 1.0 text.
        RuntimeError: The output file cannot be created, written, closed, or replaced.
    """
