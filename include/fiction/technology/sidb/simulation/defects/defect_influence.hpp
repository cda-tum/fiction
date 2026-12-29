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
 * @brief Determines at which positions a defect disturbs an SiDB layout.
 * @author Jan Drewniok (Drewniok)
 * @author Marcel Walter (marcelwa)
 * @author Simon Hofmann (simon1hofmann)
 */

#pragma once

#include "fiction/technology/sidb/charge_distribution.hpp"
#include "fiction/technology/sidb/lattice.hpp"
#include "fiction/technology/sidb/layout.hpp"
#include "fiction/technology/sidb/model/defect.hpp"
#include "fiction/technology/sidb/simulation/analysis/can_positive_charges_occur.hpp"
#include "fiction/technology/sidb/simulation/domain.hpp"
#include "fiction/technology/sidb/simulation/engines/quickexact.hpp"
#include "fiction/technology/sidb/simulation/logic/bdl_input_iterator.hpp"
#include "fiction/technology/sidb/simulation/logic/detect_bdl_pairs.hpp"
#include "fiction/technology/sidb/simulation/logic/detect_bdl_wires.hpp"
#include "fiction/technology/sidb/simulation/logic/is_operational.hpp"
#include "fiction/utils/execution_timeout.hpp"
#include "fiction/utils/progress.hpp"

#include <kitty/dynamic_truth_table.hpp>
#include <mockturtle/utils/stopwatch.hpp>

#include <algorithm>
#include <atomic>
#include <cassert>
#include <cstddef>
#include <cstdint>
#include <future>
#include <limits>
#include <mutex>
#include <optional>
#include <random>
#include <stdexcept>
#include <thread>
#include <unordered_set>
#include <utility>
#include <vector>

namespace fiction::sidb::simulation::defects
{

/**
 * Parameters of the defect influence analysis.
 */
struct defect_influence_params
{
    /**
     * What counts as an influence of the defect on the layout.
     */
    enum class influence_definition : uint8_t
    {
        /**
         * The defect changes the operational status of the layout (a specification is required).
         */
        OPERATIONALITY_CHANGE,
        /**
         * The defect changes the ground state of the layout (for every input pattern if a specification is given).
         */
        GROUND_STATE_CHANGE
    };
    /**
     * The defect to place.
     */
    model::defect defect{};
    /**
     * Operational and simulation parameters. Their timeout bounds the entire defect domain calculation, including
     * ground-state comparisons. Expiration throws `utils::timeout_error` without returning a partial result.
     */
    logic::is_operational_params operational_params{};
    /**
     * The scanning area extends the layout's bounding box by this many columns and rows in every direction.
     */
    std::pair<int32_t, int32_t> additional_scanning_area{50, 6};
    /**
     * The influence definition.
     */
    influence_definition influence_def{influence_definition::OPERATIONALITY_CHANGE};
    /**
     * Number of threads to use.
     */
    std::size_t number_of_threads{std::max(std::size_t{std::thread::hardware_concurrency()}, std::size_t{1})};
    /**
     * Callback that receives the number of evaluated defect positions or, for *QuickTrace*, contour points.
     */
    utils::progress_callback on_progress{};
};

/**
 * Whether a defect at a position influences the layout.
 */
enum class defect_influence_status : uint8_t
{
    /**
     * The defect influences the layout.
     */
    INFLUENTIAL,
    /**
     * The defect does not influence the layout.
     */
    NON_INFLUENTIAL
};

/**
 * The influence of a defect on a layout for every evaluated defect position.
 */
class defect_influence_domain : public domain<lattice_site, defect_influence_status>
{};

/**
 * Statistics of the defect influence analysis.
 */
struct defect_influence_stats
{
    /**
     * Total runtime.
     */
    mockturtle::stopwatch<>::duration time_total{0};
    /**
     * Number of simulator invocations.
     */
    std::size_t num_simulator_invocations{0};
    /**
     * Number of evaluated defect positions.
     */
    std::size_t num_evaluated_defect_positions{0};
    /**
     * Number of influencing defect positions.
     */
    std::size_t num_influencing_defect_positions{0};
    /**
     * Number of non-influencing defect positions.
     */
    std::size_t num_non_influencing_defect_positions{0};
};

namespace detail
{

/**
 * Implementation of the defect influence analysis. Defect positions are addressed by column and row (`2y + z`),
 * so the scanning area, the step size, and the neighborhoods of the contour trace are rectangular in rows.
 */
class defect_influence_impl
{
  public:
    /**
     * Constructor.
     *
     * @param lyt The layout to analyze.
     * @param ps Parameters.
     * @param st Statistics.
     */
    defect_influence_impl(layout lyt, const defect_influence_params& ps, defect_influence_stats& st) :
            layout_to_analyze{std::move(lyt)},
            params{logic::detail::checked_parameters(ps)},
            stats{st}
    {
        if (params.additional_scanning_area.first < 0 || params.additional_scanning_area.second < 0)
        {
            throw std::invalid_argument{"additional_scanning_area must not contain negative values"};
        }

        determine_scanning_area();
    }
    /**
     * Evaluates every position of the scanning area whose column and row are multiples of the step size.
     *
     * @param step_size Step size.
     * @param spec The specification, if the influence definition needs one.
     * @return The defect influence domain.
     */
    [[nodiscard]] defect_influence_domain
    grid_search(const std::size_t                                             step_size,
                const std::optional<std::vector<kitty::dynamic_truth_table>>& spec = std::nullopt)
    {
        if (step_size == 0)
        {
            throw std::invalid_argument{"step_size must be greater than zero"};
        }

        const mockturtle::stopwatch stop{stats.time_total};

        // A step wider than the full signed row range can select only the origin.
        const auto stride = static_cast<int64_t>(std::min<uint64_t>(step_size, uint64_t{1} << 33U));
        const auto axis   = [stride](const int64_t lo, const int64_t hi)
        {
            // Integer division rounds negative coordinates toward zero.
            const auto first = ((lo / stride) + (lo % stride > 0 ? 1 : 0)) * stride;
            const auto count = first > hi ? 0 : ((hi - first) / stride) + 1;
            return std::pair{first, static_cast<uint64_t>(count)};
        };
        const auto [x, width]    = axis(nw_x, se_x);
        const auto [row, height] = axis(nw_row, se_row);
        if (height != 0 && width > std::numeric_limits<std::size_t>::max() / sizeof(lattice_site) / height)
        {
            throw std::length_error("Defect grid exceeds the addressable size");
        }

        const auto               count = static_cast<std::size_t>(width * height);
        utils::progress_reporter progress{params.on_progress, "defect positions", count};
        run_in_parallel(count, progress,
                        [&](const std::size_t i)
                        {
                            const auto column = x + (static_cast<int64_t>(i % width) * stride);
                            const auto y      = row + (static_cast<int64_t>(i / width) * stride);
                            is_defect_influential(spec, site_at_row(static_cast<int32_t>(column), y));
                        });

        log_stats();

        return influence_domain;
    }
    /**
     * Evaluates randomly chosen positions of the scanning area.
     *
     * @param samples Number of positions to evaluate.
     * @param spec The specification, if the influence definition needs one.
     * @return The defect influence domain.
     */
    [[nodiscard]] defect_influence_domain
    random_sampling(const std::size_t                                             samples,
                    const std::optional<std::vector<kitty::dynamic_truth_table>>& spec = std::nullopt)
    {
        const mockturtle::stopwatch stop{stats.time_total};

        const auto positions = sample_positions(samples);

        utils::progress_reporter progress{params.on_progress, "defect positions", positions.size()};

        run_in_parallel(positions.size(), progress,
                        [this, &positions, &spec](const std::size_t i) { is_defect_influential(spec, positions[i]); });

        log_stats();

        return influence_domain;
    }
    /**
     * *QuickTrace*: traces the contour of the influential region around the layout. From a non-influential position
     * at the left edge of the scanning area, the trace moves right until it hits the first influential position and
     * follows the boundary of the influential region clockwise from there.
     *
     * @param samples Number of starting rows to try.
     * @param spec The specification, if the influence definition needs one.
     * @return The defect influence domain.
     */
    [[nodiscard]] defect_influence_domain
    quicktrace(const std::size_t                                             samples,
               const std::optional<std::vector<kitty::dynamic_truth_table>>& spec = std::nullopt)
    {
        const mockturtle::stopwatch stop{stats.time_total};

        const auto next_clockwise_point = [](std::vector<lattice_site>& neighborhood,
                                             const lattice_site&        backtrack) noexcept -> lattice_site
        {
            assert(std::ranges::find(neighborhood, backtrack) != neighborhood.cend() &&
                   "The backtrack point must be part of the neighborhood");

            while (neighborhood.back() != backtrack)
            {
                std::ranges::rotate(neighborhood, neighborhood.begin() + 1);
            }

            return neighborhood.front();
        };

        std::unordered_set<lattice_site> starting_points{};

        // the contour length is not known in advance, so the total stays unknown
        utils::progress_reporter progress{params.on_progress, "contour points"};

        for (std::size_t sample = 0; sample < samples; ++sample)
        {
            utils::check_deadline(params.operational_params.deadline);
            const auto operational_starting_point = find_non_influential_defect_position_at_left_side(spec);

            if (!operational_starting_point.has_value())
            {
                continue;
            }

            if (!starting_points.insert(*operational_starting_point).second)
            {
                continue;
            }

            const auto contour_starting_p =
                find_last_non_influential_defect_position_moving_right(spec, *operational_starting_point);

            if (!contour_starting_p.has_value())
            {
                continue;
            }

            const auto contour_starting_point = *contour_starting_p;

            auto current_contour_point = contour_starting_point;
            auto backtrack_point       = current_contour_point.x == nw_x ?
                                             current_contour_point :
                                             site_at_row(current_contour_point.x - 1, row_of(current_contour_point));

            auto current_neighborhood = moore_neighborhood(current_contour_point);

            if (std::ranges::find(current_neighborhood, backtrack_point) == current_neighborhood.cend())
            {
                continue;
            }

            auto next_point = current_contour_point == backtrack_point ?
                                  current_neighborhood.front() :
                                  next_clockwise_point(current_neighborhood, backtrack_point);

            while (next_point != contour_starting_point)
            {
                const auto status = is_defect_influential(spec, next_point);
                progress.advance();

                if (status == defect_influence_status::INFLUENTIAL)
                {
                    backtrack_point       = current_contour_point;
                    current_contour_point = next_point;
                }
                else
                {
                    backtrack_point = next_point;
                }

                current_neighborhood = moore_neighborhood(current_contour_point);

                if (std::ranges::find(current_neighborhood, backtrack_point) == current_neighborhood.cend())
                {
                    break;
                }

                next_point = next_clockwise_point(current_neighborhood, backtrack_point);
            }
        }

        log_stats();

        return influence_domain;
    }

  private:
    /**
     * The layout to analyze.
     */
    const layout layout_to_analyze;
    /**
     * Parameters.
     */
    const defect_influence_params params;
    /** @brief Synchronizes the first ground-state simulation of the unchanged layout. */
    std::once_flag baseline_once{};
    /** @brief Ground states shared by all candidates in a scan without input patterns. */
    std::vector<charge_distribution> baseline{};
    /**
     * Statistics.
     */
    defect_influence_stats& stats;
    /**
     * Bounds of the scanning area in columns and rows.
     */
    int32_t nw_x{}, se_x{};
    int64_t nw_row{}, se_row{};
    /**
     * The defect influence domain under construction.
     */
    defect_influence_domain influence_domain{};
    /**
     * Random generator for the sampling.
     */
    std::mt19937_64 generator{std::random_device{}()};
    /**
     * Number of simulator invocations.
     */
    std::atomic<std::size_t> num_simulator_invocations{0};
    /**
     * Number of evaluated defect positions.
     */
    std::atomic<std::size_t> num_evaluated_defect_positions{0};
    /**
     * Extends the layout's bounding box by the additional scanning area.
     */
    void determine_scanning_area() noexcept
    {
        const auto [nw, se] = layout_to_analyze.bounding_box();

        constexpr auto min_x   = int64_t{std::numeric_limits<int32_t>::min()};
        constexpr auto max_x   = int64_t{std::numeric_limits<int32_t>::max()};
        constexpr auto min_row = int64_t{2} * std::numeric_limits<int32_t>::min();
        constexpr auto max_row = (int64_t{2} * std::numeric_limits<int32_t>::max()) + 1;

        nw_x   = static_cast<int32_t>(std::clamp(int64_t{nw.x} - params.additional_scanning_area.first, min_x, max_x));
        se_x   = static_cast<int32_t>(std::clamp(int64_t{se.x} + params.additional_scanning_area.first, min_x, max_x));
        nw_row = std::clamp(row_of(nw) - params.additional_scanning_area.second, min_row, max_row);
        se_row = std::clamp(row_of(se) + params.additional_scanning_area.second, min_row, max_row);
    }
    /**
     * Draws positions uniformly without replacement using space proportional to the sample size.
     *
     * @param samples Maximum number of sites to draw.
     * @return Distinct sites within the scanning area.
     */
    [[nodiscard]] std::vector<lattice_site> sample_positions(const std::size_t samples)
    {
        const auto nw     = site_at_row(nw_x, nw_row);
        const auto se     = site_at_row(se_x, se_row);
        const auto width  = static_cast<uint64_t>(int64_t{se_x} - nw_x + 1);
        const auto height = static_cast<uint64_t>(se_row - nw_row + 1);

        // Shuffle dense scans to avoid repeated draws. The full lattice spans 2^65 sites.
        const auto limit = std::vector<lattice_site>{}.max_size();
        if (width <= limit / height && width * height / 2 <= samples)
        {
            auto positions = sites_in_area(nw, se);
            std::ranges::shuffle(positions, generator);
            positions.resize(std::min(samples, positions.size()));
            return positions;
        }

        if (samples > limit)
        {
            throw std::length_error{"Defect sample exceeds the maximum vector size"};
        }

        // Rejecting repeats keeps each draw uniform over the remaining sites.
        std::unordered_set<lattice_site> positions{};
        positions.reserve(samples);
        while (positions.size() < samples)
        {
            utils::check_deadline(params.operational_params.deadline);
            positions.insert(random_site_in_area(nw, se, generator));
        }
        return {positions.cbegin(), positions.cend()};
    }
    /**
     * @brief Runs `fn(i)` for `i` in `[0, n)` on the configured number of threads.
     * Worker exceptions propagate to the caller after the workers finish.
     *
     * @tparam Fn Callable type.
     * @param n Number of indices.
     * @param progress The reporter to advance after each processed index.
     * @param fn The function to run.
     */
    template <typename Fn>
    void run_in_parallel(const std::size_t n, utils::progress_reporter& progress, const Fn& fn) const
    {
        const auto number_of_threads =
            std::max(std::min(std::max(params.number_of_threads, std::size_t{1}), n), std::size_t{1});
        const auto slice_size = (n / number_of_threads) + (n % number_of_threads != 0 ? 1u : 0u);

        std::vector<std::future<void>> threads{};
        threads.reserve(number_of_threads);

        for (std::size_t t = 0; t < number_of_threads; ++t)
        {
            const auto start = t * slice_size;
            const auto end   = std::min(start + slice_size, n);

            if (start >= end)
            {
                break;
            }

            threads.emplace_back(std::async(std::launch::async,
                                            [start, end, &fn, &progress]
                                            {
                                                for (auto i = start; i < end; ++i)
                                                {
                                                    fn(i);
                                                    progress.advance();
                                                }
                                            }));
        }

        for (auto& thread : threads)
        {
            thread.get();
        }
    }
    /**
     * Picks a random row at the left edge of the scanning area and returns it if a defect there is not influential.
     *
     * @param spec The specification.
     * @return The position, or `std::nullopt` if the defect is influential there.
     */
    [[nodiscard]] std::optional<lattice_site> find_non_influential_defect_position_at_left_side(
        const std::optional<std::vector<kitty::dynamic_truth_table>>& spec)
    {
        std::uniform_int_distribution<int64_t> dist{nw_row, se_row};

        const auto starting_point = site_at_row(nw_x, dist(generator));

        if (is_defect_influential(spec, starting_point) == defect_influence_status::NON_INFLUENTIAL)
        {
            return starting_point;
        }

        return std::nullopt;
    }
    /**
     * Determines whether a defect at `defect_cell` influences the layout and records the verdict.
     *
     * @param spec The specification.
     * @param defect_cell The defect position.
     * @return The verdict.
     */
    defect_influence_status is_defect_influential(const std::optional<std::vector<kitty::dynamic_truth_table>>& spec,
                                                  const lattice_site& defect_cell)
    {
        utils::check_deadline(params.operational_params.deadline);
        ++num_evaluated_defect_positions;

        if (const auto op_value = influence_domain.contains(defect_cell); op_value.has_value())
        {
            return std::get<0>(*op_value);
        }

        const auto record = [this, &defect_cell](const defect_influence_status status)
        {
            influence_domain.add_value(defect_cell, {status});
            return status;
        };

        // a new defect cannot sit on an SiDB or replace an existing defect
        if (layout_to_analyze.is_empty() || !layout_to_analyze.is_empty_site(defect_cell) ||
            layout_to_analyze.get_defect(defect_cell).type != model::defect_type::NONE)
        {
            return record(defect_influence_status::NON_INFLUENTIAL);
        }

        if (spec.has_value())
        {
            if (params.influence_def == defect_influence_params::influence_definition::OPERATIONALITY_CHANGE)
            {
                auto lyt_copy = layout_to_analyze;
                lyt_copy.assign_defect(defect_cell, params.defect);

                const auto [status, calls] = logic::is_operational(lyt_copy, *spec, params.operational_params);
                num_simulator_invocations += calls;

                return record(status == logic::operational_status::OPERATIONAL ?
                                  defect_influence_status::NON_INFLUENTIAL :
                                  defect_influence_status::INFLUENTIAL);
            }

            // ground state change for every input pattern; the defect is added by the comparison
            logic::bdl_input_iterator bii{layout_to_analyze, params.operational_params.input_bdl_iterator_params};

            for (auto i = 0u; i < spec->front().num_bits(); ++i, ++bii)
            {
                const auto& pattern = *bii;
                if (pattern.is_empty_site(defect_cell) &&
                    does_defect_influence_groundstate(pattern, defect_cell, ground_states_of(pattern)) ==
                        defect_influence_status::INFLUENTIAL)
                {
                    return record(defect_influence_status::INFLUENTIAL);
                }
            }

            return record(defect_influence_status::NON_INFLUENTIAL);
        }

        if (params.influence_def == defect_influence_params::influence_definition::GROUND_STATE_CHANGE)
        {
            std::call_once(baseline_once, [this] { baseline = ground_states_of(layout_to_analyze); });
            return record(does_defect_influence_groundstate(layout_to_analyze, defect_cell, baseline));
        }

        return record(defect_influence_status::NON_INFLUENTIAL);
    }
    /**
     * @brief Simulates a layout with the scan's physical parameters and shared deadline.
     * @param lyt Layout to simulate.
     * @return Distinct ground states.
     */
    [[nodiscard]] std::vector<charge_distribution> ground_states_of(const layout& lyt)
    {
        const engines::quickexact_params qe_params{.sim_params = params.operational_params.sim_params,
                                                   .base_number_detection =
                                                       engines::quickexact_params::automatic_base_number_detection::OFF,
                                                   .deadline = params.operational_params.deadline};

        ++num_simulator_invocations;
        return engines::quickexact(lyt, qe_params).groundstates();
    }
    /**
     * @brief Compares the ground states with and without a candidate defect.
     * @param lyt_without_candidate Layout before placing the defect.
     * @param defect_pos Unoccupied site for the candidate.
     * @param ground_states Ground states without the candidate.
     * @return Whether the defect changes the ground state.
     */
    [[nodiscard]] defect_influence_status
    does_defect_influence_groundstate(const layout& lyt_without_candidate, const lattice_site& defect_pos,
                                      const std::vector<charge_distribution>& ground_states)
    {
        auto lyt_defect = lyt_without_candidate;
        lyt_defect.assign_defect(defect_pos, params.defect);

        if (params.operational_params.sim_params.base == 2 &&
            analysis::can_positive_charges_occur(lyt_defect, params.operational_params.sim_params))
        {
            return defect_influence_status::INFLUENTIAL;
        }

        const auto ground_states_defect = ground_states_of(lyt_defect);

        if (ground_states.size() != ground_states_defect.size())
        {
            return defect_influence_status::INFLUENTIAL;
        }

        for (const auto& gs_defect : ground_states_defect)
        {
            utils::check_deadline(params.operational_params.deadline);
            if (!std::ranges::any_of(ground_states,
                                     [&gs_defect](const auto& gs) { return gs.same_charge_states(gs_defect); }))
            {
                return defect_influence_status::INFLUENTIAL;
            }
        }

        return defect_influence_status::NON_INFLUENTIAL;
    }
    /**
     * Moves right from a non-influential position until the defect becomes influential.
     *
     * @param spec The specification.
     * @param starting_defect_position The non-influential starting position.
     * @return The last non-influential position before the influential region, or `std::nullopt` if none is hit.
     */
    [[nodiscard]] std::optional<lattice_site> find_last_non_influential_defect_position_moving_right(
        const std::optional<std::vector<kitty::dynamic_truth_table>>& spec,
        const lattice_site&                                           starting_defect_position)
    {
        const auto row = row_of(starting_defect_position);

        auto previous = starting_defect_position;
        auto current  = starting_defect_position;

        for (auto x = starting_defect_position.x;; ++x)
        {
            previous = current;
            current  = site_at_row(x, row);

            if (is_defect_influential(spec, current) != defect_influence_status::NON_INFLUENTIAL)
            {
                return previous;
            }

            if (x == se_x)
            {
                break;
            }
        }

        return std::nullopt;
    }
    /**
     * @brief Writes the counters into the statistics.
     */
    void log_stats() const
    {
        stats.num_simulator_invocations      = num_simulator_invocations.load();
        stats.num_evaluated_defect_positions = num_evaluated_defect_positions.load();

        influence_domain.for_each(
            [this](const auto& defect_pos [[maybe_unused]], const auto& status)
            {
                if (std::get<0>(status) == defect_influence_status::INFLUENTIAL)
                {
                    ++stats.num_influencing_defect_positions;
                }
                else
                {
                    ++stats.num_non_influencing_defect_positions;
                }
            });
        utils::check_deadline(params.operational_params.deadline);
    }
    /**
     * The empty positions in the Moore neighborhood of `c` within the scanning area, in clockwise order starting
     * east.
     *
     * @param c The position.
     * @return The neighbors.
     */
    [[nodiscard]] std::vector<lattice_site> moore_neighborhood(const lattice_site& c) const
    {
        std::vector<lattice_site> neighbors{};
        neighbors.reserve(8);

        const auto x   = c.x;
        const auto row = row_of(c);

        const auto decr_x   = x == nw_x ? x : x - 1;
        const auto incr_x   = x == se_x ? x : x + 1;
        const auto decr_row = (row - 1 >= nw_row) ? row - 1 : row;
        const auto incr_row = (row + 1 <= se_row) ? row + 1 : row;

        const auto add = [this, &neighbors](const int32_t nx, const int64_t nrow)
        {
            if (const auto s = site_at_row(nx, nrow); layout_to_analyze.is_empty_site(s))
            {
                neighbors.push_back(s);
            }
        };

        if (x != incr_x)
        {
            add(incr_x, row);
        }
        if (x != incr_x && row != decr_row)
        {
            add(incr_x, decr_row);
        }
        if (row != decr_row)
        {
            add(x, decr_row);
        }
        if (x != decr_x && row != decr_row)
        {
            add(decr_x, decr_row);
        }
        if (x != decr_x)
        {
            add(decr_x, row);
        }
        if (x != decr_x && row != incr_row)
        {
            add(decr_x, incr_row);
        }
        if (row != incr_row)
        {
            add(x, incr_row);
        }
        if (x != incr_x && row != incr_row)
        {
            add(incr_x, incr_row);
        }

        return neighbors;
    }
};

/**
 * @brief Checks whether the input patterns and gate outputs match the scan specification.
 * @param lyt Layout to scan.
 * @param spec Truth tables for the gate.
 * @param params Scan settings.
 * @throws std::invalid_argument If the specification is empty, inconsistent or incompatible with the layout.
 */
inline void check_defect_specification(const layout& lyt, const std::vector<kitty::dynamic_truth_table>& spec,
                                       const defect_influence_params& params)
{
    logic::detail::check_specification(spec);
    const auto&                     input_params = params.operational_params.input_bdl_iterator_params;
    const logic::bdl_input_iterator inputs{lyt, input_params};
    if (!inputs.is_valid() || inputs.num_input_pairs() == 0 || inputs.num_input_pairs() != spec.front().num_vars())
    {
        throw std::invalid_argument("spec requires one input BDL wire per variable");
    }
    const auto& wires = input_params.bdl_wire_params;
    if (params.influence_def == defect_influence_params::influence_definition::OPERATIONALITY_CHANGE &&
        (logic::detect_bdl_pairs(lyt, dot_tag::OUTPUT, wires.bdl_pairs_params).size() != spec.size() ||
         logic::detect_bdl_wires(lyt, wires, logic::bdl_wire_selection::OUTPUT).size() != spec.size()))
    {
        throw std::invalid_argument("spec requires one truth table per output BDL pair and wire");
    }
}

}  // namespace detail

/**
 * @brief This algorithm uses a grid search to determine the defect influence domain. The grid search is performed
 * by exhaustively sweeping all possible atomic defect positions in x and y dimensions.
 *
 * @param lyt Layout to compute the defect influence domain for.
 * @param spec Expected Boolean function of the layout given as a multi-output truth table.
 * @param step_size The parameter specifying the interval between consecutive defect positions to be evaluated.
 * @param params Defect influence domain computation parameters.
 * @param stats Statistics.
 * @return The defect influence domain of the layout.
 * @throws std::invalid_argument if `step_size` is zero.
 * @throws std::length_error if the number of sampled positions exceeds the addressable size.
 * @throws std::invalid_argument if `spec` is empty, inconsistent or incompatible with the layout.
 * @throws std::invalid_argument if `params.additional_scanning_area` contains a negative value.
 */
[[nodiscard]] inline defect_influence_domain
defect_influence_grid_search(const layout& lyt, const std::vector<kitty::dynamic_truth_table>& spec,
                             const defect_influence_params& params = {}, const std::size_t step_size = 1,
                             defect_influence_stats* stats = nullptr)
{
    defect_influence_stats        st{};
    detail::defect_influence_impl p{lyt, params, st};
    detail::check_defect_specification(lyt, spec, params);

    const auto result = p.grid_search(step_size, std::optional{spec});

    if (stats != nullptr)
    {
        *stats = st;
    }

    return result;
}
/**
 * @brief This algorithm uses a grid search to determine the defect influence domain. The grid search is performed
 * by exhaustively sweeping all possible atomic defect positions in x and y dimensions.
 *
 * Set `params.influence_def` to `GROUND_STATE_CHANGE` to compare ground states without a truth table.
 * With `OPERATIONALITY_CHANGE`, this overload classifies sampled defect positions as non-influential.
 *
 * @param lyt Layout to compute the defect influence domain for.
 * @param step_size The parameter specifying the interval between consecutive defect positions to be evaluated.
 * @param params Defect influence domain computation parameters.
 * @param stats Statistics.
 * @return The defect influence domain of the layout.
 * @throws std::invalid_argument if `step_size` is zero.
 * @throws std::length_error if the number of sampled positions exceeds the addressable size.
 * @throws std::invalid_argument if `params.additional_scanning_area` contains a negative value.
 */
[[nodiscard]] inline defect_influence_domain defect_influence_grid_search(const layout&                  lyt,
                                                                          const defect_influence_params& params    = {},
                                                                          const std::size_t              step_size = 1,
                                                                          defect_influence_stats* stats = nullptr)
{
    defect_influence_stats        st{};
    detail::defect_influence_impl p{lyt, params, st};

    const auto result = p.grid_search(step_size);

    if (stats != nullptr)
    {
        *stats = st;
    }

    return result;
}
/**
 * @brief This algorithm uses random sampling to find a part of the defect influence domain that might not be
 * complete. It samples uniformly without replacement, evaluating every site if `samples` exceeds the number of
 * sites in the scanning area. Sparse scans store only the sampled positions.
 *
 * @param lyt Layout to compute the defect influence domain for.
 * @param spec Expected Boolean function of the layout given as a multi-output truth table.
 * @param samples Maximum number of distinct sites to evaluate.
 * @param params Defect influence domain computation parameters.
 * @param stats Statistics.
 * @return The (partial) defect influence domain of the layout.
 * @throws std::length_error if the sampled positions exceed the maximum vector size.
 * @throws std::invalid_argument if `spec` is empty, inconsistent or incompatible with the layout.
 * @throws std::invalid_argument if `params.additional_scanning_area` contains a negative value.
 */
[[nodiscard]] inline defect_influence_domain
defect_influence_random_sampling(const layout& lyt, const std::vector<kitty::dynamic_truth_table>& spec,
                                 const std::size_t samples, const defect_influence_params& params = {},
                                 defect_influence_stats* stats = nullptr)
{
    defect_influence_stats        st{};
    detail::defect_influence_impl p{lyt, params, st};
    detail::check_defect_specification(lyt, spec, params);

    const auto result = p.random_sampling(samples, std::optional{spec});

    if (stats != nullptr)
    {
        *stats = st;
    }

    return result;
}
/**
 * @brief This algorithm uses random sampling to find a part of the defect influence domain that might not be
 * complete. It samples uniformly without replacement, evaluating every site if `samples` exceeds the number of
 * sites in the scanning area. Sparse scans store only the sampled positions.
 *
 * Set `params.influence_def` to `GROUND_STATE_CHANGE` to compare ground states without a truth table.
 * With `OPERATIONALITY_CHANGE`, this overload classifies sampled defect positions as non-influential.
 *
 * @param lyt Layout to compute the defect influence domain for.
 * @param samples Maximum number of distinct sites to evaluate.
 * @param params Defect influence domain computation parameters.
 * @param stats Statistics.
 * @return The (partial) defect influence domain of the layout.
 * @throws std::length_error if the sampled positions exceed the maximum vector size.
 * @throws std::invalid_argument if `params.additional_scanning_area` contains a negative value.
 */
[[nodiscard]] inline defect_influence_domain
defect_influence_random_sampling(const layout& lyt, const std::size_t samples,
                                 const defect_influence_params& params = {}, defect_influence_stats* stats = nullptr)
{
    defect_influence_stats        st{};
    detail::defect_influence_impl p{lyt, params, st};

    const auto result = p.random_sampling(samples);

    if (stats != nullptr)
    {
        *stats = st;
    }

    return result;
}
/**
 * @brief The *QuickTrace* algorithm which was proposed in \"QuickTrace: An Efficient Contour Tracing Algorithm for
 * Defect Robustness Simulation of Silicon Dangling Bond Logic\" by J. Drewniok, M. Walter, and R. Wille in ISCAS 2025
 * (https://ieeexplore.ieee.org/document/11044082) applies contour tracing to identify the boundary (contour) between
 * influencing and non-influencing defect positions for a given SiDB layout.
 *
 * The algorithm uses a screened Coulomb potential, where the electrostatic interaction weakens
 * as distance increases. If a defect at position `p` causes the SiDB layout to be non-influential, then defects
 * further away from the layout are also likely to have no influence on the layout's functionality or performance.
 * Conversely, defects closer to the layout may cause it to fail. This behavior allows for efficient contour tracing
 * of the transition between influential and non-influential states.
 *
 * The process is as follows:
 * 1. **Initialization**: Randomly select `samples` initial defect positions several nanometers away
 *    from the layout where they are unlikely to influence the layout.
 * 2. **Contour Tracing**: For each position, perform a defect-aware physical simulation to identify adjacent
 *    positions along the x-axis that influence the layout.
 * 3. **Contour Following**: Trace the contour of non-influential positions until the starting point is reached
 * again, thereby closing the contour.
 * 4. **Repetition**: Repeat steps 1-3 for multiple initial heights to identify additional contours, since multiple
 * influential-to-non-influential contours may exist. This process helps to detect all relevant transitions in the
 * layout.
 * This algorithm uses contour tracing to identify the transition between influencing and non-influencing defect
 * positions of the SiDB layout. It starts by searching for defect locations on the left side (bounding_box + additional
 * scanning area). The y-coordinate for these positions is chosen randomly. The number of samples is determined by the
 * `samples` parameter. Then, the algorithm moves each defect position to the right, searching for the last
 * non-influencing defect position.
 *
 * @param lyt Layout to compute the defect influence domain for.
 * @param spec Expected Boolean function of the layout given as a multi-output truth table.
 * @param samples Number of samples to perform.
 * @param params Defect influence domain computation parameters.
 * @param stats Defect influence computation statistics.
 * @return The (partial) defect influence domain of the layout.
 * @throws std::invalid_argument if `spec` is empty, inconsistent or incompatible with the layout.
 * @throws std::invalid_argument if `params.additional_scanning_area` contains a negative value.
 */
[[nodiscard]] inline defect_influence_domain
defect_influence_quicktrace(const layout& lyt, const std::vector<kitty::dynamic_truth_table>& spec,
                            const std::size_t samples, const defect_influence_params& params = {},
                            defect_influence_stats* stats = nullptr)
{
    defect_influence_stats        st{};
    detail::defect_influence_impl p{lyt, params, st};
    detail::check_defect_specification(lyt, spec, params);

    const auto result = p.quicktrace(samples, std::optional{spec});

    if (stats != nullptr)
    {
        *stats = st;
    }

    return result;
}
/**
 * @brief Applies contour tracing to identify the boundary (contour) between influencing and
 * non-influencing defect positions for a given SiDB layout.
 *
 * The algorithm uses a screened Coulomb potential, where the electrostatic interaction weakens
 * as distance increases. If a defect at position `p` causes the SiDB layout to be non-influential, then defects
 * further away from the layout are also likely to have no influence on the layout's functionality or performance.
 * Conversely, defects closer to the layout may cause it to fail. This behavior allows for efficient contour tracing
 * of the transition between influential and non-influential states.
 *
 * The process is as follows:
 * 1. **Initialization**: Randomly select `samples` initial defect positions several nanometers away
 *    from the layout where they are unlikely to influence the layout.
 * 2. **Contour Tracing**: For each position, perform a defect-aware physical simulation to identify adjacent
 *    positions along the x-axis that influence the layout.
 * 3. **Contour Following**: Trace the contour of non-influential positions until the starting point is reached
 * again, thereby closing the contour.
 * 4. **Repetition**: Repeat steps 1-3 for multiple initial heights to identify additional contours, since multiple
 * influential-to-non-influential contours may exist. This process helps to detect all relevant transitions in the
 * layout.
 *
 * Set `params.influence_def` to `GROUND_STATE_CHANGE` to compare ground states without a truth table.
 * With `OPERATIONALITY_CHANGE`, this overload classifies sampled defect positions as non-influential.
 *
 * @param lyt Layout to compute the defect influence domain for.
 * @param samples Number of samples to perform.
 * @param params Defect influence domain computation parameters.
 * @param stats Defect influence computation statistics.
 * @return The (partial) defect influence domain of the layout.
 * @throws std::invalid_argument if `params.additional_scanning_area` contains a negative value.
 */
[[nodiscard]] inline defect_influence_domain defect_influence_quicktrace(const layout& lyt, const std::size_t samples,
                                                                         const defect_influence_params& params = {},
                                                                         defect_influence_stats*        stats = nullptr)
{
    defect_influence_stats        st{};
    detail::defect_influence_impl p{lyt, params, st};

    const auto result = p.quicktrace(samples);

    if (stats != nullptr)
    {
        *stats = st;
    }

    return result;
}

}  // namespace fiction::sidb::simulation::defects
