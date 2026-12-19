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
 * @brief Time-to-solution and accuracy of a heuristic engine against an exact one.
 * @author Jan Drewniok (Drewniok)
 * @author Marcel Walter (marcelwa)
 * @author Willem Lambooy (wlambooy)
 * @author Simon Hofmann (simon1hofmann)
 */

#pragma once

#include "fiction/technology/sidb/layout.hpp"
#include "fiction/technology/sidb/simulation/engine.hpp"
#include "fiction/technology/sidb/simulation/engines/clustercomplete.hpp"
#include "fiction/technology/sidb/simulation/engines/exhaustive_ground_state_simulation.hpp"
#include "fiction/technology/sidb/simulation/engines/quickexact.hpp"
#include "fiction/technology/sidb/simulation/engines/quicksim.hpp"
#include "fiction/technology/sidb/simulation/is_ground_state.hpp"
#include "fiction/technology/sidb/simulation/result.hpp"
#include "fiction/utils/execution_timeout.hpp"
#include "fiction/utils/progress.hpp"

#include <fmt/format.h>
#include <mockturtle/utils/stopwatch.hpp>

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <iostream>
#include <limits>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

namespace fiction::sidb::simulation::analysis
{

/**
 * Parameters for measuring heuristic accuracy and time-to-solution.
 */
struct time_to_solution_params
{
    /**
     * Exhaustive simulation algorithm used to simulate the ground state as reference.
     */
    sidb::simulation::exact_engine engine = exact_engine::QUICKEXACT;
    /**
     * Number of heuristic runs used to measure accuracy. With the default 100 runs, each success adds one
     * percentage point to the reported accuracy.
     */
    uint64_t repetitions = 100;
    /**
     * Target probability of finding the ground state at least once across repeated heuristic attempts.
     * For example, 0.997 requests a 99.7 % probability of at least one success.
     */
    double confidence_level = 0.997;
    /**
     * Callback that receives the number of completed heuristic repetitions.
     */
    utils::progress_callback on_progress{};
    /**
     * Millisecond budget for the reference simulation and all heuristic repetitions together. The maximum value
     * means unlimited; zero expires immediately. Expiration throws `utils::timeout_error` without publishing
     * statistics. Finite budgets reject ClusterComplete; QuickSim's separate timeout still applies to each heuristic
     * attempt.
     */
    uint64_t timeout{std::numeric_limits<uint64_t>::max()};
    /**
     * Shared caller deadline. `time_point::max()` leaves the enclosing budget unlimited.
     */
    std::chrono::steady_clock::time_point deadline{std::chrono::steady_clock::time_point::max()};
};

/**
 * Time-to-solution, accuracy, and mean runtime of *QuickSim*, together with the name and runtime of the
 * exact reference simulator.
 */
struct time_to_solution_stats
{
    /**
     * Time-to-solution in seconds.
     */
    double time_to_solution{0};
    /**
     * Accuracy of the simulation in %.
     */
    double acc{};
    /**
     * Average runtime of all heuristic attempts in seconds, including failed attempts.
     */
    double mean_single_runtime{};
    /**
     * Runtime of the exact reference simulation in seconds.
     */
    double single_runtime_exact{};
    /**
     * Exact simulation algorithm used to simulate the ground state as reference.
     */
    std::string algorithm;
    /**
     * Print the results to the given output stream.
     *
     * @param out Output stream.
     */
    void report(std::ostream& out = std::cout) const
    {
        out << fmt::format("time_to_solution: {} \n acc: {} \n t[s]: {} \n t_exact[s]: {} \n exact alg.: {}\n",
                           time_to_solution, acc, mean_single_runtime, single_runtime_exact, algorithm);
    }
};
/**
 * Estimates time to solution for confidence `c` from the mean heuristic runtime `t` and success fraction `p`.
 * A run succeeds when its ground states exactly match the nonempty reference set. The estimate is
 * `t · log(1 - c) / log(1 - p)` for partial success, `t` for all successes, and infinity for no successes.
 * The `acc` statistic gives the success percentage. An empty sample has zero accuracy and mean runtime.
 *
 * @param results_exact The result of an exact engine, which provides the ground state.
 * @param results_heuristic The results of the heuristic runs.
 * @param confidence_level Confidence level for the TTS computation.
 * @param ps Statistics to update. The caller's `algorithm` field is preserved.
 */
inline void time_to_solution_for_given_simulation_results(const result&              results_exact,
                                                          const std::vector<result>& results_heuristic,
                                                          const double               confidence_level = 0.997,
                                                          time_to_solution_stats*    ps = nullptr) noexcept
{
    time_to_solution_stats st{};

    if (results_heuristic.empty())
    {
        st.single_runtime_exact = mockturtle::to_seconds(results_exact.simulation_runtime);
        st.time_to_solution     = std::numeric_limits<double>::infinity();

        if (ps != nullptr)
        {
            st.algorithm = ps->algorithm;
            *ps          = st;
        }

        return;
    }

    auto        total_runtime_heuristic = 0.0;
    std::size_t gs_count                = 0;
    const auto  exact_ground_states     = results_exact.groundstates();

    for (const auto& heuristic : results_heuristic)
    {
        if (simulation::detail::matches_ground_states(heuristic, exact_ground_states))
        {
            ++gs_count;
        }

        total_runtime_heuristic += mockturtle::to_seconds(heuristic.simulation_runtime);
    }

    const auto single_runtime_heuristic_average =
        total_runtime_heuristic / static_cast<double>(results_heuristic.size());

    const auto acc = static_cast<double>(gs_count) / static_cast<double>(results_heuristic.size());

    double tts = 0.0;

    if (acc == 1)
    {
        tts = single_runtime_heuristic_average;
    }
    else if (acc == 0)
    {
        tts = std::numeric_limits<double>::infinity();
    }
    else
    {
        tts = (single_runtime_heuristic_average * std::log(1.0 - confidence_level) / std::log(1.0 - acc));
    }

    st.single_runtime_exact = mockturtle::to_seconds(results_exact.simulation_runtime);
    st.time_to_solution     = tts;
    st.acc                  = acc * 100;
    st.mean_single_runtime  = single_runtime_heuristic_average;

    if (ps != nullptr)
    {
        st.algorithm = (*ps).algorithm;
        *ps          = st;
    }
}
/**
 * Estimates *QuickSim* time to solution for a nonempty layout from one exact simulation and
 * `tts_params.repetitions` heuristic runs. An empty layout skips all simulations. For an empty layout or
 * zero repetitions, accuracy and mean heuristic runtime are zero and time to solution is infinite.
 *
 * Attempts that return no result contribute elapsed wall time. All other attempts use the engine runtime,
 * including those that miss a ground state. The total budget includes the final progress report.
 *
 * @param lyt The layout to simulate.
 * @param qs_params *QuickSim* parameters.
 * @param tts_params TTS parameters.
 * @param ps Statistics.
 * @throws std::invalid_argument If ClusterComplete is selected with a finite shared deadline.
 * @throws utils::timeout_error If the shared deadline expires. Statistics remain unchanged.
 */
inline void time_to_solution(const layout& lyt, const engines::quicksim_params& qs_params,
                             const time_to_solution_params& tts_params = {}, time_to_solution_stats* ps = nullptr)
{
    const auto deadline = utils::make_deadline(tts_params.timeout, std::min(tts_params.deadline, qs_params.deadline));
    utils::check_deadline(deadline);
#if (FICTION_ALGLIB_ENABLED)
    if (deadline != std::chrono::steady_clock::time_point::max() && tts_params.engine == exact_engine::CLUSTERCOMPLETE)
    {
        throw std::invalid_argument("ClusterComplete does not support a shared deadline");
    }
#endif  // FICTION_ALGLIB_ENABLED
    time_to_solution_stats st{};

    if (lyt.num_dots() == 0)
    {
        st.single_runtime_exact = 0.0;
        st.time_to_solution     = std::numeric_limits<double>::infinity();
        st.acc                  = 0.0;
        st.mean_single_runtime  = 0.0;
        st.algorithm            = engine_name(tts_params.engine);

        if (ps != nullptr)
        {
            *ps = st;
        }

        return;
    }

    result simulation_result{};

    if (tts_params.engine == exact_engine::QUICKEXACT)
    {
        const engines::quickexact_params params{.sim_params = qs_params.sim_params,
                                                .base_number_detection =
                                                    engines::quickexact_params::automatic_base_number_detection::OFF,
                                                .deadline = deadline};

        st.algorithm      = engine_name(exact_engine::QUICKEXACT);
        simulation_result = engines::quickexact(lyt, params);
    }
#if (FICTION_ALGLIB_ENABLED)
    else if (tts_params.engine == exact_engine::CLUSTERCOMPLETE)
    {
        const engines::clustercomplete_params params{.sim_params = qs_params.sim_params};

        st.algorithm      = engine_name(exact_engine::CLUSTERCOMPLETE);
        simulation_result = engines::clustercomplete(lyt, params);
    }
#endif  // FICTION_ALGLIB_ENABLED
    else
    {
        st.algorithm      = engine_name(exact_engine::EXGS);
        simulation_result = engines::exhaustive_ground_state_simulation(lyt, qs_params.sim_params, {}, deadline);
    }

    std::vector<result> simulation_results_quicksim{};
    simulation_results_quicksim.reserve(tts_params.repetitions);

    // Flush the final progress report before checking the shared deadline and publishing statistics.
    {
        utils::progress_reporter progress{tts_params.on_progress, "repetitions", tts_params.repetitions};
        auto                     heuristic_params = qs_params;
        heuristic_params.deadline                 = deadline;

        for (uint64_t i = 0; i < tts_params.repetitions; ++i)
        {
            mockturtle::stopwatch<>::duration elapsed{};
            auto                              heuristic =
                mockturtle::call_with_stopwatch(elapsed, [&] { return engines::quicksim(lyt, heuristic_params); });
            if (!heuristic)
            {
                heuristic.emplace();
                heuristic->simulation_runtime = elapsed;
            }
            simulation_results_quicksim.push_back(std::move(*heuristic));
            progress.advance();
        }
    }

    time_to_solution_for_given_simulation_results(simulation_result, simulation_results_quicksim,
                                                  tts_params.confidence_level, &st);

    utils::check_deadline(deadline);
    if (ps != nullptr)
    {
        *ps = st;
    }
}
}  // namespace fiction::sidb::simulation::analysis
