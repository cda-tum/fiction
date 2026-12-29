# Copyright (c) 2018 - 2023 Marcel Walter
# Copyright (c) 2023 - present Chair for Design Automation, Technical University of Munich
# All rights reserved.
#
# SPDX-License-Identifier: MIT
#
# Licensed under the MIT License

"""In-plane nanomagnet logic (iNML) layouts and magnet types."""

import enum
import sys
from typing import Any, overload

import mnt.pyfiction.layouts
from mnt.pyfiction.inml import io as io

if sys.version_info >= (3, 12):
    from typing import override
else:
    from typing_extensions import override

class inml_magnet_type(enum.Enum):
    """Role or shape of an iNML magnet."""

    EMPTY = 32
    """Vacant magnet position."""

    NORMAL = 120
    """Regular nanomagnet."""

    INPUT = 105
    """Primary input magnet."""

    OUTPUT = 111
    """Primary output magnet."""

    SLANTED_EDGE_UP_MAGNET = 117
    """Magnet with a slanted upper edge."""

    SLANTED_EDGE_DOWN_MAGNET = 100
    """Magnet with a slanted lower edge."""

    INVERTER_MAGNET = 110
    """Magnet that inverts the signal."""

    CROSSWIRE_MAGNET = 99
    """Magnet used in a coplanar wire crossing."""

    FANOUT_COUPLER_MAGNET = 102
    """Coupling magnet that distributes a signal to multiple wires."""

class inml_layout(mnt.pyfiction.layouts.cartesian_layout):
    """
    A planar grid of in-plane nanomagnets with tile-based clocking and coplanar crossings.

    Clock zones group magnets into tiles. Inputs and outputs can carry names.
    Cross-wire magnets connect paths on the same layer. Construction preserves
    a layer count of zero. Requesting one or two layers creates a single layer.
    Copies of a layout are independent.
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
    ) -> inml_magnet_type:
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
    def __copy__(self) -> inml_layout:
        """
        Copy the layout and its contents.

        Returns:
            An independent layout.
        """

    @override
    def __deepcopy__(self, memo: dict[int, Any]) -> inml_layout:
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
        self, c: mnt.pyfiction.layouts.coordinate | tuple[int, int] | tuple[int, int, int], ct: inml_magnet_type
    ) -> None:
        """
        Place or remove an iNML magnet.

        Args:
            c: Magnet coordinate.
            ct: New magnet type. Use inml_magnet_type.EMPTY to remove the magnet and its name.
        """
