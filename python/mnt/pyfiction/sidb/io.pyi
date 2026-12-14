# Copyright (c) 2018 - 2023 Marcel Walter
# Copyright (c) 2023 - present Chair for Design Automation, Technical University of Munich
# All rights reserved.
#
# SPDX-License-Identifier: MIT
#
# Licensed under the MIT License

"""Read, write, and render SiDB layouts and surface defects."""

import enum
from collections.abc import Callable
from typing import overload

import mnt.pyfiction.sidb

def write_sqd_layout(
    layout: mnt.pyfiction.sidb.sidb_layout, filename: str, on_progress: Callable[[str, int, int], None] | None = None
) -> None:
    """
    Save the lattice, tagged SiDBs, and surface defects in SiQAD's SQD format.

    With a callback, the writer takes a snapshot before the first report.
    Callback changes to the layout cannot affect that snapshot. Without a
    callback, keep the layout unchanged until the export finishes.

    Exceptions from the initial report and progress updates propagate to
    the caller. Exceptions from the final cleanup report are ignored.

    Args:
        layout: Layout to export.
        filename: Destination file path.
        on_progress: Optional callable receiving ``(task, completed, total)``.
            Counts include both SiDBs and defects.

    Raises:
        ValueError: If a lattice component is nonfinite or a charged defect
            has a negative or nonfinite material parameter. The destination
            remains unchanged.
        RuntimeError: If the file cannot be created, written, closed, or replaced.
    """

class sqd_parsing_error(RuntimeError):
    """The SQD file contains invalid SiQAD data."""

def read_sqd_layout(filename: str, layout_name: str = "") -> mnt.pyfiction.sidb.sidb_layout:
    """
    Load a SiQAD design from an SQD file.

    Args:
        filename: Path to the SQD file.
        layout_name: Name to assign to the layout. Defaults to an empty string.

    Returns:
        An SiDB layout with the file's lattice geometry, tagged dots, and defects.

    Raises:
        sqd_parsing_error: If the SQD data is malformed or a lattice specified
            only by name is unknown.
        RuntimeError: If the file cannot be opened.
    """

class unsupported_defect_index_exception(ValueError):
    """A defect index lies outside the supported range of 0 through 10."""

class missing_position_exception(ValueError):
    """A row of the defect matrix is shorter than a preceding row."""

def read_surface_defects(filename: str, layout_name: str = "") -> mnt.pyfiction.sidb.sidb_layout:
    """
    Read a surface defect matrix from a text file.

    Each bracketed row contains whitespace-separated indices from 0 to 10.
    Zero marks a defect-free site. Column ``x`` of row ``y`` maps to
    ``site_at_row(x, y)``, counting from zero. Rows with negative or
    nonnumeric entries are skipped without advancing the row number.

    Args:
        filename: Path to the matrix file.
        layout_name: Name to assign to the layout. Defaults to an empty string.

    Returns:
        An H-Si(100)-2x1 layout containing the defects and no SiDBs.

    Raises:
        unsupported_defect_index_exception: If an index exceeds 10.
        missing_position_exception: If a row is shorter than an earlier row.
        RuntimeError: If the file cannot be opened.
    """

class color_mode(enum.Enum):
    """Background and dot palette for SVG output."""

    LIGHT = 1
    """Use a light background."""

    DARK = 0
    """Use a dark background."""

class sidb_lattice_mode(enum.Enum):
    """Visibility of lattice points in the SVG."""

    SHOW_LATTICE = 1
    """Draw lattice points beneath the SiDBs."""

    HIDE_LATTICE = 0
    """Draw the SiDBs without the underlying lattice."""

@overload
def write_sidb_layout_svg(
    layout: mnt.pyfiction.sidb.sidb_layout,
    filename: str,
    *,
    on_progress: Callable[[str, int, int], None] | None = None,
    lattice_point_size: float = 0.3,
    sidb_size: float = 0.9,
    sidb_border_width: float = 0.3,
    color_background: color_mode = ...,
    lattice_mode: sidb_lattice_mode = ...,
) -> None:
    """
    Write a drawing of the SiDBs at their physical positions to an SVG file.

    Args:
        layout: Layout to draw.
        filename: Destination file path.
        on_progress: Optional callable receiving ``(task, completed, total)``.
            Keep the layout unchanged while rendering.
        lattice_point_size: Radius of each lattice point in SVG units.
        sidb_size: Radius of each SiDB in SVG units.
        sidb_border_width: Stroke width of the SiDB outlines in SVG units.
        color_background: Background palette. Defaults to ``color_mode.DARK``.
        lattice_mode: Whether to draw the lattice. Defaults to
            ``sidb_lattice_mode.SHOW_LATTICE``.

    Raises:
        IndexError: If padding exceeds the lattice coordinate range.
        RuntimeError: If the file cannot be created, written, closed, or replaced.
    """

@overload
def write_sidb_layout_svg(
    layout: mnt.pyfiction.sidb.sidb_layout,
    charge_distribution: mnt.pyfiction.sidb.charge_distribution,
    filename: str,
    *,
    on_progress: Callable[[str, int, int], None] | None = None,
    lattice_point_size: float = 0.3,
    sidb_size: float = 0.9,
    sidb_border_width: float = 0.3,
    color_background: color_mode = ...,
    lattice_mode: sidb_lattice_mode = ...,
) -> None:
    """
    Write an SVG file with SiDBs colored by charge and neutral sites hollow.

    Args:
        layout: Layout to draw.
        charge_distribution: Charge states on the layout's SiDB sites.
        filename: Destination file path.
        on_progress: Optional callable receiving ``(task, completed, total)``.
            Keep the layout unchanged while rendering.
        lattice_point_size: Radius of each lattice point in SVG units.
        sidb_size: Radius of each SiDB in SVG units.
        sidb_border_width: Stroke width of the SiDB outlines in SVG units.
        color_background: Background palette. Defaults to ``color_mode.DARK``.
        lattice_mode: Whether to draw the lattice. Defaults to
            ``sidb_lattice_mode.SHOW_LATTICE``.

    Raises:
        ValueError: If the charge distribution covers different SiDB sites.
        IndexError: If padding exceeds the lattice coordinate range.
        RuntimeError: If the file cannot be created, written, closed, or replaced.
    """

@overload
def write_sidb_layout_svg_to_string(
    layout: mnt.pyfiction.sidb.sidb_layout,
    *,
    on_progress: Callable[[str, int, int], None] | None = None,
    lattice_point_size: float = 0.3,
    sidb_size: float = 0.9,
    sidb_border_width: float = 0.3,
    color_background: color_mode = ...,
    lattice_mode: sidb_lattice_mode = ...,
) -> str:
    """
    Render the SiDBs at their physical positions as SVG text.

    Args:
        layout: Layout to draw.
        on_progress: Optional callable receiving ``(task, completed, total)``.
            Keep the layout unchanged while rendering.
        lattice_point_size: Radius of each lattice point in SVG units.
        sidb_size: Radius of each SiDB in SVG units.
        sidb_border_width: Stroke width of the SiDB outlines in SVG units.
        color_background: Background palette. Defaults to ``color_mode.DARK``.
        lattice_mode: Whether to draw the lattice. Defaults to
            ``sidb_lattice_mode.SHOW_LATTICE``.

    Returns:
        The complete SVG document as a string.

    Raises:
        IndexError: If padding exceeds the lattice coordinate range.
    """

@overload
def write_sidb_layout_svg_to_string(
    layout: mnt.pyfiction.sidb.sidb_layout,
    charge_distribution: mnt.pyfiction.sidb.charge_distribution,
    *,
    on_progress: Callable[[str, int, int], None] | None = None,
    lattice_point_size: float = 0.3,
    sidb_size: float = 0.9,
    sidb_border_width: float = 0.3,
    color_background: color_mode = ...,
    lattice_mode: sidb_lattice_mode = ...,
) -> str:
    """
    Render the SiDB charge distribution as SVG text.

    Args:
        layout: Layout to draw.
        charge_distribution: Charge states on the layout's SiDB sites.
        on_progress: Optional callable receiving ``(task, completed, total)``.
            Keep the layout unchanged while rendering.
        lattice_point_size: Radius of each lattice point in SVG units.
        sidb_size: Radius of each SiDB in SVG units.
        sidb_border_width: Stroke width of the SiDB outlines in SVG units.
        color_background: Background palette. Defaults to ``color_mode.DARK``.
        lattice_mode: Whether to draw the lattice. Defaults to
            ``sidb_lattice_mode.SHOW_LATTICE``.

    Returns:
        An SVG string with SiDBs colored by charge and neutral sites hollow.

    Raises:
        ValueError: If the charge distribution covers different SiDB sites.
        IndexError: If padding exceeds the lattice coordinate range.
    """

def print_sidb_layout(
    layout: mnt.pyfiction.sidb.sidb_layout,
    charge_distribution: mnt.pyfiction.sidb.charge_distribution | None = None,
    lat_color: bool = True,
    crop_layout: bool = False,
    draw_lattice: bool = True,
) -> str:
    """
    Render the SiDB layout as a string for terminal display.

    The diagram separates H-Si(100)-2x1 dimer rows with blank lines and
    indents alternate H-Si(111)-1x1 rows. Rendering visits every site in
    the bounding box, even for sparse layouts.

    Args:
        layout: Layout to draw.
        charge_distribution: Charge states on the same SiDB sites. Charged
            dots appear filled and neutral dots hollow. Leave as None to
            show dot roles instead.
        lat_color: Include terminal color codes. Defaults to True.
        crop_layout: If True, pad the bounding box by two columns and one
            unit cell and include complete dimer rows. Defaults to False.
        draw_lattice: Show empty sites as dots. Defaults to True.

    Returns:
        A multiline diagram, or an empty-layout message for a bare surface.

    Raises:
        ValueError: If the charge distribution covers different SiDB sites.
        IndexError: If padding extends beyond the lattice coordinate range.
    """
