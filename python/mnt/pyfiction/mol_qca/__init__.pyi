# Copyright (c) 2018 - 2023 Marcel Walter
# Copyright (c) 2023 - present Chair for Design Automation, Technical University of Munich
# All rights reserved.
#
# SPDX-License-Identifier: MIT
#
# Licensed under the MIT License

"""Molecular QCA layouts and cell-specific clock phases."""

import enum
import sys
from typing import Any, overload

import mnt.pyfiction.layouts
from mnt.pyfiction.mol_qca import io as io

if sys.version_info >= (3, 12):
    from typing import override
else:
    from typing_extensions import override

class mol_qca_cell_type(enum.Enum):
    """
    Role and clock phase of a molecular QCA cell.

    ``NORMAL1`` through ``NORMAL4`` select phases 0 through 3 for individual
    cells, as used by SCERPA and by SIM(7) gates with multiple phases per tile.
    """

    EMPTY = 32
    """Vacant cell position."""

    NORMAL1 = 97
    """Regular cell in clock phase 0."""

    NORMAL2 = 98
    """Regular cell in clock phase 1."""

    NORMAL3 = 99
    """Regular cell in clock phase 2."""

    NORMAL4 = 100
    """Regular cell in clock phase 3."""

    INPUT = 105
    """Primary input cell."""

    OUTPUT = 111
    """Primary output cell."""

    CONST_0 = 48
    """Cell with polarization fixed at logic 0."""

    CONST_1 = 49
    """Cell with polarization fixed at logic 1."""

def mol_qca_clock_number(ct: mol_qca_cell_type) -> int:
    """
    Decode the clock phase of a molecular QCA cell.

    Args:
        ct: Cell type to inspect.

    Returns:
        The phase from 0 to 3 for NORMAL1 through NORMAL4, or 0 for other types.
    """

class mol_qca_layout(mnt.pyfiction.layouts.cartesian_layout):
    """
    A planar molecular QCA grid where each regular cell type specifies its clock phase.

    Inputs and outputs can carry names. Crossings are coplanar. The grid has
    no cell modes or tile-based clocking. Construction preserves a layer count
    of zero. Requesting one or two layers creates a single layer. Copies of a
    layout are independent.
    """

    @overload
    def __init__(self) -> None:
        """Create a molecular QCA layout with all dimensions set to zero."""

    @overload
    def __init__(
        self, extent: mnt.pyfiction.layouts.extent | tuple[int, int] | tuple[int, int, int], layout_name: str = ""
    ) -> None:
        """
        Create an empty molecular QCA grid.

        Args:
            extent: Axis counts as an extent or a (width, height) or (width, height, layers) tuple.
            layout_name: Name of the layout. Defaults to an empty string.

        Raises:
            IndexError: The layout would have more than two layers.
        """

    def get_cell_type(
        self, c: mnt.pyfiction.layouts.coordinate | tuple[int, int] | tuple[int, int, int]
    ) -> mol_qca_cell_type:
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
    def __copy__(self) -> mol_qca_layout:
        """
        Copy the layout and its contents.

        Returns:
            An independent layout.
        """

    @override
    def __deepcopy__(self, memo: dict[int, Any]) -> mol_qca_layout:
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

    def assign_cell_type(
        self, c: mnt.pyfiction.layouts.coordinate | tuple[int, int] | tuple[int, int, int], ct: mol_qca_cell_type
    ) -> None:
        """
        Place or remove a molecular QCA cell.

        Args:
            c: Cell coordinate.
            ct: New cell type. Use mol_qca_cell_type.EMPTY to remove the cell and its name.
        """
