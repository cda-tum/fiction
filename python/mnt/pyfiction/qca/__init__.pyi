# Copyright (c) 2018 - 2023 Marcel Walter
# Copyright (c) 2023 - present Chair for Design Automation, Technical University of Munich
# All rights reserved.
#
# SPDX-License-Identifier: MIT
#
# Licensed under the MIT License

"""Quantum-dot cellular automata (QCA) layouts, cell roles, and modes."""

import enum
import sys
from typing import Any, overload

import mnt.pyfiction.layouts
from mnt.pyfiction.qca import io as io

if sys.version_info >= (3, 12):
    from typing import override
else:
    from typing_extensions import override

class qca_cell_type(enum.Enum):
    """Role of a cell in a QCA layout."""

    EMPTY = 32
    """Vacant cell position."""

    NORMAL = 120
    """Regular QCA cell."""

    INPUT = 105
    """Primary input cell."""

    OUTPUT = 111
    """Primary output cell."""

    CONST_0 = 48
    """Cell with polarization fixed at logic 0."""

    CONST_1 = 49
    """Cell with polarization fixed at logic 1."""

class qca_cell_mode(enum.Enum):
    """Orientation or layer function of a QCADesigner cell."""

    NORMAL = 0
    """Cell in its standard orientation."""

    ROTATED = 1
    """Cell rotated by 45 degrees."""

    VERTICAL = 2
    """Via connecting the ground and crossing layers."""

    CROSSOVER = 3
    """Cell on a multilayer crossing."""

class qca_layout(mnt.pyfiction.layouts.cartesian_layout):
    """
    A Cartesian grid of QCA cells with an optional crossing layer.

    The ground layer is at z = 0 and the crossing layer at z = 1. Each cell has
    a type and mode. Inputs and outputs can carry names. Tiles group cells into
    clock zones. Use zone coordinates to assign a phase or synchronization delay
    and cell coordinates to query the result. Copies of a layout are independent.
    """

    @overload
    def __init__(self) -> None:
        """
        Create an empty cell grid with four-phase open clocking and one cell per zone.
        """

    @overload
    def __init__(self, extent: mnt.pyfiction.layouts.extent | tuple[int, int] | tuple[int, int, int]) -> None:
        """
        Create a cell grid with four-phase open clocking and one cell per zone.

        Every zone starts at phase zero. Use ``assign_clock_number`` to set individual phases.

        Args:
            extent: Axis counts as an extent or a (width, height) or (width, height, layers) tuple.
                QCA keeps the layer count. iNML keeps zero and maps one or two layers to one.

        Raises:
            IndexError: The layout would have more than two layers.
        """

    @overload
    def __init__(
        self,
        extent: mnt.pyfiction.layouts.extent | tuple[int, int] | tuple[int, int, int],
        clocking_scheme: str = "2DDWave",
        layout_name: str = "",
        tile_size_x: int = 1,
        tile_size_y: int = 1,
    ) -> None:
        """
        Create an empty cell grid with a predefined clocking scheme.

        Args:
            extent: Axis counts as an extent or a (width, height) or (width, height, layers) tuple.
                QCA keeps the layer count. iNML keeps zero and maps one or two layers to one.
            clocking_scheme: Case-insensitive scheme name, optionally ending in 3 or 4 to
                select the phase count. Defaults to 2DDWave for this overload.
            layout_name: Name of the new layout. Defaults to an empty string.
            tile_size_x: Cell columns per clock zone, from 1 to 65535. Defaults to 1.
            tile_size_y: Cell rows per clock zone, from 1 to 65535. Defaults to 1.

        Raises:
            ValueError: The scheme name or phase count is unsupported, or a tile dimension is zero.
            TypeError: A tile dimension is negative or exceeds 65535.
            IndexError: The layout would have more than two layers.
        """

    def get_cell_type(
        self, c: mnt.pyfiction.layouts.coordinate | tuple[int, int] | tuple[int, int, int]
    ) -> qca_cell_type:
        """
        Look up the cell type at a position.

        Args:
            c: Cell coordinate.

        Returns:
            The technology-specific cell type, or EMPTY for a vacant position.
        """

    def is_empty_cell(self, c: mnt.pyfiction.layouts.coordinate | tuple[int, int] | tuple[int, int, int]) -> bool:
        """
        Check a position for occupancy.

        Args:
            c: Cell coordinate.

        Returns:
            True if no cell occupies the position.
        """

    def assign_cell_name(
        self, c: mnt.pyfiction.layouts.coordinate | tuple[int, int] | tuple[int, int, int], n: str
    ) -> None:
        """
        Name a cell.

        Args:
            c: Cell coordinate.
            n: New name. Use an empty string to remove the name.
        """

    def get_cell_name(self, c: mnt.pyfiction.layouts.coordinate | tuple[int, int] | tuple[int, int, int]) -> str:
        """
        Look up a cell name.

        Args:
            c: Cell coordinate.

        Returns:
            The assigned name, or an empty string if unnamed.
        """

    def set_layout_name(self, name: str) -> None:
        """
        Rename the layout.

        Args:
            name: New layout name. Use an empty string to clear it.
        """

    def get_layout_name(self) -> str:
        """Return the layout name, or an empty string if unnamed."""

    def num_cells(self) -> int:
        """Return the number of occupied positions."""

    def is_empty(self) -> bool:
        """Return True if the grid contains no cells."""

    def num_pis(self) -> int:
        """Return the number of primary input cells."""

    def num_pos(self) -> int:
        """Return the number of primary output cells."""

    def is_pi(self, c: mnt.pyfiction.layouts.coordinate | tuple[int, int] | tuple[int, int, int]) -> bool:
        """
        Check for a primary input.

        Args:
            c: Cell coordinate.

        Returns:
            True if the position holds an input cell.
        """

    def is_po(self, c: mnt.pyfiction.layouts.coordinate | tuple[int, int] | tuple[int, int, int]) -> bool:
        """
        Check for a primary output.

        Args:
            c: Cell coordinate.

        Returns:
            True if the position holds an output cell.
        """

    def cells(self) -> list[mnt.pyfiction.layouts.coordinate]:
        """Return a list of all occupied coordinates in unspecified order."""

    def pis(self) -> list[mnt.pyfiction.layouts.coordinate]:
        """Return a list of input cell coordinates in unspecified order."""

    def pos(self) -> list[mnt.pyfiction.layouts.coordinate]:
        """Return a list of output cell coordinates in unspecified order."""

    def bounding_box(self) -> tuple[mnt.pyfiction.layouts.coordinate | None, mnt.pyfiction.layouts.coordinate | None]:
        """
        Find the smallest rectangle covering occupied positions on all layers, including those outside the grid.

        Returns:
            The inclusive minimum and maximum corners at z = 0, or (None, None) for an empty layout.
        """

    @override
    def __copy__(self) -> qca_layout:
        """
        Copy the layout and its contents.

        Returns:
            An independent layout.
        """

    @override
    def __deepcopy__(self, memo: dict[int, Any]) -> qca_layout:
        """
        Copy the layout and its contents.

        Args:
            memo: Dictionary supplied by copy.deepcopy.

        Returns:
            An independent layout.
        """

    @override
    def __eq__(self, arg: object, /) -> bool:
        """
        Compare the two layouts.

        For tile-based clocking, only tile dimensions and the scheme name matter.
        Phase counts, clock overrides, and synchronization delays are ignored.

        Args:
            arg: Layout to compare with this one.

        Returns:
            True if the extent, layout name, cell types, names, modes, and tile clocking match where applicable.
        """

    @override
    def __ne__(self, arg: object, /) -> bool:
        """
        Compare the two layouts.

        For tile-based clocking, only tile dimensions and the scheme name matter.
        Phase counts, clock overrides, and synchronization delays are ignored.

        Args:
            arg: Layout to compare with this one.

        Returns:
            True if the extent, layout name, cell types, names, modes, or tile clocking differ where applicable.
        """

    @override
    def __hash__(self) -> int:
        """
        Hash the layout name and the positions and types of occupied cells.

        Keep the layout unchanged while using it as a dictionary key or set member.
        """

    def get_tile_size_x(self) -> int:
        """Return the width of one clock zone in cells."""

    def set_tile_size_x(self, size: int) -> None:
        """
        Set the width of each clock zone.

        Args:
            size: Number of cell columns per zone, from 1 to 65535.

        Raises:
            ValueError: The width is zero.
            TypeError: The width is negative or exceeds 65535.
        """

    def get_tile_size_y(self) -> int:
        """Return the height of one clock zone in cells."""

    def set_tile_size_y(self, size: int) -> None:
        """
        Set the height of each clock zone.

        Args:
            size: Number of cell rows per zone, from 1 to 65535.

        Raises:
            ValueError: The height is zero.
            TypeError: The height is negative or exceeds 65535.
        """

    def get_clock_zone(
        self, c: mnt.pyfiction.layouts.coordinate | tuple[int, int] | tuple[int, int, int]
    ) -> mnt.pyfiction.layouts.coordinate:
        """
        Locate the clock zone containing a cell.

        Args:
            c: Cell coordinate.

        Returns:
            The zone on layer zero. Divide the column and row by their respective
            tile dimensions and round down, including for negative indices.
        """

    def assign_clock_number(
        self, cz: mnt.pyfiction.layouts.coordinate | tuple[int, int] | tuple[int, int, int], cn: int
    ) -> None:
        """
        Override the phase of a clock zone.

        Args:
            cz: Clock zone coordinate. The layer index is ignored.
            cn: Clock number from 0 to 255, reduced modulo the number of phases.

        Raises:
            TypeError: The clock number is outside the range 0 to 255.
            MemoryError: The clock override cannot be allocated.
        """

    def get_clock_number(self, c: mnt.pyfiction.layouts.coordinate | tuple[int, int] | tuple[int, int, int]) -> int:
        """
        Look up the clock phase at a cell.

        Args:
            c: Cell coordinate.

        Returns:
            The clock number of the zone containing the cell.
        """

    def num_clocks(self) -> int:
        """Return the number of clock phases per cycle, either 3 or 4."""

    def is_regularly_clocked(self) -> bool:
        """
        Return True if the scheme is regular and no clock numbers have been overridden.
        """

    def is_clocking_scheme(self, name: str) -> bool:
        """
        Check the active clocking scheme by name.

        Args:
            name: Exact uppercase scheme name without a phase suffix, such as ``2DDWAVE``.

        Returns:
            True if the active scheme has this name.
        """

    def get_clocking_scheme_name(self) -> str:
        """
        Return the uppercase scheme name without a phase suffix, such as ``2DDWAVE`` or ``USE``.

        Raises:
            MemoryError: The clocking scheme cannot be copied.
        """

    def replace_clocking_scheme(self, name: str) -> None:
        """
        Apply a predefined clocking scheme and discard clock number overrides.

        Any synchronization elements stay in place.

        Args:
            name: Case-insensitive scheme name. Append 3 or 4 to select a supported
                phase count. BANCS defaults to 3 phases and other schemes to 4.
                ``2DDWAVEHEX`` selects ``2DDWAVE`` on a cell grid.

        Raises:
            ValueError: The scheme name or requested phase count is unsupported.
            MemoryError: The new scheme cannot be allocated.
        """

    def assign_cell_type(
        self, c: mnt.pyfiction.layouts.coordinate | tuple[int, int] | tuple[int, int, int], ct: qca_cell_type
    ) -> None:
        """
        Place or remove a QCA cell.

        Args:
            c: Cell coordinate.
            ct: New cell type. Use qca_cell_type.EMPTY to remove the cell, its name, and its mode.
        """

    def assign_cell_mode(
        self, c: mnt.pyfiction.layouts.coordinate | tuple[int, int] | tuple[int, int, int], m: qca_cell_mode
    ) -> None:
        """
        Set the mode at a cell position.

        Args:
            c: Cell coordinate.
            m: New cell mode. Use qca_cell_mode.NORMAL to clear a stored mode.
        """

    def get_cell_mode(
        self, c: mnt.pyfiction.layouts.coordinate | tuple[int, int] | tuple[int, int, int]
    ) -> qca_cell_mode:
        """
        Look up a QCA cell mode.

        Args:
            c: Cell coordinate.

        Returns:
            The assigned mode, or qca_cell_mode.NORMAL if none was assigned.
        """

    def assign_synchronization_element(
        self, cz: mnt.pyfiction.layouts.coordinate | tuple[int, int] | tuple[int, int, int], se: int
    ) -> None:
        """
        Extend the Hold phase of a clock zone.

        Args:
            cz: Zone coordinate. The layer index is ignored.
            se: Additional full clock cycles from 0 to 255. Zero removes the synchronization element.

        Raises:
            TypeError: The delay is outside the range 0 to 255.
            MemoryError: The synchronization element cannot be allocated.
        """

    def is_synchronization_element(
        self, c: mnt.pyfiction.layouts.coordinate | tuple[int, int] | tuple[int, int, int]
    ) -> bool:
        """
        Check the clock zone containing a cell.

        Args:
            c: Cell coordinate.

        Returns:
            True if the zone has a nonzero Hold extension.
        """

    def get_synchronization_element(
        self, c: mnt.pyfiction.layouts.coordinate | tuple[int, int] | tuple[int, int, int]
    ) -> int:
        """
        Look up the Hold extension for the clock zone containing a cell.

        Args:
            c: Cell coordinate.

        Returns:
            The number of extra clock cycles, or zero for a zone without a synchronization element.
        """

    def num_se(self) -> int:
        """Return the number of clock zones with a nonzero Hold extension."""
