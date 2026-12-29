# Copyright (c) 2018 - 2023 Marcel Walter
# Copyright (c) 2023 - present Chair for Design Automation, Technical University of Munich
# All rights reserved.
#
# SPDX-License-Identifier: MIT
#
# Licensed under the MIT License

"""Read, write, and draw gate-level layouts."""

from collections.abc import Callable
from typing import overload

import mnt.pyfiction.layouts

@overload
def write_dot_layout(
    layout: mnt.pyfiction.layouts.cartesian_gate_layout,
    filename: str,
    clock_colors: bool = False,
    indexes: bool = False,
    on_progress: Callable[[str, int, int], None] | None = None,
) -> None: ...
@overload
def write_dot_layout(
    layout: mnt.pyfiction.layouts.shifted_cartesian_gate_layout,
    filename: str,
    clock_colors: bool = False,
    indexes: bool = False,
    on_progress: Callable[[str, int, int], None] | None = None,
) -> None: ...
@overload
def write_dot_layout(
    layout: mnt.pyfiction.layouts.hexagonal_gate_layout,
    filename: str,
    clock_colors: bool = False,
    indexes: bool = False,
    on_progress: Callable[[str, int, int], None] | None = None,
) -> None:
    """
    Draw a gate layout in Graphviz DOT format using quoted terminal names.

    The writer reads the layout directly. Keep it unchanged in progress callbacks
    and other threads until this call returns.

    Args:
        layout: Gate layout to draw.
        filename: Path to the DOT file.
        clock_colors: If True, color tiles by clock number. Defaults to False for coloring by gate type.
        indexes: If True, label tiles with object indices. Defaults to False.
        on_progress: Optional callback receiving (task, completed, total). None disables progress reports.

    Raises:
        RuntimeError: The output file cannot be created, written, closed, or replaced.
    """

@overload
def write_fgl_layout(
    layout: mnt.pyfiction.layouts.cartesian_gate_layout,
    filename: str,
    on_progress: Callable[[str, int, int], None] | None = None,
) -> None: ...
@overload
def write_fgl_layout(
    layout: mnt.pyfiction.layouts.shifted_cartesian_gate_layout,
    filename: str,
    on_progress: Callable[[str, int, int], None] | None = None,
) -> None: ...
@overload
def write_fgl_layout(
    layout: mnt.pyfiction.layouts.hexagonal_gate_layout,
    filename: str,
    on_progress: Callable[[str, int, int], None] | None = None,
) -> None:
    """
    Write a finished gate layout in FGL version 2 with dimension counts and declared terminal order.

    The file includes all placed objects, even those that do not drive an output.
    It preserves source indices, clock overrides, synchronization elements, explicit
    routing restrictions, and whitespace in names.

    Args:
        layout: Gate layout to save.
        filename: Output path, conventionally ending in .fgl.
        on_progress: Optional callback receiving (task, completed, total). None disables progress reports.

    Raises:
        ValueError: The layout is incomplete, cyclic, physically invalid, uses an unsupported clocking scheme,
            or includes a name that is invalid UTF-8 or XML 1.0 text.
        RuntimeError: The output file cannot be created, written, closed, or replaced.
    """

class fgl_parsing_error(RuntimeError):
    """
    The FGL input is invalid or incompatible with the requested layout type.
    """

@overload
def read_fgl_layout(
    filename: str, layout_name: str = "", *, layout_type: type[mnt.pyfiction.layouts.cartesian_gate_layout] = ...
) -> mnt.pyfiction.layouts.cartesian_gate_layout: ...
@overload
def read_fgl_layout(
    filename: str, layout_name: str = "", *, layout_type: type[mnt.pyfiction.layouts.shifted_cartesian_gate_layout]
) -> mnt.pyfiction.layouts.shifted_cartesian_gate_layout: ...
@overload
def read_fgl_layout(
    filename: str, layout_name: str = "", *, layout_type: type[mnt.pyfiction.layouts.hexagonal_gate_layout]
) -> mnt.pyfiction.layouts.hexagonal_gate_layout: ...
@overload
def read_fgl_layout(
    filename: str,
    layout_name: str = "",
    *,
    layout_type: type[
        mnt.pyfiction.layouts.cartesian_gate_layout
        | mnt.pyfiction.layouts.shifted_cartesian_gate_layout
        | mnt.pyfiction.layouts.hexagonal_gate_layout
    ],
) -> (
    mnt.pyfiction.layouts.cartesian_gate_layout
    | mnt.pyfiction.layouts.shifted_cartesian_gate_layout
    | mnt.pyfiction.layouts.hexagonal_gate_layout
):
    """
    Read a gate layout from an FGL file.

    The reader accepts legacy maximum indices and version 2 dimension counts.
    Version 2 preserves terminal order and explicit routing restrictions and
    requires a complete, acyclic, physically valid layout.

    Args:
        filename: Path to the input file.
        layout_name: Fallback name if the file omits one. Defaults to an empty string.
            Version 2 names must be valid UTF-8 XML 1.0 text.
        layout_type: Gate layout class to construct, passed by keyword. Defaults to cartesian_gate_layout.

    Returns:
        A new instance of the selected gate layout class.

    Raises:
        fgl_parsing_error: The file is malformed, the topology does not match layout_type,
            or the version 2 layout fails validation.
        RuntimeError: The filename contains a NUL byte or the file cannot be opened.
        TypeError: The requested layout type is not a registered gate layout class.
    """
