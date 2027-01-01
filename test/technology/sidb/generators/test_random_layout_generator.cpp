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
 * @brief Tests for `fiction/technology/sidb/generators/random_layout_generator.hpp`.
 * @author Jan Drewniok (Drewniok)
 * @author Marcel Walter (marcelwa)
 * @author Benjamin Hien (hibenj)
 */

#include <catch2/catch_message.hpp>
#include <catch2/catch_test_macros.hpp>

#include "utils/progress_recorder.hpp"

#include <fiction/technology/sidb/generators/random_layout_generator.hpp>
#include <fiction/technology/sidb/lattice.hpp>
#include <fiction/technology/sidb/layout.hpp>
#include <fiction/technology/sidb/model/defect.hpp>
#include <fiction/technology/sidb/model/simulation_parameters.hpp>
#include <fiction/technology/sidb/simulation/analysis/can_positive_charges_occur.hpp>

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <optional>
#include <utility>
#include <vector>

using namespace fiction;
using namespace fiction::sidb::generators;
using namespace fiction::sidb;
using namespace fiction::sidb::model;
using namespace fiction::sidb::simulation::analysis;

// every std::optional below is dereferenced only after a Catch2 REQUIRE on its has_value(), but the
// macro expands to a throwing assertion whose control flow bugprone-unchecked-optional-access does not
// model, so the check reports each of those dereferences
// NOLINTBEGIN(bugprone-unchecked-optional-access)

/** @brief Checks every generated site against the requested area. @param lyt Generated layout. @param params Generation
 * parameters. */
void check_generated_sites(const layout& lyt, const generate_random_layout_params& params)
{
    const auto& sites = lyt.sidbs();
    CHECK(sites.size() == params.number_of_sidbs);
    CHECK(std::ranges::adjacent_find(sites) == sites.end());
    for (const auto& site : sites)
    {
        CAPTURE(site.x, site.y, site.z);
        CHECK(site.z <= 1);
        CHECK(site.x >= params.coordinate_pair.first.x);
        CHECK(site.x <= params.coordinate_pair.second.x);
        CHECK(row_of(site) >= row_of(params.coordinate_pair.first));
        CHECK(row_of(site) <= row_of(params.coordinate_pair.second));
    }
}

TEST_CASE("Random SiDB layout generation", "[random-sidb-layout-generator]")
{
    SECTION("empty parameters")
    {
        const generate_random_layout_params params{};

        const auto lyt = generate_random_layout(params);
        REQUIRE(lyt.has_value());

        CHECK(lyt.value().num_dots() == 0);
    }

    SECTION("given two identical coordinates")
    {
        const generate_random_layout_params params{.coordinate_pair = {{5, 5, 1}, {5, 5, 1}}, .number_of_sidbs = 1};

        const auto result_lyt = generate_random_layout(params);
        REQUIRE(result_lyt.has_value());

        CHECK(result_lyt.value().num_dots() == 1);
        CHECK(result_lyt.value().sidbs() == std::vector<lattice_site>{{5, 5, 1}});
    }

    SECTION("given corner coordinates")
    {
        const generate_random_layout_params params{.coordinate_pair = {{1, 1, 0}, {5, 7, 1}}};

        const auto result_lyt = generate_random_layout(params);
        REQUIRE(result_lyt.has_value());

        CHECK(result_lyt.value().num_dots() == 0);
        CHECK(result_lyt.value().sidbs().empty());
    }

    SECTION("given corner coordinates and number of placed SiDBs")
    {
        const generate_random_layout_params params{.coordinate_pair = {{1, 1, 0}, {50, 7, 1}}, .number_of_sidbs = 10};

        const auto result_lyt = generate_random_layout(params);
        REQUIRE(result_lyt.has_value());

        CHECK(result_lyt.value().num_dots() == 10);
        check_generated_sites(result_lyt.value(), params);
    }

    SECTION("given corner coordinates and number of placed SiDBs, and allow positive charges")
    {
        const generate_random_layout_params params{.coordinate_pair = {{0, 0, 0}, {90, 90, 0}},
                                                   .number_of_sidbs = 100,
                                                   .positive_sidbs =
                                                       generate_random_layout_params::positive_charges::ALLOWED};

        const auto result_lyt = generate_random_layout(params);
        REQUIRE(result_lyt.has_value());

        CHECK(result_lyt.value().num_dots() == 100);
        check_generated_sites(result_lyt.value(), params);
    }

    SECTION("given corner coordinates and number of placed SiDBs, and forbid positive charges")
    {
        const generate_random_layout_params params{.coordinate_pair = {{0, 0, 0}, {90, 90, 0}},
                                                   .number_of_sidbs = 10,
                                                   .positive_sidbs =
                                                       generate_random_layout_params::positive_charges::FORBIDDEN};

        const auto result_lyt = generate_random_layout(params);
        REQUIRE(result_lyt.has_value());

        CHECK(result_lyt.value().num_dots() == 10);
        check_generated_sites(result_lyt.value(), params);
        CHECK_FALSE(can_positive_charges_occur(result_lyt.value(), params.sim_params));
    }

    SECTION("given previous layouts")
    {
        const generate_random_layout_params params{.coordinate_pair = {{0, 0, 1}, {20, 20, 1}},
                                                   .number_of_sidbs = 10,
                                                   .positive_sidbs =
                                                       generate_random_layout_params::positive_charges::FORBIDDEN,
                                                   .sim_params                         = simulation_parameters{},
                                                   .maximal_attempts                   = static_cast<uint64_t>(10E6),
                                                   .number_of_unique_generated_layouts = 3};

        const auto result_lyts = generate_multiple_random_layouts(params);
        REQUIRE(result_lyts.has_value());
        CHECK(result_lyts.value().size() == 3);

        for (const auto& lyt : result_lyts.value())
        {
            CHECK(lyt.num_dots() == 10);
            CHECK_FALSE(can_positive_charges_occur(lyt, params.sim_params));
            check_generated_sites(lyt, params);
        }
    }

    SECTION("preserves cells of a skeleton")
    {
        const auto corners = std::pair{lattice_site{0, 0}, lattice_site{1, 0}};

        auto&      generator         = fiction::sidb::generators::detail::random_generator();
        const auto generator_state   = generator;
        const auto first_random_site = random_site_in_area(corners.first, corners.second, generator);
        generator                    = generator_state;

        auto skeleton = layout{};
        skeleton.assign_sidb(first_random_site, dot_tag::INPUT);

        const generate_random_layout_params params{.coordinate_pair  = corners,
                                                   .number_of_sidbs  = 1,
                                                   .maximal_attempts = 10'000};

        const auto result_lyt = generate_random_layout(params, skeleton);
        REQUIRE(result_lyt.has_value());
        CHECK(result_lyt->num_dots() == 2);
        CHECK(result_lyt->num_pis() == 1);
        CHECK(result_lyt->get_dot_tag(first_random_site) == dot_tag::INPUT);
    }

    SECTION("bounds attempts when positive charges must occur")
    {
        const generate_random_layout_params params{.coordinate_pair = {{0, 0}, {0, 0}},
                                                   .number_of_sidbs = 1,
                                                   .positive_sidbs =
                                                       generate_random_layout_params::positive_charges::MAY_OCCUR,
                                                   .maximal_attempts = 2};

        CHECK(!generate_random_layout(params).has_value());
    }
}

TEST_CASE("Impossible SiDB counts skip placement attempts", "[random-sidb-layout-generator]")
{
    progress_recorder             rec{};
    generate_random_layout_params params{.coordinate_pair                       = {{0, 0, 0}, {-1, -1, 1}},
                                         .maximal_attempts                      = 5,
                                         .maximal_attempts_for_multiple_layouts = 3,
                                         .on_progress                           = rec.callback()};

    SECTION("five dots exceed the four sites between reversed corners")
    {
        params.number_of_sidbs = 5;
    }
    SECTION("three attempts cannot place four dots")
    {
        params.number_of_sidbs  = 4;
        params.maximal_attempts = 3;
    }

    CHECK_FALSE(generate_random_layout(params).has_value());
    CHECK_FALSE(generate_multiple_random_layouts(params).has_value());
    CHECK(rec.reports_of("placed SiDBs").empty());
    CHECK(rec.reports_of("layouts").empty());
}

TEST_CASE("A lattice rectangle larger than 64 bits can hold one SiDB", "[random-sidb-layout-generator]")
{
    const auto                          low  = std::numeric_limits<int32_t>::min();
    const auto                          high = std::numeric_limits<int32_t>::max();
    const generate_random_layout_params params{.coordinate_pair  = {{high, high, 1}, {low, low, 0}},
                                               .number_of_sidbs  = 1,
                                               .maximal_attempts = 1};
    REQUIRE(generate_random_layout(params).has_value());
}

TEST_CASE("Random SiDB layout generation with defects", "[random-sidb-layout-generator]")
{
    SECTION("region including only one cell and there is a defect")
    {
        const generate_random_layout_params params{.coordinate_pair = {{2, 1, 1}, {2, 1, 1}},
                                                   .number_of_sidbs = 1,
                                                   .positive_sidbs =
                                                       generate_random_layout_params::positive_charges::FORBIDDEN,
                                                   .sim_params       = simulation_parameters{},
                                                   .maximal_attempts = 5u};

        auto defect_layout = layout{};
        defect_layout.assign_defect({2, 1, 1}, defect{defect_type::DB, -1, 5.6, 5});

        const auto result_lyt = generate_random_layout(params, std::optional{defect_layout});
        CHECK(!result_lyt.has_value());
    }

    SECTION("region including only one cell and there is no defect")
    {
        const generate_random_layout_params params{.coordinate_pair = {{2, 1, 1}, {2, 1, 1}},
                                                   .number_of_sidbs = 1,
                                                   .positive_sidbs =
                                                       generate_random_layout_params::positive_charges::FORBIDDEN,
                                                   .sim_params       = simulation_parameters{},
                                                   .maximal_attempts = 5u};

        auto defect_layout = layout{};
        defect_layout.assign_defect({3, 1, 1}, defect{defect_type::DB, -1, 5.6, 5});
        defect_layout.assign_defect({4, 1, 1}, defect{defect_type::SINGLE_DIHYDRIDE, 1, 7.6, 7});

        const auto result_lyt = generate_random_layout(params, std::optional{defect_layout});
        REQUIRE(result_lyt.has_value());

        CHECK(result_lyt.value().num_dots() == 1);
        CHECK(result_lyt.value().num_defects() == 2);

        CHECK(result_lyt.value().get_dot_tag({2, 1, 1}) == dot_tag::LOGIC);
        CHECK(result_lyt.value().get_defect({3, 1, 1}) == defect{defect_type::DB, -1, 5.6, 5});
        CHECK(result_lyt.value().get_defect({4, 1, 1}) == defect{defect_type::SINGLE_DIHYDRIDE, 1, 7.6, 7});
        /** @brief Only the unoccupied canvas site is added to the defective skeleton. */
        auto expected = defect_layout;
        expected.assign_sidb({2, 1, 1}, dot_tag::LOGIC);
        CHECK(result_lyt.value() == expected);
    }

    SECTION("Check uniqueness of many layouts sharing a defective skeleton")
    {
        const generate_random_layout_params params{.coordinate_pair = {{0, 0, 0}, {10, 2, 0}},
                                                   .number_of_sidbs = 5,
                                                   .positive_sidbs =
                                                       generate_random_layout_params::positive_charges::ALLOWED,
                                                   .sim_params                         = simulation_parameters{},
                                                   .maximal_attempts                   = 10'000,
                                                   .number_of_unique_generated_layouts = 20};

        auto defect_layout = layout{};
        defect_layout.assign_defect({2, 2, 0}, defect{defect_type::DB, -1, 5.6, 5});
        // Neutral defects retain their default affected-site spacing.
        defect_layout.assign_defect({4, 1, 0}, defect{defect_type::SINGLE_DIHYDRIDE, 0, 7.6, 7});

        const auto result_lyts = generate_multiple_random_layouts(params, std::optional{defect_layout});
        REQUIRE(result_lyts.has_value());
        /** @brief Borrow the generated layouts after checking successful generation. */
        const auto& lyts = result_lyts.value();

        REQUIRE(lyts.size() == 20);

        for (std::size_t i = 0; i < lyts.size(); ++i)
        {
            CAPTURE(i);
            CHECK(lyts.at(i).num_dots() == 5);
            CHECK(lyts.at(i).num_defects() == 2);
            CHECK(lyts.at(i).defects() == defect_layout.defects());
            CHECK(lyts.at(i).get_dot_tag({2, 2, 0}) == dot_tag::EMPTY);
            CHECK(lyts.at(i).get_dot_tag({3, 1, 0}) == dot_tag::EMPTY);
            CHECK(lyts.at(i).get_dot_tag({4, 1, 0}) == dot_tag::EMPTY);
            CHECK(lyts.at(i).get_dot_tag({5, 1, 0}) == dot_tag::EMPTY);

            for (std::size_t j = i + 1; j < lyts.size(); ++j)
            {
                CAPTURE(j);
                CHECK_FALSE(lyts.at(i) == lyts.at(j));
            }
        }
    }

    SECTION("given corner coordinates and number of placed SiDBs, and allow positive charges")
    {
        const generate_random_layout_params params{.coordinate_pair = {{0, 0, 0}, {10, 2, 0}},
                                                   .number_of_sidbs = 10,
                                                   .positive_sidbs =
                                                       generate_random_layout_params::positive_charges::ALLOWED,
                                                   .sim_params = simulation_parameters{}};

        auto defect_layout = layout{};
        defect_layout.assign_defect({2, 2, 0}, defect{defect_type::DB, -1, 5.6, 5});
        defect_layout.assign_defect({4, 1, 0}, defect{defect_type::SINGLE_DIHYDRIDE, 1, 7.6, 7});
        defect_layout.assign_defect({5, 1, 0}, defect{defect_type::SINGLE_DIHYDRIDE, 1, 7.6, 9});
        defect_layout.assign_defect({7, 1, 0}, defect{defect_type::SINGLE_DIHYDRIDE, 1, 2.6, 7});
        defect_layout.assign_defect({2, 1, 0}, defect{defect_type::SINGLE_DIHYDRIDE, 1, 7.6, 4});

        const auto result_lyt = generate_random_layout(params, std::optional{defect_layout});
        REQUIRE(result_lyt.has_value());

        CHECK(result_lyt.value().num_dots() == 10);
        CHECK(result_lyt.value().num_defects() == 5);

        CHECK(result_lyt.value().defects() == defect_layout.defects());
        for (const auto& [site, surface_defect] : defect_layout.defects())
        {
            CAPTURE(site.x, site.y, site.z);
            CHECK(result_lyt.value().get_dot_tag(site) == dot_tag::EMPTY);
        }
    }
}

// NOLINTEND(bugprone-unchecked-optional-access)

TEST_CASE("Random SiDB layout generation reports progress", "[random-sidb-layout-generator]")
{
    progress_recorder rec{};

    generate_random_layout_params params{.coordinate_pair = {{1, 1, 0}, {5, 7, 1}},
                                         .number_of_sidbs = 5,
                                         .on_progress     = rec.callback()};

    SECTION("single layout")
    {
        const auto result_lyt = generate_random_layout(params);

        REQUIRE(result_lyt.has_value());
        // NOLINTNEXTLINE(bugprone-unchecked-optional-access): REQUIRE guards the access
        CHECK(result_lyt->num_dots() == 5);

        CHECK(rec.is_consistent("placed SiDBs"));
        CHECK(rec.final_count("placed SiDBs") == 5);
    }

    SECTION("multiple layouts")
    {
        params.number_of_unique_generated_layouts = 3;

        const auto result_lyts = generate_multiple_random_layouts(params);

        REQUIRE(result_lyts.has_value());
        // NOLINTNEXTLINE(bugprone-unchecked-optional-access): REQUIRE guards the access
        CHECK(result_lyts->size() == 3);

        CHECK(rec.is_consistent("layouts"));
        CHECK(rec.final_count("layouts") == 3);
        // each layout reports its own placement
        CHECK(rec.is_consistent("placed SiDBs"));
    }
}
