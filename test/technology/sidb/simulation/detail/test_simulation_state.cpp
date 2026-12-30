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
 * @brief Tests for `fiction/technology/sidb/simulation/detail/simulation_state.hpp`.
 * @author Marcel Walter (marcelwa)
 */

#include <catch2/catch_message.hpp>
#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>
#include <catch2/matchers/catch_matchers_range_equals.hpp>

#include <fiction/technology/sidb/charge_distribution.hpp>
#include <fiction/technology/sidb/layout.hpp>
#include <fiction/technology/sidb/model/charge_state.hpp>
#include <fiction/technology/sidb/model/simulation_parameters.hpp>
#include <fiction/technology/sidb/simulation/detail/simulation_state.hpp>
#include <fiction/technology/sidb/simulation/potential_landscape.hpp>

#include <cstddef>
#include <cstdint>
#include <limits>
#include <vector>

using namespace fiction;
using namespace fiction::sidb;
using namespace fiction::sidb::model;
using namespace fiction::sidb::simulation;
using namespace Catch::Matchers;

namespace
{

/**
 * @brief Creates one isolated SiDB and one BDL pair.
 * @return The three-SiDB layout.
 */
layout three_sidbs()
{
    layout lyt{};
    lyt.assign_sidb({0, 0, 0}, dot_tag::NORMAL);
    lyt.assign_sidb({5, 0, 0}, dot_tag::NORMAL);
    lyt.assign_sidb({7, 0, 0}, dot_tag::NORMAL);
    return lyt;
}

/**
 * @brief Compares each cached potential with a full recomputation.
 * @param state Simulation state after a charge change.
 */
void check_potentials(const detail::simulation_state& state)
{
    const auto potentials = state.landscape().local_internal_potentials(state.current());
    for (std::size_t i = 0; i < potentials.size(); ++i)
    {
        CHECK_THAT(state.local_internal_potential(i), WithinAbs(potentials[i], 1E-12));
    }
}

}  // namespace

TEST_CASE("Gray-code updates address every independent SiDB", "[simulation-state]")
{
    /** @brief Number of independent SiDBs that fit in a charge index. */
    constexpr auto width = std::numeric_limits<uint64_t>::digits;
    layout         lyt{};
    for (int i = 0; i <= width; ++i)
    {
        lyt.assign_sidb({i, 0});
    }
    const potential_landscape land{lyt, simulation_parameters{2}};
    detail::simulation_state  state{land, charge_state::NEUTRAL};
    /** @brief Fixed SiDB between the low and high independent indices. */
    constexpr std::size_t dependent = width / 2;
    state.assign_dependent_dot(dependent);

    for (std::size_t bit = 0; bit < width; ++bit)
    {
        CAPTURE(bit);
        const auto code = uint64_t{1} << bit;
        state.assign_charge_index_by_gray_code(code, 0);
        CHECK(state.get_charge_state_by_index(bit < dependent ? bit : bit + 1) == charge_state::NEGATIVE);
        CHECK(state.num_negative_sidbs() == 1);
        state.assign_charge_index_by_gray_code(0, code);
        CHECK(state.num_negative_sidbs() == 0);
    }
}

TEST_CASE("Incremental potentials follow both directions of a dependent SiDB flip", "[simulation-state]")
{
    layout lyt{};
    for (int x = 0; x < 10; ++x)
    {
        lyt.assign_sidb({x, 0});
    }
    const potential_landscape land{lyt, simulation_parameters{2}};
    detail::simulation_state  state{land, charge_state::NEUTRAL};
    state.assign_dependent_dot(1);

    /** @brief The last independent bit skips the dependent SiDB at index 1. */
    constexpr auto last = 1u << 8u;
    uint64_t       previous{0};
    for (const uint64_t code : {0u, 1u, last | 1u, last, 0u})
    {
        CAPTURE(code);
        state.assign_charge_index_by_gray_code(code, previous, detail::dependent_dot_mode::VARIABLE,
                                               detail::energy_calculation::KEEP_OLD_ENERGY_VALUE,
                                               detail::charge_distribution_history::CONSIDER);
        previous = code;

        const auto expected = (code & 1u) != 0 ? charge_state::NEUTRAL : charge_state::NEGATIVE;
        CHECK(state.get_charge_state_by_index(1) == expected);
        check_potentials(state);
    }
}

TEST_CASE("Three-state potentials agree with full recomputation across carries and reset", "[simulation-state]")
{
    layout lyt{};
    for (int x = 0; x < 4; ++x)
    {
        lyt.assign_sidb({x, 0});
    }
    const potential_landscape land{lyt, simulation_parameters{2}};
    detail::simulation_state  state{land, charge_state::NEGATIVE, detail::simulation_state::energy_model::FULL,
                                    detail::simulation_state::index_decoding::TRACKED};
    REQUIRE(state.is_three_state_simulation_required());
    REQUIRE(state.three_state_sidbs().size() >= 2);

    for (uint64_t step = 1; step <= state.max_charge_index_sub_layout(); ++step)
    {
        CAPTURE(step);
        state.increase_charge_index_of_sub_layout_by_one(detail::dependent_dot_mode::VARIABLE,
                                                         detail::energy_calculation::KEEP_OLD_ENERGY_VALUE,
                                                         detail::charge_distribution_history::CONSIDER);
        check_potentials(state);
    }
    state.reset_charge_index_sub_layout();
    CHECK(state.charge_index_of_sub_layout() == 0);
    CHECK(state.num_negative_sidbs() == state.num_sidbs());
    check_potentials(state);
}

TEST_CASE("Simulation state over a landscape", "[simulation-state]")
{
    const auto                lyt = three_sidbs();
    const potential_landscape land{lyt, simulation_parameters{2, -0.32}};

    SECTION("initial state matches the landscape's evaluation")
    {
        const detail::simulation_state state{land, charge_state::NEGATIVE};

        CHECK(state.num_sidbs() == 3);
        CHECK(state.base() == 2);
        CHECK(state.index_base() == 2);
        CHECK(state.charge_index() == 0);
        CHECK(state.max_charge_index() == 7);
        CHECK(state.num_negative_sidbs() == 3);

        const auto cd = land.evaluate(charge_distribution{lyt, charge_state::NEGATIVE});
        CHECK_THAT(state.energy(), WithinAbs(cd.energy(), 1E-12));
        CHECK(state.is_physically_valid() == land.is_physically_valid(cd));
        CHECK(state.snapshot() == cd);

        const auto pot = land.local_internal_potentials(cd);
        for (std::size_t i = 0; i < 3; ++i)
        {
            CHECK_THAT(state.local_internal_potential(i), WithinAbs(pot[i], 1E-12));
        }
    }
    SECTION("every charge index has the expected distribution, physical validity, and energy")
    {
        detail::simulation_state state{land, charge_state::NEGATIVE};

        std::size_t valid = 0;

        for (uint64_t index = 0; index < 8; ++index)
        {
            CAPTURE(index);
            const auto cd = state.snapshot();
            CHECK(state.charge_index() == index);
            CHECK(cd.charge_index(2) == index);
            CHECK(state.is_physically_valid() == land.is_physically_valid(cd));
            CHECK_THAT(state.energy(), WithinAbs(land.energy(cd), 1E-12));
            if (state.is_physically_valid())
            {
                ++valid;
            }

            state.increase_charge_index_by_one();
        }

        CHECK(valid == 1);
    }
    SECTION("the dependent SiDB follows the others")
    {
        detail::simulation_state state{land, charge_state::NEUTRAL};
        state.assign_dependent_dot(0);
        CHECK(state.max_charge_index() == 3);

        state.update_after_charge_change(detail::dependent_dot_mode::VARIABLE);
        // the isolated SiDB 0 is negative whatever the others do
        CHECK(state.get_charge_state_by_index(0) == charge_state::NEGATIVE);

        std::vector<charge_distribution> found{};
        uint64_t                         previous = 0;

        for (uint64_t gray = 0; gray <= state.max_charge_index(); ++gray)
        {
            const auto code = gray ^ (gray >> uint64_t{1});
            state.assign_charge_index_by_gray_code(code, previous, detail::dependent_dot_mode::VARIABLE,
                                                   detail::energy_calculation::KEEP_OLD_ENERGY_VALUE,
                                                   detail::charge_distribution_history::CONSIDER);
            previous = code;

            const auto cd = state.snapshot();
            CHECK(state.is_physically_valid() == land.is_physically_valid(cd));

            // the incremental potentials agree with a full recomputation
            const auto pot = land.local_internal_potentials(cd);
            for (std::size_t i = 0; i < 3; ++i)
            {
                CHECK_THAT(state.local_internal_potential(i), WithinAbs(pot[i], 1E-9));
            }

            if (state.is_physically_valid())
            {
                found.push_back(cd);
            }
        }

        REQUIRE(found.size() == 1);
        CHECK(found.front().get_charge_state({5, 0, 0}) == charge_state::NEUTRAL);
    }
    SECTION("negative SiDB detection and adjacent search")
    {
        detail::simulation_state state{land, charge_state::NEGATIVE,
                                       detail::simulation_state::energy_model::INTERNAL_ONLY};

        const auto negative = state.negative_sidb_detection();
        CHECK(negative == std::vector<std::size_t>{0});

        state.assign_all_charge_states(charge_state::NEUTRAL);
        state.update_after_charge_change();

        auto negatives = negative;
        state.assign_charge_state_by_index(0, charge_state::NEGATIVE);
        state.update_after_charge_change();

        state.adjacent_search(0.7, negatives);
        CHECK(negatives.size() == 2);
        CHECK(state.num_negative_sidbs() == 2);
        check_potentials(state);
        std::vector<std::size_t> expected_negatives{};
        for (std::size_t i = 0; i < state.num_sidbs(); ++i)
        {
            if (state.get_charge_state_by_index(i) == charge_state::NEGATIVE)
            {
                expected_negatives.push_back(i);
            }
        }
        CHECK(negatives == expected_negatives);

        // the incremental energy equals the internal-only energy of the new charges
        double collect = 0.0;
        for (std::size_t i = 0; i < 3; ++i)
        {
            collect += state.local_internal_potential(i) *
                       static_cast<double>(charge_state_to_sign(state.get_charge_state_by_index(i)));
        }
        CHECK_THAT(state.energy(), WithinAbs(0.5 * collect, 1E-9));
    }
    SECTION("three-state detection")
    {
        layout close{};
        close.assign_sidb({0, 0, 0}, dot_tag::NORMAL);
        close.assign_sidb({1, 0, 0}, dot_tag::NORMAL);
        close.assign_sidb({2, 0, 0}, dot_tag::NORMAL);

        const potential_landscape dense{close, simulation_parameters{2, -0.32}};
        detail::simulation_state  state{dense, charge_state::NEGATIVE};

        CHECK(state.is_three_state_simulation_required());
        CHECK(state.base() == 3);
        CHECK(state.index_base() == 2);
        CHECK(!state.three_state_sidbs().empty());
        CHECK(state.three_state_sidbs().size() + state.two_state_sidbs().size() == 3);
        auto classified = state.three_state_sidbs();
        classified.insert(classified.end(), state.two_state_sidbs().cbegin(), state.two_state_sidbs().cend());
        CHECK_THAT(classified, UnorderedRangeEquals(std::vector<std::size_t>{0, 1, 2}));
        CHECK(state.max_charge_index() == (uint64_t{1} << state.two_state_sidbs().size()) - 1);
    }
    SECTION("large charge indices saturate")
    {
        layout large{};
        for (int32_t x = 0; x < 64; ++x)
        {
            large.assign_sidb({x, 0, 0}, dot_tag::NORMAL);
        }

        const potential_landscape      large_landscape{large, simulation_parameters{2, -0.32}};
        const detail::simulation_state state{large_landscape, charge_state::NEGATIVE};

        CHECK(state.max_charge_index() == std::numeric_limits<uint64_t>::max());
    }
}
