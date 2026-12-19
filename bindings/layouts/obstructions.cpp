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
 * @brief Python bindings for explicit routing constraints.
 * @author Marcel Walter (marcelwa)
 */

#include "pyfiction/types.hpp"  // IWYU pragma: keep; the type caster of `coordinate` accepts tuples

#include <fiction/layouts/layout_base.hpp>
#include <fiction/layouts/obstructions.hpp>

#include <utility>
#include <vector>

#include <nanobind/nanobind.h>
#include <nanobind/stl/pair.h>    // NOLINT(misc-include-cleaner): Converts directed connection pairs to Python tuples.
#include <nanobind/stl/vector.h>  // NOLINT(misc-include-cleaner): Converts obstruction collections to Python lists.

/**
 * @brief Namespace alias for nanobind.
 */
namespace nb = nanobind;

namespace pyfiction
{

/** @brief Registers explicit routing constraints on offset coordinates. @param m Python module. */
void register_obstructions(nb::module_& m)
{
    using data = fiction::layouts::obstructions;

    // Keep the GIL for individual obstruction lookups and mutations; a release adds overhead.
    nb::class_<data>(m, "obstructions",
                     R"doc(Temporary routing restrictions independent of any layout or its occupancy.

Routing algorithms combine these restrictions with the gate layout's
persistent obstructions and occupied tiles.)doc")
        .def(nb::init<>(), R"doc(Start with no restrictions.)doc")
        .def("obstruct_coordinate", &data::obstruct_coordinate, nb::arg("c"), R"doc(Block a position for routing.

Args:
    c: Coordinate to block.

Raises:
    MemoryError: The restriction cannot be allocated.)doc")
        .def("obstruct_connection", &data::obstruct_connection, nb::arg("src"), nb::arg("tgt"),
             R"doc(Block a directed routing step without changing the reverse direction.

Args:
    src: Starting coordinate.
    tgt: Destination coordinate.

Raises:
    MemoryError: The restriction cannot be allocated.)doc")
        .def("clear_obstructed_coordinate", &data::clear_obstructed_coordinate, nb::arg("c"),
             R"doc(Remove an explicit position restriction if present.

Args:
    c: Coordinate to unblock.)doc")
        .def("clear_obstructed_connection", &data::clear_obstructed_connection, nb::arg("src"), nb::arg("tgt"),
             R"doc(Remove an explicit directed restriction if present.

Args:
    src: Starting coordinate.
    tgt: Destination coordinate.)doc")
        .def("clear_obstructed_coordinates", &data::clear_obstructed_coordinates,
             R"doc(Remove all explicit position restrictions and leave connection restrictions in place.)doc")
        .def("clear_obstructed_connections", &data::clear_obstructed_connections,
             R"doc(Remove all explicit connection restrictions and leave position restrictions in place.)doc")
        .def(
            "obstructed_coordinates",
            [](const data& constraints)
            {
                std::vector<fiction::layouts::layout_base::coordinate> coordinates{};
                constraints.foreach_obstructed_coordinate([&coordinates](const auto& c) { coordinates.push_back(c); });
                return coordinates;
            },
            R"doc(Return a list of explicitly blocked coordinates in unspecified order.)doc",
            nb::call_guard<nb::gil_scoped_release>())
        .def(
            "obstructed_connections",
            [](const data& constraints)
            {
                std::vector<
                    std::pair<fiction::layouts::layout_base::coordinate, fiction::layouts::layout_base::coordinate>>
                    connections{};
                constraints.foreach_obstructed_connection([&connections](const auto& source, const auto& target)
                                                          { connections.emplace_back(source, target); });
                return connections;
            },
            R"doc(Return a list of explicitly blocked (source, destination) pairs in unspecified order.)doc",
            nb::call_guard<nb::gil_scoped_release>())
        .def("is_obstructed_coordinate", &data::is_obstructed_coordinate, nb::arg("c"),
             R"doc(Check for a position restriction.

Args:
    c: Coordinate to check.

Returns:
    True if the coordinate was explicitly blocked.)doc")
        .def("is_obstructed_connection", &data::is_obstructed_connection, nb::arg("src"), nb::arg("tgt"),
             R"doc(Check for a directed restriction.

Args:
    src: Starting coordinate.
    tgt: Destination coordinate.

Returns:
    True if the step from src to tgt was explicitly blocked.)doc");
}

}  // namespace pyfiction
