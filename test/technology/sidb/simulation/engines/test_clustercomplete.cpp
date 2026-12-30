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
 * @brief Tests for `fiction/technology/sidb/simulation/engines/clustercomplete.hpp`.
 * @author Willem Lambooy (wlambooy)
 * @author Jan Drewniok (Drewniok)
 * @author Marcel Walter (marcelwa)
 */

#if (FICTION_ALGLIB_ENABLED)

#include <catch2/catch_message.hpp>
#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>
#include <catch2/matchers/catch_matchers.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>
#include <catch2/matchers/catch_matchers_range_equals.hpp>
#include <catch2/matchers/catch_matchers_string.hpp>

#include "utils/blueprints/layout_blueprints.hpp"
#include "utils/progress_recorder.hpp"

#include <fiction/layouts/arrangement.hpp>
#include <fiction/layouts/gate_layout.hpp>
#include <fiction/physical_design/apply_gate_library.hpp>
#include <fiction/technology/sidb/bestagon_library.hpp>
#include <fiction/technology/sidb/charge_distribution.hpp>
#include <fiction/technology/sidb/lattice.hpp>
#include <fiction/technology/sidb/layout.hpp>
#include <fiction/technology/sidb/model/charge_state.hpp>
#include <fiction/technology/sidb/model/defect.hpp>
#include <fiction/technology/sidb/simulation/analysis/minimum_energy.hpp>
#include <fiction/technology/sidb/simulation/engines/clustercomplete.hpp>
#include <fiction/technology/sidb/simulation/engines/quickexact.hpp>
#include <fiction/technology/sidb/simulation/result.hpp>
#include <fiction/utils/math/math_utils.hpp>

#include <kitty/constructors.hpp>
#include <kitty/dynamic_truth_table.hpp>

#include <algorithm>
#include <any>
#include <array>
#include <cstdint>
#include <set>
#include <vector>

using namespace fiction;
using namespace fiction::layouts;
using namespace fiction::physical_design;
using namespace fiction::sidb;
using namespace fiction::sidb::model;
using namespace fiction::sidb::simulation;
using namespace fiction::sidb::simulation::analysis;
using namespace fiction::sidb::simulation::engines;
using namespace fiction::utils::math;

TEST_CASE("Empty layout ClusterComplete simulation", "[clustercomplete]")
{
    const layout lyt{};

    const clustercomplete_params params{.sim_params = simulation_parameters{2, -0.32},
                                        .validity_witness_partitioning_max_cluster_size_gss = 3,
                                        .num_overlapping_witnesses_limit_gss                = 8};

    const auto simulation_results = clustercomplete(lyt, params);

    CHECK(simulation_results.charge_distributions.empty());
    CHECK_THAT(simulation_results.algorithm_name, Catch::Matchers::Equals("ClusterComplete"));
    CHECK(std::any_cast<uint64_t>(
              simulation_results.additional_simulation_parameters.at("validity_witness_partitioning_limit")) == 3);
    CHECK(std::any_cast<uint64_t>(
              simulation_results.additional_simulation_parameters.at("num_overlapping_witnesses_limit")) == 8);
}

TEST_CASE("ClusterComplete simulation of a single SiDB", "[clustercomplete]")
{
    layout lyt{};
    lyt.assign_sidb({0, 0, 0}, dot_tag::NORMAL);

    clustercomplete_params params{.sim_params = simulation_parameters{2, -0.32}};

    SECTION("More threads than initial work items")
    {
        params.available_threads = 4;

        const auto simulation_results = clustercomplete(lyt, params);

        REQUIRE(simulation_results.charge_distributions.size() == 1);
        REQUIRE(simulation_results.lyt.num_dots() == 1);
        CHECK(simulation_results.charge_distributions.front().get_charge_state_by_index(0) == charge_state::NEGATIVE);
    }

    SECTION("Single thread")
    {
        params.available_threads = 1;

        const auto simulation_results = clustercomplete(lyt, params);

        REQUIRE(simulation_results.charge_distributions.size() == 1);
        REQUIRE(simulation_results.lyt.num_dots() == 1);
        CHECK(simulation_results.charge_distributions.front().get_charge_state_by_index(0) == charge_state::NEGATIVE);
    }
}

TEST_CASE(
    "Single SiDB ClusterComplete simulation with one negatively charge defect (default initialization) in proximity",
    "[clustercomplete]")
{
    layout lyt{};
    lyt.assign_sidb({1, 3, 0}, dot_tag::NORMAL);
    const clustercomplete_params params{.sim_params = simulation_parameters{2, -0.25}};
    lyt.assign_defect({1, 2, 0},
                      defect{defect_type::UNKNOWN, -1, params.sim_params.epsilon_r, params.sim_params.lambda_tf});

    const auto simulation_results = clustercomplete(lyt, params);

    REQUIRE(simulation_results.charge_distributions.size() == 1);
    CHECK(simulation_results.charge_distributions.front().get_charge_state_by_index(0) == charge_state::NEUTRAL);
}

TEST_CASE("Single SiDB ClusterComplete simulation with one negatively charge defect (changed lambda_tf) in proximity",
          "[clustercomplete]")
{
    layout lyt{};
    lyt.assign_sidb({1, 3, 0}, dot_tag::NORMAL);

    const clustercomplete_params params{.sim_params = simulation_parameters{2, -0.25}};

    lyt.assign_defect({1, 2, 0}, defect{defect_type::UNKNOWN, -1, params.sim_params.epsilon_r, 2});
    const auto simulation_results = clustercomplete(lyt, params);

    REQUIRE(simulation_results.charge_distributions.size() == 1);
    CHECK(simulation_results.charge_distributions.front().get_charge_state_by_index(0) == charge_state::NEGATIVE);
}

TEST_CASE("Single SiDB ClusterComplete simulation with one negatively charge defect (changed epsilon_r) in proximity",
          "[clustercomplete]")
{
    layout lyt{};
    lyt.assign_sidb({1, 3, 0}, dot_tag::NORMAL);

    const clustercomplete_params params{.sim_params = simulation_parameters{3, -0.25}};

    lyt.assign_defect({1, 6, 0}, defect{defect_type::UNKNOWN, -1, 0.3, params.sim_params.lambda_tf});

    const auto simulation_results = clustercomplete(lyt, params);

    REQUIRE(simulation_results.charge_distributions.size() == 1);
    CHECK(simulation_results.lyt.num_defects() == 1);
    CHECK(simulation_results.charge_distributions.front().get_charge_state_by_index(0) == charge_state::POSITIVE);
}

TEST_CASE("Single SiDB ClusterComplete simulation with one highly negatively charge defect in proximity",
          "[clustercomplete]")
{
    layout lyt{};
    lyt.assign_sidb({1, 3, 0}, dot_tag::NORMAL);

    const clustercomplete_params params{.sim_params = simulation_parameters{3, -0.1}};

    lyt.assign_defect({1, 2, 0},
                      defect{defect_type::UNKNOWN, -10, params.sim_params.epsilon_r, params.sim_params.lambda_tf});
    const auto simulation_results = clustercomplete(lyt, params);

    REQUIRE(simulation_results.charge_distributions.size() == 1);
    CHECK(simulation_results.lyt.num_defects() == 1);
    CHECK(simulation_results.charge_distributions.front().get_charge_state_by_index(0) == charge_state::POSITIVE);
}

TEST_CASE("Single SiDB ClusterComplete simulation with one highly negatively charge defect in proximity but with high "
          "screening",
          "[clustercomplete]")
{
    layout lyt{};
    lyt.assign_sidb({1, 3, 0}, dot_tag::NORMAL);

    const clustercomplete_params params{.sim_params = simulation_parameters{2, -0.1}};

    lyt.assign_defect(
        {1, 2, 0}, defect{defect_type::UNKNOWN, -10, params.sim_params.epsilon_r, params.sim_params.lambda_tf * 10E-5});

    const auto simulation_results = clustercomplete(lyt, params);

    REQUIRE(simulation_results.charge_distributions.size() == 1);
    CHECK(simulation_results.charge_distributions.front().get_charge_state_by_index(0) == charge_state::NEGATIVE);
}

TEST_CASE(
    "Single SiDB ClusterComplete simulation with two highly negatively and oppositely charged defects in proximity",
    "[clustercomplete]")
{
    layout lyt{};
    lyt.assign_sidb({0, 0, 0}, dot_tag::NORMAL);

    const clustercomplete_params params{.sim_params = simulation_parameters{2, -0.1}};

    lyt.assign_defect({2, 0, 0},
                      defect{defect_type::UNKNOWN, -10, params.sim_params.epsilon_r, params.sim_params.lambda_tf});
    lyt.assign_defect({-2, 0, 0},
                      defect{defect_type::UNKNOWN, 10, params.sim_params.epsilon_r, params.sim_params.lambda_tf});

    const auto simulation_results = clustercomplete(lyt, params);

    REQUIRE(simulation_results.charge_distributions.size() == 1);
    CHECK(simulation_results.lyt.num_defects() == 2);
    CHECK(simulation_results.charge_distributions.front().get_charge_state_by_index(0) == charge_state::NEGATIVE);
}

TEST_CASE("Single SiDB ClusterComplete simulation with local external potential", "[clustercomplete]")
{
    layout lyt{};
    lyt.assign_sidb({0, 0, 0}, dot_tag::NORMAL);

    const clustercomplete_params params{.sim_params               = simulation_parameters{2, -0.25},
                                        .local_external_potential = {{{0, 0, 0}, -0.5}}};

    const auto simulation_results = clustercomplete(lyt, params);

    REQUIRE(simulation_results.charge_distributions.size() == 1);
    CHECK(simulation_results.charge_distributions.front().get_charge_state_by_index(0) == charge_state::NEUTRAL);
}

TEST_CASE("Single SiDB ClusterComplete simulation with local external potential (high)", "[clustercomplete]")
{
    layout lyt{};
    lyt.assign_sidb({0, 0, 0}, dot_tag::NORMAL);

    const clustercomplete_params params{.sim_params               = simulation_parameters{3, -0.25},
                                        .local_external_potential = {{{0, 0, 0}, -1}}};
    const auto                   simulation_results = clustercomplete(lyt, params);

    REQUIRE(simulation_results.charge_distributions.size() == 1);
    CHECK(simulation_results.charge_distributions.front().get_charge_state_by_index(0) == charge_state::POSITIVE);
}

TEST_CASE("ClusterComplete preserves competing charge assignments under local potentials", "[clustercomplete]")
{
    // A five-site child needs three positive witnesses. One of them can also take the negative charge.
    clustercomplete_params params{.sim_params = simulation_parameters{3, -0.32}, .available_threads = 1};
    const auto             limit                              = GENERATE(uint64_t{0}, uint64_t{6}, uint64_t{7});
    params.validity_witness_partitioning_max_cluster_size_gss = limit;
    params.num_overlapping_witnesses_limit_gss                = limit;

    // Reference indices and energies come from enumerating all 729 charge distributions with the same potentials.
    std::vector<uint64_t> expected{};
    double                ground_energy{};
    SECTION("Only one distribution is physically valid")
    {
        params.local_external_potential = {{{6, 0, 0}, -0.5}, {{1, 1, 0}, -1.5}, {{0, 1, 1}, -1.15},
                                           {{1, 1, 1}, -0.5}, {{3, 1, 1}, -0.9}, {{3, 2, 1}, -1.35}};
        expected                        = {464};
        ground_energy                   = -4.574486331664745;
    }
    SECTION("The ground state and an excited state are both physically valid")
    {
        params.local_external_potential = {{{6, 0, 0}, -0.45}, {{1, 1, 0}, -1.3}, {{0, 1, 1}, -0.95},
                                           {{1, 1, 1}, -0.25}, {{3, 1, 1}, -0.8}, {{3, 2, 1}, -1.25}};
        expected                        = {221, 437};
        ground_energy                   = -4.021781064495268;
    }

    layout lyt{};
    for (const auto& entry : params.local_external_potential)
    {
        lyt.assign_sidb(entry.first, dot_tag::NORMAL);
    }

    const auto            simulation_results = clustercomplete(lyt, params);
    std::vector<uint64_t> indices{};
    indices.reserve(simulation_results.charge_distributions.size());
    for (const auto& cd : simulation_results.charge_distributions)
    {
        indices.push_back(cd.charge_index(3));
    }
    CHECK_THAT(indices, Catch::Matchers::UnorderedRangeEquals(expected));
    const auto ground = simulation_results.groundstates();
    REQUIRE(ground.size() == 1);
    CHECK(ground.front().charge_index(3) == expected.front());
    CHECK_THAT(ground.front().energy(), Catch::Matchers::WithinAbs(ground_energy, ERROR_MARGIN));
}

TEST_CASE("ClusterComplete returns no states when every SiDB requires a positive charge in base two",
          "[clustercomplete]")
{
    layout lyt{};
    lyt.assign_sidb({0, 0, 0});
    lyt.assign_sidb({4, 0, 0});

    const clustercomplete_params params{.sim_params = simulation_parameters{2, -0.32}, .global_potential = -2.0};
    CHECK(clustercomplete(lyt, params).charge_distributions.empty());
}

TEST_CASE("Single SiDB ClusterComplete simulation with global external potential", "[clustercomplete]")
{
    layout lyt{};
    lyt.assign_sidb({0, 0, 0}, dot_tag::NORMAL);

    const clustercomplete_params params{.sim_params = simulation_parameters{2, -0.25}, .global_potential = -0.26};

    const auto simulation_results = clustercomplete(lyt, params);

    REQUIRE(simulation_results.charge_distributions.size() == 1);
    CHECK(std::any_cast<double>(simulation_results.additional_simulation_parameters.at("global_potential")) == -0.26);
    CHECK(simulation_results.charge_distributions.front().get_charge_state_by_index(0) == charge_state::NEUTRAL);
}

TEST_CASE("Single SiDB ClusterComplete simulation with global external potential (high)", "[clustercomplete]")
{
    layout lyt{};
    lyt.assign_sidb({0, 0, 0}, dot_tag::NORMAL);

    const clustercomplete_params params{.sim_params = simulation_parameters{3, -0.25}, .global_potential = -1};

    const auto simulation_results = clustercomplete(lyt, params);
    REQUIRE(simulation_results.charge_distributions.size() == 1);
    CHECK(simulation_results.charge_distributions.front().get_charge_state_by_index(0) == charge_state::POSITIVE);
}

TEST_CASE("Single SiDB ClusterComplete simulation with global external potential (high, positive)", "[clustercomplete]")
{
    layout lyt{};
    lyt.assign_sidb({0, 0, 0}, dot_tag::NORMAL);

    const clustercomplete_params params{.sim_params = simulation_parameters{3, -0.25}, .global_potential = 1};

    const auto simulation_results = clustercomplete(lyt, params);
    REQUIRE(simulation_results.charge_distributions.size() == 1);
    CHECK(simulation_results.charge_distributions.front().get_charge_state_by_index(0) == charge_state::NEGATIVE);
}

TEST_CASE("ClusterComplete with one SiDB and one negatively charged defect in proximity", "[clustercomplete]")
{
    layout lyt{};

    lyt.assign_sidb({0, 0, 0}, dot_tag::NORMAL);

    const clustercomplete_params params{.sim_params = simulation_parameters{3, -0.32}};
    lyt.assign_defect({-1, -1, 1},
                      defect{defect_type::UNKNOWN, -1, params.sim_params.epsilon_r, params.sim_params.lambda_tf});
    const auto simulation_results = clustercomplete(lyt, params);

    REQUIRE(!simulation_results.charge_distributions.empty());
    const auto& charge_lyt_first = simulation_results.charge_distributions.front();

    CHECK(charge_lyt_first.get_charge_state({0, 0, 0}) == charge_state::NEUTRAL);
}

TEST_CASE("ClusterComplete simulation of a BDL pair", "[clustercomplete]")
{
    layout lyt{};
    lyt.assign_sidb({1, 3, 0}, dot_tag::NORMAL);
    lyt.assign_sidb({3, 3, 0}, dot_tag::NORMAL);

    const clustercomplete_params params{.sim_params = simulation_parameters{3, -0.25}};

    const auto simulation_results = clustercomplete(lyt, params);

    REQUIRE(simulation_results.charge_distributions.size() == 2);
    std::vector<std::array<int, 2>> observed{};
    observed.reserve(simulation_results.charge_distributions.size());
    for (const auto& cd : simulation_results.charge_distributions)
    {
        observed.push_back(
            {static_cast<int>(cd.get_charge_state({1, 3, 0})), static_cast<int>(cd.get_charge_state({3, 3, 0}))});
    }
    const std::array expected{std::array{-1, 0}, std::array{0, -1}};
    CHECK_THAT(observed, Catch::Matchers::UnorderedRangeEquals(expected));
}

TEST_CASE("ClusterComplete simulation of two SiDBs placed directly next to each other with non-realistic relative "
          "permittivity",
          "[clustercomplete]")
{
    layout lyt{};
    lyt.assign_sidb({1, 3, 0}, dot_tag::NORMAL);
    lyt.assign_sidb({2, 3, 0}, dot_tag::NORMAL);

    SECTION("Base 2")
    {
        const clustercomplete_params params{.sim_params = simulation_parameters{2, -0.32, 1.0e-3}};

        const auto simulation_results = clustercomplete(lyt, params);

        CHECK(simulation_results.charge_distributions.empty());
    }

    SECTION("Base 3")
    {
        const clustercomplete_params params{.sim_params = simulation_parameters{3, -0.32, 1.0e-3}};

        const auto simulation_results = clustercomplete(lyt, params);

        CHECK(simulation_results.charge_distributions.size() == 2);
    }
}

TEST_CASE("three DBs next to each other", "[clustercomplete]")
{
    layout lyt{};

    lyt.assign_sidb({-1, 3, 0}, dot_tag::NORMAL);
    lyt.assign_sidb({1, 3, 0}, dot_tag::NORMAL);
    lyt.assign_sidb({2, 3, 0}, dot_tag::NORMAL);
    lyt.assign_sidb({3, 3, 0}, dot_tag::NORMAL);

    const clustercomplete_params params{.sim_params = simulation_parameters{3, -0.25}};

    const auto simulation_results = clustercomplete(lyt, params);

    REQUIRE(simulation_results.charge_distributions.size() == 4);

    const auto ground_state =
        std::ranges::min_element(simulation_results.charge_distributions,
                                 [](const auto& lhs, const auto& rhs) { return lhs.energy() < rhs.energy(); });

    CHECK(ground_state->get_charge_state({-1, 3, 0}) == charge_state::NEGATIVE);
    CHECK(ground_state->get_charge_state({1, 3, 0}) == charge_state::POSITIVE);
    CHECK(ground_state->get_charge_state({2, 3, 0}) == charge_state::NEGATIVE);
    CHECK(ground_state->get_charge_state({3, 3, 0}) == charge_state::NEUTRAL);
}

TEST_CASE("three DBs next to each other, small mu-", "[clustercomplete]")
{
    layout lyt{};

    lyt.assign_sidb({-1, 3, 0}, dot_tag::NORMAL);
    lyt.assign_sidb({1, 3, 0}, dot_tag::NORMAL);
    lyt.assign_sidb({2, 3, 0}, dot_tag::NORMAL);
    lyt.assign_sidb({3, 3, 0}, dot_tag::NORMAL);

    const clustercomplete_params params{.sim_params = simulation_parameters{3, -0.8}};

    const auto simulation_results = clustercomplete(lyt, params);

    REQUIRE(simulation_results.charge_distributions.size() == 1);
    const auto& charge_lyt_first = simulation_results.charge_distributions.front();
    CHECK(charge_lyt_first.get_charge_state({-1, 3, 0}) == charge_state::NEGATIVE);
    CHECK(charge_lyt_first.get_charge_state({1, 3, 0}) == charge_state::NEGATIVE);
    CHECK(charge_lyt_first.get_charge_state({2, 3, 0}) == charge_state::POSITIVE);
    CHECK(charge_lyt_first.get_charge_state({3, 3, 0}) == charge_state::NEGATIVE);
}

TEST_CASE("3 DBs next to each other (positively charged DBs occur)", "[clustercomplete]")
{

    layout lyt{};

    lyt.assign_sidb({5, 0, 0}, dot_tag::NORMAL);
    lyt.assign_sidb({6, 0, 0}, dot_tag::NORMAL);
    lyt.assign_sidb({7, 0, 0}, dot_tag::NORMAL);

    const clustercomplete_params params{.sim_params = simulation_parameters{3, -0.32}};

    const auto simulation_results = clustercomplete(lyt, params);

    REQUIRE(!simulation_results.charge_distributions.empty());
    CHECK(std::ranges::any_of(simulation_results.charge_distributions,
                              [](const auto& cd) { return cd.num_positive_sidbs() > 0; }));
    for (const auto& layout : simulation_results.charge_distributions)
    {
        CHECK(round_to_n_decimal_places(layout.energy(), 1) <= 0);
    }
}

TEST_CASE("ClusterComplete simulation of a 3 DB Wire", "[clustercomplete]")
{
    layout lyt{};

    // three BDL pairs with one perturber
    lyt.assign_sidb({0, 0, 0}, dot_tag::NORMAL);

    lyt.assign_sidb({5, 0, 0}, dot_tag::NORMAL);
    lyt.assign_sidb({8, 0, 0}, dot_tag::NORMAL);

    lyt.assign_sidb({12, 0, 0}, dot_tag::NORMAL);
    lyt.assign_sidb({15, 0, 0}, dot_tag::NORMAL);

    lyt.assign_sidb({19, 0, 0}, dot_tag::NORMAL);
    lyt.assign_sidb({22, 0, 0}, dot_tag::NORMAL);

    lyt.assign_sidb({26, 0, 0}, dot_tag::NORMAL);
    lyt.assign_sidb({29, 0, 0}, dot_tag::NORMAL);

    // clustercomplete parameters are initialized
    clustercomplete_params params{.sim_params = simulation_parameters{3, -0.28}};

    SECTION("Standard Physical Parameters")
    {
        const auto simulation_results = clustercomplete(lyt, params);

        // check that physically valid charge distributions were found
        REQUIRE(!simulation_results.charge_distributions.empty());

        // find the ground state, which is the charge distribution with the lowest energy
        const auto ground_state =
            std::ranges::min_element(simulation_results.charge_distributions,
                                     [](const auto& lhs, const auto& rhs) { return lhs.energy() < rhs.energy(); });

        CHECK(ground_state->num_negative_sidbs() == 5);
        CHECK(ground_state->num_neutral_sidbs() == 4);
        CHECK(ground_state->num_positive_sidbs() == 0);

        // check that charge distribution is correct; binary 1 is propagated through the BDL wire
        CHECK(ground_state->get_charge_state({0, 0, 0}) == charge_state::NEGATIVE);
        CHECK(ground_state->get_charge_state({5, 0, 0}) == charge_state::NEUTRAL);
        CHECK(ground_state->get_charge_state({8, 0, 0}) == charge_state::NEGATIVE);
        CHECK(ground_state->get_charge_state({12, 0, 0}) == charge_state::NEUTRAL);
        CHECK(ground_state->get_charge_state({15, 0, 0}) == charge_state::NEGATIVE);
        CHECK(ground_state->get_charge_state({19, 0, 0}) == charge_state::NEUTRAL);
        CHECK(ground_state->get_charge_state({22, 0, 0}) == charge_state::NEGATIVE);
        CHECK(ground_state->get_charge_state({26, 0, 0}) == charge_state::NEUTRAL);
        CHECK(ground_state->get_charge_state({29, 0, 0}) == charge_state::NEGATIVE);

        CHECK_THAT(ground_state->energy(), Catch::Matchers::WithinAbs(0.274134844, ERROR_MARGIN));
    }

    SECTION("Increased mu_minus")
    {
        // set small absolute value for µ
        params.sim_params.mu_minus = -0.1;

        const auto simulation_results = clustercomplete(lyt, params);

        REQUIRE(!simulation_results.charge_distributions.empty());

        // find the ground state, which is the charge distribution with the lowest energy
        const auto ground_state =
            std::ranges::min_element(simulation_results.charge_distributions,
                                     [](const auto& lhs, const auto& rhs) { return lhs.energy() < rhs.energy(); });

        // check charge distribution of the ground state; BDL wire no longer works as intended
        CHECK(ground_state->get_charge_state({0, 0, 0}) == charge_state::NEGATIVE);
        CHECK(ground_state->get_charge_state({5, 0, 0}) == charge_state::NEUTRAL);
        CHECK(ground_state->get_charge_state({8, 0, 0}) == charge_state::NEUTRAL);
        CHECK(ground_state->get_charge_state({12, 0, 0}) == charge_state::NEUTRAL);
        CHECK(ground_state->get_charge_state({15, 0, 0}) == charge_state::NEGATIVE);
        CHECK(ground_state->get_charge_state({19, 0, 0}) == charge_state::NEUTRAL);
        CHECK(ground_state->get_charge_state({22, 0, 0}) == charge_state::NEUTRAL);
        CHECK(ground_state->get_charge_state({26, 0, 0}) == charge_state::NEUTRAL);
        CHECK(ground_state->get_charge_state({29, 0, 0}) == charge_state::NEGATIVE);

        CHECK_THAT(ground_state->energy(), Catch::Matchers::WithinAbs(0.0329179963, ERROR_MARGIN));
    }

    SECTION("Decreased mu_minus")
    {
        // set large absolute value for µ
        params.sim_params.mu_minus = -0.7;

        const auto simulation_results = clustercomplete(lyt, params);

        REQUIRE(!simulation_results.charge_distributions.empty());

        // find the ground state, which is the charge distribution with the lowest energy
        const auto ground_state =
            std::ranges::min_element(simulation_results.charge_distributions,
                                     [](const auto& lhs, const auto& rhs) { return lhs.energy() < rhs.energy(); });

        // Due to the set µ-value, all SiDBs are negatively charged (electrostatic interaction is not strong enough to
        // change the charge state of individual SiDBs).
        CHECK(ground_state->get_charge_state({0, 0, 0}) == charge_state::NEGATIVE);
        CHECK(ground_state->get_charge_state({5, 0, 0}) == charge_state::NEGATIVE);
        CHECK(ground_state->get_charge_state({8, 0, 0}) == charge_state::NEGATIVE);
        CHECK(ground_state->get_charge_state({12, 0, 0}) == charge_state::NEGATIVE);
        CHECK(ground_state->get_charge_state({15, 0, 0}) == charge_state::NEGATIVE);
        CHECK(ground_state->get_charge_state({19, 0, 0}) == charge_state::NEGATIVE);
        CHECK(ground_state->get_charge_state({22, 0, 0}) == charge_state::NEGATIVE);
        CHECK(ground_state->get_charge_state({26, 0, 0}) == charge_state::NEGATIVE);
        CHECK(ground_state->get_charge_state({29, 0, 0}) == charge_state::NEGATIVE);

        CHECK_THAT(ground_state->energy(), Catch::Matchers::WithinAbs(1.8649862557, ERROR_MARGIN));
    }

    SECTION("Decreased lambda_tf")
    {
        // set small lambda value, i.e., electrostatic screening is significant.
        params.sim_params.lambda_tf = 1;

        const auto simulation_results = clustercomplete(lyt, params);

        REQUIRE(!simulation_results.charge_distributions.empty());

        const auto ground_state =
            std::ranges::min_element(simulation_results.charge_distributions,
                                     [](const auto& lhs, const auto& rhs) { return lhs.energy() < rhs.energy(); });

        // Due to the small lambda value, the electrostatic interaction is small. Hence, all SiDBs are negatively
        // charged.
        CHECK(ground_state->get_charge_state({0, 0, 0}) == charge_state::NEGATIVE);
        CHECK(ground_state->get_charge_state({5, 0, 0}) == charge_state::NEGATIVE);
        CHECK(ground_state->get_charge_state({8, 0, 0}) == charge_state::NEGATIVE);
        CHECK(ground_state->get_charge_state({12, 0, 0}) == charge_state::NEGATIVE);
        CHECK(ground_state->get_charge_state({15, 0, 0}) == charge_state::NEGATIVE);
        CHECK(ground_state->get_charge_state({19, 0, 0}) == charge_state::NEGATIVE);
        CHECK(ground_state->get_charge_state({22, 0, 0}) == charge_state::NEGATIVE);
        CHECK(ground_state->get_charge_state({26, 0, 0}) == charge_state::NEGATIVE);
        CHECK(ground_state->get_charge_state({29, 0, 0}) == charge_state::NEGATIVE);

        CHECK_THAT(ground_state->energy(), Catch::Matchers::WithinAbs(0.4606785472, ERROR_MARGIN));
    }

    SECTION("Increased lambda_tf")
    {
        // set large lambda value, i.e., electrostatic screening is small.
        params.sim_params.lambda_tf = 10;

        const auto simulation_results = clustercomplete(lyt, params);

        REQUIRE(!simulation_results.charge_distributions.empty());

        // find the ground state, which is the charge distribution with the lowest energy
        const auto ground_state =
            std::ranges::min_element(simulation_results.charge_distributions,
                                     [](const auto& lhs, const auto& rhs) { return lhs.energy() < rhs.energy(); });

        // check charge distribution of the ground state; BDL wire works as intended
        CHECK(ground_state->get_charge_state({0, 0, 0}) == charge_state::NEGATIVE);
        CHECK(ground_state->get_charge_state({5, 0, 0}) == charge_state::NEUTRAL);
        CHECK(ground_state->get_charge_state({8, 0, 0}) == charge_state::NEGATIVE);
        CHECK(ground_state->get_charge_state({12, 0, 0}) == charge_state::NEUTRAL);
        CHECK(ground_state->get_charge_state({15, 0, 0}) == charge_state::NEGATIVE);
        CHECK(ground_state->get_charge_state({19, 0, 0}) == charge_state::NEUTRAL);
        CHECK(ground_state->get_charge_state({22, 0, 0}) == charge_state::NEGATIVE);
        CHECK(ground_state->get_charge_state({26, 0, 0}) == charge_state::NEUTRAL);
        CHECK(ground_state->get_charge_state({29, 0, 0}) == charge_state::NEGATIVE);

        CHECK_THAT(ground_state->energy(), Catch::Matchers::WithinAbs(0.3967750406, ERROR_MARGIN));
    }

    SECTION("Increased epsilon_r")
    {
        // set large relative permittivity
        params.sim_params.epsilon_r = 10;

        const auto simulation_results = clustercomplete(lyt, params);

        REQUIRE(!simulation_results.charge_distributions.empty());

        const auto ground_state =
            std::ranges::min_element(simulation_results.charge_distributions,
                                     [](const auto& lhs, const auto& rhs) { return lhs.energy() < rhs.energy(); });

        // The electrostatic interaction is small, due to the large relative permittivity.
        // Therefore, all SiDBs are negatively charged.
        CHECK(ground_state->get_charge_state({0, 0, 0}) == charge_state::NEGATIVE);
        CHECK(ground_state->get_charge_state({5, 0, 0}) == charge_state::NEGATIVE);
        CHECK(ground_state->get_charge_state({8, 0, 0}) == charge_state::NEGATIVE);
        CHECK(ground_state->get_charge_state({12, 0, 0}) == charge_state::NEGATIVE);
        CHECK(ground_state->get_charge_state({15, 0, 0}) == charge_state::NEGATIVE);
        CHECK(ground_state->get_charge_state({19, 0, 0}) == charge_state::NEGATIVE);
        CHECK(ground_state->get_charge_state({22, 0, 0}) == charge_state::NEGATIVE);
        CHECK(ground_state->get_charge_state({26, 0, 0}) == charge_state::NEGATIVE);
        CHECK(ground_state->get_charge_state({29, 0, 0}) == charge_state::NEGATIVE);

        CHECK_THAT(ground_state->energy(), Catch::Matchers::WithinAbs(1.0443923032, ERROR_MARGIN));
    }

    SECTION("Decrease epsilon_r, positively charged SiDBs can occur")
    {
        // set small relative permittivity
        params.sim_params.epsilon_r = 1;

        const auto simulation_results = clustercomplete(lyt, params);

        REQUIRE(!simulation_results.charge_distributions.empty());

        const auto ground_state =
            std::ranges::min_element(simulation_results.charge_distributions,
                                     [](const auto& lhs, const auto& rhs) { return lhs.energy() < rhs.energy(); });

        // The electrostatic interaction is strong, due to the small relative permittivity.
        // Therefore, SiDBs can even be positively charged.
        CHECK(ground_state->get_charge_state({0, 0, 0}) == charge_state::NEGATIVE);
        CHECK(ground_state->get_charge_state({5, 0, 0}) == charge_state::POSITIVE);
        CHECK(ground_state->get_charge_state({8, 0, 0}) == charge_state::NEGATIVE);
        CHECK(ground_state->get_charge_state({12, 0, 0}) == charge_state::POSITIVE);
        CHECK(ground_state->get_charge_state({15, 0, 0}) == charge_state::NEGATIVE);
        CHECK(ground_state->get_charge_state({19, 0, 0}) == charge_state::POSITIVE);
        CHECK(ground_state->get_charge_state({22, 0, 0}) == charge_state::NEGATIVE);
        CHECK(ground_state->get_charge_state({26, 0, 0}) == charge_state::POSITIVE);
        CHECK(ground_state->get_charge_state({29, 0, 0}) == charge_state::NEGATIVE);

        CHECK_THAT(ground_state->energy(), Catch::Matchers::WithinAbs(-5.0592576221, ERROR_MARGIN));
    }
}

TEST_CASE("ClusterComplete simulation of a 4 DB layout with a positive charge", "[clustercomplete]")
{
    layout lyt{};
    lyt.assign_sidb({2, 0, 1}, dot_tag::NORMAL);
    lyt.assign_sidb({4, 0, 1}, dot_tag::NORMAL);
    lyt.assign_sidb({2, 1, 0}, dot_tag::NORMAL);
    lyt.assign_sidb({3, 1, 1}, dot_tag::NORMAL);

    const auto [base, expected_count] = GENERATE(table<uint8_t, uint64_t>({{uint8_t{2}, 1}, {uint8_t{3}, 2}}));
    CAPTURE(base);

    const auto qe_res = quickexact(
        lyt, quickexact_params{.sim_params            = simulation_parameters{base},
                               .base_number_detection = quickexact_params::automatic_base_number_detection::OFF});
    const auto cc_res = clustercomplete(lyt, clustercomplete_params{.sim_params = simulation_parameters{base}});

    REQUIRE(qe_res.charge_distributions.size() == expected_count);
    CHECK(cc_res.charge_distributions.size() == expected_count);
    CHECK_THAT(cc_res.charge_distributions,
               Catch::Matchers::UnorderedRangeEquals(qe_res.charge_distributions, [](const auto& lhs, const auto& rhs)
                                                     { return lhs.same_charge_states(rhs); }));
    CHECK_THAT(cc_res.charge_distributions,
               Catch::Matchers::UnorderedRangeEquals(qe_res.charge_distributions, [](const auto& lhs, const auto& rhs)
                                                     { return lhs.charge_index(3) == rhs.charge_index(3); }));
}

TEST_CASE("ClusterComplete simulation of four SiDBs (far away)", "[clustercomplete]")
{
    layout lyt{};

    lyt.assign_sidb({0, 0, 0}, dot_tag::NORMAL);
    lyt.assign_sidb({10, 0, 0}, dot_tag::NORMAL);
    lyt.assign_sidb({20, 0, 0}, dot_tag::NORMAL);
    lyt.assign_sidb({30, 0, 0}, dot_tag::NORMAL);

    const clustercomplete_params params{.sim_params = simulation_parameters{3, -0.28}};

    const auto simulation_results = clustercomplete(lyt, params);

    REQUIRE(!simulation_results.charge_distributions.empty());
    const auto& charge_lyt_first = simulation_results.charge_distributions.front();

    CHECK(charge_lyt_first.get_charge_state({0, 0, 0}) == charge_state::NEGATIVE);
    CHECK(charge_lyt_first.get_charge_state({10, 0, 0}) == charge_state::NEGATIVE);
    CHECK(charge_lyt_first.get_charge_state({20, 0, 0}) == charge_state::NEGATIVE);
    CHECK(charge_lyt_first.get_charge_state({30, 0, 0}) == charge_state::NEGATIVE);
}

TEST_CASE("four DBs next to each other, small mu-", "[clustercomplete]")
{
    layout lyt{};

    lyt.assign_sidb({0, 3, 0}, dot_tag::NORMAL);
    lyt.assign_sidb({1, 3, 0}, dot_tag::NORMAL);
    lyt.assign_sidb({2, 3, 0}, dot_tag::NORMAL);
    lyt.assign_sidb({3, 3, 0}, dot_tag::NORMAL);

    const clustercomplete_params params{.sim_params = simulation_parameters{3, -0.25}};

    const auto simulation_results = clustercomplete(lyt, params);

    REQUIRE(simulation_results.charge_distributions.size() == 4);

    const auto excited_state =
        *std::ranges::max_element(simulation_results.charge_distributions,
                                  [](const auto& lhs, const auto& rhs) { return lhs.energy() < rhs.energy(); });
    CHECK_THAT(excited_state.energy(), Catch::Matchers::WithinAbs(0, ERROR_MARGIN));
}

TEST_CASE("4 DBs next to each other (positively charged DBs occur)", "[clustercomplete]")
{
    layout lyt{};

    lyt.assign_sidb({0, 0, 0}, dot_tag::NORMAL);
    lyt.assign_sidb({1, 0, 0}, dot_tag::NORMAL);
    lyt.assign_sidb({2, 0, 0}, dot_tag::NORMAL);
    lyt.assign_sidb({10, 0, 0}, dot_tag::NORMAL);

    const clustercomplete_params params{.sim_params = simulation_parameters{3, -0.1}};

    const auto simulation_results = clustercomplete(lyt, params);

    CHECK(simulation_results.charge_distributions.size() == 2);
}

TEST_CASE("4 DBs close to each other", "[clustercomplete]")
{
    layout lyt{};

    lyt.assign_sidb({0, 0, 1}, dot_tag::NORMAL);
    lyt.assign_sidb({0, 0, 0}, dot_tag::NORMAL);
    lyt.assign_sidb({3, 0, 1}, dot_tag::NORMAL);
    lyt.assign_sidb({5, 0, 1}, dot_tag::NORMAL);

    const clustercomplete_params params{.sim_params = simulation_parameters{3, -0.25}};

    const auto simulation_results = clustercomplete(lyt, params);

    CHECK(!simulation_results.charge_distributions.empty());
}

TEST_CASE("four SiDBs ClusterComplete simulation with one negatively charge defect (changed mu_minus) in proximity",
          "[clustercomplete]")
{
    layout lyt{};
    lyt.assign_sidb({-2, 0, 1}, dot_tag::NORMAL);
    lyt.assign_sidb({2, 0, 1}, dot_tag::NORMAL);
    lyt.assign_sidb({0, 1, 0}, dot_tag::NORMAL);
    lyt.assign_sidb({2, 1, 0}, dot_tag::NORMAL);

    const clustercomplete_params params{.sim_params = simulation_parameters{2, -0.15}};

    lyt.assign_defect({0, 0, 1},
                      defect{defect_type::UNKNOWN, -1, params.sim_params.epsilon_r, params.sim_params.lambda_tf});

    const auto simulation_results = clustercomplete(lyt, params);

    REQUIRE(simulation_results.charge_distributions.size() == 1);
    CHECK(simulation_results.lyt.num_defects() == 1);
    CHECK(simulation_results.charge_distributions.front().get_charge_state_by_index(0) == charge_state::NEUTRAL);
    CHECK(simulation_results.charge_distributions.front().get_charge_state_by_index(1) == charge_state::NEUTRAL);
    CHECK(simulation_results.charge_distributions.front().get_charge_state_by_index(2) == charge_state::NEUTRAL);
    CHECK(simulation_results.charge_distributions.front().get_charge_state_by_index(3) == charge_state::NEUTRAL);
}

TEST_CASE("ClusterComplete simulation  of four SiDBs (far away) with one negatively charged defects in proximity",
          "[clustercomplete]")
{
    layout lyt{};

    lyt.assign_sidb({0, 0, 0}, dot_tag::NORMAL);
    lyt.assign_sidb({10, 0, 0}, dot_tag::NORMAL);
    lyt.assign_sidb({20, 0, 0}, dot_tag::NORMAL);
    lyt.assign_sidb({30, 0, 0}, dot_tag::NORMAL);

    const clustercomplete_params params{.sim_params = simulation_parameters{3, -0.28}};
    lyt.assign_defect({1, 0, 0},
                      defect{defect_type::UNKNOWN, -1, params.sim_params.epsilon_r, params.sim_params.lambda_tf});
    const auto simulation_results = clustercomplete(lyt, params);

    REQUIRE(!simulation_results.charge_distributions.empty());
    const auto& charge_lyt_first = simulation_results.charge_distributions.front();

    CHECK(charge_lyt_first.get_charge_state({0, 0, 0}) == charge_state::NEUTRAL);
    CHECK(charge_lyt_first.get_charge_state({10, 0, 0}) == charge_state::NEGATIVE);
    CHECK(charge_lyt_first.get_charge_state({20, 0, 0}) == charge_state::NEGATIVE);
    CHECK(charge_lyt_first.get_charge_state({30, 0, 0}) == charge_state::NEGATIVE);
}

TEST_CASE("ClusterComplete simulation of four SiDBs (far away) with two negatively charged defects in proximity",
          "[clustercomplete]")
{
    layout lyt{};

    lyt.assign_sidb({0, 0, 0}, dot_tag::NORMAL);
    lyt.assign_sidb({10, 0, 0}, dot_tag::NORMAL);
    lyt.assign_sidb({20, 0, 0}, dot_tag::NORMAL);
    lyt.assign_sidb({30, 0, 0}, dot_tag::NORMAL);

    const clustercomplete_params params{.sim_params = simulation_parameters{3, -0.28}};

    lyt.assign_defect({1, 0, 0},
                      defect{defect_type::UNKNOWN, -1, params.sim_params.epsilon_r, params.sim_params.lambda_tf});
    lyt.assign_defect({31, 0, 0},
                      defect{defect_type::UNKNOWN, -1, params.sim_params.epsilon_r, params.sim_params.lambda_tf});

    const auto simulation_results = clustercomplete(lyt, params);

    REQUIRE(!simulation_results.charge_distributions.empty());
    CHECK(simulation_results.lyt.num_defects() == 2);
    const auto& charge_lyt_first = simulation_results.charge_distributions.front();

    CHECK(charge_lyt_first.get_charge_state({0, 0, 0}) == charge_state::NEUTRAL);
    CHECK(charge_lyt_first.get_charge_state({10, 0, 0}) == charge_state::NEGATIVE);
    CHECK(charge_lyt_first.get_charge_state({20, 0, 0}) == charge_state::NEGATIVE);
    CHECK(charge_lyt_first.get_charge_state({30, 0, 0}) == charge_state::NEUTRAL);
}

TEST_CASE("ClusterComplete simulation of four SiDBs (far away) with one negatively and positively charged "
          "defect in proximity",
          "[clustercomplete]")
{
    layout lyt{};

    lyt.assign_sidb({0, 0, 0}, dot_tag::NORMAL);
    lyt.assign_sidb({10, 0, 0}, dot_tag::NORMAL);
    lyt.assign_sidb({20, 0, 0}, dot_tag::NORMAL);
    lyt.assign_sidb({30, 0, 0}, dot_tag::NORMAL);

    const clustercomplete_params params{.sim_params = simulation_parameters{3, -0.28}};

    lyt.assign_defect({1, 0, 0},
                      defect{defect_type::UNKNOWN, 1, params.sim_params.epsilon_r, params.sim_params.lambda_tf});
    lyt.assign_defect({31, 0, 0},
                      defect{defect_type::UNKNOWN, -1, params.sim_params.epsilon_r, params.sim_params.lambda_tf});
    const auto simulation_results = clustercomplete(lyt, params);

    REQUIRE(!simulation_results.charge_distributions.empty());
    CHECK(simulation_results.lyt.num_defects() == 2);
    const auto& charge_lyt_first = simulation_results.charge_distributions.front();

    CHECK(charge_lyt_first.get_charge_state({0, 0, 0}) == charge_state::NEGATIVE);
    CHECK(charge_lyt_first.get_charge_state({10, 0, 0}) == charge_state::NEGATIVE);
    CHECK(charge_lyt_first.get_charge_state({20, 0, 0}) == charge_state::NEGATIVE);
    CHECK(charge_lyt_first.get_charge_state({30, 0, 0}) == charge_state::NEUTRAL);
}

TEST_CASE("ClusterComplete simulation of a one-pair BDL wire with two perturbers", "[clustercomplete]")
{
    layout lyt{};

    lyt.assign_sidb({0, 0, 0}, dot_tag::NORMAL);
    lyt.assign_sidb({5, 0, 0}, dot_tag::NORMAL);
    lyt.assign_sidb({7, 0, 0}, dot_tag::NORMAL);
    lyt.assign_sidb({15, 0, 0}, dot_tag::NORMAL);

    const clustercomplete_params sim_params{.sim_params = simulation_parameters{3, -0.32}};

    const auto simulation_results = clustercomplete(lyt, sim_params);

    REQUIRE(!simulation_results.charge_distributions.empty());

    const auto& charge_lyt_first = simulation_results.charge_distributions.front();

    CHECK(charge_lyt_first.get_charge_state({0, 0, 0}) == charge_state::NEGATIVE);
    CHECK(charge_lyt_first.get_charge_state({5, 0, 0}) == charge_state::NEUTRAL);
    CHECK(charge_lyt_first.get_charge_state({7, 0, 0}) == charge_state::NEGATIVE);
    CHECK(charge_lyt_first.get_charge_state({15, 0, 0}) == charge_state::NEGATIVE);

    CHECK_THAT(charge_lyt_first.energy(), Catch::Matchers::WithinAbs(0.1152677452, ERROR_MARGIN));
}

TEST_CASE("ClusterComplete simulation of a two-pair BDL wire with one perturber", "[clustercomplete]")
{
    layout lyt{};

    lyt.assign_sidb({0, 0, 0}, dot_tag::NORMAL);
    lyt.assign_sidb({5, 0, 0}, dot_tag::NORMAL);
    lyt.assign_sidb({7, 0, 0}, dot_tag::NORMAL);

    lyt.assign_sidb({11, 0, 0}, dot_tag::NORMAL);
    lyt.assign_sidb({13, 0, 0}, dot_tag::NORMAL);

    lyt.assign_sidb({17, 0, 0}, dot_tag::NORMAL);
    lyt.assign_sidb({19, 0, 0}, dot_tag::NORMAL);

    const clustercomplete_params params{.sim_params = simulation_parameters{3, -0.32}};

    const auto simulation_results = clustercomplete(lyt, params);
    auto       size_before        = simulation_results.charge_distributions.size();

    const auto simulation_results_new = clustercomplete(lyt, params);
    auto       size_after             = simulation_results_new.charge_distributions.size();

    CHECK(size_before == 1);
    CHECK(size_after == 1);

    REQUIRE(!simulation_results_new.charge_distributions.empty());

    const auto& charge_lyt_first = simulation_results_new.charge_distributions.front();

    CHECK(charge_lyt_first.get_charge_state({0, 0, 0}) == charge_state::NEGATIVE);
    CHECK(charge_lyt_first.get_charge_state({5, 0, 0}) == charge_state::NEUTRAL);
    CHECK(charge_lyt_first.get_charge_state({7, 0, 0}) == charge_state::NEGATIVE);
    CHECK(charge_lyt_first.get_charge_state({11, 0, 0}) == charge_state::NEUTRAL);
    CHECK(charge_lyt_first.get_charge_state({13, 0, 0}) == charge_state::NEGATIVE);
    CHECK(charge_lyt_first.get_charge_state({17, 0, 0}) == charge_state::NEUTRAL);
    CHECK(charge_lyt_first.get_charge_state({19, 0, 0}) == charge_state::NEGATIVE);

    CHECK_THAT(charge_lyt_first.energy(), Catch::Matchers::WithinAbs(0.2460493219, ERROR_MARGIN));
}

TEST_CASE("6 DBs next to each other (positively charged DBs occur)", "[clustercomplete]")
{
    layout lyt{};

    lyt.assign_sidb({-1, 0, 0}, dot_tag::NORMAL);
    lyt.assign_sidb({2, 0, 0}, dot_tag::NORMAL);
    lyt.assign_sidb({3, 0, 0}, dot_tag::NORMAL);
    lyt.assign_sidb({6, 0, 0}, dot_tag::NORMAL);
    lyt.assign_sidb({7, 0, 0}, dot_tag::NORMAL);
    lyt.assign_sidb({10, 0, 0}, dot_tag::NORMAL);

    const clustercomplete_params params{.sim_params = simulation_parameters{3, -0.25}};

    const auto simulation_results = clustercomplete(lyt, params);

    CHECK(lyt.num_dots() == 6);

    CHECK(simulation_results.charge_distributions.size() == 3);
}

TEST_CASE("seven DBs next to each other, small mu-", "[clustercomplete]")
{
    layout lyt{};

    lyt.assign_sidb({0, 3, 0}, dot_tag::NORMAL);
    lyt.assign_sidb({1, 3, 0}, dot_tag::NORMAL);
    lyt.assign_sidb({2, 3, 0}, dot_tag::NORMAL);
    lyt.assign_sidb({3, 3, 0}, dot_tag::NORMAL);
    lyt.assign_sidb({4, 3, 0}, dot_tag::NORMAL);
    lyt.assign_sidb({5, 3, 0}, dot_tag::NORMAL);
    lyt.assign_sidb({6, 3, 0}, dot_tag::NORMAL);

    const clustercomplete_params params{.sim_params = simulation_parameters{3, -0.25}};

    const auto simulation_results = clustercomplete(lyt, params);

    REQUIRE(simulation_results.charge_distributions.size() == 10);
    for (const auto& distribution : simulation_results.charge_distributions)
    {
        CAPTURE(distribution.charge_index(3));
        CHECK(distribution.energy() < 0.08);
        CHECK(distribution.energy() > -2.74);
    }
}

TEST_CASE("7 DBs next to each other (positively charged DBs occur)", "[clustercomplete]")
{
    layout lyt{};

    lyt.assign_sidb({0, 0, 0}, dot_tag::NORMAL);
    lyt.assign_sidb({1, 0, 0}, dot_tag::NORMAL);
    lyt.assign_sidb({2, 0, 0}, dot_tag::NORMAL);
    lyt.assign_sidb({3, 0, 0}, dot_tag::NORMAL);

    lyt.assign_sidb({4, 0, 0}, dot_tag::NORMAL);
    lyt.assign_sidb({5, 0, 0}, dot_tag::NORMAL);
    lyt.assign_sidb({6, 0, 0}, dot_tag::NORMAL);
    lyt.assign_sidb({7, 0, 0}, dot_tag::NORMAL);

    const clustercomplete_params params{.sim_params = simulation_parameters{3, -0.25}};

    const auto simulation_results = clustercomplete(lyt, params);

    CHECK(simulation_results.charge_distributions.size() == 17);
}

TEST_CASE("7 DBs next to each other | only one physically valid charge distribution with only one neutrally charged DB",
          "[clustercomplete]")
{
    layout lyt{};

    lyt.assign_sidb({-6, 1, 1}, dot_tag::NORMAL);
    lyt.assign_sidb({2, 4, 1}, dot_tag::NORMAL);

    lyt.assign_sidb({4, 6, 0}, dot_tag::NORMAL);
    lyt.assign_sidb({8, 3, 1}, dot_tag::NORMAL);

    lyt.assign_sidb({-8, -3, 1}, dot_tag::NORMAL);
    lyt.assign_sidb({-1, -1, 0}, dot_tag::NORMAL);
    lyt.assign_sidb({0, 2, 0}, dot_tag::NORMAL);

    const clustercomplete_params params{.sim_params = simulation_parameters{3, -0.25}};

    const auto simulation_results = clustercomplete(lyt, params);

    REQUIRE(simulation_results.charge_distributions.size() == 1);
    const auto& distribution = simulation_results.charge_distributions.front();
    REQUIRE(distribution.sites() == lyt.sidbs());
    CHECK(distribution.num_negative_sidbs() == 6);
    CHECK(distribution.num_neutral_sidbs() == 1);
    CHECK(distribution.get_charge_state({2, 4, 1}) == charge_state::NEUTRAL);
}

TEST_CASE("13 DBs which are all negatively charged", "[clustercomplete]")
{
    layout lyt{};

    lyt.assign_sidb({26, 10, 0}, dot_tag::NORMAL);
    lyt.assign_sidb({23, 19, 1}, dot_tag::NORMAL);

    lyt.assign_sidb({0, 5, 0}, dot_tag::NORMAL);
    lyt.assign_sidb({38, 10, 1}, dot_tag::NORMAL);

    lyt.assign_sidb({11, 5, 0}, dot_tag::NORMAL);
    lyt.assign_sidb({13, 2, 1}, dot_tag::NORMAL);

    lyt.assign_sidb({40, 19, 1}, dot_tag::NORMAL);
    lyt.assign_sidb({16, 9, 0}, dot_tag::NORMAL);

    lyt.assign_sidb({19, 16, 1}, dot_tag::NORMAL);
    lyt.assign_sidb({5, 8, 0}, dot_tag::NORMAL);

    lyt.assign_sidb({8, 15, 1}, dot_tag::NORMAL);
    lyt.assign_sidb({39, 9, 0}, dot_tag::NORMAL);

    lyt.assign_sidb({30, 15, 0}, dot_tag::NORMAL);

    const clustercomplete_params params{.sim_params = simulation_parameters{3, -0.32}};

    const auto simulation_results = clustercomplete(lyt, params);

    REQUIRE(!simulation_results.charge_distributions.empty());

    const auto& charge_lyt_first = simulation_results.charge_distributions.front();

    REQUIRE(charge_lyt_first.sites() == lyt.sidbs());
    for (const auto& cell : lyt.sidbs())
    {
        CHECK(charge_lyt_first.get_charge_state(cell) == charge_state::NEGATIVE);
    }

    CHECK(lyt.num_dots() == 13);
}

TEST_CASE("ClusterComplete simulation of positively charged SiDBs", "[clustercomplete]")
{
    layout lyt{};
    lyt.assign_sidb({0, 0, 0}, dot_tag::NORMAL);
    lyt.assign_sidb({4, 0, 0}, dot_tag::NORMAL);
    lyt.assign_sidb({6, 0, 0}, dot_tag::NORMAL);

    lyt.assign_sidb({11, 0, 0}, dot_tag::NORMAL);
    lyt.assign_sidb({12, 0, 0}, dot_tag::NORMAL);
    lyt.assign_sidb({11, 0, 1}, dot_tag::NORMAL);
    lyt.assign_sidb({12, 0, 1}, dot_tag::NORMAL);

    lyt.assign_sidb({18, 0, 0}, dot_tag::NORMAL);
    lyt.assign_sidb({20, 0, 0}, dot_tag::NORMAL);

    const clustercomplete_params params{.sim_params = simulation_parameters{3, -0.32}};

    const auto simulation_results = clustercomplete(lyt, params);

    CHECK(simulation_results.charge_distributions.size() == 4);
    /** @brief Base-3 charge indices retain all assignments, including duplicates. */
    std::vector<uint64_t> indices{};
    for (const auto& distribution : simulation_results.charge_distributions)
    {
        REQUIRE(distribution.sites() == lyt.sidbs());
        CHECK(distribution.num_positive_sidbs() == 2);
        indices.push_back(distribution.charge_index(3));
    }
    CHECK_THAT(indices, Catch::Matchers::UnorderedRangeEquals(std::vector<uint64_t>{2195, 2355, 2675, 2835}));
}

TEST_CASE("ClusterComplete simulation of a Y-shape SiDB arrangement", "[clustercomplete]")
{
    layout lyt{};

    lyt.assign_sidb({-11, -2, 0}, dot_tag::NORMAL);
    lyt.assign_sidb({-10, -1, 0}, dot_tag::NORMAL);
    lyt.assign_sidb({-4, -1, 0}, dot_tag::NORMAL);

    lyt.assign_sidb({-3, -2, 0}, dot_tag::NORMAL);
    lyt.assign_sidb({-7, 0, 1}, dot_tag::NORMAL);

    lyt.assign_sidb({-7, 1, 1}, dot_tag::NORMAL);
    lyt.assign_sidb({-7, 3, 0}, dot_tag::NORMAL);

    const clustercomplete_params sim_params{.sim_params = simulation_parameters{3, -0.32}};

    const auto simulation_results = clustercomplete(lyt, sim_params);

    REQUIRE(!simulation_results.charge_distributions.empty());

    const auto& charge_lyt_first = simulation_results.charge_distributions.front();

    CHECK(charge_lyt_first.get_charge_state({-11, -2, 0}) == charge_state::NEGATIVE);
    CHECK(charge_lyt_first.get_charge_state({-10, -1, 0}) == charge_state::NEUTRAL);
    CHECK(charge_lyt_first.get_charge_state({-3, -2, 0}) == charge_state::NEGATIVE);
    CHECK(charge_lyt_first.get_charge_state({-4, -1, 0}) == charge_state::NEUTRAL);
    CHECK(charge_lyt_first.get_charge_state({-7, 0, 1}) == charge_state::NEGATIVE);
    CHECK(charge_lyt_first.get_charge_state({-7, 1, 1}) == charge_state::NEUTRAL);
    CHECK(charge_lyt_first.get_charge_state({-7, 3, 0}) == charge_state::NEGATIVE);

    CHECK_THAT(charge_lyt_first.energy(), Catch::Matchers::WithinAbs(0.3191788254, ERROR_MARGIN));
}

TEST_CASE("ClusterComplete simulation of a Y-shape SiDB OR gate with input 01, check energy and charge "
          "distribution",
          "[clustercomplete]")
{
    layout lyt{};

    lyt.assign_sidb({16, 1, 0}, dot_tag::NORMAL);
    lyt.assign_sidb({6, 2, 0}, dot_tag::NORMAL);
    lyt.assign_sidb({14, 2, 0}, dot_tag::NORMAL);

    lyt.assign_sidb({8, 3, 0}, dot_tag::NORMAL);
    lyt.assign_sidb({12, 3, 0}, dot_tag::NORMAL);

    lyt.assign_sidb({10, 5, 0}, dot_tag::NORMAL);
    lyt.assign_sidb({10, 6, 1}, dot_tag::NORMAL);

    lyt.assign_sidb({10, 8, 1}, dot_tag::NORMAL);

    const clustercomplete_params sim_params{.sim_params = simulation_parameters{2, -0.28}};

    const auto simulation_results = clustercomplete(lyt, sim_params);

    REQUIRE(!simulation_results.charge_distributions.empty());
    const auto& charge_lyt_first = simulation_results.charge_distributions.front();

    CHECK(charge_lyt_first.get_charge_state({6, 2, 0}) == charge_state::NEGATIVE);
    CHECK(charge_lyt_first.get_charge_state({12, 3, 0}) == charge_state::NEGATIVE);
    CHECK(charge_lyt_first.get_charge_state({10, 8, 1}) == charge_state::NEGATIVE);
    CHECK(charge_lyt_first.get_charge_state({10, 6, 1}) == charge_state::NEGATIVE);
    CHECK(charge_lyt_first.get_charge_state({16, 1, 0}) == charge_state::NEGATIVE);
    CHECK(charge_lyt_first.get_charge_state({10, 5, 0}) == charge_state::NEUTRAL);
    CHECK(charge_lyt_first.get_charge_state({14, 2, 0}) == charge_state::NEUTRAL);
    CHECK(charge_lyt_first.get_charge_state({8, 3, 0}) == charge_state::NEUTRAL);

    CHECK_THAT(charge_lyt_first.energy(), Catch::Matchers::WithinAbs(0.4662582096, ERROR_MARGIN));
}

TEST_CASE("ClusterComplete simulation of a Y-shape SiDB OR gate with input 01 and local external potential at "
          "perturber",
          "[clustercomplete]")
{
    layout lyt{};

    lyt.assign_sidb({6, 2, 0}, dot_tag::NORMAL);
    lyt.assign_sidb({8, 3, 0}, dot_tag::NORMAL);
    lyt.assign_sidb({12, 3, 0}, dot_tag::NORMAL);

    lyt.assign_sidb({14, 2, 0}, dot_tag::NORMAL);
    lyt.assign_sidb({10, 5, 0}, dot_tag::NORMAL);

    lyt.assign_sidb({10, 6, 1}, dot_tag::NORMAL);
    lyt.assign_sidb({10, 8, 1}, dot_tag::NORMAL);
    lyt.assign_sidb({16, 1, 0}, dot_tag::NORMAL);

    const clustercomplete_params params{.sim_params               = simulation_parameters{3, -0.28},
                                        .local_external_potential = {{{6, 2, 0}, -0.5}}};

    const auto simulation_results = clustercomplete(lyt, params);

    REQUIRE(!simulation_results.charge_distributions.empty());
    const auto& charge_lyt_first = simulation_results.charge_distributions.front();

    CHECK(charge_lyt_first.get_charge_state({6, 2, 0}) == charge_state::NEUTRAL);
    CHECK(charge_lyt_first.get_charge_state({12, 3, 0}) == charge_state::NEUTRAL);
    CHECK(charge_lyt_first.get_charge_state({10, 8, 1}) == charge_state::NEGATIVE);
    CHECK(charge_lyt_first.get_charge_state({10, 6, 1}) == charge_state::NEUTRAL);
    CHECK(charge_lyt_first.get_charge_state({16, 1, 0}) == charge_state::NEGATIVE);
    CHECK(charge_lyt_first.get_charge_state({10, 5, 0}) == charge_state::NEGATIVE);
    CHECK(charge_lyt_first.get_charge_state({14, 2, 0}) == charge_state::NEUTRAL);
    CHECK(charge_lyt_first.get_charge_state({8, 3, 0}) == charge_state::NEGATIVE);
}

TEST_CASE("ClusterComplete simulation  of a Y-shape SiDB OR gate with input 01 and global external potential",
          "[clustercomplete]")
{
    layout lyt{};

    lyt.assign_sidb({6, 2, 0}, dot_tag::NORMAL);
    lyt.assign_sidb({8, 3, 0}, dot_tag::NORMAL);
    lyt.assign_sidb({12, 3, 0}, dot_tag::NORMAL);

    lyt.assign_sidb({14, 2, 0}, dot_tag::NORMAL);
    lyt.assign_sidb({10, 5, 0}, dot_tag::NORMAL);

    lyt.assign_sidb({10, 6, 1}, dot_tag::NORMAL);
    lyt.assign_sidb({10, 8, 1}, dot_tag::NORMAL);
    lyt.assign_sidb({16, 1, 0}, dot_tag::NORMAL);

    const clustercomplete_params params{.sim_params = simulation_parameters{3, -0.28}, .global_potential = -0.5};

    const auto simulation_results = clustercomplete(lyt, params);

    REQUIRE(!simulation_results.charge_distributions.empty());
    const auto& charge_lyt_first = simulation_results.charge_distributions.front();

    CHECK(charge_lyt_first.get_charge_state({6, 2, 0}) == charge_state::NEUTRAL);
    CHECK(charge_lyt_first.get_charge_state({12, 3, 0}) == charge_state::NEUTRAL);
    CHECK(charge_lyt_first.get_charge_state({10, 8, 1}) == charge_state::NEUTRAL);
    CHECK(charge_lyt_first.get_charge_state({10, 6, 1}) == charge_state::NEUTRAL);
    CHECK(charge_lyt_first.get_charge_state({16, 1, 0}) == charge_state::NEUTRAL);
    CHECK(charge_lyt_first.get_charge_state({10, 5, 0}) == charge_state::NEUTRAL);
    CHECK(charge_lyt_first.get_charge_state({14, 2, 0}) == charge_state::NEUTRAL);
    CHECK(charge_lyt_first.get_charge_state({8, 3, 0}) == charge_state::NEUTRAL);
}

TEST_CASE("ClusterComplete simulation of a Y-shape SiDB OR gate with input 01 and global external potential (high)",
          "[clustercomplete]")
{
    layout lyt{};

    lyt.assign_sidb({6, 2, 0}, dot_tag::NORMAL);
    lyt.assign_sidb({8, 3, 0}, dot_tag::NORMAL);
    lyt.assign_sidb({12, 3, 0}, dot_tag::NORMAL);

    lyt.assign_sidb({14, 2, 0}, dot_tag::NORMAL);
    lyt.assign_sidb({10, 5, 0}, dot_tag::NORMAL);

    lyt.assign_sidb({10, 6, 1}, dot_tag::NORMAL);
    lyt.assign_sidb({10, 8, 1}, dot_tag::NORMAL);
    lyt.assign_sidb({16, 1, 0}, dot_tag::NORMAL);

    const clustercomplete_params params{.sim_params = simulation_parameters{3, -0.28}, .global_potential = -2};

    const auto simulation_results = clustercomplete(lyt, params);

    REQUIRE(!simulation_results.charge_distributions.empty());
    const auto& charge_lyt_first = simulation_results.charge_distributions.front();

    CHECK(charge_lyt_first.get_charge_state({6, 2, 0}) == charge_state::POSITIVE);
    CHECK(charge_lyt_first.get_charge_state({12, 3, 0}) == charge_state::POSITIVE);
    CHECK(charge_lyt_first.get_charge_state({10, 8, 1}) == charge_state::POSITIVE);
    CHECK(charge_lyt_first.get_charge_state({10, 6, 1}) == charge_state::POSITIVE);
    CHECK(charge_lyt_first.get_charge_state({16, 1, 0}) == charge_state::POSITIVE);
    CHECK(charge_lyt_first.get_charge_state({10, 5, 0}) == charge_state::POSITIVE);
    CHECK(charge_lyt_first.get_charge_state({14, 2, 0}) == charge_state::POSITIVE);
    CHECK(charge_lyt_first.get_charge_state({8, 3, 0}) == charge_state::POSITIVE);
}

TEST_CASE("ClusterComplete simulation of a Y-shape SiDB OR gate with input 01 under varying physical parameters",
          "[clustercomplete]")
{
    layout lyt{};

    lyt.assign_sidb({6, 2, 0}, dot_tag::NORMAL);
    lyt.assign_sidb({8, 3, 0}, dot_tag::NORMAL);
    lyt.assign_sidb({12, 3, 0}, dot_tag::NORMAL);

    lyt.assign_sidb({14, 2, 0}, dot_tag::NORMAL);
    lyt.assign_sidb({10, 5, 0}, dot_tag::NORMAL);

    lyt.assign_sidb({10, 6, 1}, dot_tag::NORMAL);
    lyt.assign_sidb({10, 8, 1}, dot_tag::NORMAL);
    lyt.assign_sidb({16, 1, 0}, dot_tag::NORMAL);

    clustercomplete_params params{.sim_params = simulation_parameters{2, -0.28}};

    SECTION("Check if ClusterComplete is deterministic")
    {
        std::set<double>   ground_state{};
        std::set<uint64_t> charge_index{};
#ifdef NDEBUG
        for (auto i = 0; i < 10000; i++)
#else
        for (auto i = 0; i < 100; i++)
#endif
        {
            CAPTURE(i);
            const auto simulation_results = clustercomplete(lyt, params);
            REQUIRE(!simulation_results.charge_distributions.empty());
            const auto& charge_lyt_first = simulation_results.charge_distributions.front();
            ground_state.insert(round_to_n_decimal_places(charge_lyt_first.energy(), 6));
            charge_index.insert(charge_lyt_first.charge_index(3));
        }
        CHECK(ground_state.size() == 1);
        CHECK(charge_index.size() == 1);
    }

    SECTION("Add SiDBs which are positively charged in the ground state, layout does not fulfill the logic anymore.")
    {
        params.sim_params.base = 3;
        lyt.assign_sidb({15, 2, 1}, dot_tag::NORMAL);
        lyt.assign_sidb({15, 2, 0}, dot_tag::NORMAL);

        const auto simulation_results = clustercomplete(lyt, params);
        REQUIRE(!simulation_results.charge_distributions.empty());
        // find the ground state, which is the charge distribution with the lowest energy
        const auto ground_state =
            std::ranges::min_element(simulation_results.charge_distributions,
                                     [](const auto& lhs, const auto& rhs) { return lhs.energy() < rhs.energy(); });

        CHECK(ground_state->num_positive_sidbs() > 0);
    }

    SECTION("Standard Physical Parameters")
    {
        const auto simulation_results = clustercomplete(lyt, params);

        REQUIRE(!simulation_results.charge_distributions.empty());
        const auto& charge_lyt_first = simulation_results.charge_distributions.front();

        CHECK(charge_lyt_first.get_charge_state({6, 2, 0}) == charge_state::NEGATIVE);
        CHECK(charge_lyt_first.get_charge_state({12, 3, 0}) == charge_state::NEGATIVE);
        CHECK(charge_lyt_first.get_charge_state({10, 8, 1}) == charge_state::NEGATIVE);
        CHECK(charge_lyt_first.get_charge_state({10, 6, 1}) == charge_state::NEGATIVE);
        CHECK(charge_lyt_first.get_charge_state({16, 1, 0}) == charge_state::NEGATIVE);
        CHECK(charge_lyt_first.get_charge_state({10, 5, 0}) == charge_state::NEUTRAL);
        CHECK(charge_lyt_first.get_charge_state({14, 2, 0}) == charge_state::NEUTRAL);
        CHECK(charge_lyt_first.get_charge_state({8, 3, 0}) == charge_state::NEUTRAL);

        CHECK_THAT(charge_lyt_first.energy(), Catch::Matchers::WithinAbs(0.4662582096, ERROR_MARGIN));
    }

    SECTION("Increased mu_minus")
    {
        params.sim_params.mu_minus = -0.1;

        const auto simulation_results = clustercomplete(lyt, params);

        REQUIRE(!simulation_results.charge_distributions.empty());
        const auto& charge_lyt_first = simulation_results.charge_distributions.front();

        CHECK(charge_lyt_first.get_charge_state({6, 2, 0}) == charge_state::NEGATIVE);
        CHECK(charge_lyt_first.get_charge_state({12, 3, 0}) == charge_state::NEUTRAL);
        CHECK(charge_lyt_first.get_charge_state({10, 8, 1}) == charge_state::NEGATIVE);
        CHECK(charge_lyt_first.get_charge_state({10, 6, 1}) == charge_state::NEUTRAL);
        CHECK(charge_lyt_first.get_charge_state({16, 1, 0}) == charge_state::NEGATIVE);
        CHECK(charge_lyt_first.get_charge_state({10, 5, 0}) == charge_state::NEUTRAL);
        CHECK(charge_lyt_first.get_charge_state({14, 2, 0}) == charge_state::NEUTRAL);
        CHECK(charge_lyt_first.get_charge_state({8, 3, 0}) == charge_state::NEUTRAL);

        CHECK_THAT(charge_lyt_first.energy(), Catch::Matchers::WithinAbs(0.061037632, ERROR_MARGIN));
    }

    SECTION("Decreased mu_minus")
    {
        params.sim_params.mu_minus = -0.7;

        const auto simulation_results = clustercomplete(lyt, params);

        REQUIRE(!simulation_results.charge_distributions.empty());
        const auto& charge_lyt_first = simulation_results.charge_distributions.front();

        CHECK(charge_lyt_first.get_charge_state({6, 2, 0}) == charge_state::NEGATIVE);
        CHECK(charge_lyt_first.get_charge_state({12, 3, 0}) == charge_state::NEGATIVE);
        CHECK(charge_lyt_first.get_charge_state({10, 8, 1}) == charge_state::NEGATIVE);
        CHECK(charge_lyt_first.get_charge_state({10, 6, 1}) == charge_state::NEGATIVE);
        CHECK(charge_lyt_first.get_charge_state({16, 1, 0}) == charge_state::NEGATIVE);
        CHECK(charge_lyt_first.get_charge_state({10, 5, 0}) == charge_state::NEGATIVE);
        CHECK(charge_lyt_first.get_charge_state({14, 2, 0}) == charge_state::NEGATIVE);
        CHECK(charge_lyt_first.get_charge_state({8, 3, 0}) == charge_state::NEGATIVE);

        CHECK_THAT(charge_lyt_first.energy(), Catch::Matchers::WithinAbs(2.069954113, ERROR_MARGIN));
    }

    SECTION("Decreased lambda_tf")
    {
        params.sim_params.lambda_tf = 1;

        const auto simulation_results = clustercomplete(lyt, params);

        REQUIRE(!simulation_results.charge_distributions.empty());
        const auto& charge_lyt_first = simulation_results.charge_distributions.front();

        CHECK(charge_lyt_first.get_charge_state({6, 2, 0}) == charge_state::NEGATIVE);
        CHECK(charge_lyt_first.get_charge_state({12, 3, 0}) == charge_state::NEGATIVE);
        CHECK(charge_lyt_first.get_charge_state({10, 8, 1}) == charge_state::NEGATIVE);
        CHECK(charge_lyt_first.get_charge_state({10, 6, 1}) == charge_state::NEGATIVE);
        CHECK(charge_lyt_first.get_charge_state({16, 1, 0}) == charge_state::NEGATIVE);
        CHECK(charge_lyt_first.get_charge_state({10, 5, 0}) == charge_state::NEGATIVE);
        CHECK(charge_lyt_first.get_charge_state({14, 2, 0}) == charge_state::NEGATIVE);
        CHECK(charge_lyt_first.get_charge_state({8, 3, 0}) == charge_state::NEGATIVE);

        CHECK_THAT(charge_lyt_first.energy(), Catch::Matchers::WithinAbs(0.5432404075, ERROR_MARGIN));
    }

    SECTION("Increased lambda_tf")
    {
        params.sim_params.lambda_tf = 10;

        const auto simulation_results = clustercomplete(lyt, params);

        REQUIRE(!simulation_results.charge_distributions.empty());
        const auto& charge_lyt_first = simulation_results.charge_distributions.front();

        CHECK(charge_lyt_first.get_charge_state({6, 2, 0}) == charge_state::NEGATIVE);
        CHECK(charge_lyt_first.get_charge_state({12, 3, 0}) == charge_state::NEUTRAL);
        CHECK(charge_lyt_first.get_charge_state({10, 8, 1}) == charge_state::NEGATIVE);
        CHECK(charge_lyt_first.get_charge_state({10, 6, 1}) == charge_state::NEUTRAL);
        CHECK(charge_lyt_first.get_charge_state({16, 1, 0}) == charge_state::NEGATIVE);
        CHECK(charge_lyt_first.get_charge_state({10, 5, 0}) == charge_state::NEGATIVE);
        CHECK(charge_lyt_first.get_charge_state({14, 2, 0}) == charge_state::NEUTRAL);
        CHECK(charge_lyt_first.get_charge_state({8, 3, 0}) == charge_state::NEUTRAL);

        CHECK_THAT(charge_lyt_first.energy(), Catch::Matchers::WithinAbs(0.2930574885, ERROR_MARGIN));
    }

    SECTION("Increased epsilon_r")
    {
        params.sim_params.epsilon_r = 10;

        const auto simulation_results = clustercomplete(lyt, params);

        REQUIRE(!simulation_results.charge_distributions.empty());
        const auto& charge_lyt_first = simulation_results.charge_distributions.front();

        CHECK(charge_lyt_first.get_charge_state({6, 2, 0}) == charge_state::NEGATIVE);
        CHECK(charge_lyt_first.get_charge_state({12, 3, 0}) == charge_state::NEGATIVE);
        CHECK(charge_lyt_first.get_charge_state({10, 8, 1}) == charge_state::NEGATIVE);
        CHECK(charge_lyt_first.get_charge_state({10, 6, 1}) == charge_state::NEGATIVE);
        CHECK(charge_lyt_first.get_charge_state({16, 1, 0}) == charge_state::NEGATIVE);
        CHECK(charge_lyt_first.get_charge_state({10, 5, 0}) == charge_state::NEUTRAL);
        CHECK(charge_lyt_first.get_charge_state({14, 2, 0}) == charge_state::NEUTRAL);
        CHECK(charge_lyt_first.get_charge_state({8, 3, 0}) == charge_state::NEGATIVE);

        CHECK_THAT(charge_lyt_first.energy(), Catch::Matchers::WithinAbs(0.505173434, ERROR_MARGIN));
    }
}

TEST_CASE("Exact Cluster Simulation of 2 Bestagon NAND gates", "[clustercomplete]")
{
    hexagonal_gate_layout gate_lyt{arrangement::EVEN_ROW, {3, 3}};
    /** @brief NAND function with two declared input slots. */
    kitty::dynamic_truth_table nand_function{2};
    kitty::create_from_hex_string(nand_function, "7");
    const auto first_gate  = gate_lyt.create_gate({}, nand_function, {0, 0});
    const auto second_gate = gate_lyt.create_gate({}, nand_function, {2, 2});

    REQUIRE(gate_lyt.num_gates() == 2);
    REQUIRE(first_gate != second_gate);
    for (const auto id : std::array{first_gate, second_gate})
    {
        REQUIRE(gate_lyt.is_nand(id));
        REQUIRE(gate_lyt.input_count(id) == 2);
        CHECK_FALSE(gate_lyt.source({id, 0}).has_value());
        CHECK_FALSE(gate_lyt.source({id, 1}).has_value());
    }

    const auto cell_lyt = apply_gate_library<bestagon_library>(gate_lyt);

    clustercomplete_params params{.sim_params = simulation_parameters{2}};

    SECTION("Base 2, multiple threads")
    {
        const result& res = clustercomplete(cell_lyt, params);

        CHECK(res.charge_distributions.size() == 81);
        CHECK_THAT(minimum_energy(res.charge_distributions.cbegin(), res.charge_distributions.cend()),
                   Catch::Matchers::WithinAbs(1.3192717848, ERROR_MARGIN));
    }

    SECTION("Base 3, multiple threads")
    {
        params.sim_params.base = 3;

        const result& res = clustercomplete(cell_lyt, params);

        CHECK(res.charge_distributions.size() == 81);
        CHECK_THAT(minimum_energy(res.charge_distributions.cbegin(), res.charge_distributions.cend()),
                   Catch::Matchers::WithinAbs(1.3192717848, ERROR_MARGIN));
    }

    // from now on, we use only one thread
    params.available_threads = 1;

    SECTION("Base 2, single thread")
    {
        params.sim_params.base = 2;

        const result& res = clustercomplete(cell_lyt, params);

        CHECK(res.charge_distributions.size() == 81);
        CHECK_THAT(minimum_energy(res.charge_distributions.cbegin(), res.charge_distributions.cend()),
                   Catch::Matchers::WithinAbs(1.3192717848, ERROR_MARGIN));
    }

    SECTION("Base 3, single thread")
    {
        params.sim_params.base = 3;

        const result& res = clustercomplete(cell_lyt, params);

        CHECK(res.charge_distributions.size() == 81);
        CHECK_THAT(minimum_energy(res.charge_distributions.cbegin(), res.charge_distributions.cend()),
                   Catch::Matchers::WithinAbs(1.3192717848, ERROR_MARGIN));
    }
}

TEST_CASE("ClusterComplete gate simulation of Si-111 surface", "[clustercomplete]")
{
    layout lyt{lattice::si_111_1x1()};
    lyt.assign_sidb({0, 0, 0}, dot_tag::NORMAL);
    lyt.assign_sidb({1, 1, 1}, dot_tag::NORMAL);
    lyt.assign_sidb({2, 2, 1}, dot_tag::NORMAL);

    lyt.assign_sidb({8, 0, 0}, dot_tag::NORMAL);
    lyt.assign_sidb({6, 1, 1}, dot_tag::NORMAL);
    lyt.assign_sidb({5, 2, 1}, dot_tag::NORMAL);

    lyt.assign_sidb({4, 8, 0}, dot_tag::NORMAL);
    lyt.assign_sidb({4, 10, 0}, dot_tag::NORMAL);

    lyt.assign_sidb({4, 14, 0}, dot_tag::NORMAL);

    const clustercomplete_params params{.sim_params = simulation_parameters{2, -0.32, 5.6, 5}};

    const auto simulation_results = clustercomplete(lyt, params);

    const auto ground_state = simulation_results.groundstates();
    REQUIRE(ground_state.size() == 1);

    CHECK(ground_state.front().get_charge_state({0, 0, 0}) == charge_state::NEGATIVE);
    CHECK(ground_state.front().get_charge_state({1, 1, 1}) == charge_state::NEUTRAL);
    CHECK(ground_state.front().get_charge_state({2, 2, 1}) == charge_state::NEGATIVE);
    CHECK(ground_state.front().get_charge_state({8, 0, 0}) == charge_state::NEGATIVE);
    CHECK(ground_state.front().get_charge_state({6, 1, 1}) == charge_state::NEUTRAL);
    CHECK(ground_state.front().get_charge_state({5, 2, 1}) == charge_state::NEGATIVE);
    CHECK(ground_state.front().get_charge_state({4, 8, 0}) == charge_state::NEUTRAL);
    CHECK(ground_state.front().get_charge_state({4, 10, 0}) == charge_state::NEGATIVE);
    CHECK(ground_state.front().get_charge_state({4, 14, 0}) == charge_state::NEGATIVE);
}

TEST_CASE("ClusterComplete AND gate simulation of Si-111 surface", "[clustercomplete]")
{
    SECTION("no input applied")
    {
        const auto                   lyt = blueprints::and_gate_111();
        const clustercomplete_params params{.sim_params = simulation_parameters{2, -0.32, 5.6, 5}};

        const auto simulation_results = clustercomplete(lyt, params);

        const auto ground_state = simulation_results.groundstates();
        REQUIRE(ground_state.size() == 1);

        CHECK(ground_state.front().get_charge_state({0, 0, 0}) == charge_state::NEGATIVE);
        CHECK(ground_state.front().get_charge_state({1, 1, 1}) == charge_state::NEGATIVE);
        CHECK(ground_state.front().get_charge_state({25, 0, 0}) == charge_state::NEGATIVE);
        CHECK(ground_state.front().get_charge_state({23, 1, 1}) == charge_state::NEGATIVE);
        CHECK(ground_state.front().get_charge_state({4, 4, 0}) == charge_state::NEUTRAL);
        CHECK(ground_state.front().get_charge_state({21, 4, 0}) == charge_state::NEUTRAL);
        CHECK(ground_state.front().get_charge_state({5, 5, 1}) == charge_state::NEGATIVE);
        CHECK(ground_state.front().get_charge_state({19, 5, 1}) == charge_state::NEGATIVE);

        CHECK(ground_state.front().get_charge_state({17, 8, 0}) == charge_state::NEUTRAL);
        CHECK(ground_state.front().get_charge_state({8, 8, 0}) == charge_state::NEUTRAL);
        CHECK(ground_state.front().get_charge_state({9, 9, 1}) == charge_state::NEGATIVE);
        CHECK(ground_state.front().get_charge_state({15, 9, 1}) == charge_state::NEGATIVE);

        CHECK(ground_state.front().get_charge_state({10, 18, 0}) == charge_state::NEGATIVE);
        CHECK(ground_state.front().get_charge_state({13, 17, 0}) == charge_state::NEUTRAL);
        CHECK(ground_state.front().get_charge_state({16, 18, 0}) == charge_state::NEGATIVE);

        CHECK(ground_state.front().get_charge_state({15, 21, 1}) == charge_state::NEUTRAL);
        CHECK(ground_state.front().get_charge_state({17, 23, 0}) == charge_state::NEGATIVE);

        CHECK(ground_state.front().get_charge_state({19, 25, 1}) == charge_state::NEUTRAL);
        CHECK(ground_state.front().get_charge_state({21, 27, 0}) == charge_state::NEGATIVE);

        CHECK(ground_state.front().get_charge_state({23, 29, 1}) == charge_state::NEGATIVE);
    }

    SECTION("10 input applied")
    {
        auto lyt = blueprints::and_gate_111();
        lyt.assign_sidb({0, 0, 0}, dot_tag::EMPTY);
        lyt.assign_sidb({23, 1, 1}, dot_tag::EMPTY);

        const clustercomplete_params params{.sim_params = simulation_parameters{2, -0.32, 5.6, 5}};

        const auto simulation_results = clustercomplete(lyt, params);
        CHECK(simulation_results.charge_distributions.size() == 7);

        const auto ground_state = simulation_results.groundstates();

        REQUIRE(ground_state.size() == 1);

        CHECK(ground_state.front().get_charge_state({1, 1, 1}) == charge_state::NEGATIVE);
        CHECK(ground_state.front().get_charge_state({25, 0, 0}) == charge_state::NEGATIVE);

        CHECK(ground_state.front().get_charge_state({4, 4, 0}) == charge_state::NEUTRAL);
        CHECK(ground_state.front().get_charge_state({21, 4, 0}) == charge_state::NEGATIVE);
        CHECK(ground_state.front().get_charge_state({5, 5, 1}) == charge_state::NEGATIVE);
        CHECK(ground_state.front().get_charge_state({19, 5, 1}) == charge_state::NEUTRAL);

        CHECK(ground_state.front().get_charge_state({8, 8, 0}) == charge_state::NEUTRAL);
        CHECK(ground_state.front().get_charge_state({17, 8, 0}) == charge_state::NEGATIVE);
        CHECK(ground_state.front().get_charge_state({9, 9, 1}) == charge_state::NEGATIVE);
        CHECK(ground_state.front().get_charge_state({15, 9, 1}) == charge_state::NEUTRAL);

        CHECK(ground_state.front().get_charge_state({10, 18, 0}) == charge_state::NEGATIVE);
        CHECK(ground_state.front().get_charge_state({13, 17, 0}) == charge_state::NEGATIVE);
        CHECK(ground_state.front().get_charge_state({16, 18, 0}) == charge_state::NEUTRAL);

        CHECK(ground_state.front().get_charge_state({15, 21, 1}) == charge_state::NEGATIVE);
        CHECK(ground_state.front().get_charge_state({17, 23, 0}) == charge_state::NEUTRAL);

        CHECK(ground_state.front().get_charge_state({19, 25, 1}) == charge_state::NEGATIVE);
        CHECK(ground_state.front().get_charge_state({21, 27, 0}) == charge_state::NEUTRAL);

        CHECK(ground_state.front().get_charge_state({23, 29, 1}) == charge_state::NEGATIVE);
    }
}

TEST_CASE("Special test cases", "[clustercomplete]")
{
    SECTION("Test case 1")
    {
        layout lyt{};

        lyt.assign_sidb({2, 1, 0}, dot_tag::NORMAL);
        lyt.assign_sidb({1, 1, 1}, dot_tag::NORMAL);
        lyt.assign_sidb({1, 2, 0}, dot_tag::NORMAL);

        const clustercomplete_params params{.sim_params = simulation_parameters{3, -0.32}};

        const auto simulation_results = clustercomplete(lyt, params);
        CHECK(simulation_results.charge_distributions.size() == 2);
    }
    SECTION("Test case 2")
    {
        layout lyt{};

        lyt.assign_sidb({22, 1, 0}, dot_tag::NORMAL);
        lyt.assign_sidb({24, 2, 1}, dot_tag::NORMAL);
        lyt.assign_sidb({23, 3, 1}, dot_tag::NORMAL);
        lyt.assign_sidb({13, 4, 0}, dot_tag::NORMAL);
        lyt.assign_sidb({10, 4, 1}, dot_tag::NORMAL);
        lyt.assign_sidb({1, 5, 1}, dot_tag::NORMAL);
        lyt.assign_sidb({0, 6, 0}, dot_tag::NORMAL);
        lyt.assign_sidb({1, 6, 0}, dot_tag::NORMAL);
        lyt.assign_sidb({24, 6, 0}, dot_tag::NORMAL);
        lyt.assign_sidb({4, 6, 1}, dot_tag::NORMAL);
        lyt.assign_sidb({3, 7, 1}, dot_tag::NORMAL);
        lyt.assign_sidb({0, 8, 1}, dot_tag::NORMAL);
        lyt.assign_sidb({1, 8, 1}, dot_tag::NORMAL);
        lyt.assign_sidb({9, 9, 0}, dot_tag::NORMAL);
        lyt.assign_sidb({24, 9, 0}, dot_tag::NORMAL);
        lyt.assign_sidb({22, 9, 1}, dot_tag::NORMAL);
        lyt.assign_sidb({13, 10, 0}, dot_tag::NORMAL);
        lyt.assign_sidb({14, 10, 0}, dot_tag::NORMAL);
        lyt.assign_sidb({1, 11, 1}, dot_tag::NORMAL);
        lyt.assign_sidb({17, 11, 1}, dot_tag::NORMAL);

        const clustercomplete_params params{.sim_params = simulation_parameters{3, -0.32}};

        const auto simulation_results = clustercomplete(lyt, params);
        CHECK(simulation_results.charge_distributions.size() == 21);
    }

    SECTION("Test case 3")
    {
        layout lyt{};

        lyt.assign_sidb({0, 0, 0}, dot_tag::NORMAL);
        lyt.assign_sidb({1, 0, 0}, dot_tag::NORMAL);
        lyt.assign_sidb({3, 0, 0}, dot_tag::NORMAL);
        lyt.assign_sidb({0, 1, 0}, dot_tag::NORMAL);

        const clustercomplete_params params{.sim_params = simulation_parameters{3, -0.32}};

        const auto simulation_results = clustercomplete(lyt, params);
        CHECK(simulation_results.charge_distributions.size() == 3);
    }

    SECTION("Test case 4")
    {
        layout lyt{};

        lyt.assign_sidb({0, 0, 0}, dot_tag::NORMAL);
        lyt.assign_sidb({0, 1, 1}, dot_tag::NORMAL);
        lyt.assign_sidb({9, 3, 0}, dot_tag::NORMAL);
        lyt.assign_sidb({2, 4, 0}, dot_tag::NORMAL);

        const clustercomplete_params params{.sim_params = simulation_parameters{3, -0.32}};

        const auto simulation_results = clustercomplete(lyt, params);

        CHECK(simulation_results.charge_distributions.size() == 2);
    }

    SECTION("Test case 5")
    {
        layout lyt{};

        lyt.assign_sidb({2, 2, 1}, dot_tag::NORMAL);
        lyt.assign_sidb({2, 3, 0}, dot_tag::NORMAL);
        lyt.assign_sidb({7, 3, 1}, dot_tag::NORMAL);
        lyt.assign_sidb({7, 4, 0}, dot_tag::NORMAL);
        lyt.assign_sidb({8, 4, 1}, dot_tag::NORMAL);

        const result& cc_res = clustercomplete(lyt);

        REQUIRE(cc_res.charge_distributions.size() == 2);
    }

    SECTION("Test case 6")
    {
        layout lyt{};

        lyt.assign_sidb({3, 0, 0}, dot_tag::NORMAL);
        lyt.assign_sidb({4, 0, 0}, dot_tag::NORMAL);
        lyt.assign_sidb({13, 0, 1}, dot_tag::NORMAL);
        lyt.assign_sidb({5, 1, 1}, dot_tag::NORMAL);
        lyt.assign_sidb({22, 3, 0}, dot_tag::NORMAL);
        lyt.assign_sidb({11, 5, 1}, dot_tag::NORMAL);
        lyt.assign_sidb({2, 6, 1}, dot_tag::NORMAL);
        lyt.assign_sidb({4, 6, 1}, dot_tag::NORMAL);
        lyt.assign_sidb({23, 7, 1}, dot_tag::NORMAL);
        lyt.assign_sidb({16, 8, 0}, dot_tag::NORMAL);
        lyt.assign_sidb({8, 8, 1}, dot_tag::NORMAL);
        lyt.assign_sidb({15, 9, 0}, dot_tag::NORMAL);
        lyt.assign_sidb({1, 10, 1}, dot_tag::NORMAL);
        lyt.assign_sidb({12, 10, 1}, dot_tag::NORMAL);
        lyt.assign_sidb({14, 10, 1}, dot_tag::NORMAL);
        lyt.assign_sidb({9, 11, 0}, dot_tag::NORMAL);
        lyt.assign_sidb({24, 11, 0}, dot_tag::NORMAL);
        lyt.assign_sidb({10, 11, 1}, dot_tag::NORMAL);
        lyt.assign_sidb({13, 12, 0}, dot_tag::NORMAL);
        lyt.assign_sidb({24, 12, 0}, dot_tag::NORMAL);

        const simulation_parameters params{3, -0.32, 5.6, 5.0};

        result cc_res = clustercomplete(lyt, clustercomplete_params{.sim_params = params});

        std::ranges::sort(cc_res.charge_distributions,
                          [](const auto& lhs, const auto& rhs) { return lhs.energy() < rhs.energy(); });

        REQUIRE(cc_res.charge_distributions.size() == 2);

        const auto groundstate  = cc_res.charge_distributions[0];
        const auto excitedstate = cc_res.charge_distributions[1];

        CHECK(groundstate.get_charge_state({3, 0, 0}) == charge_state::NEGATIVE);
        CHECK(groundstate.get_charge_state({4, 0, 0}) == charge_state::POSITIVE);
        CHECK(groundstate.get_charge_state({13, 0, 1}) == charge_state::NEGATIVE);
        CHECK(groundstate.get_charge_state({5, 1, 1}) == charge_state::NEGATIVE);
        CHECK(groundstate.get_charge_state({22, 3, 0}) == charge_state::NEGATIVE);
        CHECK(groundstate.get_charge_state({11, 5, 1}) == charge_state::NEGATIVE);
        CHECK(groundstate.get_charge_state({2, 6, 1}) == charge_state::NEGATIVE);
        CHECK(groundstate.get_charge_state({4, 6, 1}) == charge_state::NEUTRAL);
        CHECK(groundstate.get_charge_state({23, 7, 1}) == charge_state::NEGATIVE);
        CHECK(groundstate.get_charge_state({16, 8, 0}) == charge_state::NEGATIVE);
        CHECK(groundstate.get_charge_state({8, 8, 1}) == charge_state::NEGATIVE);
        CHECK(groundstate.get_charge_state({15, 9, 0}) == charge_state::NEUTRAL);
        CHECK(groundstate.get_charge_state({1, 10, 1}) == charge_state::NEGATIVE);
        CHECK(groundstate.get_charge_state({12, 10, 1}) == charge_state::NEUTRAL);
        CHECK(groundstate.get_charge_state({14, 10, 1}) == charge_state::NEUTRAL);
        CHECK(groundstate.get_charge_state({9, 11, 0}) == charge_state::NEGATIVE);
        CHECK(groundstate.get_charge_state({24, 11, 0}) == charge_state::NEUTRAL);
        CHECK(groundstate.get_charge_state({10, 11, 1}) == charge_state::POSITIVE);
        CHECK(groundstate.get_charge_state({13, 12, 0}) == charge_state::NEGATIVE);
        CHECK(groundstate.get_charge_state({24, 12, 0}) == charge_state::NEGATIVE);

        CHECK(excitedstate.get_charge_state({3, 0, 0}) == charge_state::NEGATIVE);
        CHECK(excitedstate.get_charge_state({4, 0, 0}) == charge_state::POSITIVE);
        CHECK(excitedstate.get_charge_state({13, 0, 1}) == charge_state::NEGATIVE);
        CHECK(excitedstate.get_charge_state({5, 1, 1}) == charge_state::NEGATIVE);
        CHECK(excitedstate.get_charge_state({22, 3, 0}) == charge_state::NEGATIVE);
        CHECK(excitedstate.get_charge_state({11, 5, 1}) == charge_state::NEGATIVE);
        CHECK(excitedstate.get_charge_state({2, 6, 1}) == charge_state::NEGATIVE);
        CHECK(excitedstate.get_charge_state({4, 6, 1}) == charge_state::NEUTRAL);
        CHECK(excitedstate.get_charge_state({23, 7, 1}) == charge_state::NEGATIVE);
        CHECK(excitedstate.get_charge_state({16, 8, 0}) == charge_state::NEGATIVE);
        CHECK(excitedstate.get_charge_state({8, 8, 1}) == charge_state::NEUTRAL);
        CHECK(excitedstate.get_charge_state({15, 9, 0}) == charge_state::NEUTRAL);
        CHECK(excitedstate.get_charge_state({1, 10, 1}) == charge_state::NEGATIVE);
        CHECK(excitedstate.get_charge_state({12, 10, 1}) == charge_state::NEUTRAL);
        CHECK(excitedstate.get_charge_state({14, 10, 1}) == charge_state::NEUTRAL);
        CHECK(excitedstate.get_charge_state({9, 11, 0}) == charge_state::NEGATIVE);
        CHECK(excitedstate.get_charge_state({24, 11, 0}) == charge_state::NEUTRAL);
        CHECK(excitedstate.get_charge_state({10, 11, 1}) == charge_state::NEUTRAL);
        CHECK(excitedstate.get_charge_state({13, 12, 0}) == charge_state::NEGATIVE);
        CHECK(excitedstate.get_charge_state({24, 12, 0}) == charge_state::NEGATIVE);
    }

    SECTION("Test case 7")
    {
        layout lyt{};

        lyt.assign_sidb({11, 1, 1}, dot_tag::NORMAL);
        lyt.assign_sidb({15, 1, 1}, dot_tag::NORMAL);
        lyt.assign_sidb({5, 2, 1}, dot_tag::NORMAL);
        lyt.assign_sidb({17, 2, 1}, dot_tag::NORMAL);
        lyt.assign_sidb({20, 3, 0}, dot_tag::NORMAL);
        lyt.assign_sidb({13, 3, 1}, dot_tag::NORMAL);
        lyt.assign_sidb({9, 4, 1}, dot_tag::NORMAL);
        lyt.assign_sidb({2, 5, 1}, dot_tag::NORMAL);
        lyt.assign_sidb({17, 5, 1}, dot_tag::NORMAL);
        lyt.assign_sidb({2, 6, 1}, dot_tag::NORMAL);
        lyt.assign_sidb({9, 6, 1}, dot_tag::NORMAL);
        lyt.assign_sidb({10, 7, 0}, dot_tag::NORMAL);
        lyt.assign_sidb({8, 7, 1}, dot_tag::NORMAL);
        lyt.assign_sidb({17, 9, 0}, dot_tag::NORMAL);
        lyt.assign_sidb({11, 9, 1}, dot_tag::NORMAL);
        lyt.assign_sidb({12, 9, 1}, dot_tag::NORMAL);
        lyt.assign_sidb({5, 10, 0}, dot_tag::NORMAL);
        lyt.assign_sidb({5, 10, 1}, dot_tag::NORMAL);
        lyt.assign_sidb({7, 11, 1}, dot_tag::NORMAL);
        lyt.assign_sidb({13, 11, 1}, dot_tag::NORMAL);

        const simulation_parameters params{2, -0.32};

        const auto cc_res = clustercomplete(lyt, clustercomplete_params{.sim_params = params});

        CHECK(cc_res.charge_distributions.size() == 2);
    }
}

TEST_CASE("ClusterComplete reports progress", "[clustercomplete]")
{
    layout lyt{};
    lyt.assign_sidb({2, 0, 1}, dot_tag::NORMAL);
    lyt.assign_sidb({4, 0, 1}, dot_tag::NORMAL);
    lyt.assign_sidb({2, 1, 0}, dot_tag::NORMAL);
    lyt.assign_sidb({3, 1, 1}, dot_tag::NORMAL);

    progress_recorder rec{};

    clustercomplete_params params{.sim_params = simulation_parameters{2}, .on_progress = rec.callback()};

    params.available_threads = GENERATE(uint64_t{1}, uint64_t{2});
    CAPTURE(params.available_threads);

    const auto simulation_results = clustercomplete(lyt, params);

    CHECK(simulation_results.charge_distributions.size() == 1);

    // the number of compositions is unknown in advance
    CHECK(rec.is_consistent("compositions"));
    CHECK(rec.final_count("compositions") > 0);
    const auto reports = rec.reports_of("compositions");
    REQUIRE(!reports.empty());
    CHECK(reports.back().total == 0);
}

#else  // FICTION_ALGLIB_ENABLED

#include <catch2/catch_test_macros.hpp>

TEST_CASE("ClusterComplete", "[clustercomplete]")
{
    CHECK(true);  // workaround for empty test case
}

#endif  // FICTION_ALGLIB_ENABLED
