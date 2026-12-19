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
 * @brief Python bindings for `fiction/technology/sidb/simulation/defects/displacement_robustness_domain.hpp`.
 * @author Jan Drewniok (Drewniok)
 * @author Marcel Walter (marcelwa)
 */

#include "pyfiction/operational_parameters.hpp"

#include <fiction/technology/sidb/layout.hpp>
#include <fiction/technology/sidb/simulation/defects/displacement_robustness_domain.hpp>

#include <kitty/dynamic_truth_table.hpp>

#include <cmath>
#include <optional>
#include <utility>
#include <vector>

#include <nanobind/nanobind.h>
#include <nanobind/stl/chrono.h>       // NOLINT(misc-include-cleaner)
#include <nanobind/stl/function.h>     // NOLINT(misc-include-cleaner)
#include <nanobind/stl/optional.h>     // NOLINT(misc-include-cleaner): enables keyword options
#include <nanobind/stl/pair.h>         // NOLINT(misc-include-cleaner)
#include <nanobind/stl/set.h>          // NOLINT(misc-include-cleaner)
#include <nanobind/stl/string_view.h>  // NOLINT(misc-include-cleaner)
#include <nanobind/stl/vector.h>       // NOLINT(misc-include-cleaner)

/**
 * @brief Namespace alias for nanobind.
 */
namespace nb = nanobind;

namespace pyfiction
{

/** @brief Native options constructed for each Python call. */
using displacement_robustness_domain_options =
    fiction::sidb::simulation::defects::displacement_robustness_domain_params;

/**
 * @brief Binds displacement robustness domain helpers.
 * @param m Python module.
 */
void register_displacement_robustness_domain(nb::module_& m)
{
    // Keep the GIL for domain and statistics properties; the native robustness analysis releases it.
    using fiction::sidb::layout;
    using fiction::sidb::simulation::defects::displacement_robustness_domain;

    using fiction::sidb::simulation::defects::displacement_robustness_domain_stats;

    nb::enum_<displacement_robustness_domain_options::dimer_displacement_policy>(
        m, "dimer_displacement_policy", R"doc(Allowed movement of an SiDB relative to its original dimer.)doc")
        .value("STAY_ON_ORIGINAL_DIMER",
               displacement_robustness_domain_options::dimer_displacement_policy::STAY_ON_ORIGINAL_DIMER,
               R"doc(Restrict row shifts to the original pair of rows. Column shifts remain possible.)doc")
        .value("ALLOW_OTHER_DIMER",
               displacement_robustness_domain_options::dimer_displacement_policy::ALLOW_OTHER_DIMER,
               R"doc(Allow the SiDB to move to another dimer.)doc");

    nb::enum_<displacement_robustness_domain_options::displacement_analysis_mode>(
        m, "displacement_analysis_mode", R"doc(How to select displaced layouts for analysis.)doc")
        .value("EXHAUSTIVE", displacement_robustness_domain_options::displacement_analysis_mode::EXHAUSTIVE,
               R"doc(Analyze all displaced layouts.)doc")
        .value("RANDOM", displacement_robustness_domain_options::displacement_analysis_mode::RANDOM,
               R"doc(Analyze a random fraction of the displaced layouts.)doc");

    nb::class_<displacement_robustness_domain_stats>(
        m, "displacement_robustness_domain_stats",
        R"doc(Runtime and counts by operational verdict for displaced layouts.

When filtering applies, ``FILTER_ONLY`` skips simulation and can yield false
positives. Kink rejection can classify a layout as non-operational even
when its outputs match the specification.)doc")
        .def(nb::init<>(), R"doc(Initialize the runtime and both counts to zero.)doc")
        .def_rw("time_total", &displacement_robustness_domain_stats::time_total,
                R"doc(Total analysis time as a datetime.timedelta. Use total_seconds() for seconds.)doc")
        .def_rw("num_operational_sidb_displacements",
                &displacement_robustness_domain_stats::num_operational_sidb_displacements,
                R"doc(Number of displaced layouts classified as operational.)doc")
        .def_rw("num_non_operational_sidb_displacements",
                &displacement_robustness_domain_stats::num_non_operational_sidb_displacements,
                R"doc(Number of displaced layouts classified as non-operational.)doc");

    nb::class_<displacement_robustness_domain>(m, "displacement_robustness_domain",
                                               R"doc(Operational status of each displaced SiDB layout examined.)doc")
        .def(nb::init<>(), R"doc(Create a domain without any displaced layouts.)doc")
        .def_rw("influence_information", &displacement_robustness_domain::operational_values,
                R"doc(List of (layout, operational_status) pairs for the analyzed displacements.)doc");

    m.def(
        "determine_displacement_robustness_domain",
        [](const layout& lyt, const std::vector<kitty::dynamic_truth_table>& spec,
           const decltype(displacement_robustness_domain_options{}.analysis_mode)           analysis_mode,
           const decltype(displacement_robustness_domain_options{}.displacement_variations) displacement_variations,
           const decltype(operational_options{}.timeout)                                    timeout,
           const decltype(operational_options{}.sim_params.base)                            base,
           const decltype(operational_options{}.sim_params.mu_minus)                        mu_minus,
           const decltype(operational_options{}.sim_params.epsilon_r)                       epsilon_r,
           const decltype(operational_options{}.sim_params.lambda_tf)                       lambda_tf,
           const decltype(operational_options{}.sim_engine)                                 sim_engine,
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
                              .strategy_to_analyze_operational_status) strategy_to_analyze_operational_status,
           const std::optional<decltype(displacement_robustness_domain_options{}.fixed_sidbs)>&      fixed_sidbs,
           const decltype(displacement_robustness_domain_options{}.dimer_policy)                     dimer_policy,
           const std::optional<decltype(displacement_robustness_domain_options{}.number_of_threads)> number_of_threads,
           const decltype(displacement_robustness_domain_options{}.on_progress)&                     on_progress,
           displacement_robustness_domain_stats*                                                     stats,
           const decltype(displacement_robustness_domain_options{}
                              .percentage_of_analyzed_displaced_layouts) percentage_of_analyzed_displaced_layouts)
        {
            if (std::isnan(percentage_of_analyzed_displaced_layouts) || percentage_of_analyzed_displaced_layouts < 0 ||
                percentage_of_analyzed_displaced_layouts > 1)
            {
                throw nb::value_error("percentage_of_analyzed_displaced_layouts must be between 0 and 1");
            }
            displacement_robustness_domain_options       defaults{};
            const displacement_robustness_domain_options params{
                .analysis_mode                            = analysis_mode,
                .percentage_of_analyzed_displaced_layouts = percentage_of_analyzed_displaced_layouts,
                .displacement_variations                  = displacement_variations,
                .operational_params =
                    make_operational_parameters(timeout, base, mu_minus, epsilon_r, lambda_tf, sim_engine,
                                                threshold_bdl_interdistance, minimum_distance, maximum_distance,
                                                input_bdl_config, op_condition, strategy_to_analyze_operational_status),
                .fixed_sidbs       = fixed_sidbs.value_or(std::move(defaults.fixed_sidbs)),
                .dimer_policy      = dimer_policy,
                .number_of_threads = number_of_threads ? *number_of_threads : defaults.number_of_threads,
                .on_progress       = on_progress};
            const nb::gil_scoped_release release{};

            return fiction::sidb::simulation::defects::determine_displacement_robustness_domain(lyt, spec, params,
                                                                                                stats);
        },
        nb::arg("layout"), nb::arg("spec"), nb::kw_only(),
        nb::arg("analysis_mode")           = displacement_robustness_domain_options{}.analysis_mode,
        nb::arg("displacement_variations") = displacement_robustness_domain_options{}.displacement_variations,
        nb::arg("timeout")                 = displacement_robustness_domain_options{}.operational_params.timeout,
        nb::arg("base")       = displacement_robustness_domain_options{}.operational_params.sim_params.base,
        nb::arg("mu_minus")   = displacement_robustness_domain_options{}.operational_params.sim_params.mu_minus,
        nb::arg("epsilon_r")  = displacement_robustness_domain_options{}.operational_params.sim_params.epsilon_r,
        nb::arg("lambda_tf")  = displacement_robustness_domain_options{}.operational_params.sim_params.lambda_tf,
        nb::arg("sim_engine") = displacement_robustness_domain_options{}.operational_params.sim_engine,
        nb::arg("threshold_bdl_interdistance") =
            displacement_robustness_domain_options{}
                .operational_params.input_bdl_iterator_params.bdl_wire_params.threshold_bdl_interdistance,
        nb::arg("minimum_distance") =
            displacement_robustness_domain_options{}
                .operational_params.input_bdl_iterator_params.bdl_wire_params.bdl_pairs_params.minimum_distance,
        nb::arg("maximum_distance") =
            displacement_robustness_domain_options{}
                .operational_params.input_bdl_iterator_params.bdl_wire_params.bdl_pairs_params.maximum_distance,
        nb::arg("input_bdl_config") =
            displacement_robustness_domain_options{}.operational_params.input_bdl_iterator_params.input_bdl_config,
        nb::arg("op_condition") = displacement_robustness_domain_options{}.operational_params.op_condition,
        nb::arg("strategy_to_analyze_operational_status") =
            displacement_robustness_domain_options{}.operational_params.strategy_to_analyze_operational_status,
        nb::arg("fixed_sidbs")       = nb::none(),
        nb::arg("dimer_policy")      = displacement_robustness_domain_options{}.dimer_policy,
        nb::arg("number_of_threads") = nb::none(), nb::arg("on_progress").none() = nb::none(),
        nb::arg("stats") = nullptr,
        nb::arg("percentage_of_analyzed_displaced_layouts") =
            displacement_robustness_domain_options{}.percentage_of_analyzed_displaced_layouts,
        R"doc(Determine which displacements preserve the gate function.

Args:
    layout: Original SiDB gate layout.
    spec: One truth table per output, all with the same number of inputs.
    analysis_mode: Select exhaustive analysis or random sampling.
    displacement_variations: Maximum displacement in each direction as a pair
        (columns, rows). Each row is a single SiDB row, indexed by ``2 * y + z``.
    timeout: Total time budget in milliseconds. The default is unlimited and zero expires immediately.
    base: Number of charge states. Use 2 for negative and neutral, or 3 to include positive charges.
    mu_minus: Finite neutral-to-negative transition energy in eV.
    epsilon_r: Positive, finite relative permittivity (dimensionless).
    lambda_tf: Positive Thomas-Fermi screening length in nm. Use math.inf to disable screening.
    sim_engine: SiDB simulation engine. ClusterComplete requires an unlimited budget.
    threshold_bdl_interdistance: Adjacent BDL pairs must be closer than this distance in nm.
    minimum_distance: Lower bound in nm on the SiDB separation within a BDL pair.
    maximum_distance: Upper bound in nm on the SiDB separation within a BDL pair.
    input_bdl_config: Encode input bits by perturber presence or distance.
    op_condition: Whether to tolerate or reject kinks along BDL wires.
    strategy_to_analyze_operational_status: How to combine filtering and simulation.
    fixed_sidbs: Set of sites to keep fixed, or None for no fixed sites.
    dimer_policy: Whether row shifts can cross dimer boundaries. This does
        not restrict column shifts.
    number_of_threads: Worker count. None uses the available hardware threads and zero selects one worker.
    on_progress: Optional callback receiving (task, completed, total).
        Counts analyzed displaced layouts. A zero total means the total is unknown.
    stats: A displacement_robustness_domain_stats object to fill in place, or None.
    percentage_of_analyzed_displaced_layouts: Sampling fraction from 0 to 1 inclusive
        for RANDOM mode. At least one combination is tried even for zero.
        Combinations with colliding SiDBs are discarded after sampling.

Returns:
    A displacement robustness domain containing each analyzed layout and its status.

Raises:
    ValueError: If the sampling fraction or physical parameters are invalid, distance
        bounds are NaN or reversed, spec is empty or inconsistent, or the simulation
        engine does not support the layout or time budget.
    IndexError: If a displacement exceeds the lattice range or a basis index is invalid.
    TimeoutError: If the total time budget expires.)doc");
}

}  // namespace pyfiction
