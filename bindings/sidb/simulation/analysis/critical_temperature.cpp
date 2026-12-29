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
 * @brief Python bindings for `fiction/technology/sidb/simulation/analysis/critical_temperature.hpp`.
 * @author Marcel Walter (marcelwa)
 * @author Jan Drewniok (Drewniok)
 * @author Simon Hofmann (simon1hofmann)
 */

#include "pyfiction/operational_parameters.hpp"
#include "pyfiction/simulation_parameters.hpp"

#include <fiction/technology/sidb/layout.hpp>
#include <fiction/technology/sidb/simulation/analysis/critical_temperature.hpp>
#include <fiction/technology/sidb/simulation/logic/detect_bdl_pairs.hpp>
#include <fiction/technology/sidb/simulation/logic/detect_bdl_wires.hpp>

#include <kitty/dynamic_truth_table.hpp>

#include <sstream>
#include <vector>

#include <nanobind/nanobind.h>
#include <nanobind/stl/function.h>     // NOLINT(misc-include-cleaner)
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
using critical_temperature_options = fiction::sidb::simulation::analysis::critical_temperature_params;

namespace detail
{

/**
 * @brief Registers the critical temperature algorithms on `sidb_layout`.
 *
 * @param m The module.
 */
inline void register_critical_temperature_functions(nb::module_& m)
{
    using fiction::sidb::layout;

    using fiction::sidb::simulation::analysis::critical_temperature_stats;
    using fiction::sidb::simulation::logic::bdl_pair;
    using fiction::sidb::simulation::logic::bdl_wire;

    m.def(
        "critical_temperature_gate_based",
        [](const layout& lyt, const std::vector<kitty::dynamic_truth_table>& spec,
           const decltype(operational_options{}.timeout)              timeout,
           const decltype(operational_options{}.sim_params.base)      base,
           const decltype(operational_options{}.sim_params.mu_minus)  mu_minus,
           const decltype(operational_options{}.sim_params.epsilon_r) epsilon_r,
           const decltype(operational_options{}.sim_params.lambda_tf) lambda_tf,
           const decltype(operational_options{}.sim_engine)           sim_engine,
           const decltype(operational_options{}.input_bdl_iterator_params.bdl_wire_params.threshold_bdl_interdistance)
                                                                                            threshold_bdl_interdistance,
           const decltype(operational_options{}
                              .input_bdl_iterator_params.bdl_wire_params.bdl_pairs_params
                              .minimum_distance)                                            minimum_distance,
           const decltype(operational_options{}
                              .input_bdl_iterator_params.bdl_wire_params.bdl_pairs_params
                              .maximum_distance)                                            maximum_distance,
           const decltype(operational_options{}.input_bdl_iterator_params.input_bdl_config) input_bdl_config,
           const decltype(operational_options{}.op_condition)                               op_condition,
           const decltype(operational_options{}
                              .strategy_to_analyze_operational_status)        strategy_to_analyze_operational_status,
           const decltype(critical_temperature_options{}.confidence_level)    confidence_level,
           const decltype(critical_temperature_options{}.max_temperature)     max_temperature,
           const decltype(critical_temperature_options{}.on_progress)&        on_progress,
           const decltype(critical_temperature_options{}.on_worker_progress)& on_worker_progress,
           critical_temperature_stats*                                        stats)
        {
            validate_confidence_level(confidence_level);
            const critical_temperature_options params{
                .operational_params =
                    make_operational_parameters(timeout, base, mu_minus, epsilon_r, lambda_tf, sim_engine,
                                                threshold_bdl_interdistance, minimum_distance, maximum_distance,
                                                input_bdl_config, op_condition, strategy_to_analyze_operational_status),
                .confidence_level   = confidence_level,
                .max_temperature    = max_temperature,
                .on_progress        = on_progress,
                .on_worker_progress = on_worker_progress};
            return run_with_stats(stats,
                                  [&](auto* local_stats)
                                  {
                                      return fiction::sidb::simulation::analysis::critical_temperature_gate_based(
                                          lyt, spec, params, local_stats);
                                  });
        },
        nb::arg("lyt"), nb::arg("spec"), nb::kw_only(),
        nb::arg("timeout")    = critical_temperature_options{}.operational_params.timeout,
        nb::arg("base")       = critical_temperature_options{}.operational_params.sim_params.base,
        nb::arg("mu_minus")   = critical_temperature_options{}.operational_params.sim_params.mu_minus,
        nb::arg("epsilon_r")  = critical_temperature_options{}.operational_params.sim_params.epsilon_r,
        nb::arg("lambda_tf")  = critical_temperature_options{}.operational_params.sim_params.lambda_tf,
        nb::arg("sim_engine") = critical_temperature_options{}.operational_params.sim_engine,
        nb::arg("threshold_bdl_interdistance") =
            critical_temperature_options{}
                .operational_params.input_bdl_iterator_params.bdl_wire_params.threshold_bdl_interdistance,
        nb::arg("minimum_distance") =
            critical_temperature_options{}
                .operational_params.input_bdl_iterator_params.bdl_wire_params.bdl_pairs_params.minimum_distance,
        nb::arg("maximum_distance") =
            critical_temperature_options{}
                .operational_params.input_bdl_iterator_params.bdl_wire_params.bdl_pairs_params.maximum_distance,
        nb::arg("input_bdl_config") =
            critical_temperature_options{}.operational_params.input_bdl_iterator_params.input_bdl_config,
        nb::arg("op_condition") = critical_temperature_options{}.operational_params.op_condition,
        nb::arg("strategy_to_analyze_operational_status") =
            critical_temperature_options{}.operational_params.strategy_to_analyze_operational_status,
        nb::arg("confidence_level")   = critical_temperature_options{}.confidence_level,
        nb::arg("max_temperature")    = critical_temperature_options{}.max_temperature,
        nb::arg("on_progress").none() = nb::none(), nb::arg("on_worker_progress").none() = nb::none(),
        nb::arg("stats") = nullptr,
        R"doc(Find the temperature at which gate operation falls below the requested confidence.

Each distinct charge configuration contributes once to the thermal weights.
The search checks when the total probability of incorrect configurations
exceeds 1 - confidence_level.

Args:
    lyt: SiDB gate layout from which to detect input and output wires.
    spec: One truth table per output, all with the same number of inputs.
    timeout: Total time budget in milliseconds. The default is unlimited and zero expires immediately.
    base: Number of charge states. Use 2 for negative and neutral, or 3 to include positive charges.
    mu_minus: Finite neutral-to-negative transition energy in eV.
    epsilon_r: Positive, finite relative permittivity (dimensionless).
    lambda_tf: Positive Thomas-Fermi screening length in nm. Use math.inf to disable screening.
    sim_engine: SiDB simulation engine. QuickSim requires a base of 2.
        ClusterComplete requires an unlimited budget.
    threshold_bdl_interdistance: Adjacent BDL pairs must be closer than this distance in nm.
    minimum_distance: Lower bound in nm on the SiDB separation within a BDL pair.
    maximum_distance: Upper bound in nm on the SiDB separation within a BDL pair.
    input_bdl_config: Encode input bits by perturber presence or distance.
    op_condition: Whether to tolerate or reject kinks along BDL wires.
    strategy_to_analyze_operational_status: Accepted for consistency with
        operational checks. The temperature calculation always uses simulation.
    confidence_level: Minimum probability of correct operation, strictly between 0 and 1.
    max_temperature: Upper limit in K for the search in 0.01 K steps.
    on_progress: Optional callback receiving (task, completed, total).
        Reports the number of input patterns simulated.
    on_worker_progress: Optional callback receiving (worker, count, description,
        completed, total, active). Worker IDs start at zero. A zero total means unknown work.
    stats: A critical_temperature_stats object to fill in place, or None to discard the statistics.

Returns:
    The lowest critical temperature across input patterns in K, capped at
    max_temperature. The result is 0.0 K for an empty layout or if any input
    permits positive charges, yields no valid distributions, or has no
    correct ground state.

Raises:
    ValueError: If the engine, specification, physical parameters or confidence level are invalid, max_temperature
        is negative, nonfinite, or too large to count in centikelvins, the BDL bounds
        are reversed or NaN, or ClusterComplete has a finite time budget.
        A nonempty layout requires one input BDL wire per truth table variable and
        one output BDL pair per truth table. REJECT_KINKS also requires one wire per output.
    IndexError: If a site has an invalid lattice basis index.
    TimeoutError: If the total time budget expires.)doc");
    m.def(
        "critical_temperature_gate_based",
        [](const std::vector<layout>& input_pattern_layouts, const std::vector<kitty::dynamic_truth_table>& spec,
           const std::vector<bdl_pair>& output_bdl_pairs, const std::vector<bdl_wire>& input_bdl_wires,
           const std::vector<bdl_wire>& output_bdl_wires, const decltype(operational_options{}.timeout) timeout,
           const decltype(operational_options{}.sim_params.base)                            base,
           const decltype(operational_options{}.sim_params.mu_minus)                        mu_minus,
           const decltype(operational_options{}.sim_params.epsilon_r)                       epsilon_r,
           const decltype(operational_options{}.sim_params.lambda_tf)                       lambda_tf,
           const decltype(operational_options{}.sim_engine)                                 sim_engine,
           const decltype(operational_options{}
                              .input_bdl_iterator_params.bdl_wire_params.bdl_pairs_params
                              .minimum_distance)                                            minimum_distance,
           const decltype(operational_options{}
                              .input_bdl_iterator_params.bdl_wire_params.bdl_pairs_params
                              .maximum_distance)                                            maximum_distance,
           const decltype(operational_options{}.input_bdl_iterator_params.input_bdl_config) input_bdl_config,
           const decltype(operational_options{}.op_condition)                               op_condition,
           const decltype(operational_options{}
                              .strategy_to_analyze_operational_status)        strategy_to_analyze_operational_status,
           const decltype(critical_temperature_options{}.confidence_level)    confidence_level,
           const decltype(critical_temperature_options{}.max_temperature)     max_temperature,
           const decltype(critical_temperature_options{}.on_progress)&        on_progress,
           const decltype(critical_temperature_options{}.on_worker_progress)& on_worker_progress,
           critical_temperature_stats*                                        stats)
        {
            validate_confidence_level(confidence_level);
            const critical_temperature_options params{
                .operational_params = make_operational_parameters(
                    timeout, base, mu_minus, epsilon_r, lambda_tf, sim_engine,
                    critical_temperature_options{}
                        .operational_params.input_bdl_iterator_params.bdl_wire_params.threshold_bdl_interdistance,
                    minimum_distance, maximum_distance, input_bdl_config, op_condition,
                    strategy_to_analyze_operational_status),
                .confidence_level   = confidence_level,
                .max_temperature    = max_temperature,
                .on_progress        = on_progress,
                .on_worker_progress = on_worker_progress};
            return run_with_stats(stats,
                                  [&](auto* local_stats)
                                  {
                                      return fiction::sidb::simulation::analysis::critical_temperature_gate_based(
                                          input_pattern_layouts, spec, params, output_bdl_pairs, input_bdl_wires,
                                          output_bdl_wires, local_stats);
                                  });
        },
        nb::arg("input_pattern_layouts"), nb::arg("spec"), nb::arg("output_bdl_pairs"), nb::arg("input_bdl_wires"),
        nb::arg("output_bdl_wires"), nb::kw_only(),
        nb::arg("timeout")    = critical_temperature_options{}.operational_params.timeout,
        nb::arg("base")       = critical_temperature_options{}.operational_params.sim_params.base,
        nb::arg("mu_minus")   = critical_temperature_options{}.operational_params.sim_params.mu_minus,
        nb::arg("epsilon_r")  = critical_temperature_options{}.operational_params.sim_params.epsilon_r,
        nb::arg("lambda_tf")  = critical_temperature_options{}.operational_params.sim_params.lambda_tf,
        nb::arg("sim_engine") = critical_temperature_options{}.operational_params.sim_engine,
        nb::arg("minimum_distance") =
            critical_temperature_options{}
                .operational_params.input_bdl_iterator_params.bdl_wire_params.bdl_pairs_params.minimum_distance,
        nb::arg("maximum_distance") =
            critical_temperature_options{}
                .operational_params.input_bdl_iterator_params.bdl_wire_params.bdl_pairs_params.maximum_distance,
        nb::arg("input_bdl_config") =
            critical_temperature_options{}.operational_params.input_bdl_iterator_params.input_bdl_config,
        nb::arg("op_condition") = critical_temperature_options{}.operational_params.op_condition,
        nb::arg("strategy_to_analyze_operational_status") =
            critical_temperature_options{}.operational_params.strategy_to_analyze_operational_status,
        nb::arg("confidence_level")   = critical_temperature_options{}.confidence_level,
        nb::arg("max_temperature")    = critical_temperature_options{}.max_temperature,
        nb::arg("on_progress").none() = nb::none(), nb::arg("on_worker_progress").none() = nb::none(),
        nb::arg("stats") = nullptr,
        R"doc(Find the critical temperature of a gate with precomputed input patterns and wires.

Reuse these layouts and wires when varying physical parameters. Each distinct
configuration contributes once to the probability of incorrect operation.
The search checks when this probability exceeds 1 - confidence_level.

Args:
    input_pattern_layouts: One SiDB layout per input pattern, indexed by pattern number.
    spec: One truth table per output, all with the same number of inputs.
    output_bdl_pairs: One output pair per truth table, in the same order.
    input_bdl_wires: Input wires in input bit order.
    output_bdl_wires: Output wires in truth table order.
    timeout: Total time budget in milliseconds. The default is unlimited and zero expires immediately.
    base: Number of charge states. Use 2 for negative and neutral, or 3 to include positive charges.
    mu_minus: Finite neutral-to-negative transition energy in eV.
    epsilon_r: Positive, finite relative permittivity (dimensionless).
    lambda_tf: Positive Thomas-Fermi screening length in nm. Use math.inf to disable screening.
    sim_engine: SiDB simulation engine. QuickSim requires a base of 2.
        ClusterComplete requires an unlimited budget.
    minimum_distance: Lower BDL pair bound in nm. Checked for consistency with
        maximum_distance, but the supplied pairs are used directly.
    maximum_distance: Corresponding upper bound in nm.
    input_bdl_config: Ignored because the supplied layouts already encode the inputs.
    op_condition: Whether to tolerate or reject kinks along BDL wires.
    strategy_to_analyze_operational_status: Accepted for consistency with
        operational checks. The temperature calculation always uses simulation.
    confidence_level: Minimum probability of correct operation, strictly between 0 and 1.
    max_temperature: Upper limit in K for the search in 0.01 K steps.
    on_progress: Optional callback receiving (task, completed, total).
        Reports the number of input patterns simulated.
    on_worker_progress: Optional callback receiving (worker, count, description,
        completed, total, active). Worker IDs start at zero. A zero total means unknown work.
    stats: A critical_temperature_stats object to fill in place, or None to discard the statistics.

Returns:
    The lowest critical temperature across input patterns in K, capped at
    max_temperature. The result is 0.0 K for an empty layout or if any input
    permits positive charges, yields no valid distributions, or has no
    correct ground state.

Raises:
    ValueError: If the engine, specification, physical parameters or confidence level are invalid, max_temperature
        is negative, nonfinite, or too large to count in centikelvins, the BDL bounds
        are reversed or NaN, REJECT_KINKS lacks one wire per input and output, or
        ClusterComplete has a finite time budget.
        The input layout count must match the number of input patterns and the
        output pair count must match the number of truth tables.
    IndexError: If a site has an invalid lattice basis index.
    TimeoutError: If the total time budget expires.)doc");
    m.def(
        "critical_temperature_non_gate_based",
        [](const layout& lyt, const decltype(operational_options{}.timeout) timeout,
           const decltype(operational_options{}.sim_params.base)              base,
           const decltype(operational_options{}.sim_params.mu_minus)          mu_minus,
           const decltype(operational_options{}.sim_params.epsilon_r)         epsilon_r,
           const decltype(operational_options{}.sim_params.lambda_tf)         lambda_tf,
           const decltype(operational_options{}.sim_engine)                   sim_engine,
           const decltype(critical_temperature_options{}.confidence_level)    confidence_level,
           const decltype(critical_temperature_options{}.max_temperature)     max_temperature,
           const decltype(critical_temperature_options{}.on_progress)&        on_progress,
           const decltype(critical_temperature_options{}.on_worker_progress)& on_worker_progress,
           critical_temperature_stats*                                        stats)
        {
            validate_confidence_level(confidence_level);
            const critical_temperature_options params{
                .operational_params = {.sim_params = make_simulation_parameters(base, mu_minus, epsilon_r, lambda_tf),
                                       .sim_engine = sim_engine,
                                       .timeout    = timeout},
                .confidence_level   = confidence_level,
                .max_temperature    = max_temperature,
                .on_progress        = on_progress,
                .on_worker_progress = on_worker_progress};
            return run_with_stats(stats,
                                  [&](auto* local_stats)
                                  {
                                      return fiction::sidb::simulation::analysis::critical_temperature_non_gate_based(
                                          lyt, params, local_stats);
                                  });
        },
        nb::arg("lyt"), nb::kw_only(), nb::arg("timeout") = critical_temperature_options{}.operational_params.timeout,
        nb::arg("base")               = critical_temperature_options{}.operational_params.sim_params.base,
        nb::arg("mu_minus")           = critical_temperature_options{}.operational_params.sim_params.mu_minus,
        nb::arg("epsilon_r")          = critical_temperature_options{}.operational_params.sim_params.epsilon_r,
        nb::arg("lambda_tf")          = critical_temperature_options{}.operational_params.sim_params.lambda_tf,
        nb::arg("sim_engine")         = critical_temperature_options{}.operational_params.sim_engine,
        nb::arg("confidence_level")   = critical_temperature_options{}.confidence_level,
        nb::arg("max_temperature")    = critical_temperature_options{}.max_temperature,
        nb::arg("on_progress").none() = nb::none(), nb::arg("on_worker_progress").none() = nb::none(),
        nb::arg("stats") = nullptr,
        R"doc(Find the temperature at which ground-state occupation falls below the requested confidence.

Args:
    lyt: SiDB layout to simulate.
    timeout: Total time budget in milliseconds. The default is unlimited and zero expires immediately.
    base: Number of charge states. Use 2 for negative and neutral, or 3 to include positive charges.
    mu_minus: Finite neutral-to-negative transition energy in eV.
    epsilon_r: Positive, finite relative permittivity (dimensionless).
    lambda_tf: Positive Thomas-Fermi screening length in nm. Use math.inf to disable screening.
    sim_engine: Use QUICKEXACT, QUICKSIM, or CLUSTERCOMPLETE when available.
        QuickSim uses two charge states. ClusterComplete requires an unlimited budget.
    confidence_level: Minimum ground-state probability, strictly between 0 and 1.
    max_temperature: Upper limit in K for the search in 0.01 K steps.
    on_progress: Optional callback receiving (task, completed, total).
        A total of zero means the amount of work is unknown.
    on_worker_progress: Optional callback receiving (worker, count, description,
        completed, total, active). Worker IDs start at zero. A zero total means unknown work.
    stats: A critical_temperature_stats object to fill in place, or None to discard the statistics.

Returns:
    The critical temperature in K, capped at max_temperature. The result
    stays at max_temperature when no excited state is populated above the
    threshold or the engine finds no valid configuration.

Raises:
    ValueError: If the engine, physical parameters or confidence level are invalid, max_temperature
        is negative, nonfinite, or too large to count in centikelvins, or ClusterComplete
        has a finite time budget.
    IndexError: If a site has an invalid lattice basis index.
    TimeoutError: If the total time budget expires.)doc");
}

}  // namespace detail

/**
 * @brief Binds critical temperature helpers.
 * @param m Python module.
 */
void register_critical_temperature(nb::module_& m)
{
    // Keep the GIL for statistics properties; native temperature analyses release it.
    /**
     * Critical temperature statistics.
     */
    nb::class_<fiction::sidb::simulation::analysis::critical_temperature_stats>(
        m, "critical_temperature_stats", R"doc(Simulation statistics for a critical temperature calculation.)doc")
        .def(nb::init<>(), R"doc(Create an empty set of critical temperature statistics.)doc")
        .def(
            "__repr__",
            [](const fiction::sidb::simulation::analysis::critical_temperature_stats& stats)
            {
                std::stringstream stream{};
                stats.report(stream);
                return stream.str();
            },
            R"doc(Return a report of valid configurations and their energy gap.)doc")
        .def_ro("algorithm_name", &fiction::sidb::simulation::analysis::critical_temperature_stats::algorithm_name,
                R"doc(Name of the algorithm used to find valid charge distributions.)doc")
        .def_ro("num_valid_lyt", &fiction::sidb::simulation::analysis::critical_temperature_stats::num_valid_lyt,
                R"doc(Number of valid charge configurations in the last nonempty simulation.)doc")
        .def_ro("energy_between_ground_state_and_first_erroneous",
                &fiction::sidb::simulation::analysis::critical_temperature_stats::
                    energy_between_ground_state_and_first_erroneous,
                R"doc(Smallest gap in meV from the ground state to an erroneous excited state.

For a non-gate simulation, this is the gap to the first excited state.
The value is math.inf if no such gap was found.)doc")
        .def_ro("num_simulator_invocations",
                &fiction::sidb::simulation::analysis::critical_temperature_stats::num_simulator_invocations,
                R"doc(Number of simulator calls during the critical temperature calculation.)doc")

        ;

    // NOTE be careful with the order of the following calls! Python will resolve the first matching overload!

    detail::register_critical_temperature_functions(m);
}

}  // namespace pyfiction
