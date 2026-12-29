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
 * @brief Tests for `fiction/technology/sidb/simulation/potential_landscape.hpp`.
 * @author Marcel Walter (marcelwa)
 */

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>

#include <fiction/technology/sidb/charge_distribution.hpp>
#include <fiction/technology/sidb/lattice.hpp>
#include <fiction/technology/sidb/layout.hpp>
#include <fiction/technology/sidb/model/charge_state.hpp>
#include <fiction/technology/sidb/model/defect.hpp>
#include <fiction/technology/sidb/model/simulation_parameters.hpp>
#include <fiction/technology/sidb/simulation/potential_landscape.hpp>

#include <cstddef>
#include <limits>
#include <stdexcept>
#include <unordered_map>
#include <vector>

using namespace fiction;
using namespace fiction::sidb;
using namespace fiction::sidb::model;
using namespace fiction::sidb::simulation;
using namespace Catch::Matchers;

TEST_CASE("Potential landscape of a three-SiDB layout", "[potential-landscape]")
{
    layout lyt{};
    lyt.assign_sidb({0, 0, 0}, dot_tag::NORMAL);
    lyt.assign_sidb({5, 0, 0}, dot_tag::NORMAL);
    lyt.assign_sidb({7, 0, 0}, dot_tag::NORMAL);

    const simulation_parameters params{2, -0.32};
    const potential_landscape   land{lyt, params};

    SECTION("geometry and potentials")
    {
        CHECK(land.num_sidbs() == 3);
        CHECK(*land.sites() == lyt.sidbs());
        CHECK(land.params().base == 2);
        CHECK(land.get_layout() == lyt);

        CHECK_THAT(land.nm_distance(0, 1), WithinAbs(1.92, 1E-5));
        CHECK_THAT(land.nm_distance(0, 1), WithinAbs(land.nm_distance(1, 0), 1E-12));
        CHECK_THAT(land.nm_distance(1, 2), WithinAbs(0.768, 1E-5));
        CHECK(land.nm_distance(1, 1) == 0.0);
        CHECK(land.chargeless_potential(1, 1) == 0.0);
        CHECK_THAT(land.chargeless_potential(0, 1), WithinAbs(land.chargeless_potential(1, 0), 1E-12));
        CHECK(land.chargeless_potential(1, 2) > land.chargeless_potential(0, 1));
        CHECK_THAT(land.chargeless_potential(1, 2), WithinAbs(land.chargeless_potential_at_distance(0.768), 1E-12));
        CHECK(land.local_external_potential(0) == 0.0);
        CHECK(land.local_potential_caused_by_defects(0) == 0.0);
        CHECK(land.defects().empty());

        const auto& t = land.effective_charge_transition_thresholds(0);
        CHECK_THAT(t[static_cast<std::size_t>(charge_transition_threshold_bounds::NEGATIVE_UPPER_BOUND)],
                   WithinAbs(0.32, 1E-5));
        CHECK_THAT(t[static_cast<std::size_t>(charge_transition_threshold_bounds::POSITIVE_LOWER_BOUND)],
                   WithinAbs(0.91, 1E-5));
    }
    SECTION("energies and validity")
    {
        const auto all_negative = land.evaluate(charge_distribution{lyt, charge_state::NEGATIVE});
        const auto all_neutral  = land.evaluate(charge_distribution{lyt, charge_state::NEUTRAL});

        CHECK(all_neutral.energy() == 0.0);
        CHECK(all_negative.energy() > 0.0);
        CHECK(!land.is_physically_valid(all_negative));  // the two close SiDBs cannot both be negative
        CHECK(!land.is_physically_valid(all_neutral));   // the isolated SiDB has to be negative

        charge_distribution ground{lyt, charge_state::NEGATIVE};
        ground.assign_charge_state({5, 0, 0}, charge_state::NEUTRAL);
        ground = land.evaluate(ground);

        CHECK(land.is_physically_valid(ground));
        CHECK(land.is_population_stable(ground, land.local_internal_potentials(ground)));
        CHECK(land.is_configuration_stable(ground, land.local_internal_potentials(ground)));
        CHECK_THAT(ground.energy(), WithinAbs(land.energy(ground, land.local_internal_potentials(ground)), 1E-12));

        const auto pot = land.local_potentials(ground);
        REQUIRE(pot.size() == 3);
        CHECK(pot[1] < 0.0);  // the neutral SiDB sits between two negative ones
    }
    SECTION("external potentials")
    {
        const potential_landscape shifted{lyt, params, {{lattice_site{0, 0, 0}, 0.1}}, 0.2};

        CHECK_THAT(shifted.local_external_potential(0), WithinAbs(0.3, 1E-12));
        CHECK_THAT(shifted.local_external_potential(1), WithinAbs(0.2, 1E-12));

        const auto all_negative = charge_distribution{lyt, charge_state::NEGATIVE};

        CHECK(shifted.energy(all_negative) < land.energy(all_negative));
    }
}

TEST_CASE("Potential landscape with a charged defect", "[potential-landscape]")
{
    layout lyt{};
    lyt.assign_sidb({0, 0, 0}, dot_tag::NORMAL);
    lyt.assign_sidb({3, 0, 0}, dot_tag::NORMAL);
    lyt.assign_defect({1, 1, 0}, defect{defect_type::SI_VACANCY, -1, 5.6, 5.0});
    lyt.assign_defect({6, 1, 0}, defect{defect_type::SILOXANE, 0});  // neutral type, does not enter

    const potential_landscape land{lyt, simulation_parameters{2, -0.32}};

    REQUIRE(land.defects().size() == 1);
    CHECK(land.local_potential_caused_by_defects(0) < 0.0);
    CHECK(land.local_potential_caused_by_defects(0) < land.local_potential_caused_by_defects(1));

    const auto neutral = charge_distribution{lyt, charge_state::NEUTRAL};
    const auto pot     = land.local_internal_potentials(neutral);
    CHECK_THAT(pot[0], WithinAbs(land.local_potential_caused_by_defects(0), 1E-12));

    // a negative defect makes the neutral distribution more attractive than the negative one
    CHECK(land.energy(charge_distribution{lyt, charge_state::NEGATIVE}) > land.energy(neutral));
}

TEST_CASE("Charged defects require positive permittivity for electrostatics", "[potential-landscape]")
{
    layout lyt{};
    lyt.assign_sidb({0, 0, 0}, dot_tag::NORMAL);
    const potential_landscape land{lyt};
    const defect              vacancy{defect_type::SI_VACANCY, -1, 0.0, 5.0};
    CHECK_THROWS_AS(land.chargeless_potential_of_defect_at_distance(1.0, vacancy), std::invalid_argument);
    CHECK(land.chargeless_potential_of_defect_at_distance(0.0, vacancy) == 0.0);

    lyt.assign_defect({1, 1, 0}, vacancy);
    CHECK_THROWS_AS(potential_landscape{lyt}, std::invalid_argument);

    lyt.assign_defect({1, 1, 0}, defect{defect_type::DB, 1});
    CHECK_THROWS_AS(potential_landscape{lyt}, std::invalid_argument);
}

TEST_CASE("Zero-charge defects preserve electrostatic potentials and energy", "[potential-landscape]")
{
    layout lyt{};
    lyt.assign_sidb({0, 0, 0}, dot_tag::NORMAL);
    lyt.assign_defect({3, 0, 0}, defect{defect_type::SI_VACANCY, -1, 5.6, 5.0});
    const potential_landscape reference{lyt};
    const charge_distribution negative{lyt, charge_state::NEGATIVE};

    // DBs require charged-defect spacing even when their charge and material parameters are zero.
    lyt.assign_defect({1, 1, 0}, defect{defect_type::DB});
    const potential_landscape land{lyt};
    REQUIRE(land.defects().size() == 2);
    CHECK(land.local_potential_caused_by_defects(0) == reference.local_potential_caused_by_defects(0));
    CHECK(land.energy(negative) == reference.energy(negative));
}

TEST_CASE("Potential-landscape input boundaries", "[potential-landscape]")
{
    layout lyt{};
    lyt.assign_sidb({0, 0}, dot_tag::NORMAL);
    lyt.assign_sidb({5, 0}, dot_tag::NORMAL);
    const potential_landscape land{lyt};
    layout                    other{};
    other.assign_sidb({0, 0}, dot_tag::NORMAL);
    other.assign_sidb({6, 0}, dot_tag::NORMAL);
    const std::vector<double> potentials(2, 0.0);
    for (const auto& invalid : {charge_distribution{}, charge_distribution{other}})
    {
        CHECK_THROWS_AS(land.local_internal_potentials(invalid), std::invalid_argument);
        CHECK_THROWS_AS(land.local_potentials(invalid), std::invalid_argument);
        CHECK_THROWS_AS(land.energy(invalid), std::invalid_argument);
        CHECK_THROWS_AS(land.energy(invalid, potentials), std::invalid_argument);
        CHECK_THROWS_AS(land.is_population_stable(invalid, potentials), std::invalid_argument);
        CHECK_THROWS_AS(land.is_configuration_stable(invalid, potentials), std::invalid_argument);
        CHECK_THROWS_AS(land.is_physically_valid(invalid), std::invalid_argument);
        CHECK_THROWS_AS(land.evaluate(invalid), std::invalid_argument);
    }
    const charge_distribution shared{land.sites()};
    const charge_distribution copied{lyt};
    CHECK_THAT(land.energy(shared), WithinAbs(land.energy(copied), 1E-12));
    for (const auto& invalid : {std::vector<double>{}, std::vector<double>(3, 0.0)})
    {
        CHECK_THROWS_AS(land.energy(shared, invalid), std::invalid_argument);
        CHECK_THROWS_AS(land.is_population_stable(shared, invalid), std::invalid_argument);
        CHECK_THROWS_AS(land.is_configuration_stable(shared, invalid), std::invalid_argument);
        CHECK_THROWS_AS(land.is_physically_valid(shared, invalid), std::invalid_argument);
    }
    for (const auto& landscape : {potential_landscape{layout{}}, land})
    {
        for (const auto index : {landscape.num_sidbs(), std::numeric_limits<std::size_t>::max()})
        {
            CHECK_THROWS_AS(landscape.nm_distance(0, index), std::out_of_range);
            CHECK_THROWS_AS(landscape.nm_distance(index, 0), std::out_of_range);
            CHECK_THROWS_AS(landscape.chargeless_potential(0, index), std::out_of_range);
            CHECK_THROWS_AS(landscape.chargeless_potential(index, 0), std::out_of_range);
            CHECK_THROWS_AS(landscape.local_external_potential(index), std::out_of_range);
            CHECK_THROWS_AS(landscape.local_potential_caused_by_defects(index), std::out_of_range);
            CHECK_THROWS_AS(landscape.effective_charge_transition_thresholds(index), std::out_of_range);
        }
    }
}

TEST_CASE("Potential landscapes reject invalid basis indices without pair interactions", "[potential-landscape]")
{
    layout       lyt{};
    lattice_site invalid{};
    invalid.z = 2;
    SECTION("one SiDB")
    {
        lyt.assign_sidb(invalid, dot_tag::NORMAL);
        CHECK_THROWS_AS(potential_landscape{lyt}, std::out_of_range);
    }
    SECTION("one charged defect")
    {
        lyt.assign_defect(invalid, defect{defect_type::SI_VACANCY, -1, 5.6, 5.0});
        CHECK_THROWS_AS(potential_landscape{lyt}, std::out_of_range);
    }
    SECTION("one neutral defect")
    {
        lyt.assign_defect(invalid, defect{defect_type::SILOXANE, 0});
        CHECK_THROWS_AS(potential_landscape{lyt}, std::out_of_range);
    }
}
