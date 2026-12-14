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
 * @brief Python bindings for `fiction/technology/sidb/simulation/engines/clustercomplete.hpp`.
 * @author Willem Lambooy (wlambooy)
 * @author Marcel Walter (marcelwa)
 */

#include <optional>

#include <nanobind/nanobind.h>
#include <nanobind/stl/optional.h>  // NOLINT(misc-include-cleaner): enables keyword options

#if (FICTION_ALGLIB_ENABLED)

#include "pyfiction/simulation_parameters.hpp"

#include <fiction/technology/sidb/layout.hpp>
#include <fiction/technology/sidb/simulation/engines/clustercomplete.hpp>

#include <utility>

#include <nanobind/stl/function.h>       // NOLINT(misc-include-cleaner)
#include <nanobind/stl/string_view.h>    // NOLINT(misc-include-cleaner)
#include <nanobind/stl/unordered_map.h>  // NOLINT(misc-include-cleaner)
#include <nanobind/stl/vector.h>         // NOLINT(misc-include-cleaner)

/** @brief Namespace alias for nanobind. */
namespace nb = nanobind;

namespace pyfiction
{

/** @brief Native options constructed for each Python call. */
using clustercomplete_options = fiction::sidb::simulation::engines::clustercomplete_params;

/**
 * @brief Binds clustercomplete helpers.
 * @param m Python module.
 */
void register_clustercomplete(nb::module_& m)
{

    /**
     * Report *Ground State Space* stats.
     */
    nb::enum_<clustercomplete_options::ground_state_space_reporting>(
        m, "ground_state_space_reporting",
        R"doc(Control the output of ClusterComplete ground state space statistics.)doc")
        .value("ON", clustercomplete_options::ground_state_space_reporting::ON,
               R"doc(Print statistics to standard output.)doc")
        .value("OFF", clustercomplete_options::ground_state_space_reporting::OFF, R"doc(Suppress statistics.)doc");

    m.def(
        "clustercomplete",
        [](const fiction::sidb::layout& lyt, const decltype(clustercomplete_options{}.sim_params.base) base,
           const decltype(clustercomplete_options{}.sim_params.mu_minus)                      mu_minus,
           const decltype(clustercomplete_options{}.sim_params.epsilon_r)                     epsilon_r,
           const decltype(clustercomplete_options{}.sim_params.lambda_tf)                     lambda_tf,
           const std::optional<decltype(clustercomplete_options{}.local_external_potential)>& local_external_potential,
           const decltype(clustercomplete_options{}.global_potential)                         global_potential,
           const decltype(clustercomplete_options{}
                              .num_overlapping_witnesses_limit_gss) num_overlapping_witnesses_limit_gss,
           const std::optional<decltype(clustercomplete_options{}.available_threads)> available_threads,
           const decltype(clustercomplete_options{}.report_gss_stats)                 report_gss_stats,
           const decltype(clustercomplete_options{}.on_progress)&                     on_progress,
           const decltype(clustercomplete_options{}.on_worker_progress)&              on_worker_progress,
           const decltype(clustercomplete_options{}.validity_witness_partitioning_max_cluster_size_gss)
               validity_witness_partitioning_max_cluster_size_gss)
        {
            clustercomplete_options       defaults{};
            const clustercomplete_options params{
                .sim_params = make_simulation_parameters(base, mu_minus, epsilon_r, lambda_tf),
                .local_external_potential =
                    local_external_potential.value_or(std::move(defaults.local_external_potential)),
                .global_potential = global_potential,
                .validity_witness_partitioning_max_cluster_size_gss =
                    validity_witness_partitioning_max_cluster_size_gss,
                .num_overlapping_witnesses_limit_gss = num_overlapping_witnesses_limit_gss,
                .available_threads  = available_threads ? *available_threads : defaults.available_threads,
                .report_gss_stats   = report_gss_stats,
                .on_progress        = on_progress,
                .on_worker_progress = on_worker_progress};
            const nb::gil_scoped_release release{};
            return fiction::sidb::simulation::engines::clustercomplete(lyt, params);
        },
        nb::arg("lyt"), nb::kw_only(), nb::arg("base") = clustercomplete_options{}.sim_params.base,
        nb::arg("mu_minus")                            = clustercomplete_options{}.sim_params.mu_minus,
        nb::arg("epsilon_r")                           = clustercomplete_options{}.sim_params.epsilon_r,
        nb::arg("lambda_tf")                           = clustercomplete_options{}.sim_params.lambda_tf,
        nb::arg("local_external_potential")            = nb::none(),
        nb::arg("global_potential")                    = clustercomplete_options{}.global_potential,
        nb::arg("num_overlapping_witnesses_limit_gss") = clustercomplete_options{}.num_overlapping_witnesses_limit_gss,
        nb::arg("available_threads")                   = nb::none(),
        nb::arg("report_gss_stats")                    = clustercomplete_options{}.report_gss_stats,
        nb::arg("on_progress").none() = nb::none(), nb::arg("on_worker_progress").none() = nb::none(),
        nb::arg("validity_witness_partitioning_max_cluster_size_gss") =
            clustercomplete_options{}.validity_witness_partitioning_max_cluster_size_gss,
        R"doc(Simulate an SiDB layout by partitioning it into clusters with ClusterComplete.

This exact search prunes configurations that cannot satisfy population
stability before unfolding the remaining clusters. Larger witness limits
can reduce unfolding work at the cost of more expensive pruning.

Args:
    lyt: SiDB layout to simulate.
    base: Number of charge states. Use 2 for negative and neutral, or 3 to include positive charges.
    mu_minus: Finite neutral-to-negative transition energy in eV.
    epsilon_r: Positive, finite relative permittivity (dimensionless).
    lambda_tf: Positive Thomas-Fermi screening length in nm. Use math.inf to disable screening.
    local_external_potential: Map each biased SiDB or charged defect site to its
        applied potential in V, or pass None for no local bias.
    global_potential: Additional potential in V at every SiDB.
    num_overlapping_witnesses_limit_gss: Maximum number of overlapping witnesses to consider
        when pruning the ground state space. Partitioning can take factorial time
        in the number of overlapping witnesses.
    available_threads: Worker count for unfolding. None uses the available hardware threads
        and zero selects a single worker.
    report_gss_stats: Set to ground_state_space_reporting.ON to print pruning statistics
        to standard output. Reporting is off by default.
    on_progress: Optional callback receiving (task, completed, total).
        Counts unfolded charge space compositions. A zero total means the total is unknown.
    on_worker_progress: Optional callback receiving (worker, count, description,
        completed, total, active). Worker IDs start at zero. A zero total means unknown work.
    validity_witness_partitioning_max_cluster_size_gss: Largest cluster for which to partition
        validity witnesses during ground state space construction.

Returns:
    A simulation result containing all physically valid distributions and their energies in eV.

Raises:
    ValueError: If base is not 2 or 3, mu_minus is nonfinite, epsilon_r is nonpositive
        or nonfinite, or lambda_tf is nonpositive or NaN.
    IndexError: If a site has an invalid lattice basis index.)doc");
}

}  // namespace pyfiction

#else  // FICTION_ALGLIB_ENABLED

/** @brief Namespace alias for nanobind. */
namespace nb = nanobind;

namespace pyfiction
{

/**
 * @brief Disable ClusterComplete.
 * @param m Python module.
 */
void register_clustercomplete([[maybe_unused]] nb::module_& m) {}

}  // namespace pyfiction

#endif  // FICTION_ALGLIB_ENABLED
