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
 * @brief Python bindings for `fiction/verification/design_rule_violations.hpp`.
 * @author Marcel Walter (marcelwa)
 * @author Simon Hofmann (simon1hofmann)
 */

#include <fiction/layouts/gate_layout.hpp>
#include <fiction/verification/design_rule_violations.hpp>

#include <cstddef>
#include <sstream>
#include <utility>

#include <nanobind/nanobind.h>
#include <nanobind/stl/function.h>     // NOLINT(misc-include-cleaner): enables callback conversion
#include <nanobind/stl/optional.h>     // NOLINT(misc-include-cleaner): enables keyword options
#include <nanobind/stl/pair.h>         // NOLINT(misc-include-cleaner): enables return-value conversion
#include <nanobind/stl/string.h>       // NOLINT(misc-include-cleaner): enables return-value conversion
#include <nanobind/stl/string_view.h>  // NOLINT(misc-include-cleaner): converts callback task names

/**
 * @brief Namespace alias for nanobind.
 */
namespace nb = nanobind;

namespace pyfiction
{

/** @brief Native options constructed for each Python call. */
using gate_level_drv_options = fiction::verification::gate_level_drv_params;

namespace detail
{

/** @brief Binds object layout design rule checks. @tparam Lyt Layout type. @param m Python module. */
template <typename Lyt>
void register_gate_level_drvs_impl(nb::module_& m)
{
    m.def(
        "gate_level_drvs",
        [](const Lyt& lyt, const decltype(gate_level_drv_options{}.on_progress)& on_progress,
           const decltype(gate_level_drv_options{}.outside_extent)           outside_extent,
           const decltype(gate_level_drv_options{}.non_adjacent_connections) non_adjacent_connections,
           const decltype(gate_level_drv_options{}.missing_connections)      missing_connections,
           const decltype(gate_level_drv_options{}.crossing_gates)           crossing_gates,
           const decltype(gate_level_drv_options{}.clocked_data_flow)        clocked_data_flow,
           const decltype(gate_level_drv_options{}.has_io)                   has_io,
           const decltype(gate_level_drv_options{}.border_io) border_io, const bool print_report,
           fiction::verification::gate_level_drv_stats* statistics) -> std::pair<std::size_t, std::size_t>
        {
            std::ostringstream           report_stream{};
            const gate_level_drv_options params{.outside_extent           = outside_extent,
                                                .non_adjacent_connections = non_adjacent_connections,
                                                .missing_connections      = missing_connections,
                                                .crossing_gates           = crossing_gates,
                                                .clocked_data_flow        = clocked_data_flow,
                                                .has_io                   = has_io,
                                                .border_io                = border_io,
                                                .out                      = &report_stream,
                                                .on_progress              = on_progress};

            fiction::verification::gate_level_drv_stats stats{};

            {
                const nb::gil_scoped_release release{};
                fiction::verification::gate_level_drvs(lyt, params, &stats);
            }

            if (print_report)
            {
                // Python stdout access requires the GIL after the native check.
                nb::print(report_stream.str().c_str());
            }

            if (statistics != nullptr)
            {
                *statistics = stats;
            }

            return {stats.warnings, stats.drvs};
        },
        nb::arg("layout"), nb::kw_only(), nb::arg("on_progress").none() = nb::none(),
        nb::arg("outside_extent")           = gate_level_drv_options{}.outside_extent,
        nb::arg("non_adjacent_connections") = gate_level_drv_options{}.non_adjacent_connections,
        nb::arg("missing_connections")      = gate_level_drv_options{}.missing_connections,
        nb::arg("crossing_gates")           = gate_level_drv_options{}.crossing_gates,
        nb::arg("clocked_data_flow")        = gate_level_drv_options{}.clocked_data_flow,
        nb::arg("has_io") = gate_level_drv_options{}.has_io, nb::arg("border_io") = gate_level_drv_options{}.border_io,
        nb::arg("print_report") = false, nb::arg("statistics") = nullptr,
        R"doc(Check the selected design rules on a gate-level layout.

All checks run by default. Set an individual check to False to skip it.

Args:
    layout: Gate-level layout to inspect.
    on_progress: Callback called with (task, completed, total), or None to skip progress reports.
    outside_extent: Check that all placed objects lie within the layout bounds.
    non_adjacent_connections: Check that connected objects are adjacent.
    missing_connections: Flag disconnected inputs and objects with no fanout
        unless they are primary outputs.
    crossing_gates: Require every crossing-layer object to be a wire above another wire.
    clocked_data_flow: Check that connections follow the clocking scheme.
    has_io: Require a primary input and a primary output in a nonempty layout.
    border_io: Warn about primary inputs or outputs away from the border.
    print_report: Print the report to Python's standard output.
    statistics: A gate_level_drv_stats object to fill in place, or None to discard the report.

Returns:
    A tuple (warnings, drvs) with the warning count followed by the violation count.)doc");
}

}  // namespace detail

/** @brief Registers design rule checks and reports. @param m Python module. */
void register_design_rule_violations(nb::module_& m)
{

    // Keep the GIL for statistics construction and field access; conversions can create Python objects.
    nb::class_<fiction::verification::gate_level_drv_stats>(
        m, "gate_level_drv_stats", R"doc(Design rule violations, warnings, and the full report for a layout.)doc")
        .def(nb::init<>(), R"doc(Initialize both counts to zero.)doc")
        .def_ro("drvs", &fiction::verification::gate_level_drv_stats::drvs,
                R"doc(Number of design rule violations, excluding warnings.)doc")
        .def_ro("warnings", &fiction::verification::gate_level_drv_stats::warnings,
                R"doc(Number of warnings reported by the selected checks.)doc")
        .def_prop_ro(
            "report", [](const fiction::verification::gate_level_drv_stats& stats) { return stats.report.dump(); },
            nb::for_getter(nb::call_guard<nb::gil_scoped_release>()),
            R"doc(Full design rule report as a JSON string. Use json.loads() to inspect its fields.)doc")

        ;

    detail::register_gate_level_drvs_impl<fiction::layouts::cartesian_gate_layout>(m);
    detail::register_gate_level_drvs_impl<fiction::layouts::shifted_cartesian_gate_layout>(m);
    detail::register_gate_level_drvs_impl<fiction::layouts::hexagonal_gate_layout>(m);
}

}  // namespace pyfiction
