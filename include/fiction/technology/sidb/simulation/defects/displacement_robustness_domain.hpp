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
 * @brief Robustness of an SiDB layout against fabrication displacement of its dots.
 * @author Jan Drewniok (Drewniok)
 * @author Marcel Walter (marcelwa)
 * @author Simon Hofmann (simon1hofmann)
 */

#pragma once

#include "fiction/technology/sidb/lattice.hpp"
#include "fiction/technology/sidb/layout.hpp"
#include "fiction/technology/sidb/simulation/logic/is_operational.hpp"
#include "fiction/utils/execution_timeout.hpp"
#include "fiction/utils/math/combination_utils.hpp"
#include "fiction/utils/math/math_utils.hpp"
#include "fiction/utils/progress.hpp"

#include <kitty/dynamic_truth_table.hpp>
#include <mockturtle/utils/stopwatch.hpp>

#include <algorithm>
#include <cassert>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <future>
#include <limits>
#include <mutex>
#include <random>
#include <set>
#include <stdexcept>
#include <thread>
#include <utility>
#include <vector>

namespace fiction::sidb::simulation::defects
{

/**
 * The displacement robustness domain of an SiDB gate: every analyzed displaced layout together with its
 * operational status.
 */
struct displacement_robustness_domain
{
    /**
     * The displaced layouts and their operational status.
     * Empty by default.
     */
    std::vector<std::pair<layout, logic::operational_status>> operational_values{};
};

/**
 * Parameters of the displacement robustness analysis.
 */
struct displacement_robustness_domain_params
{
    /**
     * Whether every displaced layout is analyzed or only a random share.
     */
    enum class displacement_analysis_mode : uint8_t
    {
        /**
         * All displaced layouts are analyzed.
         */
        EXHAUSTIVE,
        /**
         * A random share of the displaced layouts is analyzed.
         */
        RANDOM,
    };
    /**
     * Whether a row displacement may cross a dimer boundary. The policy does not limit column shifts.
     */
    enum class dimer_displacement_policy : uint8_t
    {
        /**
         * Limit row shifts to the two rows of the original dimer.
         */
        STAY_ON_ORIGINAL_DIMER,
        /**
         * The SiDB may be displaced across dimers.
         */
        ALLOW_OTHER_DIMER
    };
    /**
     * The analysis mode.
     */
    displacement_analysis_mode analysis_mode{displacement_analysis_mode::EXHAUSTIVE};
    /**
     * Fraction of combinations to sample in `RANDOM` mode, between 0 and 1 inclusive. At least one combination
     * is tried when available. Combinations with colliding SiDBs are discarded after sampling.
     */
    double percentage_of_analyzed_displaced_layouts{1.0};
    /**
     * Maximum displacement in columns and single-SiDB rows (`2 * y + z`). Displaced sites must remain representable.
     */
    std::pair<uint64_t, uint64_t> displacement_variations = {1, 0};
    /**
     * Operational parameters. Their timeout bounds the entire displacement analysis across all layouts and workers.
     * Finite budgets reject ClusterComplete and throw `utils::timeout_error` on expiration.
     */
    logic::is_operational_params operational_params{};
    /**
     * SiDBs that are not displaced.
     */
    std::set<lattice_site> fixed_sidbs{};
    /**
     * The dimer policy.
     */
    dimer_displacement_policy dimer_policy{dimer_displacement_policy::STAY_ON_ORIGINAL_DIMER};
    /**
     * Number of threads to use.
     */
    std::size_t number_of_threads{std::max(std::size_t{std::thread::hardware_concurrency()}, std::size_t{1})};
    /**
     * Callback that receives the number of analyzed displaced layouts.
     */
    utils::progress_callback on_progress{};
};

/**
 * Counts displaced layouts by the verdict of the selected operational strategy and kink policy.
 * When filtering applies, `FILTER_ONLY` skips simulation and can yield false positives. Kink rejection can
 * classify a layout as non-operational even when its outputs match the specification.
 */
struct displacement_robustness_domain_stats
{
    /**
     * Total runtime.
     * Defaults to zero.
     */
    mockturtle::stopwatch<>::duration time_total{0};
    /**
     * Number of operational displaced layouts.
     * Defaults to 0.
     */
    std::size_t num_operational_sidb_displacements{0};
    /**
     * Number of non-operational displaced layouts.
     * Defaults to 0.
     */
    std::size_t num_non_operational_sidb_displacements{0};
};

namespace detail
{

/**
 * Implementation of the displacement robustness analysis. Displacements are measured in columns and rows
 * (`2y + z`), so a displacement of one row moves an SiDB to the other site of its dimer.
 *
 */
class displacement_robustness_domain_impl
{
  public:
    /**
     * Constructor.
     *
     * @param lyt The operational gate layout.
     * @param spec The Boolean function(s) it implements.
     * @param ps Parameters.
     * @param st Statistics.
     */
    // NOLINTBEGIN(modernize-pass-by-value): Passing the large stored snapshot by value adds a copy.
    displacement_robustness_domain_impl(const layout& lyt, const std::vector<kitty::dynamic_truth_table>& spec,
                                        const displacement_robustness_domain_params& ps,
                                        displacement_robustness_domain_stats&        st) :
            layout_to_analyze{lyt},
            params{logic::detail::checked_parameters(ps)},
            stats{st},
            truth_table{spec},
            generator(rd())
    {
        constexpr auto max_column_displacement = uint64_t{std::numeric_limits<uint32_t>::max()};
        constexpr auto max_row_displacement    = (uint64_t{2} * max_column_displacement) + 1;

        if (params.displacement_variations.first > max_column_displacement ||
            params.displacement_variations.second > max_row_displacement)
        {
            throw std::out_of_range{"displacement variation exceeds the lattice-site range"};
        }

        assert((logic::is_operational(layout_to_analyze, truth_table, params.operational_params).first ==
                logic::operational_status::OPERATIONAL) &&
               "The given layout is not a valid SiDB layout for the given Boolean function");

        if (params.analysis_mode == displacement_robustness_domain_params::displacement_analysis_mode::RANDOM &&
            (!std::isfinite(params.percentage_of_analyzed_displaced_layouts) ||
             params.percentage_of_analyzed_displaced_layouts < 0.0 ||
             params.percentage_of_analyzed_displaced_layouts > 1.0))
        {
            throw std::invalid_argument{"percentage_of_analyzed_displaced_layouts must be between 0 and 1"};
        }

        sidbs_of_the_original_layout.reserve(layout_to_analyze.num_dots());
        layout_to_analyze.foreach_dot([this](const auto& c) { sidbs_of_the_original_layout.push_back(c); });
    }
    // NOLINTEND(modernize-pass-by-value)
    /**
     * Generates the displaced layouts and checks each for operability.
     *
     * @return The displacement robustness domain.
     */
    displacement_robustness_domain determine_robustness_domain()
    {
        utils::check_deadline(params.operational_params.deadline);
        const mockturtle::stopwatch stop{stats.time_total};

        all_possible_sidb_displacements = calculate_all_possible_displacements_for_each_sidb();

        auto layouts = generate_valid_displaced_sidb_layouts();

        if (layouts.empty())
        {
            return displacement_robustness_domain{};
        }

        std::ranges::shuffle(layouts, generator);

        displacement_robustness_domain domain{};
        std::mutex                     mutex{};

        utils::progress_reporter progress{params.on_progress, "displaced layouts", layouts.size()};

        const auto check_operational_status = [this, &mutex, &domain, &progress](const layout& lyt)
        {
            const auto op_status = logic::is_operational(lyt, truth_table, params.operational_params);

            {
                const std::scoped_lock lock{mutex};
                update_displacement_robustness_domain(domain, lyt, op_status.first);
            }

            progress.advance();
        };

        const std::size_t requested_threads = std::max(params.number_of_threads, std::size_t{1});
        const std::size_t num_threads       = std::max(std::min(requested_threads, layouts.size()), std::size_t{1});
        const auto        slice_size        = (layouts.size() + num_threads - 1) / num_threads;

        // launch threads, each with its own slice of random step points
        std::vector<std::future<void>> threads{};
        threads.reserve(num_threads);

        for (std::size_t i = 0; i < num_threads; ++i)
        {
            const auto start = i * slice_size;
            const auto end   = std::min(start + slice_size, layouts.size());

            if (start >= end)
            {
                break;
            }

            threads.emplace_back(std::async(std::launch::async,
                                            [start, end, &layouts, &check_operational_status]
                                            {
                                                for (auto it = layouts.cbegin() + static_cast<int64_t>(start);
                                                     it != layouts.cbegin() + static_cast<int64_t>(end); ++it)
                                                {
                                                    check_operational_status(*it);
                                                }
                                            }));
        }

        for (auto& thread : threads)
        {
            thread.get();
        }

        return domain;
    }
    /**
     * Estimates the probability that a fabricated gate is operational when a share of its SiDBs is displaced.
     *
     * @param fabrication_error_rate Fraction of all SiDBs selected for displacement.
     * @return Fraction of collision-free trials classified as operational.
     * @throws std::invalid_argument If the rate is non-finite or requires more movable sites than available.
     * @throws std::domain_error If every sampled displacement causes a collision.
     */
    [[nodiscard]] double determine_probability_of_fabricating_operational_gate(const double fabrication_error_rate)
    {
        utils::check_deadline(params.operational_params.deadline);
        if (!std::isfinite(fabrication_error_rate))
        {
            throw std::invalid_argument{"fabrication_error_rate must be finite"};
        }

        const auto number_of_displaced_sidbs = static_cast<std::size_t>(
            static_cast<double>(sidbs_of_the_original_layout.size()) * std::clamp(fabrication_error_rate, 0.0, 1.0));
        if (number_of_displaced_sidbs == 0)
        {
            return 1.0;
        }

        auto movable_sites = sidbs_of_the_original_layout;
        std::erase_if(movable_sites, [this](const auto& site) { return params.fixed_sidbs.contains(site); });
        if (number_of_displaced_sidbs > movable_sites.size())
        {
            throw std::invalid_argument{"fabrication error rate requires more movable SiDBs than available"};
        }

        auto combinations = utils::math::determine_all_combinations_of_distributing_k_entities_on_n_positions(
            number_of_displaced_sidbs, movable_sites.size(), params.operational_params.deadline);
        if (params.analysis_mode == displacement_robustness_domain_params::displacement_analysis_mode::RANDOM)
        {
            std::ranges::shuffle(combinations, generator);
            combinations.resize(
                std::max(std::size_t{1}, static_cast<std::size_t>(static_cast<double>(combinations.size()) *
                                                                  params.percentage_of_analyzed_displaced_layouts)));
        }

        params.fixed_sidbs.insert(movable_sites.cbegin(), movable_sites.cend());
        for (const auto& displaced_indices : combinations)
        {
            for (const auto i : displaced_indices)
            {
                params.fixed_sidbs.erase(movable_sites[i]);
            }

            static_cast<void>(determine_robustness_domain());

            for (const auto i : displaced_indices)
            {
                params.fixed_sidbs.insert(movable_sites[i]);
            }
        }

        const auto total = stats.num_non_operational_sidb_displacements + stats.num_operational_sidb_displacements;
        if (total == 0)
        {
            throw std::domain_error{"no collision-free displacement was sampled"};
        }
        return static_cast<double>(stats.num_operational_sidb_displacements) / static_cast<double>(total);
    }

  private:
    /**
     * The gate layout.
     */
    const layout& layout_to_analyze;
    /**
     * Parameters.
     */
    displacement_robustness_domain_params params;
    /**
     * Statistics.
     */
    displacement_robustness_domain_stats& stats;
    /**
     * The possible positions of every SiDB.
     */
    std::vector<std::vector<lattice_site>> all_possible_sidb_displacements{};
    /**
     * The SiDBs of the original layout.
     */
    std::vector<lattice_site> sidbs_of_the_original_layout{};
    /**
     * The Boolean function(s).
     */
    const std::vector<kitty::dynamic_truth_table> truth_table;
    /**
     * Seed source.
     */
    std::random_device rd{};
    /**
     * Random generator for shuffling.
     */
    std::mt19937 generator;
    /**
     * Determines the possible positions of every SiDB: the fixed ones stay, the others may move by up to the
     * displacement variations in columns and rows, or stay on their dimer.
     *
     * @return One position list per SiDB.
     */
    [[nodiscard]] std::vector<std::vector<lattice_site>> calculate_all_possible_displacements_for_each_sidb()
    {
        std::vector<std::vector<lattice_site>> all{};
        all.reserve(layout_to_analyze.num_dots());

        const auto dx = static_cast<int64_t>(params.displacement_variations.first);
        const auto dy = static_cast<int64_t>(params.displacement_variations.second);

        layout_to_analyze.foreach_dot(
            [&](const auto& c)
            {
                if (params.fixed_sidbs.contains(c))
                {
                    all.push_back({c});
                    return;
                }

                const auto row = row_of(c);

                const auto min_x   = int64_t{c.x} - dx;
                const auto max_x   = int64_t{c.x} + dx;
                auto       min_row = row - dy;
                auto       max_row = row + dy;

                if (params.dimer_policy ==
                        displacement_robustness_domain_params::dimer_displacement_policy::STAY_ON_ORIGINAL_DIMER &&
                    dy > 0)
                {
                    min_row = int64_t{2} * c.y;
                    max_row = (int64_t{2} * c.y) + 1;
                }

                constexpr auto min_lattice_row = int64_t{2} * std::numeric_limits<int32_t>::min();
                constexpr auto max_lattice_row = (int64_t{2} * std::numeric_limits<int32_t>::max()) + 1;

                if (!std::in_range<int32_t>(min_x) || !std::in_range<int32_t>(max_x) || min_row < min_lattice_row ||
                    max_row > max_lattice_row)
                {
                    throw std::out_of_range{"displaced SiDB exceeds the lattice-site range"};
                }

                all.push_back(sites_in_area(site_at_row(static_cast<int32_t>(min_x), min_row),
                                            site_at_row(static_cast<int32_t>(max_x), max_row)));
            });

        return all;
    }
    /**
     * Combines the position lists into displaced layouts; combinations in which two SiDBs collide are dropped.
     *
     * @return The displaced layouts.
     */
    [[nodiscard]] std::vector<layout> generate_valid_displaced_sidb_layouts()
    {
        auto combinations = utils::math::cartesian_combinations(all_possible_sidb_displacements);
        utils::check_deadline(params.operational_params.deadline);
        std::ranges::shuffle(combinations, generator);

        std::vector<layout> layouts{};
        layouts.reserve(combinations.size());

        std::size_t num_generated = 0;
        auto        max_generated = combinations.size();

        if (params.analysis_mode == displacement_robustness_domain_params::displacement_analysis_mode::RANDOM)
        {
            max_generated =
                std::max(std::size_t{1},
                         static_cast<std::size_t>(static_cast<double>(combinations.size()) *
                                                  std::min(params.percentage_of_analyzed_displaced_layouts, 1.0)));
        }

        for (const auto& dot_displacements : combinations)
        {
            utils::check_deadline(params.operational_params.deadline);
            if (num_generated >= max_generated)
            {
                break;
            }

            layout displaced{layout_to_analyze.get_lattice(), layout_to_analyze.get_layout_name()};
            for (const auto& [site, d] : layout_to_analyze.defects())
            {
                displaced.assign_defect(site, d);
            }

            for (std::size_t i = 0; i < dot_displacements.size(); ++i)
            {
                displaced.assign_sidb(dot_displacements[i],
                                      layout_to_analyze.get_dot_tag(sidbs_of_the_original_layout[i]));
            }

            if (displaced.num_dots() == layout_to_analyze.num_dots())
            {
                layouts.push_back(std::move(displaced));
            }

            ++num_generated;
        }

        return layouts;
    }
    /**
     * Records a verdict.
     *
     * @param domain The domain to extend.
     * @param lyt The displaced layout.
     * @param status Its operational status.
     */
    void update_displacement_robustness_domain(displacement_robustness_domain& domain, const layout& lyt,
                                               const logic::operational_status status)
    {
        domain.operational_values.emplace_back(lyt, status);

        if (status == logic::operational_status::OPERATIONAL)
        {
            ++stats.num_operational_sidb_displacements;
        }
        else
        {
            ++stats.num_non_operational_sidb_displacements;
        }
    }
};

}  // namespace detail

/**
 * @brief During fabrication, SiDBs may not align precisely with their intended atomic positions, resulting in
 * displacement. This means that an SiDB is fabricated close to the desired one, typically one or a few H-Si positions
 * away. Consequently, depending on the fabrication speed, a certain number of SiDBs may experience displacement.
 *
 * This function determines the operational status of all possible displacements of the SiDBs of the given SiDB layout,
 * based on the provided truth table specification and displacement robustness computation parameters.
 * The number of displacements grows exponentially with the number of SiDBs. For small layouts, all displacements
 * can be analyzed. For larger layouts, random sampling can be applied, controllable by the `analysis_mode` and
 * `percentage_of_analyzed_displaced_layouts` in `params`.
 *
 * Displaced layouts retain the layout name and the defects at their original positions.
 *
 * @param lyt The SiDB layout which is analyzed.
 * @param spec Vector of truth table specifications.
 * @param params Parameters for the displacement robustness computation.
 * @param stats Statistics related to the displacement robustness computation.
 * @return The displacement robustness domain of the SiDB layout.
 * @throws std::invalid_argument if the sampling fraction in `RANDOM` mode is outside [0, 1] or non-finite.
 * @throws std::out_of_range if a displacement exceeds the lattice-site range.
 */
[[nodiscard]] inline displacement_robustness_domain
determine_displacement_robustness_domain(const layout& lyt, const std::vector<kitty::dynamic_truth_table>& spec,
                                         const displacement_robustness_domain_params& params = {},
                                         displacement_robustness_domain_stats*        stats  = nullptr)
{
    displacement_robustness_domain_stats        st{};
    detail::displacement_robustness_domain_impl p{lyt, spec, params, st};

    const auto result = p.determine_robustness_domain();

    if (stats != nullptr)
    {
        *stats = st;
    }

    return result;
}
/**
 * @brief During fabrication, SiDBs may not align precisely with their intended atomic positions, resulting in
 * displacement. This means that an SiDB is fabricated close to the desired one, typically one or a few H-Si positions
 * away. The percentage of displaced SiDBs depends on the fabrication speed. Therefore, SiDB layouts with high
 * displacement tolerance are preferred to speed up the fabrication process.
 *
 * The number of SiDBs selected for displacement is the fabrication error rate clamped to [0, 1], multiplied by
 * the total number of SiDBs and rounded down. Fixed sites count toward the total but cannot be selected.
 * A count of zero leaves the original operational gate unchanged and returns 1.
 *
 * By default every eligible subset and every combination of positions, including the original positions, is
 * considered. In `RANDOM` mode the sampling fraction applies first to subsets and then to position combinations
 * within each sampled subset. Each stage tries at least one combination. Collisions are discarded after sampling.
 *
 * @param lyt The SiDB layout which is analyzed.
 * @param spec Vector of truth table specifications.
 * @param params Parameters for the displacement robustness computation.
 * @param fabrication_error_rate Fraction of all SiDBs selected for displacement. Defaults to 1.
 * @return Fraction of collision-free trials classified as operational.
 * @throws std::invalid_argument if the rate is non-finite, the requested count exceeds the number of movable
 * SiDBs, or the sampling fraction in `RANDOM` mode is outside [0, 1] or non-finite.
 * @throws std::domain_error if every sampled displacement causes a collision.
 * @throws std::out_of_range if a displacement exceeds the lattice-site range.
 */
[[nodiscard]] inline double determine_probability_of_fabricating_operational_gate(
    const layout& lyt, const std::vector<kitty::dynamic_truth_table>& spec,
    const displacement_robustness_domain_params& params = {}, const double fabrication_error_rate = 1.0)
{
    displacement_robustness_domain_stats        st{};
    detail::displacement_robustness_domain_impl p{lyt, spec, params, st};

    return p.determine_probability_of_fabricating_operational_gate(fabrication_error_rate);
}

}  // namespace fiction::sidb::simulation::defects
