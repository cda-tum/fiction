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
 * @brief Python bindings for `fiction/physical_design/routing_utils.hpp`.
 * @author Marcel Walter (marcelwa)
 */

#include "fiction/layouts/layout_base.hpp"
#include "pyfiction/types.hpp"  // NOLINT(misc-include-cleaner): preserves coordinate tuple input signatures.

#include <fiction/layouts/gate_layout.hpp>
#include <fiction/physical_design/routing_utils.hpp>

#include <algorithm>
#include <cstdint>
#include <tuple>
#include <vector>

#include <nanobind/nanobind.h>
#include <nanobind/stl/tuple.h>  // NOLINT(misc-include-cleaner): Converts objective triples to Python tuples.
#include <nanobind/stl/vector.h>  // NOLINT(misc-include-cleaner): Converts paths and objective collections to Python lists.

/**
 * @brief Namespace alias for nanobind.
 */
namespace nb = nanobind;

namespace pyfiction
{

namespace detail
{

/**
 * @brief Registers crossing queries, routing, objectives, and routing removal for a layout type.
 * @tparam Lyt Layout type.
 * @param m Python module.
 */
template <typename Lyt>
void register_routing_utils(nb::module_& m)
{
    // Keep the GIL for this bounded local query; releasing it costs more than the query.
    m.def("is_crossable_wire", &fiction::physical_design::is_crossable_wire<Lyt>, nb::arg("lyt"), nb::arg("src"),
          nb::arg("successor"), R"doc(Check whether a route can cross an adjacent wire.

Args:
    lyt: Gate layout containing the candidate wire.
    src: Current route coordinate.
    successor: Adjacent coordinate to check for a crossing.

Returns:
    True if the wire has incoming and outgoing signals and can be crossed
    from ``src``. When already on the crossing layer, the route cannot
    follow the wire from the tile beneath ``src``.)doc");

    m.def(
        "route_path",
        [](Lyt& lyt, const std::vector<fiction::layouts::layout_base::coordinate>& path,
           const typename Lyt::input_port destination)
        {
            const fiction::physical_design::layout_coordinate_path converted_path{path.cbegin(), path.cend()};

            fiction::physical_design::route_path(lyt, converted_path, destination);
        },
        nb::arg("layout"), nb::arg("path"), nb::arg("destination"), nb::call_guard<nb::gil_scoped_release>(),
        R"doc(Connect one destination input by placing wires along a path.

Other destination inputs keep their connections. An occupied intermediate
tile uses the crossing layer above it when available. The route checks
all placements before changing the layout. If allocation fails, it
removes any wires it just added.

Args:
    layout: Gate layout to modify.
    path: Sequence of coordinates from the source object to the destination
        object, including both endpoints.
    destination: Input port of the object at the last coordinate.

Raises:
    ValueError: If an endpoint is missing or mismatched, the path has
        fewer than two coordinates, or a wire position is unavailable
        or repeated.
    IndexError: If the destination input index is outside the object's arity.)doc");

    m.def(
        "extract_routing_objectives",
        [](Lyt& lyt) -> std::vector<std::tuple<fiction::layouts::layout_base::coordinate,
                                               fiction::layouts::layout_base::coordinate, uint32_t>>
        {
            std::vector<std::tuple<fiction::layouts::layout_base::coordinate, fiction::layouts::layout_base::coordinate,
                                   uint32_t>>
                converted_objectives{};

            const auto objectives = fiction::physical_design::extract_routing_objectives(lyt);

            std::for_each(
                objectives.cbegin(), objectives.cend(), [&converted_objectives](const auto& objective)
                { converted_objectives.emplace_back(objective.source, objective.target, objective.input_index); });

            return converted_objectives;
        },
        nb::arg("layout"), nb::call_guard<nb::gil_scoped_release>(),
        R"doc(Recover the connections needed to reroute a layout.

The traversal follows single-sink wires between gates, fanouts, and
terminals. Disconnected inputs are skipped without renumbering later inputs.

Args:
    layout: Gate layout to inspect.

Returns:
    A list of ``(source, target, input_index)`` tuples with endpoint
    coordinates and the zero-based input index at the target.

Raises:
    ValueError: If an intermediate wire chain contains a cycle.)doc");

    m.def(
        "clear_routing", [](Lyt& lyt) { fiction::physical_design::clear_routing(lyt); }, nb::arg("lyt"),
        nb::call_guard<nb::gil_scoped_release>(),
        R"doc(Remove intermediate wires and disconnect all remaining inputs in place.

Gates, fanouts, and terminals keep their IDs, positions, and input numbering.
Call ``extract_routing_objectives`` first to save the connections.

Args:
    lyt: Gate layout to clear.)doc");
}

}  // namespace detail

/** @brief Registers routing helpers. @param m Python module. */
void register_routing_utils(nb::module_& m)
{
    // NOTE be careful with the order of the following calls! Python will resolve the first matching overload!

    detail::register_routing_utils<fiction::layouts::cartesian_gate_layout>(m);
    detail::register_routing_utils<fiction::layouts::shifted_cartesian_gate_layout>(m);
    detail::register_routing_utils<fiction::layouts::hexagonal_gate_layout>(m);
}

}  // namespace pyfiction
