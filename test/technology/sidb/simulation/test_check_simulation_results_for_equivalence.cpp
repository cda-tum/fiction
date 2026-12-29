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
 * @brief Tests for `fiction/technology/sidb/simulation/check_simulation_results_for_equivalence.hpp`.
 * @author Jan Drewniok (Drewniok)
 * @author Willem Lambooy (wlambooy)
 * @author Marcel Walter (marcelwa)
 */

#include <catch2/catch_message.hpp>
#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>

#include <fiction/technology/sidb/charge_distribution.hpp>
#include <fiction/technology/sidb/lattice.hpp>
#include <fiction/technology/sidb/layout.hpp>
#include <fiction/technology/sidb/model/charge_state.hpp>
#include <fiction/technology/sidb/simulation/check_simulation_results_for_equivalence.hpp>
#include <fiction/technology/sidb/simulation/potential_landscape.hpp>
#include <fiction/technology/sidb/simulation/result.hpp>
#include <fiction/utils/math/math_utils.hpp>

#include <cmath>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <string_view>

using namespace fiction;
using namespace fiction::sidb;
using namespace fiction::sidb::model;
using namespace fiction::sidb::simulation;

TEST_CASE("Simulation equivalence requires energies within tolerance", "[equivalence-check-for-simulation-results]")
{
    using limits                           = std::numeric_limits<double>;
    const auto [first, second, equivalent] = GENERATE(Catch::Generators::table<double, double, bool>(
        {{0.0, utils::math::ERROR_MARGIN, true},
         {0.0, std::nextafter(utils::math::ERROR_MARGIN, limits::infinity()), false},
         {0.0, limits::quiet_NaN(), false},
         {limits::quiet_NaN(), limits::quiet_NaN(), false},
         {limits::infinity(), limits::infinity(), false},
         {-limits::infinity(), -limits::infinity(), false}}));
    CAPTURE(first, second);

    layout lyt{};
    lyt.assign_sidb(site_at_row(0, 0), dot_tag::NORMAL);
    result left{};
    left.lyt = lyt;
    left.charge_distributions.emplace_back(lyt);
    auto right = left;
    left.charge_distributions.front().assign_energy(first);
    right.charge_distributions.front().assign_energy(second);
    CHECK(check_simulation_results_for_equivalence(left, right) == equivalent);
}

TEST_CASE("Simulation equivalence compares distributions and layout", "[equivalence-check-for-simulation-results]")
{
    layout lyt1{};
    lyt1.assign_sidb(site_at_row(0, 0), dot_tag::NORMAL);
    lyt1.assign_sidb(site_at_row(0, 1), dot_tag::NORMAL);
    lyt1.assign_sidb(site_at_row(0, 2), dot_tag::NORMAL);
    lyt1.assign_sidb(site_at_row(0, 3), dot_tag::NORMAL);

    const potential_landscape land{lyt1};

    auto       cd1 = land.evaluate(charge_distribution{lyt1, charge_state::NEGATIVE});
    const auto cd2 = land.evaluate(charge_distribution{lyt1, charge_state::NEUTRAL});

    result results1{};
    result results2{};
    results1.lyt = lyt1;
    results2.lyt = lyt1;

    results1.charge_distributions = {cd1, cd2};
    results2.charge_distributions = {cd2, cd1};

    SECTION("equivalence")
    {
        CHECK(check_simulation_results_for_equivalence(results1, results2));
    }

    SECTION("non-equivalence with respect to distributions with different charge states")
    {
        cd1.assign_charge_state(site_at_row(0, 0), charge_state::POSITIVE);
        results1.charge_distributions = {cd1, cd2};
        CHECK_FALSE(check_simulation_results_for_equivalence(results1, results2));
    }

    SECTION("non-equivalence with respect to distributions with same charge state but different energy")
    {
        cd1.assign_energy(0.0);
        results1.charge_distributions = {cd1, cd2};
        CHECK_FALSE(check_simulation_results_for_equivalence(results1, results2));
    }

    SECTION("non-equivalence due to different number of solutions")
    {
        results1.charge_distributions = {cd1};
        CHECK_FALSE(check_simulation_results_for_equivalence(results1, results2));
    }

    SECTION("non-equivalence due to different number of SiDBs")
    {
        auto lyt2 = lyt1;
        lyt2.assign_sidb(site_at_row(4, 2), dot_tag::NORMAL);
        lyt2.assign_sidb(site_at_row(4, 3), dot_tag::NORMAL);
        results2.lyt                  = lyt2;
        results2.charge_distributions = {charge_distribution{lyt2, charge_state::NEUTRAL},
                                         charge_distribution{lyt2, charge_state::NEGATIVE}};
        CHECK_FALSE(check_simulation_results_for_equivalence(results1, results2));
    }

    SECTION("non-equivalence due to duplication in first solution")
    {
        results1.charge_distributions = {charge_distribution{lyt1}, charge_distribution{lyt1}};
        CHECK_FALSE(check_simulation_results_for_equivalence(results1, results2));
    }
    SECTION("non-equivalence due to duplication in second solution")
    {
        results2.charge_distributions = {charge_distribution{lyt1}, charge_distribution{lyt1}};
        CHECK_FALSE(check_simulation_results_for_equivalence(results1, results2));
    }
    SECTION("non-equivalence due to different charge states of the first and the second solution")
    {
        results1.charge_distributions = {charge_distribution{lyt1}};
        results2.charge_distributions = {charge_distribution{lyt1}};
        results2.charge_distributions.at(0).assign_charge_state(site_at_row(0, 0), charge_state::POSITIVE);
        CHECK_FALSE(check_simulation_results_for_equivalence(results1, results2));
    }
}

TEST_CASE("Simulation equivalence beyond the charge-index range", "[equivalence-check-for-simulation-results]")
{
    // Base-3 digits of 2^64 collide with zero in a 64-bit charge index.
    constexpr std::string_view digits{"11112220022122120101211020120210210211221"};
    layout                     lyt{};
    for (std::size_t i = 0; i < digits.size(); ++i)
    {
        lyt.assign_sidb({static_cast<int32_t>(i), 0}, dot_tag::NORMAL);
    }
    const charge_distribution zero{lyt};
    auto                      wrapped = zero;
    for (std::size_t i = 0; i < digits.size(); ++i)
    {
        wrapped.assign_charge_state_by_index(i, sign_to_charge_state(static_cast<int8_t>(digits[i] - '1')));
    }
    REQUIRE(zero.charge_index(3) == wrapped.charge_index(3));
    result res{};
    res.lyt                  = lyt;
    res.charge_distributions = {zero, wrapped};
    CHECK(check_simulation_results_for_equivalence(res, res));
    auto reordered                 = res;
    reordered.charge_distributions = {wrapped, zero};
    CHECK(check_simulation_results_for_equivalence(res, reordered));
    reordered.charge_distributions = {zero, zero};
    CHECK_FALSE(check_simulation_results_for_equivalence(res, reordered));
}

TEST_CASE("Simulation equivalence compares distribution sites", "[equivalence-check-for-simulation-results]")
{
    layout lyt{};
    lyt.assign_sidb({0, 0}, dot_tag::NORMAL);
    layout shifted{};
    shifted.assign_sidb({1, 0}, dot_tag::NORMAL);
    result first{};
    first.charge_distributions  = {charge_distribution{lyt}};
    auto second                 = first;
    second.charge_distributions = {charge_distribution{shifted}};
    CHECK_FALSE(check_simulation_results_for_equivalence(first, second));
}
