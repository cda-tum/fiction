# Copyright (c) 2018 - 2023 Marcel Walter
# Copyright (c) 2023 - present Chair for Design Automation, Technical University of Munich
# All rights reserved.
#
# SPDX-License-Identifier: MIT
#
# Licensed under the MIT License

from __future__ import annotations

import copy
import operator
from typing import TYPE_CHECKING
from unittest.mock import ANY

import pytest

from mnt.pyfiction import layouts
from mnt.pyfiction.layouts import (
    area,
    arrangement,
    cartesian_gate_layout,
    cartesian_layout,
    coordinate,
    extent,
    hexagonal_gate_layout,
    hexagonal_layout,
    random_coordinate,
    shifted_cartesian_gate_layout,
    shifted_cartesian_layout,
)

if TYPE_CHECKING:
    from collections.abc import Callable


@pytest.mark.parametrize("corners", [((-3, 4, 1), (2, -5, 0)), ((2, -5, 0), (-3, 4, 1))])
def test_random_coordinate_corner_keywords(corners: tuple[tuple[int, int, int], tuple[int, int, int]]) -> None:
    """Named corners accept either axis order and define inclusive bounds."""
    for _ in range(20):
        result = random_coordinate(corner1=corners[0], corner2=corners[1])
        assert -3 <= result.x <= 2
        assert -5 <= result.y <= 4
        assert 0 <= result.z <= 1
    assert random_coordinate(corner1=(1, -2, 0), corner2=(1, -2, 0)) == coordinate(1, -2, 0)


def test_default_coordinate_is_origin() -> None:
    assert coordinate() == coordinate((0, 0, 0))
    c = coordinate()
    c.x = -(2**31)
    assert c.x == -(2**31)


def test_construction_from_a_tuple():
    coordinate((1, 0))
    coordinate((1, 0, 0))


@pytest.mark.parametrize("dimensions", [(0,), (0, 0, 1, 1), (0, 0, 1, 1, 3)])
def test_construction_from_a_tuple_of_the_wrong_length(dimensions):
    with pytest.raises(RuntimeError):
        coordinate(dimensions)


def test_dimension_access():
    t = coordinate(1, 2, 0)

    assert t.x == 1
    assert t.y == 2
    assert t.z == 0


def test_axes_are_writable():
    t = coordinate(1, 2, 0)
    t.x, t.y, t.z = -3, -4, 1

    assert t == coordinate(-3, -4, 1)


@pytest.mark.parametrize("axes", [(-1, -2, 0), (-(2**31), 2**31 - 1, 5), (0, -5, -1)])
def test_negative_axes_round_trip(axes):
    x, y, z = axes
    for c in (coordinate(x, y, z), coordinate(axes)):
        assert (c.x, c.y, c.z) == axes


@pytest.mark.parametrize("axis", [2**31, -(2**31) - 1, 2**40])
def test_axes_outside_of_the_int32_range_raise(axis):
    with pytest.raises(OverflowError):
        coordinate(axis, 0, 0)
    with pytest.raises(OverflowError):
        coordinate((0, axis))
    with pytest.raises(OverflowError):
        coordinate(0, 0, 0).x = axis


def test_equality_disregards_an_omitted_z():
    with_z, without_z = coordinate(1, 2, 0), coordinate(1, 2)

    assert with_z == without_z
    assert without_z == with_z
    assert hash(with_z) == hash(without_z)


@pytest.mark.parametrize("key", [(1, 2), (-3, 5, 1), (2**31 - 1, -(2**31), -7)])
def test_coordinate_and_tuple_keys_are_interchangeable(key: tuple[int, int] | tuple[int, int, int]) -> None:
    point = coordinate(key)
    assert point == key
    assert key == point
    assert not operator.ne(point, key)
    assert not operator.ne(key, point)
    assert hash(point) == hash(key)
    coordinate_keys, tuple_keys = {point}, {key}
    assert point in tuple_keys
    assert key in coordinate_keys
    assert len({key, point}) == 1
    by_point: dict[object, str] = {point: "found"}
    by_tuple: dict[object, str] = {key: "found"}
    assert by_point[key] == by_tuple[point] == "found"


@pytest.mark.parametrize("other", [(1, 2, 0), (1, 2, 1), (1, 2, 0, 0), (1,), ("1", 2), (1.5, 2)])
def test_coordinate_equality_does_not_convert_tuple_axes(other: tuple[object, ...]) -> None:
    point = coordinate(1, 2)
    assert point != other
    assert other != point
    assert not operator.eq(point, other)
    assert not operator.eq(other, point)
    assert len({point, other}) == 2


def test_coordinate_keys_follow_python_numeric_equality() -> None:
    point = coordinate(1, 2)
    assert point == (1, 2.0)
    assert hash(point) == hash((1, 2.0))
    assert point != object()


def test_coordinate_ordering_uses_positions_and_equality_uses_keys() -> None:
    point = coordinate(1, 2)
    assert point <= (1, 2, 0)
    assert point >= (1, 2, 0)
    assert point != (1, 2, 0)
    above = coordinate(1, 2, 1)
    assert above != (1, 2)
    assert operator.ne((1, 2), above)


def test_coordinate_defers_equality_to_unrelated_types() -> None:
    point = coordinate()
    assert point == ANY
    assert not operator.ne(point, ANY)


@pytest.mark.parametrize(
    ("compare", "ascending"),
    [
        pytest.param(operator.lt, True, id="lt"),
        pytest.param(operator.le, True, id="le"),
        pytest.param(operator.gt, False, id="gt"),
        pytest.param(operator.ge, False, id="ge"),
    ],
)
def test_ordering(compare, ascending):
    smaller, larger = coordinate(0, 0, 0), coordinate(1, 2, 0)
    operands = (smaller, larger) if ascending else (larger, smaller)

    assert compare(*operands)


def test_ordering_with_negative_axes():
    assert coordinate(-2, 0, 0) < coordinate(-1, 0, 0)
    assert coordinate(5, -1, 0) < coordinate(-5, 0, 0)
    assert coordinate(5, 5, -1) < coordinate(-5, -5, 0)


def test_repr():
    assert repr(coordinate(3, 2, 1)) == "(3,2,1)"
    assert repr(coordinate(-3, 2, 1)) == "(-3,2,1)"


def test_extent_tuple_conversion_and_checked_axes() -> None:
    size = extent(extent=(2, 3))
    assert extent(extent=size) == size
    assert (size.width, size.height, size.layers) == (2, 3, 1)
    assert cartesian_layout(size).get_extent() == extent((2, 3, 1))
    assert cartesian_layout((2, 3, 0)).coordinates() == []
    assert cartesian_layout((2**31, 1)).last_coordinate() == coordinate(2**31 - 1, 0, 0)
    with pytest.raises(ValueError, match=r"negative|coordinate domain"):
        size.width = 2**31 + 1
    assert size.width == 2


@pytest.mark.parametrize("value", [-1, 2**31 + 1])
def test_extent_rejects_sizes_outside_the_coordinate_domain(value: int) -> None:
    with pytest.raises(ValueError, match=r"negative|coordinate domain"):
        extent(value, 1)
    with pytest.raises(ValueError, match=r"negative|coordinate domain"):
        extent((1, value, 1))
    size = extent(2, 3)
    with pytest.raises(ValueError, match=r"negative|coordinate domain"):
        size.layers = value
    assert size.layers == 1


def test_sizes_and_coordinates_have_distinct_meanings() -> None:
    assert area(extent=(2, 3)) == 6
    with pytest.raises(TypeError):
        cartesian_layout(coordinate(2, 3))  # ty: ignore[invalid-argument-type]  # deliberately a coordinate
    layout = cartesian_layout((2, 3))
    size = layout.get_extent()
    size.width = 4
    assert layout.width() == 2


def test_default_geometry_is_empty() -> None:
    layout = cartesian_layout()
    assert layout.coordinates() == []
    assert layout.last_coordinate() is None
    assert layout.north((0, 0)) is None


@pytest.mark.parametrize("layers", [0, 1, 2])
@pytest.mark.parametrize(
    "a", [arrangement.ODD_ROW, arrangement.EVEN_ROW, arrangement.ODD_COLUMN, arrangement.EVEN_COLUMN]
)
@pytest.mark.parametrize(
    "make_layout",
    [
        pytest.param(lambda size, _a: cartesian_layout(size), id="cartesian"),
        pytest.param(lambda size, a: hexagonal_layout(a, size), id="hexagonal"),
        pytest.param(lambda size, a: shifted_cartesian_layout(a, size), id="shifted_cartesian"),
        pytest.param(lambda size, _a: cartesian_gate_layout(size), id="cartesian_gate"),
        pytest.param(lambda size, a: hexagonal_gate_layout(a, size), id="hexagonal_gate"),
        pytest.param(lambda size, a: shifted_cartesian_gate_layout(a, size), id="shifted_cartesian_gate"),
    ],
)
def test_layout_layer_limit(
    make_layout: Callable[
        [tuple[int, int, int], arrangement], cartesian_layout | shifted_cartesian_layout | hexagonal_layout
    ],
    a: arrangement,
    layers: int,
) -> None:
    """Layouts accept at most two layers and retain dimensions after rejected resize."""
    layout = make_layout((2, 3, layers), a)
    assert layout.layers() == layers
    assert not layout.is_crossing_layer((0, 0, -1))
    assert not layout.is_crossing_layer((0, 0, 0))
    assert layout.is_crossing_layer((0, 0, 1))
    assert not layout.is_crossing_layer((0, 0, 2))
    for too_many in (3, 2**31):
        with pytest.raises(IndexError):
            make_layout((2, 3, too_many), a)
        with pytest.raises(IndexError):
            layout.resize((4, 5, too_many))
        assert layout.get_extent() == extent(2, 3, layers)
    duplicate = copy.copy(layout)
    with pytest.raises(IndexError):
        duplicate.resize((4, 5, 3))
    assert duplicate.get_extent() == layout.get_extent()
    layout.resize((4, 5, 2))
    assert layout.get_extent() == extent(4, 5, 2)
    layout.resize((0, 0, 0))
    assert layout.coordinates() == []


def test_removed_layout_apis_are_not_exported() -> None:
    """The layouts module omits stacked layouts and volume APIs."""
    assert not hasattr(layouts, "stacked_cartesian_layout")
    assert not hasattr(layouts, "volume")
    for layout_type in (
        cartesian_layout,
        cartesian_gate_layout,
        hexagonal_layout,
        hexagonal_gate_layout,
        shifted_cartesian_layout,
        shifted_cartesian_gate_layout,
    ):
        assert not hasattr(layout_type, "volume")


def test_layouts_reject_negative_extents():
    with pytest.raises((ValueError, TypeError)):
        cartesian_layout((-1, 0))
    with pytest.raises((ValueError, TypeError)):
        cartesian_layout((1, 1)).resize((0, -2))


@pytest.mark.parametrize("axis", [2**31, 2**40])
@pytest.mark.parametrize(
    "make_layout",
    [
        pytest.param(lambda: cartesian_layout((2, 2)), id="cartesian"),
        pytest.param(lambda: hexagonal_layout(arrangement.EVEN_ROW, (2, 2)), id="hexagonal"),
        pytest.param(lambda: shifted_cartesian_layout(arrangement.EVEN_ROW, (2, 2)), id="shifted_cartesian"),
    ],
)
def test_layout_coord_rejects_axes_outside_of_the_int32_range(make_layout, axis):
    lyt = make_layout()

    with pytest.raises(OverflowError):
        lyt.coord(axis, 5)
    with pytest.raises(OverflowError):
        lyt.coord(5, axis, 0)
    with pytest.raises(OverflowError):
        lyt.coord(5, 5, axis)

    assert lyt.coord(1, 2) == coordinate(1, 2, 0)


def test_tuples_outside_of_the_int32_range_do_not_convert_to_coordinates():
    lyt = cartesian_layout((2, 2))

    # nanobind drops the OverflowError of the implicit tuple conversion and reports a signature mismatch
    with pytest.raises((TypeError, OverflowError)):
        lyt.north((2**31, 0))


@pytest.mark.parametrize(
    "make_layout",
    [
        pytest.param(lambda: cartesian_layout(extent=(2, 3)), id="cartesian"),
        pytest.param(lambda: hexagonal_layout(arrangement.EVEN_ROW, extent=(2, 3)), id="hexagonal"),
        pytest.param(lambda: shifted_cartesian_layout(arrangement.EVEN_ROW, extent=(2, 3)), id="shifted_cartesian"),
    ],
)
def test_geometry_copies_have_independent_sizes(
    make_layout: Callable[[], cartesian_layout | hexagonal_layout | shifted_cartesian_layout],
) -> None:
    layout = make_layout()
    duplicate = copy.copy(layout)
    duplicate.resize(extent=(4, 5))
    assert layout.width() == 2
    assert duplicate.width() == 4
    deep = copy.deepcopy(layout)
    deep.resize(extent=(6, 7))
    assert layout.height() == 3
    assert deep.height() == 7


@pytest.mark.parametrize(
    "make_layout",
    [
        pytest.param(lambda: cartesian_layout((2**31, 2**31, 0)), id="cartesian"),
        pytest.param(lambda: hexagonal_layout(arrangement.EVEN_ROW, (2**31, 2**31, 0)), id="hexagonal"),
        pytest.param(lambda: shifted_cartesian_layout(arrangement.EVEN_ROW, (2**31, 2**31, 0)), id="shifted_cartesian"),
    ],
)
def test_zero_layers_skip_coordinate_allocation(
    make_layout: Callable[[], cartesian_layout | hexagonal_layout | shifted_cartesian_layout],
) -> None:
    layout = make_layout()
    assert layout.coordinates() == []
    assert layout.ground_coordinates() == []


@pytest.mark.parametrize(
    "make_layout",
    [
        pytest.param(cartesian_layout, id="cartesian"),
        pytest.param(lambda size: hexagonal_layout(arrangement.EVEN_ROW, size), id="hexagonal"),
        pytest.param(lambda size: shifted_cartesian_layout(arrangement.EVEN_ROW, size), id="shifted_cartesian"),
    ],
)
def test_coordinate_ranges_accept_optional_bounds(
    make_layout: Callable[[tuple[int, int, int]], cartesian_layout | hexagonal_layout | shifted_cartesian_layout],
) -> None:
    layout = make_layout((4, 3, 2))
    assert layout.coordinates(start=(1, 1), stop=(3, 1)) == [coordinate(1, 1), coordinate(2, 1)]
    assert layout.ground_coordinates(start=(1, 1), stop=(0, 2)) == [
        coordinate(1, 1),
        coordinate(2, 1),
        coordinate(3, 1),
    ]
    assert layout.coordinates(start=(3, 1), stop=(1, 1)) == []
    assert len(layout.coordinates(start=None, stop=None)) == 24
    with pytest.raises(ValueError, match="layer zero"):
        layout.ground_coordinates(stop=(0, 0, 1))
    huge = make_layout((2**31, 2**31, 2))
    assert huge.coordinates(stop=(2, 0)) == [coordinate(0, 0), coordinate(1, 0)]
    assert huge.ground_coordinates(stop=(2, 0)) == [coordinate(0, 0), coordinate(1, 0)]


def test_extent_argument_docstrings_name_the_keyword() -> None:
    for api in (
        area,
        cartesian_layout.__init__,
        cartesian_layout.resize,
        hexagonal_layout.__init__,
        hexagonal_layout.resize,
        shifted_cartesian_layout.__init__,
        shifted_cartesian_layout.resize,
    ):
        assert api.__doc__ is not None
        assert "\n    extent:" in api.__doc__


def test_coordinate_ordering_and_hashing_preserve_signed_positions() -> None:
    positions = [coordinate(1, 1), coordinate(0, 0, 1), coordinate(2, 0), coordinate(0, 1)]
    assert sorted(positions) == [coordinate(2, 0), coordinate(0, 1), coordinate(1, 1), coordinate(0, 0, 1)]
    assert coordinate(1, 2) <= coordinate(1, 2)
    assert coordinate(1, 2) >= coordinate(1, 2)
    assert not coordinate(2, 2) < coordinate(2, 2)
    assert len({coordinate(0, 0), coordinate(0, 0, 2), coordinate(-(2**31), 0), coordinate(2**31 - 1, 0)}) == 4
    assert coordinate(coordinate(-3, 2, 7)) == coordinate(-3, 2, 7)


def test_extent_area_uses_counts_and_ignores_layers() -> None:
    assert extent() == extent(0, 0, 0)
    assert area(extent(2, 3, 4)) == 6
    assert area(extent()) == 0
    assert area(extent(2**31, 2**31)) == 2**62
