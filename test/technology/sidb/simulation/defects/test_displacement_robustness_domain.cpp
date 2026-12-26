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
 * @brief Tests for `fiction/technology/sidb/simulation/defects/displacement_robustness_domain.hpp`.
 * @author Jan Drewniok (Drewniok)
 * @author Marcel Walter (marcelwa)
 */

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>
#include <catch2/matchers/catch_matchers_string.hpp>

#include "utils/blueprints/layout_blueprints.hpp"
#include "utils/progress_recorder.hpp"

#include <fiction/synthesis/truth_tables.hpp>
#include <fiction/technology/sidb/layout.hpp>
#include <fiction/technology/sidb/model/defect.hpp>
#include <fiction/technology/sidb/simulation/defects/displacement_robustness_domain.hpp>
#include <fiction/technology/sidb/simulation/logic/is_operational.hpp>
#include <fiction/utils/execution_timeout.hpp>
#include <fiction/utils/math/math_utils.hpp>

#include <kitty/dynamic_truth_table.hpp>

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <limits>
#include <stdexcept>
#include <vector>

using namespace fiction;
using namespace fiction::sidb;
using namespace fiction::sidb::model;
using namespace fiction::sidb::simulation::defects;
using namespace fiction::sidb::simulation::logic;
using namespace fiction::synthesis;
using namespace fiction::utils::math;

namespace
{
void check_identical_information_of_stats_and_domain(const displacement_robustness_domain&       domain,
                                                     const displacement_robustness_domain_stats& stats)
{
    const auto num_operational_layouts = static_cast<std::size_t>(
        std::count_if(domain.operational_values.begin(), domain.operational_values.end(),
                      [](const auto& robust) { return robust.second == operational_status::OPERATIONAL; }));
    const auto num_non_operational_layouts = static_cast<std::size_t>(
        std::count_if(domain.operational_values.begin(), domain.operational_values.end(),
                      [](const auto& robust) { return robust.second == operational_status::NON_OPERATIONAL; }));

    CHECK(num_operational_layouts == stats.num_operational_sidb_displacements);
    CHECK(num_non_operational_layouts == stats.num_non_operational_sidb_displacements);
}

}  // namespace

TEST_CASE("Displacement analysis honors its budget before generating layouts",
          "[displacement-robustness-domain][application-timeout]")
{
    const auto                                  lyt = blueprints::siqad_and_gate();
    const displacement_robustness_domain_params params{.operational_params = {.timeout = 0}};
    displacement_robustness_domain_stats        stats{};
    stats.num_operational_sidb_displacements = 42;
    CHECK_THROWS_AS(determine_displacement_robustness_domain(lyt, {create_and_tt()}, params, &stats),
                    utils::timeout_error);
    CHECK_THROWS_AS(determine_probability_of_fabricating_operational_gate(lyt, {create_and_tt()}, params, 0.1),
                    utils::timeout_error);
    CHECK(stats.num_operational_sidb_displacements == 42);
}

TEST_CASE("Determine the SiDB gate displacement robustness of the Y-shaped SiDB AND gate",
          "[displacement-robustness-domain]")
{
    const auto lyt = blueprints::siqad_and_gate();

    displacement_robustness_domain_params params{
        .analysis_mode = displacement_robustness_domain_params::displacement_analysis_mode::RANDOM,
        .percentage_of_analyzed_displaced_layouts = 0.1,
        .displacement_variations                  = {1, 1},
        .operational_params =
            {.sim_params                = simulation_parameters{2, -0.28},
             .input_bdl_iterator_params = {.bdl_wire_params = {.threshold_bdl_interdistance = 1.5,
                                                               .bdl_pairs_params = {.minimum_distance = 0.2,
                                                                                    .maximum_distance = 2.0}}}},
        .fixed_sidbs  = {{0, 0, 1},
                         {2, 1, 1},
                         {20, 0, 1},
                         {18, 1, 1},
                         {14, 3, 1},
                         {16, 2, 1},
                         {10, 7, 0},
                         {10, 6, 0},
                         {10, 9, 1},
                         {4, 2, 1}},
        .dimer_policy = displacement_robustness_domain_params::dimer_displacement_policy::ALLOW_OTHER_DIMER};

    SECTION("One displacement variation in the x- and y-directions, allow dimer change")
    {
        displacement_robustness_domain_stats stats{};

        const auto robustness_domain = determine_displacement_robustness_domain(
            lyt, std::vector<kitty::dynamic_truth_table>{create_and_tt()}, params, &stats);
        CHECK((stats.num_non_operational_sidb_displacements + stats.num_operational_sidb_displacements) ==
              static_cast<std::size_t>((0.1 * std::pow(9, lyt.num_dots() - params.fixed_sidbs.size())) +
                                       1));  // +1 since the not displaced (aka original layout) is also stored
        CHECK(robustness_domain.operational_values.size() ==
              static_cast<std::size_t>((0.1 * std::pow(9, lyt.num_dots() - params.fixed_sidbs.size())) +
                                       1));  // +1 since the not displaced (aka original layout) is also stored
        check_identical_information_of_stats_and_domain(robustness_domain, stats);
    }

    SECTION("Two displacement variations in the y-direction, disallow dimer change")
    {
        displacement_robustness_domain_stats stats{};
        params.displacement_variations = {0, 2};
        params.dimer_policy = displacement_robustness_domain_params::dimer_displacement_policy::STAY_ON_ORIGINAL_DIMER;
        params.operational_params.input_bdl_iterator_params.bdl_wire_params.bdl_pairs_params.maximum_distance = 3.0;
        params.operational_params.input_bdl_iterator_params.bdl_wire_params.bdl_pairs_params.minimum_distance = 0.2;

        const auto robustness_domain = determine_displacement_robustness_domain(
            lyt, std::vector<kitty::dynamic_truth_table>{create_and_tt()}, params, &stats);
        CHECK((stats.num_non_operational_sidb_displacements + stats.num_operational_sidb_displacements) <
              static_cast<std::size_t>(std::pow(9, lyt.num_dots() - params.fixed_sidbs.size())));
        CHECK(robustness_domain.operational_values.size() <
              static_cast<std::size_t>(std::pow(9, lyt.num_dots() - params.fixed_sidbs.size())));
        check_identical_information_of_stats_and_domain(robustness_domain, stats);
    }

    SECTION("displacement variation exceeds the lattice-site range")
    {
        params.displacement_variations = {std::numeric_limits<uint64_t>::max(), 0};

        CHECK_THROWS_AS(determine_displacement_robustness_domain(
                            lyt, std::vector<kitty::dynamic_truth_table>{create_and_tt()}, params),
                        std::out_of_range);
    }

    SECTION("displaced site exceeds the lattice-site range")
    {
        layout     boundary_lyt{lyt.get_lattice()};
        const auto se       = lyt.bounding_box().second;
        const auto x_offset = int64_t{std::numeric_limits<int32_t>::max()} - se.x;

        lyt.foreach_dot(
            [&lyt, &boundary_lyt, x_offset](const auto& c)
            {
                boundary_lyt.assign_sidb({static_cast<int32_t>(int64_t{c.x} + x_offset), c.y, c.z}, lyt.get_dot_tag(c));
            });

        params.displacement_variations = {1, 0};
        params.fixed_sidbs.clear();

        CHECK_THROWS_AS(determine_displacement_robustness_domain(
                            boundary_lyt, std::vector<kitty::dynamic_truth_table>{create_and_tt()}, params),
                        std::out_of_range);
    }
}

TEST_CASE("Determine the probability of fabricating an operational SiQAD Y-shaped AND gate with a fabrication error "
          "rate (p) of 0.3",
          "[displacement-robustness-domain]")
{
    const auto lyt = blueprints::siqad_and_gate();

    SECTION("only one displacement variation, SiQAD coordinate")
    {
        const displacement_robustness_domain_params params{
            .displacement_variations = {1, 0},
            .operational_params      = {
                .sim_params                = simulation_parameters{2, -0.28},
                .input_bdl_iterator_params = {
                    .bdl_wire_params = {.bdl_pairs_params = {.minimum_distance = 0.2, .maximum_distance = 2.0}}}}};

        const auto result = determine_probability_of_fabricating_operational_gate(
            lyt, std::vector<kitty::dynamic_truth_table>{create_and_tt()}, params, 0.3);
        CHECK_THAT(result, Catch::Matchers::WithinAbs(0.83, 0.1));
    }
}

TEST_CASE("Determine the probability of fabricating an operational Bestagon AND gate with a fabrication error rate (p) "
          "of 0.1",
          "[displacement-robustness-domain]")
{
    const auto lyt = blueprints::bestagon_and_gate();

    SECTION("one displacement variation in x-direction")
    {
        const displacement_robustness_domain_params params{
            .analysis_mode = displacement_robustness_domain_params::displacement_analysis_mode::RANDOM,
            .percentage_of_analyzed_displaced_layouts = 0.1,
            .displacement_variations                  = {1, 0},
            .operational_params                       = {
                .sim_params                = simulation_parameters{2, -0.32},
                .input_bdl_iterator_params = {
                    .bdl_wire_params = {.threshold_bdl_interdistance = 2.5,
                                        .bdl_pairs_params = {.minimum_distance = 0.1, .maximum_distance = 2.0}}}}};

        const auto result = determine_probability_of_fabricating_operational_gate(
            lyt, std::vector<kitty::dynamic_truth_table>{create_and_tt()}, params, 0.1);
        CHECK(result >= -std::numeric_limits<double>::epsilon());
        CHECK(result <= 1.0 + std::numeric_limits<double>::epsilon());
    }
}

TEST_CASE("Determine the probability of fabricating an operational BDL wire with a fabrication error rate (p) of 0.1",
          "[displacement-robustness-domain]")
{
    const auto lyt = blueprints::bdl_wire();

    SECTION("one displacement variation in y-direction")
    {
        const displacement_robustness_domain_params params{
            .analysis_mode           = displacement_robustness_domain_params::displacement_analysis_mode::EXHAUSTIVE,
            .displacement_variations = {0, 1},
            .operational_params =
                {.sim_params                = simulation_parameters{2, -0.32},
                 .input_bdl_iterator_params = {.bdl_wire_params = {.threshold_bdl_interdistance = 3.0,
                                                                   .bdl_pairs_params = {.minimum_distance = 0.2,
                                                                                        .maximum_distance = 2.0}}}},
            .dimer_policy = displacement_robustness_domain_params::dimer_displacement_policy::STAY_ON_ORIGINAL_DIMER};

        // Each SiDB can show a displacement.
        const auto result = determine_probability_of_fabricating_operational_gate(
            lyt, std::vector<kitty::dynamic_truth_table>{create_id_tt()}, params, 1.0);

        displacement_robustness_domain_stats stats{};
        const auto                           result_displacement_domain = determine_displacement_robustness_domain(
            lyt, std::vector<kitty::dynamic_truth_table>{create_id_tt()}, params, &stats);
        CHECK_THAT(static_cast<double>(stats.num_operational_sidb_displacements) /
                       static_cast<double>(stats.num_operational_sidb_displacements +
                                           stats.num_non_operational_sidb_displacements),
                   Catch::Matchers::WithinAbs(result, ERROR_MARGIN));

        CHECK_THAT(result, Catch::Matchers::WithinAbs(0.67578125, ERROR_MARGIN));

        const auto result_20_percent_error = determine_probability_of_fabricating_operational_gate(
            lyt, std::vector<kitty::dynamic_truth_table>{create_id_tt()}, params, 0.2);

        CHECK(result_20_percent_error > result);
    }

    SECTION("one displacement variation in x-direction")
    {
        const displacement_robustness_domain_params params{
            .analysis_mode           = displacement_robustness_domain_params::displacement_analysis_mode::EXHAUSTIVE,
            .displacement_variations = {1, 0},
            .operational_params =
                {.sim_params                = simulation_parameters{2, -0.32},
                 .input_bdl_iterator_params = {.bdl_wire_params = {.bdl_pairs_params = {.minimum_distance = 0.2,
                                                                                        .maximum_distance = 2.0}}}},
            .dimer_policy = displacement_robustness_domain_params::dimer_displacement_policy::STAY_ON_ORIGINAL_DIMER};

        const auto result = determine_probability_of_fabricating_operational_gate(
            lyt, std::vector<kitty::dynamic_truth_table>{create_id_tt()}, params, 0.2);
        CHECK_THAT(result, Catch::Matchers::WithinAbs(0.66666666666666, ERROR_MARGIN));
    }

    SECTION("one displacement variation in x-direction, random sampling")
    {
        const displacement_robustness_domain_params params{
            .displacement_variations = {1, 0},
            .operational_params      = {
                .sim_params                = simulation_parameters{2, -0.32},
                .input_bdl_iterator_params = {
                    .bdl_wire_params = {.bdl_pairs_params = {.minimum_distance = 0.2, .maximum_distance = 2.0}}}}};

        const auto result = determine_probability_of_fabricating_operational_gate(
            lyt, std::vector<kitty::dynamic_truth_table>{create_id_tt()}, params, 0.0);
        CHECK_THAT(result, Catch::Matchers::WithinAbs(1.00, ERROR_MARGIN));
    }

    SECTION("fabrication error rate p = 0.0")
    {
        const displacement_robustness_domain_params params{
            .displacement_variations = {0, 1},
            .operational_params      = {
                .sim_params                = simulation_parameters{2, -0.32},
                .input_bdl_iterator_params = {
                    .bdl_wire_params = {.bdl_pairs_params = {.minimum_distance = 0.2, .maximum_distance = 2.0}}}}};

        const auto result = determine_probability_of_fabricating_operational_gate(
            lyt, std::vector<kitty::dynamic_truth_table>{create_id_tt()}, params, 0.0);
        CHECK_THAT(result, Catch::Matchers::WithinAbs(1.0, ERROR_MARGIN));
    }
}

TEST_CASE("Fabrication error counts include fixed sites but only movable sites can shift",
          "[displacement-robustness-domain]")
{
    const auto                                    lyt = blueprints::bdl_wire();
    const std::vector<kitty::dynamic_truth_table> spec{create_id_tt()};
    displacement_robustness_domain_params         params{
        .displacement_variations = {1, 0},
        .operational_params      = {
            .sim_params                = simulation_parameters{2, -0.32},
            .input_bdl_iterator_params = {
                .bdl_wire_params = {.bdl_pairs_params = {.minimum_distance = 0.2, .maximum_distance = 2.0}}}}};

    lyt.foreach_dot([&params](const auto& site) { params.fixed_sidbs.insert(site); });
    REQUIRE(lyt.num_dots() == 9);

    SECTION("one requested displacement exceeds the movable count")
    {
        CHECK_THROWS_AS(determine_probability_of_fabricating_operational_gate(lyt, spec, params, 0.2),
                        std::invalid_argument);
    }

    SECTION("a positive rate rounding down to zero leaves the gate intact")
    {
        CHECK(determine_probability_of_fabricating_operational_gate(lyt, spec, params, 0.1) == 1.0);
    }

    SECTION("one movable site gives exactly the domain for that site")
    {
        for (const auto& site : lyt.sidbs())
        {
            params.fixed_sidbs.erase(site);
            displacement_robustness_domain_stats stats{};
            const auto domain = determine_displacement_robustness_domain(lyt, spec, params, &stats);
            REQUIRE(domain.operational_values.size() == 3);
            const auto probability = determine_probability_of_fabricating_operational_gate(lyt, spec, params, 0.2);
            CHECK_THAT(probability,
                       Catch::Matchers::WithinAbs(static_cast<double>(stats.num_operational_sidb_displacements) / 3.0,
                                                  ERROR_MARGIN));
            params.fixed_sidbs.insert(site);
        }
    }

    SECTION("only random sampling limits the number of subsets")
    {
        params.fixed_sidbs.clear();
        params.percentage_of_analyzed_displaced_layouts = 0;
        CHECK_THAT(determine_probability_of_fabricating_operational_gate(lyt, spec, params, 0.2),
                   Catch::Matchers::WithinAbs(2.0 / 3.0, ERROR_MARGIN));

        params.analysis_mode = displacement_robustness_domain_params::displacement_analysis_mode::RANDOM;
        const auto trial     = determine_probability_of_fabricating_operational_gate(lyt, spec, params, 0.2);
        CHECK((trial == 0.0 || trial == 1.0));
    }

    SECTION("non-finite fractions cannot determine a sample count")
    {
        params.fixed_sidbs.clear();
        const auto nan = std::numeric_limits<double>::quiet_NaN();
        CHECK_THROWS_AS(determine_probability_of_fabricating_operational_gate(lyt, spec, params, nan),
                        std::invalid_argument);
        params.analysis_mode = displacement_robustness_domain_params::displacement_analysis_mode::RANDOM;
        params.percentage_of_analyzed_displaced_layouts = nan;
        CHECK_THROWS_AS(determine_probability_of_fabricating_operational_gate(lyt, spec, params, 0.2),
                        std::invalid_argument);
    }
}

TEST_CASE("Displaced layouts retain their name and stationary defects", "[displacement-robustness-domain]")
{
    auto lyt = blueprints::bdl_wire();
    lyt.set_layout_name("defective wire");
    lyt.assign_defect({20, 20, 0}, defect{defect_type::SI_VACANCY, -1, 5.6, 5.0});

    const displacement_robustness_domain_params params{.displacement_variations = {0, 0}};
    const auto                                  domain =
        determine_displacement_robustness_domain(lyt, std::vector<kitty::dynamic_truth_table>{create_id_tt()}, params);

    REQUIRE(domain.operational_values.size() == 1);
    const auto& displaced = domain.operational_values.front().first;
    CHECK_THAT(displaced.get_layout_name(), Catch::Matchers::Equals(lyt.get_layout_name()));
    CHECK(displaced.defects() == lyt.defects());
    CHECK(displaced.sidbs() == lyt.sidbs());
}

TEST_CASE("Displacement robustness domain reports progress", "[displacement-robustness-domain]")
{
    const auto lyt = blueprints::siqad_and_gate();

    progress_recorder rec{};

    const displacement_robustness_domain_params params{
        .analysis_mode = displacement_robustness_domain_params::displacement_analysis_mode::RANDOM,
        .percentage_of_analyzed_displaced_layouts = 0.1,
        .displacement_variations                  = {1, 1},
        .operational_params =
            {.sim_params                = simulation_parameters{2, -0.28},
             .input_bdl_iterator_params = {.bdl_wire_params = {.threshold_bdl_interdistance = 1.5,
                                                               .bdl_pairs_params = {.minimum_distance = 0.2,
                                                                                    .maximum_distance = 2.0}}}},
        .fixed_sidbs  = {{0, 0, 1},
                         {2, 1, 1},
                         {20, 0, 1},
                         {18, 1, 1},
                         {14, 3, 1},
                         {16, 2, 1},
                         {10, 7, 0},
                         {10, 6, 0},
                         {10, 9, 1},
                         {4, 2, 1}},
        .dimer_policy = displacement_robustness_domain_params::dimer_displacement_policy::ALLOW_OTHER_DIMER,
        .on_progress  = rec.callback()};

    displacement_robustness_domain_stats stats{};

    const auto robustness_domain = determine_displacement_robustness_domain(
        lyt, std::vector<kitty::dynamic_truth_table>{create_and_tt()}, params, &stats);

    CHECK(rec.is_consistent("displaced layouts"));
    CHECK(rec.final_count("displaced layouts") == robustness_domain.operational_values.size());
}
