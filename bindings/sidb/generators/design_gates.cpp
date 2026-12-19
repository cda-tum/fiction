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
 * @brief Python bindings for `fiction/technology/sidb/generators/design_gates.hpp`.
 * @author Marcel Walter (marcelwa)
 * @author Simon Hofmann (simon1hofmann)
 */

#include "pyfiction/operational_parameters.hpp"

#include <fiction/technology/sidb/generators/design_gates.hpp>
#include <fiction/technology/sidb/layout.hpp>

#include <kitty/dynamic_truth_table.hpp>

#include <sstream>
#include <vector>

#include <nanobind/nanobind.h>
#include <nanobind/stl/function.h>     // NOLINT(misc-include-cleaner)
#include <nanobind/stl/optional.h>     // NOLINT(misc-include-cleaner): enables keyword options
#include <nanobind/stl/pair.h>         // NOLINT(misc-include-cleaner)
#include <nanobind/stl/string.h>       // NOLINT(misc-include-cleaner): Converts the statistics representation.
#include <nanobind/stl/string_view.h>  // NOLINT(misc-include-cleaner)
#include <nanobind/stl/vector.h>       // NOLINT(misc-include-cleaner)

/**
 * @brief Namespace alias for nanobind.
 */
namespace nb = nanobind;

namespace pyfiction
{

/** @brief Native options constructed for each Python call. */
using design_gates_options = fiction::sidb::generators::design_gates_params;

/**
 * @brief Registers SiDB gate design, and statistics.
 *
 * @param m Python module.
 */
void register_design_gates(nb::module_& m)
{
    // Keep the GIL for statistics formatting; native gate design releases it.
    using fiction::sidb::layout;

    using fiction::sidb::generators::design_gates_stats;

    nb::class_<design_gates_stats>(m, "design_sidb_gates_stats",
                                   R"doc(Search statistics collected by ``design_sidb_gates``.

The report shows total search time in seconds, including any pruning.
Random search leaves this time at zero.)doc")
        .def(nb::init<>(), R"doc(Create an empty gate design report.)doc")
        .def(
            "__repr__",
            [](const design_gates_stats& stats)
            {
                std::stringstream stream{};
                stats.report(stream);
                return stream.str();
            },
            R"doc(Return the total search time in seconds as a text report.)doc");

    /**
     * Design approach selector type.
     */
    nb::enum_<design_gates_options::design_gates_mode>(
        m, "design_sidb_gates_mode", R"doc(Strategy for finding SiDB placements on the gate canvas.)doc")
        .value("QUICKCELL", design_gates_options::design_gates_mode::QUICKCELL,
               R"doc(Prune candidates with QuickCell and simulate the survivors.)doc")
        .value("AUTOMATIC_EXHAUSTIVE_GATE_DESIGNER",
               design_gates_options::design_gates_mode::AUTOMATIC_EXHAUSTIVE_GATE_DESIGNER,
               R"doc(Enumerate placements and check each with the selected operational strategy.)doc")
        .value("RANDOM", design_gates_options::design_gates_mode::RANDOM,
               R"doc(Sample placements until a gate is found or the attempt limit is reached.)doc")
        .value("PRUNING_ONLY", design_gates_options::design_gates_mode::PRUNING_ONLY,
               R"doc(Return candidates that survive pruning without simulating them.)doc");

    /**
     * Termination condition selector type.
     */
    nb::enum_<design_gates_options::termination_condition>(m, "termination_condition",
                                                           R"doc(When to stop enumerating gate placements.)doc")
        .value("AFTER_FIRST_SOLUTION", design_gates_options::termination_condition::AFTER_FIRST_SOLUTION,
               R"doc(Stop searching once a solution is found.)doc")
        .value("ALL_COMBINATIONS_ENUMERATED", design_gates_options::termination_condition::ALL_COMBINATIONS_ENUMERATED,
               R"doc(Search every combination of SiDB placements on the canvas.)doc");
    m.def(
        "design_sidb_gates",
        // NOLINTNEXTLINE(performance-unnecessary-value-param): Copy Python inputs before releasing the GIL.
        [](const layout skeleton, const std::vector<kitty::dynamic_truth_table> spec,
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
                              .strategy_to_analyze_operational_status)           strategy_to_analyze_operational_status,
           const decltype(design_gates_options{}.design_mode)                    design_mode,
           const decltype(design_gates_options{}.canvas)                         canvas,
           const decltype(design_gates_options{}.number_of_canvas_sidbs)         number_of_canvas_sidbs,
           const decltype(design_gates_options{}.maximal_random_design_attempts) maximal_random_design_attempts,
           const decltype(design_gates_options{}.termination_cond)               termination_cond,
           const decltype(design_gates_options{}.on_progress)& on_progress, design_gates_stats* stats)
        {
            const design_gates_options params{
                .operational_params =
                    make_operational_parameters(timeout, base, mu_minus, epsilon_r, lambda_tf, sim_engine,
                                                threshold_bdl_interdistance, minimum_distance, maximum_distance,
                                                input_bdl_config, op_condition, strategy_to_analyze_operational_status),
                .design_mode                    = design_mode,
                .canvas                         = canvas,
                .number_of_canvas_sidbs         = number_of_canvas_sidbs,
                .maximal_random_design_attempts = maximal_random_design_attempts,
                .termination_cond               = termination_cond,
                .on_progress                    = on_progress};

            // Copy Python-owned inputs before releasing the GIL; publish statistics after reacquiring it.
            design_gates_stats  local_stats{};
            std::vector<layout> result{};
            {
                const nb::gil_scoped_release release{};
                result = fiction::sidb::generators::design_gates(skeleton, spec, params, &local_stats);
            }
            if (stats != nullptr)
            {
                *stats = local_stats;
            }
            return result;
        },
        nb::arg("skeleton"), nb::arg("spec"), nb::kw_only(),
        nb::arg("timeout")    = design_gates_options{}.operational_params.timeout,
        nb::arg("base")       = design_gates_options{}.operational_params.sim_params.base,
        nb::arg("mu_minus")   = design_gates_options{}.operational_params.sim_params.mu_minus,
        nb::arg("epsilon_r")  = design_gates_options{}.operational_params.sim_params.epsilon_r,
        nb::arg("lambda_tf")  = design_gates_options{}.operational_params.sim_params.lambda_tf,
        nb::arg("sim_engine") = design_gates_options{}.operational_params.sim_engine,
        nb::arg("threshold_bdl_interdistance") =
            design_gates_options{}
                .operational_params.input_bdl_iterator_params.bdl_wire_params.threshold_bdl_interdistance,
        nb::arg("minimum_distance") =
            design_gates_options{}
                .operational_params.input_bdl_iterator_params.bdl_wire_params.bdl_pairs_params.minimum_distance,
        nb::arg("maximum_distance") =
            design_gates_options{}
                .operational_params.input_bdl_iterator_params.bdl_wire_params.bdl_pairs_params.maximum_distance,
        nb::arg("input_bdl_config") =
            design_gates_options{}.operational_params.input_bdl_iterator_params.input_bdl_config,
        nb::arg("op_condition") = design_gates_options{}.operational_params.op_condition,
        nb::arg("strategy_to_analyze_operational_status") =
            design_gates_options{}.operational_params.strategy_to_analyze_operational_status,
        nb::arg("design_mode") = design_gates_options{}.design_mode, nb::arg("canvas") = design_gates_options{}.canvas,
        nb::arg("number_of_canvas_sidbs")         = design_gates_options{}.number_of_canvas_sidbs,
        nb::arg("maximal_random_design_attempts") = design_gates_options{}.maximal_random_design_attempts,
        nb::arg("termination_cond")               = design_gates_options{}.termination_cond,
        nb::arg("on_progress").none() = nb::none(), nb::arg("stats") = nullptr,
        R"doc(Add logic SiDBs to a gate skeleton to implement the requested truth tables.

The search places logic dots on empty, defect-free sites of a copy of the
skeleton. Random search also skips sites affected by neutral defects.
It samples placements directly. Other modes enumerate the combinations
before checking them, which can require substantial memory.

Deadline checks are cooperative. Setup and cleanup can exceed the budget.
Worker exceptions propagate after all workers finish.

Args:
    skeleton: SiDB layout containing the input and output wires.
    spec: Nonempty sequence of truth tables, one per output wire. Each
        table must have one variable per input wire.
    timeout: Budget for setup and search in milliseconds. Zero expires
        immediately. The default ``2**64 - 1`` means unlimited.
    base: Use 2 for negative and neutral states or 3 to include positive states.
    mu_minus: Finite neutral-to-negative transition energy in eV.
    epsilon_r: Positive, finite relative permittivity (dimensionless).
    lambda_tf: Positive Thomas-Fermi screening length in nm. Use ``math.inf``
        to disable screening.
    sim_engine: Operational simulation engine, defaulting to QuickExact.
        QuickSim requires base 2 and does not support charged defects.
        ClusterComplete requires an unlimited deadline.
    threshold_bdl_interdistance: Adjacent binary-dot logic (BDL) pairs must be
        closer than this distance in nm to form a wire.
    minimum_distance: Inclusive lower bound on SiDB separation in a BDL pair, in nm.
    maximum_distance: Inclusive upper bound in nm, at least ``minimum_distance``.
    input_bdl_config: Encode inputs by perturber distance (default) or presence.
    op_condition: Whether to tolerate (default) or reject kinks on I/O wires.
    strategy_to_analyze_operational_status: Use simulation alone (default),
        filtering alone, or filtering followed by simulation. Filtering
        alone can accept false positives and requires kink rejection
        and logic dots. Otherwise the check falls back to simulation.
    design_mode: Gate search algorithm. Defaults to exhaustive simulation.
    canvas: Opposite corners of the inclusive gate design area. Defaults
        to ``site_at_row(24, 17)`` and ``site_at_row(34, 28)``.
    number_of_canvas_sidbs: Number of SiDBs to place in the canvas.
    maximal_random_design_attempts: Limit on random candidates across all
        search threads.
    termination_cond: Stop at the first solution (default) or enumerate all
        placements in exhaustive and QuickCell searches. Random search stops
        on success and pruning alone returns all survivors.
    on_progress: Optional callable receiving ``(task, completed, total)``
        during gate design. A total of zero means the work count is unknown.
    stats: Optional ``design_sidb_gates_stats`` object to update on completion.

Returns:
    A list of gate layouts. The list is empty if the search finds none
    or ``number_of_canvas_sidbs`` is zero. In ``PRUNING_ONLY`` mode,
    candidates pass the filters without a final simulation.

Raises:
    ValueError: If ``spec`` is empty, the input count disagrees with the
        skeleton, the physical or BDL parameters are invalid, or the
        engine does not support the base, defects, or deadline.
    TimeoutError: If the budget expires. Partial results are discarded.)doc");
}

}  // namespace pyfiction
