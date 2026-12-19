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
 * @brief Python bindings for `fiction/physical_design/wiring_reduction.hpp`.
 * @author Simon Hofmann (simon1hofmann)
 * @author Marcel Walter (marcelwa)
 */

#include "pyfiction/types.hpp"  // NOLINT(misc-include-cleaner): defines the nanobind coordinate type casters

#include <fiction/layouts/gate_layout.hpp>
#include <fiction/physical_design/wiring_reduction.hpp>

#include <sstream>

#include <nanobind/nanobind.h>
#include <nanobind/stl/array.h>        // NOLINT(misc-include-cleaner)
#include <nanobind/stl/chrono.h>       // NOLINT(misc-include-cleaner)
#include <nanobind/stl/function.h>     // NOLINT(misc-include-cleaner)
#include <nanobind/stl/optional.h>     // NOLINT(misc-include-cleaner)
#include <nanobind/stl/pair.h>         // NOLINT(misc-include-cleaner)
#include <nanobind/stl/set.h>          // NOLINT(misc-include-cleaner)
#include <nanobind/stl/shared_ptr.h>   // NOLINT(misc-include-cleaner)
#include <nanobind/stl/string.h>       // NOLINT(misc-include-cleaner)
#include <nanobind/stl/string_view.h>  // NOLINT(misc-include-cleaner)
#include <nanobind/stl/vector.h>       // NOLINT(misc-include-cleaner)

/**
 * @brief Namespace alias for nanobind.
 */
namespace nb = nanobind;

namespace pyfiction
{

/** @brief Native options constructed for each Python call. */
using wiring_reduction_options = fiction::physical_design::wiring_reduction_params;

/** @brief Registers mutable wiring_reduction operations. @param m Python module. */
void register_wiring_reduction(nb::module_& m)
{

    // Keep the GIL for statistics construction, field access, and bounded report formatting.
    nb::class_<fiction::physical_design::wiring_reduction_stats>(
        m, "wiring_reduction_stats", R"doc(Changes in area and wire count from ``wiring_reduction``.)doc")
        .def(nb::init<>(), R"doc(Create an empty statistics object to pass as ``statistics``.)doc")
        .def(
            "__repr__",
            [](const fiction::physical_design::wiring_reduction_stats& stats)
            {
                std::stringstream stream{};
                stats.report(stream);
                return stream.str();
            },
            R"doc(Return a text report of the collected statistics.)doc")
        .def_ro("time_total", &fiction::physical_design::wiring_reduction_stats::time_total,
                R"doc(Elapsed time as a ``datetime.timedelta``.)doc")
        .def_ro("x_size_before", &fiction::physical_design::wiring_reduction_stats::x_size_before,
                R"doc(Original width in tiles.)doc")
        .def_ro("y_size_before", &fiction::physical_design::wiring_reduction_stats::y_size_before,
                R"doc(Original height in tiles.)doc")
        .def_ro("x_size_after", &fiction::physical_design::wiring_reduction_stats::x_size_after,
                R"doc(Width in tiles after optimization.)doc")
        .def_ro("y_size_after", &fiction::physical_design::wiring_reduction_stats::y_size_after,
                R"doc(Height in tiles after optimization.)doc")
        .def_ro("num_wires_before", &fiction::physical_design::wiring_reduction_stats::num_wires_before,
                R"doc(Original number of wire segments.)doc")
        .def_ro("num_wires_after", &fiction::physical_design::wiring_reduction_stats::num_wires_after,
                R"doc(Number of wire segments after optimization.)doc")
        .def_ro("wiring_improvement", &fiction::physical_design::wiring_reduction_stats::wiring_improvement,
                R"doc(Wire reduction in percent, rounded to two decimals. Zero if there were no wires.)doc")
        .def_ro("area_improvement", &fiction::physical_design::wiring_reduction_stats::area_improvement,
                R"doc(Area reduction in percent, rounded to two decimals. Zero if the original area was zero.)doc")

        ;

    m.def(
        "wiring_reduction",
        [](fiction::layouts::cartesian_gate_layout& layout, const decltype(wiring_reduction_options{}.timeout) timeout,
           const decltype(wiring_reduction_options{}.on_progress)& on_progress,
           fiction::physical_design::wiring_reduction_stats*       statistics)
        {
            const wiring_reduction_options params{.timeout = timeout, .on_progress = on_progress};
            const nb::gil_scoped_release   release{};
            fiction::physical_design::wiring_reduction(layout, params, statistics);
        },
        nb::arg("layout"), nb::kw_only(), nb::arg("timeout") = wiring_reduction_options{}.timeout,
        nb::arg("on_progress").none() = nb::none(), nb::arg("statistics") = nullptr,
        R"doc(Shorten wires in place by rerouting paths with A*.

Args:
    layout: Cartesian gate layout with 2DDWave clocking.
    timeout: Budget in milliseconds. Completing a routing step can take
        the runtime past this limit.
    on_progress: Optional callable receiving ``(task, completed, total)``
        for the paths processed. The total is zero because the number of
        paths is unknown.
    statistics: Optional ``wiring_reduction_stats`` object to update.

Raises:
    ValueError: If the layout lacks 2DDWave clocking, has objects outside
        its bounds, or a proposed cut encounters a cyclic wire chain or
        an object that must be retained.
    OverflowError: If the layout leaves no room for routing coordinates.)doc");
}

}  // namespace pyfiction
