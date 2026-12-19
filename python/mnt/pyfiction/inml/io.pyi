# Copyright (c) 2018 - 2023 Marcel Walter
# Copyright (c) 2023 - present Chair for Design Automation, Technical University of Munich
# All rights reserved.
#
# SPDX-License-Identifier: MIT
#
# Licensed under the MIT License

"""Export iNML components in QCC format."""

from collections.abc import Callable

import mnt.pyfiction.inml

def write_qcc_layout(
    layout: mnt.pyfiction.inml.inml_layout,
    filename: str,
    *,
    on_progress: Callable[[str, int, int], None] | None = None,
    use_filename_as_component_name: bool = False,
) -> None:
    """
    Export an iNML component for ToPoliNano and MagCAD.

    Args:
        layout: iNML layout to save. Inputs must be in the leftmost occupied column.
            Counting from that column as zero, outputs must be in column
            ``max(0, layout.width() - 1)``.
        filename: Output path, conventionally ending in .qcc.
        on_progress: Optional callback receiving (task, completed, total). None disables progress reports.
        use_filename_as_component_name: Use the filename stem as the component name.
            Defaults to False, which uses the layout name.

    Raises:
        ValueError: A pin lies outside its designated horizontal border or a component or pin name
            contains invalid XML 1.0 text.
        RuntimeError: The output file cannot be created, written, closed, or replaced.
    """
