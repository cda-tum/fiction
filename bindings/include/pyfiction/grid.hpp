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
 * @brief Shared Python bindings for Cartesian, shifted Cartesian, and hexagonal grids.
 * @author Marcel Walter (marcelwa)
 * @author Jan Drewniok (Drewniok)
 */

#pragma once

#include "pyfiction/types.hpp"

#include <fiction/layouts/arrangement.hpp>
#include <fiction/layouts/cartesian_layout.hpp>
#include <fiction/layouts/io/print_layout.hpp>
#include <fiction/layouts/layout_base.hpp>

#include <cstdint>
#include <optional>
#include <sstream>
#include <string>
#include <type_traits>
#include <vector>

#include <nanobind/nanobind.h>
#include <nanobind/stl/optional.h>  // NOLINT(misc-include-cleaner): optional coordinates
#include <nanobind/stl/pair.h>      // NOLINT(misc-include-cleaner): opposite neighbor pairs
#include <nanobind/stl/string.h>    // NOLINT(misc-include-cleaner): text representation
#include <nanobind/stl/vector.h>    // NOLINT(misc-include-cleaner): coordinate lists

/** @brief Namespace alias for nanobind. */
namespace nb = nanobind;

namespace pyfiction::detail
{

/**
 * @brief Register grid geometry and traversal for one topology.
 * @tparam Lyt Concrete layout type.
 * @param m Layouts module.
 * @param name Python class name.
 * @param doc Topology description.
 */
template <typename Lyt>
void register_grid(nb::module_& m, const char* name, const char* doc)
{
    // Keep the GIL for constant-time geometry access and mutation.
    nb::class_<Lyt> cls(m, name, doc);
    /** @brief Cartesian grids use four neighbors. Offset grids use six. */
    constexpr bool cartesian = std::is_same_v<Lyt, fiction::layouts::cartesian_layout>;
    if constexpr (cartesian)
    {
        cls.def(nb::init<>(), R"doc(Create an empty Cartesian grid.)doc")
            .def(nb::init<const typename Lyt::extent&>(), nb::arg("extent"),
                 R"doc(Create a Cartesian grid of the given dimensions.

Args:
    extent: Axis counts as an extent or a (width, height) or (width, height, layers) tuple.

Raises:
    TypeError: A tuple cannot be converted to an extent.
    IndexError: The layout would have more than two layers.)doc");
    }
    else
    {
        cls.def(nb::init<fiction::layouts::arrangement>(), nb::arg("arrangement"),
                R"doc(Create an empty grid with the specified arrangement.

Args:
    arrangement: Which rows or columns to shift.)doc")
            .def(nb::init<fiction::layouts::arrangement, const typename Lyt::extent&>(), nb::arg("arrangement"),
                 nb::arg("extent"),
                 R"doc(Create a grid with the specified arrangement and dimensions.

Args:
    arrangement: Which rows or columns to shift.
    extent: Axis counts as an extent or a (width, height) or (width, height, layers) tuple.

Raises:
    TypeError: A tuple cannot be converted to an extent.
    IndexError: The layout would have more than two layers.)doc")
            .def("get_arrangement", &Lyt::get_arrangement,
                 R"doc(Return the arrangement of shifted rows or columns.)doc");
    }

    cls.def(
           "coord", [](const Lyt& layout, const int64_t x, const int64_t y, const int64_t z)
           { return layout.coord(coordinate_axis(x), coordinate_axis(y), coordinate_axis(z)); }, nb::arg("x"),
           nb::arg("y"), nb::arg("z") = 0l, R"doc(Create a coordinate without checking the layout bounds.

Args:
    x: Column index.
    y: Row index.
    z: Layer index. Defaults to 0.

Returns:
    A coordinate with the given axes.

Raises:
    TypeError: An axis is outside the signed 64-bit range.
    OverflowError: A signed 64-bit axis does not fit in 32 signed bits.)doc")
        .def("width", &Lyt::width, R"doc(Return the number of columns.)doc")
        .def("height", &Lyt::height, R"doc(Return the number of rows.)doc")
        .def("layers", &Lyt::layers, R"doc(Return the number of layers.)doc")
        .def("get_extent", &Lyt::get_extent, R"doc(Return a copy of the layout dimensions.)doc")
        .def("last_coordinate", &Lyt::last_coordinate,
             R"doc(Return the coordinate with the largest indices, or None if any dimension is zero.)doc")
        .def("contains_coordinate", &Lyt::contains_coordinate, nb::arg("c"),
             R"doc(Check all three axes against the layout dimensions.

Args:
    c: Coordinate to check.

Returns:
    True if each index is nonnegative and smaller than its axis count.)doc")
        .def("area", &Lyt::area, R"doc(Return the number of grid positions per layer, equal to width times height.)doc")
        .def("resize", &Lyt::resize, nb::arg("extent"),
             R"doc(Change the layout dimensions in place. A failed resize leaves them unchanged.

Args:
    extent: Axis counts as an extent or a (width, height) or (width, height, layers) tuple.

Raises:
    TypeError: A tuple cannot be converted to an extent.
    IndexError: The layout would have more than two layers.)doc")

        .def("north", &Lyt::north, nb::arg("c"), R"doc(Move one row north, keeping the column and layer fixed.

Args:
    c: Starting coordinate.

Returns:
    The new coordinate, or None if either position lies outside the layout.)doc")
        .def("north_east", &Lyt::north_east, nb::arg("c"), R"doc(Step northeast on the same layer.

Args:
    c: Starting coordinate.

Returns:
    The new coordinate, or None if either position lies outside the layout.)doc")
        .def("east", &Lyt::east, nb::arg("c"), R"doc(Move one column east, keeping the row and layer fixed.

Args:
    c: Starting coordinate.

Returns:
    The new coordinate, or None if either position lies outside the layout.)doc")
        .def("south_east", &Lyt::south_east, nb::arg("c"), R"doc(Step southeast on the same layer.

Args:
    c: Starting coordinate.

Returns:
    The new coordinate, or None if either position lies outside the layout.)doc")
        .def("south", &Lyt::south, nb::arg("c"), R"doc(Move one row south, keeping the column and layer fixed.

Args:
    c: Starting coordinate.

Returns:
    The new coordinate, or None if either position lies outside the layout.)doc")
        .def("south_west", &Lyt::south_west, nb::arg("c"), R"doc(Step southwest on the same layer.

Args:
    c: Starting coordinate.

Returns:
    The new coordinate, or None if either position lies outside the layout.)doc")
        .def("west", &Lyt::west, nb::arg("c"), R"doc(Move one column west, keeping the row and layer fixed.

Args:
    c: Starting coordinate.

Returns:
    The new coordinate, or None if either position lies outside the layout.)doc")
        .def("north_west", &Lyt::north_west, nb::arg("c"), R"doc(Step northwest on the same layer.

Args:
    c: Starting coordinate.

Returns:
    The new coordinate, or None if either position lies outside the layout.)doc")
        .def("above", &Lyt::above, nb::arg("c"), R"doc(Move up one layer at the same row and column.

Args:
    c: Starting coordinate.

Returns:
    The new coordinate, or None if either position lies outside the layout.)doc")
        .def("below", &Lyt::below, nb::arg("c"), R"doc(Move down one layer at the same row and column.

Args:
    c: Starting coordinate.

Returns:
    The new coordinate, or None if either position lies outside the layout.)doc")

        .def("is_north_of", &Lyt::is_north_of, nb::arg("c1"), nb::arg("c2"), R"doc(Check for a single step north.

Args:
    c1: Reference coordinate.
    c2: Coordinate to compare with c1.

Returns:
    True if c2 is one row before c1 in the same column and layer.)doc")
        .def("is_east_of", &Lyt::is_east_of, nb::arg("c1"), nb::arg("c2"), R"doc(Check for a single step east.

Args:
    c1: Reference coordinate.
    c2: Coordinate to compare with c1.

Returns:
    True if c2 is one column after c1 in the same row and layer.)doc")
        .def("is_south_of", &Lyt::is_south_of, nb::arg("c1"), nb::arg("c2"), R"doc(Check for a single step south.

Args:
    c1: Reference coordinate.
    c2: Coordinate to compare with c1.

Returns:
    True if c2 is one row after c1 in the same column and layer.)doc")
        .def("is_west_of", &Lyt::is_west_of, nb::arg("c1"), nb::arg("c2"), R"doc(Check for a single step west.

Args:
    c1: Reference coordinate.
    c2: Coordinate to compare with c1.

Returns:
    True if c2 is one column before c1 in the same row and layer.)doc")
        .def("is_adjacent_of", &Lyt::is_adjacent_of, nb::arg("c1"), nb::arg("c2"),
             cartesian ? R"doc(Check adjacency within a layer.

Args:
    c1: Reference coordinate.
    c2: Coordinate to compare with c1.

Returns:
    True if c2 is directly north, east, south, or west of c1 on the same layer.)doc" :
                         R"doc(Check adjacency within a layer.

Args:
    c1: Reference coordinate.
    c2: Coordinate to compare with c1.

Returns:
    True if c2 is one of the six neighbors of c1 on the same layer for this arrangement.)doc")
        .def("is_adjacent_elevation_of", &Lyt::is_adjacent_elevation_of, nb::arg("c1"), nb::arg("c2"),
             R"doc(Check adjacency allowing a change of layer.

Args:
    c1: Reference coordinate.
    c2: Coordinate to compare with c1.

Returns:
    True if the positions are neighbors in the plane and their layer indices differ by at most one.)doc")
        .def("is_above", &Lyt::is_above, nb::arg("c1"), nb::arg("c2"), R"doc(Check for a single step up.

Args:
    c1: Reference coordinate.
    c2: Coordinate to compare with c1.

Returns:
    True if c2 is one layer above c1 in the same row and column.)doc")
        .def("is_below", &Lyt::is_below, nb::arg("c1"), nb::arg("c2"), R"doc(Check for a single step down.

Args:
    c1: Reference coordinate.
    c2: Coordinate to compare with c1.

Returns:
    True if c2 is one layer below c1 in the same row and column.)doc")
        .def("is_northwards_of", &Lyt::is_northwards_of, nb::arg("c1"), nb::arg("c2"),
             R"doc(Check alignment to the north at any distance.

Args:
    c1: Reference coordinate.
    c2: Coordinate to compare with c1.

Returns:
    True if c2 has a smaller row index and the same column and layer as c1.)doc")
        .def("is_eastwards_of", &Lyt::is_eastwards_of, nb::arg("c1"), nb::arg("c2"),
             R"doc(Check alignment to the east at any distance.

Args:
    c1: Reference coordinate.
    c2: Coordinate to compare with c1.

Returns:
    True if c2 has a larger column index and the same row and layer as c1.)doc")
        .def("is_southwards_of", &Lyt::is_southwards_of, nb::arg("c1"), nb::arg("c2"),
             R"doc(Check alignment to the south at any distance.

Args:
    c1: Reference coordinate.
    c2: Coordinate to compare with c1.

Returns:
    True if c2 has a larger row index and the same column and layer as c1.)doc")
        .def("is_westwards_of", &Lyt::is_westwards_of, nb::arg("c1"), nb::arg("c2"),
             R"doc(Check alignment to the west at any distance.

Args:
    c1: Reference coordinate.
    c2: Coordinate to compare with c1.

Returns:
    True if c2 has a smaller column index and the same row and layer as c1.)doc")

        .def("is_at_northern_border", &Lyt::is_at_northern_border, nb::arg("c"), R"doc(Check the northern border.

Args:
    c: Coordinate to check.

Returns:
    True if c lies in the first row of the layout.)doc")
        .def("is_at_eastern_border", &Lyt::is_at_eastern_border, nb::arg("c"), R"doc(Check the eastern border.

Args:
    c: Coordinate to check.

Returns:
    True if c lies in the last column of the layout.)doc")
        .def("is_at_southern_border", &Lyt::is_at_southern_border, nb::arg("c"), R"doc(Check the southern border.

Args:
    c: Coordinate to check.

Returns:
    True if c lies in the last row of the layout.)doc")
        .def("is_at_western_border", &Lyt::is_at_western_border, nb::arg("c"), R"doc(Check the western border.

Args:
    c: Coordinate to check.

Returns:
    True if c lies in the first column of the layout.)doc")
        .def("is_at_any_border", &Lyt::is_at_any_border, nb::arg("c"), R"doc(Check all four borders.

Args:
    c: Coordinate to check.

Returns:
    True if c lies on the perimeter of its layer.)doc")

        .def("northern_border_of", &Lyt::northern_border_of, nb::arg("c"), R"doc(Project onto the northern border.

Args:
    c: Coordinate to project.

Returns:
    The position in row zero with the same column and layer. Return None if the projected position is out of bounds.)doc")
        .def("eastern_border_of", &Lyt::eastern_border_of, nb::arg("c"), R"doc(Project onto the eastern border.

Args:
    c: Coordinate to project.

Returns:
    The position in the last column with the same row and layer. Return None if the projected position is out of bounds.)doc")
        .def("southern_border_of", &Lyt::southern_border_of, nb::arg("c"), R"doc(Project onto the southern border.

Args:
    c: Coordinate to project.

Returns:
    The position in the last row with the same column and layer. Return None if the projected position is out of bounds.)doc")
        .def("western_border_of", &Lyt::western_border_of, nb::arg("c"), R"doc(Project onto the western border.

Args:
    c: Coordinate to project.

Returns:
    The position in column zero with the same row and layer. Return None if the projected position is out of bounds.)doc")

        .def("is_ground_layer", &Lyt::is_ground_layer, nb::arg("c"),
             R"doc(Check the layer index independently of the layout bounds.

Args:
    c: Coordinate to check.

Returns:
    True if the layer index is 0.)doc")
        .def("is_crossing_layer", &Lyt::is_crossing_layer, nb::arg("c"),
             R"doc(Check the layer index independently of the layout bounds.

Args:
    c: Coordinate to check.

Returns:
    True if the layer index is 1.)doc")

        .def("is_within_bounds", &Lyt::is_within_bounds, nb::arg("c"),
             R"doc(Check whether the layout contains a position.

Args:
    c: Coordinate to check.

Returns:
    True if c is in bounds on all three axes.)doc")

        .def(
            "coordinates",
            [](const Lyt& lyt, const std::optional<fiction::layouts::layout_base::coordinate> start,
               const std::optional<fiction::layouts::layout_base::coordinate> stop)
            {
                std::vector<fiction::layouts::layout_base::coordinate> coords{};
                if (!start && !stop)
                {
                    coords.reserve(lyt.area() * lyt.layers());
                }
                lyt.foreach_coordinate([&coords](const auto& c) { coords.push_back(c); }, start, stop);
                return coords;
            },
            nb::arg("start") = nb::none(), nb::arg("stop") = nb::none(),
            R"doc(List positions in layer, row, then column order.

For both endpoints, negative indices become zero. An oversized column
advances to column zero of the next row. An oversized row advances to row
zero of the next layer. An oversized layer marks the end of the range.

Args:
    start: First coordinate to include. None starts at the origin.
    stop: First coordinate to exclude. None runs to the end of the layout.

Returns:
    A list of coordinates with x changing fastest. An empty or reversed range gives an empty list.)doc",
            nb::call_guard<nb::gil_scoped_release>())
        .def(
            "ground_coordinates",
            [](const Lyt& lyt, const std::optional<fiction::layouts::layout_base::coordinate> start,
               const std::optional<fiction::layouts::layout_base::coordinate> stop)
            {
                std::vector<fiction::layouts::layout_base::coordinate> coords{};
                if (!start && !stop)
                {
                    coords.reserve(lyt.layers() == 0 ? 0 : lyt.area());
                }
                lyt.foreach_ground_coordinate([&coords](const auto& c) { coords.push_back(c); }, start, stop);
                return coords;
            },
            nb::arg("start") = nb::none(), nb::arg("stop") = nb::none(),
            R"doc(List positions on layer zero in row order.

For both endpoints, negative columns and rows become zero. An oversized
column advances to column zero of the next row. An oversized row marks
the end of the range.

Args:
    start: First coordinate to include. None starts at the origin.
    stop: First coordinate to exclude. None runs to the end of layer zero.

Returns:
    A list of coordinates with x changing fastest. An empty or reversed range gives an empty list.

Raises:
    ValueError: A range endpoint has a nonzero layer index.)doc",
            nb::call_guard<nb::gil_scoped_release>())
        .def("adjacent_coordinates", &Lyt::adjacent_coordinates, nb::arg("c"),
             cartesian ? R"doc(List the neighbors on the same layer.

Args:
    c: Center coordinate.

Returns:
    A list of up to four in-bounds coordinates in north, east, south, west order.)doc" :
                         R"doc(List the neighbors on the same layer.

Args:
    c: Center coordinate.

Returns:
    A list of up to six in-bounds coordinates determined by the row or column shifts.)doc")
        .def("adjacent_opposite_coordinates", &Lyt::adjacent_opposite_coordinates, nb::arg("c"),
             cartesian ? R"doc(Find pairs of neighbors directly across from one another.

Args:
    c: Center coordinate.

Returns:
    The (north, south) and (east, west) coordinate pairs, in that order.
    Pairs with either neighbor outside the grid are omitted.)doc" :
                         R"doc(Find pairs of neighbors directly across from one another.

Args:
    c: Center coordinate.

Returns:
    Up to three coordinate pairs. The first is (east, west) for shifted rows
    or (north, south) for shifted columns. The others are (northeast, southwest)
    and (northwest, southeast). Pairs with either neighbor outside the grid
    are omitted.)doc")

        .def(
            "__copy__", [](const Lyt& lyt) { return Lyt{lyt}; },
            R"doc(Return an independent copy of the grid geometry.)doc")
        .def(
            "__deepcopy__", [](const Lyt& lyt, const nb::dict&) { return Lyt{lyt}; }, nb::arg("memo"),
            R"doc(Copy the grid geometry.

Args:
    memo: Dictionary supplied by copy.deepcopy.

Returns:
    An independent grid with the same dimensions and topology.)doc")

        .def(
            "__repr__",
            [](const Lyt& lyt) -> std::string
            {
                std::stringstream stream{};
                fiction::layouts::io::print_layout(lyt, stream);
                return stream.str();
            },
            R"doc(Return a text drawing of the grid.)doc", nb::call_guard<nb::gil_scoped_release>());
}

}  // namespace pyfiction::detail
