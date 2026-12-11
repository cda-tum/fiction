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
 * @brief Tests for `fiction/technology/sidb/simulation/logic/operational_domain.hpp`.
 * @author Marcel Walter (marcelwa)
 * @author Jan Drewniok (Drewniok)
 */

#include <catch2/catch_message.hpp>
#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>
#include <catch2/matchers/catch_matchers.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>

#include "utils/blueprints/layout_blueprints.hpp"
#include "utils/progress_recorder.hpp"

#include <fiction/synthesis/truth_tables.hpp>
#include <fiction/technology/sidb/lattice.hpp>
#include <fiction/technology/sidb/layout.hpp>
#include <fiction/technology/sidb/model/defect.hpp>
#include <fiction/technology/sidb/model/simulation_parameters.hpp>
#include <fiction/technology/sidb/simulation/domain.hpp>
#include <fiction/technology/sidb/simulation/engine.hpp>
#include <fiction/technology/sidb/simulation/logic/detect_bdl_wires.hpp>
#include <fiction/technology/sidb/simulation/logic/is_operational.hpp>
#include <fiction/technology/sidb/simulation/logic/operational_domain.hpp>
#include <fiction/utils/execution_timeout.hpp>
#include <fiction/utils/math/math_utils.hpp>

#include <kitty/dynamic_truth_table.hpp>
#include <mockturtle/utils/stopwatch.hpp>

#include <algorithm>
#include <array>
#include <barrier>
#include <chrono>
#include <cmath>
#include <cstddef>
#include <functional>
#include <future>
#include <limits>
#include <new>
#include <optional>
#include <stdexcept>
#include <string_view>
#include <thread>
#include <tuple>
#include <type_traits>
#include <unordered_set>
#include <utility>
#include <vector>

using namespace fiction;
using namespace fiction::sidb;
using namespace fiction::sidb::model;
using namespace fiction::sidb::simulation;
using namespace fiction::sidb::simulation::logic;
using namespace fiction::synthesis;
using namespace fiction::utils::math;

TEST_CASE("Nearest sampled non-operational point", "[operational-domain]")
{
    operational_domain    domain{{sweep_parameter::LAMBDA_TF, sweep_parameter::MU_MINUS, sweep_parameter::EPSILON_R}};
    const parameter_point target{{1.0, -0.5, 5.0}};
    CHECK_FALSE(domain.nearest_non_operational(target).has_value());
    domain.add_value(target, {operational_status::OPERATIONAL});
    CHECK_FALSE(domain.nearest_non_operational(target).has_value());

    const auto nearest_to = [&domain](const parameter_point& point)
    {
        if (const auto sample = domain.nearest_non_operational(point); sample.has_value())
        {
            return *sample;
        }
        throw std::runtime_error{"Expected a sampled non-operational point"};
    };

    SECTION("All coordinates affect distance and lexicographic ties")
    {
        const parameter_point expected{{0.0, -2.5, 7.0}};
        domain.add_value(parameter_point{{1.0, -0.5, 10.0}}, {operational_status::NON_OPERATIONAL});
        domain.add_value(parameter_point{{0.0, 1.5, 3.0}}, {operational_status::NON_OPERATIONAL});
        domain.add_value(expected, {operational_status::NON_OPERATIONAL});

        const auto nearest = nearest_to(target);
        CHECK(nearest.point.get_parameters() == expected.get_parameters());
        CHECK(nearest.displacement == std::vector<double>{-1.0, -2.0, 2.0});
        CHECK(nearest.distance == 3.0);
        const auto exact = nearest_to(expected);
        CHECK(exact.distance == 0.0);
    }

    SECTION("Permuting equal-length displacements preserves the lexicographic tie")
    {
        const parameter_point expected{{2.0, 0.5, 10.0}};
        domain.add_value(expected, {operational_status::NON_OPERATIONAL});
        domain.add_value(parameter_point{{6.0, 0.5, 6.0}}, {operational_status::NON_OPERATIONAL});
        const auto nearest = nearest_to(target);
        CHECK(nearest.point.get_parameters() == expected.get_parameters());
    }

    SECTION("One ULP of distance takes precedence over coordinate ordering")
    {
        const parameter_point expected{{2.0, -0.5, 5.0}};
        domain.add_value(expected, {operational_status::NON_OPERATIONAL});
        domain.add_value(parameter_point{{-std::numeric_limits<double>::epsilon(), -0.5, 5.0}},
                         {operational_status::NON_OPERATIONAL});
        CHECK(nearest_to(target).point.get_parameters() == expected.get_parameters());
    }

    SECTION("Targets and stored samples must supply a finite coordinate on each axis")
    {
        const auto invalid =
            GENERATE(parameter_point{{1.0, 2.0}}, parameter_point{{1.0, std::numeric_limits<double>::infinity(), 2.0}});
        CHECK_THROWS_AS(domain.nearest_non_operational(invalid), std::invalid_argument);
        domain.add_value(invalid, {operational_status::OPERATIONAL});
        CHECK_THROWS_AS(domain.nearest_non_operational(target), std::invalid_argument);
    }

    SECTION("Large distances retain their ordering")
    {
        domain.add_value(parameter_point{{-2e200, -0.5, 5.0}}, {operational_status::NON_OPERATIONAL});
        domain.add_value(parameter_point{{1e200, -0.5, 5.0}}, {operational_status::NON_OPERATIONAL});
        const auto nearest = nearest_to(target);
        CHECK(nearest.distance == 1e200);
    }

    SECTION("Unrepresentable nearest distance raises an error")
    {
        const auto maximum = std::numeric_limits<double>::max();
        domain.add_value(parameter_point{{maximum, maximum, 0.0}}, {operational_status::NON_OPERATIONAL});
        CHECK_THROWS_AS(domain.nearest_non_operational(target), std::overflow_error);
        domain.add_value(parameter_point{{1.0, -0.5, 6.0}}, {operational_status::NON_OPERATIONAL});
        const auto nearest = nearest_to(target);
        CHECK(nearest.distance == 1.0);
    }
}

TEST_CASE("Sample an operational domain slice in axis order", "[operational-domain]")
{
    operational_domain domain{{sweep_parameter::EPSILON_R, sweep_parameter::LAMBDA_TF, sweep_parameter::MU_MINUS}};
    domain.add_value(parameter_point{{1.0, 3.0, -0.3}}, {operational_status::OPERATIONAL});
    domain.add_value(parameter_point{{2.0, 4.0, -0.3}}, {operational_status::NON_OPERATIONAL});
    domain.add_value(parameter_point{{1.0, 4.0, -0.2}}, {operational_status::OPERATIONAL});

    const std::vector<std::vector<std::optional<operational_status>>> expected{
        {std::nullopt, operational_status::NON_OPERATIONAL, std::nullopt},
        {operational_status::OPERATIONAL, std::nullopt, operational_status::OPERATIONAL}};
    CHECK(domain.sample_status_grid({1.0, 2.0, 1.0}, {4.0, 3.0}, {-0.3}) == expected);
    CHECK_THROWS_AS(domain.sample_status_grid({1.0}, {3.0}, {}), std::invalid_argument);
}

/** @brief Tests whether mapped values can form a simulation domain. @tparam Mapped Value types. */
template <typename... Mapped>
concept domain_values = requires { typename domain<int, Mapped...>; };

static_assert(domain_values<double>);
static_assert(!domain_values<>);

/**
 * @brief Checks domain dimensions, sweep bounds, and the requested operational status.
 * @tparam OpDomain Operational or critical-temperature domain type.
 * @param op_domain Domain to inspect.
 * @param params Sweep parameters to verify.
 * @param status Optional expected operational status.
 */
template <typename OpDomain>
static void check_op_domain_params_and_operational_status(const OpDomain&                          op_domain,
                                                          const operational_domain_params&         params,
                                                          const std::optional<operational_status>& status)
{
    REQUIRE(params.sweep_dimensions.size() == op_domain.get_number_of_dimensions());

    for (auto d = 0u; d < params.sweep_dimensions.size(); ++d)
    {
        CAPTURE(d);
        CHECK(op_domain.get_dimension(d) == params.sweep_dimensions[d].dimension);
        CHECK(params.sweep_dimensions[d].step > 0.0);
    }

    op_domain.for_each(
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
                if constexpr (std::is_same_v<OpDomain, critical_temperature_domain>)
                {
                    /** @brief Classification and temperature retrieved at the visited point. */
                    const auto value = op_domain.contains(coord);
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
            }
        });
}

TEST_CASE("Test parameter point", "[operational-domain]")
{
    // Test default constructor
    const parameter_point p_default;
    REQUIRE(p_default.get_parameters().empty());

    // Test parameterized constructor
    const std::vector<double> values = {1.0, 2.0, 3.0};
    const parameter_point     p_param(values);
    REQUIRE(p_param.get_parameters() == values);

    // Test equality operator
    const parameter_point p1({1.0, 2.0, 3.0});
    const parameter_point p2({1.0, 2.0, 3.0});
    const parameter_point p3({1.0, 2.0, 3.0000001});

    SECTION("Equality operator - exact equality")
    {
        REQUIRE(p1 == p2);
    }

    SECTION("Equality operator - within tolerance")
    {
        REQUIRE(p1 == p3);
    }

    // Test inequality operator
    const parameter_point p4({1.0, 2.0, 3.1});
    REQUIRE(p1 != p4);

    SECTION("Parameter values - valid index")
    {
        REQUIRE(p1.get_parameters().size() == 3);
        REQUIRE(p1.get_parameters()[0] == 1.0);
        REQUIRE(p1.get_parameters()[1] == 2.0);
        REQUIRE(p1.get_parameters()[2] == 3.0);
    }

    SECTION("Parameter values - invalid index")
    {
        REQUIRE_THROWS_AS(static_cast<void>(p1.get_parameters().at(3)), std::out_of_range);
    }

    SECTION("Equal parameter points hash equally")
    {
        // every hash-based container relies on this invariant. Comparing with a tolerance does not establish it on
        // its own, since two values within the tolerance can still fall either side of a cell boundary
        const std::hash<parameter_point> hash{};

        REQUIRE(p1 == p3);
        CHECK(hash(p1) == hash(p3));
        CHECK(hash(p1) == hash(p2));
    }

    SECTION("Negative parameter values are hashable")
    {
        // a `MU_MINUS` sweep produces negative values throughout. Casting them straight to an unsigned type is
        // undefined behavior
        const parameter_point negative({-0.32, -0.5, -1.0});

        const std::hash<parameter_point> hash{};

        CHECK(hash(negative) == hash(parameter_point{{-0.32, -0.5, -1.0}}));
        CHECK(negative != parameter_point{{0.32, 0.5, 1.0}});

        // and they must survive a round trip through a hash-based container
        const std::unordered_set<parameter_point> points{negative, parameter_point{{-0.28, -0.5, -1.0}}};

        CHECK(points.size() == 2);
        CHECK(points.count(negative) == 1);
    }
}

TEST_CASE("Parameter point identity covers extreme values", "[operational-domain]")
{
    const auto                       nan = std::numeric_limits<double>::quiet_NaN();
    const auto                       inf = std::numeric_limits<double>::infinity();
    const parameter_point            large{{1e300}};
    const parameter_point            larger{{2e300}};
    const parameter_point            not_a_number{{nan}};
    const std::hash<parameter_point> hash{};

    CHECK(large != larger);
    CHECK(not_a_number == not_a_number);
    CHECK(hash(not_a_number) == hash(parameter_point{{nan}}));
    const std::unordered_set<parameter_point> points{
        large, larger, parameter_point{{-1e300}}, parameter_point{{inf}}, parameter_point{{-inf}}, not_a_number};
    CHECK(points.size() == 6);
    CHECK(points.contains(not_a_number));
    CHECK(parameter_point{{0.0}} == parameter_point{{-0.0}});
    CHECK(hash(parameter_point{{0.0}}) == hash(parameter_point{{-0.0}}));
    const auto boundary = 0x1p63 * ERROR_MARGIN;
    const auto inside   = std::nextafter(boundary, 0.0);
    const auto outside  = std::nextafter(boundary, inf);
    CHECK_NOTHROW(parameter_point::quantize(inside));
    CHECK_THROWS_AS(parameter_point::quantize(outside), std::out_of_range);
    CHECK(parameter_point{{inside}} != parameter_point{{outside}});
    CHECK_NOTHROW(parameter_point::quantize(-inside));
    CHECK_THROWS_AS(parameter_point::quantize(-outside), std::out_of_range);
    CHECK(parameter_point::quantize(0.0) == 0);
    CHECK_THROWS_AS(parameter_point::quantize(1e300), std::out_of_range);
    CHECK_THROWS_AS(parameter_point::quantize(inf), std::out_of_range);
    CHECK_THROWS_AS(parameter_point::quantize(nan), std::out_of_range);
}

TEST_CASE("operational_domain class member functions", "[operational-domain]")
{
    operational_domain opdom{};

    CHECK(opdom.empty());
    CHECK(opdom.get_number_of_dimensions() == 0);
    REQUIRE_THROWS_AS(opdom.get_dimension(0), std::out_of_range);
    REQUIRE_THROWS_AS(opdom.get_dimension(1), std::out_of_range);

    opdom.add_dimension(sweep_parameter::EPSILON_R);
    CHECK(opdom.get_number_of_dimensions() == 1);
    CHECK(opdom.get_dimension(0) == sweep_parameter::EPSILON_R);
    REQUIRE_THROWS_AS(opdom.get_dimension(1), std::out_of_range);

    opdom = operational_domain({sweep_parameter::LAMBDA_TF, sweep_parameter::MU_MINUS});
    CHECK(opdom.get_number_of_dimensions() == 2);
    CHECK(opdom.get_dimension(0) == sweep_parameter::LAMBDA_TF);
    CHECK(opdom.get_dimension(1) == sweep_parameter::MU_MINUS);
}

TEST_CASE("critical_temperature_domain class member functions", "[operational-domain]")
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

TEST_CASE("Error handling of operational domain algorithms", "[operational-domain]")
{
    const layout lat{};  // empty layout

    SECTION("invalid number of dimensions")
    {
        // 0-dimensional
        const operational_domain_params zero_dimensional_params{.sweep_dimensions = {}};

        // 1-dimensional
        const operational_domain_params one_dimensional_params{
            .sweep_dimensions = {{.dimension = sweep_parameter::EPSILON_R}}};

        SECTION("grid search and random sampling require one dimension")
        {
            CHECK_THROWS_AS(operational_domain_grid_search(lat, std::vector{create_id_tt()}, zero_dimensional_params),
                            std::invalid_argument);
            CHECK_THROWS_AS(
                operational_domain_random_sampling(lat, std::vector{create_id_tt()}, 0, zero_dimensional_params),
                std::invalid_argument);
            CHECK_THROWS_AS(
                critical_temperature_domain_grid_search(lat, std::vector{create_id_tt()}, zero_dimensional_params),
                std::invalid_argument);
            CHECK_THROWS_AS(critical_temperature_domain_random_sampling(lat, std::vector{create_id_tt()}, 0,
                                                                        zero_dimensional_params),
                            std::invalid_argument);
        }

        SECTION("flood_fill")
        {
            // flood fill needs a neighborhood to expand over, so it requires at least two dimensions. Three and more
            // are supported; the three-dimensional cases are covered on an actual gate below
            for (const auto& params : {zero_dimensional_params, one_dimensional_params})
            {
                CHECK_THROWS_AS(operational_domain_flood_fill(lat, std::vector{create_id_tt()}, 1, params),
                                std::invalid_argument);
            }
        }
        SECTION("contour_tracing")
        {
            // contour tracing needs a boundary to trace, so it requires at least two dimensions
            for (const auto& params : {zero_dimensional_params, one_dimensional_params})
            {
                CHECK_THROWS_AS(operational_domain_contour_tracing(lat, std::vector{create_id_tt()}, 1, params),
                                std::invalid_argument);
            }
        }
    }

    SECTION("operational domain sketch preconditions")
    {
        // the sketch determines the operational status by filtering alone. Its filtering steps are only defined when
        // kinks are rejected, and they enumerate the charge configurations of the canvas that the layout's `LOGIC`
        // cells define. Without either, the sketch would silently fall back to a full simulation of the whole
        // parameter space, which is the exhaustive cost it exists to avoid
        const auto and_gate = blueprints::bestagon_and_gate();

        const auto& and_lat = and_gate;

        REQUIRE(and_lat.num_dots_with_tag(dot_tag::LOGIC) > 0);

        const operational_domain_params sketch_params{
            .operational_params = {.op_condition = is_operational_params::operational_condition::REJECT_KINKS,
                                   .strategy_to_analyze_operational_status =
                                       is_operational_params::operational_analysis_strategy::FILTER_ONLY},
            .sweep_dimensions   = {{.dimension = sweep_parameter::EPSILON_R, .min = 5.5, .max = 5.6, .step = 0.1},
                                   {.dimension = sweep_parameter::LAMBDA_TF, .min = 5.0, .max = 5.1, .step = 0.1}}};

        SECTION("kinks must be rejected")
        {
            auto tolerating_params = sketch_params;
            tolerating_params.operational_params.op_condition =
                is_operational_params::operational_condition::TOLERATE_KINKS;

            CHECK_THROWS_AS(operational_domain_grid_search(and_lat, std::vector{create_and_tt()}, tolerating_params),
                            std::invalid_argument);
            CHECK_THROWS_AS(
                operational_domain_random_sampling(and_lat, std::vector{create_and_tt()}, 1, tolerating_params),
                std::invalid_argument);
            CHECK_THROWS_AS(operational_domain_flood_fill(and_lat, std::vector{create_and_tt()}, 1, tolerating_params),
                            std::invalid_argument);
            CHECK_THROWS_AS(
                operational_domain_contour_tracing(and_lat, std::vector{create_and_tt()}, 1, tolerating_params),
                std::invalid_argument);
        }

        SECTION("the layout must have canvas cells")
        {
            // `lat` is the empty layout declared above and therefore has no `LOGIC` cells
            CHECK_THROWS_AS(operational_domain_grid_search(lat, std::vector{create_id_tt()}, sketch_params),
                            std::invalid_argument);
        }

        SECTION("both preconditions met")
        {
            CHECK_NOTHROW(operational_domain_grid_search(and_lat, std::vector{create_and_tt()}, sketch_params));
        }
    }

    SECTION("invalid sweep dimensions")
    {
        /** @brief Identity wire with valid input and output BDL pairs. */
        const auto wire = blueprints::bdl_wire();

        SECTION("min/max mismatch")
        {
            // Invalid min/max on the first dimension.
            const operational_domain_params invalid_params_1{
                .sweep_dimensions = {{.dimension = sweep_parameter::EPSILON_R, .min = 10.0, .max = 1.0, .step = 0.1},
                                     {.dimension = sweep_parameter::LAMBDA_TF}}};

            // 2-dimensional with invalid min/max on 2nd dimension
            const operational_domain_params invalid_params_2{
                .sweep_dimensions = {{.dimension = sweep_parameter::EPSILON_R},
                                     {.dimension = sweep_parameter::LAMBDA_TF, .min = 5.5, .max = 5.4, .step = 0.1}}};

            // 3-dimensional with invalid min/max on 3rd dimension
            const operational_domain_params invalid_params_3{
                .sweep_dimensions = {{.dimension = sweep_parameter::EPSILON_R},
                                     {.dimension = sweep_parameter::LAMBDA_TF},
                                     {.dimension = sweep_parameter::MU_MINUS, .min = -0.4, .max = -0.5, .step = 0.01}}};

            /** @brief Invalid sweep and the dimension containing the invalid range. */
            const auto [invalid_dimension, params] = GENERATE_COPY(
                std::pair{1u, invalid_params_1}, std::pair{2u, invalid_params_2}, std::pair{3u, invalid_params_3});
            CAPTURE(invalid_dimension);
            SECTION("grid_search")
            {
                CHECK_THROWS_AS(operational_domain_grid_search(wire, std::vector{create_id_tt()}, params),
                                std::invalid_argument);
            }
            SECTION("random_sampling")
            {
                CHECK_THROWS_AS(operational_domain_random_sampling(wire, std::vector{create_id_tt()}, 100, params),
                                std::invalid_argument);
            }
            SECTION("flood_fill")
            {
                CHECK_THROWS_AS(operational_domain_flood_fill(wire, std::vector{create_id_tt()}, 1, params),
                                std::invalid_argument);
            }
            SECTION("contour_tracing")
            {
                CHECK_THROWS_AS(operational_domain_contour_tracing(wire, std::vector{create_id_tt()}, 1, params),
                                std::invalid_argument);
            }
        }

        SECTION("negative step size")
        {
            // Negative step size on the first dimension.
            const operational_domain_params invalid_params_1{
                .sweep_dimensions = {{.dimension = sweep_parameter::EPSILON_R, .min = 1.0, .max = 10.0, .step = -0.5},
                                     {.dimension = sweep_parameter::LAMBDA_TF}}};

            // 2-dimensional with negative step size on 2nd dimension
            const operational_domain_params invalid_params_2{
                .sweep_dimensions = {{.dimension = sweep_parameter::EPSILON_R},
                                     {.dimension = sweep_parameter::LAMBDA_TF, .min = 5.5, .max = 5.6, .step = -0.1}}};

            // 3-dimensional with negative step size on 3rd dimension
            const operational_domain_params invalid_params_3{
                .sweep_dimensions = {
                    {.dimension = sweep_parameter::EPSILON_R},
                    {.dimension = sweep_parameter::LAMBDA_TF},
                    {.dimension = sweep_parameter::MU_MINUS, .min = -0.5, .max = -0.4, .step = -0.01}}};

            /** @brief Invalid sweep and the dimension containing the invalid range. */
            const auto [invalid_dimension, params] = GENERATE_COPY(
                std::pair{1u, invalid_params_1}, std::pair{2u, invalid_params_2}, std::pair{3u, invalid_params_3});
            CAPTURE(invalid_dimension);
            SECTION("grid_search")
            {
                CHECK_THROWS_AS(operational_domain_grid_search(wire, std::vector{create_id_tt()}, params),
                                std::invalid_argument);
            }
            SECTION("random_sampling")
            {
                CHECK_THROWS_AS(operational_domain_random_sampling(wire, std::vector{create_id_tt()}, 100, params),
                                std::invalid_argument);
            }
            SECTION("flood_fill")
            {
                CHECK_THROWS_AS(operational_domain_flood_fill(wire, std::vector{create_id_tt()}, 1, params),
                                std::invalid_argument);
            }
            SECTION("contour_tracing")
            {
                CHECK_THROWS_AS(operational_domain_contour_tracing(wire, std::vector{create_id_tt()}, 1, params),
                                std::invalid_argument);
            }
        }
    }
}

TEST_CASE("SiQAD OR gate", "[operational-domain]")
{
    const auto lyt = blueprints::siqad_or_gate();

    operational_domain_stats op_domain_stats{};

    const operational_domain_params op_domain_params{
        .operational_params = {.sim_params                = simulation_parameters{3, -0.28},
                               .input_bdl_iterator_params = {.bdl_wire_params = {.threshold_bdl_interdistance = 1.5}},
                               .op_condition = is_operational_params::operational_condition::TOLERATE_KINKS},
        .sweep_dimensions   = {{.dimension = sweep_parameter::EPSILON_R, .min = 7, .max = 8, .step = 0.01},
                               {.dimension = sweep_parameter::LAMBDA_TF, .min = 5.5, .max = 6, .step = 0.01}}};

    const auto op_domain =
        operational_domain_grid_search(lyt, std::vector{create_or_tt()}, op_domain_params, &op_domain_stats);

    check_op_domain_params_and_operational_status(op_domain, op_domain_params, operational_status::OPERATIONAL);
}

// NOLINTNEXTLINE(*-function-size): Sections share the BDL wire and compare operational-domain algorithms.
TEST_CASE("BDL wire operational domain computation", "[operational-domain]")
{

    /** @brief BDL wire with three pairs and an output perturber. */
    const auto lat = blueprints::bdl_wire();

    simulation_parameters sim_params{};
    sim_params.base = 2;

    operational_domain_params op_domain_params{
        .operational_params = {.sim_params = sim_params},
        .sweep_dimensions   = {{.dimension = sweep_parameter::EPSILON_R}, {.dimension = sweep_parameter::LAMBDA_TF}}};

    operational_domain_stats op_domain_stats{};

    SECTION("operational area, only one parameter point")
    {
        // set x-dimension
        op_domain_params.sweep_dimensions[0].min  = 5.5;
        op_domain_params.sweep_dimensions[0].max  = 5.5;
        op_domain_params.sweep_dimensions[0].step = 0.1;

        // set y-dimension
        op_domain_params.sweep_dimensions[1].min  = 5.0;
        op_domain_params.sweep_dimensions[1].max  = 5.0;
        op_domain_params.sweep_dimensions[1].step = 0.1;

        SECTION("grid_search")
        {
            const auto op_domain =
                operational_domain_grid_search(lat, std::vector{create_id_tt()}, op_domain_params, &op_domain_stats);

            // check if the operational domain has the correct size
            CHECK(op_domain.size() == 1);

            // for the selected range, all samples should be within the parameters and operational
            check_op_domain_params_and_operational_status(op_domain, op_domain_params, operational_status::OPERATIONAL);

            CHECK(mockturtle::to_seconds(op_domain_stats.time_total) > 0.0);
            CHECK(op_domain_stats.num_simulator_invocations == 2);
            CHECK(op_domain_stats.num_evaluated_parameter_combinations == 1);
            CHECK(op_domain_stats.num_operational_parameter_combinations == 1);
            CHECK(op_domain_stats.num_non_operational_parameter_combinations == 0);

            SECTION("reject kinks")
            {
                op_domain_params.operational_params.op_condition =
                    is_operational_params::operational_condition::REJECT_KINKS;

                const auto op_domain_kinks = operational_domain_grid_search(lat, std::vector{create_id_tt()},
                                                                            op_domain_params, &op_domain_stats);

                // check if the operational domain has the correct size
                CHECK(op_domain_kinks.size() == 1);

                // for the selected range, all samples should be within the parameters and operational
                check_op_domain_params_and_operational_status(op_domain_kinks, op_domain_params,
                                                              operational_status::OPERATIONAL);

                CHECK(mockturtle::to_seconds(op_domain_stats.time_total) > 0.0);
                CHECK(op_domain_stats.num_simulator_invocations == 2);
                CHECK(op_domain_stats.num_evaluated_parameter_combinations == 1);
                CHECK(op_domain_stats.num_operational_parameter_combinations == 1);
                CHECK(op_domain_stats.num_non_operational_parameter_combinations == 0);
            }

            SECTION("3-dimensional")
            {
                constexpr auto z_dimension = operational_domain_value_range{.dimension = sweep_parameter::MU_MINUS,
                                                                            .min       = -0.32,
                                                                            .max       = -0.32,
                                                                            .step      = 0.01};

                op_domain_params.sweep_dimensions.push_back(z_dimension);

                const auto op_domain_3d = operational_domain_grid_search(lat, std::vector{create_id_tt()},
                                                                         op_domain_params, &op_domain_stats);

                // check if the operational domain has the correct size
                CHECK(op_domain_3d.size() == 1);

                // for the selected range, all samples should be within the parameters and operational
                check_op_domain_params_and_operational_status(op_domain_3d, op_domain_params,
                                                              operational_status::OPERATIONAL);

                CHECK(mockturtle::to_seconds(op_domain_stats.time_total) > 0.0);
                CHECK(op_domain_stats.num_simulator_invocations == 2);
                CHECK(op_domain_stats.num_evaluated_parameter_combinations == 1);
                CHECK(op_domain_stats.num_operational_parameter_combinations == 1);
                CHECK(op_domain_stats.num_non_operational_parameter_combinations == 0);
            }
        }
        SECTION("random_sampling")
        {
            const auto op_domain = operational_domain_random_sampling(lat, std::vector{create_id_tt()}, 100,
                                                                      op_domain_params, &op_domain_stats);

            // check if the operational domain has the correct size
            CHECK(op_domain.size() == 1);

            // for the selected range, all samples should be within the parameters and operational
            check_op_domain_params_and_operational_status(op_domain, op_domain_params, operational_status::OPERATIONAL);

            CHECK(mockturtle::to_seconds(op_domain_stats.time_total) > 0.0);
            CHECK(op_domain_stats.num_simulator_invocations <= 200);
            CHECK(op_domain_stats.num_evaluated_parameter_combinations <= 100);
            CHECK(op_domain_stats.num_evaluated_parameter_combinations > 0);
            CHECK(op_domain_stats.num_operational_parameter_combinations <= 100);
            CHECK(op_domain_stats.num_non_operational_parameter_combinations == 0);

            SECTION("3-dimensional")
            {
                constexpr auto z_dimension = operational_domain_value_range{.dimension = sweep_parameter::MU_MINUS,
                                                                            .min       = -0.32,
                                                                            .max       = -0.32,
                                                                            .step      = 0.01};

                op_domain_params.sweep_dimensions.push_back(z_dimension);

                const auto op_domain_3d = operational_domain_random_sampling(lat, std::vector{create_id_tt()}, 100,
                                                                             op_domain_params, &op_domain_stats);

                // check if the operational domain has the correct size
                CHECK(op_domain_3d.size() == 1);

                // for the selected range, all samples should be within the parameters and operational
                check_op_domain_params_and_operational_status(op_domain_3d, op_domain_params,
                                                              operational_status::OPERATIONAL);

                CHECK(mockturtle::to_seconds(op_domain_stats.time_total) > 0.0);
                CHECK(op_domain_stats.num_simulator_invocations <= 200);
                CHECK(op_domain_stats.num_evaluated_parameter_combinations <= 100);
                CHECK(op_domain_stats.num_evaluated_parameter_combinations > 0);
                CHECK(op_domain_stats.num_operational_parameter_combinations <= 100);
                CHECK(op_domain_stats.num_non_operational_parameter_combinations == 0);
            }
        }
        SECTION("flood_fill")
        {
            const auto op_domain =
                operational_domain_flood_fill(lat, std::vector{create_id_tt()}, 1, op_domain_params, &op_domain_stats);

            // check if the operational domain has the correct size
            CHECK(op_domain.size() == 1);

            // for the selected range, all samples should be within the parameters and operational
            check_op_domain_params_and_operational_status(op_domain, op_domain_params, operational_status::OPERATIONAL);

            CHECK(mockturtle::to_seconds(op_domain_stats.time_total) > 0.0);
            CHECK(op_domain_stats.num_simulator_invocations == 2);
            CHECK(op_domain_stats.num_evaluated_parameter_combinations == 1);
            CHECK(op_domain_stats.num_operational_parameter_combinations == 1);
            CHECK(op_domain_stats.num_non_operational_parameter_combinations == 0);

            SECTION("3-dimensional")
            {
                constexpr auto z_dimension = operational_domain_value_range{.dimension = sweep_parameter::MU_MINUS,
                                                                            .min       = -0.32,
                                                                            .max       = -0.32,
                                                                            .step      = 0.01};

                op_domain_params.sweep_dimensions.push_back(z_dimension);

                SECTION("one random sample")
                {
                    const auto op_domain_3d = operational_domain_flood_fill(lat, std::vector{create_id_tt()}, 1,
                                                                            op_domain_params, &op_domain_stats);

                    // check if the operational domain has the correct size
                    CHECK(op_domain_3d.size() == 1);

                    // for the selected range, all samples should be within the parameters and operational
                    check_op_domain_params_and_operational_status(op_domain_3d, op_domain_params,
                                                                  operational_status::OPERATIONAL);

                    CHECK(mockturtle::to_seconds(op_domain_stats.time_total) > 0.0);
                    CHECK(op_domain_stats.num_simulator_invocations == 2);
                    CHECK(op_domain_stats.num_evaluated_parameter_combinations == 1);
                    CHECK(op_domain_stats.num_operational_parameter_combinations == 1);
                    CHECK(op_domain_stats.num_non_operational_parameter_combinations == 0);
                }
            }
        }
        SECTION("contour_tracing")
        {
            const auto op_domain = operational_domain_contour_tracing(lat, std::vector{create_id_tt()}, 1,
                                                                      op_domain_params, &op_domain_stats);

            // check if the operational domain has the correct size
            CHECK(op_domain.size() == 1);

            // for the selected range, all samples should be within the parameters and operational
            check_op_domain_params_and_operational_status(op_domain, op_domain_params, operational_status::OPERATIONAL);

            CHECK(mockturtle::to_seconds(op_domain_stats.time_total) > 0.0);
            CHECK(op_domain_stats.num_simulator_invocations == 2);
            CHECK(op_domain_stats.num_evaluated_parameter_combinations == 1);
            CHECK(op_domain_stats.num_operational_parameter_combinations == 1);
            CHECK(op_domain_stats.num_non_operational_parameter_combinations == 0);
        }
    }

    SECTION("operational area, same number of steps in x- and y-direction")
    {
        // set x-dimension
        op_domain_params.sweep_dimensions[0].min  = 5.1;
        op_domain_params.sweep_dimensions[0].max  = 6.0;
        op_domain_params.sweep_dimensions[0].step = 0.1;

        // set y-dimension
        op_domain_params.sweep_dimensions[1].min  = 4.5;
        op_domain_params.sweep_dimensions[1].max  = 5.4;
        op_domain_params.sweep_dimensions[1].step = 0.1;

        SECTION("grid_search")
        {
            const auto op_domain =
                operational_domain_grid_search(lat, std::vector{create_id_tt()}, op_domain_params, &op_domain_stats);

            // check if the operational domain has the correct size
            CHECK(op_domain.size() == 100);

            // for the selected range, all samples should be within the parameters and operational
            check_op_domain_params_and_operational_status(op_domain, op_domain_params, operational_status::OPERATIONAL);

            CHECK(mockturtle::to_seconds(op_domain_stats.time_total) > 0.0);
            CHECK(op_domain_stats.num_simulator_invocations == 200);
            CHECK(op_domain_stats.num_evaluated_parameter_combinations == 100);
            CHECK(op_domain_stats.num_operational_parameter_combinations == 100);
            CHECK(op_domain_stats.num_non_operational_parameter_combinations == 0);
        }
        SECTION("random_sampling")
        {
            const auto op_domain = operational_domain_random_sampling(lat, std::vector{create_id_tt()}, 100,
                                                                      op_domain_params, &op_domain_stats);

            // check if the operational domain has the correct size
            CHECK(op_domain.size() <= 100);

            // for the selected range, all samples should be within the parameters and operational
            check_op_domain_params_and_operational_status(op_domain, op_domain_params, operational_status::OPERATIONAL);

            CHECK(mockturtle::to_seconds(op_domain_stats.time_total) > 0.0);
            CHECK(op_domain_stats.num_simulator_invocations <= 200);
            CHECK(op_domain_stats.num_evaluated_parameter_combinations <= 100);
            CHECK(op_domain_stats.num_evaluated_parameter_combinations > 0);
            CHECK(op_domain_stats.num_operational_parameter_combinations <= 100);
            CHECK(op_domain_stats.num_non_operational_parameter_combinations == 0);
        }
        SECTION("flood_fill")
        {
            const auto op_domain =
                operational_domain_flood_fill(lat, std::vector{create_id_tt()}, 1, op_domain_params, &op_domain_stats);

            // check if the operational domain has the correct size
            CHECK(op_domain.size() == 100);

            // for the selected range, all samples should be within the parameters and operational
            check_op_domain_params_and_operational_status(op_domain, op_domain_params, operational_status::OPERATIONAL);

            CHECK(mockturtle::to_seconds(op_domain_stats.time_total) > 0.0);
            CHECK(op_domain_stats.num_simulator_invocations == 200);
            CHECK(op_domain_stats.num_evaluated_parameter_combinations == 100);
            CHECK(op_domain_stats.num_operational_parameter_combinations == 100);
            CHECK(op_domain_stats.num_non_operational_parameter_combinations == 0);
        }
        SECTION("contour_tracing")
        {
            const auto op_domain = operational_domain_contour_tracing(lat, std::vector{create_id_tt()}, 1,
                                                                      op_domain_params, &op_domain_stats);

            // check if the operational domain has the correct size
            CHECK(op_domain.size() <= 100);

            // for the selected range, all samples should be within the parameters and operational
            check_op_domain_params_and_operational_status(op_domain, op_domain_params, operational_status::OPERATIONAL);

            CHECK(mockturtle::to_seconds(op_domain_stats.time_total) > 0.0);
            CHECK(op_domain_stats.num_simulator_invocations <= 200);
            CHECK(op_domain_stats.num_evaluated_parameter_combinations <= 100);
            CHECK(op_domain_stats.num_operational_parameter_combinations <= 100);
            CHECK(op_domain_stats.num_non_operational_parameter_combinations == 0);
        }
    }

    SECTION("operational area, different number of steps in x- and y-direction")
    {
        // set x-dimension
        op_domain_params.sweep_dimensions[0].min  = 5.1;
        op_domain_params.sweep_dimensions[0].max  = 6.0;
        op_domain_params.sweep_dimensions[0].step = 0.1;

        // set y-dimension
        op_domain_params.sweep_dimensions[1].min  = 4.5;
        op_domain_params.sweep_dimensions[1].max  = 4.9;
        op_domain_params.sweep_dimensions[1].step = 0.1;

        SECTION("grid_search")
        {
            const auto op_domain =
                operational_domain_grid_search(lat, std::vector{create_id_tt()}, op_domain_params, &op_domain_stats);

            // check if the operational domain has the correct size
            CHECK(op_domain.size() == 50);

            // for the selected range, all samples should be within the parameters and operational
            check_op_domain_params_and_operational_status(op_domain, op_domain_params, operational_status::OPERATIONAL);

            CHECK(mockturtle::to_seconds(op_domain_stats.time_total) > 0.0);
            CHECK(op_domain_stats.num_simulator_invocations == 100);
            CHECK(op_domain_stats.num_evaluated_parameter_combinations == 50);
            CHECK(op_domain_stats.num_operational_parameter_combinations == 50);
            CHECK(op_domain_stats.num_non_operational_parameter_combinations == 0);

            SECTION("3-dimensional")
            {
                constexpr auto z_dimension = operational_domain_value_range{.dimension = sweep_parameter::MU_MINUS,
                                                                            .min       = -0.35,
                                                                            .max       = -0.29,
                                                                            .step      = 0.01};

                op_domain_params.sweep_dimensions.push_back(z_dimension);

                const auto op_domain_3d = operational_domain_grid_search(lat, std::vector{create_id_tt()},
                                                                         op_domain_params, &op_domain_stats);

                // check if the operational domain has the correct size
                CHECK(op_domain_3d.size() == 350);

                // for the selected range, all samples should be within the parameters and operational
                check_op_domain_params_and_operational_status(op_domain_3d, op_domain_params,
                                                              operational_status::OPERATIONAL);

                CHECK(mockturtle::to_seconds(op_domain_stats.time_total) > 0.0);
                CHECK(op_domain_stats.num_simulator_invocations == 700);
                CHECK(op_domain_stats.num_evaluated_parameter_combinations == 350);
                CHECK(op_domain_stats.num_operational_parameter_combinations == 350);
                CHECK(op_domain_stats.num_non_operational_parameter_combinations == 0);
            }
        }
        SECTION("random_sampling")
        {
            const auto op_domain = operational_domain_random_sampling(lat, std::vector{create_id_tt()}, 100,
                                                                      op_domain_params, &op_domain_stats);

            // check if the operational domain has the correct size
            CHECK(op_domain.size() <= 100);

            // for the selected range, all samples should be within the parameters and operational
            check_op_domain_params_and_operational_status(op_domain, op_domain_params, operational_status::OPERATIONAL);

            CHECK(mockturtle::to_seconds(op_domain_stats.time_total) > 0.0);
            CHECK(op_domain_stats.num_simulator_invocations <= 200);
            CHECK(op_domain_stats.num_evaluated_parameter_combinations <= 100);
            CHECK(op_domain_stats.num_evaluated_parameter_combinations > 0);
            CHECK(op_domain_stats.num_operational_parameter_combinations <= 100);
            CHECK(op_domain_stats.num_non_operational_parameter_combinations == 0);

            SECTION("3-dimensional")
            {
                constexpr auto z_dimension = operational_domain_value_range{.dimension = sweep_parameter::MU_MINUS,
                                                                            .min       = -0.35,
                                                                            .max       = -0.29,
                                                                            .step      = 0.01};

                op_domain_params.sweep_dimensions.push_back(z_dimension);

                const auto op_domain_3d = operational_domain_random_sampling(lat, std::vector{create_id_tt()}, 100,
                                                                             op_domain_params, &op_domain_stats);

                // check if the operational domain has the correct size
                CHECK(op_domain_3d.size() <= 350);

                // for the selected range, all samples should be within the parameters and operational
                check_op_domain_params_and_operational_status(op_domain_3d, op_domain_params,
                                                              operational_status::OPERATIONAL);

                CHECK(mockturtle::to_seconds(op_domain_stats.time_total) > 0.0);
                CHECK(op_domain_stats.num_simulator_invocations <= 700);
                CHECK(op_domain_stats.num_evaluated_parameter_combinations <= 350);
                CHECK(op_domain_stats.num_evaluated_parameter_combinations > 0);
                CHECK(op_domain_stats.num_operational_parameter_combinations <= 350);
                CHECK(op_domain_stats.num_non_operational_parameter_combinations == 0);
            }
        }
        SECTION("flood_fill")
        {
            const auto op_domain =
                operational_domain_flood_fill(lat, std::vector{create_id_tt()}, 1, op_domain_params, &op_domain_stats);

            // check if the operational domain has the correct size
            CHECK(op_domain.size() == 50);

            // for the selected range, all samples should be within the parameters and operational
            check_op_domain_params_and_operational_status(op_domain, op_domain_params, operational_status::OPERATIONAL);

            CHECK(mockturtle::to_seconds(op_domain_stats.time_total) > 0.0);
            CHECK(op_domain_stats.num_simulator_invocations == 100);
            CHECK(op_domain_stats.num_evaluated_parameter_combinations == 50);
            CHECK(op_domain_stats.num_operational_parameter_combinations == 50);
            CHECK(op_domain_stats.num_non_operational_parameter_combinations == 0);

            SECTION("3-dimensional")
            {
                constexpr auto z_dimension = operational_domain_value_range{.dimension = sweep_parameter::MU_MINUS,
                                                                            .min       = -0.35,
                                                                            .max       = -0.29,
                                                                            .step      = 0.01};

                op_domain_params.sweep_dimensions.push_back(z_dimension);

                SECTION("one random sample")
                {
                    const auto op_domain_3d = operational_domain_flood_fill(lat, std::vector{create_id_tt()}, 100,
                                                                            op_domain_params, &op_domain_stats);

                    // check if the operational domain has the correct size
                    CHECK(op_domain_3d.size() == 350);

                    // for the selected range, all samples should be within the parameters and operational
                    check_op_domain_params_and_operational_status(op_domain_3d, op_domain_params,
                                                                  operational_status::OPERATIONAL);

                    CHECK(mockturtle::to_seconds(op_domain_stats.time_total) > 0.0);
                    CHECK(op_domain_stats.num_simulator_invocations == 700);
                    CHECK(op_domain_stats.num_evaluated_parameter_combinations == 350);
                    CHECK(op_domain_stats.num_operational_parameter_combinations == 350);
                    CHECK(op_domain_stats.num_non_operational_parameter_combinations == 0);
                }
            }
        }
        SECTION("contour_tracing")
        {
            const auto op_domain = operational_domain_contour_tracing(lat, std::vector{create_id_tt()}, 1,
                                                                      op_domain_params, &op_domain_stats);

            // check if the operational domain has the correct size
            CHECK(op_domain.size() <= 50);

            // for the selected range, all samples should be within the parameters and operational
            check_op_domain_params_and_operational_status(op_domain, op_domain_params, operational_status::OPERATIONAL);

            CHECK(mockturtle::to_seconds(op_domain_stats.time_total) > 0.0);
            CHECK(op_domain_stats.num_simulator_invocations <= 100);
            CHECK(op_domain_stats.num_evaluated_parameter_combinations <= 50);
            CHECK(op_domain_stats.num_operational_parameter_combinations <= 50);
            CHECK(op_domain_stats.num_non_operational_parameter_combinations == 0);
        }
    }

    SECTION("non-operational area")
    {
        // set x-dimension
        op_domain_params.sweep_dimensions[0].min  = 2.5;
        op_domain_params.sweep_dimensions[0].max  = 3.4;
        op_domain_params.sweep_dimensions[0].step = 0.1;

        // set y-dimension
        op_domain_params.sweep_dimensions[1].min  = 4.5;
        op_domain_params.sweep_dimensions[1].max  = 5.4;
        op_domain_params.sweep_dimensions[1].step = 0.1;

        SECTION("grid_search")
        {
            const auto op_domain =
                operational_domain_grid_search(lat, std::vector{create_id_tt()}, op_domain_params, &op_domain_stats);

            // check if the operational domain has the correct size (10 steps in each dimension)
            CHECK(op_domain.size() == 100);

            // for the selected range, all samples should be within the parameters and non-operational
            check_op_domain_params_and_operational_status(op_domain, op_domain_params,
                                                          operational_status::NON_OPERATIONAL);

            CHECK(mockturtle::to_seconds(op_domain_stats.time_total) > 0.0);
            CHECK(op_domain_stats.num_simulator_invocations <= 200);
            CHECK(op_domain_stats.num_evaluated_parameter_combinations == 100);
            CHECK(op_domain_stats.num_operational_parameter_combinations == 0);
            CHECK(op_domain_stats.num_non_operational_parameter_combinations == 100);

            SECTION("3-dimensional")
            {
                constexpr auto z_dimension = operational_domain_value_range{.dimension = sweep_parameter::MU_MINUS,
                                                                            .min       = -0.14,
                                                                            .max       = -0.10,
                                                                            .step      = 0.01};

                op_domain_params.sweep_dimensions.push_back(z_dimension);

                const auto op_domain_3d = operational_domain_grid_search(lat, std::vector{create_id_tt()},
                                                                         op_domain_params, &op_domain_stats);

                // check if the operational domain has the correct size
                CHECK(op_domain_3d.size() == 500);

                // for the selected range, all samples should be within the parameters and non-operational
                check_op_domain_params_and_operational_status(op_domain_3d, op_domain_params,
                                                              operational_status::NON_OPERATIONAL);

                CHECK(mockturtle::to_seconds(op_domain_stats.time_total) > 0.0);
                CHECK(op_domain_stats.num_simulator_invocations <= 1000);
                CHECK(op_domain_stats.num_evaluated_parameter_combinations == 500);
                CHECK(op_domain_stats.num_operational_parameter_combinations == 0);
                CHECK(op_domain_stats.num_non_operational_parameter_combinations == 500);
            }
        }
        SECTION("random_sampling")
        {
            const auto op_domain = operational_domain_random_sampling(lat, std::vector{create_id_tt()}, 5000,
                                                                      op_domain_params, &op_domain_stats);

            // check if the operational domain has the correct maximum size
            CHECK(op_domain.size() <= 5000);

            // for the selected range, all samples should be within the parameters and non-operational
            check_op_domain_params_and_operational_status(op_domain, op_domain_params,
                                                          operational_status::NON_OPERATIONAL);

            CHECK(mockturtle::to_seconds(op_domain_stats.time_total) > 0.0);
            CHECK(op_domain_stats.num_simulator_invocations < 10000);
            CHECK(op_domain_stats.num_evaluated_parameter_combinations <= 5000);
            CHECK(op_domain_stats.num_operational_parameter_combinations == 0);
            CHECK(op_domain_stats.num_non_operational_parameter_combinations <= 5000);

            SECTION("3-dimensional")
            {
                constexpr auto z_dimension = operational_domain_value_range{.dimension = sweep_parameter::MU_MINUS,
                                                                            .min       = -0.14,
                                                                            .max       = -0.10,
                                                                            .step      = 0.01};

                op_domain_params.sweep_dimensions.push_back(z_dimension);

                const auto op_domain_3d = operational_domain_random_sampling(lat, std::vector{create_id_tt()}, 5000,
                                                                             op_domain_params, &op_domain_stats);

                // check if the operational domain has the correct maximum size
                CHECK(op_domain_3d.size() <= 5000);

                // for the selected range, all samples should be within the parameters and non-operational
                check_op_domain_params_and_operational_status(op_domain_3d, op_domain_params,
                                                              operational_status::NON_OPERATIONAL);

                CHECK(mockturtle::to_seconds(op_domain_stats.time_total) > 0.0);
                CHECK(op_domain_stats.num_simulator_invocations < 10000);
                CHECK(op_domain_stats.num_evaluated_parameter_combinations <= 5000);
                CHECK(op_domain_stats.num_operational_parameter_combinations == 0);
                CHECK(op_domain_stats.num_non_operational_parameter_combinations <= 5000);
            }
        }
        SECTION("flood_fill")
        {
            const auto op_domain =
                operational_domain_flood_fill(lat, std::vector{create_id_tt()}, 25, op_domain_params, &op_domain_stats);

            // check if the operational domain has the correct maximum size
            CHECK(op_domain.size() <= 100);

            // for the selected range, all samples should be within the parameters and non-operational
            check_op_domain_params_and_operational_status(op_domain, op_domain_params,
                                                          operational_status::NON_OPERATIONAL);

            CHECK(mockturtle::to_seconds(op_domain_stats.time_total) > 0.0);
            CHECK(op_domain_stats.num_simulator_invocations <= 200);
            CHECK(op_domain_stats.num_evaluated_parameter_combinations <= 100);
            CHECK(op_domain_stats.num_operational_parameter_combinations == 0);
            CHECK(op_domain_stats.num_non_operational_parameter_combinations <= 100);

            SECTION("3-dimensional")
            {
                constexpr auto z_dimension = operational_domain_value_range{.dimension = sweep_parameter::MU_MINUS,
                                                                            .min       = -0.14,
                                                                            .max       = -0.10,
                                                                            .step      = 0.01};

                op_domain_params.sweep_dimensions.push_back(z_dimension);

                const auto op_domain_3d = operational_domain_flood_fill(lat, std::vector{create_id_tt()}, 25,
                                                                        op_domain_params, &op_domain_stats);

                // check if the operational domain has the correct maximum size
                CHECK(op_domain_3d.size() <= 500);

                // for the selected range, all samples should be within the parameters and non-operational
                check_op_domain_params_and_operational_status(op_domain_3d, op_domain_params,
                                                              operational_status::NON_OPERATIONAL);

                CHECK(mockturtle::to_seconds(op_domain_stats.time_total) > 0.0);
                CHECK(op_domain_stats.num_simulator_invocations <= 1000);
                CHECK(op_domain_stats.num_evaluated_parameter_combinations <= 500);
                CHECK(op_domain_stats.num_operational_parameter_combinations == 0);
                CHECK(op_domain_stats.num_non_operational_parameter_combinations <= 500);
            }
        }
        SECTION("contour_tracing")
        {
            const auto op_domain = operational_domain_contour_tracing(lat, std::vector{create_id_tt()}, 25,
                                                                      op_domain_params, &op_domain_stats);

            // check if the operational domain has the correct maximum size
            CHECK(op_domain.size() <= 25);

            // for the selected range, all samples should be within the parameters and non-operational
            check_op_domain_params_and_operational_status(op_domain, op_domain_params,
                                                          operational_status::NON_OPERATIONAL);

            CHECK(mockturtle::to_seconds(op_domain_stats.time_total) > 0.0);
            CHECK(op_domain_stats.num_simulator_invocations <= 50);
            CHECK(op_domain_stats.num_evaluated_parameter_combinations <= 25);
            CHECK(op_domain_stats.num_operational_parameter_combinations == 0);
            CHECK(op_domain_stats.num_non_operational_parameter_combinations <= 25);
        }
    }
    SECTION("floating-point error")
    {
        // set x-dimension
        op_domain_params.sweep_dimensions[0].min  = 2.5;
        op_domain_params.sweep_dimensions[0].max  = 4.4;
        op_domain_params.sweep_dimensions[0].step = 0.9;

        // set y-dimension
        op_domain_params.sweep_dimensions[1].min  = 2.5;
        op_domain_params.sweep_dimensions[1].max  = 2.5;
        op_domain_params.sweep_dimensions[1].step = 0.1;

        SECTION("flood_fill")
        {
            const auto op_domain = operational_domain_flood_fill(lat, std::vector{create_id_tt()}, 10000,
                                                                 op_domain_params, &op_domain_stats);

            // check if the operational domain has the correct size
            CHECK(op_domain.size() == 3);

            CHECK(op_domain_stats.num_operational_parameter_combinations == 2);
            CHECK(op_domain_stats.num_non_operational_parameter_combinations == 1);
        }
    }
    SECTION("semi-operational area")
    {
        // set x-dimension
        op_domain_params.sweep_dimensions[0].min  = 0.5;
        op_domain_params.sweep_dimensions[0].max  = 4.25;
        op_domain_params.sweep_dimensions[0].step = 0.25;

        // set y-dimension
        op_domain_params.sweep_dimensions[1].min  = 0.5;
        op_domain_params.sweep_dimensions[1].max  = 4.25;
        op_domain_params.sweep_dimensions[1].step = 0.25;

        SECTION("grid_search")
        {
            const auto op_domain =
                operational_domain_grid_search(lat, std::vector{create_id_tt()}, op_domain_params, &op_domain_stats);

            // check if the operational domain has the correct size (16 steps in each dimension)
            CHECK(op_domain.size() == 256);

            // for the selected range, all samples should be within the parameters
            check_op_domain_params_and_operational_status(op_domain, op_domain_params, std::nullopt);

            CHECK(mockturtle::to_seconds(op_domain_stats.time_total) > 0.0);
            CHECK(op_domain_stats.num_simulator_invocations <= 512);
            CHECK(op_domain_stats.num_evaluated_parameter_combinations == 256);
            CHECK(op_domain_stats.num_operational_parameter_combinations == 80);
            CHECK(op_domain_stats.num_non_operational_parameter_combinations == 176);
        }

        SECTION("random_sampling")
        {
            const auto op_domain = operational_domain_random_sampling(lat, std::vector{create_id_tt()}, 100,
                                                                      op_domain_params, &op_domain_stats);

            // check if the operational domain has the correct maximum size
            CHECK(op_domain.size() <= 100);

            // for the selected range, all samples should be within the parameters
            check_op_domain_params_and_operational_status(op_domain, op_domain_params, std::nullopt);

            CHECK(mockturtle::to_seconds(op_domain_stats.time_total) > 0.0);
            CHECK(op_domain_stats.num_simulator_invocations <= 200);
            CHECK(op_domain_stats.num_evaluated_parameter_combinations <= 100);
            CHECK(op_domain_stats.num_operational_parameter_combinations <= 100);
            CHECK(op_domain_stats.num_non_operational_parameter_combinations <= 100);
        }

        SECTION("flood_fill")
        {
            SECTION("random sample to find operational parameter points")
            {
                const auto op_domain = operational_domain_flood_fill(lat, std::vector{create_id_tt()}, 50,
                                                                     op_domain_params, &op_domain_stats);

                // check if the operational domain has the correct size
                CHECK(op_domain.size() <= 256);

                // for the selected range, all samples should be within the parameters
                check_op_domain_params_and_operational_status(op_domain, op_domain_params, std::nullopt);

                CHECK(mockturtle::to_seconds(op_domain_stats.time_total) > 0.0);
                CHECK(op_domain_stats.num_simulator_invocations <= 512);
                CHECK(op_domain_stats.num_evaluated_parameter_combinations <= 256);
                CHECK(op_domain_stats.num_operational_parameter_combinations <= 80);
                CHECK(op_domain_stats.num_non_operational_parameter_combinations <= 176);
            }
        }
        SECTION("contour_tracing")
        {
            const auto op_domain = operational_domain_contour_tracing(lat, std::vector{create_id_tt()}, 50,
                                                                      op_domain_params, &op_domain_stats);

            // check if the operational domain has the correct size (max 10 steps in each dimension)
            CHECK(op_domain.size() <= 256);

            // for the selected range, all samples should be within the parameters
            check_op_domain_params_and_operational_status(op_domain, op_domain_params, std::nullopt);

            CHECK(mockturtle::to_seconds(op_domain_stats.time_total) > 0.0);
            CHECK(op_domain_stats.num_simulator_invocations <= 512);
            CHECK(op_domain_stats.num_evaluated_parameter_combinations <= 256);
            CHECK(op_domain_stats.num_operational_parameter_combinations <= 80);
            CHECK(op_domain_stats.num_non_operational_parameter_combinations <= 176);
        }
    }
}

TEST_CASE("Domain algorithms share one budget across parameter points", "[operational-domain][application-timeout]")
{
    const auto                                    lyt = blueprints::siqad_or_gate();
    const std::vector<kitty::dynamic_truth_table> spec{create_or_tt()};
    operational_domain_stats                      stats{};
    stats.num_evaluated_parameter_combinations = 42;
    stats.num_total_parameter_points           = 43;
    operational_domain_params params{
        .operational_params = {.input_bdl_iterator_params = {.bdl_wire_params = {.threshold_bdl_interdistance = 1.5}},
                               .timeout                   = 0}};

    CHECK_THROWS_AS(operational_domain_grid_search(lyt, spec, params, &stats), utils::timeout_error);
    CHECK_THROWS_AS(operational_domain_random_sampling(lyt, spec, 0, params, &stats), utils::timeout_error);
    CHECK_THROWS_AS(operational_domain_adaptive_sampling(lyt, spec, 0, params, &stats), utils::timeout_error);
    CHECK_THROWS_AS(operational_domain_flood_fill(lyt, spec, 0, params, &stats), utils::timeout_error);
    CHECK_THROWS_AS(operational_domain_contour_tracing(lyt, spec, 0, params, &stats), utils::timeout_error);
    CHECK_THROWS_AS(critical_temperature_domain_grid_search(lyt, spec, params, &stats), utils::timeout_error);
    CHECK_THROWS_AS(critical_temperature_domain_random_sampling(lyt, spec, 0, params, &stats), utils::timeout_error);
    CHECK_THROWS_AS(critical_temperature_domain_adaptive_sampling(lyt, spec, 0, params, &stats), utils::timeout_error);
    CHECK_THROWS_AS(critical_temperature_domain_flood_fill(lyt, spec, 0, params, &stats), utils::timeout_error);
    CHECK_THROWS_AS(critical_temperature_domain_contour_tracing(lyt, spec, 0, params, &stats), utils::timeout_error);

    params.operational_params.timeout  = 1000;
    params.operational_params.deadline = std::chrono::steady_clock::now() + std::chrono::milliseconds{20};
    params.number_of_threads           = 2;
    params.on_worker_progress          = [&](auto, auto, auto, auto, auto, auto)
    { std::this_thread::sleep_until(params.operational_params.deadline); };
    CHECK_THROWS_AS(operational_domain_grid_search(lyt, spec, params, &stats), utils::timeout_error);
    CHECK(stats.num_evaluated_parameter_combinations == 42);
    CHECK(stats.num_total_parameter_points == 43);
}

TEST_CASE("Random sampling finishes when the whole grid is sampled", "[operational-domain]")
{
    /** @brief Layout whose parameter combinations are evaluated. */
    const layout lyt{blueprints::siqad_and_gate()};
    /** @brief Parameters of the sweep under test. */
    const operational_domain_params params{
        .operational_params = {.sim_params = simulation_parameters{2, -0.32}, .timeout = 2000},
        .sweep_dimensions   = {{.dimension = sweep_parameter::EPSILON_R, .min = 5.6, .max = 5.6, .step = 0.1},
                               {.dimension = sweep_parameter::LAMBDA_TF, .min = 5.0, .max = 5.0, .step = 0.1}},
        .number_of_threads  = 1};
    /** @brief Statistics of the parameter sweep. */
    operational_domain_stats stats{};
    /** @brief Domain returned by the sampling algorithm. */
    const auto domain = operational_domain_random_sampling(lyt, std::vector{create_and_tt()},
                                                           std::numeric_limits<std::size_t>::max(), params, &stats);
    CHECK(domain.size() == 1);
    CHECK(stats.num_total_parameter_points == 1);
    CHECK(stats.num_evaluated_parameter_combinations == 1);
    CHECK(stats.num_operational_parameter_combinations == 1);
}

TEST_CASE("Operational-domain sweeps reject overflowing grid products", "[operational-domain]")
{
    /** @brief Layout whose parameter combinations are evaluated. */
    const layout lyt{blueprints::siqad_and_gate()};
    /** @brief Parameters of the sweep under test. */
    const operational_domain_params params{
        .sweep_dimensions = std::vector<operational_domain_value_range>(
            std::numeric_limits<std::size_t>::digits,
            {.dimension = sweep_parameter::EPSILON_R, .min = 5.6, .max = 5.7, .step = 0.1})};
    /** @brief Statistics of the parameter sweep. */
    operational_domain_stats stats{};
    stats.num_total_parameter_points = 42;
    CHECK_THROWS_AS(operational_domain_random_sampling(lyt, std::vector{create_and_tt()}, 0, params, &stats),
                    std::invalid_argument);
    CHECK(stats.num_total_parameter_points == 42);
}

TEST_CASE("Three-dimensional operational domain sketch", "[operational-domain]")
{
    // the sketch determines the operational status by filtering alone, which is a property of a single parameter
    // point and therefore independent of how many dimensions are swept. These cases pin that contract in three
    // dimensions, where the third dimension is the only remaining sweep parameter, `MU_MINUS`
    const layout lat{blueprints::bestagon_and_gate()};

    const operational_domain_params params{
        .operational_params = {.sim_params   = simulation_parameters{2, -0.32},
                               .sim_engine   = engine::QUICKEXACT,
                               .op_condition = is_operational_params::operational_condition::REJECT_KINKS},
        .sweep_dimensions   = {{.dimension = sweep_parameter::EPSILON_R, .min = 5.5, .max = 5.7, .step = 0.1},
                               {.dimension = sweep_parameter::LAMBDA_TF, .min = 5.0, .max = 5.2, .step = 0.1},
                               {.dimension = sweep_parameter::MU_MINUS, .min = -0.32, .max = -0.30, .step = 0.02}}};

    // 3 x 3 x 2 parameter points
    constexpr std::size_t num_parameter_points = 18;

    auto simulation_params = params;
    simulation_params.operational_params.strategy_to_analyze_operational_status =
        is_operational_params::operational_analysis_strategy::SIMULATION_ONLY;

    auto sketch_params = params;
    sketch_params.operational_params.strategy_to_analyze_operational_status =
        is_operational_params::operational_analysis_strategy::FILTER_ONLY;

    const auto simulated = operational_domain_grid_search(lat, std::vector{create_and_tt()}, simulation_params);

    REQUIRE(simulated.size() == num_parameter_points);

    SECTION("grid search yields a superset of the simulated operational domain")
    {
        // the sketch never rejects an operational point, it only fails to reject some non-operational ones. So every
        // point that is operational under simulation must be operational in the sketch. This is the sketch's actual
        // guarantee; the number of points it marks operational depends on how well the filters bite and is not a
        // contract
        operational_domain_stats stats{};

        const auto sketch = operational_domain_grid_search(lat, std::vector{create_and_tt()}, sketch_params, &stats);

        CHECK(sketch.size() == num_parameter_points);
        CHECK(stats.num_evaluated_parameter_combinations == num_parameter_points);

        simulated.for_each(
            [&sketch](const auto& parameter_point, const auto& status)
            {
                if (std::get<0>(status) == operational_status::OPERATIONAL)
                {
                    const auto sketched = sketch.contains(parameter_point);

                    REQUIRE(sketched.has_value());
                    CHECK(std::get<0>(sketched.value()) == operational_status::OPERATIONAL);
                }
            });
    }

    SECTION("random sampling agrees with a direct operational check")
    {
        const auto sketch = operational_domain_random_sampling(lat, std::vector{create_and_tt()}, 8, sketch_params);

        CHECK(sketch.size() <= 8);

        const auto input_wires = detect_bdl_wires(
            lat, sketch_params.operational_params.input_bdl_iterator_params.bdl_wire_params, bdl_wire_selection::INPUT);
        const auto output_wires =
            detect_bdl_wires(lat, sketch_params.operational_params.input_bdl_iterator_params.bdl_wire_params,
                             bdl_wire_selection::OUTPUT);

        sketch.for_each(
            [&](const auto& parameter_point, const auto& status)
            {
                auto point_params = sketch_params.operational_params;

                point_params.sim_params.epsilon_r = parameter_point.get_parameters().at(0);
                point_params.sim_params.lambda_tf = parameter_point.get_parameters().at(1);
                point_params.sim_params.mu_minus  = parameter_point.get_parameters().at(2);

                const auto [expected, _] =
                    is_operational(lat, std::vector{create_and_tt()}, point_params, input_wires, output_wires);

                CHECK(std::get<0>(status) == expected);
            });
    }

    SECTION("flood fill yields a subset of the grid-searched sketch")
    {
        // flood fill traces the boundary of the sketch region rather than of the operational region, which is sound
        // because the sketch region is a superset of the operational one. It can only miss a component that no
        // random sample landed in, which is the failure mode it already has under simulation
        const auto grid_sketch  = operational_domain_grid_search(lat, std::vector{create_and_tt()}, sketch_params);
        const auto flood_sketch = operational_domain_flood_fill(lat, std::vector{create_and_tt()}, 4, sketch_params);

        CHECK(flood_sketch.size() <= num_parameter_points);

        flood_sketch.for_each(
            [&grid_sketch](const auto& parameter_point, const auto& status)
            {
                const auto grid_status = grid_sketch.contains(parameter_point);

                REQUIRE(grid_status.has_value());
                CHECK(std::get<0>(status) == std::get<0>(grid_status.value()));
            });
    }
}

TEST_CASE("Three-dimensional contour tracing", "[operational-domain]")
{
    // in three dimensions the boundary of the operational region is a surface rather than a curve, so it is collected
    // by a breadth-first search over the operational points that border a non-operational one instead of being walked
    // in clockwise order. What the algorithm promises is unchanged: every point it reports was either simulated or
    // enclosed by the traced boundary
    const layout lat{blueprints::bestagon_and_gate()};

    const operational_domain_params params{
        .operational_params = {.sim_params = simulation_parameters{2, -0.32}, .sim_engine = engine::QUICKEXACT},
        .sweep_dimensions   = {{.dimension = sweep_parameter::EPSILON_R, .min = 5.4, .max = 5.8, .step = 0.1},
                               {.dimension = sweep_parameter::LAMBDA_TF, .min = 4.9, .max = 5.3, .step = 0.1},
                               {.dimension = sweep_parameter::MU_MINUS, .min = -0.32, .max = -0.30, .step = 0.02}}};

    const auto exhaustive = operational_domain_grid_search(lat, std::vector{create_and_tt()}, params);

    REQUIRE(exhaustive.size() == 50);

    SECTION("agrees with the grid search on every point it reports")
    {
        operational_domain_stats stats{};

        const auto traced = operational_domain_contour_tracing(lat, std::vector{create_and_tt()}, 8, params, &stats);

        // tracing only samples the boundary and its surroundings, so it must not cover the whole space
        CHECK(traced.size() <= exhaustive.size());
        CHECK(stats.num_evaluated_parameter_combinations <= exhaustive.size());

        traced.for_each(
            [&exhaustive](const auto& parameter_point, const auto& status)
            {
                const auto expected = exhaustive.contains(parameter_point);

                REQUIRE(expected.has_value());
                CHECK(std::get<0>(status) == std::get<0>(expected.value()));
            });
    }

    SECTION("carries the operational domain sketch")
    {
        auto sketch_params                            = params;
        sketch_params.operational_params.op_condition = is_operational_params::operational_condition::REJECT_KINKS;
        sketch_params.operational_params.strategy_to_analyze_operational_status =
            is_operational_params::operational_analysis_strategy::FILTER_ONLY;

        const auto grid_sketch = operational_domain_grid_search(lat, std::vector{create_and_tt()}, sketch_params);
        const auto traced_sketch =
            operational_domain_contour_tracing(lat, std::vector{create_and_tt()}, 8, sketch_params);

        traced_sketch.for_each(
            [&grid_sketch](const auto& parameter_point, const auto& status)
            {
                const auto expected = grid_sketch.contains(parameter_point);

                REQUIRE(expected.has_value());
                CHECK(std::get<0>(status) == std::get<0>(expected.value()));
            });
    }
}

TEST_CASE("Sampling zero points does not divide by zero", "[operational-domain]")
{
    // the parallel helpers slice their work across `min(number_of_threads, work_size)` threads and derive the slice
    // size by dividing by that count, which is zero when there is no work at all. `samples = 0` reaches it through
    // public API
    const layout lat{blueprints::siqad_and_gate()};

    const operational_domain_params op_domain_params{
        .operational_params = {.sim_params = simulation_parameters{2, -0.32}, .sim_engine = engine::QUICKEXACT},
        .sweep_dimensions   = {{.dimension = sweep_parameter::EPSILON_R, .min = 5.5, .max = 5.7, .step = 0.1},
                               {.dimension = sweep_parameter::LAMBDA_TF, .min = 5.0, .max = 5.2, .step = 0.1}}};

    operational_domain_stats op_domain_stats{};

    const auto op_domain =
        operational_domain_random_sampling(lat, std::vector{create_and_tt()}, 0, op_domain_params, &op_domain_stats);

    CHECK(op_domain.empty());
    CHECK(op_domain_stats.num_evaluated_parameter_combinations == 0);
}

TEST_CASE("Pinning the thread count does not change the operational domain", "[operational-domain]")
{
    /** @brief Collects every point and classification without imposing map iteration order. */
    const auto collect = [](const operational_domain& domain)
    {
        /** @brief Complete observations, including repeated visits. */
        std::vector<std::pair<parameter_point, operational_status>> values{};
        domain.for_each([&values](const auto& point, const auto& value)
                        { values.emplace_back(point, std::get<0>(value)); });
        std::ranges::sort(values, std::ranges::less{},
                          [](const auto& entry) -> const auto& { return entry.first.get_parameters(); });
        return values;
    };

    const layout lat{blueprints::siqad_and_gate()};

    operational_domain_params op_domain_params{
        .operational_params = {.sim_params = simulation_parameters{2, -0.32}, .sim_engine = engine::QUICKEXACT},
        .sweep_dimensions   = {{.dimension = sweep_parameter::EPSILON_R, .min = 5.5, .max = 5.7, .step = 0.1},
                               {.dimension = sweep_parameter::LAMBDA_TF, .min = 5.0, .max = 5.2, .step = 0.1}}};

    operational_domain_stats default_stats{};

    const auto default_domain =
        operational_domain_grid_search(lat, std::vector{create_and_tt()}, op_domain_params, &default_stats);
    /** @brief Complete classifications from the default worker configuration. */
    const auto expected = collect(default_domain);
    REQUIRE(expected.size() == 9);

    // one worker thread must produce exactly the same domain as the hardware-thread default
    op_domain_params.number_of_threads = 1;

    operational_domain_stats single_threaded_stats{};

    const auto single_threaded_domain =
        operational_domain_grid_search(lat, std::vector{create_and_tt()}, op_domain_params, &single_threaded_stats);

    CHECK(single_threaded_domain.size() == default_domain.size());
    CHECK(collect(single_threaded_domain) == expected);
    CHECK(single_threaded_stats.num_simulator_invocations == default_stats.num_simulator_invocations);
    CHECK(single_threaded_stats.num_evaluated_parameter_combinations ==
          default_stats.num_evaluated_parameter_combinations);
    CHECK(single_threaded_stats.num_operational_parameter_combinations ==
          default_stats.num_operational_parameter_combinations);
    CHECK(single_threaded_stats.num_non_operational_parameter_combinations ==
          default_stats.num_non_operational_parameter_combinations);

    // a thread count of zero is treated as one rather than dividing by zero
    op_domain_params.number_of_threads = 0;

    operational_domain_stats zero_stats{};

    const auto zero_domain =
        operational_domain_grid_search(lat, std::vector{create_and_tt()}, op_domain_params, &zero_stats);

    CHECK(zero_domain.size() == default_domain.size());
    CHECK(collect(zero_domain) == expected);
    CHECK(zero_stats.num_evaluated_parameter_combinations == default_stats.num_evaluated_parameter_combinations);
}

TEST_CASE("Contour tracing does not retrace an already enclosed area", "[operational-domain]")
{

    /** @brief BDL wire with three pairs and an output perturber. */
    const auto lat = blueprints::bdl_wire();

    simulation_parameters sim_params{};
    sim_params.base = 2;

    // 16 x 16 steps; the operational area is a single connected island of 80 parameter points
    const operational_domain_params op_domain_params{
        .operational_params = {.sim_params = sim_params},
        .sweep_dimensions   = {{.dimension = sweep_parameter::EPSILON_R, .min = 0.5, .max = 4.25, .step = 0.25},
                               {.dimension = sweep_parameter::LAMBDA_TF, .min = 0.5, .max = 4.25, .step = 0.25}}};

    // ground truth to compare the contour tracing results against
    const auto grid_search_domain = operational_domain_grid_search(lat, std::vector{create_id_tt()}, op_domain_params);

    // the random samples are drawn from an unseeded generator; repeat to make the assertions meaningful
    for (auto i = 0; i < 5; ++i)
    {
        operational_domain_stats op_domain_stats{};

        sidb::simulation::logic::detail::operational_domain_impl<operational_domain> impl{
            lat, std::vector{create_id_tt()}, op_domain_params, op_domain_stats};

        const auto op_domain = impl.contour_tracing(50);

        const auto inferred_points = impl.inferred_operational_parameter_points();

        // the contour must have been traced at all
        REQUIRE(op_domain_stats.num_operational_parameter_combinations > 0);

        // once a contour has been traced, the area it encloses must be marked as inferred operational so that further
        // samples landing inside it do not trigger another trace of the very same contour
        CHECK(!inferred_points.empty());

        // the inference must not leak out of the traced contour, i.e., it must never assume a non-operational
        // parameter point to be operational
        for (const auto& pp : inferred_points)
        {
            const auto ground_truth = grid_search_domain.contains(pp);

            REQUIRE(ground_truth.has_value());

            // the `REQUIRE` above already aborts on an empty optional, but the static analyzer cannot see that
            if (ground_truth.has_value())
            {
                CHECK(std::get<0>(*ground_truth) == operational_status::OPERATIONAL);
            }
        }

        // inferred points are never added to the operational domain, so every reported status must match the ground
        // truth
        op_domain.for_each(
            [&grid_search_domain](const auto& coord, const auto& op_value)
            {
                const auto ground_truth = grid_search_domain.contains(coord);

                REQUIRE(ground_truth.has_value());
                CHECK(std::get<0>(op_value) == std::get<0>(ground_truth.value()));
            });
    }
}

TEST_CASE("Parallel flood fill yields deterministic results", "[operational-domain]")
{

    /** @brief BDL wire with three pairs and an output perturber. */
    const auto lat = blueprints::bdl_wire();

    simulation_parameters sim_params{};
    sim_params.base = 2;

    // 16 x 16 steps; the operational area is a single connected island of 80 parameter points
    const operational_domain_params op_domain_params{
        .operational_params = {.sim_params = sim_params},
        .sweep_dimensions   = {{.dimension = sweep_parameter::EPSILON_R, .min = 0.5, .max = 4.25, .step = 0.25},
                               {.dimension = sweep_parameter::LAMBDA_TF, .min = 0.5, .max = 4.25, .step = 0.25}}};

    // ground truth to compare the flood fill results against
    const auto grid_search_domain = operational_domain_grid_search(lat, std::vector{create_id_tt()}, op_domain_params);

    // collect all operational parameter points of the ground truth in a deterministic order
    std::vector<parameter_point> operational_points{};

    grid_search_domain.for_each(
        [&operational_points](const auto& coord, const auto& op_value)
        {
            if (std::get<0>(op_value) == operational_status::OPERATIONAL)
            {
                operational_points.push_back(coord);
            }
        });

    REQUIRE(operational_points.size() == 80);

    std::ranges::sort(operational_points, std::ranges::less{}, &parameter_point::get_parameters);

    // seeding the flood fill with a known operational point and taking no random samples makes it fully
    // deterministic, so any run-to-run difference can only stem from the parallelization
    const auto& seed_point = operational_points.front();

    std::optional<std::vector<std::pair<parameter_point, operational_status>>> reference{};

    for (auto i = 0; i < 10; ++i)
    {
        operational_domain_stats op_domain_stats{};

        sidb::simulation::logic::detail::operational_domain_impl<operational_domain> impl{
            lat, std::vector{create_id_tt()}, op_domain_params, op_domain_stats};

        const auto op_domain = impl.flood_fill(0, seed_point);

        std::vector<std::pair<parameter_point, operational_status>> result{};

        op_domain.for_each([&result](const auto& coord, const auto& op_value)
                           { result.emplace_back(coord, std::get<0>(op_value)); });

        std::ranges::sort(result, std::ranges::less{}, [](const auto& entry) { return entry.first.get_parameters(); });

        // every point the parallel flood fill reports must match the ground truth
        for (const auto& [pp, status] : result)
        {
            const auto ground_truth = grid_search_domain.contains(pp);

            REQUIRE(ground_truth.has_value());

            // the `REQUIRE` above already aborts on an empty optional, but the static analyzer cannot see that
            if (ground_truth.has_value())
            {
                CHECK(status == std::get<0>(*ground_truth));
            }
        }

        // the single operational island is connected, so flood fill must find all 80 of its points
        CHECK(op_domain_stats.num_operational_parameter_combinations == 80);

        // no parameter point may be simulated twice
        CHECK(op_domain_stats.num_evaluated_parameter_combinations == op_domain.size());

        if (!reference.has_value())
        {
            reference = result;
        }
        else
        {
            // the explored set does not depend on the order of exploration, so every run must produce the exact same
            // result regardless of how the work happened to be distributed among the threads
            CHECK(result == *reference);
        }
    }
}

TEST_CASE("SiQAD's AND gate operational domain computation", "[operational-domain]")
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

    const operational_domain_params op_domain_params{
        .operational_params = {.sim_params = sim_params},
        .sweep_dimensions   = {{.dimension = sweep_parameter::EPSILON_R, .min = 5.1, .max = 6.0, .step = 0.1},
                               {.dimension = sweep_parameter::LAMBDA_TF, .min = 4.5, .max = 5.4, .step = 0.1}}};

    operational_domain_stats op_domain_stats{};

    SECTION("one-dimensional sweeps")
    {
        /** @brief A single known operational point in one sweep dimension. */
        const operational_domain_params one_dimensional_params{
            .operational_params = {.sim_params = sim_params},
            .sweep_dimensions   = {{.dimension = sweep_parameter::EPSILON_R, .min = 5.6, .max = 5.6, .step = 0.1}},
            .number_of_threads  = 1};

        SECTION("grid search")
        {
            /** @brief Computed one-dimensional operational domain. */
            const auto op_domain =
                operational_domain_grid_search(lat, std::vector{create_and_tt()}, one_dimensional_params);
            CHECK(op_domain.size() == 1);
            check_op_domain_params_and_operational_status(op_domain, one_dimensional_params,
                                                          operational_status::OPERATIONAL);
        }
        SECTION("grid search with multiple points")
        {
            /** @brief Three-point sweep in one dimension. */
            auto params                    = one_dimensional_params;
            params.sweep_dimensions[0].min = 5.5;
            params.sweep_dimensions[0].max = 5.7;
            /** @brief Computed operational domain. */
            const auto op_domain = operational_domain_grid_search(lat, std::vector{create_and_tt()}, params);
            REQUIRE(op_domain.size() == 3);
            for (const auto value : {5.5, 5.6, 5.7})
            {
                CAPTURE(value);
                /** @brief Status at the expected parameter point. */
                const auto result = op_domain.contains(parameter_point{{value}});
                REQUIRE(result.has_value());
                if (result.has_value())
                {
                    CHECK(std::get<0>(*result) == operational_status::OPERATIONAL);
                }
            }
        }
        SECTION("random sampling")
        {
            /** @brief Sampled one-dimensional operational domain. */
            const auto op_domain =
                operational_domain_random_sampling(lat, std::vector{create_and_tt()}, 1, one_dimensional_params);
            CHECK(op_domain.size() == 1);
            check_op_domain_params_and_operational_status(op_domain, one_dimensional_params,
                                                          operational_status::OPERATIONAL);
        }
        SECTION("critical temperature grid search")
        {
            /** @brief Computed one-dimensional critical temperature domain. */
            const auto op_domain =
                critical_temperature_domain_grid_search(lat, std::vector{create_and_tt()}, one_dimensional_params);
            CHECK(op_domain.size() == 1);
            check_op_domain_params_and_operational_status(op_domain, one_dimensional_params,
                                                          operational_status::OPERATIONAL);
        }
        SECTION("critical temperature random sampling")
        {
            /** @brief Sampled one-dimensional critical temperature domain. */
            const auto op_domain = critical_temperature_domain_random_sampling(lat, std::vector{create_and_tt()}, 1,
                                                                               one_dimensional_params);
            CHECK(op_domain.size() == 1);
            check_op_domain_params_and_operational_status(op_domain, one_dimensional_params,
                                                          operational_status::OPERATIONAL);
        }
    }

    SECTION("grid_search")
    {
        const auto op_domain =
            operational_domain_grid_search(lat, std::vector{create_and_tt()}, op_domain_params, &op_domain_stats);

        // check if the operational domain has the correct size (10 steps in each dimension)
        CHECK(op_domain.size() == 100);

        // for the selected range, all samples should be within the parameters and operational
        check_op_domain_params_and_operational_status(op_domain, op_domain_params, operational_status::OPERATIONAL);

        CHECK(mockturtle::to_seconds(op_domain_stats.time_total) > 0.0);
        CHECK(op_domain_stats.num_simulator_invocations == 400);
        CHECK(op_domain_stats.num_evaluated_parameter_combinations == 100);
        CHECK(op_domain_stats.num_operational_parameter_combinations == 100);
        CHECK(op_domain_stats.num_non_operational_parameter_combinations == 0);
    }
    SECTION("random_sampling")
    {
        const auto op_domain = operational_domain_random_sampling(lat, std::vector{create_and_tt()}, 100,
                                                                  op_domain_params, &op_domain_stats);

        // check if the operational domain has the correct size (max 10 steps in each dimension)
        CHECK(op_domain.size() <= 100);

        // for the selected range, all samples should be within the parameters and operational
        check_op_domain_params_and_operational_status(op_domain, op_domain_params, operational_status::OPERATIONAL);

        CHECK(mockturtle::to_seconds(op_domain_stats.time_total) > 0.0);
        CHECK(op_domain_stats.num_simulator_invocations <= 400);
        CHECK(op_domain_stats.num_evaluated_parameter_combinations <= 100);
        CHECK(op_domain_stats.num_operational_parameter_combinations <= 100);
        CHECK(op_domain_stats.num_non_operational_parameter_combinations == 0);
    }
    SECTION("flood_fill")
    {
        const auto op_domain =
            operational_domain_flood_fill(lat, std::vector{create_and_tt()}, 1, op_domain_params, &op_domain_stats);

        // check if the operational domain has the correct size (10 steps in each dimension)
        CHECK(op_domain.size() == 100);

        // for the selected range, all samples should be within the parameters and operational
        check_op_domain_params_and_operational_status(op_domain, op_domain_params, operational_status::OPERATIONAL);

        CHECK(mockturtle::to_seconds(op_domain_stats.time_total) > 0.0);
        CHECK(op_domain_stats.num_simulator_invocations == 400);
        CHECK(op_domain_stats.num_evaluated_parameter_combinations == 100);
        CHECK(op_domain_stats.num_operational_parameter_combinations == 100);
        CHECK(op_domain_stats.num_non_operational_parameter_combinations == 0);
    }
    SECTION("contour_tracing")
    {
        const auto op_domain = operational_domain_contour_tracing(lat, std::vector{create_and_tt()}, 1,
                                                                  op_domain_params, &op_domain_stats);

        // check if the operational domain has the correct size (max 10 steps in each dimension)
        CHECK(op_domain.size() <= 100);

        // for the selected range, all samples should be within the parameters and operational
        check_op_domain_params_and_operational_status(op_domain, op_domain_params, operational_status::OPERATIONAL);

        CHECK(mockturtle::to_seconds(op_domain_stats.time_total) > 0.0);
        CHECK(op_domain_stats.num_simulator_invocations <= 400);
        CHECK(op_domain_stats.num_evaluated_parameter_combinations <= 100);
        CHECK(op_domain_stats.num_operational_parameter_combinations <= 100);
        CHECK(op_domain_stats.num_non_operational_parameter_combinations == 0);
    }
}

TEST_CASE("AND gate on the H-Si(111)-1x1 surface", "[operational-domain]")
{
    const auto lyt = blueprints::and_gate_111();

    simulation_parameters sim_params{};
    sim_params.base     = 2;
    sim_params.mu_minus = -0.32;

    const operational_domain_params op_domain_params{
        .operational_params = {.sim_params = sim_params},
        .sweep_dimensions   = {{.dimension = sweep_parameter::EPSILON_R, .min = 5.60, .max = 5.61, .step = 0.01},
                               {.dimension = sweep_parameter::LAMBDA_TF, .min = 5.0, .max = 5.01, .step = 0.01}}};

    operational_domain_stats op_domain_stats{};

    SECTION("grid_search")
    {
        const auto op_domain =
            operational_domain_grid_search(lyt, std::vector{create_and_tt()}, op_domain_params, &op_domain_stats);

        // check if the operational domain has the correct size (10 steps in each dimension)
        CHECK(op_domain.size() == 4);

        // for the selected range, all samples should be within the parameters and operational
        check_op_domain_params_and_operational_status(op_domain, op_domain_params, operational_status::OPERATIONAL);

        CHECK(mockturtle::to_seconds(op_domain_stats.time_total) > 0.0);
        CHECK(op_domain_stats.num_simulator_invocations == 16);
        CHECK(op_domain_stats.num_evaluated_parameter_combinations == 4);
        CHECK(op_domain_stats.num_operational_parameter_combinations == 4);
        CHECK(op_domain_stats.num_non_operational_parameter_combinations == 0);
    }
    SECTION("random_sampling")
    {
        const auto op_domain = operational_domain_random_sampling(lyt, std::vector{create_and_tt()}, 100,
                                                                  op_domain_params, &op_domain_stats);

        // check if the operational domain has the correct size (max 10 steps in each dimension)
        CHECK(op_domain.size() <= 100);

        // for the selected range, all samples should be within the parameters and operational
        check_op_domain_params_and_operational_status(op_domain, op_domain_params, operational_status::OPERATIONAL);

        CHECK(mockturtle::to_seconds(op_domain_stats.time_total) > 0.0);
        CHECK(op_domain_stats.num_simulator_invocations == 16);
        CHECK(op_domain_stats.num_evaluated_parameter_combinations == 4);
        CHECK(op_domain_stats.num_operational_parameter_combinations == 4);
        CHECK(op_domain_stats.num_non_operational_parameter_combinations == 0);
    }
    SECTION("flood_fill")
    {
        SECTION("one random sample")
        {
            const auto op_domain =
                operational_domain_flood_fill(lyt, std::vector{create_and_tt()}, 1, op_domain_params, &op_domain_stats);

            // check if the operational domain has the correct size (10 steps in each dimension)
            CHECK(op_domain.size() == 4);

            // for the selected range, all samples should be within the parameters and operational
            check_op_domain_params_and_operational_status(op_domain, op_domain_params, operational_status::OPERATIONAL);

            CHECK(mockturtle::to_seconds(op_domain_stats.time_total) > 0.0);
            CHECK(op_domain_stats.num_simulator_invocations == 16);
            CHECK(op_domain_stats.num_evaluated_parameter_combinations == 4);
            CHECK(op_domain_stats.num_operational_parameter_combinations == 4);
            CHECK(op_domain_stats.num_non_operational_parameter_combinations == 0);
        }
    }
    SECTION("contour_tracing")
    {
        const auto op_domain = operational_domain_contour_tracing(lyt, std::vector{create_and_tt()}, 1,
                                                                  op_domain_params, &op_domain_stats);

        // check if the operational domain has the correct size (max 10 steps in each dimension)
        CHECK(op_domain.size() <= 4);

        // for the selected range, all samples should be within the parameters and operational
        check_op_domain_params_and_operational_status(op_domain, op_domain_params, operational_status::OPERATIONAL);

        CHECK(mockturtle::to_seconds(op_domain_stats.time_total) > 0.0);
        CHECK(op_domain_stats.num_simulator_invocations <= 16);
        CHECK(op_domain_stats.num_evaluated_parameter_combinations <= 4);
        CHECK(op_domain_stats.num_operational_parameter_combinations <= 4);
        CHECK(op_domain_stats.num_non_operational_parameter_combinations == 0);
    }
}

TEST_CASE("AND gate with Bestagon shape and kink states at default physical parameters", "[operational-domain]")
{
    const auto lyt = blueprints::and_gate_with_kink_states();

    simulation_parameters sim_params{};
    sim_params.base     = 2;
    sim_params.mu_minus = -0.32;

    operational_domain_params op_domain_params{
        .operational_params = {.sim_params = sim_params},
        .sweep_dimensions   = {{.dimension = sweep_parameter::EPSILON_R, .min = 4.0, .max = 6.0, .step = 0.4},
                               {.dimension = sweep_parameter::LAMBDA_TF, .min = 4.0, .max = 6.0, .step = 0.4}}};

    operational_domain_stats op_domain_stats{};

    SECTION("grid_search, allow kinks")
    {
        const auto op_domain =
            operational_domain_grid_search(lyt, std::vector{create_and_tt()}, op_domain_params, &op_domain_stats);

        // check if the operational domain has the correct size (10 steps in each dimension)
        CHECK(op_domain.size() == 36);

        CHECK(op_domain_stats.num_evaluated_parameter_combinations == 36);
        CHECK(op_domain_stats.num_operational_parameter_combinations == 3);
        CHECK(op_domain_stats.num_non_operational_parameter_combinations == 33);
    }

    SECTION("grid_search, reject kinks")
    {
        op_domain_params.operational_params.op_condition = is_operational_params::operational_condition::REJECT_KINKS;

        const auto op_domain =
            operational_domain_grid_search(lyt, std::vector{create_and_tt()}, op_domain_params, &op_domain_stats);

        // check if the operational domain has the correct size (10 steps in each dimension)
        CHECK(op_domain.size() == 36);

        CHECK(op_domain_stats.num_evaluated_parameter_combinations == 36);
        CHECK(op_domain_stats.num_operational_parameter_combinations == 0);
        CHECK(op_domain_stats.num_non_operational_parameter_combinations == 36);
    }
}

TEST_CASE("Grid search to determine the operational domain. The operational status is determined by physical "
          "simulation and the efficient but approximate method of pruning only.",
          "[operational-domain]")
{
    const auto lyt = blueprints::bestagon_and();

    simulation_parameters sim_params{};
    sim_params.base     = 2;
    sim_params.mu_minus = -0.32;

    operational_domain_params op_domain_params{
        .operational_params = {.sim_params   = sim_params,
                               .op_condition = is_operational_params::operational_condition::REJECT_KINKS},
        .sweep_dimensions   = {{.dimension = sweep_parameter::EPSILON_R, .min = 4.0, .max = 6.0, .step = 0.4},
                               {.dimension = sweep_parameter::LAMBDA_TF, .min = 4.0, .max = 6.0, .step = 0.4}}};

    operational_domain_stats op_domain_stats{};

    SECTION("grid search, determine operational status with physical simulation")
    {
        const auto op_domain =
            operational_domain_grid_search(lyt, std::vector{create_and_tt()}, op_domain_params, &op_domain_stats);

        // check if the operational domain has the correct size (10 steps in each dimension)
        CHECK(op_domain.size() == 36);

        CHECK(op_domain_stats.num_evaluated_parameter_combinations == 36);
        CHECK(op_domain_stats.num_operational_parameter_combinations == 5);
        CHECK(op_domain_stats.num_non_operational_parameter_combinations == 31);
    }

    SECTION("grid search, determine operational status with only pruning")
    {
        op_domain_params.operational_params.strategy_to_analyze_operational_status =
            is_operational_params::operational_analysis_strategy::FILTER_ONLY;

        const auto op_domain =
            operational_domain_grid_search(lyt, std::vector{create_and_tt()}, op_domain_params, &op_domain_stats);

        // check if the operational domain has the correct size (10 steps in each dimension)
        CHECK(op_domain.size() == 36);

        CHECK(op_domain_stats.num_evaluated_parameter_combinations == 36);
        CHECK(op_domain_stats.num_operational_parameter_combinations == 5);
        CHECK(op_domain_stats.num_non_operational_parameter_combinations == 31);

        // this test was created to cover a special case: Strange behavior was observed when no clone was used in the
        // `is_physical_validity_feasible` function.
        op_domain.for_each(
            [](const auto& pp, [[maybe_unused]] const auto& status)
            {
                REQUIRE(pp.get_parameters().size() == 2);
                CHECK(pp.get_parameters()[0] >= 4.0);
                CHECK(pp.get_parameters()[1] >= 4.0);
            });
    }
}

TEST_CASE("Bestagon AND gate operational domain and temperature computation", "[operational-domain]")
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
        check_op_domain_params_and_operational_status(op_domain, op_domain_params, operational_status::OPERATIONAL);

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
        check_op_domain_params_and_operational_status(op_domain, op_domain_params, operational_status::NON_OPERATIONAL);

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

        check_op_domain_params_and_operational_status(op_domain, op_domain_params, operational_status::OPERATIONAL);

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
        check_op_domain_params_and_operational_status(op_domain, op_domain_params, operational_status::OPERATIONAL);

        CHECK(mockturtle::to_seconds(op_domain_stats.time_total) > 0.0);
        CHECK(op_domain_stats.num_simulator_invocations <= 72);
        CHECK(op_domain_stats.num_evaluated_parameter_combinations <= 9);
        CHECK(op_domain_stats.num_operational_parameter_combinations <= 9);
        CHECK(op_domain_stats.num_non_operational_parameter_combinations == 0);
    }
}

TEST_CASE("Two BDL pair wire with degeneracy for input 1", "[operational-domain]")
{
    layout lyt{};

    lyt.assign_sidb({0, 0, 0}, dot_tag::INPUT);
    lyt.assign_sidb({2, 0, 0}, dot_tag::INPUT);
    lyt.assign_sidb({6, 0, 0}, dot_tag::NORMAL);
    lyt.assign_sidb({8, 0, 0}, dot_tag::NORMAL);
    lyt.assign_sidb({12, 0, 0}, dot_tag::OUTPUT);
    lyt.assign_sidb({14, 0, 0}, dot_tag::OUTPUT);

    lyt.assign_sidb({18, 0, 0}, dot_tag::NORMAL);

    simulation_parameters sim_params{};
    sim_params.base     = 2;
    sim_params.mu_minus = -0.32;

    operational_domain_params op_domain_params{
        .operational_params = {.sim_params = sim_params},
        .sweep_dimensions   = {{.dimension = sweep_parameter::EPSILON_R, .min = 1, .max = 10, .step = 0.1},
                               {.dimension = sweep_parameter::LAMBDA_TF, .min = 1, .max = 10, .step = 0.1}}};

    SECTION("grid search, input is set via the distance of the perturbers")
    {
        operational_domain_stats op_domain_stats{};

        op_domain_params.operational_params.input_bdl_iterator_params.input_bdl_config =
            bdl_input_iterator_params::input_bdl_configuration::PERTURBER_DISTANCE_ENCODED;

        const auto op_domain =
            operational_domain_grid_search(lyt, std::vector{create_id_tt()}, op_domain_params, &op_domain_stats);

        check_op_domain_params_and_operational_status(op_domain, op_domain_params, operational_status::NON_OPERATIONAL);

        CHECK(mockturtle::to_seconds(op_domain_stats.time_total) > 0.0);
        CHECK(op_domain_stats.num_simulator_invocations == 10034);
        CHECK(op_domain_stats.num_evaluated_parameter_combinations == 8281);
        CHECK(op_domain_stats.num_operational_parameter_combinations == 0);
        CHECK(op_domain_stats.num_non_operational_parameter_combinations == 8281);
    }
    SECTION("grid search, input is set via the absence of perturbers")
    {
        operational_domain_stats op_domain_stats{};

        op_domain_params.operational_params.input_bdl_iterator_params.input_bdl_config =
            bdl_input_iterator_params::input_bdl_configuration::PERTURBER_ABSENCE_ENCODED;

        const auto op_domain =
            operational_domain_grid_search(lyt, std::vector{create_id_tt()}, op_domain_params, &op_domain_stats);

        check_op_domain_params_and_operational_status(op_domain, op_domain_params, operational_status::NON_OPERATIONAL);

        CHECK(mockturtle::to_seconds(op_domain_stats.time_total) > 0.0);
        CHECK(op_domain_stats.num_simulator_invocations == 9828);
        CHECK(op_domain_stats.num_evaluated_parameter_combinations == 8281);
        CHECK(op_domain_stats.num_operational_parameter_combinations == 0);
        CHECK(op_domain_stats.num_non_operational_parameter_combinations == 8281);
    }
}

TEST_CASE("Operational domain rejects QuickSim with charged defects", "[operational-domain]")
{
    layout lyt{};
    lyt.assign_defect({0, 0}, defect{defect_type::DB, -1});
    const operational_domain_params params{
        .operational_params = {.sim_engine = engine::QUICKSIM},
        .sweep_dimensions   = {{.dimension = sweep_parameter::EPSILON_R, .min = 5.6, .max = 5.6, .step = 0.1}}};
    CHECK_THROWS_AS(
        operational_domain_grid_search(lyt, std::vector<kitty::dynamic_truth_table>{create_and_tt()}, params),
        std::invalid_argument);
}

TEST_CASE("Operational-domain sweeps reject non-finite and oversized ranges", "[operational-domain]")
{
    const layout              lyt{};
    operational_domain_params params{};
    for (const auto step : {0.0, -0.0})
    {
        params.sweep_dimensions = {{.dimension = sweep_parameter::EPSILON_R, .min = 5.6, .max = 5.6, .step = step}};
        CHECK_THROWS_AS(
            operational_domain_grid_search(lyt, std::vector<kitty::dynamic_truth_table>{create_and_tt()}, params),
            std::invalid_argument);
    }
    for (const auto value : {std::numeric_limits<double>::quiet_NaN(), std::numeric_limits<double>::infinity()})
    {
        for (const auto& range :
             std::vector<operational_domain_value_range>{{.dimension = sweep_parameter::EPSILON_R, .min = value},
                                                         {.dimension = sweep_parameter::EPSILON_R, .max = value},
                                                         {.dimension = sweep_parameter::EPSILON_R, .step = value}})
        {
            params.sweep_dimensions = {range};
            CHECK_THROWS_AS(
                operational_domain_grid_search(lyt, std::vector<kitty::dynamic_truth_table>{create_and_tt()}, params),
                std::invalid_argument);
        }
    }
    params.sweep_dimensions = {
        {.dimension = sweep_parameter::EPSILON_R, .min = 1, .max = 2, .step = std::numeric_limits<double>::min()}};
    CHECK_THROWS_AS(
        operational_domain_grid_search(lyt, std::vector<kitty::dynamic_truth_table>{create_and_tt()}, params),
        std::invalid_argument);
}

TEST_CASE("Operational-domain flood fill requires two dimensions", "[operational-domain]")
{
    const operational_domain_params params{
        .sweep_dimensions = {{.dimension = sweep_parameter::EPSILON_R, .min = 5.0, .max = 5.1, .step = 0.1}}};
    CHECK_THROWS_AS(
        operational_domain_flood_fill(layout{}, std::vector<kitty::dynamic_truth_table>{create_id_tt()}, 0, params),
        std::invalid_argument);
}

TEST_CASE("Operational-domain sweeps preserve distinct parameter identities", "[operational-domain]")
{
    /** @brief Layout whose parameter combinations are evaluated. */
    const layout lyt{blueprints::siqad_and_gate()};
    /** @brief AND specification for the layout. */
    const std::vector spec{create_and_tt()};
    /** @brief Parameters of the sweep under test. */
    operational_domain_params params{
        .operational_params = {.sim_params = simulation_parameters{2, -0.32}},
        .sweep_dimensions = {{.dimension = sweep_parameter::EPSILON_R, .min = 5.6, .max = 5.6000002, .step = 0.0000001},
                             {.dimension = sweep_parameter::LAMBDA_TF, .min = 5.0, .max = 5.0, .step = 0.1}},
        .number_of_threads = 1};

    SECTION("reject colliding coordinates before sampling")
    {
        CHECK_THROWS_AS(operational_domain_grid_search(lyt, spec, params), std::invalid_argument);
        CHECK_THROWS_AS(operational_domain_random_sampling(lyt, spec, 0, params), std::invalid_argument);
        CHECK_THROWS_AS(operational_domain_adaptive_sampling(lyt, spec, 0, params), std::invalid_argument);
        CHECK_THROWS_AS(operational_domain_flood_fill(lyt, spec, 0, params), std::invalid_argument);
        CHECK_THROWS_AS(operational_domain_contour_tracing(lyt, spec, 0, params), std::invalid_argument);
        CHECK_THROWS_AS(critical_temperature_domain_grid_search(lyt, spec, params), std::invalid_argument);
        CHECK_THROWS_AS(critical_temperature_domain_random_sampling(lyt, spec, 0, params), std::invalid_argument);
        CHECK_THROWS_AS(critical_temperature_domain_adaptive_sampling(lyt, spec, 0, params), std::invalid_argument);
        CHECK_THROWS_AS(critical_temperature_domain_flood_fill(lyt, spec, 0, params), std::invalid_argument);
        CHECK_THROWS_AS(critical_temperature_domain_contour_tracing(lyt, spec, 0, params), std::invalid_argument);
    }
    SECTION("reject fine ranges before allocating the grid")
    {
        params.sweep_dimensions.front().max  = 5.7;
        params.sweep_dimensions.front().step = 1e-18;
        CHECK_THROWS_AS(operational_domain_grid_search(lyt, spec, params), std::invalid_argument);
    }
    SECTION("accept singleton sweeps with fine steps")
    {
        params.sweep_dimensions.front().max = 5.6;
        CHECK(operational_domain_grid_search(lyt, spec, params).size() == 1);
    }
    SECTION("accept singleton sweeps after trimming the final step")
    {
        params.sweep_dimensions.front().max  = 5.64;
        params.sweep_dimensions.front().step = 0.07;
        CHECK(operational_domain_grid_search(lyt, spec, params).size() == 1);
    }
    SECTION("reject collisions after distinct coordinates")
    {
        params.sweep_dimensions.front() = {.dimension = sweep_parameter::EPSILON_R,
                                           .min       = 5.6000004,
                                           .max       = 5.6000022,
                                           .step      = 0.0000006};
        CHECK_THROWS_AS(operational_domain_grid_search(lyt, spec, params), std::invalid_argument);
    }
    SECTION("accept fine steps across distinct identity cells")
    {
        params.sweep_dimensions.front() = {.dimension = sweep_parameter::EPSILON_R,
                                           .min       = 5.6000004,
                                           .max       = 5.600001,
                                           .step      = 0.0000006};
        /** @brief Statistics of the parameter sweep. */
        operational_domain_stats stats{};
        CHECK(operational_domain_grid_search(lyt, spec, params, &stats).size() == 2);
        CHECK(stats.num_total_parameter_points == 2);
        CHECK(stats.num_evaluated_parameter_combinations == 2);
    }
}

TEST_CASE("Contour tracing finishes isolated operational points", "[operational-domain]")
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
    SECTION("operational domain")
    {
        /** @brief Domain returned by the sampling algorithm. */
        const auto domain = operational_domain_contour_tracing(lyt, spec, 1024, params, &stats);
        CHECK(domain.contains(parameter_point{{-0.32, 5.6}}).has_value());
    }
    SECTION("critical temperature domain")
    {
        /** @brief Domain returned by the sampling algorithm. */
        const auto domain = critical_temperature_domain_contour_tracing(lyt, spec, 1024, params, &stats);
        CHECK(domain.contains(parameter_point{{-0.32, 5.6}}).has_value());
    }
    CHECK(stats.num_operational_parameter_combinations == 1);
    CHECK(stats.num_evaluated_parameter_combinations == 3);
}

TEST_CASE("Flood fill propagates a worker's storage failure", "[operational-domain]")
{
    /**
     * @brief Stores the seed point and rejects subsequent results to exercise worker failure.
     */
    class failing_domain : public operational_domain
    {
      public:
        /**
         * @brief Stores the seed result.
         * @param point Parameter point to store.
         * @param value Operational status of the point.
         * @throws std::bad_alloc for any point other than the seed.
         */
        void add_value(const parameter_point& point, const std::tuple<operational_status>& value)
        {
            if (point != parameter_point{{5.6, 5.0}})
            {
                throw std::bad_alloc{};
            }
            operational_domain::add_value(point, value);
        }
    };

    const layout                    lat{blueprints::siqad_and_gate()};
    const operational_domain_params params{
        .operational_params = {.sim_params = simulation_parameters{2, -0.32}},
        .sweep_dimensions   = {{.dimension = sweep_parameter::EPSILON_R, .min = 5.6, .max = 5.7, .step = 0.1},
                               {.dimension = sweep_parameter::LAMBDA_TF, .min = 5.0, .max = 5.1, .step = 0.1}},
        .number_of_threads  = 2};
    operational_domain_stats                                                 stats{};
    sidb::simulation::logic::detail::operational_domain_impl<failing_domain> impl{lat, std::vector{create_and_tt()},
                                                                                  params, stats};

    CHECK_THROWS_AS(impl.flood_fill(0, parameter_point{{5.6, 5.0}}), std::bad_alloc);
}

TEST_CASE("Concurrent operational-domain sampling matches grid results", "[operational-domain]")
{
    const layout                    lat{blueprints::siqad_and_gate()};
    const operational_domain_params params{
        .operational_params = {.sim_params = simulation_parameters{2, -0.32}, .sim_engine = engine::QUICKEXACT},
        .sweep_dimensions   = {{.dimension = sweep_parameter::EPSILON_R, .min = 5.5, .max = 5.7, .step = 0.1},
                               {.dimension = sweep_parameter::LAMBDA_TF, .min = 5.0, .max = 5.2, .step = 0.1}},
        .number_of_threads  = 1};
    const auto reference = operational_domain_grid_search(lat, std::vector{create_and_tt()}, params);

    std::barrier                                   start{4};
    std::array<std::future<operational_domain>, 4> calls{};
    for (auto& call : calls)
    {
        call = std::async(std::launch::async,
                          [&]
                          {
                              start.arrive_and_wait();
                              return operational_domain_random_sampling(lat, std::vector{create_and_tt()}, 64, params);
                          });
    }
    for (auto& call : calls)
    {
        const auto sampled = call.get();
        CHECK_FALSE(sampled.empty());
        CHECK(sampled.size() <= reference.size());
        sampled.for_each(
            [&](const auto& point, const auto& value)
            {
                const auto expected = reference.contains(point);
                REQUIRE(expected.has_value());
                CHECK(*expected == value);
            });
    }
}

TEST_CASE("Operational domain reports progress", "[operational-domain]")
{
    const auto lyt = blueprints::siqad_or_gate();

    progress_recorder rec{};

    operational_domain_stats stats{};

    operational_domain_params params{
        .operational_params = {.sim_params                = simulation_parameters{3, -0.28},
                               .input_bdl_iterator_params = {.bdl_wire_params = {.threshold_bdl_interdistance = 1.5}},
                               .op_condition = is_operational_params::operational_condition::TOLERATE_KINKS},
        .sweep_dimensions   = {{.dimension = sweep_parameter::EPSILON_R, .min = 7, .max = 8, .step = 0.25},
                               {.dimension = sweep_parameter::LAMBDA_TF, .min = 5.5, .max = 6, .step = 0.25}},
        .on_progress        = rec.callback()};

    SECTION("single worker reports activity")
    {
        params.number_of_threads = 1;
        bool        active_seen{};
        bool        valid_worker{true};
        std::size_t completed{};
        std::size_t total{};
        bool        active{};
        params.on_worker_progress = [&](const std::size_t id, const std::size_t workers, std::string_view,
                                        const std::size_t done, const std::size_t budget, const bool running)
        {
            valid_worker = valid_worker && id == 0 && workers == 1;
            active_seen  = active_seen || running;
            completed    = done;
            total        = budget;
            active       = running;
        };

        /** @brief Search algorithm under test. */
        const auto method = GENERATE(std::string_view{"grid search"}, std::string_view{"random sampling"});
        CAPTURE(method);
        if (method == "grid search")
        {
            static_cast<void>(operational_domain_grid_search(lyt, std::vector{create_or_tt()}, params, &stats));
        }
        else
        {
            static_cast<void>(operational_domain_random_sampling(lyt, std::vector{create_or_tt()}, 5, params, &stats));
        }

        CHECK(valid_worker);
        CHECK(active_seen);
        CHECK_FALSE(active);
        CHECK(completed == stats.num_evaluated_parameter_combinations);
        CHECK(total == completed);
    }

    SECTION("grid search")
    {
        const auto op_domain = operational_domain_grid_search(lyt, std::vector{create_or_tt()}, params, &stats);

        CHECK(op_domain.size() == 15);
        REQUIRE(rec.is_consistent("parameter points"));
        CHECK(rec.final_count("parameter points") == stats.num_evaluated_parameter_combinations);
        CHECK(rec.reports_of("parameter points").back().total == 15);
    }

    SECTION("random sampling")
    {
        const auto op_domain = operational_domain_random_sampling(lyt, std::vector{create_or_tt()}, 5, params, &stats);

        REQUIRE(rec.is_consistent("parameter points"));
        CHECK(rec.final_count("parameter points") == stats.num_evaluated_parameter_combinations);
        CHECK(rec.reports_of("parameter points").back().total == op_domain.size());
    }

    SECTION("flood fill")
    {
        const auto op_domain = operational_domain_flood_fill(lyt, std::vector{create_or_tt()}, 1, params, &stats);

        // the number of points to evaluate is unknown in advance
        REQUIRE(rec.is_consistent("parameter points"));
        CHECK(rec.final_count("parameter points") == stats.num_evaluated_parameter_combinations);
        CHECK(rec.reports_of("parameter points").back().total == 0);
    }
}

TEST_CASE("Parameter hashes distribute regular sweeps across partitions", "[operational-domain]")
{
    std::unordered_set<std::size_t> partitions{};
    for (auto x = 0u; x < 8; ++x)
    {
        for (auto y = 0u; y < 8; ++y)
        {
            for (auto z = 0u; z < 8; ++z)
            {
                const parameter_point point{{5.6 + (x * 0.1024), 5.0 + (y * 0.1024), -0.32 + (z * 0.004096)}};
                partitions.insert(std::hash<parameter_point>{}(point) % 256);
            }
        }
    }
    // Partitioned processing must not serialize this regular grid onto one lock.
    CHECK(partitions.size() > 1);
}

TEST_CASE("Parallel contour surfaces preserve classifications and avoid duplicate simulations", "[operational-domain]")
{
    const layout lyt{blueprints::siqad_and_gate()};

    operational_domain_params params{
        .operational_params = {.sim_params = simulation_parameters{2, -0.32}},
        .sweep_dimensions   = {{.dimension = sweep_parameter::EPSILON_R, .min = 5.6, .max = 5.6004, .step = 0.0001},
                               {.dimension = sweep_parameter::LAMBDA_TF, .min = 5.0, .max = 5.0004, .step = 0.0001},
                               {.dimension = sweep_parameter::MU_MINUS, .min = -0.32, .max = -0.3196, .step = 0.0001}}};
    const auto reference = operational_domain_grid_search(lyt, std::vector{create_and_tt()}, params);
    // Every sample reaches this full region; its five-step extent puts every point within the boundary search.
    REQUIRE(reference.size() == 125);
    reference.for_each([](const auto&, const auto& value)
                       { REQUIRE(std::get<0>(value) == operational_status::OPERATIONAL); });
    for (const auto threads : {1u, 2u, 8u})
    {
        CAPTURE(threads);
        params.number_of_threads = threads;
        for (const auto samples : {1u, 2000u})
        {
            CAPTURE(samples);
            operational_domain_stats                                                     stats{};
            sidb::simulation::logic::detail::operational_domain_impl<operational_domain> impl{
                lyt, std::vector{create_and_tt()}, params, stats};
            const auto domain = impl.contour_tracing(samples);
            CHECK(stats.num_operational_parameter_combinations > 0);
            CHECK(stats.num_evaluated_parameter_combinations == domain.size());
            domain.for_each(
                [&reference](const auto& pp, const auto& status)
                {
                    CAPTURE(pp.get_parameters());
                    CHECK(reference.contains(pp) == std::optional{status});
                });
            const auto inferred = impl.inferred_operational_parameter_points();
            for (const auto& pp : inferred)
            {
                CAPTURE(pp.get_parameters());
                CHECK(reference.contains(pp) == std::optional{std::tuple{operational_status::OPERATIONAL}});
            }
            reference.for_each(
                [&domain, &inferred](const auto& pp, const auto& status)
                {
                    CAPTURE(pp.get_parameters());
                    if (std::get<0>(status) == operational_status::OPERATIONAL)
                    {
                        CHECK((domain.contains(pp).has_value() || std::ranges::find(inferred, pp) != inferred.end()));
                    }
                });
        }
    }
}

TEST_CASE("Contour surfaces infer unsimulated interiors without crossing non-operational points",
          "[operational-domain]")
{
    const layout lyt{blueprints::siqad_and_gate()};

    operational_domain_params params{
        .sweep_dimensions  = {{.dimension = sweep_parameter::EPSILON_R, .min = 4.6, .max = 6.6, .step = 0.2},
                              {.dimension = sweep_parameter::LAMBDA_TF, .min = 4.6, .max = 6.6, .step = 0.2},
                              {.dimension = sweep_parameter::MU_MINUS, .min = -0.38, .max = -0.26, .step = 0.01}},
        .number_of_threads = 1};
    operational_domain_stats reference_stats{};
    const auto reference = operational_domain_grid_search(lyt, std::vector{create_and_tt()}, params, &reference_stats);
    REQUIRE(reference.size() == 1573);
    REQUIRE(reference_stats.num_non_operational_parameter_combinations > 0);

    const parameter_point               interior_seed{{5.6, 5.6, -0.32}};
    const parameter_point               surface_seed{{5.8, 4.6, -0.34}};
    std::optional<operational_domain>   serial_domain{};
    std::unordered_set<parameter_point> serial_inferred{};
    for (const auto threads : {1u, 2u, 8u})
    {
        CAPTURE(threads);
        params.number_of_threads = threads;
        operational_domain_stats                                                     stats{};
        sidb::simulation::logic::detail::operational_domain_impl<operational_domain> impl{
            lyt, std::vector{create_and_tt()}, params, stats};
        const auto domain   = impl.trace_boundary_surface(0, {interior_seed, surface_seed, interior_seed});
        const auto inferred = impl.inferred_operational_parameter_points();
        const std::unordered_set<parameter_point> inferred_set{inferred.cbegin(), inferred.cend()};
        CHECK(inferred.size() == inferred_set.size());

        CHECK(stats.num_evaluated_parameter_combinations == domain.size());
        CHECK(inferred_set.contains(interior_seed));
        CHECK(inferred_set.contains(surface_seed));
        CHECK(std::ranges::any_of(inferred, [&domain](const auto& pp) { return !domain.contains(pp).has_value(); }));
        for (const auto& pp : inferred)
        {
            CAPTURE(pp.get_parameters());
            CHECK(reference.contains(pp) == std::optional{std::tuple{operational_status::OPERATIONAL}});
        }
        domain.for_each(
            [&reference](const auto& pp, const auto& status)
            {
                CAPTURE(pp.get_parameters());
                CHECK(reference.contains(pp) == std::optional{status});
            });

        if (serial_domain.has_value())
        {
            CHECK(inferred_set == serial_inferred);
            CHECK(domain.size() == serial_domain->size());
            domain.for_each(
                [&serial_domain](const auto& pp, const auto& status)
                {
                    CAPTURE(pp.get_parameters());
                    CHECK(serial_domain->contains(pp) == std::optional{status});
                });
        }
        else
        {
            serial_domain   = domain;
            serial_inferred = inferred_set;
        }
    }
}

TEST_CASE("Parallel contour interiors preserve coverage and propagate worker failures", "[operational-domain]")
{
    const layout              lyt{blueprints::siqad_and_gate()};
    operational_domain_params params{
        .sweep_dimensions =
            {{.dimension = sweep_parameter::EPSILON_R, .min = 5.6, .max = 5.6016, .step = 0.0001},
             {.dimension = sweep_parameter::LAMBDA_TF, .min = 5.0, .max = 5.0016, .step = 0.0001},
             {.dimension = sweep_parameter::MU_MINUS, .min = -0.32, .max = -0.32 + (16 * 0.0001), .step = 0.0001}},
        .number_of_threads = 1};
    const parameter_point seed{{5.6008, 5.0008, -0.32 + (8 * 0.0001)}};

    SECTION("recovers the full region with unsimulated interior points")
    {
        const auto reference = operational_domain_grid_search(lyt, std::vector{create_and_tt()}, params);
        REQUIRE(reference.size() == 4913);
        reference.for_each([](const auto&, const auto& value)
                           { REQUIRE(std::get<0>(value) == operational_status::OPERATIONAL); });
        std::optional<operational_domain>   serial_domain{};
        std::unordered_set<parameter_point> serial_inferred{};
        for (const auto threads : {1u, 8u})
        {
            CAPTURE(threads);
            params.number_of_threads = threads;
            operational_domain_stats                                                     stats{};
            sidb::simulation::logic::detail::operational_domain_impl<operational_domain> impl{
                lyt, std::vector{create_and_tt()}, params, stats};
            const auto                                domain   = impl.trace_boundary_surface(0, {seed});
            const auto                                inferred = impl.inferred_operational_parameter_points();
            const std::unordered_set<parameter_point> inferred_set{inferred.cbegin(), inferred.cend()};
            CHECK(inferred.size() == inferred_set.size());
            CHECK(domain.size() < reference.size());
            CHECK(stats.num_evaluated_parameter_combinations == domain.size());
            reference.for_each(
                [&](const auto& pp, const auto& status)
                {
                    CAPTURE(pp.get_parameters());
                    if (const auto known = domain.contains(pp); known.has_value())
                    {
                        CHECK(*known == status);
                    }
                    else
                    {
                        CHECK(inferred_set.contains(pp));
                    }
                });
            for (const auto& pp : inferred)
            {
                CAPTURE(pp.get_parameters());
                CHECK(reference.contains(pp) == std::optional{std::tuple{operational_status::OPERATIONAL}});
            }
            if (serial_domain.has_value())
            {
                CHECK(inferred_set == serial_inferred);
                CHECK(domain.size() == serial_domain->size());
                domain.for_each(
                    [&](const auto& pp, const auto& status)
                    {
                        CAPTURE(pp.get_parameters());
                        CHECK(serial_domain->contains(pp) == std::optional{status});
                    });
            }
            else
            {
                serial_domain   = domain;
                serial_inferred = inferred_set;
            }
        }
    }

    SECTION("joins inference workers before propagating a lookup failure")
    {
        /**
         * @brief Rejects a deep interior lookup during inference.
         */
        class failing_interior_domain : public operational_domain
        {
          public:
            /**
             * @brief Reads cached classifications, with an injected failure away from the surface and seed line.
             * @param pp Parameter point to look up.
             * @return The cached classification, if present.
             * @throws std::bad_alloc when inference reaches the selected interior point.
             */
            [[nodiscard]] std::optional<std::tuple<operational_status>> contains(const parameter_point& pp) const
            {
                if (pp == parameter_point{{5.6004, 5.0004, -0.3196}})
                {
                    throw std::bad_alloc{};
                }
                return operational_domain::contains(pp);
            }
        };
        for (const auto threads : {2u, 8u})
        {
            params.number_of_threads = threads;
            operational_domain_stats                                                          stats{};
            sidb::simulation::logic::detail::operational_domain_impl<failing_interior_domain> impl{
                lyt, std::vector{create_and_tt()}, params, stats};
            CHECK_THROWS_AS(impl.trace_boundary_surface(0, {seed}), std::bad_alloc);
        }
    }
}

TEST_CASE("Contour surface tracing propagates a worker's storage failure", "[operational-domain]")
{
    /**
     * @brief Accepts sampling and the first-axis boundary search, then rejects surface expansion.
     */
    class failing_surface_domain : public operational_domain
    {
      public:
        /**
         * @brief Stores points on the seed's first-axis line.
         * @param point Parameter point to store.
         * @param value Operational status of the point.
         * @throws std::bad_alloc when a worker expands beyond that line.
         */
        void add_value(const parameter_point& point, const std::tuple<operational_status>& value)
        {
            if (!seed.has_value())
            {
                seed = point;
            }
            if (point.get_parameters().at(1) != seed->get_parameters().at(1) ||
                point.get_parameters().at(2) != seed->get_parameters().at(2))
            {
                throw std::bad_alloc{};
            }
            operational_domain::add_value(point, value);
        }

      private:
        /**
         * @brief The single random sample, written before surface workers start.
         */
        std::optional<parameter_point> seed{};
    };

    const layout              lyt{blueprints::siqad_and_gate()};
    operational_domain_params params{
        .operational_params = {.sim_params = simulation_parameters{2, -0.32}},
        .sweep_dimensions   = {{.dimension = sweep_parameter::EPSILON_R, .min = 5.6, .max = 5.6001, .step = 0.0001},
                               {.dimension = sweep_parameter::LAMBDA_TF, .min = 5.0, .max = 5.0001, .step = 0.0001},
                               {.dimension = sweep_parameter::MU_MINUS, .min = -0.32, .max = -0.3199, .step = 0.0001}}};
    const auto reference = operational_domain_grid_search(lyt, std::vector{create_and_tt()}, params);
    REQUIRE(reference.size() == 8);
    reference.for_each([](const auto&, const auto& value)
                       { REQUIRE(std::get<0>(value) == operational_status::OPERATIONAL); });

    for (const auto threads : {1u, 2u, 8u})
    {
        params.number_of_threads = threads;
        operational_domain_stats                                                         stats{};
        sidb::simulation::logic::detail::operational_domain_impl<failing_surface_domain> impl{
            lyt, std::vector{create_and_tt()}, params, stats};
        CHECK_THROWS_AS(impl.contour_tracing(1), std::bad_alloc);
    }
}

TEST_CASE("Adaptive sampling of the BDL wire operational domain", "[operational-domain]")
{
    const auto lat = blueprints::bdl_wire();

    simulation_parameters sim_params{};
    sim_params.base = 2;

    // 16 x 16 grid with 80 operational points
    operational_domain_params params{
        .operational_params = {.sim_params = sim_params},
        .sweep_dimensions   = {{.dimension = sweep_parameter::EPSILON_R, .min = 0.5, .max = 4.25, .step = 0.25},
                               {.dimension = sweep_parameter::LAMBDA_TF, .min = 0.5, .max = 4.25, .step = 0.25}}};

    const auto reference = operational_domain_grid_search(lat, std::vector{create_id_tt()}, params);
    REQUIRE(reference.size() == 256);

    operational_domain_stats stats{};

    SECTION("samples exactly the budget of distinct grid points with correct statuses")
    {
        const auto op_domain =
            operational_domain_adaptive_sampling(lat, std::vector{create_id_tt()}, 100, params, &stats);

        CHECK(op_domain.size() == 100);
        CHECK(stats.num_evaluated_parameter_combinations == 100);
        CHECK(stats.num_total_parameter_points == 256);
        CHECK(stats.num_operational_parameter_combinations + stats.num_non_operational_parameter_combinations == 100);

        op_domain.for_each([&reference](const auto& pp, const auto& status)
                           { CHECK(reference.contains(pp) == status); });
    }
    SECTION("samples denser in the operational domain than uniform sampling")
    {
        // uniform sampling hits 80 / 256 = 31 % operational points, i.e., 155 of 500 samples, with a standard
        // deviation of about 10. The adaptive sampler hits about 220; 185 is three deviations above uniform
        std::size_t operational{};
        for (auto run = 0; run < 5; ++run)
        {
            static_cast<void>(
                operational_domain_adaptive_sampling(lat, std::vector{create_id_tt()}, 100, params, &stats));
            operational += stats.num_operational_parameter_combinations;
        }
        CHECK(operational > 185);
    }
    SECTION("a budget covering the grid reproduces grid search")
    {
        const auto op_domain = operational_domain_adaptive_sampling(
            lat, std::vector{create_id_tt()}, std::numeric_limits<std::size_t>::max(), params, &stats);

        CHECK(op_domain.size() == 256);
        CHECK(stats.num_operational_parameter_combinations == 80);
        op_domain.for_each([&reference](const auto& pp, const auto& status)
                           { CHECK(reference.contains(pp) == status); });
    }
    SECTION("zero samples")
    {
        CHECK(operational_domain_adaptive_sampling(lat, std::vector{create_id_tt()}, 0, params, &stats).empty());
        CHECK(stats.num_evaluated_parameter_combinations == 0);
    }
    SECTION("one and three dimensions")
    {
        params.sweep_dimensions.resize(1);
        CHECK(operational_domain_adaptive_sampling(lat, std::vector{create_id_tt()}, 10, params).size() == 10);

        params.sweep_dimensions = {{.dimension = sweep_parameter::EPSILON_R, .min = 0.5, .max = 4.25, .step = 0.25},
                                   {.dimension = sweep_parameter::LAMBDA_TF, .min = 0.5, .max = 4.25, .step = 0.25},
                                   {.dimension = sweep_parameter::MU_MINUS, .min = -0.35, .max = -0.29, .step = 0.01}};
        CHECK(operational_domain_adaptive_sampling(lat, std::vector{create_id_tt()}, 50, params).size() == 50);
    }
    SECTION("invalid parameters")
    {
        params.sweep_dimensions.clear();
        CHECK_THROWS_AS(operational_domain_adaptive_sampling(lat, std::vector{create_id_tt()}, 10, params),
                        std::invalid_argument);
    }
}

TEST_CASE("Seeded operational domain sampling is reproducible", "[operational-domain]")
{
    const auto lat  = blueprints::bdl_wire();
    const auto spec = std::vector{create_id_tt()};

    simulation_parameters sim_params{};
    sim_params.base = 2;

    // 16 x 16 grid with 80 operational points
    operational_domain_params params{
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
                           { return operational_domain_random_sampling(lat, spec, 50, ps, st); });
        check_reproducible([&](const auto& ps, auto* st)
                           { return critical_temperature_domain_random_sampling(lat, spec, 50, ps, st); });
    }
    SECTION("adaptive sampling")
    {
        check_reproducible([&](const auto& ps, auto* st)
                           { return operational_domain_adaptive_sampling(lat, spec, 50, ps, st); });
        check_reproducible([&](const auto& ps, auto* st)
                           { return critical_temperature_domain_adaptive_sampling(lat, spec, 50, ps, st); });
    }
    SECTION("flood fill")
    {
        check_reproducible([&](const auto& ps, auto* st)
                           { return operational_domain_flood_fill(lat, spec, 10, ps, st); });
        check_reproducible([&](const auto& ps, auto* st)
                           { return critical_temperature_domain_flood_fill(lat, spec, 10, ps, st); });
    }
    SECTION("contour tracing")
    {
        check_reproducible([&](const auto& ps, auto* st)
                           { return operational_domain_contour_tracing(lat, spec, 10, ps, st); });
        check_reproducible([&](const auto& ps, auto* st)
                           { return critical_temperature_domain_contour_tracing(lat, spec, 10, ps, st); });
    }
    SECTION("different seeds select different samples")
    {
        const auto first = operational_domain_random_sampling(lat, spec, 50, params);
        params.seed      = 43;
        const auto other = operational_domain_random_sampling(lat, spec, 50, params);

        std::size_t shared{};
        first.for_each([&other, &shared](const auto& pp, const auto&) { shared += other.contains(pp).has_value(); });
        CHECK(shared < first.size());
    }
}
