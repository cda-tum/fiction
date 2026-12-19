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
 * @brief Python bindings for `fiction/technology/sidb/simulation/analysis/time_to_solution.hpp`.
 * @author Marcel Walter (marcelwa)
 */

#include "pyfiction/simulation_parameters.hpp"

#include <fiction/technology/sidb/layout.hpp>
#include <fiction/technology/sidb/simulation/analysis/time_to_solution.hpp>
#include <fiction/technology/sidb/simulation/engines/quicksim.hpp>
#include <fiction/technology/sidb/simulation/result.hpp>

#include <optional>
#include <sstream>
#include <vector>

#include <nanobind/nanobind.h>
#include <nanobind/stl/array.h>          // NOLINT(misc-include-cleaner)
#include <nanobind/stl/function.h>       // NOLINT(misc-include-cleaner)
#include <nanobind/stl/optional.h>       // NOLINT(misc-include-cleaner)
#include <nanobind/stl/pair.h>           // NOLINT(misc-include-cleaner)
#include <nanobind/stl/set.h>            // NOLINT(misc-include-cleaner)
#include <nanobind/stl/string.h>         // NOLINT(misc-include-cleaner)
#include <nanobind/stl/string_view.h>    // NOLINT(misc-include-cleaner)
#include <nanobind/stl/unordered_map.h>  // NOLINT(misc-include-cleaner)
#include <nanobind/stl/unordered_set.h>  // NOLINT(misc-include-cleaner)
#include <nanobind/stl/vector.h>         // NOLINT(misc-include-cleaner)

/**
 * @brief Namespace alias for nanobind.
 */
namespace nb = nanobind;

namespace pyfiction
{

/** @brief Native options constructed for each Python call. */
using time_to_solution_options = fiction::sidb::simulation::analysis::time_to_solution_params;

/** @brief Native options constructed for each Python call. */
using quicksim_options = fiction::sidb::simulation::engines::quicksim_params;

/**
 * @brief Binds time to solution helpers.
 * @param m Python module.
 */
void register_time_to_solution(nb::module_& m)
{
    // Keep the GIL for statistics properties and formatting; native time-to-solution analyses release it.
    /**
     * Statistics.
     */
    nb::class_<fiction::sidb::simulation::analysis::time_to_solution_stats>(
        m, "time_to_solution_stats",
        R"doc(Accuracy and runtime of a heuristic simulation compared with an exact reference.)doc")
        .def(nb::init<>(), R"doc(Create an empty set of timing statistics.)doc")
        .def(
            "__repr__",
            [](const fiction::sidb::simulation::analysis::time_to_solution_stats& stats)
            {
                std::stringstream stream{};
                stats.report(stream);
                return stream.str();
            },
            R"doc(Return a report of accuracy and simulation times.)doc")
        .def_ro("time_to_solution", &fiction::sidb::simulation::analysis::time_to_solution_stats::time_to_solution,
                R"doc(Estimated seconds to reach the requested confidence, or math.inf if no attempt succeeded.)doc")
        .def_ro("acc", &fiction::sidb::simulation::analysis::time_to_solution_stats::acc,
                R"doc(Percentage of attempts that found the complete set of reference ground states.)doc")
        .def_ro("mean_single_runtime",
                &fiction::sidb::simulation::analysis::time_to_solution_stats::mean_single_runtime,
                R"doc(Mean heuristic runtime in seconds, including unsuccessful attempts.)doc")
        .def_ro("single_runtime_exact",
                &fiction::sidb::simulation::analysis::time_to_solution_stats::single_runtime_exact,
                R"doc(Runtime of the exact reference simulation in seconds.)doc")
        .def_ro("algorithm", &fiction::sidb::simulation::analysis::time_to_solution_stats::algorithm,
                R"doc(Name of the reference algorithm set by ``time_to_solution``, initially empty.)doc")

        ;

    // NOTE be careful with the order of the following calls! Python will resolve the first matching overload!

    m.def(
        "time_to_solution",
        [](const fiction::sidb::layout& lyt, const decltype(quicksim_options{}.sim_params.base) base,
           const decltype(quicksim_options{}.sim_params.mu_minus)           mu_minus,
           const decltype(quicksim_options{}.sim_params.epsilon_r)          epsilon_r,
           const decltype(quicksim_options{}.sim_params.lambda_tf)          lambda_tf,
           const decltype(quicksim_options{}.iteration_steps)               iteration_steps,
           const decltype(quicksim_options{}.alpha)                         alpha,
           const std::optional<decltype(quicksim_options{}.number_threads)> number_threads,
           const decltype(quicksim_options{}.timeout)                       quicksim_timeout,
           const decltype(quicksim_options{}.on_progress)&                  quicksim_on_progress,
           const decltype(quicksim_options{}.on_worker_progress)&           on_worker_progress,
           const decltype(time_to_solution_options{}.timeout)               timeout,
           const decltype(time_to_solution_options{}.engine)                engine,
           const decltype(time_to_solution_options{}.repetitions)           repetitions,
           const decltype(time_to_solution_options{}.confidence_level)      confidence_level,
           const decltype(time_to_solution_options{}.on_progress)&          on_progress,
           fiction::sidb::simulation::analysis::time_to_solution_stats*     ps)
        {
            validate_confidence_level(confidence_level);
            // MSVC 19.44 crashes when the fallback constructs QuickSim options inside the initializer.
            const quicksim_options defaults{};
            const quicksim_options qs_params{
                .sim_params         = make_simulation_parameters(base, mu_minus, epsilon_r, lambda_tf),
                .iteration_steps    = iteration_steps,
                .alpha              = alpha,
                .number_threads     = number_threads ? *number_threads : defaults.number_threads,
                .timeout            = quicksim_timeout,
                .on_progress        = quicksim_on_progress,
                .on_worker_progress = on_worker_progress};
            const time_to_solution_options tts_params{.engine           = engine,
                                                      .repetitions      = repetitions,
                                                      .confidence_level = confidence_level,
                                                      .on_progress      = on_progress,
                                                      .timeout          = timeout};
            const nb::gil_scoped_release   release{};
            fiction::sidb::simulation::analysis::time_to_solution(lyt, qs_params, tts_params, ps);
        },
        nb::arg("lyt"), nb::kw_only(), nb::arg("base") = quicksim_options{}.sim_params.base,
        nb::arg("mu_minus")        = quicksim_options{}.sim_params.mu_minus,
        nb::arg("epsilon_r")       = quicksim_options{}.sim_params.epsilon_r,
        nb::arg("lambda_tf")       = quicksim_options{}.sim_params.lambda_tf,
        nb::arg("iteration_steps") = quicksim_options{}.iteration_steps, nb::arg("alpha") = quicksim_options{}.alpha,
        nb::arg("number_threads") = nb::none(), nb::arg("quicksim_timeout") = quicksim_options{}.timeout,
        nb::arg("quicksim_on_progress").none() = nb::none(), nb::arg("on_worker_progress").none() = nb::none(),
        nb::arg("timeout") = time_to_solution_options{}.timeout, nb::arg("engine") = time_to_solution_options{}.engine,
        nb::arg("repetitions")        = time_to_solution_options{}.repetitions,
        nb::arg("confidence_level")   = time_to_solution_options{}.confidence_level,
        nb::arg("on_progress").none() = nb::none(), nb::arg("ps") = nullptr,
        R"doc(Estimate QuickSim time to solution using one exact run and repeated heuristic runs.

Pass a statistics object as ps to read the result. Runs that return no
distribution contribute their elapsed wall time to the mean. Other runs
contribute the runtime recorded by QuickSim. For an empty layout or zero
repetitions, accuracy and mean runtime are zero and time to solution is math.inf.

Args:
    lyt: SiDB layout to benchmark.
    base: Charge states for the reference run, either 2 or 3. QuickSim always uses two states.
    mu_minus: Finite neutral-to-negative transition energy in eV.
    epsilon_r: Positive, finite relative permittivity (dimensionless).
    lambda_tf: Positive Thomas-Fermi screening length in nm. Use math.inf to disable screening.
    iteration_steps: Number of search iterations per QuickSim run.
    alpha: Minimum distance from negative SiDBs as a fraction of the largest candidate distance.
    number_threads: QuickSim worker count. None uses the available hardware threads
        and zero selects one worker.
    quicksim_timeout: Time budget per QuickSim run in milliseconds, unlimited by default.
    quicksim_on_progress: Callback called with (task, completed, total) for QuickSim iterations,
        or None to skip these reports.
    on_worker_progress: Optional callback receiving (worker, count, description,
        completed, total, active). Worker IDs start at zero. A zero total means unknown work.
    timeout: Total budget in milliseconds, including the final progress report.
        The default is unlimited and zero expires immediately.
    engine: Exact simulation engine for the reference run.
    repetitions: Number of QuickSim attempts. With the default 100 attempts,
        each success adds one percentage point to the reported accuracy.
    confidence_level: Target probability of at least one success, strictly
        between 0 and 1. The default 0.997 corresponds to 99.7% confidence.
    on_progress: Optional callback receiving (task, completed, total).
        Reports the number of completed QuickSim repetitions.
    ps: A time_to_solution_stats object to fill in place, or None to discard the statistics.

Raises:
    ValueError: If the physical parameters or confidence level violate the stated
        bounds, or ClusterComplete is selected with a finite total budget.
    IndexError: If a site has an invalid lattice basis index.
    TimeoutError: If the total time budget expires. No statistics are published.)doc");
    m.def(
        "time_to_solution_for_given_simulation_results",
        [](const fiction::sidb::simulation::result&              results_exact,
           const std::vector<fiction::sidb::simulation::result>& results_heuristic, const double confidence_level,
           fiction::sidb::simulation::analysis::time_to_solution_stats* ps)
        {
            validate_confidence_level(confidence_level);
            const nb::gil_scoped_release release{};
            fiction::sidb::simulation::analysis::time_to_solution_for_given_simulation_results(
                results_exact, results_heuristic, confidence_level, ps);
        },
        nb::arg("results_exact"), nb::arg("results_heuristic"), nb::kw_only(), nb::arg("confidence_level") = 0.997,
        nb::arg("ps") = nullptr,
        R"doc(Estimate time to solution from existing simulations.

An attempt succeeds when its ground states exactly match the nonempty
reference set. For success fraction p and confidence c, the estimate in
seconds is the mean heuristic runtime times ``log(1 - c) / log(1 - p)``.
If every run succeeds, the estimate is the mean runtime. If no run succeeds,
it is math.inf. An empty sample gives zero accuracy and zero mean runtime.

Args:
    results_exact: Exact reference result.
    results_heuristic: Sequence of heuristic results for the same layout.
    confidence_level: Target probability of at least one success, strictly between 0 and 1.
    ps: Statistics to fill in place, or None to discard them. This function
        leaves ``ps.algorithm`` unchanged.

Raises:
    ValueError: If confidence_level is not strictly between 0 and 1.)doc");
}

}  // namespace pyfiction
