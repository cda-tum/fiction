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
 * @brief Python bindings for `fiction/physical_design/plane.hpp`.
 * @author Benjamin Hien (hibenj)
 */

#include <fiction/physical_design/plane.hpp>
#include <fiction/types.hpp>

#include <sstream>

#include <nanobind/nanobind.h>
#include <nanobind/stl/chrono.h>       // NOLINT(misc-include-cleaner)
#include <nanobind/stl/function.h>     // NOLINT(misc-include-cleaner)
#include <nanobind/stl/string.h>       // NOLINT(misc-include-cleaner)
#include <nanobind/stl/string_view.h>  // NOLINT(misc-include-cleaner)

/**
 * @brief Namespace alias for nanobind.
 */
namespace nb = nanobind;

namespace pyfiction
{

/** @brief Native options constructed for each Python call. */
using plane_options = fiction::physical_design::plane_params;

/**
 * @brief Binds PLANE helpers.
 * @param m Python module.
 */
void register_plane(nb::module_& m)
{
    using stats = fiction::physical_design::plane_stats;

    // Keep the GIL for statistics construction, field access, and bounded report formatting.
    nb::class_<stats>(m, "plane_stats", R"doc(Placement and routing statistics from ``plane``.)doc")
        .def(nb::init<>(), R"doc(Create an empty statistics object to pass as ``statistics``.)doc")
        .def(
            "__repr__",
            [](const stats& st)
            {
                std::stringstream stream{};
                st.report(stream);
                return stream.str();
            },
            R"doc(Return a text report of the collected statistics.)doc")
        .def_ro("time_total", &stats::time_total, R"doc(Elapsed time as a ``datetime.timedelta``.)doc")
        .def_ro("x_size", &stats::x_size, R"doc(Width of the resulting layout in tiles.)doc")
        .def_ro("y_size", &stats::y_size, R"doc(Height of the resulting layout in tiles.)doc")
        .def_ro("num_gates", &stats::num_gates, R"doc(Number of logic gates, excluding primary inputs and outputs.)doc")
        .def_ro("num_wires", &stats::num_wires,
                R"doc(Number of wire segments, excluding primary inputs and outputs.)doc")
        .def_ro("num_crossings", &stats::num_crossings,
                R"doc(Number of crossings. PLANE always returns a crossing-free layout, so this is zero.)doc");

    m.def(
        "plane",
        [](const fiction::networks::named_technology_network& network, stats* statistics,
           const decltype(plane_options{}.number_of_clock_phases) number_of_clock_phases,
           const decltype(plane_options{}.on_progress)&           on_progress)
        {
            const plane_options parameters{.number_of_clock_phases = number_of_clock_phases,
                                           .on_progress            = on_progress};

            stats local{};
            auto  layout = [&]
            {
                const nb::gil_scoped_release release{};
                return fiction::physical_design::plane(network, parameters, &local);
            }();
            if (statistics != nullptr)
            {
                *statistics = local;
            }
            return layout;
        },
        nb::arg("network"), nb::kw_only(), nb::arg("statistics") = nullptr,
        nb::arg("number_of_clock_phases") = plane_options{}.number_of_clock_phases,
        nb::arg("on_progress").none()     = nb::none(),
        nb::sig("def plane(network: mnt.pyfiction.networks.technology_network, *, statistics: plane_stats | None = "
                "None, number_of_clock_phases: num_clks = ..., on_progress: Callable[[str, int, int], None] | None = "
                "...) -> mnt.pyfiction.layouts.cartesian_gate_layout"),
        R"doc(Place and route a planar network with PLANE.

Pass the first item returned by ``planarization``. PLANE preserves its rank
order and places each level on one anti-diagonal of a 2DDWave layout.

Args:
    network: Balanced, fanout-substituted technology network in planar order.
    statistics: Optional ``plane_stats`` object to update.
    number_of_clock_phases: Use ``num_clks.THREE`` or ``num_clks.FOUR`` (default).
    on_progress: Optional callable receiving ``(task, completed, total)``.

Returns:
    A crossing-free Cartesian gate layout.

Raises:
    ValueError: If the network lacks primary inputs, has a fanout above two,
        contains a gate reaching no output, has repeated nonconstant inputs
        or unsupported constants, is unbalanced, drives an output from
        before the final level, or has crossings in rank order.
    networks.high_degree_fanin_exception: If a node has more than two nonconstant inputs.
    RuntimeError: If placement or routing fails to preserve planarity.)doc");
}

}  // namespace pyfiction
