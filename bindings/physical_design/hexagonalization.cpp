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
 * @brief Python bindings for `fiction/physical_design/hexagonalization.hpp`.
 * @author Marcel Walter (marcelwa)
 * @author Simon Hofmann (simon1hofmann)
 */

#include <fiction/layouts/gate_layout.hpp>
#include <fiction/physical_design/hexagonalization.hpp>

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
using hexagonalization_options = fiction::physical_design::hexagonalization_params;

/**
 * @brief Binds hexagonalization helpers.
 * @param m Python module.
 */
void register_hexagonalization(nb::module_& m)
{
    // NOLINTBEGIN(bugprone-throw-keyword-missing,bugprone-unused-raii): registers the exception
    // translator with the module; it is not meant to be thrown here
    nb::exception<fiction::physical_design::hexagonalization_io_pin_routing_error>(
        m, "hexagonalization_io_pin_routing_error",
        PyExc_RuntimeError);  // NOLINT(misc-include-cleaner): Included through nanobind.h
    // NOLINTEND(bugprone-throw-keyword-missing,bugprone-unused-raii)
    m.attr("hexagonalization_io_pin_routing_error").attr("__doc__") =
        R"doc(An input or output pin could not be routed to the border.)doc";

    nb::enum_<hexagonalization_options::io_pin_extension_mode>(
        m, "hexagonalization_io_pin_extension_mode",
        R"doc(How to route primary inputs and outputs during hexagonalization.)doc")
        .value("NONE", hexagonalization_options::io_pin_extension_mode::NONE,
               R"doc(Keep terminal positions after geometry conversion.)doc")
        .value("EXTEND", hexagonalization_options::io_pin_extension_mode::EXTEND,
               R"doc(Route terminals to the top or bottom row.)doc")
        .value("EXTEND_PLANAR", hexagonalization_options::io_pin_extension_mode::EXTEND_PLANAR,
               R"doc(Route terminals to the top or bottom row without wire crossings.)doc");

    // Keep the GIL for statistics construction, field access, and bounded report formatting.
    nb::class_<fiction::physical_design::hexagonalization_stats>(
        m, "hexagonalization_stats", R"doc(Conversion time and output geometry from ``hexagonalization``.)doc")
        .def(nb::init<>(), R"doc(Create an empty statistics object to pass as ``statistics``.)doc")
        .def(
            "__repr__",
            [](const fiction::physical_design::hexagonalization_stats& stats)
            {
                std::stringstream stream{};
                stats.report(stream);
                return stream.str();
            },
            R"doc(Return a text report of the collected statistics.)doc")
        .def_ro("time_total", &fiction::physical_design::hexagonalization_stats::time_total,
                R"doc(Elapsed time as a ``datetime.timedelta``.)doc")
        .def_ro("x_size", &fiction::physical_design::hexagonalization_stats::x_size,
                R"doc(Width of the resulting layout in tiles.)doc")
        .def_ro("y_size", &fiction::physical_design::hexagonalization_stats::y_size,
                R"doc(Height of the resulting layout in tiles.)doc")
        .def_ro("num_gates", &fiction::physical_design::hexagonalization_stats::num_gates,
                R"doc(Number of logic gates, excluding primary inputs and outputs.)doc")
        .def_ro("num_wires", &fiction::physical_design::hexagonalization_stats::num_wires,
                R"doc(Number of wire segments, excluding primary inputs and outputs.)doc")
        .def_ro("num_crossings", &fiction::physical_design::hexagonalization_stats::num_crossings,
                R"doc(Number of wires crossing occupied ground-layer tiles.)doc");

    m.def(
        "hexagonalization",
        [](const fiction::layouts::cartesian_gate_layout&                  layout,
           const decltype(hexagonalization_options{}.input_pin_extension)  input_pin_extension,
           const decltype(hexagonalization_options{}.output_pin_extension) output_pin_extension,
           const decltype(hexagonalization_options{}.on_progress)&         on_progress,
           fiction::physical_design::hexagonalization_stats*               statistics)
        {
            const hexagonalization_options params{.input_pin_extension  = input_pin_extension,
                                                  .output_pin_extension = output_pin_extension,
                                                  .on_progress          = on_progress};
            const nb::gil_scoped_release   release{};
            return fiction::physical_design::hexagonalization(layout, params, statistics);
        },
        nb::arg("layout"), nb::kw_only(),
        nb::arg("input_pin_extension")  = hexagonalization_options{}.input_pin_extension,
        nb::arg("output_pin_extension") = hexagonalization_options{}.output_pin_extension,
        nb::arg("on_progress").none() = nb::none(), nb::arg("statistics") = nullptr,
        R"doc(Convert a 2DDWave Cartesian layout to an even-row hexagonal layout.

Args:
    layout: Cartesian gate layout to convert.
    input_pin_extension: How to extend inputs to the top row. Disabled by default.
    output_pin_extension: How to extend outputs to the bottom row. Disabled by default.
    on_progress: Optional callable receiving ``(task, completed, total)``
        during mapping and pin extension.
    statistics: Optional ``hexagonalization_stats`` object to update.

Returns:
    A new hexagonal gate layout with the requested pin extensions.

Raises:
    ValueError: If clocking differs from 2DDWave or an object lies outside
        the layout.
    OverflowError: If the transformed layout exceeds the coordinate range.
    hexagonalization_io_pin_routing_error: If an extended pin cannot be routed.)doc");
}

}  // namespace pyfiction
