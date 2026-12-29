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
 * @brief Python bindings for detailed SiDB operational assessments.
 */

#include "pyfiction/operational_parameters.hpp"

#include <fiction/technology/sidb/layout.hpp>
#include <fiction/technology/sidb/simulation/logic/detect_bdl_wires.hpp>
#include <fiction/technology/sidb/simulation/logic/is_operational.hpp>

#include <kitty/dynamic_truth_table.hpp>

#include <cstdint>
#include <optional>
#include <string>
#include <type_traits>
#include <vector>

#include <nanobind/nanobind.h>
#include <nanobind/stl/optional.h>  // NOLINT(misc-include-cleaner): converts optional assessments and canvas layouts.
#include <nanobind/stl/vector.h>    // NOLINT(misc-include-cleaner): converts truth tables, wires, and assessment rows.

/** @brief Namespace alias for nanobind. */
namespace nb = nanobind;

namespace pyfiction
{

namespace detail
{

/**
 * @brief Binds an assessment overload with the same physical and analysis keywords.
 * @tparam Input A layout or the input-pattern layouts.
 * @tparam WireArgs Native wire and canvas arguments of the selected overload.
 * @tparam Annotations Nanobind annotations naming the wires and marking keyword-only options.
 * @param m Python module.
 * @param input_name Name of the layout argument.
 * @param annotations Annotations for the selected overload.
 */
template <typename Input, typename... WireArgs, typename... Annotations>
void register_assessment_overload(nb::module_& m, const char* input_name, const Annotations&... annotations)
{
    const operational_options defaults{};
    std::string doc = R"doc(Assess the operational status of a gate with the physical and BDL options of is_operational.

The default assessment stops on the first failure and returns the status and invocation count.
ALL_INPUT_COMBINATIONS_ASSESSED records each input's status in binary input order.
KEEP_SIMULATION_RESULTS retains available simulation results for the evaluated inputs.
A filtered input can have a status without a simulation result.
TOLERATE_POSITIVE_CHARGES skips the charge precheck. Use base 3 with a compatible engine to simulate positive charges.

Args:
)doc";
    if constexpr (std::is_same_v<Input, fiction::sidb::layout>)
    {
        doc += R"doc(    lyt: SiDB gate layout to check.
)doc";
    }
    else
    {
        doc += R"doc(    input_pattern_layouts: One layout per input pattern in binary order.
)doc";
    }
    doc += R"doc(    spec: One truth table per output, all with the same number of inputs.
)doc";
    if constexpr (sizeof...(WireArgs) != 0)
    {
        doc += R"doc(    input_bdl_wire: Input wires in truth-table variable order.
    output_bdl_wire: Output wires in specification order.
    canvas_lyt: Optional filtering canvas. Defaults to the logic dots of the
        first supplied layout.
)doc";
    }
    doc += R"doc(    timeout: Time budget in milliseconds. The default is unlimited.
    base: Use 2 for negative and neutral charges or 3 to include positive charges.
    mu_minus: Neutral-to-negative transition energy in eV.
    epsilon_r: Relative permittivity.
    lambda_tf: Screening length in nm. Use math.inf to disable screening.
    sim_engine: Simulation engine for the input patterns.
    threshold_bdl_interdistance: Maximum separation in nm for adjacent BDL
        pairs during wire detection. Supplying wires skips detection.
    minimum_distance: Lower bound in nm on the SiDB separation within a BDL pair.
    maximum_distance: Upper bound in nm on the SiDB separation within a BDL pair.
    input_bdl_config: Encoding of input bits. Per-pattern layouts already
        encode the inputs and ignore this setting.
    op_condition: Whether to tolerate or reject kinks on BDL wires.
    op_condition_positive_charges: Policy for possible positive charges.
    strategy_to_analyze_operational_status: How to combine filtering and simulation.
    termination_cond: Stop at the first failure or assess every input.
    simulation_results_retention: Whether to retain simulation results.

Returns:
    The overall status, simulator invocation count, and any requested per-input assessments.

Raises:
    ValueError: If spec is empty, the truth tables have different variable counts, or the number of supplied
        input-pattern layouts differs from the number of input patterns. Invalid physical parameters, invalid BDL
        distance bounds, and a canvas site missing from the layout during kink-rejecting filtering also raise
        ValueError. QuickSim rejects charged defects and base-3 simulation. ClusterComplete rejects finite deadlines.
    TimeoutError: If the millisecond budget expires. A timeout of zero expires immediately.
        No partial assessment or per-input rows are returned.
)doc";

    m.def(
        "assess_operationality",
        // NOLINTNEXTLINE(performance-unnecessary-value-param): Copy the layout before releasing the GIL.
        [](const Input input, const std::vector<kitty::dynamic_truth_table>& spec, const WireArgs&... wire_args,
           const uint64_t timeout, const uint8_t base, const double mu_minus, const double epsilon_r,
           const double lambda_tf, const decltype(defaults.sim_engine) sim_engine,
           const double threshold_bdl_interdistance, const double minimum_distance, const double maximum_distance,
           const decltype(defaults.input_bdl_iterator_params.input_bdl_config) input_bdl_config,
           const decltype(defaults.op_condition)                               op_condition,
           const decltype(defaults.op_condition_positive_charges)              op_condition_positive_charges,
           const decltype(defaults.strategy_to_analyze_operational_status)     strategy_to_analyze_operational_status,
           const decltype(defaults.termination_cond)                           termination_cond,
           const decltype(defaults.simulation_results_retention)               simulation_results_retention)
        {
            auto params = make_operational_parameters(
                timeout, base, mu_minus, epsilon_r, lambda_tf, sim_engine, threshold_bdl_interdistance,
                minimum_distance, maximum_distance, input_bdl_config, op_condition,
                strategy_to_analyze_operational_status, op_condition_positive_charges);
            params.termination_cond             = termination_cond;
            params.simulation_results_retention = simulation_results_retention;

            const nb::gil_scoped_release release{};
            return fiction::sidb::simulation::logic::assess_operationality(input, spec, params, wire_args...);
        },
        nb::arg(input_name), nb::arg("spec"), annotations..., nb::arg("timeout") = defaults.timeout,
        nb::arg("base") = defaults.sim_params.base, nb::arg("mu_minus") = defaults.sim_params.mu_minus,
        nb::arg("epsilon_r") = defaults.sim_params.epsilon_r, nb::arg("lambda_tf") = defaults.sim_params.lambda_tf,
        nb::arg("sim_engine") = defaults.sim_engine,
        nb::arg("threshold_bdl_interdistance") =
            defaults.input_bdl_iterator_params.bdl_wire_params.threshold_bdl_interdistance,
        nb::arg("minimum_distance") =
            defaults.input_bdl_iterator_params.bdl_wire_params.bdl_pairs_params.minimum_distance,
        nb::arg("maximum_distance") =
            defaults.input_bdl_iterator_params.bdl_wire_params.bdl_pairs_params.maximum_distance,
        nb::arg("input_bdl_config")                       = defaults.input_bdl_iterator_params.input_bdl_config,
        nb::arg("op_condition")                           = defaults.op_condition,
        nb::arg("op_condition_positive_charges")          = defaults.op_condition_positive_charges,
        nb::arg("strategy_to_analyze_operational_status") = defaults.strategy_to_analyze_operational_status,
        nb::arg("termination_cond")                       = defaults.termination_cond,
        nb::arg("simulation_results_retention")           = defaults.simulation_results_retention, doc.c_str());
}

}  // namespace detail

/**
 * @brief Registers assessment options, result types, and the detailed assessment overloads.
 * @param m Python module.
 */
void register_assess_operationality(nb::module_& m)
{
    using fiction::sidb::layout;
    using fiction::sidb::simulation::logic::operational_assessment;
    using fiction::sidb::simulation::logic::operational_status;
    using row         = operational_assessment::operational_assessment_for_input;
    using termination = operational_options::termination_condition;
    using retention   = operational_options::simulation_results_mode;
    using wires       = std::vector<fiction::sidb::simulation::logic::bdl_wire>;

    nb::enum_<termination>(m, "is_operational_params_termination_condition", "When to stop evaluating input patterns.")
        .value("ON_FIRST_NON_OPERATIONAL", termination::ON_FIRST_NON_OPERATIONAL)
        .value("ALL_INPUT_COMBINATIONS_ASSESSED", termination::ALL_INPUT_COMBINATIONS_ASSESSED);
    nb::enum_<retention>(m, "simulation_results_mode", "Whether to keep results from physical simulations.")
        .value("KEEP_SIMULATION_RESULTS", retention::KEEP_SIMULATION_RESULTS)
        .value("DISCARD_SIMULATION_RESULTS", retention::DISCARD_SIMULATION_RESULTS);

    nb::class_<row>(m, "operational_assessment_for_input", "Operational assessment for one input pattern.")
        .def(nb::init<operational_status>(), nb::arg("op_status"),
             R"doc(Create an assessment for an input pattern.

Args:
    op_status: Initial operational status.)doc")
        .def_ro("status", &row::status, "Operational status of this input.")
        .def_ro("simulation_results", &row::simulation_results, "Retained simulation result, if available.");
    nb::class_<operational_assessment>(m, "operational_assessment", "Operational assessment of a SiDB gate.")
        .def(nb::init<operational_status>(), nb::arg("op_status"),
             R"doc(Create an assessment for a gate.

Args:
    op_status: Initial operational status.)doc")
        .def_ro("status", &operational_assessment::status, "Overall operational status.")
        .def_ro("simulator_invocations", &operational_assessment::simulator_invocations,
                "Number of simulator invocations.")
        .def_ro("assessment_per_input", &operational_assessment::assessment_per_input,
                "Requested per-input assessments, in binary input order.");

    detail::register_assessment_overload<layout>(m, "lyt", nb::kw_only());
    detail::register_assessment_overload<layout, wires, wires, std::optional<layout>>(
        m, "lyt", nb::arg("input_bdl_wire"), nb::arg("output_bdl_wire"), nb::kw_only(),
        nb::arg("canvas_lyt") = std::nullopt);
    detail::register_assessment_overload<std::vector<layout>, wires, wires, std::optional<layout>>(
        m, "input_pattern_layouts", nb::arg("input_bdl_wire"), nb::arg("output_bdl_wire"), nb::kw_only(),
        nb::arg("canvas_lyt") = std::nullopt);
}

}  // namespace pyfiction
