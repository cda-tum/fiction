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
 * @brief Python bindings for `fiction/technology/sidb/simulation/logic/operational_domain.hpp`.
 * @author Marcel Walter (marcelwa)
 * @author Jan Drewniok (Drewniok)
 * @author Willem Lambooy (wlambooy)
 */

#include "pyfiction/operational_parameters.hpp"

#include <fiction/technology/sidb/layout.hpp>
#include <fiction/technology/sidb/simulation/logic/is_operational.hpp>
#include <fiction/technology/sidb/simulation/logic/operational_domain.hpp>

#include <fmt/format.h>
#include <kitty/dynamic_truth_table.hpp>

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <optional>
#include <string>
#include <tuple>
#include <utility>
#include <vector>

#include <nanobind/nanobind.h>
#include <nanobind/ndarray.h>
#include <nanobind/operators.h>
#include <nanobind/stl/array.h>          // NOLINT(misc-include-cleaner)
#include <nanobind/stl/chrono.h>         // NOLINT(misc-include-cleaner)
#include <nanobind/stl/function.h>       // NOLINT(misc-include-cleaner)
#include <nanobind/stl/map.h>            // NOLINT(misc-include-cleaner)
#include <nanobind/stl/optional.h>       // NOLINT(misc-include-cleaner)
#include <nanobind/stl/pair.h>           // NOLINT(misc-include-cleaner)
#include <nanobind/stl/set.h>            // NOLINT(misc-include-cleaner)
#include <nanobind/stl/shared_ptr.h>     // NOLINT(misc-include-cleaner)
#include <nanobind/stl/string.h>         // NOLINT(misc-include-cleaner)
#include <nanobind/stl/string_view.h>    // NOLINT(misc-include-cleaner)
#include <nanobind/stl/tuple.h>          // NOLINT(misc-include-cleaner)
#include <nanobind/stl/unordered_map.h>  // NOLINT(misc-include-cleaner)
#include <nanobind/stl/unordered_set.h>  // NOLINT(misc-include-cleaner)
#include <nanobind/stl/vector.h>         // NOLINT(misc-include-cleaner)
#include <pyerrors.h>

/**
 * @brief Namespace alias for nanobind.
 */
namespace nb = nanobind;

namespace pyfiction
{

/** @brief Native options constructed for each Python call. */
using operational_domain_options = fiction::sidb::simulation::logic::operational_domain_params;

namespace detail
{

/**
 * Buffers behind the NumPy arrays of `operational_domain.to_numpy`. The operational flags are bytes because
 * `std::vector<bool>` has no contiguous storage.
 */
struct numpy_buffers
{
    /**
     * Row-major (points, dimensions) parameter values.
     */
    std::vector<double> coordinates;
    /**
     * One flag per point; 1 marks an operational point.
     */
    std::vector<std::uint8_t> operational;
};

/**
 * @brief Registers the operational domain and critical temperature domain algorithms on `sidb_layout`.
 *
 * @param m The module.
 */
inline void register_operational_domain_functions(nb::module_& m)
{
    using fiction::sidb::layout;

    using fiction::sidb::simulation::logic::operational_domain_stats;

    m.def(
        "operational_domain_grid_search",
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
                              .strategy_to_analyze_operational_status) strategy_to_analyze_operational_status,
           const std::optional<decltype(operational_domain_options{}.sweep_dimensions)>& sweep_dimensions,
           const std::optional<decltype(operational_domain_options{}.number_of_threads)> number_of_threads,
           const decltype(operational_domain_options{}.on_progress)&                     on_progress,
           const decltype(operational_domain_options{}.on_worker_progress)&              on_worker_progress,
           operational_domain_stats*                                                     stats)
        {
            operational_domain_options params{
                .operational_params =
                    make_operational_parameters(timeout, base, mu_minus, epsilon_r, lambda_tf, sim_engine,
                                                threshold_bdl_interdistance, minimum_distance, maximum_distance,
                                                input_bdl_config, op_condition, strategy_to_analyze_operational_status),
                .on_progress        = on_progress,
                .on_worker_progress = on_worker_progress};
            if (sweep_dimensions)
            {
                params.sweep_dimensions = *sweep_dimensions;
            }
            if (number_of_threads)
            {
                params.number_of_threads = *number_of_threads;
            }
            const nb::gil_scoped_release release{};
            return fiction::sidb::simulation::logic::operational_domain_grid_search(lyt, spec, params, stats);
        },
        nb::arg("lyt"), nb::arg("spec"), nb::kw_only(),
        nb::arg("timeout")    = operational_domain_options{}.operational_params.timeout,
        nb::arg("base")       = operational_domain_options{}.operational_params.sim_params.base,
        nb::arg("mu_minus")   = operational_domain_options{}.operational_params.sim_params.mu_minus,
        nb::arg("epsilon_r")  = operational_domain_options{}.operational_params.sim_params.epsilon_r,
        nb::arg("lambda_tf")  = operational_domain_options{}.operational_params.sim_params.lambda_tf,
        nb::arg("sim_engine") = operational_domain_options{}.operational_params.sim_engine,
        nb::arg("threshold_bdl_interdistance") =
            operational_domain_options{}
                .operational_params.input_bdl_iterator_params.bdl_wire_params.threshold_bdl_interdistance,
        nb::arg("minimum_distance") =
            operational_domain_options{}
                .operational_params.input_bdl_iterator_params.bdl_wire_params.bdl_pairs_params.minimum_distance,
        nb::arg("maximum_distance") =
            operational_domain_options{}
                .operational_params.input_bdl_iterator_params.bdl_wire_params.bdl_pairs_params.maximum_distance,
        nb::arg("input_bdl_config") =
            operational_domain_options{}.operational_params.input_bdl_iterator_params.input_bdl_config,
        nb::arg("op_condition") = operational_domain_options{}.operational_params.op_condition,
        nb::arg("strategy_to_analyze_operational_status") =
            operational_domain_options{}.operational_params.strategy_to_analyze_operational_status,
        nb::arg("sweep_dimensions") = nb::none(), nb::arg("number_of_threads") = nb::none(),
        nb::arg("on_progress").none() = nb::none(), nb::arg("on_worker_progress").none() = nb::none(),
        nb::arg("stats") = nullptr,
        R"doc(Check the gate at every point of the parameter grid.

Provide at least one sweep dimension. The number of operational checks
is the product of the sample counts along all dimensions.

Args:
    lyt: SiDB gate layout to check.
    spec: One truth table per output, all with the same number of inputs.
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
    sweep_dimensions: Ordered ranges overriding the corresponding physical parameters.
        None sweeps dimensionless epsilon_r and lambda_tf in nm, each from 1.0 to 10.0
        in steps of 0.1.
    number_of_threads: Worker count. None uses the available hardware threads and zero selects one worker.
    on_progress: Optional callback receiving (task, completed, total).
        A total of zero means the amount of work is unknown.
    on_worker_progress: Optional callback receiving (worker, count, description,
        completed, total, active). Worker IDs start at zero. A zero total means unknown work.
    stats: An operational_domain_stats object to fill in place, or None to discard the statistics.

Returns:
    An operational domain mapping each evaluated point to its operational status.

Raises:
    ValueError: If the specification, physical parameters, BDL bounds, or sweep dimensions
        are invalid, the grid is too large, or sweep coordinates coincide after rounding.
        QuickSim requires base 2 for simulation and rejects charged defects. ClusterComplete
        requires an unlimited budget.
        FILTER_ONLY requires REJECT_KINKS and at least one LOGIC site.
    IndexError: If a site has an invalid lattice basis index.
    TimeoutError: If the total time budget expires.)doc");
    m.def(
        "operational_domain_random_sampling",
        [](const layout& lyt, const std::vector<kitty::dynamic_truth_table>& spec, const std::size_t samples,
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
                              .strategy_to_analyze_operational_status) strategy_to_analyze_operational_status,
           const std::optional<decltype(operational_domain_options{}.sweep_dimensions)>& sweep_dimensions,
           const std::optional<decltype(operational_domain_options{}.number_of_threads)> number_of_threads,
           const decltype(operational_domain_options{}.on_progress)&                     on_progress,
           const decltype(operational_domain_options{}.on_worker_progress)&              on_worker_progress,
           const decltype(operational_domain_options{}.seed) seed, operational_domain_stats* stats)
        {
            operational_domain_options params{
                .operational_params =
                    make_operational_parameters(timeout, base, mu_minus, epsilon_r, lambda_tf, sim_engine,
                                                threshold_bdl_interdistance, minimum_distance, maximum_distance,
                                                input_bdl_config, op_condition, strategy_to_analyze_operational_status),
                .on_progress        = on_progress,
                .on_worker_progress = on_worker_progress,
                .seed               = seed};
            if (sweep_dimensions)
            {
                params.sweep_dimensions = *sweep_dimensions;
            }
            if (number_of_threads)
            {
                params.number_of_threads = *number_of_threads;
            }
            const nb::gil_scoped_release release{};

            return fiction::sidb::simulation::logic::operational_domain_random_sampling(lyt, spec, samples, params,
                                                                                        stats);
        },
        nb::arg("lyt"), nb::arg("spec"), nb::arg("samples"), nb::kw_only(),
        nb::arg("timeout")    = operational_domain_options{}.operational_params.timeout,
        nb::arg("base")       = operational_domain_options{}.operational_params.sim_params.base,
        nb::arg("mu_minus")   = operational_domain_options{}.operational_params.sim_params.mu_minus,
        nb::arg("epsilon_r")  = operational_domain_options{}.operational_params.sim_params.epsilon_r,
        nb::arg("lambda_tf")  = operational_domain_options{}.operational_params.sim_params.lambda_tf,
        nb::arg("sim_engine") = operational_domain_options{}.operational_params.sim_engine,
        nb::arg("threshold_bdl_interdistance") =
            operational_domain_options{}
                .operational_params.input_bdl_iterator_params.bdl_wire_params.threshold_bdl_interdistance,
        nb::arg("minimum_distance") =
            operational_domain_options{}
                .operational_params.input_bdl_iterator_params.bdl_wire_params.bdl_pairs_params.minimum_distance,
        nb::arg("maximum_distance") =
            operational_domain_options{}
                .operational_params.input_bdl_iterator_params.bdl_wire_params.bdl_pairs_params.maximum_distance,
        nb::arg("input_bdl_config") =
            operational_domain_options{}.operational_params.input_bdl_iterator_params.input_bdl_config,
        nb::arg("op_condition") = operational_domain_options{}.operational_params.op_condition,
        nb::arg("strategy_to_analyze_operational_status") =
            operational_domain_options{}.operational_params.strategy_to_analyze_operational_status,
        nb::arg("sweep_dimensions") = nb::none(), nb::arg("number_of_threads") = nb::none(),
        nb::arg("on_progress").none() = nb::none(), nb::arg("on_worker_progress").none() = nb::none(),
        nb::arg("seed") = nb::none(), nb::arg("stats") = nullptr,
        R"doc(Estimate the operational domain by sampling the grid at random.

Provide at least one sweep dimension. The number of distinct points
returned can be smaller than samples.

Args:
    lyt: SiDB gate layout to check.
    spec: One truth table per output, all with the same number of inputs.
    samples: Maximum number of uniform random draws. Repeated points are
        evaluated once. Sampling stops when all points have been drawn.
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
    sweep_dimensions: Ordered ranges overriding the corresponding physical parameters.
        None sweeps dimensionless epsilon_r and lambda_tf in nm, each from 1.0 to 10.0
        in steps of 0.1.
    number_of_threads: Worker count. None uses the available hardware threads and zero selects one worker.
    on_progress: Optional callback receiving (task, completed, total).
        A total of zero means the amount of work is unknown.
    on_worker_progress: Optional callback receiving (worker, count, description,
        completed, total, active). Worker IDs start at zero. A zero total means unknown work.
    seed: Seed for sample selection within one build. None draws a random seed.
    stats: An operational_domain_stats object to fill in place, or None to discard the statistics.

Returns:
    An operational domain mapping each evaluated point to its operational status.

Raises:
    ValueError: If the specification, physical parameters, BDL bounds, or sweep dimensions
        are invalid, the grid is too large, or sweep coordinates coincide after rounding.
        QuickSim requires base 2 for simulation and rejects charged defects. ClusterComplete
        requires an unlimited budget.
        FILTER_ONLY requires REJECT_KINKS and at least one LOGIC site.
    IndexError: If a site has an invalid lattice basis index.
    TimeoutError: If the total time budget expires.)doc");
    m.def(
        "operational_domain_adaptive_sampling",
        [](const layout& lyt, const std::vector<kitty::dynamic_truth_table>& spec, const std::size_t samples,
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
                              .strategy_to_analyze_operational_status) strategy_to_analyze_operational_status,
           const std::optional<decltype(operational_domain_options{}.sweep_dimensions)>& sweep_dimensions,
           const std::optional<decltype(operational_domain_options{}.number_of_threads)> number_of_threads,
           const decltype(operational_domain_options{}.on_progress)&                     on_progress,
           const decltype(operational_domain_options{}.on_worker_progress)&              on_worker_progress,
           const decltype(operational_domain_options{}.seed) seed, operational_domain_stats* stats)
        {
            operational_domain_options params{
                .operational_params =
                    make_operational_parameters(timeout, base, mu_minus, epsilon_r, lambda_tf, sim_engine,
                                                threshold_bdl_interdistance, minimum_distance, maximum_distance,
                                                input_bdl_config, op_condition, strategy_to_analyze_operational_status),
                .on_progress        = on_progress,
                .on_worker_progress = on_worker_progress,
                .seed               = seed};
            if (sweep_dimensions)
            {
                params.sweep_dimensions = *sweep_dimensions;
            }
            if (number_of_threads)
            {
                params.number_of_threads = *number_of_threads;
            }
            const nb::gil_scoped_release release{};

            return fiction::sidb::simulation::logic::operational_domain_adaptive_sampling(lyt, spec, samples, params,
                                                                                          stats);
        },
        nb::arg("lyt"), nb::arg("spec"), nb::arg("samples"), nb::kw_only(),
        nb::arg("timeout")    = operational_domain_options{}.operational_params.timeout,
        nb::arg("base")       = operational_domain_options{}.operational_params.sim_params.base,
        nb::arg("mu_minus")   = operational_domain_options{}.operational_params.sim_params.mu_minus,
        nb::arg("epsilon_r")  = operational_domain_options{}.operational_params.sim_params.epsilon_r,
        nb::arg("lambda_tf")  = operational_domain_options{}.operational_params.sim_params.lambda_tf,
        nb::arg("sim_engine") = operational_domain_options{}.operational_params.sim_engine,
        nb::arg("threshold_bdl_interdistance") =
            operational_domain_options{}
                .operational_params.input_bdl_iterator_params.bdl_wire_params.threshold_bdl_interdistance,
        nb::arg("minimum_distance") =
            operational_domain_options{}
                .operational_params.input_bdl_iterator_params.bdl_wire_params.bdl_pairs_params.minimum_distance,
        nb::arg("maximum_distance") =
            operational_domain_options{}
                .operational_params.input_bdl_iterator_params.bdl_wire_params.bdl_pairs_params.maximum_distance,
        nb::arg("input_bdl_config") =
            operational_domain_options{}.operational_params.input_bdl_iterator_params.input_bdl_config,
        nb::arg("op_condition") = operational_domain_options{}.operational_params.op_condition,
        nb::arg("strategy_to_analyze_operational_status") =
            operational_domain_options{}.operational_params.strategy_to_analyze_operational_status,
        nb::arg("sweep_dimensions") = nb::none(), nb::arg("number_of_threads") = nb::none(),
        nb::arg("on_progress").none() = nb::none(), nb::arg("on_worker_progress").none() = nb::none(),
        nb::arg("seed") = nb::none(), nb::arg("stats") = nullptr,
        R"doc(Estimate the operational domain by adaptive sampling.

A budget covering the grid runs grid search directly. Otherwise, start with a
Latin hypercube design. In each round, favor points near operational samples
and keep the proposal farthest from its nearest sampled neighbor. Small
disconnected regions can be missed. Distance comparisons can grow quadratically
with the sample budget.

Args:
    lyt: SiDB gate layout to check.
    spec: One truth table per output, all with the same number of inputs.
    samples: Maximum number of distinct grid points to evaluate.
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
    sweep_dimensions: Ordered ranges overriding the corresponding physical parameters.
        None sweeps dimensionless epsilon_r and lambda_tf in nm, each from 1.0 to 10.0
        in steps of 0.1.
    number_of_threads: Worker count. None uses the available hardware threads and zero selects one worker.
    on_progress: Optional callback receiving (task, completed, total).
        A total of zero means the amount of work is unknown.
    on_worker_progress: Optional callback receiving (worker, count, description,
        completed, total, active). Worker IDs start at zero. A zero total means unknown work.
    seed: Seed for sample selection within one build. None draws a random seed.
    stats: An operational_domain_stats object to fill in place, or None to discard the statistics.

Returns:
    An operational domain mapping each evaluated point to its operational status.

Raises:
    ValueError: If the specification, physical parameters, BDL bounds, or sweep dimensions
        are invalid, the grid is too large, or sweep coordinates coincide after rounding.
        QuickSim requires base 2 for simulation and rejects charged defects. ClusterComplete
        requires an unlimited budget.
        FILTER_ONLY requires REJECT_KINKS and at least one LOGIC site.
    IndexError: If a site has an invalid lattice basis index.
    TimeoutError: If the total time budget expires.)doc");
    m.def(
        "operational_domain_flood_fill",
        [](const layout& lyt, const std::vector<kitty::dynamic_truth_table>& spec, const std::size_t samples,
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
                              .strategy_to_analyze_operational_status) strategy_to_analyze_operational_status,
           const std::optional<decltype(operational_domain_options{}.sweep_dimensions)>& sweep_dimensions,
           const std::optional<decltype(operational_domain_options{}.number_of_threads)> number_of_threads,
           const decltype(operational_domain_options{}.on_progress)&                     on_progress,
           const decltype(operational_domain_options{}.on_worker_progress)&              on_worker_progress,
           const decltype(operational_domain_options{}.seed) seed, operational_domain_stats* stats)
        {
            operational_domain_options params{
                .operational_params =
                    make_operational_parameters(timeout, base, mu_minus, epsilon_r, lambda_tf, sim_engine,
                                                threshold_bdl_interdistance, minimum_distance, maximum_distance,
                                                input_bdl_config, op_condition, strategy_to_analyze_operational_status),
                .on_progress        = on_progress,
                .on_worker_progress = on_worker_progress,
                .seed               = seed};
            if (sweep_dimensions)
            {
                params.sweep_dimensions = *sweep_dimensions;
            }
            if (number_of_threads)
            {
                params.number_of_threads = *number_of_threads;
            }
            const nb::gil_scoped_release release{};
            return fiction::sidb::simulation::logic::operational_domain_flood_fill(lyt, spec, samples, params, stats);
        },
        nb::arg("lyt"), nb::arg("spec"), nb::arg("samples"), nb::kw_only(),
        nb::arg("timeout")    = operational_domain_options{}.operational_params.timeout,
        nb::arg("base")       = operational_domain_options{}.operational_params.sim_params.base,
        nb::arg("mu_minus")   = operational_domain_options{}.operational_params.sim_params.mu_minus,
        nb::arg("epsilon_r")  = operational_domain_options{}.operational_params.sim_params.epsilon_r,
        nb::arg("lambda_tf")  = operational_domain_options{}.operational_params.sim_params.lambda_tf,
        nb::arg("sim_engine") = operational_domain_options{}.operational_params.sim_engine,
        nb::arg("threshold_bdl_interdistance") =
            operational_domain_options{}
                .operational_params.input_bdl_iterator_params.bdl_wire_params.threshold_bdl_interdistance,
        nb::arg("minimum_distance") =
            operational_domain_options{}
                .operational_params.input_bdl_iterator_params.bdl_wire_params.bdl_pairs_params.minimum_distance,
        nb::arg("maximum_distance") =
            operational_domain_options{}
                .operational_params.input_bdl_iterator_params.bdl_wire_params.bdl_pairs_params.maximum_distance,
        nb::arg("input_bdl_config") =
            operational_domain_options{}.operational_params.input_bdl_iterator_params.input_bdl_config,
        nb::arg("op_condition") = operational_domain_options{}.operational_params.op_condition,
        nb::arg("strategy_to_analyze_operational_status") =
            operational_domain_options{}.operational_params.strategy_to_analyze_operational_status,
        nb::arg("sweep_dimensions") = nb::none(), nb::arg("number_of_threads") = nb::none(),
        nb::arg("on_progress").none() = nb::none(), nb::arg("on_worker_progress").none() = nb::none(),
        nb::arg("seed") = nb::none(), nb::arg("stats") = nullptr,
        R"doc(Explore operational regions by flood fill from random seed points.

This search needs at least two dimensions. It includes every point in
each seeded operational region, its one-step non-operational border, and
the initial samples. Diagonal neighbors count. Unseeded regions can be missed.

Args:
    lyt: SiDB gate layout to check.
    spec: One truth table per output, all with the same number of inputs.
    samples: Maximum number of uniform random draws for seed points.
        Duplicate draws are discarded. Sampling stops once the grid is covered.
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
    sweep_dimensions: Ordered ranges overriding the corresponding physical parameters.
        None sweeps dimensionless epsilon_r and lambda_tf in nm, each from 1.0 to 10.0
        in steps of 0.1.
    number_of_threads: Worker count. None uses the available hardware threads and zero selects one worker.
    on_progress: Optional callback receiving (task, completed, total).
        A total of zero means the amount of work is unknown.
    on_worker_progress: Optional callback receiving (worker, count, description,
        completed, total, active). Worker IDs start at zero. A zero total means unknown work.
    seed: Seed for sample selection within one build. None draws a random seed.
    stats: An operational_domain_stats object to fill in place, or None to discard the statistics.

Returns:
    An operational domain mapping each evaluated point to its operational status.

Raises:
    ValueError: If the specification, physical parameters, BDL bounds, or sweep dimensions
        are invalid, the grid is too large, or sweep coordinates coincide after rounding.
        QuickSim requires base 2 for simulation and rejects charged defects. ClusterComplete
        requires an unlimited budget.
        FILTER_ONLY requires REJECT_KINKS and at least one LOGIC site.
    IndexError: If a site has an invalid lattice basis index.
    TimeoutError: If the total time budget expires.
    MemoryError: If the samples or flood-fill queue cannot be allocated.)doc");
    m.def(
        "operational_domain_contour_tracing",
        [](const layout& lyt, const std::vector<kitty::dynamic_truth_table>& spec, const std::size_t samples,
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
                              .strategy_to_analyze_operational_status) strategy_to_analyze_operational_status,
           const std::optional<decltype(operational_domain_options{}.sweep_dimensions)>& sweep_dimensions,
           const std::optional<decltype(operational_domain_options{}.number_of_threads)> number_of_threads,
           const decltype(operational_domain_options{}.on_progress)&                     on_progress,
           const decltype(operational_domain_options{}.on_worker_progress)&              on_worker_progress,
           const decltype(operational_domain_options{}.seed) seed, operational_domain_stats* stats)
        {
            operational_domain_options params{
                .operational_params =
                    make_operational_parameters(timeout, base, mu_minus, epsilon_r, lambda_tf, sim_engine,
                                                threshold_bdl_interdistance, minimum_distance, maximum_distance,
                                                input_bdl_config, op_condition, strategy_to_analyze_operational_status),
                .on_progress        = on_progress,
                .on_worker_progress = on_worker_progress,
                .seed               = seed};
            if (sweep_dimensions)
            {
                params.sweep_dimensions = *sweep_dimensions;
            }
            if (number_of_threads)
            {
                params.number_of_threads = *number_of_threads;
            }
            const nb::gil_scoped_release release{};

            return fiction::sidb::simulation::logic::operational_domain_contour_tracing(lyt, spec, samples, params,
                                                                                        stats);
        },
        nb::arg("lyt"), nb::arg("spec"), nb::arg("samples"), nb::kw_only(),
        nb::arg("timeout")    = operational_domain_options{}.operational_params.timeout,
        nb::arg("base")       = operational_domain_options{}.operational_params.sim_params.base,
        nb::arg("mu_minus")   = operational_domain_options{}.operational_params.sim_params.mu_minus,
        nb::arg("epsilon_r")  = operational_domain_options{}.operational_params.sim_params.epsilon_r,
        nb::arg("lambda_tf")  = operational_domain_options{}.operational_params.sim_params.lambda_tf,
        nb::arg("sim_engine") = operational_domain_options{}.operational_params.sim_engine,
        nb::arg("threshold_bdl_interdistance") =
            operational_domain_options{}
                .operational_params.input_bdl_iterator_params.bdl_wire_params.threshold_bdl_interdistance,
        nb::arg("minimum_distance") =
            operational_domain_options{}
                .operational_params.input_bdl_iterator_params.bdl_wire_params.bdl_pairs_params.minimum_distance,
        nb::arg("maximum_distance") =
            operational_domain_options{}
                .operational_params.input_bdl_iterator_params.bdl_wire_params.bdl_pairs_params.maximum_distance,
        nb::arg("input_bdl_config") =
            operational_domain_options{}.operational_params.input_bdl_iterator_params.input_bdl_config,
        nb::arg("op_condition") = operational_domain_options{}.operational_params.op_condition,
        nb::arg("strategy_to_analyze_operational_status") =
            operational_domain_options{}.operational_params.strategy_to_analyze_operational_status,
        nb::arg("sweep_dimensions") = nb::none(), nb::arg("number_of_threads") = nb::none(),
        nb::arg("on_progress").none() = nb::none(), nb::arg("on_worker_progress").none() = nb::none(),
        nb::arg("seed") = nb::none(), nb::arg("stats") = nullptr,
        R"doc(Trace boundaries of operational regions found by random sampling.

This search needs at least two dimensions. It follows contours in two
dimensions and boundary surfaces in higher dimensions. Regions without
a seed can be missed. The search assumes regions have no holes. Inferred
interior points are omitted unless explicitly evaluated.

Args:
    lyt: SiDB gate layout to check.
    spec: One truth table per output, all with the same number of inputs.
    samples: Maximum number of uniform random draws for seed points.
        Duplicate draws are discarded. Sampling stops once the grid is covered.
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
    sweep_dimensions: Ordered ranges overriding the corresponding physical parameters.
        None sweeps dimensionless epsilon_r and lambda_tf in nm, each from 1.0 to 10.0
        in steps of 0.1.
    number_of_threads: Worker count. None uses the available hardware threads and zero selects one worker.
    on_progress: Optional callback receiving (task, completed, total).
        A total of zero means the amount of work is unknown.
    on_worker_progress: Optional callback receiving (worker, count, description,
        completed, total, active). Worker IDs start at zero. A zero total means unknown work.
    seed: Seed for sample selection within one build. None draws a random seed.
    stats: An operational_domain_stats object to fill in place, or None to discard the statistics.

Returns:
    An operational domain mapping each evaluated point to its operational status.

Raises:
    ValueError: If the specification, physical parameters, BDL bounds, or sweep dimensions
        are invalid, the grid is too large, or sweep coordinates coincide after rounding.
        QuickSim requires base 2 for simulation and rejects charged defects. ClusterComplete
        requires an unlimited budget.
        FILTER_ONLY requires REJECT_KINKS and at least one LOGIC site.
    IndexError: If a site has an invalid lattice basis index.
    TimeoutError: If the total time budget expires.)doc");
    m.def(
        "critical_temperature_domain_grid_search",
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
                              .strategy_to_analyze_operational_status) strategy_to_analyze_operational_status,
           const std::optional<decltype(operational_domain_options{}.sweep_dimensions)>& sweep_dimensions,
           const std::optional<decltype(operational_domain_options{}.number_of_threads)> number_of_threads,
           const decltype(operational_domain_options{}.on_progress)&                     on_progress,
           const decltype(operational_domain_options{}.on_worker_progress)&              on_worker_progress,
           operational_domain_stats*                                                     stats)
        {
            operational_domain_options params{
                .operational_params =
                    make_operational_parameters(timeout, base, mu_minus, epsilon_r, lambda_tf, sim_engine,
                                                threshold_bdl_interdistance, minimum_distance, maximum_distance,
                                                input_bdl_config, op_condition, strategy_to_analyze_operational_status),
                .on_progress        = on_progress,
                .on_worker_progress = on_worker_progress};
            if (sweep_dimensions)
            {
                params.sweep_dimensions = *sweep_dimensions;
            }
            if (number_of_threads)
            {
                params.number_of_threads = *number_of_threads;
            }
            const nb::gil_scoped_release release{};
            return fiction::sidb::simulation::logic::critical_temperature_domain_grid_search(lyt, spec, params, stats);
        },
        nb::arg("lyt"), nb::arg("spec"), nb::kw_only(),
        nb::arg("timeout")    = operational_domain_options{}.operational_params.timeout,
        nb::arg("base")       = operational_domain_options{}.operational_params.sim_params.base,
        nb::arg("mu_minus")   = operational_domain_options{}.operational_params.sim_params.mu_minus,
        nb::arg("epsilon_r")  = operational_domain_options{}.operational_params.sim_params.epsilon_r,
        nb::arg("lambda_tf")  = operational_domain_options{}.operational_params.sim_params.lambda_tf,
        nb::arg("sim_engine") = operational_domain_options{}.operational_params.sim_engine,
        nb::arg("threshold_bdl_interdistance") =
            operational_domain_options{}
                .operational_params.input_bdl_iterator_params.bdl_wire_params.threshold_bdl_interdistance,
        nb::arg("minimum_distance") =
            operational_domain_options{}
                .operational_params.input_bdl_iterator_params.bdl_wire_params.bdl_pairs_params.minimum_distance,
        nb::arg("maximum_distance") =
            operational_domain_options{}
                .operational_params.input_bdl_iterator_params.bdl_wire_params.bdl_pairs_params.maximum_distance,
        nb::arg("input_bdl_config") =
            operational_domain_options{}.operational_params.input_bdl_iterator_params.input_bdl_config,
        nb::arg("op_condition") = operational_domain_options{}.operational_params.op_condition,
        nb::arg("strategy_to_analyze_operational_status") =
            operational_domain_options{}.operational_params.strategy_to_analyze_operational_status,
        nb::arg("sweep_dimensions") = nb::none(), nb::arg("number_of_threads") = nb::none(),
        nb::arg("on_progress").none() = nb::none(), nb::arg("on_worker_progress").none() = nb::none(),
        nb::arg("stats") = nullptr,
        R"doc(Compute critical temperatures across the entire parameter grid.

Provide at least one sweep dimension. The temperature search uses a confidence level of 0.99 and stops at 400 K.

Args:
    lyt: SiDB gate layout to check.
    spec: One truth table per output, all with the same number of inputs.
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
    sweep_dimensions: Ordered ranges overriding the corresponding physical parameters.
        None sweeps dimensionless epsilon_r and lambda_tf in nm, each from 1.0 to 10.0
        in steps of 0.1.
    number_of_threads: Worker count. None uses the available hardware threads and zero selects one worker.
    on_progress: Optional callback receiving (task, completed, total).
        A total of zero means the amount of work is unknown.
    on_worker_progress: Optional callback receiving (worker, count, description,
        completed, total, active). Worker IDs start at zero. A zero total means unknown work.
    stats: An operational_domain_stats object to fill in place, or None to discard the statistics.

Returns:
    A domain mapping each evaluated point to (operational status, critical temperature
    in K). Non-operational points have temperature 0.0.

Raises:
    ValueError: If the specification, physical parameters, BDL bounds, or sweep dimensions
        are invalid, the grid is too large, or sweep coordinates coincide after rounding.
        QuickSim requires base 2 for simulation and rejects charged defects. ClusterComplete
        requires an unlimited budget.
        FILTER_ONLY requires REJECT_KINKS and at least one LOGIC site.
    IndexError: If a site has an invalid lattice basis index.
    TimeoutError: If the total time budget expires.)doc");
    m.def(
        "critical_temperature_domain_random_sampling",
        [](const layout& lyt, const std::vector<kitty::dynamic_truth_table>& spec, const std::size_t samples,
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
                              .strategy_to_analyze_operational_status) strategy_to_analyze_operational_status,
           const std::optional<decltype(operational_domain_options{}.sweep_dimensions)>& sweep_dimensions,
           const std::optional<decltype(operational_domain_options{}.number_of_threads)> number_of_threads,
           const decltype(operational_domain_options{}.on_progress)&                     on_progress,
           const decltype(operational_domain_options{}.on_worker_progress)&              on_worker_progress,
           const decltype(operational_domain_options{}.seed) seed, operational_domain_stats* stats)
        {
            operational_domain_options params{
                .operational_params =
                    make_operational_parameters(timeout, base, mu_minus, epsilon_r, lambda_tf, sim_engine,
                                                threshold_bdl_interdistance, minimum_distance, maximum_distance,
                                                input_bdl_config, op_condition, strategy_to_analyze_operational_status),
                .on_progress        = on_progress,
                .on_worker_progress = on_worker_progress,
                .seed               = seed};
            if (sweep_dimensions)
            {
                params.sweep_dimensions = *sweep_dimensions;
            }
            if (number_of_threads)
            {
                params.number_of_threads = *number_of_threads;
            }
            const nb::gil_scoped_release release{};

            return fiction::sidb::simulation::logic::critical_temperature_domain_random_sampling(lyt, spec, samples,
                                                                                                 params, stats);
        },
        nb::arg("lyt"), nb::arg("spec"), nb::arg("samples"), nb::kw_only(),
        nb::arg("timeout")    = operational_domain_options{}.operational_params.timeout,
        nb::arg("base")       = operational_domain_options{}.operational_params.sim_params.base,
        nb::arg("mu_minus")   = operational_domain_options{}.operational_params.sim_params.mu_minus,
        nb::arg("epsilon_r")  = operational_domain_options{}.operational_params.sim_params.epsilon_r,
        nb::arg("lambda_tf")  = operational_domain_options{}.operational_params.sim_params.lambda_tf,
        nb::arg("sim_engine") = operational_domain_options{}.operational_params.sim_engine,
        nb::arg("threshold_bdl_interdistance") =
            operational_domain_options{}
                .operational_params.input_bdl_iterator_params.bdl_wire_params.threshold_bdl_interdistance,
        nb::arg("minimum_distance") =
            operational_domain_options{}
                .operational_params.input_bdl_iterator_params.bdl_wire_params.bdl_pairs_params.minimum_distance,
        nb::arg("maximum_distance") =
            operational_domain_options{}
                .operational_params.input_bdl_iterator_params.bdl_wire_params.bdl_pairs_params.maximum_distance,
        nb::arg("input_bdl_config") =
            operational_domain_options{}.operational_params.input_bdl_iterator_params.input_bdl_config,
        nb::arg("op_condition") = operational_domain_options{}.operational_params.op_condition,
        nb::arg("strategy_to_analyze_operational_status") =
            operational_domain_options{}.operational_params.strategy_to_analyze_operational_status,
        nb::arg("sweep_dimensions") = nb::none(), nb::arg("number_of_threads") = nb::none(),
        nb::arg("on_progress").none() = nb::none(), nb::arg("on_worker_progress").none() = nb::none(),
        nb::arg("seed") = nb::none(), nb::arg("stats") = nullptr,
        R"doc(Compute critical temperatures at randomly sampled grid points.

Provide at least one sweep dimension. The temperature search uses a confidence level of 0.99 and stops at 400 K.

Args:
    lyt: SiDB gate layout to check.
    spec: One truth table per output, all with the same number of inputs.
    samples: Maximum number of uniform random draws. Repeated points are
        evaluated once. Sampling stops when all points have been drawn.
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
    sweep_dimensions: Ordered ranges overriding the corresponding physical parameters.
        None sweeps dimensionless epsilon_r and lambda_tf in nm, each from 1.0 to 10.0
        in steps of 0.1.
    number_of_threads: Worker count. None uses the available hardware threads and zero selects one worker.
    on_progress: Optional callback receiving (task, completed, total).
        A total of zero means the amount of work is unknown.
    on_worker_progress: Optional callback receiving (worker, count, description,
        completed, total, active). Worker IDs start at zero. A zero total means unknown work.
    seed: Seed for sample selection within one build. None draws a random seed.
    stats: An operational_domain_stats object to fill in place, or None to discard the statistics.

Returns:
    A domain mapping each evaluated point to (operational status, critical temperature
    in K). Non-operational points have temperature 0.0.

Raises:
    ValueError: If the specification, physical parameters, BDL bounds, or sweep dimensions
        are invalid, the grid is too large, or sweep coordinates coincide after rounding.
        QuickSim requires base 2 for simulation and rejects charged defects. ClusterComplete
        requires an unlimited budget.
        FILTER_ONLY requires REJECT_KINKS and at least one LOGIC site.
    IndexError: If a site has an invalid lattice basis index.
    TimeoutError: If the total time budget expires.)doc");
    m.def(
        "critical_temperature_domain_adaptive_sampling",
        [](const layout& lyt, const std::vector<kitty::dynamic_truth_table>& spec, const std::size_t samples,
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
                              .strategy_to_analyze_operational_status) strategy_to_analyze_operational_status,
           const std::optional<decltype(operational_domain_options{}.sweep_dimensions)>& sweep_dimensions,
           const std::optional<decltype(operational_domain_options{}.number_of_threads)> number_of_threads,
           const decltype(operational_domain_options{}.on_progress)&                     on_progress,
           const decltype(operational_domain_options{}.on_worker_progress)&              on_worker_progress,
           const decltype(operational_domain_options{}.seed) seed, operational_domain_stats* stats)
        {
            operational_domain_options params{
                .operational_params =
                    make_operational_parameters(timeout, base, mu_minus, epsilon_r, lambda_tf, sim_engine,
                                                threshold_bdl_interdistance, minimum_distance, maximum_distance,
                                                input_bdl_config, op_condition, strategy_to_analyze_operational_status),
                .on_progress        = on_progress,
                .on_worker_progress = on_worker_progress,
                .seed               = seed};
            if (sweep_dimensions)
            {
                params.sweep_dimensions = *sweep_dimensions;
            }
            if (number_of_threads)
            {
                params.number_of_threads = *number_of_threads;
            }
            const nb::gil_scoped_release release{};

            return fiction::sidb::simulation::logic::critical_temperature_domain_adaptive_sampling(lyt, spec, samples,
                                                                                                   params, stats);
        },
        nb::arg("lyt"), nb::arg("spec"), nb::arg("samples"), nb::kw_only(),
        nb::arg("timeout")    = operational_domain_options{}.operational_params.timeout,
        nb::arg("base")       = operational_domain_options{}.operational_params.sim_params.base,
        nb::arg("mu_minus")   = operational_domain_options{}.operational_params.sim_params.mu_minus,
        nb::arg("epsilon_r")  = operational_domain_options{}.operational_params.sim_params.epsilon_r,
        nb::arg("lambda_tf")  = operational_domain_options{}.operational_params.sim_params.lambda_tf,
        nb::arg("sim_engine") = operational_domain_options{}.operational_params.sim_engine,
        nb::arg("threshold_bdl_interdistance") =
            operational_domain_options{}
                .operational_params.input_bdl_iterator_params.bdl_wire_params.threshold_bdl_interdistance,
        nb::arg("minimum_distance") =
            operational_domain_options{}
                .operational_params.input_bdl_iterator_params.bdl_wire_params.bdl_pairs_params.minimum_distance,
        nb::arg("maximum_distance") =
            operational_domain_options{}
                .operational_params.input_bdl_iterator_params.bdl_wire_params.bdl_pairs_params.maximum_distance,
        nb::arg("input_bdl_config") =
            operational_domain_options{}.operational_params.input_bdl_iterator_params.input_bdl_config,
        nb::arg("op_condition") = operational_domain_options{}.operational_params.op_condition,
        nb::arg("strategy_to_analyze_operational_status") =
            operational_domain_options{}.operational_params.strategy_to_analyze_operational_status,
        nb::arg("sweep_dimensions") = nb::none(), nb::arg("number_of_threads") = nb::none(),
        nb::arg("on_progress").none() = nb::none(), nb::arg("on_worker_progress").none() = nb::none(),
        nb::arg("seed") = nb::none(), nb::arg("stats") = nullptr,
        R"doc(Compute critical temperatures at adaptively sampled points.

A budget covering the grid runs grid search directly. Otherwise, start with a
Latin hypercube design. In each round, favor points near operational samples
and keep the proposal farthest from its nearest sampled neighbor. Small
disconnected regions can be missed. Distance comparisons can grow quadratically
with the sample budget.
The temperature search uses a confidence level of 0.99 and stops at 400 K.

Args:
    lyt: SiDB gate layout to check.
    spec: One truth table per output, all with the same number of inputs.
    samples: Maximum number of distinct grid points to evaluate.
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
    sweep_dimensions: Ordered ranges overriding the corresponding physical parameters.
        None sweeps dimensionless epsilon_r and lambda_tf in nm, each from 1.0 to 10.0
        in steps of 0.1.
    number_of_threads: Worker count. None uses the available hardware threads and zero selects one worker.
    on_progress: Optional callback receiving (task, completed, total).
        A total of zero means the amount of work is unknown.
    on_worker_progress: Optional callback receiving (worker, count, description,
        completed, total, active). Worker IDs start at zero. A zero total means unknown work.
    seed: Seed for sample selection within one build. None draws a random seed.
    stats: An operational_domain_stats object to fill in place, or None to discard the statistics.

Returns:
    A domain mapping each evaluated point to (operational status, critical temperature
    in K). Non-operational points have temperature 0.0.

Raises:
    ValueError: If the specification, physical parameters, BDL bounds, or sweep dimensions
        are invalid, the grid is too large, or sweep coordinates coincide after rounding.
        QuickSim requires base 2 for simulation and rejects charged defects. ClusterComplete
        requires an unlimited budget.
        FILTER_ONLY requires REJECT_KINKS and at least one LOGIC site.
    IndexError: If a site has an invalid lattice basis index.
    TimeoutError: If the total time budget expires.)doc");
    m.def(
        "critical_temperature_domain_flood_fill",
        [](const layout& lyt, const std::vector<kitty::dynamic_truth_table>& spec, const std::size_t samples,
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
                              .strategy_to_analyze_operational_status) strategy_to_analyze_operational_status,
           const std::optional<decltype(operational_domain_options{}.sweep_dimensions)>& sweep_dimensions,
           const std::optional<decltype(operational_domain_options{}.number_of_threads)> number_of_threads,
           const decltype(operational_domain_options{}.on_progress)&                     on_progress,
           const decltype(operational_domain_options{}.on_worker_progress)&              on_worker_progress,
           const decltype(operational_domain_options{}.seed) seed, operational_domain_stats* stats)
        {
            operational_domain_options params{
                .operational_params =
                    make_operational_parameters(timeout, base, mu_minus, epsilon_r, lambda_tf, sim_engine,
                                                threshold_bdl_interdistance, minimum_distance, maximum_distance,
                                                input_bdl_config, op_condition, strategy_to_analyze_operational_status),
                .on_progress        = on_progress,
                .on_worker_progress = on_worker_progress,
                .seed               = seed};
            if (sweep_dimensions)
            {
                params.sweep_dimensions = *sweep_dimensions;
            }
            if (number_of_threads)
            {
                params.number_of_threads = *number_of_threads;
            }
            const nb::gil_scoped_release release{};

            return fiction::sidb::simulation::logic::critical_temperature_domain_flood_fill(lyt, spec, samples, params,
                                                                                            stats);
        },
        nb::arg("lyt"), nb::arg("spec"), nb::arg("samples"), nb::kw_only(),
        nb::arg("timeout")    = operational_domain_options{}.operational_params.timeout,
        nb::arg("base")       = operational_domain_options{}.operational_params.sim_params.base,
        nb::arg("mu_minus")   = operational_domain_options{}.operational_params.sim_params.mu_minus,
        nb::arg("epsilon_r")  = operational_domain_options{}.operational_params.sim_params.epsilon_r,
        nb::arg("lambda_tf")  = operational_domain_options{}.operational_params.sim_params.lambda_tf,
        nb::arg("sim_engine") = operational_domain_options{}.operational_params.sim_engine,
        nb::arg("threshold_bdl_interdistance") =
            operational_domain_options{}
                .operational_params.input_bdl_iterator_params.bdl_wire_params.threshold_bdl_interdistance,
        nb::arg("minimum_distance") =
            operational_domain_options{}
                .operational_params.input_bdl_iterator_params.bdl_wire_params.bdl_pairs_params.minimum_distance,
        nb::arg("maximum_distance") =
            operational_domain_options{}
                .operational_params.input_bdl_iterator_params.bdl_wire_params.bdl_pairs_params.maximum_distance,
        nb::arg("input_bdl_config") =
            operational_domain_options{}.operational_params.input_bdl_iterator_params.input_bdl_config,
        nb::arg("op_condition") = operational_domain_options{}.operational_params.op_condition,
        nb::arg("strategy_to_analyze_operational_status") =
            operational_domain_options{}.operational_params.strategy_to_analyze_operational_status,
        nb::arg("sweep_dimensions") = nb::none(), nb::arg("number_of_threads") = nb::none(),
        nb::arg("on_progress").none() = nb::none(), nb::arg("on_worker_progress").none() = nb::none(),
        nb::arg("seed") = nb::none(), nb::arg("stats") = nullptr,
        R"doc(Compute critical temperatures while flooding connected operational regions.

Flood fill needs at least two dimensions and explores all neighbors,
including diagonals, of each operational point. It includes a one-step
border and can miss regions without an operational seed. The temperature
search uses a confidence level of 0.99 and stops at 400 K.

Args:
    lyt: SiDB gate layout to check.
    spec: One truth table per output, all with the same number of inputs.
    samples: Maximum number of uniform random draws for seed points.
        Duplicate draws are discarded. Sampling stops once the grid is covered.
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
    sweep_dimensions: Ordered ranges overriding the corresponding physical parameters.
        None sweeps dimensionless epsilon_r and lambda_tf in nm, each from 1.0 to 10.0
        in steps of 0.1.
    number_of_threads: Worker count. None uses the available hardware threads and zero selects one worker.
    on_progress: Optional callback receiving (task, completed, total).
        A total of zero means the amount of work is unknown.
    on_worker_progress: Optional callback receiving (worker, count, description,
        completed, total, active). Worker IDs start at zero. A zero total means unknown work.
    seed: Seed for sample selection within one build. None draws a random seed.
    stats: An operational_domain_stats object to fill in place, or None to discard the statistics.

Returns:
    A domain mapping each evaluated point to (operational status, critical temperature
    in K). Non-operational points have temperature 0.0.

Raises:
    ValueError: If the specification, physical parameters, BDL bounds, or sweep dimensions
        are invalid, the grid is too large, or sweep coordinates coincide after rounding.
        QuickSim requires base 2 for simulation and rejects charged defects. ClusterComplete
        requires an unlimited budget.
        FILTER_ONLY requires REJECT_KINKS and at least one LOGIC site.
    IndexError: If a site has an invalid lattice basis index.
    TimeoutError: If the total time budget expires.
    MemoryError: If the samples or flood-fill queue cannot be allocated.)doc");
    m.def(
        "critical_temperature_domain_contour_tracing",
        [](const layout& lyt, const std::vector<kitty::dynamic_truth_table>& spec, const std::size_t samples,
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
                              .strategy_to_analyze_operational_status) strategy_to_analyze_operational_status,
           const std::optional<decltype(operational_domain_options{}.sweep_dimensions)>& sweep_dimensions,
           const std::optional<decltype(operational_domain_options{}.number_of_threads)> number_of_threads,
           const decltype(operational_domain_options{}.on_progress)&                     on_progress,
           const decltype(operational_domain_options{}.on_worker_progress)&              on_worker_progress,
           const decltype(operational_domain_options{}.seed) seed, operational_domain_stats* stats)
        {
            operational_domain_options params{
                .operational_params =
                    make_operational_parameters(timeout, base, mu_minus, epsilon_r, lambda_tf, sim_engine,
                                                threshold_bdl_interdistance, minimum_distance, maximum_distance,
                                                input_bdl_config, op_condition, strategy_to_analyze_operational_status),
                .on_progress        = on_progress,
                .on_worker_progress = on_worker_progress,
                .seed               = seed};
            if (sweep_dimensions)
            {
                params.sweep_dimensions = *sweep_dimensions;
            }
            if (number_of_threads)
            {
                params.number_of_threads = *number_of_threads;
            }
            const nb::gil_scoped_release release{};

            return fiction::sidb::simulation::logic::critical_temperature_domain_contour_tracing(lyt, spec, samples,
                                                                                                 params, stats);
        },
        nb::arg("lyt"), nb::arg("spec"), nb::arg("samples"), nb::kw_only(),
        nb::arg("timeout")    = operational_domain_options{}.operational_params.timeout,
        nb::arg("base")       = operational_domain_options{}.operational_params.sim_params.base,
        nb::arg("mu_minus")   = operational_domain_options{}.operational_params.sim_params.mu_minus,
        nb::arg("epsilon_r")  = operational_domain_options{}.operational_params.sim_params.epsilon_r,
        nb::arg("lambda_tf")  = operational_domain_options{}.operational_params.sim_params.lambda_tf,
        nb::arg("sim_engine") = operational_domain_options{}.operational_params.sim_engine,
        nb::arg("threshold_bdl_interdistance") =
            operational_domain_options{}
                .operational_params.input_bdl_iterator_params.bdl_wire_params.threshold_bdl_interdistance,
        nb::arg("minimum_distance") =
            operational_domain_options{}
                .operational_params.input_bdl_iterator_params.bdl_wire_params.bdl_pairs_params.minimum_distance,
        nb::arg("maximum_distance") =
            operational_domain_options{}
                .operational_params.input_bdl_iterator_params.bdl_wire_params.bdl_pairs_params.maximum_distance,
        nb::arg("input_bdl_config") =
            operational_domain_options{}.operational_params.input_bdl_iterator_params.input_bdl_config,
        nb::arg("op_condition") = operational_domain_options{}.operational_params.op_condition,
        nb::arg("strategy_to_analyze_operational_status") =
            operational_domain_options{}.operational_params.strategy_to_analyze_operational_status,
        nb::arg("sweep_dimensions") = nb::none(), nb::arg("number_of_threads") = nb::none(),
        nb::arg("on_progress").none() = nb::none(), nb::arg("on_worker_progress").none() = nb::none(),
        nb::arg("seed") = nb::none(), nb::arg("stats") = nullptr,
        R"doc(Compute critical temperatures while tracing operational boundaries.

At least two dimensions are required. The search follows contours in two
dimensions and boundary surfaces in higher dimensions. It can miss unseeded
regions and assumes regions have no holes. Only evaluated points are returned.
The temperature search uses a confidence level of 0.99 and stops at 400 K.

Args:
    lyt: SiDB gate layout to check.
    spec: One truth table per output, all with the same number of inputs.
    samples: Maximum number of uniform random draws for seed points.
        Duplicate draws are discarded. Sampling stops once the grid is covered.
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
    sweep_dimensions: Ordered ranges overriding the corresponding physical parameters.
        None sweeps dimensionless epsilon_r and lambda_tf in nm, each from 1.0 to 10.0
        in steps of 0.1.
    number_of_threads: Worker count. None uses the available hardware threads and zero selects one worker.
    on_progress: Optional callback receiving (task, completed, total).
        A total of zero means the amount of work is unknown.
    on_worker_progress: Optional callback receiving (worker, count, description,
        completed, total, active). Worker IDs start at zero. A zero total means unknown work.
    seed: Seed for sample selection within one build. None draws a random seed.
    stats: An operational_domain_stats object to fill in place, or None to discard the statistics.

Returns:
    A domain mapping each evaluated point to (operational status, critical temperature
    in K). Non-operational points have temperature 0.0.

Raises:
    ValueError: If the specification, physical parameters, BDL bounds, or sweep dimensions
        are invalid, the grid is too large, or sweep coordinates coincide after rounding.
        QuickSim requires base 2 for simulation and rejects charged defects. ClusterComplete
        requires an unlimited budget.
        FILTER_ONLY requires REJECT_KINKS and at least one LOGIC site.
    IndexError: If a site has an invalid lattice basis index.
    TimeoutError: If the total time budget expires.)doc");
}

}  // namespace detail

/**
 * @brief Binds operational domain helpers.
 * @param m Python module.
 */
void register_operational_domain(nb::module_& m)
{
    // Keep the GIL for domain lookups and Python conversion; native domain scans release it.
    nb::class_<fiction::sidb::simulation::logic::parameter_point>(m, "parameter_point",
                                                                  R"doc(Hashable parameter values in sweep order.

Use dimensionless values for EPSILON_R, nm for LAMBDA_TF, and eV for MU_MINUS.

Equality and hashing group coordinates into cells of width 1e-6.
Coordinates outside the quantization grid compare exactly. All NaNs
are treated as equal.)doc")
        .def(nb::init<>(), R"doc(Create a point with no coordinates.)doc")
        .def(nb::init<const std::vector<double>>(), nb::arg("values"),
             R"doc(Create a point from ordered parameter values.

Args:
    values: One numeric value for each sweep dimension.)doc")
        .def("get_parameters", &fiction::sidb::simulation::logic::parameter_point::get_parameters,
             R"doc(Return a copy of the coordinates as a list in sweep order.)doc")

        // NOLINTBEGIN(misc-redundant-expression)
        .def(nb::self == nb::self, nb::arg("other"),
             R"doc(Compare two parameter points using the same rounding as hashing.

Args:
    other: Point to compare with this one.

Returns:
    True if the points have the same dimensions and all coordinates match.)doc")
        .def(nb::self != nb::self, nb::arg("other"),
             R"doc(Check whether two parameter points differ.

Args:
    other: Point to compare with this one.

Returns:
    True if the dimensions or any coordinate differ after rounding.)doc")
        // NOLINTEND(misc-redundant-expression)

        .def(
            "__hash__", [](const fiction::sidb::simulation::logic::parameter_point& self)
            { return std::hash<fiction::sidb::simulation::logic::parameter_point>{}(self); },
            R"doc(Return a hash of the coordinate identities used in equality comparisons.)doc")
        .def(
            "__str__", [](const fiction::sidb::simulation::logic::parameter_point& self)
            { return fmt::format("{}", self.get_parameters()); },
            R"doc(Return the coordinates as a string in sweep order.)doc")
        .def(
            "__getitem__",
            [](const fiction::sidb::simulation::logic::parameter_point& self, const std::size_t index)
            {
                const auto& parameters = self.get_parameters();
                if (index >= parameters.size())
                {
                    throw nb::index_error("parameter index out of range");
                }
                return parameters[index];
            },
            R"doc(Read one coordinate.

Args:
    arg: Zero-based coordinate index.

Returns:
    The parameter value at that position.

Raises:
    IndexError: If arg is at least the number of coordinates.)doc")

        ;

    nb::enum_<fiction::sidb::simulation::logic::sweep_parameter>(
        m, "sweep_parameter", R"doc(Physical parameters available as sweep dimensions.)doc")
        .value("EPSILON_R", fiction::sidb::simulation::logic::sweep_parameter::EPSILON_R,
               R"doc(Relative permittivity of the dielectric material (dimensionless).)doc")
        .value("LAMBDA_TF", fiction::sidb::simulation::logic::sweep_parameter::LAMBDA_TF,
               R"doc(Thomas-Fermi screening length in nm.)doc")
        .value("MU_MINUS", fiction::sidb::simulation::logic::sweep_parameter::MU_MINUS,
               R"doc(Neutral-to-negative transition energy in eV.)doc")

        ;

    nb::class_<fiction::sidb::simulation::logic::critical_temperature_domain>(
        m, "critical_temperature_domain",
        R"doc(Map parameter points to (operational status, critical temperature in K) tuples.

Use the map to compare how changes in the physical parameters affect
the layout's critical temperature, as described in "The Operational Domain
Explorer" by Walter, Drewniok, and Wille (IEEE-NANO 2025).)doc")
        .def(nb::init<>(), R"doc(Create an empty critical temperature domain without dimensions.)doc")
        .def(nb::init<const std::vector<fiction::sidb::simulation::logic::sweep_parameter>>(), nb::arg("dims"),
             R"doc(Create an empty critical temperature domain with specified axes.

Args:
    dims: Sweep parameters in coordinate order.)doc")
        .def("get_dimension", &fiction::sidb::simulation::logic::critical_temperature_domain::get_dimension,
             nb::arg("index"), R"doc(Look up a sweep dimension by position.

Args:
    index: Zero-based position in sweep order.

Returns:
    The sweep parameter at this position.

Raises:
    IndexError: If index is at least the number of dimensions.)doc")
        .def("get_number_of_dimensions",
             &fiction::sidb::simulation::logic::critical_temperature_domain::get_number_of_dimensions,
             R"doc(Return the number of sweep dimensions.)doc")
        .def("minimum_ct", &fiction::sidb::simulation::logic::critical_temperature_domain::minimum_ct,
             nb::call_guard<nb::gil_scoped_release>(),
             R"doc(Return the lowest temperature in K among operational points, or math.inf if there are none.)doc")
        .def("maximum_ct", &fiction::sidb::simulation::logic::critical_temperature_domain::maximum_ct,
             nb::call_guard<nb::gil_scoped_release>(),
             R"doc(Return the highest temperature in K among operational points, or 0.0 if there are none.)doc")

        // Pythonic interface functions
        .def(
            "__getitem__",
            [](const fiction::sidb::simulation::logic::critical_temperature_domain& self,
               const fiction::sidb::simulation::logic::parameter_point&             key)
            {
                const auto val = self.contains(key);
                if (!val.has_value())
                {
                    throw nb::key_error("Key not found");
                }
                return val.value();
            },
            R"doc(Look up a temperature sample.

Args:
    arg: Parameter point to look up.

Returns:
    A tuple of operational status and critical temperature in K.

Raises:
    KeyError: If the point has no stored sample.)doc")
        .def(
            "__setitem__",
            [](fiction::sidb::simulation::logic::critical_temperature_domain&                  self,
               const fiction::sidb::simulation::logic::parameter_point&                        key,
               const std::tuple<fiction::sidb::simulation::logic::operational_status, double>& value)
            { self.add_value(key, value); },
            R"doc(Insert a temperature sample, preserving any existing value at the same point.

Args:
    arg0: Parameter point to record.
    arg1: Tuple of operational status and critical temperature in K.)doc")
        .def(
            "__contains__",
            [](const fiction::sidb::simulation::logic::critical_temperature_domain& self,
               const fiction::sidb::simulation::logic::parameter_point& key) { return self.contains(key).has_value(); },
            R"doc(Test membership in the domain.

Args:
    arg: Parameter point to look up.

Returns:
    True if a result is stored for this point, otherwise False.)doc")
        .def(
            "__len__", [](const fiction::sidb::simulation::logic::critical_temperature_domain& self)
            { return self.size(); }, R"doc(Return the number of stored parameter points.)doc")
        .def(
            "__iter__",
            [](const fiction::sidb::simulation::logic::critical_temperature_domain& self)
            {
                std::vector<fiction::sidb::simulation::logic::parameter_point> keys{};
                {
                    const nb::gil_scoped_release release{};
                    keys.reserve(self.size());
                    self.for_each([&keys](const auto& key, const auto&) { keys.push_back(key); });
                }

                // Keep the GIL: casting keys and creating the iterator call the Python API.
                const nb::object py_keys = nb::cast(keys);
                return nb::iter(py_keys);
            },
            nb::sig(
                "def __iter__(self) -> collections.abc.Iterator[mnt.pyfiction.sidb.simulation.logic.parameter_point]"),
            R"doc(Return an iterator over a snapshot of the stored parameter points.)doc")
        .def(
            "keys",
            [](const fiction::sidb::simulation::logic::critical_temperature_domain& self)
            {
                std::vector<fiction::sidb::simulation::logic::parameter_point> keys{};
                keys.reserve(self.size());
                self.for_each([&keys](const auto& key, const auto&) { keys.push_back(key); });
                return keys;
            },
            nb::call_guard<nb::gil_scoped_release>(), R"doc(Return a list of the stored parameter points.)doc")
        .def(
            "values",
            [](const fiction::sidb::simulation::logic::critical_temperature_domain& self)
            {
                std::vector<std::tuple<fiction::sidb::simulation::logic::operational_status, double>> values{};
                values.reserve(self.size());
                self.for_each([&values](const auto&, const auto& value) { values.push_back(value); });
                return values;
            },
            nb::call_guard<nb::gil_scoped_release>(),
            R"doc(Return a list of (operational status, critical temperature in K) tuples.)doc")
        .def(
            "items",
            [](const fiction::sidb::simulation::logic::critical_temperature_domain& self)
            {
                std::vector<std::pair<fiction::sidb::simulation::logic::parameter_point,
                                      std::tuple<fiction::sidb::simulation::logic::operational_status, double>>>
                    items{};
                items.reserve(self.size());
                self.for_each([&items](const auto& key, const auto& value) { items.emplace_back(key, value); });
                return items;
            },
            nb::call_guard<nb::gil_scoped_release>(),
            R"doc(Return a list of (point, (operational status, critical temperature in K)) pairs.)doc")

        ;

    using fiction::sidb::simulation::logic::nearest_non_operational_sample;
    nb::class_<nearest_non_operational_sample>(
        m, "nearest_non_operational_sample", R"doc(A sampled non-operational point and its offset from the target.)doc")
        .def_ro("point", &nearest_non_operational_sample::point, R"doc(Sample coordinates in sweep order.)doc")
        .def_ro("displacement", &nearest_non_operational_sample::displacement,
                R"doc(Sample minus target on each axis in sweep order.)doc")
        .def_ro("distance", &nearest_non_operational_sample::distance,
                R"doc(Euclidean distance in the original numeric coordinates.)doc");

    nb::class_<fiction::sidb::simulation::logic::operational_domain>(
        m, "operational_domain", R"doc(Mapping from sampled parameter points to their operational status.

A gate must implement the specified outputs for all input patterns. With
n inputs, a point can require up to ``2**n`` ground-state simulations. The
FILTER_ONLY strategy estimates operation and can give false positives.)doc")
        .def(nb::init<>(), R"doc(Create an empty operational domain without dimensions.)doc")
        .def(nb::init<const std::vector<fiction::sidb::simulation::logic::sweep_parameter>>(), nb::arg("dims"),
             R"doc(Create an empty operational domain with specified axes.

Args:
    dims: Sweep parameters in coordinate order.)doc")
        .def("add_dimension", &fiction::sidb::simulation::logic::operational_domain::add_dimension, nb::arg("dim"),
             R"doc(Append a sweep dimension in coordinate order, starting with x, then y.

Args:
    dim: Sweep parameter for the new axis.)doc")
        .def("get_dimension", &fiction::sidb::simulation::logic::operational_domain::get_dimension, nb::arg("index"),
             R"doc(Look up a sweep dimension by position.

Args:
    index: Zero-based position in sweep order.

Returns:
    The sweep parameter at this position.

Raises:
    IndexError: If index is at least the number of dimensions.)doc")
        .def("get_number_of_dimensions",
             &fiction::sidb::simulation::logic::operational_domain::get_number_of_dimensions,
             R"doc(Return the number of sweep dimensions.)doc")
        .def(
            "sample_status_grid",
            [](const fiction::sidb::simulation::logic::operational_domain& self, const std::vector<double>& x,
               const std::vector<double>& y, const std::vector<double>& fixed_coordinates)
            {
                using fiction::sidb::simulation::logic::operational_status;

                const auto             grid = self.sample_status_grid(x, y, fixed_coordinates);
                std::vector<nb::bytes> rows{};
                rows.reserve(grid.size());
                std::string bytes(x.size(), '\0');
                for (const auto& row : grid)
                {
                    std::ranges::transform(
                        row, bytes.begin(),
                        [](const auto status)
                        {
                            return status ? static_cast<char>(1 + (*status == operational_status::OPERATIONAL)) : '\0';
                        });
                    rows.emplace_back(bytes.data(), bytes.size());
                }
                return rows;
            },
            nb::arg("x"), nb::arg("y"), nb::arg("fixed_coordinates") = std::vector<double>{},
            R"doc(Look up a rectangular slice of the sampled domain.

Args:
    x: Coordinates on the first axis.
    y: Coordinates on the second axis.
    fixed_coordinates: One coordinate per remaining axis in sweep order.

Returns:
    One row of bytes per y coordinate, with columns in x order. Values are
    0 for unsampled, 1 for non-operational and 2 for operational.

Raises:
    ValueError: The axes do not match the domain dimensions.)doc")
        .def("nearest_non_operational", &fiction::sidb::simulation::logic::operational_domain::nearest_non_operational,
             nb::arg("target"), R"doc(Find the sampled failure nearest to a target by Euclidean distance.

Args:
    target: Finite coordinates in sweep order, possibly off the sampled grid.

Returns:
    The nearest non-operational sample or None if none exists. Ties select
    the lexicographically smallest point in sweep order.

Raises:
    ValueError: A target or sample lacks one finite coordinate per dimension.
    OverflowError: The nearest distance exceeds the range of a double.)doc")

        // Pythonic interface functions
        .def(
            "__getitem__",
            [](const fiction::sidb::simulation::logic::operational_domain& self,
               const fiction::sidb::simulation::logic::parameter_point&    key)
            {
                const auto val = self.contains(key);
                if (!val.has_value())
                {
                    throw nb::key_error("Key not found");
                }

                return std::get<0>(val.value());
            },
            R"doc(Look up the operational status of a sample.

Args:
    arg: Parameter point to look up.

Returns:
    The operational status stored for this point.

Raises:
    KeyError: If the point has no stored sample.)doc")
        .def(
            "__setitem__",
            [](fiction::sidb::simulation::logic::operational_domain&       self,
               const fiction::sidb::simulation::logic::parameter_point&    key,
               const fiction::sidb::simulation::logic::operational_status& value) { self.add_value(key, {value}); },
            R"doc(Insert an operational status, preserving any existing value at the same point.

Args:
    arg0: Parameter point to record.
    arg1: Operational status to store.)doc")
        .def(
            "__contains__",
            [](const fiction::sidb::simulation::logic::operational_domain& self,
               const fiction::sidb::simulation::logic::parameter_point& key) { return self.contains(key).has_value(); },
            R"doc(Test membership in the domain.

Args:
    arg: Parameter point to look up.

Returns:
    True if a result is stored for this point, otherwise False.)doc")
        .def(
            "__len__", [](const fiction::sidb::simulation::logic::operational_domain& self) { return self.size(); },
            R"doc(Return the number of stored parameter points.)doc")
        .def(
            "__iter__",
            [](const fiction::sidb::simulation::logic::operational_domain& self)
            {
                std::vector<fiction::sidb::simulation::logic::parameter_point> keys{};
                {
                    const nb::gil_scoped_release release{};
                    keys.reserve(self.size());
                    self.for_each([&keys](const auto& key, const auto&) { keys.push_back(key); });
                }

                // Keep the GIL: casting keys and creating the iterator call the Python API.
                const nb::object py_keys = nb::cast(keys);
                return nb::iter(py_keys);
            },
            nb::sig(
                "def __iter__(self) -> collections.abc.Iterator[mnt.pyfiction.sidb.simulation.logic.parameter_point]"),
            R"doc(Return an iterator over a snapshot of the stored parameter points.)doc")
        .def(
            "keys",
            [](const fiction::sidb::simulation::logic::operational_domain& self)
            {
                std::vector<fiction::sidb::simulation::logic::parameter_point> keys{};
                keys.reserve(self.size());
                self.for_each([&keys](const auto& key, const auto&) { keys.push_back(key); });
                return keys;
            },
            nb::call_guard<nb::gil_scoped_release>(), R"doc(Return a list of the stored parameter points.)doc")
        .def(
            "values",
            [](const fiction::sidb::simulation::logic::operational_domain& self)
            {
                std::vector<fiction::sidb::simulation::logic::operational_status> values{};
                values.reserve(self.size());
                self.for_each([&values](const auto&, const auto& value) { values.push_back(std::get<0>(value)); });
                return values;
            },
            nb::call_guard<nb::gil_scoped_release>(), R"doc(Return a list of the stored operational statuses.)doc")
        .def(
            "items",
            [](const fiction::sidb::simulation::logic::operational_domain& self)
            {
                std::vector<std::pair<fiction::sidb::simulation::logic::parameter_point,
                                      fiction::sidb::simulation::logic::operational_status>>
                    items{};
                items.reserve(self.size());
                self.for_each([&items](const auto& key, const auto& value)
                              { items.emplace_back(key, std::get<0>(value)); });
                return items;
            },
            nb::call_guard<nb::gil_scoped_release>(),
            R"doc(Return a list of (parameter point, operational status) pairs.)doc")
        .def(
            "to_numpy",
            [](const fiction::sidb::simulation::logic::operational_domain& self)
            {
                try
                {
                    static_cast<void>(nb::module_::import_("numpy"));
                }
                catch (const nb::python_error& error)
                {
                    if (error.matches(PyExc_ModuleNotFoundError) && error.value().attr("name").equal(nb::str("numpy")))
                    {
                        throw nb::import_error("operational_domain.to_numpy() requires NumPy; install it with "
                                               "uv add 'mnt-pyfiction[plot]'");
                    }
                    throw;
                }

                using fiction::sidb::simulation::logic::operational_status;

                const auto capacity   = self.size();
                const auto dimensions = self.get_number_of_dimensions();

                auto buffers = std::make_unique<detail::numpy_buffers>();
                buffers->coordinates.reserve(capacity * dimensions);
                buffers->operational.reserve(capacity);

                self.for_each(
                    [&buffers, dimensions](const auto& key, const auto& value)
                    {
                        const auto& parameters = key.get_parameters();
                        if (parameters.size() != dimensions)
                        {
                            throw nb::value_error("point dimensions must match the operational domain");
                        }
                        buffers->coordinates.insert(buffers->coordinates.end(), parameters.begin(), parameters.end());
                        buffers->operational.push_back(std::get<0>(value) == operational_status::OPERATIONAL);
                    });

                /** @brief Buffer address retained by both returned arrays. */
                auto* const       data = buffers.get();
                const nb::capsule owner{data, [](void* p) noexcept
                                        {
                                            // the capsule is the owner and runs this when the last array dies
                                            // NOLINTNEXTLINE(cppcoreguidelines-owning-memory)
                                            delete static_cast<detail::numpy_buffers*>(p);
                                        }};

                std::ignore = buffers.release();

                const auto points = data->operational.size();
                return std::make_tuple(
                    nb::ndarray<nb::numpy, double, nb::ndim<2>>{data->coordinates.data(), {points, dimensions}, owner},
                    nb::ndarray<nb::numpy, bool, nb::ndim<1>>{data->operational.data(), {points}, owner});
            },
            R"doc(Return a NumPy snapshot of the sampled domain.

Returns:
    A float64 array of shape (points, dimensions) in sweep order and a
    boolean array of length points that is True for operational samples.
    Row order is unspecified.

Raises:
    ImportError: NumPy cannot be imported. Install mnt-pyfiction[plot].
    ValueError: A point does not match the domain dimension count.)doc")

        ;

    nb::class_<fiction::sidb::simulation::logic::operational_domain_value_range>(
        m, "operational_domain_value_range", R"doc(Bounds and spacing for one sweep dimension.

The bounds and step are dimensionless for EPSILON_R, in nm for LAMBDA_TF,
and in eV for MU_MINUS. Domain searches raise ValueError if two generated
coordinates occupy the same parameter_point cell of width 1e-6.)doc")
        .def(nb::init<fiction::sidb::simulation::logic::sweep_parameter>(), nb::arg("dimension"),
             R"doc(Create a range from 1.0 to 10.0 in steps of 0.1.

Args:
    dimension: Physical parameter to vary.)doc")
        .def(nb::init<fiction::sidb::simulation::logic::sweep_parameter, double, double, double>(),
             nb::arg("dimension"), nb::arg("min"), nb::arg("max"), nb::arg("step"),
             R"doc(Configure an evenly spaced sweep range.

The sweep checks the bounds and step when it builds the grid.

Args:
    dimension: Physical parameter to vary.
    min: Finite lower bound.
    max: Finite upper bound at least as large as min.
    step: Positive, finite spacing between consecutive samples.)doc")
        .def_rw("dimension", &fiction::sidb::simulation::logic::operational_domain_value_range::dimension,
                R"doc(Physical parameter varied along this axis.)doc")
        .def_rw("min", &fiction::sidb::simulation::logic::operational_domain_value_range::min,
                R"doc(First value in the sweep, 1.0 by default.)doc")
        .def_rw("max", &fiction::sidb::simulation::logic::operational_domain_value_range::max,
                R"doc(Upper bound for the sweep, 10.0 by default. The last sample may fall below it.)doc")
        .def_rw("step", &fiction::sidb::simulation::logic::operational_domain_value_range::step,
                R"doc(Spacing between consecutive samples, 0.1 by default.)doc")

        ;

    nb::class_<fiction::sidb::simulation::logic::operational_domain_stats>(
        m, "operational_domain_stats", R"doc(Runtime, simulation counts, and grid coverage from a domain search.)doc")
        .def(nb::init<>(), R"doc(Initialize the runtime and all counters to zero.)doc")
        .def_ro("time_total", &fiction::sidb::simulation::logic::operational_domain_stats::time_total,
                R"doc(Total search time as a datetime.timedelta. Use total_seconds() for seconds.)doc")
        .def_ro("num_simulator_invocations",
                &fiction::sidb::simulation::logic::operational_domain_stats::num_simulator_invocations,
                R"doc(Number of calls to the physical simulator for operational checks.)doc")
        .def_ro("num_evaluated_parameter_combinations",
                &fiction::sidb::simulation::logic::operational_domain_stats::num_evaluated_parameter_combinations,
                R"doc(Number of parameter combinations evaluated.)doc")
        .def_ro("num_operational_parameter_combinations",
                &fiction::sidb::simulation::logic::operational_domain_stats::num_operational_parameter_combinations,
                R"doc(Number of evaluated points at which the gate is operational.)doc")
        .def_ro("num_non_operational_parameter_combinations",
                &fiction::sidb::simulation::logic::operational_domain_stats::num_non_operational_parameter_combinations,
                R"doc(Number of evaluated points at which the gate is non-operational.)doc")
        .def_ro("num_total_parameter_points",
                &fiction::sidb::simulation::logic::operational_domain_stats::num_total_parameter_points,
                R"doc(Number of points in the full grid, including unevaluated points.)doc")

        ;

    // NOTE be careful with the order of the following calls! Python will resolve the first matching overload!

    detail::register_operational_domain_functions(m);
}

}  // namespace pyfiction
