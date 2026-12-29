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
 * @brief Tests for `fiction/technology/sidb/simulation/analysis/occupation_probability_of_excited_states.hpp`.
 * @author Jan Drewniok (Drewniok)
 * @author Marcel Walter (marcelwa)
 */

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>

#include <fiction/technology/sidb/simulation/analysis/calculate_energy_and_state_type.hpp>
#include <fiction/technology/sidb/simulation/analysis/energy_distribution.hpp>
#include <fiction/technology/sidb/simulation/analysis/occupation_probability_of_excited_states.hpp>
#include <fiction/utils/math/math_utils.hpp>

#include <cmath>

using namespace fiction;
using namespace fiction::sidb::simulation::analysis;
using namespace fiction::utils::math;

TEST_CASE("Ground states keep their weight at tiny positive temperatures", "[occupation-probability-erroneous]")
{
    /** @brief Positive temperature at which the thermal energy in joules underflows. */
    constexpr double            temperature{1e-303};
    const energy_and_state_type levels{{0.0, state_type::ACCEPTED}, {0.0, state_type::REJECTED}};
    CHECK(occupation_probability_gate_based(levels, temperature) == 0.5);

    energy_distribution distribution{};
    distribution.add_energy_state({0.0, 1});
    distribution.add_energy_state({0.1, 1});
    CHECK(occupation_probability_non_gate_based(distribution, temperature) == 0.0);
}

TEST_CASE("Excited-state occupation includes levels at the tolerance boundary", "[occupation-probability-erroneous]")
{
    constexpr auto      temperature = 0.1;
    energy_distribution distribution{};
    distribution.add_energy_state({0.0, 1});
    const auto nearer = std::nextafter(ERROR_MARGIN, 0.0);
    distribution.add_energy_state({nearer, 1});
    distribution.add_energy_state({ERROR_MARGIN, 1});

    const auto near_weight    = calculate_boltzmann_factor(nearer, 0.0, temperature);
    const auto excited_weight = calculate_boltzmann_factor(ERROR_MARGIN, 0.0, temperature);
    CHECK_THAT(occupation_probability_non_gate_based(distribution, temperature),
               Catch::Matchers::WithinAbs(excited_weight / (1.0 + near_weight + excited_weight), 1e-12));
}

TEST_CASE("occupation probability of all erroneous charge distribution states", "[occupation-probability-erroneous]")
{
    SECTION("empty energy distribution")
    {
        const energy_and_state_type est{};

        CHECK(occupation_probability_gate_based(est, 10) == 0.0);
        CHECK(occupation_probability_gate_based(est, 0.01) == 0.0);

        energy_distribution distribution{};
        distribution.add_energy_state(energy_state(0.1, 2));

        CHECK(round_to_n_decimal_places(occupation_probability_non_gate_based(distribution, 10.0), 6) == 0.0);
        CHECK(round_to_n_decimal_places(occupation_probability_non_gate_based(distribution, 0.01), 6) == 0.0);
    }

    SECTION("one state with degeneracy")
    {
        energy_and_state_type est{};
        est.emplace_back(0.1, state_type::ACCEPTED);
        est.emplace_back(0.1, state_type::REJECTED);

        CHECK(occupation_probability_gate_based(est, 10) == 0.5);
        CHECK(occupation_probability_gate_based(est, 0.01) == 0.5);

        energy_distribution distribution{};
        distribution.add_energy_state(energy_state(0.1, 2));

        CHECK(round_to_n_decimal_places(occupation_probability_non_gate_based(distribution, 10), 6) == 0);
        CHECK(round_to_n_decimal_places(occupation_probability_non_gate_based(distribution, 0.01), 6) == 0);
    }

    SECTION("a few states with degeneracy")
    {
        energy_and_state_type est{};
        est.emplace_back(0.1, state_type::ACCEPTED);
        est.emplace_back(0.1, state_type::REJECTED);

        est.emplace_back(0.2, state_type::ACCEPTED);
        est.emplace_back(0.2, state_type::ACCEPTED);

        CHECK(occupation_probability_gate_based(est, 0.001) == 0.5);

        energy_distribution distribution{};
        distribution.add_energy_state(energy_state(0.1, 2));
        distribution.add_energy_state(energy_state(0.2, 2));

        CHECK(occupation_probability_non_gate_based(distribution, 0.001) == 0.0);

        CHECK(round_to_n_decimal_places(occupation_probability_gate_based(est, 10E10), 6) == 0.25);
        CHECK(round_to_n_decimal_places(occupation_probability_non_gate_based(distribution, 10E10), 6) == 0.5);
    }

    SECTION("a few states with degeneracy, different oder of the energy_distribution_transparent_erroneous entries")
    {
        energy_and_state_type est{};

        est.emplace_back(0.2, state_type::ACCEPTED);
        est.emplace_back(0.2, state_type::ACCEPTED);

        est.emplace_back(0.1, state_type::ACCEPTED);
        est.emplace_back(0.1, state_type::REJECTED);

        CHECK(occupation_probability_gate_based(est, 0.001) == 0.5);

        energy_distribution distribution{};
        distribution.add_energy_state(energy_state(0.1, 2));
        distribution.add_energy_state(energy_state(0.2, 2));

        CHECK(occupation_probability_non_gate_based(distribution, 0.001) == 0.0);

        CHECK(round_to_n_decimal_places(occupation_probability_gate_based(est, 10E10), 2) == 0.25);
        CHECK(round_to_n_decimal_places(occupation_probability_non_gate_based(distribution, 10E10), 6) == 0.5);
    }

    SECTION("one state / true")
    {
        energy_and_state_type est{};
        est.emplace_back(1, state_type::ACCEPTED);
        CHECK(occupation_probability_gate_based(est, 1000) == 0.0);
        CHECK(occupation_probability_gate_based(est, 10) == 0.0);
        CHECK(occupation_probability_gate_based(est, 0.01) == 0.0);

        energy_distribution distribution{};
        distribution.add_energy_state(energy_state(1, 1));

        CHECK(occupation_probability_non_gate_based(distribution, 1000) == 0.0);
        CHECK(occupation_probability_non_gate_based(distribution, 10) == 0.0);
        CHECK(occupation_probability_non_gate_based(distribution, 0.01) == 0.0);
    }

    SECTION("one state / false")
    {
        energy_and_state_type est{};
        est.emplace_back(1, state_type::REJECTED);

        CHECK(occupation_probability_gate_based(est, 1000) == 1.0);
        CHECK(occupation_probability_gate_based(est, 10) == 1.0);
        CHECK(occupation_probability_gate_based(est, 0.01) == 1.0);

        energy_distribution distribution{};
        distribution.add_energy_state(energy_state(1, 1));

        CHECK(occupation_probability_non_gate_based(distribution, 1000) == 0.0);
        CHECK(occupation_probability_non_gate_based(distribution, 10) == 0.0);
        CHECK(occupation_probability_non_gate_based(distribution, 0.01) == 0.0);
    }
}
