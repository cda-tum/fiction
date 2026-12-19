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
 * @brief Python bindings for `fiction/physical_design/post_layout_optimization.hpp`.
 * @author Marcel Walter (marcelwa)
 * @author Simon Hofmann (simon1hofmann)
 */

#include "pyfiction/types.hpp"  // NOLINT(misc-include-cleaner): defines the nanobind coordinate type casters

#include <fiction/layouts/gate_layout.hpp>
#include <fiction/physical_design/post_layout_optimization.hpp>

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
using post_layout_optimization_options = fiction::physical_design::post_layout_optimization_params;

/** @brief Registers mutable post_layout_optimization operations. @param m Python module. */
void register_post_layout_optimization(nb::module_& m)
{

    // Keep the GIL for statistics construction, field access, and bounded report formatting.
    nb::class_<fiction::physical_design::post_layout_optimization_stats>(
        m, "post_layout_optimization_stats",
        R"doc(Changes in layout size and wiring from ``post_layout_optimization``.)doc")
        .def(nb::init<>(), R"doc(Create an empty statistics object to pass as ``statistics``.)doc")
        .def(
            "__repr__",
            [](const fiction::physical_design::post_layout_optimization_stats& stats)
            {
                std::stringstream stream{};
                stats.report(stream);
                return stream.str();
            },
            R"doc(Return a text report of the collected statistics.)doc")
        .def_ro("time_total", &fiction::physical_design::post_layout_optimization_stats::time_total,
                R"doc(Elapsed time as a ``datetime.timedelta``.)doc")
        .def_ro("x_size_before", &fiction::physical_design::post_layout_optimization_stats::x_size_before,
                R"doc(Original width in tiles.)doc")
        .def_ro("y_size_before", &fiction::physical_design::post_layout_optimization_stats::y_size_before,
                R"doc(Original height in tiles.)doc")
        .def_ro("x_size_after", &fiction::physical_design::post_layout_optimization_stats::x_size_after,
                R"doc(Width in tiles after optimization.)doc")
        .def_ro("y_size_after", &fiction::physical_design::post_layout_optimization_stats::y_size_after,
                R"doc(Height in tiles after optimization.)doc")
        .def_ro("area_improvement", &fiction::physical_design::post_layout_optimization_stats::area_improvement,
                R"doc(Area reduction in percent, rounded to two decimals. Zero if the original area was zero.)doc")
        .def_ro("num_wires_before", &fiction::physical_design::post_layout_optimization_stats::num_wires_before,
                R"doc(Original number of wire segments.)doc")
        .def_ro("num_wires_after", &fiction::physical_design::post_layout_optimization_stats::num_wires_after,
                R"doc(Number of wire segments after optimization.)doc")
        .def_ro("num_crossings_before", &fiction::physical_design::post_layout_optimization_stats::num_crossings_before,
                R"doc(Original number of wire crossings.)doc")
        .def_ro("num_crossings_after", &fiction::physical_design::post_layout_optimization_stats::num_crossings_after,
                R"doc(Number of wire crossings after optimization.)doc");

    m.def(
        "post_layout_optimization",
        [](fiction::layouts::cartesian_gate_layout&                                layout,
           const decltype(post_layout_optimization_options{}.max_gate_relocations) max_gate_relocations,
           const decltype(post_layout_optimization_options{}.optimize_pos_only)    optimize_pos_only,
           const decltype(post_layout_optimization_options{}.planar_optimization)  planar_optimization,
           const decltype(post_layout_optimization_options{}.timeout)              timeout,
           const decltype(post_layout_optimization_options{}.on_progress)&         on_progress,
           fiction::physical_design::post_layout_optimization_stats*               statistics)
        {
            const post_layout_optimization_options params{.max_gate_relocations = max_gate_relocations,
                                                          .optimize_pos_only    = optimize_pos_only,
                                                          .planar_optimization  = planar_optimization,
                                                          .timeout              = timeout,
                                                          .on_progress          = on_progress};
            const nb::gil_scoped_release           release{};
            fiction::physical_design::post_layout_optimization(layout, params, statistics);
        },
        nb::arg("layout"), nb::kw_only(),
        nb::arg("max_gate_relocations") = post_layout_optimization_options{}.max_gate_relocations,
        nb::arg("optimize_pos_only")    = post_layout_optimization_options{}.optimize_pos_only,
        nb::arg("planar_optimization")  = post_layout_optimization_options{}.planar_optimization,
        nb::arg("timeout") = post_layout_optimization_options{}.timeout, nb::arg("on_progress").none() = nb::none(),
        nb::arg("statistics") = nullptr,
        R"doc(Relocate gates and reroute wires to shrink a layout in place.

Args:
    layout: Cartesian gate layout with 2DDWave clocking.
    max_gate_relocations: Attempt budget per non-output gate, checked after
        each diagonal. None uses the layout area. Zero skips the gate search
        but still allows wire reduction and final output placement, which
        can move outputs and insert wires.
    optimize_pos_only: Restrict relocation to primary outputs.
    planar_optimization: Only move gates when rewiring requires no crossings.
    timeout: Budget in milliseconds. Finishing an optimization step
        can take the runtime past this limit.
    on_progress: Optional callable receiving ``(task, completed, total)``
        for relocations and wire reduction.
    statistics: Optional ``post_layout_optimization_stats`` object to update.

Raises:
    ValueError: If the layout lacks 2DDWave clocking, an object lies outside
        its bounds, a routing chain is disconnected or cyclic, or a wiring
        cut selects an object that must be retained.
    OverflowError: If the layout leaves no room for routing coordinates.)doc");
}

}  // namespace pyfiction
