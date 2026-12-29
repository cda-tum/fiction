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
 * @brief Tests for `fiction/layouts/layout_utils.hpp`.
 * @author Marcel Walter (marcelwa)
 * @author Jan Drewniok (Drewniok)
 * @author Willem Lambooy (wlambooy)
 */

#include <catch2/catch_message.hpp>
#include <catch2/catch_template_test_macros.hpp>
#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>

#include "utils/blueprints/layout_blueprints.hpp"

#include <fiction/layouts/arrangement.hpp>
#include <fiction/layouts/cartesian_layout.hpp>
#include <fiction/layouts/clocking_scheme.hpp>
#include <fiction/layouts/gate_layout.hpp>
#include <fiction/layouts/hexagonal_layout.hpp>
#include <fiction/layouts/layout_base.hpp>
#include <fiction/layouts/layout_utils.hpp>
#include <fiction/technology/qca/layout.hpp>

#include <array>
#include <cstddef>
#include <cstdint>
#include <future>
#include <latch>
#include <limits>
#include <optional>
#include <stdexcept>
#include <tuple>

using namespace fiction;
using namespace fiction::fcn;
using namespace fiction::layouts;

/** @brief Tests coordinate-neighbor API availability. @tparam Lyt Layout type. */
template <typename Lyt>
concept adjacent_coordinate_layout =
    requires(const Lyt& lyt) { num_adjacent_coordinates(lyt, layout_base::coordinate{}); };

/** @brief Tests cell-position conversion availability. @tparam Lyt Gate-level layout type. */
template <typename Lyt>
concept relative_position_layout = requires(const Lyt& lyt) {
    relative_to_absolute_cell_position<3, 3>(lyt, layout_base::coordinate{}, layout_base::coordinate{});
};

static_assert(adjacent_coordinate_layout<cartesian_layout>);
static_assert(!adjacent_coordinate_layout<int>);
static_assert(relative_position_layout<cartesian_gate_layout>);
static_assert(relative_position_layout<shifted_cartesian_gate_layout>);
static_assert(relative_position_layout<hexagonal_gate_layout>);
static_assert(!relative_position_layout<cartesian_layout>);

TEMPLATE_TEST_CASE("Adjacent coordinate counts match each layout's neighbors", "[layout-utils]", cartesian_gate_layout,
                   shifted_cartesian_gate_layout, hexagonal_gate_layout)
{
    const auto a =
        GENERATE(arrangement::ODD_ROW, arrangement::EVEN_ROW, arrangement::ODD_COLUMN, arrangement::EVEN_COLUMN);
    const auto lyt = make_gate_level_layout<TestType>(a, {3, 3}, clocking::twoddwave());
    const auto c   = GENERATE(layout_base::coordinate{-1, 0}, layout_base::coordinate{0, 0},
                              layout_base::coordinate{1, 0}, layout_base::coordinate{1, 1});
    CHECK(num_adjacent_coordinates(lyt, c) == lyt.adjacent_coordinates(c).size());
}

TEST_CASE("Adjacent coordinate counts retain a custom neighborhood", "[layout-utils]")
{
    /** @brief Layout with a range that counts both connections to the same neighbor. */
    struct custom_layout : cartesian_layout
    {
        /** @brief Returns the two connections for this coordinate. */
        [[nodiscard]] static std::array<coordinate, 2> adjacent_coordinates(const coordinate& c) noexcept
        {
            return {c, c};
        }
    };

    const custom_layout lyt{cartesian_layout{{3, 3}}};
    CHECK(num_adjacent_coordinates(lyt, {1, 1}) == 2);
}

TEST_CASE("Gate-level layouts are created with the required arrangement", "[layout-utils]")
{
    SECTION("Cartesian layouts ignore the arrangement")
    {
        const auto a =
            GENERATE(arrangement::ODD_ROW, arrangement::EVEN_ROW, arrangement::ODD_COLUMN, arrangement::EVEN_COLUMN);

        CAPTURE(static_cast<int>(a));
        CHECK_NOTHROW(make_gate_level_layout<cartesian_gate_layout>(std::nullopt, {3, 3}, clocking::twoddwave()));
        CHECK_NOTHROW(make_gate_level_layout<cartesian_gate_layout>(a, {3, 3}, clocking::twoddwave()));
    }
    SECTION("shifted Cartesian and hexagonal layouts take the arrangement")
    {
        const auto a =
            GENERATE(arrangement::ODD_ROW, arrangement::EVEN_ROW, arrangement::ODD_COLUMN, arrangement::EVEN_COLUMN);

        CAPTURE(static_cast<int>(a));
        CHECK(
            make_gate_level_layout<shifted_cartesian_gate_layout>(a, {3, 3}, clocking::twoddwave()).get_arrangement() ==
            a);
        CHECK(make_gate_level_layout<hexagonal_gate_layout>(a, {3, 3}, clocking::row()).get_arrangement() == a);
    }
    SECTION("shifted Cartesian and hexagonal layouts reject a missing arrangement")
    {
        CHECK_THROWS_AS(
            make_gate_level_layout<shifted_cartesian_gate_layout>(std::nullopt, {3, 3}, clocking::twoddwave()),
            std::invalid_argument);
        CHECK_THROWS_AS(make_gate_level_layout<hexagonal_gate_layout>(std::nullopt, {3, 3}, clocking::row()),
                        std::invalid_argument);
    }
}

TEMPLATE_TEST_CASE("Port directions to coordinates", "[layout-utils]", (cartesian_layout), (hexagonal_layout))
{
    const auto a =
        GENERATE(arrangement::ODD_ROW, arrangement::EVEN_ROW, arrangement::ODD_COLUMN, arrangement::EVEN_COLUMN);

    CAPTURE(static_cast<int>(a));
    const auto lyt = blueprints::make_layout<TestType>(a, {5, 5});

    for (int32_t y = 0; y < 5; ++y)
    {
        for (int32_t x = 0; x < 5; ++x)
        {
            const layout_base::coordinate c{x, y};
            CAPTURE(c);
            CHECK(port_direction_to_coordinate(lyt, c, port_direction{port_direction::cardinal::NORTH}) ==
                  lyt.north(c));
            CHECK(port_direction_to_coordinate(lyt, c, port_direction{port_direction::cardinal::NORTH_EAST}) ==
                  lyt.north_east(c));
            CHECK(port_direction_to_coordinate(lyt, c, port_direction{port_direction::cardinal::EAST}) == lyt.east(c));
            CHECK(port_direction_to_coordinate(lyt, c, port_direction{port_direction::cardinal::SOUTH_EAST}) ==
                  lyt.south_east(c));
            CHECK(port_direction_to_coordinate(lyt, c, port_direction{port_direction::cardinal::SOUTH}) ==
                  lyt.south(c));
            CHECK(port_direction_to_coordinate(lyt, c, port_direction{port_direction::cardinal::SOUTH_WEST}) ==
                  lyt.south_west(c));
            CHECK(port_direction_to_coordinate(lyt, c, port_direction{port_direction::cardinal::WEST}) == lyt.west(c));
            CHECK(port_direction_to_coordinate(lyt, c, port_direction{port_direction::cardinal::NORTH_WEST}) ==
                  lyt.north_west(c));
        }
    }
}

TEST_CASE("Random coordinates stay inside inclusive corner bounds", "[layout-utils]")
{
    /** Coordinate type sampled by the public helper. */
    using coord = layout_base::coordinate;
    /** Input corners and independently specified minimum and maximum axes. */
    const auto [first, second, minimum, maximum] = GENERATE(
        std::tuple{coord{0, 0, 0}, coord{0, 0, 0}, coord{0, 0, 0}, coord{0, 0, 0}},
        std::tuple{coord{1, 0, 0}, coord{1, 0, 0}, coord{1, 0, 0}, coord{1, 0, 0}},
        std::tuple{coord{1, 1, 1}, coord{5, 2, 3}, coord{1, 1, 1}, coord{5, 2, 3}},
        std::tuple{coord{-10, -5, 0}, coord{-10, -5, 0}, coord{-10, -5, 0}, coord{-10, -5, 0}},
        std::tuple{coord{-10, -1, 3}, coord{-10, -1, 6}, coord{-10, -1, 3}, coord{-10, -1, 6}},
        std::tuple{coord{5, 1, 0}, coord{1, 2, 0}, coord{1, 1, 0}, coord{5, 2, 0}},
        std::tuple{coord{5, -1, 3}, coord{1, 2, -4}, coord{1, -1, -4}, coord{5, 2, 3}},
        std::tuple{coord{std::numeric_limits<int32_t>::min(), 0, 0}, coord{std::numeric_limits<int32_t>::max(), 0, 0},
                   coord{std::numeric_limits<int32_t>::min(), 0, 0}, coord{std::numeric_limits<int32_t>::max(), 0, 0}});
    /** Both argument orders describe the same region. */
    const auto reverse = GENERATE(false, true);

    CAPTURE(first, second, minimum, maximum, reverse);
    for (uint32_t sample = 0; sample < 32; ++sample)
    {
        CAPTURE(sample);
        /** Sample from the specified coordinate region. */
        const auto c = reverse ? random_coordinate<coord>(second, first) : random_coordinate<coord>(first, second);
        CHECK(c.x >= minimum.x);
        CHECK(c.x <= maximum.x);
        CHECK(c.y >= minimum.y);
        CHECK(c.y <= maximum.y);
        CHECK(c.z >= minimum.z);
        CHECK(c.z <= maximum.z);
    }
}

TEST_CASE("Concurrent random-coordinate calls stay inside their bounds", "[layout-utils]")
{
    /** @brief Keeps startup synchronization alive until every worker has finished. */
    std::latch start{4};
    /** @brief Concurrent samplers report whether every coordinate stayed in bounds. */
    std::array<std::future<bool>, 4> samplers{};
    /** @brief Workers whose futures own a launched sampler. */
    std::size_t launched{};
    try
    {
        for (auto& sampler : samplers)
        {
            sampler = std::async(std::launch::async,
                                 [&start]
                                 {
                                     start.arrive_and_wait();
                                     for (uint32_t sample = 0; sample < 1000; ++sample)
                                     {
                                         /** @brief Coordinate sampled concurrently with the other workers. */
                                         const auto c = random_coordinate(layout_base::coordinate{-3, 4, 1},
                                                                          layout_base::coordinate{2, -5, 0});
                                         if (c.x < -3 || c.x > 2 || c.y < -5 || c.y > 4 || c.z < 0 || c.z > 1)
                                         {
                                             return false;
                                         }
                                     }
                                     return true;
                                 });
            ++launched;
        }
    }
    catch (...)
    {
        start.count_down(static_cast<std::ptrdiff_t>(samplers.size() - launched));
        throw;
    }
    for (auto& sampler : samplers)
    {
        CHECK(sampler.get());
    }
}

TEST_CASE("Normalize QCA layout coordinates", "[layout-utils]")
{
    qca::layout lyt{{7, 6, 2}, clocking::use(), "crossing", 2, 2};

    lyt.assign_cell_type({3, 2}, qca::cell_type::INPUT);
    lyt.assign_cell_name({3, 2}, "a");
    lyt.assign_cell_type({4, 3}, qca::cell_type::NORMAL);
    lyt.assign_cell_type({4, 3, 1}, qca::cell_type::NORMAL);
    lyt.assign_cell_mode({4, 3, 1}, qca::cell_mode::VERTICAL);

    const auto normalized = normalize_layout_coordinates(lyt);

    /** @brief Complete normalized layout with independently specified metadata and occupied cells. */
    qca::layout expected{{4, 4, 2}, clocking::use(), "crossing", 2, 2};
    expected.assign_cell_type({0, 0}, qca::cell_type::INPUT);
    expected.assign_cell_name({0, 0}, "a");
    expected.assign_cell_type({1, 1}, qca::cell_type::NORMAL);
    expected.assign_cell_type({1, 1, 1}, qca::cell_type::NORMAL);
    expected.assign_cell_mode({1, 1, 1}, qca::cell_mode::VERTICAL);
    CHECK(normalized == expected);
    CHECK(normalized.num_cells() == 3);

    CHECK(lyt.get_cell_type({3, 2}) == qca::cell_type::INPUT);
}

TEST_CASE("Normalize occupied cells outside the layout extent", "[layout-utils]")
{
    /** Frame may be empty or smaller than its occupied coordinates. */
    const auto size = GENERATE(0, 3);
    /** Minimum occupied column. */
    const auto x = GENERATE(0, 5);
    /** Minimum occupied row. */
    const auto y = GENERATE(0, 7);
    CAPTURE(size, x, y);
    /** Sparse layout with occupied cells beyond its declared frame. */
    qca::layout lyt{{size, size, size == 0 ? 0 : 1}};
    lyt.assign_cell_type({x, y}, qca::cell_type::INPUT);
    lyt.assign_cell_type({x + 3, y + 2}, qca::cell_type::NORMAL);
    /** Normalized frame encloses every translated cell. */
    const auto normalized = normalize_layout_coordinates(lyt);
    CHECK(normalized.get_cell_type({0, 0}) == qca::cell_type::INPUT);
    CHECK(normalized.get_cell_type({3, 2}) == qca::cell_type::NORMAL);
    CHECK(normalized.width() == 4);
    CHECK(normalized.height() == 3);
    CHECK(normalized.layers() == 1);
}

TEST_CASE("Normalize checks the layer limit even when no cells move", "[layout-utils]")
{
    /** A cell above the two supported layers. */
    qca::layout lyt{};
    lyt.assign_cell_type({0, 0, 2}, qca::cell_type::NORMAL);
    CHECK_THROWS_AS(normalize_layout_coordinates(lyt), std::out_of_range);
}

TEST_CASE("Normalize negative cells preserves trailing padding", "[layout-utils]")
{
    /** Layout with negative occupied coordinates and trailing padding. */
    qca::layout lyt{{4, 5, 1}};
    lyt.assign_cell_type({-2, -3}, qca::cell_type::INPUT);
    /** Translated layout retains the original upper frame edges. */
    const auto normalized = normalize_layout_coordinates(lyt);
    CHECK(normalized.get_cell_type({0, 0}) == qca::cell_type::INPUT);
    CHECK(normalized.width() == 6);
    CHECK(normalized.height() == 8);
}

TEST_CASE("Normalize rejects an extent beyond the coordinate domain", "[layout-utils]")
{
    /** Occupied span wider than a nonnegative signed coordinate axis. */
    qca::layout lyt{};
    lyt.assign_cell_type({std::numeric_limits<int32_t>::min(), 0}, qca::cell_type::INPUT);
    lyt.assign_cell_type({std::numeric_limits<int32_t>::max(), 0}, qca::cell_type::NORMAL);
    CHECK_THROWS_AS(normalize_layout_coordinates(lyt), std::invalid_argument);
    CHECK(lyt.num_cells() == 2);
}
