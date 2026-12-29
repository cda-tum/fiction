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
 * @brief Tests for `fiction/technology/sidb/simulation/logic/critical_temperature_domain.hpp`.
 * @author Marcel Walter (marcelwa)
 * @author Jan Drewniok (Drewniok)
 */

#include <catch2/catch_message.hpp>
#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>

#include "utils/blueprints/layout_blueprints.hpp"

#include <fiction/synthesis/truth_tables.hpp>
#include <fiction/technology/sidb/lattice.hpp>
#include <fiction/technology/sidb/layout.hpp>
#include <fiction/technology/sidb/model/simulation_parameters.hpp>
#include <fiction/technology/sidb/simulation/domain.hpp>
#include <fiction/technology/sidb/simulation/logic/critical_temperature_domain.hpp>
#include <fiction/technology/sidb/simulation/logic/is_operational.hpp>
#include <fiction/technology/sidb/simulation/logic/operational_domain.hpp>
#include <fiction/utils/execution_timeout.hpp>
#include <fiction/utils/math/math_utils.hpp>

#include <kitty/dynamic_truth_table.hpp>
#include <mockturtle/utils/stopwatch.hpp>

#include <limits>
#include <optional>
#include <stdexcept>
#include <vector>

using namespace fiction;
using namespace fiction::sidb;
using namespace fiction::sidb::model;
using namespace fiction::sidb::simulation;
using namespace fiction::sidb::simulation::logic;
using namespace fiction::synthesis;
using namespace fiction::utils::math;

/**
 * @brief Checks domain dimensions, sweep bounds, the requested operational status, and the matching critical
 * temperature: positive at operational points and zero at non-operational ones.
 * @param ct_domain Critical temperature domain to inspect.
 * @param params Sweep parameters to verify.
 * @param status Optional expected operational status.
 */
static void check_ct_domain_params_and_operational_status(const critical_temperature_domain&       ct_domain,
                                                          const operational_domain_params&         params,
                                                          const std::optional<operational_status>& status)
{
    REQUIRE(params.sweep_dimensions.size() == ct_domain.get_number_of_dimensions());

    for (auto d = 0u; d < params.sweep_dimensions.size(); ++d)
    {
        CAPTURE(d);
        CHECK(ct_domain.get_dimension(d) == params.sweep_dimensions[d].dimension);
        CHECK(params.sweep_dimensions[d].step > 0.0);
    }

    ct_domain.for_each(
        [&](const auto& coord, const auto& op_value)
        {
            CAPTURE(coord.get_parameters());
            REQUIRE(coord.get_parameters().size() == params.sweep_dimensions.size());
            for (auto d = 0u; d < params.sweep_dimensions.size(); ++d)
            {
                const auto& sweep_param = params.sweep_dimensions[d];
                const auto& coord_value = coord.get_parameters()[d];

                CHECK(sweep_param.min <= (coord_value + ERROR_MARGIN));
                CHECK(sweep_param.max >= (coord_value - ERROR_MARGIN));
            }

            if (status.has_value())
            {
                CHECK(std::get<0>(op_value) == *status);
                /** @brief Classification and temperature retrieved at the visited point. */
                const auto value = ct_domain.contains(coord);
                REQUIRE(value.has_value());
                if (*status == operational_status::OPERATIONAL)
                {
                    CHECK(std::get<1>(value.value()) > 0.0);
                }
                else
                {
                    CHECK_THAT(std::get<1>(value.value()), Catch::Matchers::WithinAbs(0.0, 0.00001));
                }
            }
        });
}

TEST_CASE("critical_temperature_domain class member functions", "[critical-temperature-domain]")
{
    critical_temperature_domain ctdom{};

    CHECK(ctdom.empty());
    CHECK(ctdom.get_number_of_dimensions() == 0);
    REQUIRE_THROWS_AS(ctdom.get_dimension(0), std::out_of_range);
    REQUIRE_THROWS_AS(ctdom.get_dimension(1), std::out_of_range);

    ctdom.add_dimension(sweep_parameter::EPSILON_R);
    CHECK(ctdom.get_number_of_dimensions() == 1);
    CHECK(ctdom.get_dimension(0) == sweep_parameter::EPSILON_R);
    REQUIRE_THROWS_AS(ctdom.get_dimension(1), std::out_of_range);

    ctdom = critical_temperature_domain({sweep_parameter::LAMBDA_TF, sweep_parameter::MU_MINUS});
    CHECK(ctdom.get_number_of_dimensions() == 2);
    CHECK(ctdom.get_dimension(0) == sweep_parameter::LAMBDA_TF);
    CHECK(ctdom.get_dimension(1) == sweep_parameter::MU_MINUS);

    ctdom = critical_temperature_domain(
        {sweep_parameter::LAMBDA_TF, sweep_parameter::EPSILON_R, sweep_parameter::MU_MINUS});
    CHECK(ctdom.get_number_of_dimensions() == 3);
    CHECK(ctdom.get_dimension(0) == sweep_parameter::LAMBDA_TF);
    CHECK(ctdom.get_dimension(1) == sweep_parameter::EPSILON_R);
    CHECK(ctdom.get_dimension(2) == sweep_parameter::MU_MINUS);
}

TEST_CASE("Critical temperature domain algorithms reject zero dimensions", "[critical-temperature-domain]")
{
    const layout lat{};  // empty layout

    const operational_domain_params zero_dimensional_params{.sweep_dimensions = {}};

    CHECK_THROWS_AS(critical_temperature_domain_grid_search(lat, std::vector{create_id_tt()}, zero_dimensional_params),
                    std::invalid_argument);
    CHECK_THROWS_AS(
        critical_temperature_domain_random_sampling(lat, std::vector{create_id_tt()}, 0, zero_dimensional_params),
        std::invalid_argument);
}

TEST_CASE("Critical temperature domain algorithms share one budget across parameter points",
          "[critical-temperature-domain][application-timeout]")
{
    const auto                                    lyt = blueprints::siqad_or_gate();
    const std::vector<kitty::dynamic_truth_table> spec{create_or_tt()};
    operational_domain_stats                      stats{};
    stats.num_evaluated_parameter_combinations = 42;
    stats.num_total_parameter_points           = 43;
    const operational_domain_params params{
        .operational_params = {.input_bdl_iterator_params = {.bdl_wire_params = {.threshold_bdl_interdistance = 1.5}},
                               .timeout                   = 0}};

    CHECK_THROWS_AS(critical_temperature_domain_grid_search(lyt, spec, params, &stats), utils::timeout_error);
    CHECK_THROWS_AS(critical_temperature_domain_random_sampling(lyt, spec, 0, params, &stats), utils::timeout_error);
    CHECK_THROWS_AS(critical_temperature_domain_adaptive_sampling(lyt, spec, 0, params, &stats), utils::timeout_error);
    CHECK_THROWS_AS(critical_temperature_domain_flood_fill(lyt, spec, 0, params, &stats), utils::timeout_error);
    CHECK_THROWS_AS(critical_temperature_domain_contour_tracing(lyt, spec, 0, params, &stats), utils::timeout_error);

    CHECK(stats.num_evaluated_parameter_combinations == 42);
    CHECK(stats.num_total_parameter_points == 43);
}

TEST_CASE("SiQAD's AND gate critical temperature domain computation", "[critical-temperature-domain]")
{

    layout lyt{lattice::si_100_2x1(), "AND gate"};

    lyt.assign_sidb({0, 0, 1}, dot_tag::INPUT);
    lyt.assign_sidb({2, 1, 1}, dot_tag::INPUT);

    lyt.assign_sidb({20, 0, 1}, dot_tag::INPUT);
    lyt.assign_sidb({18, 1, 1}, dot_tag::INPUT);

    lyt.assign_sidb({4, 2, 1}, dot_tag::NORMAL);
    lyt.assign_sidb({6, 3, 1}, dot_tag::NORMAL);

    lyt.assign_sidb({14, 3, 1}, dot_tag::NORMAL);
    lyt.assign_sidb({16, 2, 1}, dot_tag::NORMAL);

    lyt.assign_sidb({10, 6, 0}, dot_tag::OUTPUT);
    lyt.assign_sidb({10, 7, 0}, dot_tag::OUTPUT);

    lyt.assign_sidb({10, 9, 1}, dot_tag::NORMAL);

    const auto& lat = lyt;

    simulation_parameters sim_params{};
    sim_params.base     = 2;
    sim_params.mu_minus = -0.28;

    /** @brief A single known operational point in one sweep dimension. */
    const operational_domain_params one_dimensional_params{
        .operational_params = {.sim_params = sim_params},
        .sweep_dimensions   = {{.dimension = sweep_parameter::EPSILON_R, .min = 5.6, .max = 5.6, .step = 0.1}},
        .number_of_threads  = 1};

    SECTION("critical temperature grid search")
    {
        /** @brief Computed one-dimensional critical temperature domain. */
        const auto op_domain =
            critical_temperature_domain_grid_search(lat, std::vector{create_and_tt()}, one_dimensional_params);
        CHECK(op_domain.size() == 1);
        check_ct_domain_params_and_operational_status(op_domain, one_dimensional_params,
                                                      operational_status::OPERATIONAL);
    }
    SECTION("critical temperature random sampling")
    {
        /** @brief Sampled one-dimensional critical temperature domain. */
        const auto op_domain =
            critical_temperature_domain_random_sampling(lat, std::vector{create_and_tt()}, 1, one_dimensional_params);
        CHECK(op_domain.size() == 1);
        check_ct_domain_params_and_operational_status(op_domain, one_dimensional_params,
                                                      operational_status::OPERATIONAL);
    }
}

TEST_CASE("Bestagon AND gate critical temperature domain computation", "[critical-temperature-domain]")
{
    const auto lyt = blueprints::bestagon_and();

    simulation_parameters sim_params{};
    sim_params.base     = 2;
    sim_params.mu_minus = -0.32;

    operational_domain_params op_domain_params{
        .operational_params = {.sim_params = sim_params},
        .sweep_dimensions   = {{.dimension = sweep_parameter::EPSILON_R, .min = 5.6, .max = 5.8, .step = 0.1},
                               {.dimension = sweep_parameter::LAMBDA_TF, .min = 4.9, .max = 5.1, .step = 0.1}}};

    operational_domain_stats op_domain_stats{};

    SECTION("grid_search")
    {
        const auto op_domain = critical_temperature_domain_grid_search(lyt, std::vector{create_and_tt()},
                                                                       op_domain_params, &op_domain_stats);

        // check if the operational domain has the correct size (10 steps in each dimension)
        CHECK(op_domain.size() == 9);

        // for the selected range, all samples should be within the parameters and operational
        check_ct_domain_params_and_operational_status(op_domain, op_domain_params, operational_status::OPERATIONAL);

        CHECK(mockturtle::to_seconds(op_domain_stats.time_total) > 0.0);
        // 9 points with 4 input patterns each: 36 operational checks plus 36 critical temperature simulations
        CHECK(op_domain_stats.num_simulator_invocations == 72);
        CHECK(op_domain_stats.num_evaluated_parameter_combinations == 9);
        CHECK(op_domain_stats.num_operational_parameter_combinations == 9);
        CHECK(op_domain_stats.num_non_operational_parameter_combinations == 0);
        CHECK_THAT(op_domain.minimum_ct(), Catch::Matchers::WithinAbs(54.40, 0.01));
        CHECK_THAT(op_domain.maximum_ct(), Catch::Matchers::WithinAbs(60.21, 0.01));
    }
    SECTION("critical temperature parameters")
    {
        const auto reference =
            critical_temperature_domain_grid_search(lyt, std::vector{create_and_tt()}, op_domain_params);

        SECTION("maximum temperature caps the critical temperature")
        {
            op_domain_params.max_temperature = 50.0;

            const auto op_domain =
                critical_temperature_domain_grid_search(lyt, std::vector{create_and_tt()}, op_domain_params);

            CHECK(op_domain.size() == 9);
            CHECK_THAT(op_domain.minimum_ct(), Catch::Matchers::WithinAbs(50.0, 1e-9));
            CHECK_THAT(op_domain.maximum_ct(), Catch::Matchers::WithinAbs(50.0, 1e-9));
        }
        SECTION("a fractional cap leaves lower thresholds unchanged")
        {
            op_domain_params.max_temperature = 55.005;
            const auto capped =
                critical_temperature_domain_grid_search(lyt, std::vector{create_and_tt()}, op_domain_params);
            CHECK_THAT(capped.minimum_ct(), Catch::Matchers::WithinAbs(reference.minimum_ct(), 1e-9));
            CHECK_THAT(capped.maximum_ct(), Catch::Matchers::WithinAbs(op_domain_params.max_temperature, 1e-9));
        }
        SECTION("a lower confidence level raises the critical temperature")
        {
            op_domain_params.confidence_level = 0.5;

            const auto op_domain =
                critical_temperature_domain_grid_search(lyt, std::vector{create_and_tt()}, op_domain_params);

            CHECK(op_domain.size() == 9);
            op_domain.for_each(
                [&reference](const auto& pp, const auto& value)
                {
                    const auto expected = reference.contains(pp);
                    REQUIRE(expected.has_value());
                    CHECK(std::get<1>(value) > std::get<1>(*expected));
                });
        }
        SECTION("the operational domain sketch is rejected")
        {
            // the sketch's preconditions hold, so only the critical temperature domain functions reject it
            const auto and_gate = blueprints::bestagon_and_gate();
            REQUIRE(and_gate.num_dots_with_tag(dot_tag::LOGIC) > 0);

            auto sketch_params                            = op_domain_params;
            sketch_params.operational_params.op_condition = is_operational_params::operational_condition::REJECT_KINKS;
            sketch_params.operational_params.strategy_to_analyze_operational_status =
                is_operational_params::operational_analysis_strategy::FILTER_ONLY;

            CHECK_NOTHROW(operational_domain_grid_search(and_gate, std::vector{create_and_tt()}, sketch_params));

            const std::vector spec{create_and_tt()};
            CHECK_THROWS_AS(critical_temperature_domain_grid_search(and_gate, spec, sketch_params),
                            std::invalid_argument);
            CHECK_THROWS_AS(critical_temperature_domain_random_sampling(and_gate, spec, 5, sketch_params),
                            std::invalid_argument);
            CHECK_THROWS_AS(critical_temperature_domain_adaptive_sampling(and_gate, spec, 5, sketch_params),
                            std::invalid_argument);
            CHECK_THROWS_AS(critical_temperature_domain_flood_fill(and_gate, spec, 5, sketch_params),
                            std::invalid_argument);
            CHECK_THROWS_AS(critical_temperature_domain_contour_tracing(and_gate, spec, 5, sketch_params),
                            std::invalid_argument);
        }
        SECTION("invalid values are rejected before any simulation")
        {
            for (const auto confidence_level : {0.0, 1.0, -0.5, std::numeric_limits<double>::quiet_NaN()})
            {
                CAPTURE(confidence_level);
                op_domain_params.confidence_level = confidence_level;
                CHECK_THROWS_AS(critical_temperature_domain_grid_search(lyt, std::vector{create_and_tt()},
                                                                        op_domain_params, &op_domain_stats),
                                std::invalid_argument);
            }
            op_domain_params.confidence_level = 0.99;

            for (const auto max_temperature : {-1.0, std::numeric_limits<double>::quiet_NaN()})
            {
                CAPTURE(max_temperature);
                op_domain_params.max_temperature = max_temperature;
                CHECK_THROWS_AS(critical_temperature_domain_random_sampling(lyt, std::vector{create_and_tt()}, 5,
                                                                            op_domain_params, &op_domain_stats),
                                std::invalid_argument);
            }
        }
    }
    SECTION("random_sampling in non-operational regime")
    {
        op_domain_params.sweep_dimensions = {
            {.dimension = sweep_parameter::EPSILON_R, .min = 5.0, .max = 5.2, .step = 0.1},
            {.dimension = sweep_parameter::LAMBDA_TF, .min = 4.9, .max = 5.1, .step = 0.1}};

        const auto op_domain = critical_temperature_domain_random_sampling(lyt, std::vector{create_and_tt()}, 10,
                                                                           op_domain_params, &op_domain_stats);

        // check if the operational domain has the correct size (max 10 steps in each dimension)
        CHECK(op_domain.size() <= 9);

        // for the selected range, all samples should be within the parameters and operational
        check_ct_domain_params_and_operational_status(op_domain, op_domain_params, operational_status::NON_OPERATIONAL);

        CHECK(mockturtle::to_seconds(op_domain_stats.time_total) > 0.0);
        CHECK(op_domain_stats.num_simulator_invocations <= 36);
        CHECK(op_domain_stats.num_evaluated_parameter_combinations <= 9);
        CHECK(op_domain_stats.num_operational_parameter_combinations == 0);
        CHECK(op_domain_stats.num_non_operational_parameter_combinations <= 9);
    }
    SECTION("adaptive_sampling")
    {
        const auto grid = critical_temperature_domain_grid_search(lyt, std::vector{create_and_tt()}, op_domain_params);

        const auto op_domain = critical_temperature_domain_adaptive_sampling(lyt, std::vector{create_and_tt()}, 5,
                                                                             op_domain_params, &op_domain_stats);

        // the budget is spent on distinct grid points
        CHECK(op_domain.size() == 5);
        CHECK(op_domain_stats.num_evaluated_parameter_combinations == 5);

        check_ct_domain_params_and_operational_status(op_domain, op_domain_params, operational_status::OPERATIONAL);

        // every sampled critical temperature matches grid search
        op_domain.for_each(
            [&grid](const auto& pp, const auto& value)
            {
                const auto expected = grid.contains(pp);
                REQUIRE(expected.has_value());
                CHECK_THAT(std::get<1>(value), Catch::Matchers::WithinAbs(std::get<1>(*expected), 1e-9));
            });
    }
    SECTION("flood_fill")
    {
        op_domain_params.sweep_dimensions = {
            {.dimension = sweep_parameter::EPSILON_R, .min = 5.6, .max = 5.8, .step = 0.1},
            {.dimension = sweep_parameter::LAMBDA_TF, .min = 4.9, .max = 5.1, .step = 0.1}};

        const auto op_domain = critical_temperature_domain_flood_fill(lyt, std::vector{create_and_tt()}, 1,
                                                                      op_domain_params, &op_domain_stats);

        // check if the operational domain has the correct size (10 steps in each dimension)
        CHECK(op_domain.size() == 9);

        // for the selected range, all samples should be within the parameters and operational
        check_ct_domain_params_and_operational_status(op_domain, op_domain_params, operational_status::OPERATIONAL);

        CHECK(mockturtle::to_seconds(op_domain_stats.time_total) > 0.0);
        CHECK(op_domain_stats.num_simulator_invocations <= 72);
        CHECK(op_domain_stats.num_evaluated_parameter_combinations <= 9);
        CHECK(op_domain_stats.num_operational_parameter_combinations <= 9);
        CHECK(op_domain_stats.num_non_operational_parameter_combinations == 0);
    }
}

TEST_CASE("Critical temperature domain sweeps reject colliding parameter identities", "[critical-temperature-domain]")
{
    /** @brief Layout whose parameter combinations are evaluated. */
    const layout lyt{blueprints::siqad_and_gate()};
    /** @brief AND specification for the layout. */
    const std::vector spec{create_and_tt()};
    /** @brief Parameters of the sweep under test. */
    const operational_domain_params params{
        .operational_params = {.sim_params = simulation_parameters{2, -0.32}},
        .sweep_dimensions = {{.dimension = sweep_parameter::EPSILON_R, .min = 5.6, .max = 5.6000002, .step = 0.0000001},
                             {.dimension = sweep_parameter::LAMBDA_TF, .min = 5.0, .max = 5.0, .step = 0.1}},
        .number_of_threads = 1};

    CHECK_THROWS_AS(critical_temperature_domain_grid_search(lyt, spec, params), std::invalid_argument);
    CHECK_THROWS_AS(critical_temperature_domain_random_sampling(lyt, spec, 0, params), std::invalid_argument);
    CHECK_THROWS_AS(critical_temperature_domain_adaptive_sampling(lyt, spec, 0, params), std::invalid_argument);
    CHECK_THROWS_AS(critical_temperature_domain_flood_fill(lyt, spec, 0, params), std::invalid_argument);
    CHECK_THROWS_AS(critical_temperature_domain_contour_tracing(lyt, spec, 0, params), std::invalid_argument);
}

TEST_CASE("Critical temperature contour tracing finishes isolated operational points", "[critical-temperature-domain]")
{
    /** @brief Layout whose parameter combinations are evaluated. */
    const layout lyt{blueprints::siqad_and_gate()};
    /** @brief AND specification for the layout. */
    const std::vector spec{create_and_tt()};
    /** @brief Parameters of the sweep under test. */
    const operational_domain_params params{
        .operational_params = {.sim_params = simulation_parameters{2, -0.32}, .timeout = 2000},
        .sweep_dimensions   = {{.dimension = sweep_parameter::MU_MINUS, .min = -1.32, .max = 0.68, .step = 1.0},
                               {.dimension = sweep_parameter::EPSILON_R, .min = 5.6, .max = 5.6, .step = 0.1}},
        .number_of_threads  = 1};
    /** @brief Statistics of the exhaustive reference grid. */
    operational_domain_stats reference_stats{};
    REQUIRE(operational_domain_grid_search(lyt, spec, params, &reference_stats).size() == 3);
    REQUIRE(reference_stats.num_operational_parameter_combinations == 1);

    /** @brief Statistics of the parameter sweep. */
    operational_domain_stats stats{};
    /** @brief Domain returned by the sampling algorithm. */
    const auto domain = critical_temperature_domain_contour_tracing(lyt, spec, 1024, params, &stats);
    CHECK(domain.contains(parameter_point{{-0.32, 5.6}}).has_value());
    CHECK(stats.num_operational_parameter_combinations == 1);
    CHECK(stats.num_evaluated_parameter_combinations == 3);
}

TEST_CASE("Seeded critical temperature domain sampling is reproducible", "[critical-temperature-domain]")
{
    const auto lat  = blueprints::bdl_wire();
    const auto spec = std::vector{create_id_tt()};

    simulation_parameters sim_params{};
    sim_params.base = 2;

    // 16 x 16 grid with 80 operational points
    const operational_domain_params params{
        .operational_params = {.sim_params = sim_params},
        .sweep_dimensions   = {{.dimension = sweep_parameter::EPSILON_R, .min = 0.5, .max = 4.25, .step = 0.25},
                               {.dimension = sweep_parameter::LAMBDA_TF, .min = 0.5, .max = 4.25, .step = 0.25}},
        .number_of_threads  = 4,
        .seed               = 42};

    const auto check_reproducible = [&params](const auto& compute)
    {
        operational_domain_stats first_stats{};
        operational_domain_stats second_stats{};
        const auto               first  = compute(params, &first_stats);
        const auto               second = compute(params, &second_stats);

        REQUIRE(first.size() > 0);
        CHECK(first.size() == second.size());
        CHECK(first_stats.num_evaluated_parameter_combinations == second_stats.num_evaluated_parameter_combinations);
        CHECK(first_stats.num_simulator_invocations == second_stats.num_simulator_invocations);
        first.for_each([&second](const auto& pp, const auto& value) { CHECK(second.contains(pp) == value); });
    };

    SECTION("random sampling")
    {
        check_reproducible([&](const auto& ps, auto* st)
                           { return critical_temperature_domain_random_sampling(lat, spec, 50, ps, st); });
    }
    SECTION("adaptive sampling")
    {
        check_reproducible([&](const auto& ps, auto* st)
                           { return critical_temperature_domain_adaptive_sampling(lat, spec, 50, ps, st); });
    }
    SECTION("flood fill")
    {
        check_reproducible([&](const auto& ps, auto* st)
                           { return critical_temperature_domain_flood_fill(lat, spec, 10, ps, st); });
    }
    SECTION("contour tracing")
    {
        check_reproducible([&](const auto& ps, auto* st)
                           { return critical_temperature_domain_contour_tracing(lat, spec, 10, ps, st); });
    }
}
