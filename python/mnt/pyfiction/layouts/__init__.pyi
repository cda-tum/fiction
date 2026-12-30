# Copyright (c) 2018 - 2023 Marcel Walter
# Copyright (c) 2023 - present Chair for Design Automation, Technical University of Munich
# All rights reserved.
#
# SPDX-License-Identifier: MIT
#
# Licensed under the MIT License

"""Coordinates, grid topologies, clocking, and gate-level layouts."""

import builtins
import enum
import sys
from collections.abc import Sequence
from typing import Any, overload

import mnt.pyfiction.inml
import mnt.pyfiction.mol_qca
import mnt.pyfiction.qca
import mnt.pyfiction.synthesis
from mnt.pyfiction.layouts import io as io

if sys.version_info >= (3, 12):
    from typing import override
else:
    from typing_extensions import override

class coordinate:
    """
    A mutable position with signed 32-bit column, row, and layer indices.

    Coordinates sort by z, then y, then x. For equality and hashing, a coordinate
    uses (x, y) on layer zero and (x, y, z) on every other layer. An explicit
    (x, y, 0) tuple is a distinct key. Convert it with coordinate((x, y, 0))
    to compare positions. Ordering comparisons treat (x, y, 0) and (x, y)
    as the same position.
    Keep the axes fixed while using a coordinate as a dictionary key or set member.
    """

    @overload
    def __init__(self) -> None:
        """Create the origin (0, 0, 0)."""

    @overload
    def __init__(self, x: int, y: int, z: int = 0) -> None:
        """
        Create a coordinate from integer indices.

        Args:
            x: Column index.
            y: Row index.
            z: Layer index. Defaults to 0.

        Raises:
            TypeError: An axis is outside the signed 64-bit range.
            OverflowError: A signed 64-bit axis does not fit in 32 signed bits.
        """

    @overload
    def __init__(self, c: coordinate) -> None:
        """
        Copy a coordinate.

        Args:
            c: Coordinate whose axis values to copy.
        """

    @overload
    def __init__(self, tuple_repr: tuple[int, int] | tuple[int, int, int]) -> None:
        """
        Create a coordinate from a tuple.

        Args:
            tuple_repr: An (x, y) or (x, y, z) tuple. Omitting z selects layer zero.

        Raises:
            RuntimeError: The tuple has the wrong length or an axis does not fit
                in 64 signed bits.
            OverflowError: A signed 64-bit axis does not fit in 32 signed bits.
        """

    @property
    def x(self) -> int:
        """
        Column index, increasing to the east.

        Raises:
            TypeError: An axis is outside the signed 64-bit range.
            OverflowError: A signed 64-bit axis does not fit in 32 signed bits.
        """

    @x.setter
    def x(self, arg: int, /) -> None: ...
    @property
    def y(self) -> int:
        """
        Row index, increasing to the south.

        Raises:
            TypeError: An axis is outside the signed 64-bit range.
            OverflowError: A signed 64-bit axis does not fit in 32 signed bits.
        """

    @y.setter
    def y(self, arg: int, /) -> None: ...
    @property
    def z(self) -> int:
        """
        Layer index, increasing upwards.

        Raises:
            TypeError: An axis is outside the signed 64-bit range.
            OverflowError: A signed 64-bit axis does not fit in 32 signed bits.
        """

    @z.setter
    def z(self, arg: int, /) -> None: ...
    @override
    def __eq__(self, other: object) -> bool:
        """
        Compare coordinate keys for equality.

        Args:
            other: Coordinate or tuple to compare with this one.

        Returns:
            True if all axes match or the tuple equals this coordinate's key.
        """

    @override
    def __ne__(self, other: object) -> bool:
        """
        Compare coordinate keys for inequality.

        Args:
            other: Coordinate or tuple to compare with this one.

        Returns:
            True if the keys differ.
        """

    def __lt__(self, other: coordinate | tuple[int, int] | tuple[int, int, int]) -> bool:
        """
        Compare positions in layer, row, column order.

        Args:
            other: Coordinate or tuple to compare as a position.

        Returns:
            True if this position precedes the other.
        """

    def __gt__(self, other: coordinate | tuple[int, int] | tuple[int, int, int]) -> bool:
        """
        Compare positions in layer, row, column order.

        Args:
            other: Coordinate or tuple to compare as a position.

        Returns:
            True if this position follows the other.
        """

    def __le__(self, other: coordinate | tuple[int, int] | tuple[int, int, int]) -> bool:
        """
        Compare positions in layer, row, column order.

        Args:
            other: Coordinate or tuple to compare as a position.

        Returns:
            True if this position sorts before or ties with the other.
        """

    def __ge__(self, other: coordinate | tuple[int, int] | tuple[int, int, int]) -> bool:
        """
        Compare positions in layer, row, column order.

        Args:
            other: Coordinate or tuple to compare as a position.

        Returns:
            True if this position sorts after or ties with the other.
        """

    @override
    def __hash__(self) -> int:
        """Return the hash of (x, y) on layer zero or (x, y, z) elsewhere."""

class extent:
    """
    Dimensions of a grid, measured in counts starting at the origin.

    Each size can range from 0 through ``2**31``. A layout accepts at most two layers.
    """

    @overload
    def __init__(self) -> None:
        """Set all three counts to zero."""

    @overload
    def __init__(self, width: int, height: int, layers: int = 1) -> None:
        """
        Set the grid dimensions.

        Args:
            width: Number of columns.
            height: Number of rows.
            layers: Number of layers. Defaults to 1.

        Raises:
            TypeError: A size is outside the signed 64-bit range.
            ValueError: A signed 64-bit size is negative or exceeds ``2**31``.
        """

    @overload
    def __init__(self, extent: extent | tuple[int, int] | tuple[int, int, int]) -> None:
        """
        Copy the grid dimensions.

        Args:
            extent: Extent whose counts to copy.
        """

    @overload
    def __init__(self, extent: tuple[int, int] | tuple[int, int, int]) -> None:
        """
        Set the grid dimensions from a tuple.

        Args:
            extent: A (width, height) or (width, height, layers) tuple. Omitting layers selects one layer.

        Raises:
            RuntimeError: A size does not fit in 64 signed bits.
            ValueError: The tuple length is not two or three, or a signed
                64-bit size is outside 0 through ``2**31``.
        """

    @property
    def width(self) -> int:
        """
        Number of columns.

        Raises:
            TypeError: A size is outside the signed 64-bit range.
            ValueError: A signed 64-bit size is negative or exceeds ``2**31``.
        """

    @width.setter
    def width(self, arg: int, /) -> None: ...
    @property
    def height(self) -> int:
        """
        Number of rows.

        Raises:
            TypeError: A size is outside the signed 64-bit range.
            ValueError: A signed 64-bit size is negative or exceeds ``2**31``.
        """

    @height.setter
    def height(self, arg: int, /) -> None: ...
    @property
    def layers(self) -> int:
        """
        Number of layers.

        Raises:
            TypeError: A size is outside the signed 64-bit range.
            ValueError: A signed 64-bit size is negative or exceeds ``2**31``.
        """

    @layers.setter
    def layers(self, arg: int, /) -> None: ...
    @override
    def __eq__(self, other: object) -> bool:
        """
        Compare all three dimensions.

        Args:
            other: Extent to compare with this one.

        Returns:
            True if all counts match.
        """

    __hash__: None = None

def area(extent: extent | tuple[int, int] | tuple[int, int, int]) -> int:
    """
    Compute the area of one layer.

    Args:
        extent: Axis counts as an extent or a (width, height) or (width, height, layers) tuple.

    Returns:
        The width times the height, regardless of the layer count.
    """

class arrangement(enum.Enum):
    """
    Which rows or columns are offset in a shifted Cartesian or hexagonal grid.
    """

    ODD_ROW = 0
    """Shift rows 1, 3, 5, and so on half a tile to the right."""

    EVEN_ROW = 1
    """Shift rows 0, 2, 4, and so on half a tile to the right."""

    ODD_COLUMN = 2
    """Shift columns 1, 3, 5, and so on half a tile down."""

    EVEN_COLUMN = 3
    """Shift columns 0, 2, 4, and so on half a tile down."""

class cartesian_layout:
    """
    A rectangular grid with four neighbors per interior position.

    Columns increase to the east and rows increase to the south. The origin is (0, 0, 0).
    A coordinate can also be given as an (x, y) or (x, y, z) tuple.
    """

    @overload
    def __init__(self) -> None:
        """Create an empty Cartesian grid."""

    @overload
    def __init__(self, extent: extent | tuple[int, int] | tuple[int, int, int]) -> None:
        """
        Create a Cartesian grid of the given dimensions.

        Args:
            extent: Axis counts as an extent or a (width, height) or (width, height, layers) tuple.

        Raises:
            TypeError: A tuple cannot be converted to an extent.
            IndexError: The layout would have more than two layers.
        """

    def coord(self, x: int, y: int, z: int = 0) -> coordinate:
        """
        Create a coordinate without checking the layout bounds.

        Args:
            x: Column index.
            y: Row index.
            z: Layer index. Defaults to 0.

        Returns:
            A coordinate with the given axes.

        Raises:
            TypeError: An axis is outside the signed 64-bit range.
            OverflowError: A signed 64-bit axis does not fit in 32 signed bits.
        """

    def width(self) -> int:
        """Return the number of columns."""

    def height(self) -> int:
        """Return the number of rows."""

    def layers(self) -> int:
        """Return the number of layers."""

    def get_extent(self) -> extent:
        """Return a copy of the layout dimensions."""

    def last_coordinate(self) -> coordinate | None:
        """
        Return the coordinate with the largest indices, or None if any dimension is zero.
        """

    def contains_coordinate(self, c: coordinate | tuple[int, int] | tuple[int, int, int]) -> bool:
        """
        Check all three axes against the layout dimensions.

        Args:
            c: Coordinate to check.

        Returns:
            True if each index is nonnegative and smaller than its axis count.
        """

    def area(self) -> int:
        """
        Return the number of grid positions per layer, equal to width times height.
        """

    def resize(self, extent: extent | tuple[int, int] | tuple[int, int, int]) -> None:
        """
        Change the layout dimensions in place. A failed resize leaves them unchanged.

        Args:
            extent: Axis counts as an extent or a (width, height) or (width, height, layers) tuple.

        Raises:
            TypeError: A tuple cannot be converted to an extent.
            IndexError: The layout would have more than two layers.
        """

    def north(self, c: coordinate | tuple[int, int] | tuple[int, int, int]) -> coordinate | None:
        """
        Move one row north, keeping the column and layer fixed.

        Args:
            c: Starting coordinate.

        Returns:
            The new coordinate, or None if either position lies outside the layout.
        """

    def north_east(self, c: coordinate | tuple[int, int] | tuple[int, int, int]) -> coordinate | None:
        """
        Step northeast on the same layer.

        Args:
            c: Starting coordinate.

        Returns:
            The new coordinate, or None if either position lies outside the layout.
        """

    def east(self, c: coordinate | tuple[int, int] | tuple[int, int, int]) -> coordinate | None:
        """
        Move one column east, keeping the row and layer fixed.

        Args:
            c: Starting coordinate.

        Returns:
            The new coordinate, or None if either position lies outside the layout.
        """

    def south_east(self, c: coordinate | tuple[int, int] | tuple[int, int, int]) -> coordinate | None:
        """
        Step southeast on the same layer.

        Args:
            c: Starting coordinate.

        Returns:
            The new coordinate, or None if either position lies outside the layout.
        """

    def south(self, c: coordinate | tuple[int, int] | tuple[int, int, int]) -> coordinate | None:
        """
        Move one row south, keeping the column and layer fixed.

        Args:
            c: Starting coordinate.

        Returns:
            The new coordinate, or None if either position lies outside the layout.
        """

    def south_west(self, c: coordinate | tuple[int, int] | tuple[int, int, int]) -> coordinate | None:
        """
        Step southwest on the same layer.

        Args:
            c: Starting coordinate.

        Returns:
            The new coordinate, or None if either position lies outside the layout.
        """

    def west(self, c: coordinate | tuple[int, int] | tuple[int, int, int]) -> coordinate | None:
        """
        Move one column west, keeping the row and layer fixed.

        Args:
            c: Starting coordinate.

        Returns:
            The new coordinate, or None if either position lies outside the layout.
        """

    def north_west(self, c: coordinate | tuple[int, int] | tuple[int, int, int]) -> coordinate | None:
        """
        Step northwest on the same layer.

        Args:
            c: Starting coordinate.

        Returns:
            The new coordinate, or None if either position lies outside the layout.
        """

    def above(self, c: coordinate | tuple[int, int] | tuple[int, int, int]) -> coordinate | None:
        """
        Move up one layer at the same row and column.

        Args:
            c: Starting coordinate.

        Returns:
            The new coordinate, or None if either position lies outside the layout.
        """

    def below(self, c: coordinate | tuple[int, int] | tuple[int, int, int]) -> coordinate | None:
        """
        Move down one layer at the same row and column.

        Args:
            c: Starting coordinate.

        Returns:
            The new coordinate, or None if either position lies outside the layout.
        """

    def is_north_of(
        self,
        c1: coordinate | tuple[int, int] | tuple[int, int, int],
        c2: coordinate | tuple[int, int] | tuple[int, int, int],
    ) -> bool:
        """
        Check for a single step north.

        Args:
            c1: Reference coordinate.
            c2: Coordinate to compare with c1.

        Returns:
            True if c2 is one row before c1 in the same column and layer.
        """

    def is_east_of(
        self,
        c1: coordinate | tuple[int, int] | tuple[int, int, int],
        c2: coordinate | tuple[int, int] | tuple[int, int, int],
    ) -> bool:
        """
        Check for a single step east.

        Args:
            c1: Reference coordinate.
            c2: Coordinate to compare with c1.

        Returns:
            True if c2 is one column after c1 in the same row and layer.
        """

    def is_south_of(
        self,
        c1: coordinate | tuple[int, int] | tuple[int, int, int],
        c2: coordinate | tuple[int, int] | tuple[int, int, int],
    ) -> bool:
        """
        Check for a single step south.

        Args:
            c1: Reference coordinate.
            c2: Coordinate to compare with c1.

        Returns:
            True if c2 is one row after c1 in the same column and layer.
        """

    def is_west_of(
        self,
        c1: coordinate | tuple[int, int] | tuple[int, int, int],
        c2: coordinate | tuple[int, int] | tuple[int, int, int],
    ) -> bool:
        """
        Check for a single step west.

        Args:
            c1: Reference coordinate.
            c2: Coordinate to compare with c1.

        Returns:
            True if c2 is one column before c1 in the same row and layer.
        """

    def is_adjacent_of(
        self,
        c1: coordinate | tuple[int, int] | tuple[int, int, int],
        c2: coordinate | tuple[int, int] | tuple[int, int, int],
    ) -> bool:
        """
        Check adjacency within a layer.

        Args:
            c1: Reference coordinate.
            c2: Coordinate to compare with c1.

        Returns:
            True if c2 is directly north, east, south, or west of c1 on the same layer.
        """

    def is_adjacent_elevation_of(
        self,
        c1: coordinate | tuple[int, int] | tuple[int, int, int],
        c2: coordinate | tuple[int, int] | tuple[int, int, int],
    ) -> bool:
        """
        Check adjacency allowing a change of layer.

        Args:
            c1: Reference coordinate.
            c2: Coordinate to compare with c1.

        Returns:
            True if the positions are neighbors in the plane and their layer indices differ by at most one.
        """

    def is_above(
        self,
        c1: coordinate | tuple[int, int] | tuple[int, int, int],
        c2: coordinate | tuple[int, int] | tuple[int, int, int],
    ) -> bool:
        """
        Check for a single step up.

        Args:
            c1: Reference coordinate.
            c2: Coordinate to compare with c1.

        Returns:
            True if c2 is one layer above c1 in the same row and column.
        """

    def is_below(
        self,
        c1: coordinate | tuple[int, int] | tuple[int, int, int],
        c2: coordinate | tuple[int, int] | tuple[int, int, int],
    ) -> bool:
        """
        Check for a single step down.

        Args:
            c1: Reference coordinate.
            c2: Coordinate to compare with c1.

        Returns:
            True if c2 is one layer below c1 in the same row and column.
        """

    def is_northwards_of(
        self,
        c1: coordinate | tuple[int, int] | tuple[int, int, int],
        c2: coordinate | tuple[int, int] | tuple[int, int, int],
    ) -> bool:
        """
        Check alignment to the north at any distance.

        Args:
            c1: Reference coordinate.
            c2: Coordinate to compare with c1.

        Returns:
            True if c2 has a smaller row index and the same column and layer as c1.
        """

    def is_eastwards_of(
        self,
        c1: coordinate | tuple[int, int] | tuple[int, int, int],
        c2: coordinate | tuple[int, int] | tuple[int, int, int],
    ) -> bool:
        """
        Check alignment to the east at any distance.

        Args:
            c1: Reference coordinate.
            c2: Coordinate to compare with c1.

        Returns:
            True if c2 has a larger column index and the same row and layer as c1.
        """

    def is_southwards_of(
        self,
        c1: coordinate | tuple[int, int] | tuple[int, int, int],
        c2: coordinate | tuple[int, int] | tuple[int, int, int],
    ) -> bool:
        """
        Check alignment to the south at any distance.

        Args:
            c1: Reference coordinate.
            c2: Coordinate to compare with c1.

        Returns:
            True if c2 has a larger row index and the same column and layer as c1.
        """

    def is_westwards_of(
        self,
        c1: coordinate | tuple[int, int] | tuple[int, int, int],
        c2: coordinate | tuple[int, int] | tuple[int, int, int],
    ) -> bool:
        """
        Check alignment to the west at any distance.

        Args:
            c1: Reference coordinate.
            c2: Coordinate to compare with c1.

        Returns:
            True if c2 has a smaller column index and the same row and layer as c1.
        """

    def is_at_northern_border(self, c: coordinate | tuple[int, int] | tuple[int, int, int]) -> bool:
        """
        Check the northern border.

        Args:
            c: Coordinate to check.

        Returns:
            True if c lies in the first row of the layout.
        """

    def is_at_eastern_border(self, c: coordinate | tuple[int, int] | tuple[int, int, int]) -> bool:
        """
        Check the eastern border.

        Args:
            c: Coordinate to check.

        Returns:
            True if c lies in the last column of the layout.
        """

    def is_at_southern_border(self, c: coordinate | tuple[int, int] | tuple[int, int, int]) -> bool:
        """
        Check the southern border.

        Args:
            c: Coordinate to check.

        Returns:
            True if c lies in the last row of the layout.
        """

    def is_at_western_border(self, c: coordinate | tuple[int, int] | tuple[int, int, int]) -> bool:
        """
        Check the western border.

        Args:
            c: Coordinate to check.

        Returns:
            True if c lies in the first column of the layout.
        """

    def is_at_any_border(self, c: coordinate | tuple[int, int] | tuple[int, int, int]) -> bool:
        """
        Check all four borders.

        Args:
            c: Coordinate to check.

        Returns:
            True if c lies on the perimeter of its layer.
        """

    def northern_border_of(self, c: coordinate | tuple[int, int] | tuple[int, int, int]) -> coordinate | None:
        """
        Project onto the northern border.

        Args:
            c: Coordinate to project.

        Returns:
            The position in row zero with the same column and layer. Return None if the projected position is out of bounds.
        """

    def eastern_border_of(self, c: coordinate | tuple[int, int] | tuple[int, int, int]) -> coordinate | None:
        """
        Project onto the eastern border.

        Args:
            c: Coordinate to project.

        Returns:
            The position in the last column with the same row and layer. Return None if the projected position is out of bounds.
        """

    def southern_border_of(self, c: coordinate | tuple[int, int] | tuple[int, int, int]) -> coordinate | None:
        """
        Project onto the southern border.

        Args:
            c: Coordinate to project.

        Returns:
            The position in the last row with the same column and layer. Return None if the projected position is out of bounds.
        """

    def western_border_of(self, c: coordinate | tuple[int, int] | tuple[int, int, int]) -> coordinate | None:
        """
        Project onto the western border.

        Args:
            c: Coordinate to project.

        Returns:
            The position in column zero with the same row and layer. Return None if the projected position is out of bounds.
        """

    def is_ground_layer(self, c: coordinate | tuple[int, int] | tuple[int, int, int]) -> bool:
        """
        Check the layer index independently of the layout bounds.

        Args:
            c: Coordinate to check.

        Returns:
            True if the layer index is 0.
        """

    def is_crossing_layer(self, c: coordinate | tuple[int, int] | tuple[int, int, int]) -> bool:
        """
        Check the layer index independently of the layout bounds.

        Args:
            c: Coordinate to check.

        Returns:
            True if the layer index is 1.
        """

    def is_within_bounds(self, c: coordinate | tuple[int, int] | tuple[int, int, int]) -> bool:
        """
        Check whether the layout contains a position.

        Args:
            c: Coordinate to check.

        Returns:
            True if c is in bounds on all three axes.
        """

    def coordinates(
        self,
        start: coordinate | tuple[int, int] | tuple[int, int, int] | None = None,
        stop: coordinate | tuple[int, int] | tuple[int, int, int] | None = None,
    ) -> list[coordinate]:
        """
        List positions in layer, row, then column order.

        For both endpoints, negative indices become zero. An oversized column
        advances to column zero of the next row. An oversized row advances to row
        zero of the next layer. An oversized layer marks the end of the range.

        Args:
            start: First coordinate to include. None starts at the origin.
            stop: First coordinate to exclude. None runs to the end of the layout.

        Returns:
            A list of coordinates with x changing fastest. An empty or reversed range gives an empty list.
        """

    def ground_coordinates(
        self,
        start: coordinate | tuple[int, int] | tuple[int, int, int] | None = None,
        stop: coordinate | tuple[int, int] | tuple[int, int, int] | None = None,
    ) -> list[coordinate]:
        """
        List positions on layer zero in row order.

        For both endpoints, negative columns and rows become zero. An oversized
        column advances to column zero of the next row. An oversized row marks
        the end of the range.

        Args:
            start: First coordinate to include. None starts at the origin.
            stop: First coordinate to exclude. None runs to the end of layer zero.

        Returns:
            A list of coordinates with x changing fastest. An empty or reversed range gives an empty list.

        Raises:
            ValueError: A range endpoint has a nonzero layer index.
        """

    def adjacent_coordinates(self, c: coordinate | tuple[int, int] | tuple[int, int, int]) -> list[coordinate]:
        """
        List the neighbors on the same layer.

        Args:
            c: Center coordinate.

        Returns:
            A list of up to four in-bounds coordinates in north, east, south, west order.
        """

    def adjacent_opposite_coordinates(
        self, c: coordinate | tuple[int, int] | tuple[int, int, int]
    ) -> list[tuple[coordinate, coordinate]]:
        """
        Find pairs of neighbors directly across from one another.

        Args:
            c: Center coordinate.

        Returns:
            The (north, south) and (east, west) coordinate pairs, in that order.
            Pairs with either neighbor outside the grid are omitted.
        """

    def __copy__(self) -> cartesian_layout:
        """Return an independent copy of the grid geometry."""

    def __deepcopy__(self, memo: dict[int, Any]) -> cartesian_layout:
        """
        Copy the grid geometry.

        Args:
            memo: Dictionary supplied by copy.deepcopy.

        Returns:
            An independent grid with the same dimensions and topology.
        """

class shifted_cartesian_layout:
    """
    A rectangular grid with alternating rows or columns offset by half a tile.

    Each interior position has six neighbors. Coordinates use zero-based column, row,
    and layer indices. An (x, y) tuple refers to layer zero.
    """

    @overload
    def __init__(self, arrangement: arrangement) -> None:
        """
        Create an empty grid with the specified arrangement.

        Args:
            arrangement: Which rows or columns to shift.
        """

    @overload
    def __init__(self, arrangement: arrangement, extent: extent | tuple[int, int] | tuple[int, int, int]) -> None:
        """
        Create a grid with the specified arrangement and dimensions.

        Args:
            arrangement: Which rows or columns to shift.
            extent: Axis counts as an extent or a (width, height) or (width, height, layers) tuple.

        Raises:
            TypeError: A tuple cannot be converted to an extent.
            IndexError: The layout would have more than two layers.
        """

    def get_arrangement(self) -> arrangement:
        """Return the arrangement of shifted rows or columns."""

    def coord(self, x: int, y: int, z: int = 0) -> coordinate:
        """
        Create a coordinate without checking the layout bounds.

        Args:
            x: Column index.
            y: Row index.
            z: Layer index. Defaults to 0.

        Returns:
            A coordinate with the given axes.

        Raises:
            TypeError: An axis is outside the signed 64-bit range.
            OverflowError: A signed 64-bit axis does not fit in 32 signed bits.
        """

    def width(self) -> int:
        """Return the number of columns."""

    def height(self) -> int:
        """Return the number of rows."""

    def layers(self) -> int:
        """Return the number of layers."""

    def get_extent(self) -> extent:
        """Return a copy of the layout dimensions."""

    def last_coordinate(self) -> coordinate | None:
        """
        Return the coordinate with the largest indices, or None if any dimension is zero.
        """

    def contains_coordinate(self, c: coordinate | tuple[int, int] | tuple[int, int, int]) -> bool:
        """
        Check all three axes against the layout dimensions.

        Args:
            c: Coordinate to check.

        Returns:
            True if each index is nonnegative and smaller than its axis count.
        """

    def area(self) -> int:
        """
        Return the number of grid positions per layer, equal to width times height.
        """

    def resize(self, extent: extent | tuple[int, int] | tuple[int, int, int]) -> None:
        """
        Change the layout dimensions in place. A failed resize leaves them unchanged.

        Args:
            extent: Axis counts as an extent or a (width, height) or (width, height, layers) tuple.

        Raises:
            TypeError: A tuple cannot be converted to an extent.
            IndexError: The layout would have more than two layers.
        """

    def north(self, c: coordinate | tuple[int, int] | tuple[int, int, int]) -> coordinate | None:
        """
        Move one row north, keeping the column and layer fixed.

        Args:
            c: Starting coordinate.

        Returns:
            The new coordinate, or None if either position lies outside the layout.
        """

    def north_east(self, c: coordinate | tuple[int, int] | tuple[int, int, int]) -> coordinate | None:
        """
        Step northeast on the same layer.

        Args:
            c: Starting coordinate.

        Returns:
            The new coordinate, or None if either position lies outside the layout.
        """

    def east(self, c: coordinate | tuple[int, int] | tuple[int, int, int]) -> coordinate | None:
        """
        Move one column east, keeping the row and layer fixed.

        Args:
            c: Starting coordinate.

        Returns:
            The new coordinate, or None if either position lies outside the layout.
        """

    def south_east(self, c: coordinate | tuple[int, int] | tuple[int, int, int]) -> coordinate | None:
        """
        Step southeast on the same layer.

        Args:
            c: Starting coordinate.

        Returns:
            The new coordinate, or None if either position lies outside the layout.
        """

    def south(self, c: coordinate | tuple[int, int] | tuple[int, int, int]) -> coordinate | None:
        """
        Move one row south, keeping the column and layer fixed.

        Args:
            c: Starting coordinate.

        Returns:
            The new coordinate, or None if either position lies outside the layout.
        """

    def south_west(self, c: coordinate | tuple[int, int] | tuple[int, int, int]) -> coordinate | None:
        """
        Step southwest on the same layer.

        Args:
            c: Starting coordinate.

        Returns:
            The new coordinate, or None if either position lies outside the layout.
        """

    def west(self, c: coordinate | tuple[int, int] | tuple[int, int, int]) -> coordinate | None:
        """
        Move one column west, keeping the row and layer fixed.

        Args:
            c: Starting coordinate.

        Returns:
            The new coordinate, or None if either position lies outside the layout.
        """

    def north_west(self, c: coordinate | tuple[int, int] | tuple[int, int, int]) -> coordinate | None:
        """
        Step northwest on the same layer.

        Args:
            c: Starting coordinate.

        Returns:
            The new coordinate, or None if either position lies outside the layout.
        """

    def above(self, c: coordinate | tuple[int, int] | tuple[int, int, int]) -> coordinate | None:
        """
        Move up one layer at the same row and column.

        Args:
            c: Starting coordinate.

        Returns:
            The new coordinate, or None if either position lies outside the layout.
        """

    def below(self, c: coordinate | tuple[int, int] | tuple[int, int, int]) -> coordinate | None:
        """
        Move down one layer at the same row and column.

        Args:
            c: Starting coordinate.

        Returns:
            The new coordinate, or None if either position lies outside the layout.
        """

    def is_north_of(
        self,
        c1: coordinate | tuple[int, int] | tuple[int, int, int],
        c2: coordinate | tuple[int, int] | tuple[int, int, int],
    ) -> bool:
        """
        Check for a single step north.

        Args:
            c1: Reference coordinate.
            c2: Coordinate to compare with c1.

        Returns:
            True if c2 is one row before c1 in the same column and layer.
        """

    def is_east_of(
        self,
        c1: coordinate | tuple[int, int] | tuple[int, int, int],
        c2: coordinate | tuple[int, int] | tuple[int, int, int],
    ) -> bool:
        """
        Check for a single step east.

        Args:
            c1: Reference coordinate.
            c2: Coordinate to compare with c1.

        Returns:
            True if c2 is one column after c1 in the same row and layer.
        """

    def is_south_of(
        self,
        c1: coordinate | tuple[int, int] | tuple[int, int, int],
        c2: coordinate | tuple[int, int] | tuple[int, int, int],
    ) -> bool:
        """
        Check for a single step south.

        Args:
            c1: Reference coordinate.
            c2: Coordinate to compare with c1.

        Returns:
            True if c2 is one row after c1 in the same column and layer.
        """

    def is_west_of(
        self,
        c1: coordinate | tuple[int, int] | tuple[int, int, int],
        c2: coordinate | tuple[int, int] | tuple[int, int, int],
    ) -> bool:
        """
        Check for a single step west.

        Args:
            c1: Reference coordinate.
            c2: Coordinate to compare with c1.

        Returns:
            True if c2 is one column before c1 in the same row and layer.
        """

    def is_adjacent_of(
        self,
        c1: coordinate | tuple[int, int] | tuple[int, int, int],
        c2: coordinate | tuple[int, int] | tuple[int, int, int],
    ) -> bool:
        """
        Check adjacency within a layer.

        Args:
            c1: Reference coordinate.
            c2: Coordinate to compare with c1.

        Returns:
            True if c2 is one of the six neighbors of c1 on the same layer for this arrangement.
        """

    def is_adjacent_elevation_of(
        self,
        c1: coordinate | tuple[int, int] | tuple[int, int, int],
        c2: coordinate | tuple[int, int] | tuple[int, int, int],
    ) -> bool:
        """
        Check adjacency allowing a change of layer.

        Args:
            c1: Reference coordinate.
            c2: Coordinate to compare with c1.

        Returns:
            True if the positions are neighbors in the plane and their layer indices differ by at most one.
        """

    def is_above(
        self,
        c1: coordinate | tuple[int, int] | tuple[int, int, int],
        c2: coordinate | tuple[int, int] | tuple[int, int, int],
    ) -> bool:
        """
        Check for a single step up.

        Args:
            c1: Reference coordinate.
            c2: Coordinate to compare with c1.

        Returns:
            True if c2 is one layer above c1 in the same row and column.
        """

    def is_below(
        self,
        c1: coordinate | tuple[int, int] | tuple[int, int, int],
        c2: coordinate | tuple[int, int] | tuple[int, int, int],
    ) -> bool:
        """
        Check for a single step down.

        Args:
            c1: Reference coordinate.
            c2: Coordinate to compare with c1.

        Returns:
            True if c2 is one layer below c1 in the same row and column.
        """

    def is_northwards_of(
        self,
        c1: coordinate | tuple[int, int] | tuple[int, int, int],
        c2: coordinate | tuple[int, int] | tuple[int, int, int],
    ) -> bool:
        """
        Check alignment to the north at any distance.

        Args:
            c1: Reference coordinate.
            c2: Coordinate to compare with c1.

        Returns:
            True if c2 has a smaller row index and the same column and layer as c1.
        """

    def is_eastwards_of(
        self,
        c1: coordinate | tuple[int, int] | tuple[int, int, int],
        c2: coordinate | tuple[int, int] | tuple[int, int, int],
    ) -> bool:
        """
        Check alignment to the east at any distance.

        Args:
            c1: Reference coordinate.
            c2: Coordinate to compare with c1.

        Returns:
            True if c2 has a larger column index and the same row and layer as c1.
        """

    def is_southwards_of(
        self,
        c1: coordinate | tuple[int, int] | tuple[int, int, int],
        c2: coordinate | tuple[int, int] | tuple[int, int, int],
    ) -> bool:
        """
        Check alignment to the south at any distance.

        Args:
            c1: Reference coordinate.
            c2: Coordinate to compare with c1.

        Returns:
            True if c2 has a larger row index and the same column and layer as c1.
        """

    def is_westwards_of(
        self,
        c1: coordinate | tuple[int, int] | tuple[int, int, int],
        c2: coordinate | tuple[int, int] | tuple[int, int, int],
    ) -> bool:
        """
        Check alignment to the west at any distance.

        Args:
            c1: Reference coordinate.
            c2: Coordinate to compare with c1.

        Returns:
            True if c2 has a smaller column index and the same row and layer as c1.
        """

    def is_at_northern_border(self, c: coordinate | tuple[int, int] | tuple[int, int, int]) -> bool:
        """
        Check the northern border.

        Args:
            c: Coordinate to check.

        Returns:
            True if c lies in the first row of the layout.
        """

    def is_at_eastern_border(self, c: coordinate | tuple[int, int] | tuple[int, int, int]) -> bool:
        """
        Check the eastern border.

        Args:
            c: Coordinate to check.

        Returns:
            True if c lies in the last column of the layout.
        """

    def is_at_southern_border(self, c: coordinate | tuple[int, int] | tuple[int, int, int]) -> bool:
        """
        Check the southern border.

        Args:
            c: Coordinate to check.

        Returns:
            True if c lies in the last row of the layout.
        """

    def is_at_western_border(self, c: coordinate | tuple[int, int] | tuple[int, int, int]) -> bool:
        """
        Check the western border.

        Args:
            c: Coordinate to check.

        Returns:
            True if c lies in the first column of the layout.
        """

    def is_at_any_border(self, c: coordinate | tuple[int, int] | tuple[int, int, int]) -> bool:
        """
        Check all four borders.

        Args:
            c: Coordinate to check.

        Returns:
            True if c lies on the perimeter of its layer.
        """

    def northern_border_of(self, c: coordinate | tuple[int, int] | tuple[int, int, int]) -> coordinate | None:
        """
        Project onto the northern border.

        Args:
            c: Coordinate to project.

        Returns:
            The position in row zero with the same column and layer. Return None if the projected position is out of bounds.
        """

    def eastern_border_of(self, c: coordinate | tuple[int, int] | tuple[int, int, int]) -> coordinate | None:
        """
        Project onto the eastern border.

        Args:
            c: Coordinate to project.

        Returns:
            The position in the last column with the same row and layer. Return None if the projected position is out of bounds.
        """

    def southern_border_of(self, c: coordinate | tuple[int, int] | tuple[int, int, int]) -> coordinate | None:
        """
        Project onto the southern border.

        Args:
            c: Coordinate to project.

        Returns:
            The position in the last row with the same column and layer. Return None if the projected position is out of bounds.
        """

    def western_border_of(self, c: coordinate | tuple[int, int] | tuple[int, int, int]) -> coordinate | None:
        """
        Project onto the western border.

        Args:
            c: Coordinate to project.

        Returns:
            The position in column zero with the same row and layer. Return None if the projected position is out of bounds.
        """

    def is_ground_layer(self, c: coordinate | tuple[int, int] | tuple[int, int, int]) -> bool:
        """
        Check the layer index independently of the layout bounds.

        Args:
            c: Coordinate to check.

        Returns:
            True if the layer index is 0.
        """

    def is_crossing_layer(self, c: coordinate | tuple[int, int] | tuple[int, int, int]) -> bool:
        """
        Check the layer index independently of the layout bounds.

        Args:
            c: Coordinate to check.

        Returns:
            True if the layer index is 1.
        """

    def is_within_bounds(self, c: coordinate | tuple[int, int] | tuple[int, int, int]) -> bool:
        """
        Check whether the layout contains a position.

        Args:
            c: Coordinate to check.

        Returns:
            True if c is in bounds on all three axes.
        """

    def coordinates(
        self,
        start: coordinate | tuple[int, int] | tuple[int, int, int] | None = None,
        stop: coordinate | tuple[int, int] | tuple[int, int, int] | None = None,
    ) -> list[coordinate]:
        """
        List positions in layer, row, then column order.

        For both endpoints, negative indices become zero. An oversized column
        advances to column zero of the next row. An oversized row advances to row
        zero of the next layer. An oversized layer marks the end of the range.

        Args:
            start: First coordinate to include. None starts at the origin.
            stop: First coordinate to exclude. None runs to the end of the layout.

        Returns:
            A list of coordinates with x changing fastest. An empty or reversed range gives an empty list.
        """

    def ground_coordinates(
        self,
        start: coordinate | tuple[int, int] | tuple[int, int, int] | None = None,
        stop: coordinate | tuple[int, int] | tuple[int, int, int] | None = None,
    ) -> list[coordinate]:
        """
        List positions on layer zero in row order.

        For both endpoints, negative columns and rows become zero. An oversized
        column advances to column zero of the next row. An oversized row marks
        the end of the range.

        Args:
            start: First coordinate to include. None starts at the origin.
            stop: First coordinate to exclude. None runs to the end of layer zero.

        Returns:
            A list of coordinates with x changing fastest. An empty or reversed range gives an empty list.

        Raises:
            ValueError: A range endpoint has a nonzero layer index.
        """

    def adjacent_coordinates(self, c: coordinate | tuple[int, int] | tuple[int, int, int]) -> list[coordinate]:
        """
        List the neighbors on the same layer.

        Args:
            c: Center coordinate.

        Returns:
            A list of up to six in-bounds coordinates determined by the row or column shifts.
        """

    def adjacent_opposite_coordinates(
        self, c: coordinate | tuple[int, int] | tuple[int, int, int]
    ) -> list[tuple[coordinate, coordinate]]:
        """
        Find pairs of neighbors directly across from one another.

        Args:
            c: Center coordinate.

        Returns:
            Up to three coordinate pairs. The first is (east, west) for shifted rows
            or (north, south) for shifted columns. The others are (northeast, southwest)
            and (northwest, southeast). Pairs with either neighbor outside the grid
            are omitted.
        """

    def __copy__(self) -> shifted_cartesian_layout:
        """Return an independent copy of the grid geometry."""

    def __deepcopy__(self, memo: dict[int, Any]) -> shifted_cartesian_layout:
        """
        Copy the grid geometry.

        Args:
            memo: Dictionary supplied by copy.deepcopy.

        Returns:
            An independent grid with the same dimensions and topology.
        """

class hexagonal_layout:
    """
    A grid of hexagons addressed by column, row, and layer.

    Shifting rows gives pointy-top hexagons. Shifting columns gives flat-top hexagons.
    Coordinates start at (0, 0, 0). An (x, y) tuple refers to layer zero.
    """

    @overload
    def __init__(self, arrangement: arrangement) -> None:
        """
        Create an empty grid with the specified arrangement.

        Args:
            arrangement: Which rows or columns to shift.
        """

    @overload
    def __init__(self, arrangement: arrangement, extent: extent | tuple[int, int] | tuple[int, int, int]) -> None:
        """
        Create a grid with the specified arrangement and dimensions.

        Args:
            arrangement: Which rows or columns to shift.
            extent: Axis counts as an extent or a (width, height) or (width, height, layers) tuple.

        Raises:
            TypeError: A tuple cannot be converted to an extent.
            IndexError: The layout would have more than two layers.
        """

    def get_arrangement(self) -> arrangement:
        """Return the arrangement of shifted rows or columns."""

    def coord(self, x: int, y: int, z: int = 0) -> coordinate:
        """
        Create a coordinate without checking the layout bounds.

        Args:
            x: Column index.
            y: Row index.
            z: Layer index. Defaults to 0.

        Returns:
            A coordinate with the given axes.

        Raises:
            TypeError: An axis is outside the signed 64-bit range.
            OverflowError: A signed 64-bit axis does not fit in 32 signed bits.
        """

    def width(self) -> int:
        """Return the number of columns."""

    def height(self) -> int:
        """Return the number of rows."""

    def layers(self) -> int:
        """Return the number of layers."""

    def get_extent(self) -> extent:
        """Return a copy of the layout dimensions."""

    def last_coordinate(self) -> coordinate | None:
        """
        Return the coordinate with the largest indices, or None if any dimension is zero.
        """

    def contains_coordinate(self, c: coordinate | tuple[int, int] | tuple[int, int, int]) -> bool:
        """
        Check all three axes against the layout dimensions.

        Args:
            c: Coordinate to check.

        Returns:
            True if each index is nonnegative and smaller than its axis count.
        """

    def area(self) -> int:
        """
        Return the number of grid positions per layer, equal to width times height.
        """

    def resize(self, extent: extent | tuple[int, int] | tuple[int, int, int]) -> None:
        """
        Change the layout dimensions in place. A failed resize leaves them unchanged.

        Args:
            extent: Axis counts as an extent or a (width, height) or (width, height, layers) tuple.

        Raises:
            TypeError: A tuple cannot be converted to an extent.
            IndexError: The layout would have more than two layers.
        """

    def north(self, c: coordinate | tuple[int, int] | tuple[int, int, int]) -> coordinate | None:
        """
        Move one row north, keeping the column and layer fixed.

        Args:
            c: Starting coordinate.

        Returns:
            The new coordinate, or None if either position lies outside the layout.
        """

    def north_east(self, c: coordinate | tuple[int, int] | tuple[int, int, int]) -> coordinate | None:
        """
        Step northeast on the same layer.

        Args:
            c: Starting coordinate.

        Returns:
            The new coordinate, or None if either position lies outside the layout.
        """

    def east(self, c: coordinate | tuple[int, int] | tuple[int, int, int]) -> coordinate | None:
        """
        Move one column east, keeping the row and layer fixed.

        Args:
            c: Starting coordinate.

        Returns:
            The new coordinate, or None if either position lies outside the layout.
        """

    def south_east(self, c: coordinate | tuple[int, int] | tuple[int, int, int]) -> coordinate | None:
        """
        Step southeast on the same layer.

        Args:
            c: Starting coordinate.

        Returns:
            The new coordinate, or None if either position lies outside the layout.
        """

    def south(self, c: coordinate | tuple[int, int] | tuple[int, int, int]) -> coordinate | None:
        """
        Move one row south, keeping the column and layer fixed.

        Args:
            c: Starting coordinate.

        Returns:
            The new coordinate, or None if either position lies outside the layout.
        """

    def south_west(self, c: coordinate | tuple[int, int] | tuple[int, int, int]) -> coordinate | None:
        """
        Step southwest on the same layer.

        Args:
            c: Starting coordinate.

        Returns:
            The new coordinate, or None if either position lies outside the layout.
        """

    def west(self, c: coordinate | tuple[int, int] | tuple[int, int, int]) -> coordinate | None:
        """
        Move one column west, keeping the row and layer fixed.

        Args:
            c: Starting coordinate.

        Returns:
            The new coordinate, or None if either position lies outside the layout.
        """

    def north_west(self, c: coordinate | tuple[int, int] | tuple[int, int, int]) -> coordinate | None:
        """
        Step northwest on the same layer.

        Args:
            c: Starting coordinate.

        Returns:
            The new coordinate, or None if either position lies outside the layout.
        """

    def above(self, c: coordinate | tuple[int, int] | tuple[int, int, int]) -> coordinate | None:
        """
        Move up one layer at the same row and column.

        Args:
            c: Starting coordinate.

        Returns:
            The new coordinate, or None if either position lies outside the layout.
        """

    def below(self, c: coordinate | tuple[int, int] | tuple[int, int, int]) -> coordinate | None:
        """
        Move down one layer at the same row and column.

        Args:
            c: Starting coordinate.

        Returns:
            The new coordinate, or None if either position lies outside the layout.
        """

    def is_north_of(
        self,
        c1: coordinate | tuple[int, int] | tuple[int, int, int],
        c2: coordinate | tuple[int, int] | tuple[int, int, int],
    ) -> bool:
        """
        Check for a single step north.

        Args:
            c1: Reference coordinate.
            c2: Coordinate to compare with c1.

        Returns:
            True if c2 is one row before c1 in the same column and layer.
        """

    def is_east_of(
        self,
        c1: coordinate | tuple[int, int] | tuple[int, int, int],
        c2: coordinate | tuple[int, int] | tuple[int, int, int],
    ) -> bool:
        """
        Check for a single step east.

        Args:
            c1: Reference coordinate.
            c2: Coordinate to compare with c1.

        Returns:
            True if c2 is one column after c1 in the same row and layer.
        """

    def is_south_of(
        self,
        c1: coordinate | tuple[int, int] | tuple[int, int, int],
        c2: coordinate | tuple[int, int] | tuple[int, int, int],
    ) -> bool:
        """
        Check for a single step south.

        Args:
            c1: Reference coordinate.
            c2: Coordinate to compare with c1.

        Returns:
            True if c2 is one row after c1 in the same column and layer.
        """

    def is_west_of(
        self,
        c1: coordinate | tuple[int, int] | tuple[int, int, int],
        c2: coordinate | tuple[int, int] | tuple[int, int, int],
    ) -> bool:
        """
        Check for a single step west.

        Args:
            c1: Reference coordinate.
            c2: Coordinate to compare with c1.

        Returns:
            True if c2 is one column before c1 in the same row and layer.
        """

    def is_adjacent_of(
        self,
        c1: coordinate | tuple[int, int] | tuple[int, int, int],
        c2: coordinate | tuple[int, int] | tuple[int, int, int],
    ) -> bool:
        """
        Check adjacency within a layer.

        Args:
            c1: Reference coordinate.
            c2: Coordinate to compare with c1.

        Returns:
            True if c2 is one of the six neighbors of c1 on the same layer for this arrangement.
        """

    def is_adjacent_elevation_of(
        self,
        c1: coordinate | tuple[int, int] | tuple[int, int, int],
        c2: coordinate | tuple[int, int] | tuple[int, int, int],
    ) -> bool:
        """
        Check adjacency allowing a change of layer.

        Args:
            c1: Reference coordinate.
            c2: Coordinate to compare with c1.

        Returns:
            True if the positions are neighbors in the plane and their layer indices differ by at most one.
        """

    def is_above(
        self,
        c1: coordinate | tuple[int, int] | tuple[int, int, int],
        c2: coordinate | tuple[int, int] | tuple[int, int, int],
    ) -> bool:
        """
        Check for a single step up.

        Args:
            c1: Reference coordinate.
            c2: Coordinate to compare with c1.

        Returns:
            True if c2 is one layer above c1 in the same row and column.
        """

    def is_below(
        self,
        c1: coordinate | tuple[int, int] | tuple[int, int, int],
        c2: coordinate | tuple[int, int] | tuple[int, int, int],
    ) -> bool:
        """
        Check for a single step down.

        Args:
            c1: Reference coordinate.
            c2: Coordinate to compare with c1.

        Returns:
            True if c2 is one layer below c1 in the same row and column.
        """

    def is_northwards_of(
        self,
        c1: coordinate | tuple[int, int] | tuple[int, int, int],
        c2: coordinate | tuple[int, int] | tuple[int, int, int],
    ) -> bool:
        """
        Check alignment to the north at any distance.

        Args:
            c1: Reference coordinate.
            c2: Coordinate to compare with c1.

        Returns:
            True if c2 has a smaller row index and the same column and layer as c1.
        """

    def is_eastwards_of(
        self,
        c1: coordinate | tuple[int, int] | tuple[int, int, int],
        c2: coordinate | tuple[int, int] | tuple[int, int, int],
    ) -> bool:
        """
        Check alignment to the east at any distance.

        Args:
            c1: Reference coordinate.
            c2: Coordinate to compare with c1.

        Returns:
            True if c2 has a larger column index and the same row and layer as c1.
        """

    def is_southwards_of(
        self,
        c1: coordinate | tuple[int, int] | tuple[int, int, int],
        c2: coordinate | tuple[int, int] | tuple[int, int, int],
    ) -> bool:
        """
        Check alignment to the south at any distance.

        Args:
            c1: Reference coordinate.
            c2: Coordinate to compare with c1.

        Returns:
            True if c2 has a larger row index and the same column and layer as c1.
        """

    def is_westwards_of(
        self,
        c1: coordinate | tuple[int, int] | tuple[int, int, int],
        c2: coordinate | tuple[int, int] | tuple[int, int, int],
    ) -> bool:
        """
        Check alignment to the west at any distance.

        Args:
            c1: Reference coordinate.
            c2: Coordinate to compare with c1.

        Returns:
            True if c2 has a smaller column index and the same row and layer as c1.
        """

    def is_at_northern_border(self, c: coordinate | tuple[int, int] | tuple[int, int, int]) -> bool:
        """
        Check the northern border.

        Args:
            c: Coordinate to check.

        Returns:
            True if c lies in the first row of the layout.
        """

    def is_at_eastern_border(self, c: coordinate | tuple[int, int] | tuple[int, int, int]) -> bool:
        """
        Check the eastern border.

        Args:
            c: Coordinate to check.

        Returns:
            True if c lies in the last column of the layout.
        """

    def is_at_southern_border(self, c: coordinate | tuple[int, int] | tuple[int, int, int]) -> bool:
        """
        Check the southern border.

        Args:
            c: Coordinate to check.

        Returns:
            True if c lies in the last row of the layout.
        """

    def is_at_western_border(self, c: coordinate | tuple[int, int] | tuple[int, int, int]) -> bool:
        """
        Check the western border.

        Args:
            c: Coordinate to check.

        Returns:
            True if c lies in the first column of the layout.
        """

    def is_at_any_border(self, c: coordinate | tuple[int, int] | tuple[int, int, int]) -> bool:
        """
        Check all four borders.

        Args:
            c: Coordinate to check.

        Returns:
            True if c lies on the perimeter of its layer.
        """

    def northern_border_of(self, c: coordinate | tuple[int, int] | tuple[int, int, int]) -> coordinate | None:
        """
        Project onto the northern border.

        Args:
            c: Coordinate to project.

        Returns:
            The position in row zero with the same column and layer. Return None if the projected position is out of bounds.
        """

    def eastern_border_of(self, c: coordinate | tuple[int, int] | tuple[int, int, int]) -> coordinate | None:
        """
        Project onto the eastern border.

        Args:
            c: Coordinate to project.

        Returns:
            The position in the last column with the same row and layer. Return None if the projected position is out of bounds.
        """

    def southern_border_of(self, c: coordinate | tuple[int, int] | tuple[int, int, int]) -> coordinate | None:
        """
        Project onto the southern border.

        Args:
            c: Coordinate to project.

        Returns:
            The position in the last row with the same column and layer. Return None if the projected position is out of bounds.
        """

    def western_border_of(self, c: coordinate | tuple[int, int] | tuple[int, int, int]) -> coordinate | None:
        """
        Project onto the western border.

        Args:
            c: Coordinate to project.

        Returns:
            The position in column zero with the same row and layer. Return None if the projected position is out of bounds.
        """

    def is_ground_layer(self, c: coordinate | tuple[int, int] | tuple[int, int, int]) -> bool:
        """
        Check the layer index independently of the layout bounds.

        Args:
            c: Coordinate to check.

        Returns:
            True if the layer index is 0.
        """

    def is_crossing_layer(self, c: coordinate | tuple[int, int] | tuple[int, int, int]) -> bool:
        """
        Check the layer index independently of the layout bounds.

        Args:
            c: Coordinate to check.

        Returns:
            True if the layer index is 1.
        """

    def is_within_bounds(self, c: coordinate | tuple[int, int] | tuple[int, int, int]) -> bool:
        """
        Check whether the layout contains a position.

        Args:
            c: Coordinate to check.

        Returns:
            True if c is in bounds on all three axes.
        """

    def coordinates(
        self,
        start: coordinate | tuple[int, int] | tuple[int, int, int] | None = None,
        stop: coordinate | tuple[int, int] | tuple[int, int, int] | None = None,
    ) -> list[coordinate]:
        """
        List positions in layer, row, then column order.

        For both endpoints, negative indices become zero. An oversized column
        advances to column zero of the next row. An oversized row advances to row
        zero of the next layer. An oversized layer marks the end of the range.

        Args:
            start: First coordinate to include. None starts at the origin.
            stop: First coordinate to exclude. None runs to the end of the layout.

        Returns:
            A list of coordinates with x changing fastest. An empty or reversed range gives an empty list.
        """

    def ground_coordinates(
        self,
        start: coordinate | tuple[int, int] | tuple[int, int, int] | None = None,
        stop: coordinate | tuple[int, int] | tuple[int, int, int] | None = None,
    ) -> list[coordinate]:
        """
        List positions on layer zero in row order.

        For both endpoints, negative columns and rows become zero. An oversized
        column advances to column zero of the next row. An oversized row marks
        the end of the range.

        Args:
            start: First coordinate to include. None starts at the origin.
            stop: First coordinate to exclude. None runs to the end of layer zero.

        Returns:
            A list of coordinates with x changing fastest. An empty or reversed range gives an empty list.

        Raises:
            ValueError: A range endpoint has a nonzero layer index.
        """

    def adjacent_coordinates(self, c: coordinate | tuple[int, int] | tuple[int, int, int]) -> list[coordinate]:
        """
        List the neighbors on the same layer.

        Args:
            c: Center coordinate.

        Returns:
            A list of up to six in-bounds coordinates determined by the row or column shifts.
        """

    def adjacent_opposite_coordinates(
        self, c: coordinate | tuple[int, int] | tuple[int, int, int]
    ) -> list[tuple[coordinate, coordinate]]:
        """
        Find pairs of neighbors directly across from one another.

        Args:
            c: Center coordinate.

        Returns:
            Up to three coordinate pairs. The first is (east, west) for shifted rows
            or (north, south) for shifted columns. The others are (northeast, southwest)
            and (northwest, southeast). Pairs with either neighbor outside the grid
            are omitted.
        """

    def __copy__(self) -> hexagonal_layout:
        """Return an independent copy of the grid geometry."""

    def __deepcopy__(self, memo: dict[int, Any]) -> hexagonal_layout:
        """
        Copy the grid geometry.

        Args:
            memo: Dictionary supplied by copy.deepcopy.

        Returns:
            An independent grid with the same dimensions and topology.
        """

class layout_object_id:
    """
    An object ID valid within a gate layout.

    Moving an object preserves its ID. Removing it invalidates the ID, even if a
    new object later occupies the same slot.
    """

    def __init__(self, index: int, generation: int) -> None:
        """
        Build an ID without checking it against a layout.

        Args:
            index: Object slot.
            generation: Generation of the slot when the ID was issued.
        """

    @property
    def index(self) -> int:
        """Slot number within the layout."""

    @property
    def generation(self) -> int:
        """Generation distinguishing successive occupants of the same slot."""

    @override
    def __eq__(self, arg: object, /) -> bool:
        """
        Compare two IDs.

        Args:
            arg: Object ID to compare.

        Returns:
            True if the index and generation match.
        """

    @override
    def __hash__(self) -> int:
        """Return a hash of the index and generation."""

class layout_input_port:
    """
    A destination object and its zero-based input port in truth-table variable order.
    """

    def __init__(self, object: layout_object_id, index: int) -> None:
        """
        Identify an input port without checking it against a layout.

        Args:
            object: Destination object ID.
            index: Zero-based input number.
        """

    @property
    def object(self) -> layout_object_id:
        """ID of the object receiving the signal."""

    @property
    def index(self) -> int:
        """Zero-based input number on the destination object."""

    @override
    def __eq__(self, arg: builtins.object, /) -> bool:
        """
        Compare two input ports.

        Args:
            arg: Input port to compare.

        Returns:
            True if both ports refer to the same destination ID and input index.
        """

    @override
    def __hash__(self) -> int:
        """Return a hash of the destination ID and input index."""

class cartesian_gate_layout(cartesian_layout):
    """
    A clocked grid of logic gates, wires, and primary inputs and outputs.

    Moving an object preserves its ID. Methods that need a live object raise
    ``ValueError`` for a removed object, a stale generation, or an invalid slot.
    Use ``contains`` to check an ID. Copies have independent state.

    Input ports are numbered from zero in truth-table variable order. Each
    connected port counts as a sink, even when several share a source. You can
    place objects outside the grid and connect them without enforcing adjacency
    or clocking. Data flow queries check both adjacency and clocking.
    """

    @overload
    def __init__(self) -> None:
        """Create an empty gate layout with four-phase open clocking."""

    @overload
    def __init__(self, extent: extent | tuple[int, int] | tuple[int, int, int]) -> None:
        """
        Create a gate layout with four-phase open clocking.

        Every zone starts at phase zero. Use ``assign_clock_number`` to set individual phases.

        Args:
            extent: Axis counts as an extent or a (width, height) or (width, height, layers) tuple.

        Raises:
            IndexError: The layout would have more than two layers.
        """

    @overload
    def __init__(
        self,
        extent: extent | tuple[int, int] | tuple[int, int, int],
        clocking_scheme: str = "2DDWave",
        layout_name: str = "",
    ) -> None:
        """
        Create a gate layout with a predefined clocking scheme.

        Args:
            extent: Axis counts as an extent or a (width, height) or (width, height, layers) tuple.
            clocking_scheme: Case-insensitive scheme name, optionally ending in 3 or 4 to
                select the phase count. Defaults to 2DDWave for this overload.
            layout_name: Name for the layout. Defaults to an empty string.

        Raises:
            ValueError: The clocking scheme name or requested phase count is unsupported.
            IndexError: The layout would have more than two layers.
        """

    def assign_clock_number(self, cz: coordinate | tuple[int, int] | tuple[int, int, int], cn: int) -> None:
        """
        Override the phase of a clock zone.

        Args:
            cz: Clock zone coordinate. The layer index is ignored.
            cn: Clock number from 0 to 255, reduced modulo the number of phases.

        Raises:
            TypeError: The clock number is outside the range 0 to 255.
            MemoryError: The clock override cannot be allocated.
        """

    def get_clock_number(self, cz: coordinate | tuple[int, int] | tuple[int, int, int]) -> int:
        """
        Look up a clock phase.

        Args:
            cz: Clock zone coordinate. The layer index is ignored.

        Returns:
            The clock number for this row and column, including any override.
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
        """

    def is_incoming_clocked(
        self,
        cz1: coordinate | tuple[int, int] | tuple[int, int, int],
        cz2: coordinate | tuple[int, int] | tuple[int, int, int],
    ) -> bool:
        """
        Check whether clocking permits flow from cz2 into cz1.

        Args:
            cz1: Receiving zone.
            cz2: Sending zone.

        Returns:
            True for distinct coordinates if the phase of cz1 is one greater than
            that of cz2 modulo ``num_clocks()``, or either has a synchronization element.
        """

    def is_outgoing_clocked(
        self,
        cz1: coordinate | tuple[int, int] | tuple[int, int, int],
        cz2: coordinate | tuple[int, int] | tuple[int, int, int],
    ) -> bool:
        """
        Check whether clocking permits flow from cz1 into cz2.

        Args:
            cz1: Sending zone.
            cz2: Receiving zone.

        Returns:
            True for distinct coordinates if the phase of cz2 is one greater than
            that of cz1 modulo ``num_clocks()``, or either has a synchronization element.
        """

    def incoming_clocked_zones(self, cz: coordinate | tuple[int, int] | tuple[int, int, int]) -> list[coordinate]:
        """
        Find neighbors that can drive this zone.

        Args:
            cz: Clock zone coordinate.

        Returns:
            A list of adjacent zones whose clocking permits incoming signals, regardless of occupancy.
        """

    def outgoing_clocked_zones(self, cz: coordinate | tuple[int, int] | tuple[int, int, int]) -> list[coordinate]:
        """
        Find neighbors that this zone can drive.

        Args:
            cz: Clock zone coordinate.

        Returns:
            A list of adjacent zones whose clocking permits outgoing signals, regardless of occupancy.
        """

    def in_degree(self, cz: coordinate | tuple[int, int] | tuple[int, int, int]) -> int:
        """
        Count possible incoming directions.

        Args:
            cz: Clock zone coordinate.

        Returns:
            The number of adjacent zones that can drive this zone under the current clocking.
        """

    def out_degree(self, cz: coordinate | tuple[int, int] | tuple[int, int, int]) -> int:
        """
        Count possible outgoing directions.

        Args:
            cz: Clock zone coordinate.

        Returns:
            The number of adjacent zones this zone can drive under the current clocking.
        """

    def degree(self, cz: coordinate | tuple[int, int] | tuple[int, int, int]) -> int:
        """
        Count distinct clock-compatible neighbors.

        Args:
            cz: Clock zone coordinate.

        Returns:
            The number of neighbors allowing flow in either direction. Bidirectional neighbors count once.
        """

    def replace_clocking_scheme(self, name: str) -> None:
        """
        Change the scheme and discard clock number overrides. Synchronization elements stay in place.

        Args:
            name: Case-insensitive scheme name. Append 3 or 4 to select a supported
                phase count. BANCS defaults to 3 phases and other schemes to 4.
                ``2DDWAVEHEX`` selects ``2DDWAVE`` on non-hexagonal layouts.

        Raises:
            ValueError: The clocking scheme name or requested phase count is unsupported.
            MemoryError: The new scheme cannot be allocated.
        """

    def obstruct_coordinate(self, c: coordinate | tuple[int, int] | tuple[int, int, int]) -> None:
        """
        Block a position for routing.

        Args:
            c: Coordinate to block.

        Raises:
            MemoryError: The restriction cannot be allocated.
        """

    def obstruct_connection(
        self,
        src: coordinate | tuple[int, int] | tuple[int, int, int],
        tgt: coordinate | tuple[int, int] | tuple[int, int, int],
    ) -> None:
        """
        Block a directed routing step without changing the reverse direction.

        Args:
            src: Starting coordinate.
            tgt: Destination coordinate.

        Raises:
            MemoryError: The restriction cannot be allocated.
        """

    def clear_obstructed_coordinate(self, c: coordinate | tuple[int, int] | tuple[int, int, int]) -> None:
        """
        Remove an explicit position restriction if present.

        Args:
            c: Coordinate to unblock.
        """

    def clear_obstructed_connection(
        self,
        src: coordinate | tuple[int, int] | tuple[int, int, int],
        tgt: coordinate | tuple[int, int] | tuple[int, int, int],
    ) -> None:
        """
        Remove an explicit directed restriction if present.

        Args:
            src: Starting coordinate.
            tgt: Destination coordinate.
        """

    def clear_obstructed_coordinates(self) -> None:
        """
        Remove all explicit position restrictions and leave connection restrictions in place.
        """

    def clear_obstructed_connections(self) -> None:
        """
        Remove all explicit connection restrictions and leave position restrictions in place.
        """

    def obstructed_coordinates(self) -> list[coordinate]:
        """Return a list of explicitly blocked coordinates in unspecified order."""

    def obstructed_connections(self) -> list[tuple[coordinate, coordinate]]:
        """
        Return a list of explicitly blocked (source, destination) pairs in unspecified order.
        """

    def is_obstructed_coordinate(self, c: coordinate | tuple[int, int] | tuple[int, int, int]) -> bool:
        """
        Check whether a tile is blocked for routing.

        Args:
            c: Tile coordinate.

        Returns:
            True if the tile is occupied or explicitly blocked.
        """

    def is_obstructed_connection(
        self,
        src: coordinate | tuple[int, int] | tuple[int, int, int],
        tgt: coordinate | tuple[int, int] | tuple[int, int, int],
    ) -> bool:
        """
        Check whether a directed step is blocked for routing.

        Args:
            src: Starting coordinate.
            tgt: Destination coordinate.

        Returns:
            True if the step is explicitly blocked or already carries a physical signal.
        """

    def create_pi(self, name: str, t: coordinate | tuple[int, int] | tuple[int, int, int]) -> layout_object_id:
        """
        Place a primary input.

        Args:
            name: Input name.
            t: Placement coordinate.

        Returns:
            The new input ID.

        Raises:
            ValueError: The tile is occupied.
        """

    @overload
    def create_po(
        self, s: layout_object_id, name: str, t: coordinate | tuple[int, int] | tuple[int, int, int]
    ) -> layout_object_id:
        """
        Place a primary output and connect its input.

        Args:
            s: ID of the object driving this output.
            name: Output name.
            t: Placement coordinate.

        Returns:
            The new output ID.

        Raises:
            ValueError: The tile is occupied or the source ID is invalid.
        """

    @overload
    def create_po(self, name: str, t: coordinate | tuple[int, int] | tuple[int, int, int]) -> layout_object_id:
        """
        Place a primary output with a disconnected input.

        Args:
            name: Output name.
            t: Placement coordinate.

        Returns:
            The new output ID.

        Raises:
            ValueError: The tile is occupied.
        """

    def is_pi(self, n: layout_object_id) -> bool:
        """
        Check whether an object is a primary input.

        Args:
            n: Object ID.

        Returns:
            True for an input terminal.

        Raises:
            ValueError: The ID does not refer to a live object in this layout.
        """

    def is_po(self, n: layout_object_id) -> bool:
        """
        Check whether an object is a primary output.

        Args:
            n: Object ID.

        Returns:
            True for an output terminal.

        Raises:
            ValueError: The ID does not refer to a live object in this layout.
        """

    def is_pi_tile(self, t: coordinate | tuple[int, int] | tuple[int, int, int]) -> bool:
        """
        Check a tile for a primary input.

        Args:
            t: Tile coordinate.

        Returns:
            True if an input terminal occupies the tile.
        """

    def is_po_tile(self, t: coordinate | tuple[int, int] | tuple[int, int, int]) -> bool:
        """
        Check a tile for a primary output.

        Args:
            t: Tile coordinate.

        Returns:
            True if an output terminal occupies the tile.
        """

    def is_inv(self, arg: layout_object_id, /) -> bool:
        """
        Check for an inverter.

        Args:
            arg: Object ID, passed positionally.

        Returns:
            True if the object negates its input.

        Raises:
            ValueError: The ID does not refer to a live object in this layout.
        """

    def is_and(self, arg: layout_object_id, /) -> bool:
        """
        Check for an AND gate.

        Args:
            arg: Object ID, passed positionally.

        Returns:
            True if the object computes the conjunction of two inputs.

        Raises:
            ValueError: The ID does not refer to a live object in this layout.
        """

    def is_nand(self, arg: layout_object_id, /) -> bool:
        """
        Check for a NAND gate.

        Args:
            arg: Object ID, passed positionally.

        Returns:
            True if the object computes the negated conjunction of two inputs.

        Raises:
            ValueError: The ID does not refer to a live object in this layout.
        """

    def is_or(self, arg: layout_object_id, /) -> bool:
        """
        Check for an OR gate.

        Args:
            arg: Object ID, passed positionally.

        Returns:
            True if the object computes the disjunction of two inputs.

        Raises:
            ValueError: The ID does not refer to a live object in this layout.
        """

    def is_nor(self, arg: layout_object_id, /) -> bool:
        """
        Check for a NOR gate.

        Args:
            arg: Object ID, passed positionally.

        Returns:
            True if the object computes the negated disjunction of two inputs.

        Raises:
            ValueError: The ID does not refer to a live object in this layout.
        """

    def is_xor(self, arg: layout_object_id, /) -> bool:
        """
        Check for an XOR gate.

        Args:
            arg: Object ID, passed positionally.

        Returns:
            True if the object computes the exclusive OR of two inputs.

        Raises:
            ValueError: The ID does not refer to a live object in this layout.
        """

    def is_xnor(self, arg: layout_object_id, /) -> bool:
        """
        Check for an XNOR gate.

        Args:
            arg: Object ID, passed positionally.

        Returns:
            True if the object tests its two inputs for equality.

        Raises:
            ValueError: The ID does not refer to a live object in this layout.
        """

    def is_lt(self, arg: layout_object_id, /) -> bool:
        """
        Check for a less-than gate.

        Args:
            arg: Object ID, passed positionally.

        Returns:
            True if the object tests whether the second input is less than the first.

        Raises:
            ValueError: The ID does not refer to a live object in this layout.
        """

    def is_le(self, arg: layout_object_id, /) -> bool:
        """
        Check for a less-than-or-equal gate.

        Args:
            arg: Object ID, passed positionally.

        Returns:
            True if the object tests whether the second input is at most the first.

        Raises:
            ValueError: The ID does not refer to a live object in this layout.
        """

    def is_gt(self, arg: layout_object_id, /) -> bool:
        """
        Check for a greater-than gate.

        Args:
            arg: Object ID, passed positionally.

        Returns:
            True if the object tests whether the second input is greater than the first.

        Raises:
            ValueError: The ID does not refer to a live object in this layout.
        """

    def is_ge(self, arg: layout_object_id, /) -> bool:
        """
        Check for a greater-than-or-equal gate.

        Args:
            arg: Object ID, passed positionally.

        Returns:
            True if the object tests whether the second input is at least the first.

        Raises:
            ValueError: The ID does not refer to a live object in this layout.
        """

    def is_maj(self, arg: layout_object_id, /) -> bool:
        """
        Check for a majority gate.

        Args:
            arg: Object ID, passed positionally.

        Returns:
            True if the object computes the majority of three inputs.

        Raises:
            ValueError: The ID does not refer to a live object in this layout.
        """

    def is_fanout(self, arg: layout_object_id, /) -> bool:
        """
        Check for a branching buffer.

        Args:
            arg: Object ID, passed positionally.

        Returns:
            True if the object computes the identity function and drives more than one input port.

        Raises:
            ValueError: The ID does not refer to a live object in this layout.
        """

    def is_buf(self, arg: layout_object_id, /) -> bool:
        """
        Check the buffer function.

        Args:
            arg: Object ID, passed positionally.

        Returns:
            True if the object passes a single input through unchanged.

        Raises:
            ValueError: The ID does not refer to a live object in this layout.
        """

    def is_wire(self, arg: layout_object_id, /) -> bool:
        """
        Check the object role.

        Args:
            arg: Object ID, passed positionally.

        Returns:
            True if the object is a wire.

        Raises:
            ValueError: The ID does not refer to a live object in this layout.
        """

    def set_layout_name(self, name: str) -> None:
        """
        Rename the layout.

        Args:
            name: New layout name. Use an empty string to clear it.
        """

    def get_layout_name(self) -> str:
        """Return the layout name, or an empty string if unnamed."""

    def clone(self) -> cartesian_gate_layout:
        """
        Copy the grid, clocking, restrictions, and all placed objects.

        Returns:
            An independent layout with the same object IDs and connections.
        """

    @override
    def __copy__(self) -> cartesian_gate_layout:
        """
        Copy the layout and its contents.

        Returns:
            An independent layout.
        """

    @override
    def __deepcopy__(self, memo: dict[int, Any]) -> cartesian_gate_layout:
        """
        Copy the layout and its contents.

        Args:
            memo: Dictionary supplied by copy.deepcopy.

        Returns:
            An independent layout.
        """

    def set_input_name(self, index: int, name: str) -> None:
        """
        Rename a primary input.

        Args:
            index: Zero-based position in the declared input order.
            name: New name. Use an empty string to remove the name.

        Raises:
            IndexError: The input index is out of range.
        """

    def get_input_name(self, index: int) -> str:
        """
        Look up a primary input name.

        Args:
            index: Zero-based position in the declared input order.

        Returns:
            The input name, or an empty string if unnamed.

        Raises:
            IndexError: The input index is out of range.
        """

    def set_output_name(self, index: int, name: str) -> None:
        """
        Rename a primary output.

        Args:
            index: Zero-based position in the declared output order.
            name: New name. Use an empty string to remove the name.

        Raises:
            IndexError: The output index is out of range.
        """

    def get_output_name(self, index: int) -> str:
        """
        Look up a primary output name.

        Args:
            index: Zero-based position in the declared output order.

        Returns:
            The output name, or an empty string if unnamed.

        Raises:
            IndexError: The output index is out of range.
        """

    def get_name(self, object: layout_object_id) -> str:
        """
        Look up a placed object by ID.

        Args:
            object: ID of the object in this layout.

        Returns:
            The object name, or an empty string if unnamed.

        Raises:
            ValueError: The ID does not refer to a live object in this layout.
        """

    @overload
    def create_buf(
        self, a: layout_object_id, t: coordinate | tuple[int, int] | tuple[int, int, int]
    ) -> layout_object_id:
        """
        Place a wire driven by an existing object.

        Args:
            a: Source object ID.
            t: Placement coordinate.

        Returns:
            The new wire ID.

        Raises:
            ValueError: The tile is occupied or the source ID is invalid.
        """

    @overload
    def create_buf(self, t: coordinate | tuple[int, int] | tuple[int, int, int]) -> layout_object_id:
        """
        Place a wire with a disconnected input.

        Args:
            t: Placement coordinate.

        Returns:
            The new wire ID.

        Raises:
            ValueError: The tile is occupied.
        """

    def create_not(
        self, a: layout_object_id, t: coordinate | tuple[int, int] | tuple[int, int, int]
    ) -> layout_object_id:
        """
        Place an inverter.

        Args:
            a: Input object ID.
            t: Placement coordinate.

        Returns:
            The new inverter ID.

        Raises:
            ValueError: The tile is occupied or the input ID is invalid.
        """

    def create_and(
        self, a: layout_object_id, b: layout_object_id, t: coordinate | tuple[int, int] | tuple[int, int, int]
    ) -> layout_object_id:
        """
        Place a two-input AND gate.

        Args:
            a: First input object ID.
            b: Second input object ID.
            t: Placement coordinate.

        Returns:
            The new gate ID.

        Raises:
            ValueError: The tile is occupied or an input ID is invalid.
        """

    def create_nand(
        self, a: layout_object_id, b: layout_object_id, t: coordinate | tuple[int, int] | tuple[int, int, int]
    ) -> layout_object_id:
        """
        Place a two-input NAND gate.

        Args:
            a: First input object ID.
            b: Second input object ID.
            t: Placement coordinate.

        Returns:
            The new gate ID.

        Raises:
            ValueError: The tile is occupied or an input ID is invalid.
        """

    def create_or(
        self, a: layout_object_id, b: layout_object_id, t: coordinate | tuple[int, int] | tuple[int, int, int]
    ) -> layout_object_id:
        """
        Place a two-input OR gate.

        Args:
            a: First input object ID.
            b: Second input object ID.
            t: Placement coordinate.

        Returns:
            The new gate ID.

        Raises:
            ValueError: The tile is occupied or an input ID is invalid.
        """

    def create_nor(
        self, a: layout_object_id, b: layout_object_id, t: coordinate | tuple[int, int] | tuple[int, int, int]
    ) -> layout_object_id:
        """
        Place a two-input NOR gate.

        Args:
            a: First input object ID.
            b: Second input object ID.
            t: Placement coordinate.

        Returns:
            The new gate ID.

        Raises:
            ValueError: The tile is occupied or an input ID is invalid.
        """

    def create_xor(
        self, a: layout_object_id, b: layout_object_id, t: coordinate | tuple[int, int] | tuple[int, int, int]
    ) -> layout_object_id:
        """
        Place a two-input XOR gate.

        Args:
            a: First input object ID.
            b: Second input object ID.
            t: Placement coordinate.

        Returns:
            The new gate ID.

        Raises:
            ValueError: The tile is occupied or an input ID is invalid.
        """

    def create_xnor(
        self, a: layout_object_id, b: layout_object_id, t: coordinate | tuple[int, int] | tuple[int, int, int]
    ) -> layout_object_id:
        """
        Place a two-input XNOR gate.

        Args:
            a: First input object ID.
            b: Second input object ID.
            t: Placement coordinate.

        Returns:
            The new gate ID.

        Raises:
            ValueError: The tile is occupied or an input ID is invalid.
        """

    def create_lt(
        self, a: layout_object_id, b: layout_object_id, t: coordinate | tuple[int, int] | tuple[int, int, int]
    ) -> layout_object_id:
        """
        Place a gate that computes ``b < a``.

        Args:
            a: First input object ID.
            b: Second input object ID.
            t: Placement coordinate.

        Returns:
            The new gate ID.

        Raises:
            ValueError: The tile is occupied or an input ID is invalid.
        """

    def create_le(
        self, a: layout_object_id, b: layout_object_id, t: coordinate | tuple[int, int] | tuple[int, int, int]
    ) -> layout_object_id:
        """
        Place a gate that computes ``b <= a``.

        Args:
            a: First input object ID.
            b: Second input object ID.
            t: Placement coordinate.

        Returns:
            The new gate ID.

        Raises:
            ValueError: The tile is occupied or an input ID is invalid.
        """

    def create_gt(
        self, a: layout_object_id, b: layout_object_id, t: coordinate | tuple[int, int] | tuple[int, int, int]
    ) -> layout_object_id:
        """
        Place a gate that computes ``b > a``.

        Args:
            a: First input object ID.
            b: Second input object ID.
            t: Placement coordinate.

        Returns:
            The new gate ID.

        Raises:
            ValueError: The tile is occupied or an input ID is invalid.
        """

    def create_ge(
        self, a: layout_object_id, b: layout_object_id, t: coordinate | tuple[int, int] | tuple[int, int, int]
    ) -> layout_object_id:
        """
        Place a gate that computes ``b >= a``.

        Args:
            a: First input object ID.
            b: Second input object ID.
            t: Placement coordinate.

        Returns:
            The new gate ID.

        Raises:
            ValueError: The tile is occupied or an input ID is invalid.
        """

    def create_maj(
        self,
        a: layout_object_id,
        b: layout_object_id,
        c: layout_object_id,
        t: coordinate | tuple[int, int] | tuple[int, int, int],
    ) -> layout_object_id:
        """
        Place a gate that outputs the majority of its three inputs.

        Args:
            a: First input object ID.
            b: Second input object ID.
            c: Third input object ID.
            t: Placement coordinate.

        Returns:
            The new gate ID.

        Raises:
            ValueError: The tile is occupied or an input ID is invalid.
        """

    def num_pis(self) -> int:
        """Return the number of primary inputs."""

    def num_pos(self) -> int:
        """Return the number of primary outputs."""

    def num_gates(self) -> int:
        """Return the number of logic gates, excluding wires and terminals."""

    def num_wires(self) -> int:
        """Return the number of wires, including branching wires."""

    def num_crossings(self) -> int:
        """
        Return the number of wires on layer one directly above occupied ground tiles.
        """

    def is_empty(self) -> bool:
        """Return True if there are no placed objects."""

    def create_gate(
        self,
        inputs: Sequence[layout_object_id],
        function: mnt.pyfiction.synthesis.dynamic_truth_table,
        t: coordinate | tuple[int, int] | tuple[int, int, int],
    ) -> layout_object_id:
        """
        Place a gate defined by a truth table.

        Args:
            inputs: Source IDs in truth-table variable order. Omitted trailing ports remain disconnected.
            function: Truth table defining the gate function and the number of input ports.
            t: Placement coordinate.

        Returns:
            The new object ID. The one-input identity function creates a wire.

        Raises:
            ValueError: The tile is occupied, an input ID is invalid, or there are too many inputs.
        """

    def object_function(self, object: layout_object_id) -> mnt.pyfiction.synthesis.dynamic_truth_table:
        """
        Look up the Boolean function of an object.

        Args:
            object: ID of the object in this layout.

        Returns:
            The dynamic truth table for the object.

        Raises:
            ValueError: The ID does not refer to a live object in this layout.
        """

    def size(self) -> int:
        """
        Return the number of placed objects, including gates, wires, and terminals.
        """

    def fanin_size(self, object: layout_object_id) -> int:
        """
        Count connected input ports.

        Args:
            object: ID of the object in this layout.

        Returns:
            The number of connected inputs, counting repeated sources separately.

        Raises:
            ValueError: The ID does not refer to a live object in this layout.
        """

    def fanout_size(self, object: layout_object_id) -> int:
        """
        Count the input ports driven by an object.

        Args:
            object: ID of the object in this layout.

        Returns:
            The number of sinks, counting multiple ports on the same destination separately.

        Raises:
            ValueError: The ID does not refer to a live object in this layout.
        """

    def input_count(self, object: layout_object_id) -> int:
        """
        Look up the number of input ports.

        Args:
            object: ID of the object in this layout.

        Returns:
            The total number of ports, including disconnected ones.

        Raises:
            ValueError: The ID does not refer to a live object in this layout.
        """

    def find_object(self, t: coordinate | tuple[int, int] | tuple[int, int, int]) -> layout_object_id | None:
        """
        Look up a tile occupant.

        Args:
            t: Tile coordinate.

        Returns:
            The object ID, or None if the tile is empty.
        """

    def contains(self, object: layout_object_id) -> bool:
        """
        Check an object ID without raising an exception for a stale ID.

        Args:
            object: ID of the object in this layout.

        Returns:
            True if the index and generation identify a live object in this layout.
        """

    def get_tile(self, object: layout_object_id) -> coordinate:
        """
        Locate a placed object.

        Args:
            object: ID of the object in this layout.

        Returns:
            The coordinate of the occupied tile.

        Raises:
            ValueError: The ID does not refer to a live object in this layout.
        """

    def source(self, input: layout_input_port) -> layout_object_id | None:
        """
        Look up the driver of an input port.

        Args:
            input: Destination input port.

        Returns:
            The source object ID, or None if disconnected.

        Raises:
            ValueError: An object ID does not refer to a live object in this layout.
            IndexError: The input index exceeds the destination's input range.
        """

    def connect(self, source: layout_object_id, input: layout_input_port) -> None:
        """
        Connect a source to an input port, replacing any existing connection.

        Args:
            source: ID of the object supplying the signal.
            input: Destination input port.

        Raises:
            ValueError: An object ID does not refer to a live object in this layout.
            IndexError: The input index exceeds the destination's input range.
        """

    def disconnect(self, input: layout_input_port) -> None:
        """
        Remove the connection to an input port if present.

        Args:
            input: Destination input port.

        Raises:
            ValueError: An object ID does not refer to a live object in this layout.
            IndexError: The input index exceeds the destination's input range.
        """

    def remove(self, object: layout_object_id) -> None:
        """
        Delete an object and its connections, invalidating its ID.

        Args:
            object: ID of the object in this layout.

        Raises:
            ValueError: The ID does not refer to a live object in this layout.
        """

    def move_object(
        self, object: layout_object_id, t: coordinate | tuple[int, int] | tuple[int, int, int]
    ) -> layout_object_id:
        """
        Move an object without changing its ID or connections.

        Args:
            object: ID of the object in this layout.
            t: Destination coordinate.

        Returns:
            The original object ID.

        Raises:
            ValueError: The ID is invalid or another object occupies the destination.
        """

    def pi_at(self, index: int) -> layout_object_id:
        """
        Look up a primary input by position.

        Args:
            index: Zero-based position in the declared input order.

        Returns:
            The input object ID.

        Raises:
            IndexError: The input index is out of range.
        """

    def po_at(self, index: int) -> layout_object_id:
        """
        Look up a primary output by position.

        Args:
            index: Zero-based position in the declared output order.

        Returns:
            The output object ID.

        Raises:
            IndexError: The output index is out of range.
        """

    def set_input_order(self, order: Sequence[layout_object_id]) -> None:
        """
        Set the declared primary input order.

        Args:
            order: Sequence containing each primary input ID exactly once.

        Raises:
            ValueError: The sequence is not a permutation of all primary input IDs.
        """

    def set_output_order(self, order: Sequence[layout_object_id]) -> None:
        """
        Set the declared primary output order.

        Args:
            order: Sequence containing each primary output ID exactly once.

        Raises:
            ValueError: The sequence is not a permutation of all primary output IDs.
        """

    def set_name(self, object: layout_object_id, name: str) -> None:
        """
        Rename a placed object.

        Args:
            object: ID of the object in this layout.
            name: New name. Use an empty string to remove the name.

        Raises:
            ValueError: The ID does not refer to a live object in this layout.
        """

    def inputs(self, object: layout_object_id) -> list[layout_object_id | None]:
        """
        List the sources connected to an object.

        Args:
            object: ID of the object in this layout.

        Returns:
            A list of source IDs in port order, with None for each disconnected port.

        Raises:
            ValueError: The ID does not refer to a live object in this layout.
        """

    def sinks(self, object: layout_object_id) -> list[layout_input_port]:
        """
        List the ports driven by an object, regardless of physical routing constraints.

        Args:
            object: ID of the object in this layout.

        Returns:
            A list of destination input ports in unspecified order. Several ports can belong to one destination.

        Raises:
            ValueError: The ID does not refer to a live object in this layout.
        """

    def clear_tile(self, t: coordinate | tuple[int, int] | tuple[int, int, int]) -> None:
        """
        Remove the occupant and all its connections if the tile is occupied.

        Args:
            t: Tile coordinate.
        """

    def is_gate_tile(self, t: coordinate | tuple[int, int] | tuple[int, int, int]) -> bool:
        """
        Check a tile for logic.

        Args:
            t: Tile coordinate.

        Returns:
            True if a logic gate occupies the tile.
        """

    def is_wire_tile(self, t: coordinate | tuple[int, int] | tuple[int, int, int]) -> bool:
        """
        Check a tile for wiring.

        Args:
            t: Tile coordinate.

        Returns:
            True if a wire occupies the tile.
        """

    def is_empty_tile(self, t: coordinate | tuple[int, int] | tuple[int, int, int]) -> bool:
        """
        Check a tile for occupancy.

        Args:
            t: Tile coordinate.

        Returns:
            True if the tile contains no object.
        """

    def pis(self) -> list[layout_object_id]:
        """Return the list of primary input IDs in declared order."""

    def pos(self) -> list[layout_object_id]:
        """Return the list of primary output IDs in declared order."""

    def gates(self) -> list[layout_object_id]:
        """Return a list of logic gate IDs, excluding wires and terminals."""

    def wires(self) -> list[layout_object_id]:
        """Return a list of wire IDs, including branching wires."""

    def incoming_data_flow(self, t: coordinate | tuple[int, int] | tuple[int, int, int]) -> list[coordinate]:
        """
        List physically adjacent sources that satisfy the clocking rules.

        Args:
            t: Tile coordinate.

        Returns:
            A list of source coordinates in input order. Repeated connections give repeated coordinates.
        """

    def outgoing_data_flow(self, t: coordinate | tuple[int, int] | tuple[int, int, int]) -> list[coordinate]:
        """
        List physically adjacent destinations that satisfy the clocking rules.

        Args:
            t: Tile coordinate.

        Returns:
            A list of destination coordinates in unspecified order, repeated once per connected input port.
        """

    def is_incoming_signal(
        self,
        t: coordinate | tuple[int, int] | tuple[int, int, int],
        s: coordinate | tuple[int, int] | tuple[int, int, int] | None,
    ) -> bool:
        """
        Check for an incoming signal with valid adjacency and clocking.

        Args:
            t: Tile coordinate.
            s: Source coordinate to match. None never matches.

        Returns:
            True if a driver matches the given column and row and differs from s by at most one layer.
        """

    def has_no_incoming_signal(self, t: coordinate | tuple[int, int] | tuple[int, int, int]) -> bool:
        """
        Check for missing incoming signals.

        Args:
            t: Tile coordinate.

        Returns:
            True if no adjacent driver satisfies the clocking rules.
        """

    def has_northern_incoming_signal(self, t: coordinate | tuple[int, int] | tuple[int, int, int]) -> bool:
        """
        Check for a signal from the north.

        Args:
            t: Tile coordinate.

        Returns:
            True if the northern neighbor drives the tile under the current clocking.
        """

    def has_north_eastern_incoming_signal(self, t: coordinate | tuple[int, int] | tuple[int, int, int]) -> bool:
        """
        Check for a signal from the northeast.

        Args:
            t: Tile coordinate.

        Returns:
            True if the northeastern neighbor drives the tile under the current clocking.
        """

    def has_eastern_incoming_signal(self, t: coordinate | tuple[int, int] | tuple[int, int, int]) -> bool:
        """
        Check for a signal from the east.

        Args:
            t: Tile coordinate.

        Returns:
            True if the eastern neighbor drives the tile under the current clocking.
        """

    def has_south_eastern_incoming_signal(self, t: coordinate | tuple[int, int] | tuple[int, int, int]) -> bool:
        """
        Check for a signal from the southeast.

        Args:
            t: Tile coordinate.

        Returns:
            True if the southeastern neighbor drives the tile under the current clocking.
        """

    def has_southern_incoming_signal(self, t: coordinate | tuple[int, int] | tuple[int, int, int]) -> bool:
        """
        Check for a signal from the south.

        Args:
            t: Tile coordinate.

        Returns:
            True if the southern neighbor drives the tile under the current clocking.
        """

    def has_south_western_incoming_signal(self, t: coordinate | tuple[int, int] | tuple[int, int, int]) -> bool:
        """
        Check for a signal from the southwest.

        Args:
            t: Tile coordinate.

        Returns:
            True if the southwestern neighbor drives the tile under the current clocking.
        """

    def has_western_incoming_signal(self, t: coordinate | tuple[int, int] | tuple[int, int, int]) -> bool:
        """
        Check for a signal from the west.

        Args:
            t: Tile coordinate.

        Returns:
            True if the western neighbor drives the tile under the current clocking.
        """

    def has_north_western_incoming_signal(self, t: coordinate | tuple[int, int] | tuple[int, int, int]) -> bool:
        """
        Check for a signal from the northwest.

        Args:
            t: Tile coordinate.

        Returns:
            True if the northwestern neighbor drives the tile under the current clocking.
        """

    def is_outgoing_signal(
        self,
        t: coordinate | tuple[int, int] | tuple[int, int, int],
        s: coordinate | tuple[int, int] | tuple[int, int, int] | None,
    ) -> bool:
        """
        Check for an outgoing signal with valid adjacency and clocking.

        Args:
            t: Tile coordinate.
            s: Destination coordinate to match. None never matches.

        Returns:
            True if a sink matches the given column and row and differs from s by at most one layer.
        """

    def has_no_outgoing_signal(self, t: coordinate | tuple[int, int] | tuple[int, int, int]) -> bool:
        """
        Check for missing outgoing signals.

        Args:
            t: Tile coordinate.

        Returns:
            True if no adjacent sink satisfies the clocking rules.
        """

    def has_northern_outgoing_signal(self, t: coordinate | tuple[int, int] | tuple[int, int, int]) -> bool:
        """
        Check for a signal to the north.

        Args:
            t: Tile coordinate.

        Returns:
            True if the tile drives its northern neighbor under the current clocking.
        """

    def has_north_eastern_outgoing_signal(self, t: coordinate | tuple[int, int] | tuple[int, int, int]) -> bool:
        """
        Check for a signal to the northeast.

        Args:
            t: Tile coordinate.

        Returns:
            True if the tile drives its northeastern neighbor under the current clocking.
        """

    def has_eastern_outgoing_signal(self, t: coordinate | tuple[int, int] | tuple[int, int, int]) -> bool:
        """
        Check for a signal to the east.

        Args:
            t: Tile coordinate.

        Returns:
            True if the tile drives its eastern neighbor under the current clocking.
        """

    def has_south_eastern_outgoing_signal(self, t: coordinate | tuple[int, int] | tuple[int, int, int]) -> bool:
        """
        Check for a signal to the southeast.

        Args:
            t: Tile coordinate.

        Returns:
            True if the tile drives its southeastern neighbor under the current clocking.
        """

    def has_southern_outgoing_signal(self, t: coordinate | tuple[int, int] | tuple[int, int, int]) -> bool:
        """
        Check for a signal to the south.

        Args:
            t: Tile coordinate.

        Returns:
            True if the tile drives its southern neighbor under the current clocking.
        """

    def has_south_western_outgoing_signal(self, t: coordinate | tuple[int, int] | tuple[int, int, int]) -> bool:
        """
        Check for a signal to the southwest.

        Args:
            t: Tile coordinate.

        Returns:
            True if the tile drives its southwestern neighbor under the current clocking.
        """

    def has_western_outgoing_signal(self, t: coordinate | tuple[int, int] | tuple[int, int, int]) -> bool:
        """
        Check for a signal to the west.

        Args:
            t: Tile coordinate.

        Returns:
            True if the tile drives its western neighbor under the current clocking.
        """

    def has_north_western_outgoing_signal(self, t: coordinate | tuple[int, int] | tuple[int, int, int]) -> bool:
        """
        Check for a signal to the northwest.

        Args:
            t: Tile coordinate.

        Returns:
            True if the tile drives its northwestern neighbor under the current clocking.
        """

    def bounding_box(self) -> tuple[coordinate | None, coordinate | None]:
        """
        Find the smallest rectangle covering occupied positions on all layers, including those outside the grid.

        Returns:
            The inclusive minimum and maximum corners at z = 0, or (None, None) for an empty layout.
        """

    def assign_synchronization_element(
        self, coordinate: coordinate | tuple[int, int] | tuple[int, int, int], delay: int
    ) -> None:
        """
        Extend the Hold phase of a clock zone.

        Args:
            coordinate: Clock zone coordinate, including its layer.
            delay: Additional full clock cycles from 0 to 255. Zero removes the synchronization element.

        Raises:
            TypeError: The delay is outside the range 0 to 255.
            MemoryError: The synchronization element cannot be allocated.
        """

    def is_synchronization_element(self, coordinate: coordinate | tuple[int, int] | tuple[int, int, int]) -> bool:
        """
        Check whether a zone has a synchronization element.

        Args:
            coordinate: Clock zone coordinate, including its layer.

        Returns:
            True if the zone has a nonzero Hold extension.
        """

    def get_synchronization_element(self, coordinate: coordinate | tuple[int, int] | tuple[int, int, int]) -> int:
        """
        Look up the Hold extension of a clock zone.

        Args:
            coordinate: Clock zone coordinate, including its layer.

        Returns:
            The number of extra clock cycles, or zero if no synchronization element is present.
        """

    def num_se(self) -> int:
        """Return the number of clock zones with a nonzero Hold extension."""

class shifted_cartesian_gate_layout(shifted_cartesian_layout):
    """
    A clocked grid of logic gates, wires, and primary inputs and outputs.

    Moving an object preserves its ID. Methods that need a live object raise
    ``ValueError`` for a removed object, a stale generation, or an invalid slot.
    Use ``contains`` to check an ID. Copies have independent state.

    Input ports are numbered from zero in truth-table variable order. Each
    connected port counts as a sink, even when several share a source. You can
    place objects outside the grid and connect them without enforcing adjacency
    or clocking. Data flow queries check both adjacency and clocking.
    """

    @overload
    def __init__(self, arrangement: arrangement) -> None:
        """
        Create an empty gate layout with four-phase open clocking.

        Args:
            arrangement: Which rows or columns to shift.
        """

    @overload
    def __init__(self, arrangement: arrangement, extent: extent | tuple[int, int] | tuple[int, int, int]) -> None:
        """
        Create a gate layout with four-phase open clocking.

        Every zone starts at phase zero. Use ``assign_clock_number`` to set individual phases.

        Args:
            arrangement: Which rows or columns to shift.
            extent: Axis counts as an extent or a (width, height) or (width, height, layers) tuple.

        Raises:
            IndexError: The layout would have more than two layers.
        """

    @overload
    def __init__(
        self,
        arrangement: arrangement,
        extent: extent | tuple[int, int] | tuple[int, int, int],
        clocking_scheme: str = "2DDWave",
        layout_name: str = "",
    ) -> None:
        """
        Create a gate layout with a predefined clocking scheme.

        Args:
            arrangement: Which rows or columns to shift.
            extent: Axis counts as an extent or a (width, height) or (width, height, layers) tuple.
            clocking_scheme: Case-insensitive scheme name, optionally ending in 3 or 4 to
                select the phase count. Defaults to 2DDWave for this overload.
            layout_name: Name for the layout. Defaults to an empty string.

        Raises:
            ValueError: The clocking scheme name or requested phase count is unsupported.
            IndexError: The layout would have more than two layers.
        """

    def assign_clock_number(self, cz: coordinate | tuple[int, int] | tuple[int, int, int], cn: int) -> None:
        """
        Override the phase of a clock zone.

        Args:
            cz: Clock zone coordinate. The layer index is ignored.
            cn: Clock number from 0 to 255, reduced modulo the number of phases.

        Raises:
            TypeError: The clock number is outside the range 0 to 255.
            MemoryError: The clock override cannot be allocated.
        """

    def get_clock_number(self, cz: coordinate | tuple[int, int] | tuple[int, int, int]) -> int:
        """
        Look up a clock phase.

        Args:
            cz: Clock zone coordinate. The layer index is ignored.

        Returns:
            The clock number for this row and column, including any override.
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
        """

    def is_incoming_clocked(
        self,
        cz1: coordinate | tuple[int, int] | tuple[int, int, int],
        cz2: coordinate | tuple[int, int] | tuple[int, int, int],
    ) -> bool:
        """
        Check whether clocking permits flow from cz2 into cz1.

        Args:
            cz1: Receiving zone.
            cz2: Sending zone.

        Returns:
            True for distinct coordinates if the phase of cz1 is one greater than
            that of cz2 modulo ``num_clocks()``, or either has a synchronization element.
        """

    def is_outgoing_clocked(
        self,
        cz1: coordinate | tuple[int, int] | tuple[int, int, int],
        cz2: coordinate | tuple[int, int] | tuple[int, int, int],
    ) -> bool:
        """
        Check whether clocking permits flow from cz1 into cz2.

        Args:
            cz1: Sending zone.
            cz2: Receiving zone.

        Returns:
            True for distinct coordinates if the phase of cz2 is one greater than
            that of cz1 modulo ``num_clocks()``, or either has a synchronization element.
        """

    def incoming_clocked_zones(self, cz: coordinate | tuple[int, int] | tuple[int, int, int]) -> list[coordinate]:
        """
        Find neighbors that can drive this zone.

        Args:
            cz: Clock zone coordinate.

        Returns:
            A list of adjacent zones whose clocking permits incoming signals, regardless of occupancy.
        """

    def outgoing_clocked_zones(self, cz: coordinate | tuple[int, int] | tuple[int, int, int]) -> list[coordinate]:
        """
        Find neighbors that this zone can drive.

        Args:
            cz: Clock zone coordinate.

        Returns:
            A list of adjacent zones whose clocking permits outgoing signals, regardless of occupancy.
        """

    def in_degree(self, cz: coordinate | tuple[int, int] | tuple[int, int, int]) -> int:
        """
        Count possible incoming directions.

        Args:
            cz: Clock zone coordinate.

        Returns:
            The number of adjacent zones that can drive this zone under the current clocking.
        """

    def out_degree(self, cz: coordinate | tuple[int, int] | tuple[int, int, int]) -> int:
        """
        Count possible outgoing directions.

        Args:
            cz: Clock zone coordinate.

        Returns:
            The number of adjacent zones this zone can drive under the current clocking.
        """

    def degree(self, cz: coordinate | tuple[int, int] | tuple[int, int, int]) -> int:
        """
        Count distinct clock-compatible neighbors.

        Args:
            cz: Clock zone coordinate.

        Returns:
            The number of neighbors allowing flow in either direction. Bidirectional neighbors count once.
        """

    def replace_clocking_scheme(self, name: str) -> None:
        """
        Change the scheme and discard clock number overrides. Synchronization elements stay in place.

        Args:
            name: Case-insensitive scheme name. Append 3 or 4 to select a supported
                phase count. BANCS defaults to 3 phases and other schemes to 4.
                ``2DDWAVEHEX`` selects ``2DDWAVE`` on non-hexagonal layouts.

        Raises:
            ValueError: The clocking scheme name or requested phase count is unsupported.
            MemoryError: The new scheme cannot be allocated.
        """

    def obstruct_coordinate(self, c: coordinate | tuple[int, int] | tuple[int, int, int]) -> None:
        """
        Block a position for routing.

        Args:
            c: Coordinate to block.

        Raises:
            MemoryError: The restriction cannot be allocated.
        """

    def obstruct_connection(
        self,
        src: coordinate | tuple[int, int] | tuple[int, int, int],
        tgt: coordinate | tuple[int, int] | tuple[int, int, int],
    ) -> None:
        """
        Block a directed routing step without changing the reverse direction.

        Args:
            src: Starting coordinate.
            tgt: Destination coordinate.

        Raises:
            MemoryError: The restriction cannot be allocated.
        """

    def clear_obstructed_coordinate(self, c: coordinate | tuple[int, int] | tuple[int, int, int]) -> None:
        """
        Remove an explicit position restriction if present.

        Args:
            c: Coordinate to unblock.
        """

    def clear_obstructed_connection(
        self,
        src: coordinate | tuple[int, int] | tuple[int, int, int],
        tgt: coordinate | tuple[int, int] | tuple[int, int, int],
    ) -> None:
        """
        Remove an explicit directed restriction if present.

        Args:
            src: Starting coordinate.
            tgt: Destination coordinate.
        """

    def clear_obstructed_coordinates(self) -> None:
        """
        Remove all explicit position restrictions and leave connection restrictions in place.
        """

    def clear_obstructed_connections(self) -> None:
        """
        Remove all explicit connection restrictions and leave position restrictions in place.
        """

    def obstructed_coordinates(self) -> list[coordinate]:
        """Return a list of explicitly blocked coordinates in unspecified order."""

    def obstructed_connections(self) -> list[tuple[coordinate, coordinate]]:
        """
        Return a list of explicitly blocked (source, destination) pairs in unspecified order.
        """

    def is_obstructed_coordinate(self, c: coordinate | tuple[int, int] | tuple[int, int, int]) -> bool:
        """
        Check whether a tile is blocked for routing.

        Args:
            c: Tile coordinate.

        Returns:
            True if the tile is occupied or explicitly blocked.
        """

    def is_obstructed_connection(
        self,
        src: coordinate | tuple[int, int] | tuple[int, int, int],
        tgt: coordinate | tuple[int, int] | tuple[int, int, int],
    ) -> bool:
        """
        Check whether a directed step is blocked for routing.

        Args:
            src: Starting coordinate.
            tgt: Destination coordinate.

        Returns:
            True if the step is explicitly blocked or already carries a physical signal.
        """

    def create_pi(self, name: str, t: coordinate | tuple[int, int] | tuple[int, int, int]) -> layout_object_id:
        """
        Place a primary input.

        Args:
            name: Input name.
            t: Placement coordinate.

        Returns:
            The new input ID.

        Raises:
            ValueError: The tile is occupied.
        """

    @overload
    def create_po(
        self, s: layout_object_id, name: str, t: coordinate | tuple[int, int] | tuple[int, int, int]
    ) -> layout_object_id:
        """
        Place a primary output and connect its input.

        Args:
            s: ID of the object driving this output.
            name: Output name.
            t: Placement coordinate.

        Returns:
            The new output ID.

        Raises:
            ValueError: The tile is occupied or the source ID is invalid.
        """

    @overload
    def create_po(self, name: str, t: coordinate | tuple[int, int] | tuple[int, int, int]) -> layout_object_id:
        """
        Place a primary output with a disconnected input.

        Args:
            name: Output name.
            t: Placement coordinate.

        Returns:
            The new output ID.

        Raises:
            ValueError: The tile is occupied.
        """

    def is_pi(self, n: layout_object_id) -> bool:
        """
        Check whether an object is a primary input.

        Args:
            n: Object ID.

        Returns:
            True for an input terminal.

        Raises:
            ValueError: The ID does not refer to a live object in this layout.
        """

    def is_po(self, n: layout_object_id) -> bool:
        """
        Check whether an object is a primary output.

        Args:
            n: Object ID.

        Returns:
            True for an output terminal.

        Raises:
            ValueError: The ID does not refer to a live object in this layout.
        """

    def is_pi_tile(self, t: coordinate | tuple[int, int] | tuple[int, int, int]) -> bool:
        """
        Check a tile for a primary input.

        Args:
            t: Tile coordinate.

        Returns:
            True if an input terminal occupies the tile.
        """

    def is_po_tile(self, t: coordinate | tuple[int, int] | tuple[int, int, int]) -> bool:
        """
        Check a tile for a primary output.

        Args:
            t: Tile coordinate.

        Returns:
            True if an output terminal occupies the tile.
        """

    def is_inv(self, arg: layout_object_id, /) -> bool:
        """
        Check for an inverter.

        Args:
            arg: Object ID, passed positionally.

        Returns:
            True if the object negates its input.

        Raises:
            ValueError: The ID does not refer to a live object in this layout.
        """

    def is_and(self, arg: layout_object_id, /) -> bool:
        """
        Check for an AND gate.

        Args:
            arg: Object ID, passed positionally.

        Returns:
            True if the object computes the conjunction of two inputs.

        Raises:
            ValueError: The ID does not refer to a live object in this layout.
        """

    def is_nand(self, arg: layout_object_id, /) -> bool:
        """
        Check for a NAND gate.

        Args:
            arg: Object ID, passed positionally.

        Returns:
            True if the object computes the negated conjunction of two inputs.

        Raises:
            ValueError: The ID does not refer to a live object in this layout.
        """

    def is_or(self, arg: layout_object_id, /) -> bool:
        """
        Check for an OR gate.

        Args:
            arg: Object ID, passed positionally.

        Returns:
            True if the object computes the disjunction of two inputs.

        Raises:
            ValueError: The ID does not refer to a live object in this layout.
        """

    def is_nor(self, arg: layout_object_id, /) -> bool:
        """
        Check for a NOR gate.

        Args:
            arg: Object ID, passed positionally.

        Returns:
            True if the object computes the negated disjunction of two inputs.

        Raises:
            ValueError: The ID does not refer to a live object in this layout.
        """

    def is_xor(self, arg: layout_object_id, /) -> bool:
        """
        Check for an XOR gate.

        Args:
            arg: Object ID, passed positionally.

        Returns:
            True if the object computes the exclusive OR of two inputs.

        Raises:
            ValueError: The ID does not refer to a live object in this layout.
        """

    def is_xnor(self, arg: layout_object_id, /) -> bool:
        """
        Check for an XNOR gate.

        Args:
            arg: Object ID, passed positionally.

        Returns:
            True if the object tests its two inputs for equality.

        Raises:
            ValueError: The ID does not refer to a live object in this layout.
        """

    def is_lt(self, arg: layout_object_id, /) -> bool:
        """
        Check for a less-than gate.

        Args:
            arg: Object ID, passed positionally.

        Returns:
            True if the object tests whether the second input is less than the first.

        Raises:
            ValueError: The ID does not refer to a live object in this layout.
        """

    def is_le(self, arg: layout_object_id, /) -> bool:
        """
        Check for a less-than-or-equal gate.

        Args:
            arg: Object ID, passed positionally.

        Returns:
            True if the object tests whether the second input is at most the first.

        Raises:
            ValueError: The ID does not refer to a live object in this layout.
        """

    def is_gt(self, arg: layout_object_id, /) -> bool:
        """
        Check for a greater-than gate.

        Args:
            arg: Object ID, passed positionally.

        Returns:
            True if the object tests whether the second input is greater than the first.

        Raises:
            ValueError: The ID does not refer to a live object in this layout.
        """

    def is_ge(self, arg: layout_object_id, /) -> bool:
        """
        Check for a greater-than-or-equal gate.

        Args:
            arg: Object ID, passed positionally.

        Returns:
            True if the object tests whether the second input is at least the first.

        Raises:
            ValueError: The ID does not refer to a live object in this layout.
        """

    def is_maj(self, arg: layout_object_id, /) -> bool:
        """
        Check for a majority gate.

        Args:
            arg: Object ID, passed positionally.

        Returns:
            True if the object computes the majority of three inputs.

        Raises:
            ValueError: The ID does not refer to a live object in this layout.
        """

    def is_fanout(self, arg: layout_object_id, /) -> bool:
        """
        Check for a branching buffer.

        Args:
            arg: Object ID, passed positionally.

        Returns:
            True if the object computes the identity function and drives more than one input port.

        Raises:
            ValueError: The ID does not refer to a live object in this layout.
        """

    def is_buf(self, arg: layout_object_id, /) -> bool:
        """
        Check the buffer function.

        Args:
            arg: Object ID, passed positionally.

        Returns:
            True if the object passes a single input through unchanged.

        Raises:
            ValueError: The ID does not refer to a live object in this layout.
        """

    def is_wire(self, arg: layout_object_id, /) -> bool:
        """
        Check the object role.

        Args:
            arg: Object ID, passed positionally.

        Returns:
            True if the object is a wire.

        Raises:
            ValueError: The ID does not refer to a live object in this layout.
        """

    def set_layout_name(self, name: str) -> None:
        """
        Rename the layout.

        Args:
            name: New layout name. Use an empty string to clear it.
        """

    def get_layout_name(self) -> str:
        """Return the layout name, or an empty string if unnamed."""

    def clone(self) -> shifted_cartesian_gate_layout:
        """
        Copy the grid, clocking, restrictions, and all placed objects.

        Returns:
            An independent layout with the same object IDs and connections.
        """

    @override
    def __copy__(self) -> shifted_cartesian_gate_layout:
        """
        Copy the layout and its contents.

        Returns:
            An independent layout.
        """

    @override
    def __deepcopy__(self, memo: dict[int, Any]) -> shifted_cartesian_gate_layout:
        """
        Copy the layout and its contents.

        Args:
            memo: Dictionary supplied by copy.deepcopy.

        Returns:
            An independent layout.
        """

    def set_input_name(self, index: int, name: str) -> None:
        """
        Rename a primary input.

        Args:
            index: Zero-based position in the declared input order.
            name: New name. Use an empty string to remove the name.

        Raises:
            IndexError: The input index is out of range.
        """

    def get_input_name(self, index: int) -> str:
        """
        Look up a primary input name.

        Args:
            index: Zero-based position in the declared input order.

        Returns:
            The input name, or an empty string if unnamed.

        Raises:
            IndexError: The input index is out of range.
        """

    def set_output_name(self, index: int, name: str) -> None:
        """
        Rename a primary output.

        Args:
            index: Zero-based position in the declared output order.
            name: New name. Use an empty string to remove the name.

        Raises:
            IndexError: The output index is out of range.
        """

    def get_output_name(self, index: int) -> str:
        """
        Look up a primary output name.

        Args:
            index: Zero-based position in the declared output order.

        Returns:
            The output name, or an empty string if unnamed.

        Raises:
            IndexError: The output index is out of range.
        """

    def get_name(self, object: layout_object_id) -> str:
        """
        Look up a placed object by ID.

        Args:
            object: ID of the object in this layout.

        Returns:
            The object name, or an empty string if unnamed.

        Raises:
            ValueError: The ID does not refer to a live object in this layout.
        """

    @overload
    def create_buf(
        self, a: layout_object_id, t: coordinate | tuple[int, int] | tuple[int, int, int]
    ) -> layout_object_id:
        """
        Place a wire driven by an existing object.

        Args:
            a: Source object ID.
            t: Placement coordinate.

        Returns:
            The new wire ID.

        Raises:
            ValueError: The tile is occupied or the source ID is invalid.
        """

    @overload
    def create_buf(self, t: coordinate | tuple[int, int] | tuple[int, int, int]) -> layout_object_id:
        """
        Place a wire with a disconnected input.

        Args:
            t: Placement coordinate.

        Returns:
            The new wire ID.

        Raises:
            ValueError: The tile is occupied.
        """

    def create_not(
        self, a: layout_object_id, t: coordinate | tuple[int, int] | tuple[int, int, int]
    ) -> layout_object_id:
        """
        Place an inverter.

        Args:
            a: Input object ID.
            t: Placement coordinate.

        Returns:
            The new inverter ID.

        Raises:
            ValueError: The tile is occupied or the input ID is invalid.
        """

    def create_and(
        self, a: layout_object_id, b: layout_object_id, t: coordinate | tuple[int, int] | tuple[int, int, int]
    ) -> layout_object_id:
        """
        Place a two-input AND gate.

        Args:
            a: First input object ID.
            b: Second input object ID.
            t: Placement coordinate.

        Returns:
            The new gate ID.

        Raises:
            ValueError: The tile is occupied or an input ID is invalid.
        """

    def create_nand(
        self, a: layout_object_id, b: layout_object_id, t: coordinate | tuple[int, int] | tuple[int, int, int]
    ) -> layout_object_id:
        """
        Place a two-input NAND gate.

        Args:
            a: First input object ID.
            b: Second input object ID.
            t: Placement coordinate.

        Returns:
            The new gate ID.

        Raises:
            ValueError: The tile is occupied or an input ID is invalid.
        """

    def create_or(
        self, a: layout_object_id, b: layout_object_id, t: coordinate | tuple[int, int] | tuple[int, int, int]
    ) -> layout_object_id:
        """
        Place a two-input OR gate.

        Args:
            a: First input object ID.
            b: Second input object ID.
            t: Placement coordinate.

        Returns:
            The new gate ID.

        Raises:
            ValueError: The tile is occupied or an input ID is invalid.
        """

    def create_nor(
        self, a: layout_object_id, b: layout_object_id, t: coordinate | tuple[int, int] | tuple[int, int, int]
    ) -> layout_object_id:
        """
        Place a two-input NOR gate.

        Args:
            a: First input object ID.
            b: Second input object ID.
            t: Placement coordinate.

        Returns:
            The new gate ID.

        Raises:
            ValueError: The tile is occupied or an input ID is invalid.
        """

    def create_xor(
        self, a: layout_object_id, b: layout_object_id, t: coordinate | tuple[int, int] | tuple[int, int, int]
    ) -> layout_object_id:
        """
        Place a two-input XOR gate.

        Args:
            a: First input object ID.
            b: Second input object ID.
            t: Placement coordinate.

        Returns:
            The new gate ID.

        Raises:
            ValueError: The tile is occupied or an input ID is invalid.
        """

    def create_xnor(
        self, a: layout_object_id, b: layout_object_id, t: coordinate | tuple[int, int] | tuple[int, int, int]
    ) -> layout_object_id:
        """
        Place a two-input XNOR gate.

        Args:
            a: First input object ID.
            b: Second input object ID.
            t: Placement coordinate.

        Returns:
            The new gate ID.

        Raises:
            ValueError: The tile is occupied or an input ID is invalid.
        """

    def create_lt(
        self, a: layout_object_id, b: layout_object_id, t: coordinate | tuple[int, int] | tuple[int, int, int]
    ) -> layout_object_id:
        """
        Place a gate that computes ``b < a``.

        Args:
            a: First input object ID.
            b: Second input object ID.
            t: Placement coordinate.

        Returns:
            The new gate ID.

        Raises:
            ValueError: The tile is occupied or an input ID is invalid.
        """

    def create_le(
        self, a: layout_object_id, b: layout_object_id, t: coordinate | tuple[int, int] | tuple[int, int, int]
    ) -> layout_object_id:
        """
        Place a gate that computes ``b <= a``.

        Args:
            a: First input object ID.
            b: Second input object ID.
            t: Placement coordinate.

        Returns:
            The new gate ID.

        Raises:
            ValueError: The tile is occupied or an input ID is invalid.
        """

    def create_gt(
        self, a: layout_object_id, b: layout_object_id, t: coordinate | tuple[int, int] | tuple[int, int, int]
    ) -> layout_object_id:
        """
        Place a gate that computes ``b > a``.

        Args:
            a: First input object ID.
            b: Second input object ID.
            t: Placement coordinate.

        Returns:
            The new gate ID.

        Raises:
            ValueError: The tile is occupied or an input ID is invalid.
        """

    def create_ge(
        self, a: layout_object_id, b: layout_object_id, t: coordinate | tuple[int, int] | tuple[int, int, int]
    ) -> layout_object_id:
        """
        Place a gate that computes ``b >= a``.

        Args:
            a: First input object ID.
            b: Second input object ID.
            t: Placement coordinate.

        Returns:
            The new gate ID.

        Raises:
            ValueError: The tile is occupied or an input ID is invalid.
        """

    def create_maj(
        self,
        a: layout_object_id,
        b: layout_object_id,
        c: layout_object_id,
        t: coordinate | tuple[int, int] | tuple[int, int, int],
    ) -> layout_object_id:
        """
        Place a gate that outputs the majority of its three inputs.

        Args:
            a: First input object ID.
            b: Second input object ID.
            c: Third input object ID.
            t: Placement coordinate.

        Returns:
            The new gate ID.

        Raises:
            ValueError: The tile is occupied or an input ID is invalid.
        """

    def num_pis(self) -> int:
        """Return the number of primary inputs."""

    def num_pos(self) -> int:
        """Return the number of primary outputs."""

    def num_gates(self) -> int:
        """Return the number of logic gates, excluding wires and terminals."""

    def num_wires(self) -> int:
        """Return the number of wires, including branching wires."""

    def num_crossings(self) -> int:
        """
        Return the number of wires on layer one directly above occupied ground tiles.
        """

    def is_empty(self) -> bool:
        """Return True if there are no placed objects."""

    def create_gate(
        self,
        inputs: Sequence[layout_object_id],
        function: mnt.pyfiction.synthesis.dynamic_truth_table,
        t: coordinate | tuple[int, int] | tuple[int, int, int],
    ) -> layout_object_id:
        """
        Place a gate defined by a truth table.

        Args:
            inputs: Source IDs in truth-table variable order. Omitted trailing ports remain disconnected.
            function: Truth table defining the gate function and the number of input ports.
            t: Placement coordinate.

        Returns:
            The new object ID. The one-input identity function creates a wire.

        Raises:
            ValueError: The tile is occupied, an input ID is invalid, or there are too many inputs.
        """

    def object_function(self, object: layout_object_id) -> mnt.pyfiction.synthesis.dynamic_truth_table:
        """
        Look up the Boolean function of an object.

        Args:
            object: ID of the object in this layout.

        Returns:
            The dynamic truth table for the object.

        Raises:
            ValueError: The ID does not refer to a live object in this layout.
        """

    def size(self) -> int:
        """
        Return the number of placed objects, including gates, wires, and terminals.
        """

    def fanin_size(self, object: layout_object_id) -> int:
        """
        Count connected input ports.

        Args:
            object: ID of the object in this layout.

        Returns:
            The number of connected inputs, counting repeated sources separately.

        Raises:
            ValueError: The ID does not refer to a live object in this layout.
        """

    def fanout_size(self, object: layout_object_id) -> int:
        """
        Count the input ports driven by an object.

        Args:
            object: ID of the object in this layout.

        Returns:
            The number of sinks, counting multiple ports on the same destination separately.

        Raises:
            ValueError: The ID does not refer to a live object in this layout.
        """

    def input_count(self, object: layout_object_id) -> int:
        """
        Look up the number of input ports.

        Args:
            object: ID of the object in this layout.

        Returns:
            The total number of ports, including disconnected ones.

        Raises:
            ValueError: The ID does not refer to a live object in this layout.
        """

    def find_object(self, t: coordinate | tuple[int, int] | tuple[int, int, int]) -> layout_object_id | None:
        """
        Look up a tile occupant.

        Args:
            t: Tile coordinate.

        Returns:
            The object ID, or None if the tile is empty.
        """

    def contains(self, object: layout_object_id) -> bool:
        """
        Check an object ID without raising an exception for a stale ID.

        Args:
            object: ID of the object in this layout.

        Returns:
            True if the index and generation identify a live object in this layout.
        """

    def get_tile(self, object: layout_object_id) -> coordinate:
        """
        Locate a placed object.

        Args:
            object: ID of the object in this layout.

        Returns:
            The coordinate of the occupied tile.

        Raises:
            ValueError: The ID does not refer to a live object in this layout.
        """

    def source(self, input: layout_input_port) -> layout_object_id | None:
        """
        Look up the driver of an input port.

        Args:
            input: Destination input port.

        Returns:
            The source object ID, or None if disconnected.

        Raises:
            ValueError: An object ID does not refer to a live object in this layout.
            IndexError: The input index exceeds the destination's input range.
        """

    def connect(self, source: layout_object_id, input: layout_input_port) -> None:
        """
        Connect a source to an input port, replacing any existing connection.

        Args:
            source: ID of the object supplying the signal.
            input: Destination input port.

        Raises:
            ValueError: An object ID does not refer to a live object in this layout.
            IndexError: The input index exceeds the destination's input range.
        """

    def disconnect(self, input: layout_input_port) -> None:
        """
        Remove the connection to an input port if present.

        Args:
            input: Destination input port.

        Raises:
            ValueError: An object ID does not refer to a live object in this layout.
            IndexError: The input index exceeds the destination's input range.
        """

    def remove(self, object: layout_object_id) -> None:
        """
        Delete an object and its connections, invalidating its ID.

        Args:
            object: ID of the object in this layout.

        Raises:
            ValueError: The ID does not refer to a live object in this layout.
        """

    def move_object(
        self, object: layout_object_id, t: coordinate | tuple[int, int] | tuple[int, int, int]
    ) -> layout_object_id:
        """
        Move an object without changing its ID or connections.

        Args:
            object: ID of the object in this layout.
            t: Destination coordinate.

        Returns:
            The original object ID.

        Raises:
            ValueError: The ID is invalid or another object occupies the destination.
        """

    def pi_at(self, index: int) -> layout_object_id:
        """
        Look up a primary input by position.

        Args:
            index: Zero-based position in the declared input order.

        Returns:
            The input object ID.

        Raises:
            IndexError: The input index is out of range.
        """

    def po_at(self, index: int) -> layout_object_id:
        """
        Look up a primary output by position.

        Args:
            index: Zero-based position in the declared output order.

        Returns:
            The output object ID.

        Raises:
            IndexError: The output index is out of range.
        """

    def set_input_order(self, order: Sequence[layout_object_id]) -> None:
        """
        Set the declared primary input order.

        Args:
            order: Sequence containing each primary input ID exactly once.

        Raises:
            ValueError: The sequence is not a permutation of all primary input IDs.
        """

    def set_output_order(self, order: Sequence[layout_object_id]) -> None:
        """
        Set the declared primary output order.

        Args:
            order: Sequence containing each primary output ID exactly once.

        Raises:
            ValueError: The sequence is not a permutation of all primary output IDs.
        """

    def set_name(self, object: layout_object_id, name: str) -> None:
        """
        Rename a placed object.

        Args:
            object: ID of the object in this layout.
            name: New name. Use an empty string to remove the name.

        Raises:
            ValueError: The ID does not refer to a live object in this layout.
        """

    def inputs(self, object: layout_object_id) -> list[layout_object_id | None]:
        """
        List the sources connected to an object.

        Args:
            object: ID of the object in this layout.

        Returns:
            A list of source IDs in port order, with None for each disconnected port.

        Raises:
            ValueError: The ID does not refer to a live object in this layout.
        """

    def sinks(self, object: layout_object_id) -> list[layout_input_port]:
        """
        List the ports driven by an object, regardless of physical routing constraints.

        Args:
            object: ID of the object in this layout.

        Returns:
            A list of destination input ports in unspecified order. Several ports can belong to one destination.

        Raises:
            ValueError: The ID does not refer to a live object in this layout.
        """

    def clear_tile(self, t: coordinate | tuple[int, int] | tuple[int, int, int]) -> None:
        """
        Remove the occupant and all its connections if the tile is occupied.

        Args:
            t: Tile coordinate.
        """

    def is_gate_tile(self, t: coordinate | tuple[int, int] | tuple[int, int, int]) -> bool:
        """
        Check a tile for logic.

        Args:
            t: Tile coordinate.

        Returns:
            True if a logic gate occupies the tile.
        """

    def is_wire_tile(self, t: coordinate | tuple[int, int] | tuple[int, int, int]) -> bool:
        """
        Check a tile for wiring.

        Args:
            t: Tile coordinate.

        Returns:
            True if a wire occupies the tile.
        """

    def is_empty_tile(self, t: coordinate | tuple[int, int] | tuple[int, int, int]) -> bool:
        """
        Check a tile for occupancy.

        Args:
            t: Tile coordinate.

        Returns:
            True if the tile contains no object.
        """

    def pis(self) -> list[layout_object_id]:
        """Return the list of primary input IDs in declared order."""

    def pos(self) -> list[layout_object_id]:
        """Return the list of primary output IDs in declared order."""

    def gates(self) -> list[layout_object_id]:
        """Return a list of logic gate IDs, excluding wires and terminals."""

    def wires(self) -> list[layout_object_id]:
        """Return a list of wire IDs, including branching wires."""

    def incoming_data_flow(self, t: coordinate | tuple[int, int] | tuple[int, int, int]) -> list[coordinate]:
        """
        List physically adjacent sources that satisfy the clocking rules.

        Args:
            t: Tile coordinate.

        Returns:
            A list of source coordinates in input order. Repeated connections give repeated coordinates.
        """

    def outgoing_data_flow(self, t: coordinate | tuple[int, int] | tuple[int, int, int]) -> list[coordinate]:
        """
        List physically adjacent destinations that satisfy the clocking rules.

        Args:
            t: Tile coordinate.

        Returns:
            A list of destination coordinates in unspecified order, repeated once per connected input port.
        """

    def is_incoming_signal(
        self,
        t: coordinate | tuple[int, int] | tuple[int, int, int],
        s: coordinate | tuple[int, int] | tuple[int, int, int] | None,
    ) -> bool:
        """
        Check for an incoming signal with valid adjacency and clocking.

        Args:
            t: Tile coordinate.
            s: Source coordinate to match. None never matches.

        Returns:
            True if a driver matches the given column and row and differs from s by at most one layer.
        """

    def has_no_incoming_signal(self, t: coordinate | tuple[int, int] | tuple[int, int, int]) -> bool:
        """
        Check for missing incoming signals.

        Args:
            t: Tile coordinate.

        Returns:
            True if no adjacent driver satisfies the clocking rules.
        """

    def has_northern_incoming_signal(self, t: coordinate | tuple[int, int] | tuple[int, int, int]) -> bool:
        """
        Check for a signal from the north.

        Args:
            t: Tile coordinate.

        Returns:
            True if the northern neighbor drives the tile under the current clocking.
        """

    def has_north_eastern_incoming_signal(self, t: coordinate | tuple[int, int] | tuple[int, int, int]) -> bool:
        """
        Check for a signal from the northeast.

        Args:
            t: Tile coordinate.

        Returns:
            True if the northeastern neighbor drives the tile under the current clocking.
        """

    def has_eastern_incoming_signal(self, t: coordinate | tuple[int, int] | tuple[int, int, int]) -> bool:
        """
        Check for a signal from the east.

        Args:
            t: Tile coordinate.

        Returns:
            True if the eastern neighbor drives the tile under the current clocking.
        """

    def has_south_eastern_incoming_signal(self, t: coordinate | tuple[int, int] | tuple[int, int, int]) -> bool:
        """
        Check for a signal from the southeast.

        Args:
            t: Tile coordinate.

        Returns:
            True if the southeastern neighbor drives the tile under the current clocking.
        """

    def has_southern_incoming_signal(self, t: coordinate | tuple[int, int] | tuple[int, int, int]) -> bool:
        """
        Check for a signal from the south.

        Args:
            t: Tile coordinate.

        Returns:
            True if the southern neighbor drives the tile under the current clocking.
        """

    def has_south_western_incoming_signal(self, t: coordinate | tuple[int, int] | tuple[int, int, int]) -> bool:
        """
        Check for a signal from the southwest.

        Args:
            t: Tile coordinate.

        Returns:
            True if the southwestern neighbor drives the tile under the current clocking.
        """

    def has_western_incoming_signal(self, t: coordinate | tuple[int, int] | tuple[int, int, int]) -> bool:
        """
        Check for a signal from the west.

        Args:
            t: Tile coordinate.

        Returns:
            True if the western neighbor drives the tile under the current clocking.
        """

    def has_north_western_incoming_signal(self, t: coordinate | tuple[int, int] | tuple[int, int, int]) -> bool:
        """
        Check for a signal from the northwest.

        Args:
            t: Tile coordinate.

        Returns:
            True if the northwestern neighbor drives the tile under the current clocking.
        """

    def is_outgoing_signal(
        self,
        t: coordinate | tuple[int, int] | tuple[int, int, int],
        s: coordinate | tuple[int, int] | tuple[int, int, int] | None,
    ) -> bool:
        """
        Check for an outgoing signal with valid adjacency and clocking.

        Args:
            t: Tile coordinate.
            s: Destination coordinate to match. None never matches.

        Returns:
            True if a sink matches the given column and row and differs from s by at most one layer.
        """

    def has_no_outgoing_signal(self, t: coordinate | tuple[int, int] | tuple[int, int, int]) -> bool:
        """
        Check for missing outgoing signals.

        Args:
            t: Tile coordinate.

        Returns:
            True if no adjacent sink satisfies the clocking rules.
        """

    def has_northern_outgoing_signal(self, t: coordinate | tuple[int, int] | tuple[int, int, int]) -> bool:
        """
        Check for a signal to the north.

        Args:
            t: Tile coordinate.

        Returns:
            True if the tile drives its northern neighbor under the current clocking.
        """

    def has_north_eastern_outgoing_signal(self, t: coordinate | tuple[int, int] | tuple[int, int, int]) -> bool:
        """
        Check for a signal to the northeast.

        Args:
            t: Tile coordinate.

        Returns:
            True if the tile drives its northeastern neighbor under the current clocking.
        """

    def has_eastern_outgoing_signal(self, t: coordinate | tuple[int, int] | tuple[int, int, int]) -> bool:
        """
        Check for a signal to the east.

        Args:
            t: Tile coordinate.

        Returns:
            True if the tile drives its eastern neighbor under the current clocking.
        """

    def has_south_eastern_outgoing_signal(self, t: coordinate | tuple[int, int] | tuple[int, int, int]) -> bool:
        """
        Check for a signal to the southeast.

        Args:
            t: Tile coordinate.

        Returns:
            True if the tile drives its southeastern neighbor under the current clocking.
        """

    def has_southern_outgoing_signal(self, t: coordinate | tuple[int, int] | tuple[int, int, int]) -> bool:
        """
        Check for a signal to the south.

        Args:
            t: Tile coordinate.

        Returns:
            True if the tile drives its southern neighbor under the current clocking.
        """

    def has_south_western_outgoing_signal(self, t: coordinate | tuple[int, int] | tuple[int, int, int]) -> bool:
        """
        Check for a signal to the southwest.

        Args:
            t: Tile coordinate.

        Returns:
            True if the tile drives its southwestern neighbor under the current clocking.
        """

    def has_western_outgoing_signal(self, t: coordinate | tuple[int, int] | tuple[int, int, int]) -> bool:
        """
        Check for a signal to the west.

        Args:
            t: Tile coordinate.

        Returns:
            True if the tile drives its western neighbor under the current clocking.
        """

    def has_north_western_outgoing_signal(self, t: coordinate | tuple[int, int] | tuple[int, int, int]) -> bool:
        """
        Check for a signal to the northwest.

        Args:
            t: Tile coordinate.

        Returns:
            True if the tile drives its northwestern neighbor under the current clocking.
        """

    def bounding_box(self) -> tuple[coordinate | None, coordinate | None]:
        """
        Find the smallest rectangle covering occupied positions on all layers, including those outside the grid.

        Returns:
            The inclusive minimum and maximum corners at z = 0, or (None, None) for an empty layout.
        """

    def assign_synchronization_element(
        self, coordinate: coordinate | tuple[int, int] | tuple[int, int, int], delay: int
    ) -> None:
        """
        Extend the Hold phase of a clock zone.

        Args:
            coordinate: Clock zone coordinate, including its layer.
            delay: Additional full clock cycles from 0 to 255. Zero removes the synchronization element.

        Raises:
            TypeError: The delay is outside the range 0 to 255.
            MemoryError: The synchronization element cannot be allocated.
        """

    def is_synchronization_element(self, coordinate: coordinate | tuple[int, int] | tuple[int, int, int]) -> bool:
        """
        Check whether a zone has a synchronization element.

        Args:
            coordinate: Clock zone coordinate, including its layer.

        Returns:
            True if the zone has a nonzero Hold extension.
        """

    def get_synchronization_element(self, coordinate: coordinate | tuple[int, int] | tuple[int, int, int]) -> int:
        """
        Look up the Hold extension of a clock zone.

        Args:
            coordinate: Clock zone coordinate, including its layer.

        Returns:
            The number of extra clock cycles, or zero if no synchronization element is present.
        """

    def num_se(self) -> int:
        """Return the number of clock zones with a nonzero Hold extension."""

class hexagonal_gate_layout(hexagonal_layout):
    """
    A clocked grid of logic gates, wires, and primary inputs and outputs.

    Moving an object preserves its ID. Methods that need a live object raise
    ``ValueError`` for a removed object, a stale generation, or an invalid slot.
    Use ``contains`` to check an ID. Copies have independent state.

    Input ports are numbered from zero in truth-table variable order. Each
    connected port counts as a sink, even when several share a source. You can
    place objects outside the grid and connect them without enforcing adjacency
    or clocking. Data flow queries check both adjacency and clocking.
    """

    @overload
    def __init__(self, arrangement: arrangement) -> None:
        """
        Create an empty gate layout with four-phase open clocking.

        Args:
            arrangement: Which rows or columns to shift.
        """

    @overload
    def __init__(self, arrangement: arrangement, extent: extent | tuple[int, int] | tuple[int, int, int]) -> None:
        """
        Create a gate layout with four-phase open clocking.

        Every zone starts at phase zero. Use ``assign_clock_number`` to set individual phases.

        Args:
            arrangement: Which rows or columns to shift.
            extent: Axis counts as an extent or a (width, height) or (width, height, layers) tuple.

        Raises:
            IndexError: The layout would have more than two layers.
        """

    @overload
    def __init__(
        self,
        arrangement: arrangement,
        extent: extent | tuple[int, int] | tuple[int, int, int],
        clocking_scheme: str = "2DDWave",
        layout_name: str = "",
    ) -> None:
        """
        Create a gate layout with a predefined clocking scheme.

        Args:
            arrangement: Which rows or columns to shift.
            extent: Axis counts as an extent or a (width, height) or (width, height, layers) tuple.
            clocking_scheme: Case-insensitive scheme name, optionally ending in 3 or 4 to
                select the phase count. Defaults to 2DDWave for this overload.
            layout_name: Name for the layout. Defaults to an empty string.

        Raises:
            ValueError: The clocking scheme name or requested phase count is unsupported.
            IndexError: The layout would have more than two layers.
        """

    def assign_clock_number(self, cz: coordinate | tuple[int, int] | tuple[int, int, int], cn: int) -> None:
        """
        Override the phase of a clock zone.

        Args:
            cz: Clock zone coordinate. The layer index is ignored.
            cn: Clock number from 0 to 255, reduced modulo the number of phases.

        Raises:
            TypeError: The clock number is outside the range 0 to 255.
            MemoryError: The clock override cannot be allocated.
        """

    def get_clock_number(self, cz: coordinate | tuple[int, int] | tuple[int, int, int]) -> int:
        """
        Look up a clock phase.

        Args:
            cz: Clock zone coordinate. The layer index is ignored.

        Returns:
            The clock number for this row and column, including any override.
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
        """

    def is_incoming_clocked(
        self,
        cz1: coordinate | tuple[int, int] | tuple[int, int, int],
        cz2: coordinate | tuple[int, int] | tuple[int, int, int],
    ) -> bool:
        """
        Check whether clocking permits flow from cz2 into cz1.

        Args:
            cz1: Receiving zone.
            cz2: Sending zone.

        Returns:
            True for distinct coordinates if the phase of cz1 is one greater than
            that of cz2 modulo ``num_clocks()``, or either has a synchronization element.
        """

    def is_outgoing_clocked(
        self,
        cz1: coordinate | tuple[int, int] | tuple[int, int, int],
        cz2: coordinate | tuple[int, int] | tuple[int, int, int],
    ) -> bool:
        """
        Check whether clocking permits flow from cz1 into cz2.

        Args:
            cz1: Sending zone.
            cz2: Receiving zone.

        Returns:
            True for distinct coordinates if the phase of cz2 is one greater than
            that of cz1 modulo ``num_clocks()``, or either has a synchronization element.
        """

    def incoming_clocked_zones(self, cz: coordinate | tuple[int, int] | tuple[int, int, int]) -> list[coordinate]:
        """
        Find neighbors that can drive this zone.

        Args:
            cz: Clock zone coordinate.

        Returns:
            A list of adjacent zones whose clocking permits incoming signals, regardless of occupancy.
        """

    def outgoing_clocked_zones(self, cz: coordinate | tuple[int, int] | tuple[int, int, int]) -> list[coordinate]:
        """
        Find neighbors that this zone can drive.

        Args:
            cz: Clock zone coordinate.

        Returns:
            A list of adjacent zones whose clocking permits outgoing signals, regardless of occupancy.
        """

    def in_degree(self, cz: coordinate | tuple[int, int] | tuple[int, int, int]) -> int:
        """
        Count possible incoming directions.

        Args:
            cz: Clock zone coordinate.

        Returns:
            The number of adjacent zones that can drive this zone under the current clocking.
        """

    def out_degree(self, cz: coordinate | tuple[int, int] | tuple[int, int, int]) -> int:
        """
        Count possible outgoing directions.

        Args:
            cz: Clock zone coordinate.

        Returns:
            The number of adjacent zones this zone can drive under the current clocking.
        """

    def degree(self, cz: coordinate | tuple[int, int] | tuple[int, int, int]) -> int:
        """
        Count distinct clock-compatible neighbors.

        Args:
            cz: Clock zone coordinate.

        Returns:
            The number of neighbors allowing flow in either direction. Bidirectional neighbors count once.
        """

    def replace_clocking_scheme(self, name: str) -> None:
        """
        Change the scheme and discard clock number overrides. Synchronization elements stay in place.

        Args:
            name: Case-insensitive scheme name. Append 3 or 4 to select a supported
                phase count. BANCS defaults to 3 phases and other schemes to 4.
                ``2DDWAVEHEX`` selects ``2DDWAVE`` on non-hexagonal layouts.

        Raises:
            ValueError: The clocking scheme name or requested phase count is unsupported.
            MemoryError: The new scheme cannot be allocated.
        """

    def obstruct_coordinate(self, c: coordinate | tuple[int, int] | tuple[int, int, int]) -> None:
        """
        Block a position for routing.

        Args:
            c: Coordinate to block.

        Raises:
            MemoryError: The restriction cannot be allocated.
        """

    def obstruct_connection(
        self,
        src: coordinate | tuple[int, int] | tuple[int, int, int],
        tgt: coordinate | tuple[int, int] | tuple[int, int, int],
    ) -> None:
        """
        Block a directed routing step without changing the reverse direction.

        Args:
            src: Starting coordinate.
            tgt: Destination coordinate.

        Raises:
            MemoryError: The restriction cannot be allocated.
        """

    def clear_obstructed_coordinate(self, c: coordinate | tuple[int, int] | tuple[int, int, int]) -> None:
        """
        Remove an explicit position restriction if present.

        Args:
            c: Coordinate to unblock.
        """

    def clear_obstructed_connection(
        self,
        src: coordinate | tuple[int, int] | tuple[int, int, int],
        tgt: coordinate | tuple[int, int] | tuple[int, int, int],
    ) -> None:
        """
        Remove an explicit directed restriction if present.

        Args:
            src: Starting coordinate.
            tgt: Destination coordinate.
        """

    def clear_obstructed_coordinates(self) -> None:
        """
        Remove all explicit position restrictions and leave connection restrictions in place.
        """

    def clear_obstructed_connections(self) -> None:
        """
        Remove all explicit connection restrictions and leave position restrictions in place.
        """

    def obstructed_coordinates(self) -> list[coordinate]:
        """Return a list of explicitly blocked coordinates in unspecified order."""

    def obstructed_connections(self) -> list[tuple[coordinate, coordinate]]:
        """
        Return a list of explicitly blocked (source, destination) pairs in unspecified order.
        """

    def is_obstructed_coordinate(self, c: coordinate | tuple[int, int] | tuple[int, int, int]) -> bool:
        """
        Check whether a tile is blocked for routing.

        Args:
            c: Tile coordinate.

        Returns:
            True if the tile is occupied or explicitly blocked.
        """

    def is_obstructed_connection(
        self,
        src: coordinate | tuple[int, int] | tuple[int, int, int],
        tgt: coordinate | tuple[int, int] | tuple[int, int, int],
    ) -> bool:
        """
        Check whether a directed step is blocked for routing.

        Args:
            src: Starting coordinate.
            tgt: Destination coordinate.

        Returns:
            True if the step is explicitly blocked or already carries a physical signal.
        """

    def create_pi(self, name: str, t: coordinate | tuple[int, int] | tuple[int, int, int]) -> layout_object_id:
        """
        Place a primary input.

        Args:
            name: Input name.
            t: Placement coordinate.

        Returns:
            The new input ID.

        Raises:
            ValueError: The tile is occupied.
        """

    @overload
    def create_po(
        self, s: layout_object_id, name: str, t: coordinate | tuple[int, int] | tuple[int, int, int]
    ) -> layout_object_id:
        """
        Place a primary output and connect its input.

        Args:
            s: ID of the object driving this output.
            name: Output name.
            t: Placement coordinate.

        Returns:
            The new output ID.

        Raises:
            ValueError: The tile is occupied or the source ID is invalid.
        """

    @overload
    def create_po(self, name: str, t: coordinate | tuple[int, int] | tuple[int, int, int]) -> layout_object_id:
        """
        Place a primary output with a disconnected input.

        Args:
            name: Output name.
            t: Placement coordinate.

        Returns:
            The new output ID.

        Raises:
            ValueError: The tile is occupied.
        """

    def is_pi(self, n: layout_object_id) -> bool:
        """
        Check whether an object is a primary input.

        Args:
            n: Object ID.

        Returns:
            True for an input terminal.

        Raises:
            ValueError: The ID does not refer to a live object in this layout.
        """

    def is_po(self, n: layout_object_id) -> bool:
        """
        Check whether an object is a primary output.

        Args:
            n: Object ID.

        Returns:
            True for an output terminal.

        Raises:
            ValueError: The ID does not refer to a live object in this layout.
        """

    def is_pi_tile(self, t: coordinate | tuple[int, int] | tuple[int, int, int]) -> bool:
        """
        Check a tile for a primary input.

        Args:
            t: Tile coordinate.

        Returns:
            True if an input terminal occupies the tile.
        """

    def is_po_tile(self, t: coordinate | tuple[int, int] | tuple[int, int, int]) -> bool:
        """
        Check a tile for a primary output.

        Args:
            t: Tile coordinate.

        Returns:
            True if an output terminal occupies the tile.
        """

    def is_inv(self, arg: layout_object_id, /) -> bool:
        """
        Check for an inverter.

        Args:
            arg: Object ID, passed positionally.

        Returns:
            True if the object negates its input.

        Raises:
            ValueError: The ID does not refer to a live object in this layout.
        """

    def is_and(self, arg: layout_object_id, /) -> bool:
        """
        Check for an AND gate.

        Args:
            arg: Object ID, passed positionally.

        Returns:
            True if the object computes the conjunction of two inputs.

        Raises:
            ValueError: The ID does not refer to a live object in this layout.
        """

    def is_nand(self, arg: layout_object_id, /) -> bool:
        """
        Check for a NAND gate.

        Args:
            arg: Object ID, passed positionally.

        Returns:
            True if the object computes the negated conjunction of two inputs.

        Raises:
            ValueError: The ID does not refer to a live object in this layout.
        """

    def is_or(self, arg: layout_object_id, /) -> bool:
        """
        Check for an OR gate.

        Args:
            arg: Object ID, passed positionally.

        Returns:
            True if the object computes the disjunction of two inputs.

        Raises:
            ValueError: The ID does not refer to a live object in this layout.
        """

    def is_nor(self, arg: layout_object_id, /) -> bool:
        """
        Check for a NOR gate.

        Args:
            arg: Object ID, passed positionally.

        Returns:
            True if the object computes the negated disjunction of two inputs.

        Raises:
            ValueError: The ID does not refer to a live object in this layout.
        """

    def is_xor(self, arg: layout_object_id, /) -> bool:
        """
        Check for an XOR gate.

        Args:
            arg: Object ID, passed positionally.

        Returns:
            True if the object computes the exclusive OR of two inputs.

        Raises:
            ValueError: The ID does not refer to a live object in this layout.
        """

    def is_xnor(self, arg: layout_object_id, /) -> bool:
        """
        Check for an XNOR gate.

        Args:
            arg: Object ID, passed positionally.

        Returns:
            True if the object tests its two inputs for equality.

        Raises:
            ValueError: The ID does not refer to a live object in this layout.
        """

    def is_lt(self, arg: layout_object_id, /) -> bool:
        """
        Check for a less-than gate.

        Args:
            arg: Object ID, passed positionally.

        Returns:
            True if the object tests whether the second input is less than the first.

        Raises:
            ValueError: The ID does not refer to a live object in this layout.
        """

    def is_le(self, arg: layout_object_id, /) -> bool:
        """
        Check for a less-than-or-equal gate.

        Args:
            arg: Object ID, passed positionally.

        Returns:
            True if the object tests whether the second input is at most the first.

        Raises:
            ValueError: The ID does not refer to a live object in this layout.
        """

    def is_gt(self, arg: layout_object_id, /) -> bool:
        """
        Check for a greater-than gate.

        Args:
            arg: Object ID, passed positionally.

        Returns:
            True if the object tests whether the second input is greater than the first.

        Raises:
            ValueError: The ID does not refer to a live object in this layout.
        """

    def is_ge(self, arg: layout_object_id, /) -> bool:
        """
        Check for a greater-than-or-equal gate.

        Args:
            arg: Object ID, passed positionally.

        Returns:
            True if the object tests whether the second input is at least the first.

        Raises:
            ValueError: The ID does not refer to a live object in this layout.
        """

    def is_maj(self, arg: layout_object_id, /) -> bool:
        """
        Check for a majority gate.

        Args:
            arg: Object ID, passed positionally.

        Returns:
            True if the object computes the majority of three inputs.

        Raises:
            ValueError: The ID does not refer to a live object in this layout.
        """

    def is_fanout(self, arg: layout_object_id, /) -> bool:
        """
        Check for a branching buffer.

        Args:
            arg: Object ID, passed positionally.

        Returns:
            True if the object computes the identity function and drives more than one input port.

        Raises:
            ValueError: The ID does not refer to a live object in this layout.
        """

    def is_buf(self, arg: layout_object_id, /) -> bool:
        """
        Check the buffer function.

        Args:
            arg: Object ID, passed positionally.

        Returns:
            True if the object passes a single input through unchanged.

        Raises:
            ValueError: The ID does not refer to a live object in this layout.
        """

    def is_wire(self, arg: layout_object_id, /) -> bool:
        """
        Check the object role.

        Args:
            arg: Object ID, passed positionally.

        Returns:
            True if the object is a wire.

        Raises:
            ValueError: The ID does not refer to a live object in this layout.
        """

    def set_layout_name(self, name: str) -> None:
        """
        Rename the layout.

        Args:
            name: New layout name. Use an empty string to clear it.
        """

    def get_layout_name(self) -> str:
        """Return the layout name, or an empty string if unnamed."""

    def clone(self) -> hexagonal_gate_layout:
        """
        Copy the grid, clocking, restrictions, and all placed objects.

        Returns:
            An independent layout with the same object IDs and connections.
        """

    @override
    def __copy__(self) -> hexagonal_gate_layout:
        """
        Copy the layout and its contents.

        Returns:
            An independent layout.
        """

    @override
    def __deepcopy__(self, memo: dict[int, Any]) -> hexagonal_gate_layout:
        """
        Copy the layout and its contents.

        Args:
            memo: Dictionary supplied by copy.deepcopy.

        Returns:
            An independent layout.
        """

    def set_input_name(self, index: int, name: str) -> None:
        """
        Rename a primary input.

        Args:
            index: Zero-based position in the declared input order.
            name: New name. Use an empty string to remove the name.

        Raises:
            IndexError: The input index is out of range.
        """

    def get_input_name(self, index: int) -> str:
        """
        Look up a primary input name.

        Args:
            index: Zero-based position in the declared input order.

        Returns:
            The input name, or an empty string if unnamed.

        Raises:
            IndexError: The input index is out of range.
        """

    def set_output_name(self, index: int, name: str) -> None:
        """
        Rename a primary output.

        Args:
            index: Zero-based position in the declared output order.
            name: New name. Use an empty string to remove the name.

        Raises:
            IndexError: The output index is out of range.
        """

    def get_output_name(self, index: int) -> str:
        """
        Look up a primary output name.

        Args:
            index: Zero-based position in the declared output order.

        Returns:
            The output name, or an empty string if unnamed.

        Raises:
            IndexError: The output index is out of range.
        """

    def get_name(self, object: layout_object_id) -> str:
        """
        Look up a placed object by ID.

        Args:
            object: ID of the object in this layout.

        Returns:
            The object name, or an empty string if unnamed.

        Raises:
            ValueError: The ID does not refer to a live object in this layout.
        """

    @overload
    def create_buf(
        self, a: layout_object_id, t: coordinate | tuple[int, int] | tuple[int, int, int]
    ) -> layout_object_id:
        """
        Place a wire driven by an existing object.

        Args:
            a: Source object ID.
            t: Placement coordinate.

        Returns:
            The new wire ID.

        Raises:
            ValueError: The tile is occupied or the source ID is invalid.
        """

    @overload
    def create_buf(self, t: coordinate | tuple[int, int] | tuple[int, int, int]) -> layout_object_id:
        """
        Place a wire with a disconnected input.

        Args:
            t: Placement coordinate.

        Returns:
            The new wire ID.

        Raises:
            ValueError: The tile is occupied.
        """

    def create_not(
        self, a: layout_object_id, t: coordinate | tuple[int, int] | tuple[int, int, int]
    ) -> layout_object_id:
        """
        Place an inverter.

        Args:
            a: Input object ID.
            t: Placement coordinate.

        Returns:
            The new inverter ID.

        Raises:
            ValueError: The tile is occupied or the input ID is invalid.
        """

    def create_and(
        self, a: layout_object_id, b: layout_object_id, t: coordinate | tuple[int, int] | tuple[int, int, int]
    ) -> layout_object_id:
        """
        Place a two-input AND gate.

        Args:
            a: First input object ID.
            b: Second input object ID.
            t: Placement coordinate.

        Returns:
            The new gate ID.

        Raises:
            ValueError: The tile is occupied or an input ID is invalid.
        """

    def create_nand(
        self, a: layout_object_id, b: layout_object_id, t: coordinate | tuple[int, int] | tuple[int, int, int]
    ) -> layout_object_id:
        """
        Place a two-input NAND gate.

        Args:
            a: First input object ID.
            b: Second input object ID.
            t: Placement coordinate.

        Returns:
            The new gate ID.

        Raises:
            ValueError: The tile is occupied or an input ID is invalid.
        """

    def create_or(
        self, a: layout_object_id, b: layout_object_id, t: coordinate | tuple[int, int] | tuple[int, int, int]
    ) -> layout_object_id:
        """
        Place a two-input OR gate.

        Args:
            a: First input object ID.
            b: Second input object ID.
            t: Placement coordinate.

        Returns:
            The new gate ID.

        Raises:
            ValueError: The tile is occupied or an input ID is invalid.
        """

    def create_nor(
        self, a: layout_object_id, b: layout_object_id, t: coordinate | tuple[int, int] | tuple[int, int, int]
    ) -> layout_object_id:
        """
        Place a two-input NOR gate.

        Args:
            a: First input object ID.
            b: Second input object ID.
            t: Placement coordinate.

        Returns:
            The new gate ID.

        Raises:
            ValueError: The tile is occupied or an input ID is invalid.
        """

    def create_xor(
        self, a: layout_object_id, b: layout_object_id, t: coordinate | tuple[int, int] | tuple[int, int, int]
    ) -> layout_object_id:
        """
        Place a two-input XOR gate.

        Args:
            a: First input object ID.
            b: Second input object ID.
            t: Placement coordinate.

        Returns:
            The new gate ID.

        Raises:
            ValueError: The tile is occupied or an input ID is invalid.
        """

    def create_xnor(
        self, a: layout_object_id, b: layout_object_id, t: coordinate | tuple[int, int] | tuple[int, int, int]
    ) -> layout_object_id:
        """
        Place a two-input XNOR gate.

        Args:
            a: First input object ID.
            b: Second input object ID.
            t: Placement coordinate.

        Returns:
            The new gate ID.

        Raises:
            ValueError: The tile is occupied or an input ID is invalid.
        """

    def create_lt(
        self, a: layout_object_id, b: layout_object_id, t: coordinate | tuple[int, int] | tuple[int, int, int]
    ) -> layout_object_id:
        """
        Place a gate that computes ``b < a``.

        Args:
            a: First input object ID.
            b: Second input object ID.
            t: Placement coordinate.

        Returns:
            The new gate ID.

        Raises:
            ValueError: The tile is occupied or an input ID is invalid.
        """

    def create_le(
        self, a: layout_object_id, b: layout_object_id, t: coordinate | tuple[int, int] | tuple[int, int, int]
    ) -> layout_object_id:
        """
        Place a gate that computes ``b <= a``.

        Args:
            a: First input object ID.
            b: Second input object ID.
            t: Placement coordinate.

        Returns:
            The new gate ID.

        Raises:
            ValueError: The tile is occupied or an input ID is invalid.
        """

    def create_gt(
        self, a: layout_object_id, b: layout_object_id, t: coordinate | tuple[int, int] | tuple[int, int, int]
    ) -> layout_object_id:
        """
        Place a gate that computes ``b > a``.

        Args:
            a: First input object ID.
            b: Second input object ID.
            t: Placement coordinate.

        Returns:
            The new gate ID.

        Raises:
            ValueError: The tile is occupied or an input ID is invalid.
        """

    def create_ge(
        self, a: layout_object_id, b: layout_object_id, t: coordinate | tuple[int, int] | tuple[int, int, int]
    ) -> layout_object_id:
        """
        Place a gate that computes ``b >= a``.

        Args:
            a: First input object ID.
            b: Second input object ID.
            t: Placement coordinate.

        Returns:
            The new gate ID.

        Raises:
            ValueError: The tile is occupied or an input ID is invalid.
        """

    def create_maj(
        self,
        a: layout_object_id,
        b: layout_object_id,
        c: layout_object_id,
        t: coordinate | tuple[int, int] | tuple[int, int, int],
    ) -> layout_object_id:
        """
        Place a gate that outputs the majority of its three inputs.

        Args:
            a: First input object ID.
            b: Second input object ID.
            c: Third input object ID.
            t: Placement coordinate.

        Returns:
            The new gate ID.

        Raises:
            ValueError: The tile is occupied or an input ID is invalid.
        """

    def num_pis(self) -> int:
        """Return the number of primary inputs."""

    def num_pos(self) -> int:
        """Return the number of primary outputs."""

    def num_gates(self) -> int:
        """Return the number of logic gates, excluding wires and terminals."""

    def num_wires(self) -> int:
        """Return the number of wires, including branching wires."""

    def num_crossings(self) -> int:
        """
        Return the number of wires on layer one directly above occupied ground tiles.
        """

    def is_empty(self) -> bool:
        """Return True if there are no placed objects."""

    def create_gate(
        self,
        inputs: Sequence[layout_object_id],
        function: mnt.pyfiction.synthesis.dynamic_truth_table,
        t: coordinate | tuple[int, int] | tuple[int, int, int],
    ) -> layout_object_id:
        """
        Place a gate defined by a truth table.

        Args:
            inputs: Source IDs in truth-table variable order. Omitted trailing ports remain disconnected.
            function: Truth table defining the gate function and the number of input ports.
            t: Placement coordinate.

        Returns:
            The new object ID. The one-input identity function creates a wire.

        Raises:
            ValueError: The tile is occupied, an input ID is invalid, or there are too many inputs.
        """

    def object_function(self, object: layout_object_id) -> mnt.pyfiction.synthesis.dynamic_truth_table:
        """
        Look up the Boolean function of an object.

        Args:
            object: ID of the object in this layout.

        Returns:
            The dynamic truth table for the object.

        Raises:
            ValueError: The ID does not refer to a live object in this layout.
        """

    def size(self) -> int:
        """
        Return the number of placed objects, including gates, wires, and terminals.
        """

    def fanin_size(self, object: layout_object_id) -> int:
        """
        Count connected input ports.

        Args:
            object: ID of the object in this layout.

        Returns:
            The number of connected inputs, counting repeated sources separately.

        Raises:
            ValueError: The ID does not refer to a live object in this layout.
        """

    def fanout_size(self, object: layout_object_id) -> int:
        """
        Count the input ports driven by an object.

        Args:
            object: ID of the object in this layout.

        Returns:
            The number of sinks, counting multiple ports on the same destination separately.

        Raises:
            ValueError: The ID does not refer to a live object in this layout.
        """

    def input_count(self, object: layout_object_id) -> int:
        """
        Look up the number of input ports.

        Args:
            object: ID of the object in this layout.

        Returns:
            The total number of ports, including disconnected ones.

        Raises:
            ValueError: The ID does not refer to a live object in this layout.
        """

    def find_object(self, t: coordinate | tuple[int, int] | tuple[int, int, int]) -> layout_object_id | None:
        """
        Look up a tile occupant.

        Args:
            t: Tile coordinate.

        Returns:
            The object ID, or None if the tile is empty.
        """

    def contains(self, object: layout_object_id) -> bool:
        """
        Check an object ID without raising an exception for a stale ID.

        Args:
            object: ID of the object in this layout.

        Returns:
            True if the index and generation identify a live object in this layout.
        """

    def get_tile(self, object: layout_object_id) -> coordinate:
        """
        Locate a placed object.

        Args:
            object: ID of the object in this layout.

        Returns:
            The coordinate of the occupied tile.

        Raises:
            ValueError: The ID does not refer to a live object in this layout.
        """

    def source(self, input: layout_input_port) -> layout_object_id | None:
        """
        Look up the driver of an input port.

        Args:
            input: Destination input port.

        Returns:
            The source object ID, or None if disconnected.

        Raises:
            ValueError: An object ID does not refer to a live object in this layout.
            IndexError: The input index exceeds the destination's input range.
        """

    def connect(self, source: layout_object_id, input: layout_input_port) -> None:
        """
        Connect a source to an input port, replacing any existing connection.

        Args:
            source: ID of the object supplying the signal.
            input: Destination input port.

        Raises:
            ValueError: An object ID does not refer to a live object in this layout.
            IndexError: The input index exceeds the destination's input range.
        """

    def disconnect(self, input: layout_input_port) -> None:
        """
        Remove the connection to an input port if present.

        Args:
            input: Destination input port.

        Raises:
            ValueError: An object ID does not refer to a live object in this layout.
            IndexError: The input index exceeds the destination's input range.
        """

    def remove(self, object: layout_object_id) -> None:
        """
        Delete an object and its connections, invalidating its ID.

        Args:
            object: ID of the object in this layout.

        Raises:
            ValueError: The ID does not refer to a live object in this layout.
        """

    def move_object(
        self, object: layout_object_id, t: coordinate | tuple[int, int] | tuple[int, int, int]
    ) -> layout_object_id:
        """
        Move an object without changing its ID or connections.

        Args:
            object: ID of the object in this layout.
            t: Destination coordinate.

        Returns:
            The original object ID.

        Raises:
            ValueError: The ID is invalid or another object occupies the destination.
        """

    def pi_at(self, index: int) -> layout_object_id:
        """
        Look up a primary input by position.

        Args:
            index: Zero-based position in the declared input order.

        Returns:
            The input object ID.

        Raises:
            IndexError: The input index is out of range.
        """

    def po_at(self, index: int) -> layout_object_id:
        """
        Look up a primary output by position.

        Args:
            index: Zero-based position in the declared output order.

        Returns:
            The output object ID.

        Raises:
            IndexError: The output index is out of range.
        """

    def set_input_order(self, order: Sequence[layout_object_id]) -> None:
        """
        Set the declared primary input order.

        Args:
            order: Sequence containing each primary input ID exactly once.

        Raises:
            ValueError: The sequence is not a permutation of all primary input IDs.
        """

    def set_output_order(self, order: Sequence[layout_object_id]) -> None:
        """
        Set the declared primary output order.

        Args:
            order: Sequence containing each primary output ID exactly once.

        Raises:
            ValueError: The sequence is not a permutation of all primary output IDs.
        """

    def set_name(self, object: layout_object_id, name: str) -> None:
        """
        Rename a placed object.

        Args:
            object: ID of the object in this layout.
            name: New name. Use an empty string to remove the name.

        Raises:
            ValueError: The ID does not refer to a live object in this layout.
        """

    def inputs(self, object: layout_object_id) -> list[layout_object_id | None]:
        """
        List the sources connected to an object.

        Args:
            object: ID of the object in this layout.

        Returns:
            A list of source IDs in port order, with None for each disconnected port.

        Raises:
            ValueError: The ID does not refer to a live object in this layout.
        """

    def sinks(self, object: layout_object_id) -> list[layout_input_port]:
        """
        List the ports driven by an object, regardless of physical routing constraints.

        Args:
            object: ID of the object in this layout.

        Returns:
            A list of destination input ports in unspecified order. Several ports can belong to one destination.

        Raises:
            ValueError: The ID does not refer to a live object in this layout.
        """

    def clear_tile(self, t: coordinate | tuple[int, int] | tuple[int, int, int]) -> None:
        """
        Remove the occupant and all its connections if the tile is occupied.

        Args:
            t: Tile coordinate.
        """

    def is_gate_tile(self, t: coordinate | tuple[int, int] | tuple[int, int, int]) -> bool:
        """
        Check a tile for logic.

        Args:
            t: Tile coordinate.

        Returns:
            True if a logic gate occupies the tile.
        """

    def is_wire_tile(self, t: coordinate | tuple[int, int] | tuple[int, int, int]) -> bool:
        """
        Check a tile for wiring.

        Args:
            t: Tile coordinate.

        Returns:
            True if a wire occupies the tile.
        """

    def is_empty_tile(self, t: coordinate | tuple[int, int] | tuple[int, int, int]) -> bool:
        """
        Check a tile for occupancy.

        Args:
            t: Tile coordinate.

        Returns:
            True if the tile contains no object.
        """

    def pis(self) -> list[layout_object_id]:
        """Return the list of primary input IDs in declared order."""

    def pos(self) -> list[layout_object_id]:
        """Return the list of primary output IDs in declared order."""

    def gates(self) -> list[layout_object_id]:
        """Return a list of logic gate IDs, excluding wires and terminals."""

    def wires(self) -> list[layout_object_id]:
        """Return a list of wire IDs, including branching wires."""

    def incoming_data_flow(self, t: coordinate | tuple[int, int] | tuple[int, int, int]) -> list[coordinate]:
        """
        List physically adjacent sources that satisfy the clocking rules.

        Args:
            t: Tile coordinate.

        Returns:
            A list of source coordinates in input order. Repeated connections give repeated coordinates.
        """

    def outgoing_data_flow(self, t: coordinate | tuple[int, int] | tuple[int, int, int]) -> list[coordinate]:
        """
        List physically adjacent destinations that satisfy the clocking rules.

        Args:
            t: Tile coordinate.

        Returns:
            A list of destination coordinates in unspecified order, repeated once per connected input port.
        """

    def is_incoming_signal(
        self,
        t: coordinate | tuple[int, int] | tuple[int, int, int],
        s: coordinate | tuple[int, int] | tuple[int, int, int] | None,
    ) -> bool:
        """
        Check for an incoming signal with valid adjacency and clocking.

        Args:
            t: Tile coordinate.
            s: Source coordinate to match. None never matches.

        Returns:
            True if a driver matches the given column and row and differs from s by at most one layer.
        """

    def has_no_incoming_signal(self, t: coordinate | tuple[int, int] | tuple[int, int, int]) -> bool:
        """
        Check for missing incoming signals.

        Args:
            t: Tile coordinate.

        Returns:
            True if no adjacent driver satisfies the clocking rules.
        """

    def has_northern_incoming_signal(self, t: coordinate | tuple[int, int] | tuple[int, int, int]) -> bool:
        """
        Check for a signal from the north.

        Args:
            t: Tile coordinate.

        Returns:
            True if the northern neighbor drives the tile under the current clocking.
        """

    def has_north_eastern_incoming_signal(self, t: coordinate | tuple[int, int] | tuple[int, int, int]) -> bool:
        """
        Check for a signal from the northeast.

        Args:
            t: Tile coordinate.

        Returns:
            True if the northeastern neighbor drives the tile under the current clocking.
        """

    def has_eastern_incoming_signal(self, t: coordinate | tuple[int, int] | tuple[int, int, int]) -> bool:
        """
        Check for a signal from the east.

        Args:
            t: Tile coordinate.

        Returns:
            True if the eastern neighbor drives the tile under the current clocking.
        """

    def has_south_eastern_incoming_signal(self, t: coordinate | tuple[int, int] | tuple[int, int, int]) -> bool:
        """
        Check for a signal from the southeast.

        Args:
            t: Tile coordinate.

        Returns:
            True if the southeastern neighbor drives the tile under the current clocking.
        """

    def has_southern_incoming_signal(self, t: coordinate | tuple[int, int] | tuple[int, int, int]) -> bool:
        """
        Check for a signal from the south.

        Args:
            t: Tile coordinate.

        Returns:
            True if the southern neighbor drives the tile under the current clocking.
        """

    def has_south_western_incoming_signal(self, t: coordinate | tuple[int, int] | tuple[int, int, int]) -> bool:
        """
        Check for a signal from the southwest.

        Args:
            t: Tile coordinate.

        Returns:
            True if the southwestern neighbor drives the tile under the current clocking.
        """

    def has_western_incoming_signal(self, t: coordinate | tuple[int, int] | tuple[int, int, int]) -> bool:
        """
        Check for a signal from the west.

        Args:
            t: Tile coordinate.

        Returns:
            True if the western neighbor drives the tile under the current clocking.
        """

    def has_north_western_incoming_signal(self, t: coordinate | tuple[int, int] | tuple[int, int, int]) -> bool:
        """
        Check for a signal from the northwest.

        Args:
            t: Tile coordinate.

        Returns:
            True if the northwestern neighbor drives the tile under the current clocking.
        """

    def is_outgoing_signal(
        self,
        t: coordinate | tuple[int, int] | tuple[int, int, int],
        s: coordinate | tuple[int, int] | tuple[int, int, int] | None,
    ) -> bool:
        """
        Check for an outgoing signal with valid adjacency and clocking.

        Args:
            t: Tile coordinate.
            s: Destination coordinate to match. None never matches.

        Returns:
            True if a sink matches the given column and row and differs from s by at most one layer.
        """

    def has_no_outgoing_signal(self, t: coordinate | tuple[int, int] | tuple[int, int, int]) -> bool:
        """
        Check for missing outgoing signals.

        Args:
            t: Tile coordinate.

        Returns:
            True if no adjacent sink satisfies the clocking rules.
        """

    def has_northern_outgoing_signal(self, t: coordinate | tuple[int, int] | tuple[int, int, int]) -> bool:
        """
        Check for a signal to the north.

        Args:
            t: Tile coordinate.

        Returns:
            True if the tile drives its northern neighbor under the current clocking.
        """

    def has_north_eastern_outgoing_signal(self, t: coordinate | tuple[int, int] | tuple[int, int, int]) -> bool:
        """
        Check for a signal to the northeast.

        Args:
            t: Tile coordinate.

        Returns:
            True if the tile drives its northeastern neighbor under the current clocking.
        """

    def has_eastern_outgoing_signal(self, t: coordinate | tuple[int, int] | tuple[int, int, int]) -> bool:
        """
        Check for a signal to the east.

        Args:
            t: Tile coordinate.

        Returns:
            True if the tile drives its eastern neighbor under the current clocking.
        """

    def has_south_eastern_outgoing_signal(self, t: coordinate | tuple[int, int] | tuple[int, int, int]) -> bool:
        """
        Check for a signal to the southeast.

        Args:
            t: Tile coordinate.

        Returns:
            True if the tile drives its southeastern neighbor under the current clocking.
        """

    def has_southern_outgoing_signal(self, t: coordinate | tuple[int, int] | tuple[int, int, int]) -> bool:
        """
        Check for a signal to the south.

        Args:
            t: Tile coordinate.

        Returns:
            True if the tile drives its southern neighbor under the current clocking.
        """

    def has_south_western_outgoing_signal(self, t: coordinate | tuple[int, int] | tuple[int, int, int]) -> bool:
        """
        Check for a signal to the southwest.

        Args:
            t: Tile coordinate.

        Returns:
            True if the tile drives its southwestern neighbor under the current clocking.
        """

    def has_western_outgoing_signal(self, t: coordinate | tuple[int, int] | tuple[int, int, int]) -> bool:
        """
        Check for a signal to the west.

        Args:
            t: Tile coordinate.

        Returns:
            True if the tile drives its western neighbor under the current clocking.
        """

    def has_north_western_outgoing_signal(self, t: coordinate | tuple[int, int] | tuple[int, int, int]) -> bool:
        """
        Check for a signal to the northwest.

        Args:
            t: Tile coordinate.

        Returns:
            True if the tile drives its northwestern neighbor under the current clocking.
        """

    def bounding_box(self) -> tuple[coordinate | None, coordinate | None]:
        """
        Find the smallest rectangle covering occupied positions on all layers, including those outside the grid.

        Returns:
            The inclusive minimum and maximum corners at z = 0, or (None, None) for an empty layout.
        """

    def assign_synchronization_element(
        self, coordinate: coordinate | tuple[int, int] | tuple[int, int, int], delay: int
    ) -> None:
        """
        Extend the Hold phase of a clock zone.

        Args:
            coordinate: Clock zone coordinate, including its layer.
            delay: Additional full clock cycles from 0 to 255. Zero removes the synchronization element.

        Raises:
            TypeError: The delay is outside the range 0 to 255.
            MemoryError: The synchronization element cannot be allocated.
        """

    def is_synchronization_element(self, coordinate: coordinate | tuple[int, int] | tuple[int, int, int]) -> bool:
        """
        Check whether a zone has a synchronization element.

        Args:
            coordinate: Clock zone coordinate, including its layer.

        Returns:
            True if the zone has a nonzero Hold extension.
        """

    def get_synchronization_element(self, coordinate: coordinate | tuple[int, int] | tuple[int, int, int]) -> int:
        """
        Look up the Hold extension of a clock zone.

        Args:
            coordinate: Clock zone coordinate, including its layer.

        Returns:
            The number of extra clock cycles, or zero if no synchronization element is present.
        """

    def num_se(self) -> int:
        """Return the number of clock zones with a nonzero Hold extension."""

class obstructions:
    """
    Temporary routing restrictions independent of any layout or its occupancy.

    Routing algorithms combine these restrictions with the gate layout's
    persistent obstructions and occupied tiles.
    """

    def __init__(self) -> None:
        """Start with no restrictions."""

    def obstruct_coordinate(self, c: coordinate | tuple[int, int] | tuple[int, int, int]) -> None:
        """
        Block a position for routing.

        Args:
            c: Coordinate to block.

        Raises:
            MemoryError: The restriction cannot be allocated.
        """

    def obstruct_connection(
        self,
        src: coordinate | tuple[int, int] | tuple[int, int, int],
        tgt: coordinate | tuple[int, int] | tuple[int, int, int],
    ) -> None:
        """
        Block a directed routing step without changing the reverse direction.

        Args:
            src: Starting coordinate.
            tgt: Destination coordinate.

        Raises:
            MemoryError: The restriction cannot be allocated.
        """

    def clear_obstructed_coordinate(self, c: coordinate | tuple[int, int] | tuple[int, int, int]) -> None:
        """
        Remove an explicit position restriction if present.

        Args:
            c: Coordinate to unblock.
        """

    def clear_obstructed_connection(
        self,
        src: coordinate | tuple[int, int] | tuple[int, int, int],
        tgt: coordinate | tuple[int, int] | tuple[int, int, int],
    ) -> None:
        """
        Remove an explicit directed restriction if present.

        Args:
            src: Starting coordinate.
            tgt: Destination coordinate.
        """

    def clear_obstructed_coordinates(self) -> None:
        """
        Remove all explicit position restrictions and leave connection restrictions in place.
        """

    def clear_obstructed_connections(self) -> None:
        """
        Remove all explicit connection restrictions and leave position restrictions in place.
        """

    def obstructed_coordinates(self) -> list[coordinate]:
        """Return a list of explicitly blocked coordinates in unspecified order."""

    def obstructed_connections(self) -> list[tuple[coordinate, coordinate]]:
        """
        Return a list of explicitly blocked (source, destination) pairs in unspecified order.
        """

    def is_obstructed_coordinate(self, c: coordinate | tuple[int, int] | tuple[int, int, int]) -> bool:
        """
        Check for a position restriction.

        Args:
            c: Coordinate to check.

        Returns:
            True if the coordinate was explicitly blocked.
        """

    def is_obstructed_connection(
        self,
        src: coordinate | tuple[int, int] | tuple[int, int, int],
        tgt: coordinate | tuple[int, int] | tuple[int, int, int],
    ) -> bool:
        """
        Check for a directed restriction.

        Args:
            src: Starting coordinate.
            tgt: Destination coordinate.

        Returns:
            True if the step from src to tgt was explicitly blocked.
        """

@overload
def num_adjacent_coordinates(
    lyt: cartesian_gate_layout, c: coordinate | tuple[int, int] | tuple[int, int, int]
) -> int: ...
@overload
def num_adjacent_coordinates(
    lyt: shifted_cartesian_gate_layout, c: coordinate | tuple[int, int] | tuple[int, int, int]
) -> int: ...
@overload
def num_adjacent_coordinates(lyt: hexagonal_gate_layout, c: coordinate | tuple[int, int] | tuple[int, int, int]) -> int:
    """
    Count neighboring positions on the same layer.

    Args:
        lyt: Gate layout defining the grid.
        c: Center coordinate.

    Returns:
        The number of in-bounds neighbors, whether occupied or empty.
    """

@overload
def normalize_layout_coordinates(lyt: mnt.pyfiction.qca.qca_layout) -> mnt.pyfiction.qca.qca_layout: ...
@overload
def normalize_layout_coordinates(lyt: mnt.pyfiction.mol_qca.mol_qca_layout) -> mnt.pyfiction.mol_qca.mol_qca_layout: ...
@overload
def normalize_layout_coordinates(lyt: mnt.pyfiction.inml.inml_layout) -> mnt.pyfiction.inml.inml_layout:
    """
    Translate the occupied cells so their minimum column and row indices are both zero.

    Cells keep their types, names, modes, and layer indices. The extent preserves
    trailing padding and grows as needed to cover occupied layers. The layout
    keeps its name and clocking scheme. Clock settings stay at their original
    zone coordinates, so a moved cell can change phase.

    Args:
        lyt: QCA, molQCA, or iNML layout to copy.

    Returns:
        A normalized copy. An empty layout keeps its original dimensions.

    Raises:
        ValueError: The translated dimensions exceed the coordinate range.
        IndexError: The translated layout would require more than two layers.
    """

def random_coordinate(
    corner1: coordinate | tuple[int, int] | tuple[int, int, int],
    corner2: coordinate | tuple[int, int] | tuple[int, int, int],
) -> coordinate:
    """
    Sample a coordinate uniformly between two opposite corners.

    Args:
        corner1: First corner of the bounding box.
        corner2: Opposite corner. Either corner can have the larger index on each axis.

    Returns:
        A coordinate drawn independently on each axis, including both endpoints.
    """
