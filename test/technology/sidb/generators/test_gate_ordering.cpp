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
 * @brief Tests for `fiction/technology/sidb/generators/gate_ordering.hpp`.
 * @author Willem Lambooy (wlambooy)
 */

#include <catch2/catch_test_macros.hpp>

#include <fiction/technology/sidb/charge_distribution.hpp>
#include <fiction/technology/sidb/generators/gate_ordering.hpp>
#include <fiction/technology/sidb/layout.hpp>
#include <fiction/technology/sidb/model/charge_state.hpp>
#include <fiction/technology/sidb/simulation/result.hpp>
#include <fiction/utils/math/math_utils.hpp>

#include <cmath>
#include <limits>
#include <stdexcept>
#include <vector>

using namespace fiction;
using namespace fiction::sidb;
using namespace fiction::sidb::generators;
using namespace fiction::sidb::model;
using namespace fiction::sidb::simulation;

TEST_CASE("Ground-state isolation measures the gap to the first excited level for each input", "[gate-ordering]")
{
    layout lyt{};
    lyt.assign_sidb({0, 0, 0});
    charge_distribution ground{lyt};
    charge_distribution degenerate{lyt, charge_state::NEUTRAL};
    charge_distribution excited{lyt, charge_state::POSITIVE};
    ground.assign_energy(-3.0);
    degenerate.assign_energy(-3.0 + utils::math::ERROR_MARGIN / 2);
    excited.assign_energy(-1.0);
    result first{.lyt = lyt, .charge_distributions = {excited, degenerate, ground}};
    excited.assign_energy(1.0);
    result second{.lyt = lyt, .charge_distributions = {ground, excited}};
    result isolated{.lyt = lyt, .charge_distributions = {ground, degenerate}};

    const auto scores = ground_state_isolation({first, second, isolated});
    CHECK(scores.minimum == 2.0);
    CHECK(scores.average == 3.0);

    const auto infinite = ground_state_isolation({isolated});
    CHECK(infinite.minimum == std::numeric_limits<double>::infinity());
    CHECK(infinite.average == infinite.minimum);

    CHECK_THROWS_AS(ground_state_isolation({}), std::invalid_argument);
    CHECK_THROWS_AS(ground_state_isolation({result{}}), std::invalid_argument);
    first.charge_distributions.front().assign_energy(std::numeric_limits<double>::quiet_NaN());
    CHECK_THROWS_AS(ground_state_isolation({first}), std::invalid_argument);
}
