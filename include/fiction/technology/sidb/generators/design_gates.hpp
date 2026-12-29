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
 * @brief Designs SiDB gate implementations for a given Boolean function and skeleton.
 * @author Jan Drewniok (Drewniok)
 * @author Marcel Walter (marcelwa)
 * @author Simon Hofmann (simon1hofmann)
 */

#pragma once

#include "fiction/technology/sidb/generators/gate_ordering.hpp"
#include "fiction/technology/sidb/lattice.hpp"
#include "fiction/technology/sidb/layout.hpp"
#include "fiction/technology/sidb/model/defect.hpp"
#include "fiction/technology/sidb/simulation/engine.hpp"
#include "fiction/technology/sidb/simulation/logic/detect_bdl_wires.hpp"
#include "fiction/technology/sidb/simulation/logic/is_operational.hpp"
#include "fiction/utils/execution_timeout.hpp"
#include "fiction/utils/math/combination_utils.hpp"
#include "fiction/utils/math/math_utils.hpp"
#include "fiction/utils/progress.hpp"

#include <fmt/format.h>
#include <kitty/dynamic_truth_table.hpp>
#include <mockturtle/utils/stopwatch.hpp>

#include <algorithm>
#include <atomic>
#include <cassert>
#include <cstddef>
#include <cstdint>
#include <exception>
#include <future>
#include <iostream>
#include <iterator>
#include <limits>
#include <mutex>
#include <optional>
#include <random>
#include <set>
#include <stdexcept>
#include <thread>
#include <utility>
#include <vector>

namespace fiction::sidb::generators
{

/**
 * Parameters of the gate designers.
 */
struct design_gates_params
{
    /**
     * When to stop.
     */
    enum class termination_condition : uint8_t
    {
        /**
         * Stop after the first operational gate.
         */
        AFTER_FIRST_SOLUTION,
        /**
         * Enumerate every combination of canvas SiDBs.
         */
        ALL_COMBINATIONS_ENUMERATED,
        /** Stop once maximum_number_of_solutions distinct designs are found. */
        OBTAINED_N_SOLUTIONS
    };
    /**
     * The design mode.
     */
    enum class design_gates_mode : uint8_t
    {
        /**
         * *QuickCell*: prune the canvas layouts with the filters of the operational check, then simulate the rest.
         */
        QUICKCELL = 0,
        /**
         * Enumerate canvas layouts and check each with the selected operational strategy.
         */
        AUTOMATIC_EXHAUSTIVE_GATE_DESIGNER = 1,
        /**
         * Sample until maximum_number_of_solutions distinct operational gates are found or the attempts run out.
         */
        RANDOM = 2,
        /**
         * Only run the pruning filters of *QuickCell* and return the surviving candidates.
         */
        PRUNING_ONLY = 3,
        /** Short name for exhaustive gate design. */
        EXHAUSTIVE = AUTOMATIC_EXHAUSTIVE_GATE_DESIGNER
    };
    /**
     * Parameters of the operational check.
     */
    simulation::logic::is_operational_params operational_params{};
    /**
     * The design mode.
     */
    design_gates_mode design_mode = design_gates_mode::AUTOMATIC_EXHAUSTIVE_GATE_DESIGNER;
    /**
     * The canvas: the area canvas SiDBs are placed in, as two opposite corners.
     */
    std::pair<lattice_site, lattice_site> canvas = {site_at_row(24, 17), site_at_row(34, 28)};
    /**
     * Number of canvas SiDBs.
     */
    std::size_t number_of_canvas_sidbs = 1;
    /**
     * Maximum number of layouts evaluated by random gate design across all threads.
     */
    std::size_t maximal_random_design_attempts = 1'000'000;
    /**
     * Selects when exhaustive and QuickCell searches stop. Random search uses maximum_number_of_solutions for
     * every setting. Pruning alone returns every survivor unless OBTAINED_N_SOLUTIONS limits the result.
     */
    termination_condition termination_cond = termination_condition::AFTER_FIRST_SOLUTION;
    /**
     * Callback that receives the progress of the design mode's main loop.
     */
    utils::progress_callback on_progress{};
    /**
     * Number of distinct solutions requested in OBTAINED_N_SOLUTIONS mode and in random search.
     * Zero returns no gates. Exhaustive enumeration ignores this limit.
     */
    std::size_t maximum_number_of_solutions{1};
    /** Maximum simultaneous gate-design workers. Zero selects hardware concurrency, with a fallback of one. */
    std::size_t available_threads{0};
    /**
     * Rank the returned operational gates by the given criteria in order of precedence. An empty recipe skips ranking.
     * The default termination returns at most one gate. Use ALL_COMBINATIONS_ENUMERATED to rank every solution of
     * an exhaustive or QuickCell search. Pruning-only searches do not simulate their candidates and cannot use a
     * recipe.
     */
    std::vector<gate_ordering_criterion> post_design_process{};
};

/**
 * Statistics of the gate designers.
 */
struct design_gates_stats
{
    /**
     * Runtime of exhaustive, QuickCell, or pruning-only search. Includes `pruning_total`.
     * Random search leaves this duration at zero.
     */
    mockturtle::stopwatch<>::duration time_total{0};
    /**
     * Time spent enumerating site combinations, constructing layouts in the workers, and applying QuickCell's filters.
     * Only QuickCell and pruning-only searches measure this duration.
     */
    mockturtle::stopwatch<>::duration pruning_total{0};
    /**
     * The simulation engine used.
     */
    simulation::engine sim_engine{simulation::engine::QUICKEXACT};
    /**
     * Number of canvas layouts, saturated at `std::size_t`'s maximum.
     */
    std::size_t number_of_layouts{0};
    /**
     * Number of canvas layouts that survived the first pruning filter.
     */
    std::size_t number_of_layouts_after_first_pruning{0};
    /**
     * Number of canvas layouts that survived the second pruning filter.
     */
    std::size_t number_of_layouts_after_second_pruning{0};
    /**
     * Number of canvas layouts that survived the third pruning filter.
     */
    std::size_t number_of_layouts_after_third_pruning{0};
    /**
     * Prints the statistics.
     *
     * @param out The stream to print to.
     */
    void report(std::ostream& out = std::cout) const
    {
        out << fmt::format("[i] total time  = {:.2f} secs\n", mockturtle::to_seconds(time_total));
    }
};

namespace detail
{

/**
 * @brief Runs gate-design workers. The first worker or launch failure stops further work and propagates after
 * every started worker has finished its current candidate.
 * @tparam Fn Worker callable.
 * @param count Maximum number of workers.
 * @param stop Shared flag for cancellation and solution limits.
 * @param fn Worker body, given its zero-based index.
 */
template <typename Fn>
void run_gate_design_workers(const std::size_t count, std::atomic<bool>& stop, const Fn& fn)
{
    std::vector<std::future<void>> workers{};
    workers.reserve(count);
    std::once_flag     first_failure{};
    std::exception_ptr failure{};
    const auto         cancel = [&]
    {
        std::call_once(first_failure,
                       [&]
                       {
                           failure = std::current_exception();
                           stop    = true;
                       });
    };
    try
    {
        for (std::size_t i = 0; i < count && !stop; ++i)
        {
            workers.emplace_back(std::async(std::launch::async,
                                            [&, i]
                                            {
                                                try
                                                {
                                                    fn(i);
                                                }
                                                catch (...)
                                                {
                                                    cancel();
                                                }
                                            }));
        }
    }
    catch (...)
    {
        cancel();
    }
    for (auto& worker : workers)
    {
        worker.get();
    }
    if (failure)
    {
        std::rethrow_exception(failure);
    }
}

/**
 * Implementation of the gate designers.
 *
 */
class design_gates_impl
{
  public:
    /**
     * Constructor.
     *
     * @param skeleton The skeleton: the input and output wires the gate has to connect.
     * @param spec The Boolean function(s) to implement.
     * @param ps Parameters.
     * @param st Statistics.
     * @throws std::invalid_argument if the input wire count differs from the specification.
     */
    // NOLINTBEGIN(modernize-pass-by-value): Passing the large stored snapshots by value adds a copy.
    design_gates_impl(const layout& skeleton, const std::vector<kitty::dynamic_truth_table>& spec,
                      const design_gates_params& ps, design_gates_stats& st) :
            skeleton_layout{skeleton},
            truth_table{spec},
            params{ps},
            available_sidbs_in_canvas{[this]
                                      {
                                          if (params.number_of_canvas_sidbs == 0)
                                          {
                                              return std::vector<lattice_site>{};
                                          }
                                          auto sites = sites_in_area(params.canvas.first, params.canvas.second);
                                          std::erase_if(sites,
                                                        [this](const auto& s)
                                                        {
                                                            return !skeleton_layout.is_empty_site(s) ||
                                                                   skeleton_layout.get_defect(s).type !=
                                                                       model::defect_type::NONE;
                                                        });
                                          return sites;
                                      }()},
            stats{st},
            input_bdl_wires{simulation::logic::detect_bdl_wires(
                skeleton_layout, params.operational_params.input_bdl_iterator_params.bdl_wire_params,
                simulation::logic::bdl_wire_selection::INPUT)},
            output_bdl_wires{simulation::logic::detect_bdl_wires(
                skeleton_layout, params.operational_params.input_bdl_iterator_params.bdl_wire_params,
                simulation::logic::bdl_wire_selection::OUTPUT)}
    {
        if (input_bdl_wires.size() != truth_table.front().num_vars())
        {
            throw std::invalid_argument{"input wire count must match the specification"};
        }

        const auto available    = available_sidbs_in_canvas.size();
        stats.number_of_layouts = static_cast<std::size_t>(
            std::min<uint64_t>(utils::math::binomial_coefficient(available, params.number_of_canvas_sidbs),
                               std::numeric_limits<std::size_t>::max()));
        stats.sim_engine = params.operational_params.sim_engine;
        if (params.design_mode == design_gates_params::design_gates_mode::RANDOM ||
            params.termination_cond == design_gates_params::termination_condition::OBTAINED_N_SOLUTIONS)
        {
            solution_limit = params.maximum_number_of_solutions;
        }
        else if (params.termination_cond == design_gates_params::termination_condition::AFTER_FIRST_SOLUTION &&
                 params.design_mode != design_gates_params::design_gates_mode::PRUNING_ONLY)
        {
            solution_limit = 1;
        }
        if (params.design_mode == design_gates_params::design_gates_mode::QUICKCELL)
        {
            // QuickCell runs its own pruning pass, then physically simulates every survivor.
            params.operational_params.strategy_to_analyze_operational_status =
                simulation::logic::is_operational_params::operational_analysis_strategy::SIMULATION_ONLY;
        }
        if (!params.post_design_process.empty())
        {
            validate_ordering_recipe(params.post_design_process);
            const auto filter_only =
                params.operational_params.strategy_to_analyze_operational_status ==
                simulation::logic::is_operational_params::operational_analysis_strategy::FILTER_ONLY;
            if (params.design_mode == design_gates_params::design_gates_mode::PRUNING_ONLY ||
                (filter_only &&
                 simulation::logic::detail::canvas_filtering_applicable(
                     params.operational_params,
                     params.number_of_canvas_sidbs > 0 || skeleton_layout.num_dots_with_tag(dot_tag::LOGIC) > 0)))
            {
                throw std::invalid_argument{"Gate ordering requires physical simulation"};
            }
            if (params.operational_params.sim_engine == simulation::engine::QUICKSIM &&
                std::ranges::any_of(params.post_design_process, [](const auto& criterion)
                                    { return criterion.metric != gate_ordering_metric::CUSTOM; }))
            {
                throw std::invalid_argument{"Ground-state isolation requires an exact simulation engine"};
            }
            params.operational_params.simulation_results_retention =
                simulation::logic::is_operational_params::simulation_results_mode::KEEP_SIMULATION_RESULTS;
        }
    }
    // NOLINTEND(modernize-pass-by-value)
    /**
     * Simulates every combination of canvas SiDBs.
     *
     * @return The operational gates.
     */
    [[nodiscard]] std::vector<layout> run_automatic_exhaustive_gate_designer()
    {
        const mockturtle::stopwatch stop{stats.time_total};
        if (solution_limit == 0)
        {
            return {};
        }
        auto combinations = canvas_combinations();
        std::shuffle(combinations.begin(), combinations.end(), std::default_random_engine(std::random_device{}()));

        const auto check = [this](const auto& combination)
        {
            auto candidate = skeleton_layout_with_canvas_sidbs(combination);
            assess_candidate(candidate);
        };
        utils::progress_reporter progress{params.on_progress, "canvas layouts", combinations.size()};
        for_each_in_parallel(combinations, check, done, progress);
        return take_gates();
    }
    /**
     * Samples canvas SiDBs until the solution or attempt limit is reached.
     *
     * @return Distinct operational gates.
     */
    [[nodiscard]] std::vector<layout> run_random_design()
    {
        if (stats.number_of_layouts == 0 || params.maximal_random_design_attempts == 0 || solution_limit == 0)
        {
            return {};
        }

        const auto affected_sites = skeleton_layout.all_affected_sidbs(std::make_pair(uint16_t{0}, uint16_t{0}));
        auto       sites          = available_sidbs_in_canvas;
        std::erase_if(sites, [&](const auto& s) { return affected_sites.contains(s); });

        if (sites.size() < params.number_of_canvas_sidbs)
        {
            return {};
        }

        const auto possible = static_cast<std::size_t>(
            std::min<uint64_t>(utils::math::binomial_coefficient(sites.size(), params.number_of_canvas_sidbs),
                               std::numeric_limits<std::size_t>::max()));
        solution_limit         = std::min(solution_limit, possible);
        const auto attempts    = possible == 1 ? std::size_t{1} : params.maximal_random_design_attempts;
        const auto num_threads = std::min({number_of_threads, possible, attempts});

        std::atomic_size_t attempt_counter{0};

        // the attempts needed until a gate is found are not known in advance, so the total stays unknown
        utils::progress_reporter progress{params.on_progress, "attempts"};

        run_gate_design_workers(num_threads, done,
                                [&](std::size_t)
                                {
                                    std::mt19937_64 generator{std::random_device{}()};
                                    while (!done)
                                    {
                                        utils::check_deadline(params.operational_params.deadline);
                                        if (attempt_counter.fetch_add(1, std::memory_order_relaxed) >= attempts)
                                        {
                                            break;
                                        }

                                        progress.advance();

                                        std::vector<lattice_site> selected_sites{};
                                        selected_sites.reserve(params.number_of_canvas_sidbs);
                                        std::ranges::sample(sites, std::back_inserter(selected_sites),
                                                            static_cast<std::ptrdiff_t>(params.number_of_canvas_sidbs),
                                                            generator);
                                        if (solution_limit > 1)
                                        {
                                            const std::scoped_lock lock{result_mutex};
                                            if (random_solutions.contains(selected_sites))
                                            {
                                                continue;
                                            }
                                        }

                                        auto result_lyt = skeleton_layout;
                                        for (const auto& site : selected_sites)
                                        {
                                            result_lyt.assign_sidb(site, dot_tag::LOGIC);
                                        }

                                        // neutral defects do not take part in the simulation
                                        for (const auto& [s, d] : skeleton_layout.defects())
                                        {
                                            if (model::is_neutrally_charged_defect(d))
                                            {
                                                result_lyt.assign_defect(s, model::defect{model::defect_type::NONE});
                                            }
                                        }

                                        assess_candidate(result_lyt, &selected_sites);
                                    }
                                });

        return take_gates();
    }
    /**
     * *QuickCell*: prunes the canvas layouts with the filters of the operational check and simulates the survivors.
     *
     * @return The operational gates, or the pruned candidates in `PRUNING_ONLY` mode.
     */
    [[nodiscard]] std::vector<layout> run_quickcell()
    {
        const mockturtle::stopwatch stop{stats.time_total};

        if (solution_limit == 0)
        {
            return {};
        }
        std::vector<layout> gate_candidates{};

        {
            const mockturtle::stopwatch stop_pruning{stats.pruning_total};
            gate_candidates = run_pruning();
        }

        if (params.design_mode == design_gates_params::design_gates_mode::PRUNING_ONLY)
        {
            if (gate_candidates.size() > solution_limit)
            {
                gate_candidates.resize(solution_limit);
            }
            return gate_candidates;
        }
        utils::progress_reporter progress{params.on_progress, "candidates", gate_candidates.size()};
        for_each_in_parallel(
            gate_candidates, [this](layout& candidate) { assess_candidate(candidate); }, done, progress);
        return take_gates();
    }

  private:
    /**
     * The skeleton.
     */
    const layout skeleton_layout;
    /**
     * The Boolean function(s).
     */
    const std::vector<kitty::dynamic_truth_table> truth_table;
    /**
     * Parameters.
     */
    design_gates_params params;
    /**
     * Empty, defect-free sites of the canvas.
     */
    const std::vector<lattice_site> available_sidbs_in_canvas;
    /**
     * Statistics.
     */
    design_gates_stats& stats;
    /**
     * The input wires of the skeleton.
     */
    const std::vector<simulation::logic::bdl_wire> input_bdl_wires;
    /**
     * The output wires of the skeleton.
     */
    const std::vector<simulation::logic::bdl_wire> output_bdl_wires;
    /**
     * Number of threads to use.
     */
    const std::size_t number_of_threads{
        params.available_threads == 0 ? std::max(1u, std::thread::hardware_concurrency()) : params.available_threads};
    /** Maximum number of distinct designs to return. */
    std::size_t solution_limit{std::numeric_limits<std::size_t>::max()};
    /** Stops workers after the requested number has been collected. */
    std::atomic<bool> done{false};
    /** Protects accepted gates, their indices and the random solution set. */
    std::mutex result_mutex{};
    /** Accepted operational layouts. */
    std::vector<layout> gates{};
    /** Precomputed keys and their accepted gate indices. Empty for an unordered search. */
    std::vector<std::pair<std::vector<double>, std::size_t>> ranking{};
    /** Site combinations of accepted random solutions, in canvas order. */
    std::set<std::vector<lattice_site>> random_solutions{};

    /**
     * @brief Assesses one candidate and keeps its gate and sorting key together when it is operational.
     * @param candidate Layout to assess, moved on acceptance.
     * @param sampled_sites In random mode, the sampled sites in canvas order.
     */
    void assess_candidate(layout& candidate, const std::vector<lattice_site>* sampled_sites = nullptr)
    {
        auto checker    = simulation::logic::detail::make_impl(candidate, truth_table, params.operational_params,
                                                               input_bdl_wires, output_bdl_wires, std::nullopt);
        auto assessment = checker.run(/* operational_candidates_only = */ true).first;
        if (assessment.status != simulation::logic::operational_status::OPERATIONAL)
        {
            return;
        }
        if (sampled_sites != nullptr)
        {
            for (const auto& [s, d] : skeleton_layout.defects())
            {
                if (model::is_neutrally_charged_defect(d))
                {
                    candidate.assign_defect(s, d);
                }
            }
        }
        std::vector<double> key{};
        if (!params.post_design_process.empty())
        {
            key = gate_ordering_key(candidate, std::move(assessment).extract_simulation_results_per_input(),
                                    params.post_design_process);
        }
        const std::scoped_lock lock{result_mutex};
        if (done || (sampled_sites != nullptr && solution_limit > 1 && !random_solutions.insert(*sampled_sites).second))
        {
            return;
        }
        if (!key.empty())
        {
            ranking.emplace_back(std::move(key), gates.size());
        }
        gates.push_back(std::move(candidate));
        if (gates.size() == solution_limit)
        {
            done = true;
        }
    }

    /**
     * @brief Orders the accepted gates by their precomputed keys after all workers have joined.
     * @return The operational gates.
     */
    [[nodiscard]] std::vector<layout> take_gates()
    {
        if (ranking.empty())
        {
            return std::move(gates);
        }
        std::ranges::sort(ranking,
                          [this](const auto& lhs, const auto& rhs)
                          {
                              utils::check_deadline(params.operational_params.deadline);
                              return lhs.first > rhs.first;
                          });
        std::vector<layout> ordered{};
        ordered.reserve(gates.size());
        for (const auto& entry : ranking)
        {
            ordered.push_back(std::move(gates[entry.second]));
        }
        return ordered;
    }
    /**
     * Runs `fn` on each item until the stop flag is set. Worker exceptions propagate after all started workers finish.
     *
     * @tparam Items Container type.
     * @tparam Fn Callable type.
     * @param items The items.
     * @param fn The function.
     * @param stop The stop flag.
     * @param progress The reporter to advance after each processed item.
     */
    template <typename Items, typename Fn>
    void for_each_in_parallel(Items& items, const Fn& fn, std::atomic<bool>& stop,
                              utils::progress_reporter& progress) const
    {
        if (items.empty())
        {
            return;
        }
        const std::size_t num_threads = std::min(number_of_threads, items.size());
        const std::size_t chunk_size  = (items.size() + num_threads - 1) / num_threads;

        run_gate_design_workers(num_threads, stop,
                                [&](const std::size_t i)
                                {
                                    const std::size_t start_index = i * chunk_size;
                                    const std::size_t end_index   = std::min(start_index + chunk_size, items.size());
                                    for (std::size_t j = start_index; j < end_index && !stop; ++j)
                                    {
                                        utils::check_deadline(params.operational_params.deadline);
                                        fn(items[j]);
                                        progress.advance();
                                    }
                                });
    }
    /**
     * @return Canvas site selections, including the unmodified skeleton when no SiDBs are requested.
     */
    [[nodiscard]] std::vector<std::vector<std::size_t>> canvas_combinations() const
    {
        if (params.number_of_canvas_sidbs == 0)
        {
            utils::check_deadline(params.operational_params.deadline);
            return {{}};
        }
        return utils::math::determine_all_combinations_of_distributing_k_entities_on_n_positions(
            params.number_of_canvas_sidbs, available_sidbs_in_canvas.size(), params.operational_params.deadline);
    }
    /**
     * Enumerates site combinations and builds each candidate layout in the worker that checks the pruning filters.
     *
     * @return The surviving candidates.
     */
    [[nodiscard]] std::vector<layout> run_pruning()
    {
        const auto          combinations = canvas_combinations();
        std::vector<layout> gate_candidates{};

        if (combinations.empty())
        {
            return gate_candidates;
        }

        /**
         * Number of canvas layouts the first pruning filter discarded.
         */
        std::atomic<std::size_t> discarded_at_first_filter{0};
        /**
         * Number of canvas layouts the second pruning filter discarded.
         */
        std::atomic<std::size_t> discarded_at_second_filter{0};
        /**
         * Number of canvas layouts the third pruning filter discarded.
         */
        std::atomic<std::size_t> discarded_at_third_filter{0};

        std::mutex mutex{};

        const auto conduct_pruning_steps = [&](const auto& combination)
        {
            auto current_layout = skeleton_layout_with_canvas_sidbs(combination);
            auto canvas         = simulation::logic::detail::canvas_of(current_layout);
            // An empty canvas needs only the pattern-independent topology check.
            const auto patterns = canvas.is_empty() ? uint64_t{1} : truth_table.front().num_bits();
            simulation::logic::detail::is_operational_impl is_operational_impl{
                current_layout,  truth_table,      params.operational_params,
                input_bdl_wires, output_bdl_wires, std::move(canvas)};

            for (uint64_t i = 0; i < patterns; ++i)
            {
                const auto reason = is_operational_impl.is_layout_invalid(i);

                if (!reason.has_value())
                {
                    continue;
                }

                switch (*reason)
                {
                    case simulation::logic::detail::layout_invalidity_reason::POTENTIAL_POSITIVE_CHARGES:
                    {
                        ++discarded_at_first_filter;
                        break;
                    }
                    case simulation::logic::detail::layout_invalidity_reason::PHYSICAL_INFEASIBILITY:
                    {
                        ++discarded_at_second_filter;
                        break;
                    }
                    case simulation::logic::detail::layout_invalidity_reason::IO_INSTABILITY:
                    {
                        ++discarded_at_third_filter;
                        break;
                    }
                }

                return;
            }

            const std::scoped_lock lock{mutex};
            gate_candidates.push_back(std::move(current_layout));
        };

        std::atomic<bool>        never{false};
        utils::progress_reporter progress{params.on_progress, "pruning", combinations.size()};

        for_each_in_parallel(combinations, conduct_pruning_steps, never, progress);

        stats.number_of_layouts_after_first_pruning = combinations.size() - discarded_at_first_filter.load();
        stats.number_of_layouts_after_second_pruning =
            stats.number_of_layouts_after_first_pruning - discarded_at_second_filter.load();
        stats.number_of_layouts_after_third_pruning =
            stats.number_of_layouts_after_second_pruning - discarded_at_third_filter.load();

        return gate_candidates;
    }
    /**
     * Adds the selected unoccupied, defect-free sites to a copy of the skeleton as logic dots.
     *
     * @param site_indices Indices into the canvas sites.
     * @return The skeleton with the canvas SiDBs.
     */
    [[nodiscard]] layout skeleton_layout_with_canvas_sidbs(const std::vector<std::size_t>& site_indices) const
    {
        auto lyt_copy = skeleton_layout;

        for (const auto i : site_indices)
        {
            assert(i < available_sidbs_in_canvas.size() && "site indices are out-of-range");

            lyt_copy.assign_sidb(available_sidbs_in_canvas[i], dot_tag::LOGIC);
        }

        return lyt_copy;
    }
};

}  // namespace detail

/**
 * @brief Designs SiDB gates on a skeleton: canvas SiDBs are placed in the canvas area so that the skeleton's input and
 * output wires implement the given Boolean function(s). The design mode chooses between simulating every
 * combination of canvas SiDBs, *QuickCell*'s pruning followed by simulation, random placement, and pruning only.
 * A worker or launch failure cancels further candidates and propagates after all in-flight workers finish.
 * Zero canvas SiDBs assess the unmodified skeleton. A nonempty ordering recipe scores the accepted layouts using
 * the simulation results for their own input patterns. The largest score comes first. The order of ties is unspecified.
 * Rankings require physical simulation. Built-in ground-state isolation metrics require an exact simulation engine.
 * Random placement samples at most `maximal_random_design_attempts` candidates without enumerating canvas layouts.
 * The timeout covers setup and all search phases. Expiration discards partial results and stops all workers before
 * throwing. Allocation and non-interruptible setup may exceed the cooperative deadline.
 *
 * *QuickCell* is described in "Towards Fast Automatic Design of Silicon Dangling Bond Logic" by J. Drewniok,
 * M. Walter, S. S. H. Ng, K. Walus, and R. Wille in DATE 2025
 * (https://ieeexplore.ieee.org/abstract/document/10992885) and "QuickCell: Fast Automatic Design of Standard Cells
 * for Silicon Dangling Bond Logic" by the same authors in TCAD 2025
 * (https://ieeexplore.ieee.org/document/11146893).
 * The exhaustive designer is described in "Minimal Design of SiDB Gates: An Optimal Basis for Circuits Based on
 * Silicon Dangling Bonds" by J. Drewniok, M. Walter, and R. Wille in NANOARCH 2023
 * (https://dl.acm.org/doi/10.1145/3611315.3633241).
 *
 * @param skeleton The skeleton with its input and output wires.
 * @param spec The Boolean function(s) to implement; must not be empty.
 * @param params Parameters.
 * @param stats Statistics.
 * @return The designed gates.
 * @throws std::invalid_argument if `spec` is empty, the input wire count differs from the specification, the
 * truth tables have different variable counts, or the ordering recipe is invalid or incompatible with the design or
 * simulation mode.
 * @throws utils::timeout_error if the gate-design deadline is reached.
 */
[[nodiscard]] inline std::vector<layout> design_gates(const layout&                                  skeleton,
                                                      const std::vector<kitty::dynamic_truth_table>& spec,
                                                      const design_gates_params&                     params = {},
                                                      design_gates_stats*                            stats  = nullptr)
{
    const auto timed_params = simulation::logic::detail::checked_parameters(params);
    simulation::logic::detail::check_arguments(skeleton, spec);

    design_gates_stats        st{};
    detail::design_gates_impl p{skeleton, spec, timed_params, st};

    std::vector<layout> result{};

    if (st.number_of_layouts == 0)
    {
        utils::check_deadline(timed_params.operational_params.deadline);
    }
    else if (params.design_mode == design_gates_params::design_gates_mode::AUTOMATIC_EXHAUSTIVE_GATE_DESIGNER)
    {
        result = p.run_automatic_exhaustive_gate_designer();
    }
    else if (params.design_mode == design_gates_params::design_gates_mode::RANDOM)
    {
        result = p.run_random_design();
    }
    else
    {
        result = p.run_quickcell();
    }

    utils::check_deadline(timed_params.operational_params.deadline);
    if (stats != nullptr)
    {
        *stats = st;
    }

    return result;
}

}  // namespace fiction::sidb::generators
