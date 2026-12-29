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
#include <fiction/technology/sidb/generators/gate_ordering.hpp>
#include <fiction/technology/sidb/layout.hpp>

#include <kitty/dynamic_truth_table.hpp>

#include <sstream>
#include <vector>

#include <nanobind/nanobind.h>
#include <nanobind/stl/chrono.h>       // NOLINT(misc-include-cleaner): converts statistics durations.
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
    using fiction::sidb::generators::gate_ordering_criterion;
    using fiction::sidb::generators::gate_ordering_metric;

    nb::enum_<gate_ordering_metric>(m, "gate_ordering_metric", "Score used to rank operational gates.")
        .value("MINIMUM_GROUND_STATE_ISOLATION", gate_ordering_metric::MINIMUM_GROUND_STATE_ISOLATION)
        .value("AVERAGE_GROUND_STATE_ISOLATION", gate_ordering_metric::AVERAGE_GROUND_STATE_ISOLATION)
        .value("CUSTOM", gate_ordering_metric::CUSTOM);
    nb::class_<gate_ordering_criterion>(m, "gate_ordering_criterion", "One criterion of a gate ordering recipe.")
        .def(nb::init<gate_ordering_metric, double, decltype(gate_ordering_criterion::custom_score)>(),
             nb::arg("metric")              = gate_ordering_criterion{}.metric,
             nb::arg("sensitivity")         = gate_ordering_criterion{}.sensitivity,
             nb::arg("custom_score").none() = nb::none(),
             R"doc(Rank gates by descending score.

Args:
    metric: Built-in measure or CUSTOM for a user-defined score.
    sensitivity: Finite, nonnegative score resolution. Zero compares exact
        scores. The last criterion always compares exact scores.
    custom_score: Required for CUSTOM. The callback receives independent
        copies of the layout and its simulation results in input order.
        It may retain or modify these copies. Callback exceptions propagate
        to the caller. A NaN score raises ValueError during ranking.)doc")
        .def_ro("metric", &gate_ordering_criterion::metric, "Metric used to score each gate.")
        .def_ro("sensitivity", &gate_ordering_criterion::sensitivity,
                "Score resolution, or zero for exact comparisons.");

    nb::class_<design_gates_stats>(m, "design_sidb_gates_stats",
                                   R"doc(Search statistics collected by ``design_sidb_gates``.

The report shows total search time in seconds, including any pruning.
Random search leaves this time at zero.)doc")
        .def(nb::init<>(), R"doc(Create an empty gate design report.)doc")
        .def_ro("time_total", &design_gates_stats::time_total, "Total search time including pruning.")
        .def_ro("pruning_total", &design_gates_stats::pruning_total, "Time spent on enumeration and pruning.")
        .def_ro("sim_engine", &design_gates_stats::sim_engine, "Simulation engine used for the search.")
        .def_ro("number_of_layouts", &design_gates_stats::number_of_layouts, "Number of canvas layouts.")
        .def_ro("number_of_layouts_after_first_pruning", &design_gates_stats::number_of_layouts_after_first_pruning,
                "Layouts that pass the first filter.")
        .def_ro("number_of_layouts_after_second_pruning", &design_gates_stats::number_of_layouts_after_second_pruning,
                "Layouts that pass the second filter.")
        .def_ro("number_of_layouts_after_third_pruning", &design_gates_stats::number_of_layouts_after_third_pruning,
                "Layouts that pass the third filter.")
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
    nb::enum_<design_gates_options::design_gates_mode> modes(
        m, "design_sidb_gates_mode", R"doc(Strategy for finding SiDB placements on the gate canvas.)doc");
    modes
        .value("QUICKCELL", design_gates_options::design_gates_mode::QUICKCELL,
               R"doc(Prune candidates with QuickCell and simulate the survivors.)doc")
        .value("AUTOMATIC_EXHAUSTIVE_GATE_DESIGNER",
               design_gates_options::design_gates_mode::AUTOMATIC_EXHAUSTIVE_GATE_DESIGNER,
               R"doc(Enumerate placements and check each with the selected operational strategy.)doc")
        .value("RANDOM", design_gates_options::design_gates_mode::RANDOM,
               R"doc(Sample placements until the solution or attempt limit is reached.)doc")
        .value("PRUNING_ONLY", design_gates_options::design_gates_mode::PRUNING_ONLY,
               R"doc(Return candidates that survive pruning without simulating them.)doc");
    // Nanobind's value() creates a distinct Enum instance for a duplicate value. Keep the existing member's identity.
    const nb::object exhaustive              = modes.attr("AUTOMATIC_EXHAUSTIVE_GATE_DESIGNER");
    modes.attr("EXHAUSTIVE")                 = exhaustive;
    modes.attr("_member_map_")["EXHAUSTIVE"] = exhaustive;

    /**
     * Termination condition selector type.
     */
    nb::enum_<design_gates_options::termination_condition>(m, "termination_condition",
                                                           R"doc(When to stop enumerating gate placements.)doc")
        .value("AFTER_FIRST_SOLUTION", design_gates_options::termination_condition::AFTER_FIRST_SOLUTION,
               R"doc(Stop searching once a solution is found.)doc")
        .value("OBTAINED_N_SOLUTIONS", design_gates_options::termination_condition::OBTAINED_N_SOLUTIONS,
               "Stop once the requested number of solutions is found.")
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
           const decltype(operational_options{}.op_condition_positive_charges)   op_condition_positive_charges,
           const decltype(operational_options{}
                              .strategy_to_analyze_operational_status)           strategy_to_analyze_operational_status,
           const decltype(design_gates_options{}.design_mode)                    design_mode,
           const decltype(design_gates_options{}.canvas)                         canvas,
           const decltype(design_gates_options{}.number_of_canvas_sidbs)         number_of_canvas_sidbs,
           const decltype(design_gates_options{}.maximal_random_design_attempts) maximal_random_design_attempts,
           const decltype(design_gates_options{}.termination_cond)               termination_cond,
           const decltype(design_gates_options{}.maximum_number_of_solutions)    maximum_number_of_solutions,
           const decltype(design_gates_options{}.available_threads)              available_threads,
           const decltype(design_gates_options{}.post_design_process)&           post_design_process,
           const decltype(design_gates_options{}.on_progress)& on_progress, design_gates_stats* stats)
        {
            const design_gates_options params{
                .operational_params = make_operational_parameters(
                    timeout, base, mu_minus, epsilon_r, lambda_tf, sim_engine, threshold_bdl_interdistance,
                    minimum_distance, maximum_distance, input_bdl_config, op_condition,
                    strategy_to_analyze_operational_status, op_condition_positive_charges),
                .design_mode                    = design_mode,
                .canvas                         = canvas,
                .number_of_canvas_sidbs         = number_of_canvas_sidbs,
                .maximal_random_design_attempts = maximal_random_design_attempts,
                .termination_cond               = termination_cond,
                .on_progress                    = on_progress,
                .maximum_number_of_solutions    = maximum_number_of_solutions,
                .available_threads              = available_threads,
                .post_design_process            = post_design_process};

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
        nb::arg("op_condition_positive_charges") =
            design_gates_options{}.operational_params.op_condition_positive_charges,
        nb::arg("strategy_to_analyze_operational_status") =
            design_gates_options{}.operational_params.strategy_to_analyze_operational_status,
        nb::arg("design_mode") = design_gates_options{}.design_mode, nb::arg("canvas") = design_gates_options{}.canvas,
        nb::arg("number_of_canvas_sidbs")         = design_gates_options{}.number_of_canvas_sidbs,
        nb::arg("maximal_random_design_attempts") = design_gates_options{}.maximal_random_design_attempts,
        nb::arg("termination_cond")               = design_gates_options{}.termination_cond,
        nb::arg("maximum_number_of_solutions")    = design_gates_options{}.maximum_number_of_solutions,
        nb::arg("available_threads")              = design_gates_options{}.available_threads,
        nb::arg("post_design_process")            = design_gates_options{}.post_design_process,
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
    op_condition_positive_charges: Select whether to reject possible positive charges.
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
    termination_cond: Search termination condition. Random search always uses maximum_number_of_solutions.
    maximum_number_of_solutions: Maximum number of distinct solutions for random search or OBTAINED_N_SOLUTIONS.
        Zero returns an empty list in these modes.
    available_threads: Maximum number of search workers. Zero selects hardware concurrency.
    post_design_process: Scoring criteria in order of precedence. Ranking needs physical simulation.
        Ground-state isolation requires an exact engine. The default search returns at most one gate.
        Use ALL_COMBINATIONS_ENUMERATED to rank every exhaustive or QuickCell solution. An empty sequence skips ranking.
    on_progress: Optional callable receiving ``(task, completed, total)``
        during gate design. A total of zero means the work count is unknown.
    stats: Optional ``design_sidb_gates_stats`` object to update on completion.

Returns:
    A list of gate layouts. With zero canvas SiDBs, the search checks
    the unmodified skeleton. In ``PRUNING_ONLY`` mode,
    candidates pass the filters without a final simulation.

Raises:
    ValueError: If ``spec`` is empty, the truth tables disagree on the input count,
        the input count differs from the skeleton, the physical or BDL parameters
        are invalid, or the engine does not support the base, defects, or deadline.
        Invalid ordering criteria, incompatible search modes or engines, and
        NaN scores also raise this error.
    TimeoutError: If the budget expires. Partial results are discarded.)doc");
}

}  // namespace pyfiction
