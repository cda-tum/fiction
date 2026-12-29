/*
 * Copyright (c) 2018 - 2023 Marcel Walter
 * Copyright (c) 2023 - present Chair for Design Automation, Technical University of Munich
 * All rights reserved.
 *
 * SPDX-License-Identifier: MIT
 *
 * Licensed under the MIT License
 */

/**
 * @file
 * @brief Python bindings for `fiction/layouts/layout_base.hpp`.
 * @author Marcel Walter (marcelwa)
 */

#include "pyfiction/types.hpp"

#include <fiction/layouts/layout_base.hpp>

#include <cstdint>
#include <functional>
#include <memory>
#include <stdexcept>

#include <abstract.h>
#include <nanobind/nanobind.h>
#include <nanobind/operators.h>
#include <nanobind/stl/string.h>  // NOLINT(misc-include-cleaner)

/**
 * @brief Namespace alias for nanobind.
 */
namespace nb = nanobind;

namespace pyfiction
{

namespace
{

/**
 * @brief Reads an integer index from a coordinate tuple.
 *
 * @param axis Python object representing one axis.
 * @return The checked coordinate axis.
 * @throws nb::type_error If the object does not support integer indexing.
 * @throws nb::cast_error If the index cannot be converted to a signed 64-bit integer.
 * @throws std::overflow_error If the index does not fit a coordinate axis.
 */
int32_t tuple_axis(const nb::handle axis)
{
    if (PyIndex_Check(axis.ptr()) == 0)
    {
        throw nb::type_error("A coordinate axis must be an integer");
    }

    return coordinate_axis(nb::cast<int64_t>(axis));
}

/**
 * @brief Sets one axis of a coordinate.
 *
 * @param self Coordinate to change.
 * @param axis Pointer to the member that holds the axis.
 * @param value Python integer.
 * @throws std::overflow_error If `value` does not fit a coordinate axis.
 */
void set_axis(fiction::layouts::layout_base::coordinate& self,
              int32_t fiction::layouts::layout_base::coordinate::* axis, const int64_t value)
{
    self.*axis = coordinate_axis(value);
}

}  // namespace

/**
 * @brief Registers signed coordinates and checked size extents.
 * @param m Python layouts module.
 */
void register_coordinate(nb::module_& m)
{
    // Keep the GIL: tuple constructors access Python objects; the remaining value operations are too short to release.
    nb::class_<fiction::layouts::layout_base::coordinate>(
        m, "coordinate", R"doc(A mutable position with signed 32-bit column, row, and layer indices.

Coordinates sort by z, then y, then x. Changing an axis also changes the hash.
Keep the axes fixed while using a coordinate as a dictionary key or set member.)doc")
        .def(nb::init<>(), R"doc(Create the origin (0, 0, 0).)doc")
        .def(
            "__init__",
            [](nb::pointer_and_handle<fiction::layouts::layout_base::coordinate> self, const int64_t x, const int64_t y,
               const int64_t z)
            { std::construct_at(self.p, coordinate_axis(x), coordinate_axis(y), coordinate_axis(z)); },
            nb::arg("x"), nb::arg("y"), nb::arg("z") = 0,
            R"doc(Create a coordinate from integer indices.

Args:
    x: Column index.
    y: Row index.
    z: Layer index. Defaults to 0.

Raises:
    TypeError: An axis is outside the signed 64-bit range.
    OverflowError: A signed 64-bit axis does not fit in 32 signed bits.)doc")
        .def(nb::init<const fiction::layouts::layout_base::coordinate>(), nb::arg("c"),
             nb::sig("def __init__(self, c: mnt.pyfiction.layouts.coordinate) -> None"), R"doc(Copy a coordinate.

Args:
    c: Coordinate whose axis values to copy.)doc")
        .def(
            "__init__",
            [](nb::pointer_and_handle<fiction::layouts::layout_base::coordinate> self, const nb::tuple& t)
            {
                const auto size = t.size();

                if (size != 2 && size != 3)
                {
                    throw std::runtime_error("Wrong number of axes provided for coordinate");
                }

                std::construct_at(self.p, tuple_axis(t[0]), tuple_axis(t[1]), size == 3 ? tuple_axis(t[2]) : 0);
            },
            nb::arg("tuple_repr"),
            nb::sig("def __init__(self, tuple_repr: tuple[int, int] | tuple[int, int, int]) -> None"),
            R"doc(Create a coordinate from a tuple.

Args:
    tuple_repr: An (x, y) or (x, y, z) tuple of integer indices. Omitting z selects layer zero.

Raises:
    TypeError: An axis does not support integer indexing.
    RuntimeError: The tuple has the wrong length or an axis does not fit
        in 64 signed bits.
    OverflowError: A signed 64-bit axis does not fit in 32 signed bits.)doc")

        .def_prop_rw(
            "x", [](const fiction::layouts::layout_base::coordinate& self) -> int32_t { return self.x; },
            [](fiction::layouts::layout_base::coordinate& self, const int64_t value)
            { set_axis(self, &fiction::layouts::layout_base::coordinate::x, value); },
            R"doc(Column index, increasing to the east.

Raises:
    TypeError: An axis is outside the signed 64-bit range.
    OverflowError: A signed 64-bit axis does not fit in 32 signed bits.)doc")
        .def_prop_rw(
            "y", [](const fiction::layouts::layout_base::coordinate& self) -> int32_t { return self.y; },
            [](fiction::layouts::layout_base::coordinate& self, const int64_t value)
            { set_axis(self, &fiction::layouts::layout_base::coordinate::y, value); },
            R"doc(Row index, increasing to the south.

Raises:
    TypeError: An axis is outside the signed 64-bit range.
    OverflowError: A signed 64-bit axis does not fit in 32 signed bits.)doc")
        .def_prop_rw(
            "z", [](const fiction::layouts::layout_base::coordinate& self) -> int32_t { return self.z; },
            [](fiction::layouts::layout_base::coordinate& self, const int64_t value)
            { set_axis(self, &fiction::layouts::layout_base::coordinate::z, value); },
            R"doc(Layer index, increasing upwards.

Raises:
    TypeError: An axis is outside the signed 64-bit range.
    OverflowError: A signed 64-bit axis does not fit in 32 signed bits.)doc")

        // NOLINTBEGIN(misc-redundant-expression): nanobind operator bindings intentionally compare placeholder objects.
        .def(nb::self == nb::self, nb::arg("other"), R"doc(Compare all three axes for equality.

Args:
    other: Coordinate to compare with this one.

Returns:
    True if the coordinates denote the same position.)doc")
        .def(nb::self != nb::self, nb::arg("other"), R"doc(Compare all three axes for inequality.

Args:
    other: Coordinate to compare with this one.

Returns:
    True if any axis differs.)doc")
        .def(nb::self < nb::self, nb::arg("other"), R"doc(Compare positions in layer, row, column order.

Args:
    other: Coordinate to compare with this one.

Returns:
    True if this position precedes the other.)doc")
        .def(nb::self > nb::self, nb::arg("other"), R"doc(Compare positions in layer, row, column order.

Args:
    other: Coordinate to compare with this one.

Returns:
    True if this position follows the other.)doc")
        .def(nb::self <= nb::self, nb::arg("other"), R"doc(Compare positions in layer, row, column order.

Args:
    other: Coordinate to compare with this one.

Returns:
    True if this position precedes or equals the other.)doc")
        .def(nb::self >= nb::self, nb::arg("other"), R"doc(Compare positions in layer, row, column order.

Args:
    other: Coordinate to compare with this one.

Returns:
    True if this position follows or equals the other.)doc")
        // NOLINTEND(misc-redundant-expression)

        .def("__repr__", &fiction::layouts::layout_base::coordinate::str,
             R"doc(Return the position as a string of the form (x,y,z).)doc")
        .def(
            "__hash__", [](const fiction::layouts::layout_base::coordinate& self)
            { return std::hash<fiction::layouts::layout_base::coordinate>{}(self); },
            R"doc(Return a hash of the current axis values.)doc")

        ;

    nb::implicitly_convertible<nb::tuple, fiction::layouts::layout_base::coordinate>();

    nb::class_<fiction::layouts::layout_base::extent>(
        m, "extent", R"doc(Dimensions of a grid, measured in counts starting at the origin.

Each size can range from 0 through ``2**31``. A layout accepts at most two layers.)doc")
        .def(nb::init<>(), R"doc(Set all three counts to zero.)doc")
        .def(
            "__init__",
            [](nb::pointer_and_handle<fiction::layouts::layout_base::extent> self, const int64_t width,
               const int64_t height, const int64_t layers) { std::construct_at(self.p, width, height, layers); },
            nb::arg("width"), nb::arg("height"), nb::arg("layers") = 1,
            R"doc(Set the grid dimensions.

Args:
    width: Number of columns.
    height: Number of rows.
    layers: Number of layers. Defaults to 1.

Raises:
    TypeError: A size is outside the signed 64-bit range.
    ValueError: A signed 64-bit size is negative or exceeds ``2**31``.)doc")
        .def(nb::init<const fiction::layouts::layout_base::extent&>(), nb::arg("extent"),
             R"doc(Copy the grid dimensions.

Args:
    extent: Extent whose counts to copy.)doc")
        .def(
            "__init__",
            [](nb::pointer_and_handle<fiction::layouts::layout_base::extent> self, const nb::tuple& extent)
            {
                if (extent.size() != 2 && extent.size() != 3)
                {
                    throw std::invalid_argument("An extent requires two or three axis sizes");
                }
                std::construct_at(self.p, nb::cast<int64_t>(extent[0]), nb::cast<int64_t>(extent[1]),
                                  extent.size() == 3 ? nb::cast<int64_t>(extent[2]) : 1);
            },
            nb::arg("extent"), nb::sig("def __init__(self, extent: tuple[int, int] | tuple[int, int, int]) -> None"),
            R"doc(Set the grid dimensions from a tuple.

Args:
    extent: A (width, height) or (width, height, layers) tuple. Omitting layers selects one layer.

Raises:
    RuntimeError: A size does not fit in 64 signed bits.
    ValueError: The tuple length is not two or three, or a signed
        64-bit size is outside 0 through ``2**31``.)doc")
        .def_prop_rw(
            "width", [](const fiction::layouts::layout_base::extent& self) { return self.width; },
            [](fiction::layouts::layout_base::extent& self, const int64_t value)
            { self.width = fiction::layouts::layout_base::extent{value, 0}.width; }, R"doc(Number of columns.

Raises:
    TypeError: A size is outside the signed 64-bit range.
    ValueError: A signed 64-bit size is negative or exceeds ``2**31``.)doc")
        .def_prop_rw(
            "height", [](const fiction::layouts::layout_base::extent& self) { return self.height; },
            [](fiction::layouts::layout_base::extent& self, const int64_t value)
            { self.height = fiction::layouts::layout_base::extent{0, value}.height; }, R"doc(Number of rows.

Raises:
    TypeError: A size is outside the signed 64-bit range.
    ValueError: A signed 64-bit size is negative or exceeds ``2**31``.)doc")
        .def_prop_rw(
            "layers", [](const fiction::layouts::layout_base::extent& self) { return self.layers; },
            [](fiction::layouts::layout_base::extent& self, const int64_t value)
            { self.layers = fiction::layouts::layout_base::extent{0, 0, value}.layers; }, R"doc(Number of layers.

Raises:
    TypeError: A size is outside the signed 64-bit range.
    ValueError: A signed 64-bit size is negative or exceeds ``2**31``.)doc")
        .def("__eq__", &fiction::layouts::layout_base::extent::operator==, nb::arg("other"), nb::is_operator(),
             R"doc(Compare all three dimensions.

Args:
    other: Extent to compare with this one.

Returns:
    True if all counts match.)doc")
        .attr("__hash__") = nb::none();

    nb::implicitly_convertible<nb::tuple, fiction::layouts::layout_base::extent>();
}

/**
 * @brief Registers the area function for size extents.
 * @param m Python layouts module.
 */
void register_coordinate_utility(nb::module_& m)
{
    // Keep the GIL for the constant-time extent calculation.
    m.def("area", &fiction::layouts::area_of, nb::arg("extent"),
          R"doc(Compute the area of one layer.

Args:
    extent: Axis counts as an extent or a (width, height) or (width, height, layers) tuple.

Returns:
    The width times the height, regardless of the layer count.)doc");
}

}  // namespace pyfiction
