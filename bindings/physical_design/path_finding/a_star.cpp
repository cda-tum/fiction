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
 * @brief Python bindings for `fiction/physical_design/path_finding/a_star.hpp`.
 * @author Marcel Walter (marcelwa)
 */

#include "fiction/layouts/layout_base.hpp"
#include "pyfiction/types.hpp"  // NOLINT(misc-include-cleaner): preserves coordinate tuple input signatures.

#include <fiction/layouts/cartesian_layout.hpp>
#include <fiction/layouts/gate_layout.hpp>
#include <fiction/layouts/hexagonal_layout.hpp>
#include <fiction/layouts/obstructions.hpp>
#include <fiction/layouts/shifted_cartesian_layout.hpp>
#include <fiction/physical_design/path_finding/a_star.hpp>
#include <fiction/physical_design/path_finding/cost.hpp>

#include <optional>
#include <vector>

#include <nanobind/nanobind.h>
#include <nanobind/stl/array.h>       // NOLINT(misc-include-cleaner)
#include <nanobind/stl/function.h>    // NOLINT(misc-include-cleaner)
#include <nanobind/stl/optional.h>    // NOLINT(misc-include-cleaner)
#include <nanobind/stl/pair.h>        // NOLINT(misc-include-cleaner)
#include <nanobind/stl/set.h>         // NOLINT(misc-include-cleaner)
#include <nanobind/stl/shared_ptr.h>  // NOLINT(misc-include-cleaner)
#include <nanobind/stl/vector.h>      // NOLINT(misc-include-cleaner)

/**
 * @brief Namespace alias for nanobind.
 */
namespace nb = nanobind;

namespace pyfiction
{

/** @brief Native options constructed for each Python call. */
using a_star_options = fiction::physical_design::path_finding::a_star_params;

namespace detail
{

/**
 * @brief Binds a star helpers.
 * @param m Python module.
 * @tparam Lyt Layout type.
 */
template <typename Lyt>
void register_a_star_impl(nb::module_& m)
{
    m.def(
        "a_star",
        [](const Lyt& lyt, const fiction::layouts::layout_base::coordinate& source,
           const fiction::layouts::layout_base::coordinate&     target,
           const decltype(a_star_options{}.crossings)           crossings,
           const std::optional<fiction::layouts::obstructions>& supplied_obstructions)
        {
            const a_star_options params{.crossings = crossings};
            const auto           obstructions = supplied_obstructions.value_or(fiction::layouts::obstructions{});

            return static_cast<std::vector<fiction::layouts::layout_base::coordinate>>(
                fiction::physical_design::path_finding::a_star<Lyt>(
                    lyt, {source, target},
                    fiction::physical_design::path_finding::detail::default_distance_functor<Lyt>{},
                    fiction::physical_design::path_finding::unit_cost_functor<>(), params, obstructions));
        },
        nb::arg("layout"), nb::arg("source"), nb::arg("target"), nb::kw_only(),
        nb::arg("crossings") = a_star_options{}.crossings, nb::arg("obstructions") = nb::none(),
        nb::call_guard<nb::gil_scoped_release>(),
        R"doc(Find a shortest loop-free path using A* with unit step costs.

Args:
    layout: Layout whose geometry and clocking constrain the search.
        Gate layouts also block occupied tiles and existing connections.
    source: Starting coordinate. The tile may be blocked.
    target: Destination coordinate. The tile may be blocked, but the
        connection to it must be free.
    crossings: Allow a route over a crossable wire on a free crossing layer.
        Also allow a final step to a target above a blocked tile. Defaults to False.
    obstructions: Additional coordinates and connections to avoid, or None.
        The search leaves these and the layout's obstructions unchanged.

Returns:
    A list of coordinates including both endpoints, or an empty list
    if no path exists.

Raises:
    ValueError: If either endpoint is outside the layout.)doc");

    m.def("a_star_distance", &fiction::physical_design::path_finding::a_star_distance<Lyt>, nb::arg("layout"),
          nb::arg("source"), nb::arg("target"), nb::arg("obstructions") = fiction::layouts::obstructions{},
          nb::call_guard<nb::gil_scoped_release>(), R"doc(Count steps along a shortest path without wire crossings.

Args:
    layout: Layout whose geometry and clocking constrain the search.
        Gate layouts also block occupied tiles and existing connections.
    source: Starting coordinate. The tile may be blocked.
    target: Destination coordinate. The tile may be blocked, but the
        connection to it must be free.
    obstructions: Additional blocked coordinates and connections. Empty
        by default. The search leaves all obstructions unchanged.

Returns:
    The minimum number of steps, or ``2**64 - 1`` if no path exists.

Raises:
    ValueError: If either endpoint is outside the layout.)doc");
}

}  // namespace detail

/**
 * @brief Binds a star helpers.
 * @param m Python module.
 */
void register_a_star(nb::module_& m)
{

    detail::register_a_star_impl<fiction::layouts::cartesian_gate_layout>(m);
    detail::register_a_star_impl<fiction::layouts::cartesian_layout>(m);
    detail::register_a_star_impl<fiction::layouts::shifted_cartesian_gate_layout>(m);
    detail::register_a_star_impl<fiction::layouts::shifted_cartesian_layout>(m);
    detail::register_a_star_impl<fiction::layouts::hexagonal_gate_layout>(m);
    detail::register_a_star_impl<fiction::layouts::hexagonal_layout>(m);
}

}  // namespace pyfiction
