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
 * @brief Tests for `fiction/physical_design/path_finding/a_star.hpp`.
 * @author Marcel Walter (marcelwa)
 */

#include <catch2/catch_message.hpp>
#include <catch2/catch_template_test_macros.hpp>
#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>

#include <fiction/layouts/arrangement.hpp>
#include <fiction/layouts/cartesian_layout.hpp>
#include <fiction/layouts/clocking_scheme.hpp>
#include <fiction/layouts/gate_layout.hpp>
#include <fiction/layouts/layout_base.hpp>
#include <fiction/layouts/obstructions.hpp>
#include <fiction/physical_design/path_finding/a_star.hpp>
#include <fiction/physical_design/path_finding/cost.hpp>
#include <fiction/physical_design/path_finding/distance.hpp>
#include <fiction/physical_design/path_finding/k_shortest_paths.hpp>
#include <fiction/physical_design/routing_utils.hpp>

#include <array>
#include <compare>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <stdexcept>

using namespace fiction;
using namespace fiction::layouts;
using namespace fiction::physical_design;
using namespace fiction::physical_design::path_finding;

TEST_CASE("A* explores a linear number of steps on an open square", "[A*]")
{
    /** @brief Open grid with many equal-cost routes between opposite corners. */
    const cartesian_layout layout{{64, 64}};
    /** @brief Externally observable step-cost evaluations. */
    std::size_t evaluations{};
    /** @brief Unit edge cost with an evaluation counter. */
    const cost_functor<uint8_t> cost{[&evaluations](const auto&, const auto&)
                                     {
                                         ++evaluations;
                                         return uint8_t{1};
                                     }};

    /** @brief Result of the search with the default Cartesian heuristic. */
    const auto path = a_star(layout, {.source = {0, 0}, .target = {63, 63}}, manhattan_distance_functor{}, cost);

    REQUIRE(path.size() == 127);
    CHECK(path.source() == layout_base::coordinate{0, 0});
    CHECK(path.target() == layout_base::coordinate{63, 63});
    CHECK(evaluations <= 4 * 126);
}

TEST_CASE("A* accepts custom costs with ordering alone", "[A*]")
{
    /** @brief Numeric type with ordering and addition, without an equality operator. */
    struct ordered_cost
    {
        /** @brief Underlying cost in units. */
        uint64_t value{};

        /** @brief Converts an integer to a cost. @param units Cost in units. */
        // NOLINTNEXTLINE(google-explicit-constructor,hicpp-explicit-conversions): A* converts integer zero to a cost.
        ordered_cost(const uint64_t units) : value{units} {}

        /** @brief Adds two costs. @param other Cost to add. @return Sum. */
        ordered_cost operator+(const ordered_cost& other) const
        {
            return {value + other.value};
        }

        /** @brief Orders costs. @param other Cost to compare. @return Relative order. */
        std::strong_ordering operator<=>(const ordered_cost& other) const
        {
            return value <=> other.value;
        }
    };

    /** @brief Open grid with equal total estimates along shortest routes. */
    const cartesian_layout layout{{3, 3}};
    /** @brief Converts Manhattan distances to the custom ordered cost. */
    const distance_functor<ordered_cost> distance{manhattan_distance};
    /** @brief Unit step cost in the same custom type. */
    const cost_functor<ordered_cost> cost{unit_cost<>};

    /** @brief Shortest path from corner to corner. */
    const auto path = a_star(layout, {.source = {0, 0}, .target = {2, 2}}, distance, cost);

    CHECK(path.size() == 5);
}

TEMPLATE_TEST_CASE("A* accumulates route costs beyond the range of individual steps", "[A*]", uint8_t, uint32_t,
                   int32_t)
{
    /** @brief Two paths connect opposite corners. */
    const cartesian_layout layout{{2, 2}};
    /** @brief Zero keeps every priority equal to the accumulated cost. */
    const distance_functor<TestType> zero{[](const auto&, const auto&) { return TestType{0}; }};
    /** @brief The eastward route costs one more than the maximum step cost. */
    const cost_functor<TestType> cost{[](const auto& source, const auto& target)
                                      {
                                          if (source == layout_base::coordinate{1, 0})
                                          {
                                              return std::numeric_limits<TestType>::max();
                                          }
                                          return target == layout_base::coordinate{1, 0} ? TestType{1} : TestType{2};
                                      }};
    /** @brief The cheaper route costs four. */
    const auto path = a_star(layout, {.source = {0, 0}, .target = {1, 1}}, zero, cost);
    REQUIRE(path.size() == 3);
    CHECK(static_cast<uint64_t>(cost(path[0], path[1])) + static_cast<uint64_t>(cost(path[1], path[2])) == 4);
}

TEST_CASE("A* preserves priority after improving a queued coordinate", "[A*]")
{
    /** @brief Six-tile geometry with two competing routes. */
    const cartesian_layout layout{{2, 3}};
    /** @brief Eastbound costs for each row. */
    const std::array<uint32_t, 3> east{17, 25, 22};
    /** @brief Southbound costs for the first two rows. */
    const std::array<uint32_t, 4> south{14, 2, 2, 15};
    /** @brief Directed costs; reverse steps cost 30. */
    const cost_functor<uint32_t> cost{
        [&](const auto& source, const auto& target)
        {
            if (target.x > source.x)
            {
                return east.at(static_cast<std::size_t>(source.y));
            }
            if (target.y > source.y)
            {
                return south.at((2 * static_cast<std::size_t>(source.y)) + static_cast<std::size_t>(source.x));
            }
            return uint32_t{30};
        }};
    /** @brief Admissible heuristic for the weighted search. */
    const distance_functor<uint32_t> zero{[](const auto&, const auto&) { return uint32_t{0}; }};
    /** @brief Minimum-cost route, whose edge costs sum to 34. */
    const auto path = a_star(layout, {.source = {0, 0}, .target = {1, 2}}, zero, cost);
    /** @brief Accumulated cost of the returned route. */
    uint32_t total_cost{};
    REQUIRE_FALSE(path.empty());
    for (std::size_t i = 1; i < path.size(); ++i)
    {
        total_cost += cost(path[i - 1], path[i]);
    }
    CHECK(total_cost == 34);
}

TEST_CASE("A* retains least costs after multiple route improvements", "[A*]")
{
    /** @brief Weighted geometry with a zero-cost edge and two routes improved before reaching the target. */
    const cartesian_layout layout{{3, 2}};
    /** @brief Eastbound costs for each row. */
    const std::array<uint32_t, 4> east{20, 1, 0, 100};
    /** @brief Southbound costs for each column. */
    const std::array<uint32_t, 3> south{1, 1000, 50};
    /** @brief Directed edge costs, including a cheap northbound step from the lower middle tile. */
    const cost_functor<uint32_t> cost{
        [&](const auto& source, const auto& target)
        {
            if (target.x > source.x)
            {
                return east.at((2 * static_cast<std::size_t>(source.y)) + static_cast<std::size_t>(source.x));
            }
            if (target.y > source.y)
            {
                return south.at(static_cast<std::size_t>(source.x));
            }
            return source == layout_base::coordinate{1, 1} && target == layout_base::coordinate{1, 0} ? uint32_t{1} :
                                                                                                        uint32_t{1000};
        }};
    /** @brief Exercise Dijkstra search and a nonzero consistent heuristic. */
    const auto heuristic_enabled = GENERATE(false, true);
    /** @brief Minimum remaining costs for the six coordinates. */
    const std::array<std::array<uint32_t, 3>, 2> remaining{{{53, 51, 50}, {52, 52, 0}}};
    /** @brief Consistent lower bounds on the remaining route cost. */
    const distance_functor<uint32_t> heuristic{
        [&](const auto& source, const auto&)
        {
            return heuristic_enabled ?
                       remaining.at(static_cast<std::size_t>(source.y)).at(static_cast<std::size_t>(source.x)) :
                       uint32_t{0};
        }};
    /** @brief Minimum-cost route through the zero-cost edge. */
    const auto path = a_star(layout, {.source = {0, 0}, .target = {2, 1}}, heuristic, cost);
    REQUIRE_FALSE(path.empty());
    /** @brief Accumulated route cost. */
    uint32_t total_cost{};
    for (std::size_t i = 1; i < path.size(); ++i)
    {
        total_cost += cost(path[i - 1], path[i]);
    }
    CHECK(total_cost == 53);
}

TEST_CASE("A* on 2x2 layouts", "[A*]")
{
    using lyt = cartesian_layout;

    SECTION("coordinate paths")
    {
        const lyt layout{lyt::extent{2, 2, 1}};

        SECTION("(0,0) to (1,1)")  // path of length 3
        {
            const auto path = a_star(layout, {.source = {0, 0}, .target = {1, 1}});
            const auto dist = a_star_distance(layout, {0, 0}, {1, 1});

            REQUIRE(path.size() == 3);
            CHECK(dist == 2);
            CHECK(path.source() == fiction::layouts::layout_base::coordinate{0, 0});
            CHECK(path.target() == fiction::layouts::layout_base::coordinate{1, 1});
            // path could either go east-south or south-east
            CHECK((path[1] == fiction::layouts::layout_base::coordinate{1, 0} ||
                   path[1] == fiction::layouts::layout_base::coordinate{0, 1}));
        }
        SECTION("(1,1) to (0,0)")  // path of length 3
        {
            const auto path = a_star(layout, {.source = {1, 1}, .target = {0, 0}});
            const auto dist = a_star_distance(layout, {1, 1}, {0, 0});

            REQUIRE(path.size() == 3);
            CHECK(dist == 2);
            CHECK(path.source() == fiction::layouts::layout_base::coordinate{1, 1});
            CHECK(path.target() == fiction::layouts::layout_base::coordinate{0, 0});
            // path could either go west-north or north-west
            CHECK((path[1] == fiction::layouts::layout_base::coordinate{1, 0} ||
                   path[1] == fiction::layouts::layout_base::coordinate{0, 1}));
        }
        SECTION("(0,0) to (0,0)")  // source and target are identical
        {
            const auto path = a_star(layout, {.source = {0, 0}, .target = {0, 0}});
            const auto dist = a_star_distance(layout, {0, 0}, {0, 0});

            CHECK(path.size() == 1);
            CHECK(dist == 0);
            CHECK(path.source() == fiction::layouts::layout_base::coordinate{0, 0});
            CHECK(path.target() == fiction::layouts::layout_base::coordinate{0, 0});
        }
    }
    SECTION("clocking paths")
    {
        SECTION("2DDWave")
        {
            const gate_layout<lyt> layout{gate_layout<lyt>::extent{2, 2, 1}, clocking::twoddwave()};

            SECTION("(0,0) to (1,1)")  // path of length 3
            {
                const auto path = a_star(layout, {.source = {0, 0}, .target = {1, 1}});
                const auto dist = a_star_distance(layout, {0, 0}, {1, 1});

                REQUIRE(path.size() == 3);
                CHECK(dist == 2);
                CHECK(path.source() == fiction::layouts::layout_base::coordinate{0, 0});
                CHECK(path.target() == fiction::layouts::layout_base::coordinate{1, 1});
                // path could either go east-south or south-east
                CHECK((path[1] == fiction::layouts::layout_base::coordinate{1, 0} ||
                       path[1] == fiction::layouts::layout_base::coordinate{0, 1}));
            }
            SECTION("(1,1) to (0,0)")  // no valid paths
            {
                const auto path = a_star(layout, {.source = {1, 1}, .target = {0, 0}});
                const auto dist = a_star_distance(layout, {1, 1}, {0, 0});

                CHECK(path.empty());
                CHECK(dist == std::numeric_limits<uint64_t>::max());
            }
            SECTION("(0,0) to (0,0)")  // source and target are identical
            {
                const auto path = a_star(layout, {.source = {0, 0}, .target = {0, 0}});
                const auto dist = a_star_distance(layout, {0, 0}, {0, 0});

                CHECK(path.size() == 1);
                CHECK(dist == 0);
                CHECK(path.source() == fiction::layouts::layout_base::coordinate{0, 0});
                CHECK(path.target() == fiction::layouts::layout_base::coordinate{0, 0});
            }
        }
        SECTION("USE")
        {
            const gate_layout<lyt> layout{gate_layout<lyt>::extent{2, 2, 1}, clocking::use()};

            SECTION("(0,0) to (0,1)")  // path of length 4
            {
                const auto path = a_star(layout, {.source = {0, 0}, .target = {0, 1}});
                const auto dist = a_star_distance(layout, {0, 0}, {0, 1});

                CHECK(path == layout_coordinate_path{{{0, 0}, {1, 0}, {1, 1}, {0, 1}}});
                CHECK(dist == 3);
            }
            SECTION("(0,0) to (0,0)")  // source and target are identical
            {
                const auto path = a_star(layout, {.source = {0, 0}, .target = {0, 0}});
                const auto dist = a_star_distance(layout, {0, 0}, {0, 0});

                CHECK(path.size() == 1);
                CHECK(dist == 0);
                CHECK(path.source() == fiction::layouts::layout_base::coordinate{0, 0});
                CHECK(path.target() == fiction::layouts::layout_base::coordinate{0, 0});
            }
        }
    }
}

TEST_CASE("A* on 4x4 layouts", "[A*]")
{
    using lyt = cartesian_layout;

    SECTION("coordinate paths")
    {
        const lyt layout{lyt::extent{4, 4, 1}};

        SECTION("(0,0) to (3,3) without obstruction")  // path of length 7
        {
            const auto path = a_star(layout, {.source = {0, 0}, .target = {3, 3}});
            const auto dist = a_star_distance(layout, {0, 0}, {3, 3});

            CHECK(path.size() == 7);
            CHECK(dist == 6);
            CHECK(path.source() == fiction::layouts::layout_base::coordinate{0, 0});
            CHECK(path.target() == fiction::layouts::layout_base::coordinate{3, 3});
        }
    }
    SECTION("clocking paths")
    {
        SECTION("2DDWave")
        {
            const gate_layout<lyt> layout{gate_layout<lyt>::extent{4, 4, 1}, clocking::twoddwave()};

            SECTION("(0,0) to (3,3) without obstruction")  // path of length 7
            {
                const auto path = a_star(layout, {.source = {0, 0}, .target = {3, 3}});
                const auto dist = a_star_distance(layout, {0, 0}, {3, 3});

                CHECK(path.size() == 7);
                CHECK(dist == 6);
                CHECK(path.source() == fiction::layouts::layout_base::coordinate{0, 0});
                CHECK(path.target() == fiction::layouts::layout_base::coordinate{3, 3});
            }
        }
        SECTION("USE")
        {
            const gate_layout<lyt> layout{gate_layout<lyt>::extent{4, 4, 1}, clocking::use()};

            SECTION("(0,0) to (3,3) without obstruction")  // path of length 7
            {
                const auto path = a_star(layout, {.source = {0, 0}, .target = {3, 3}});
                const auto dist = a_star_distance(layout, {0, 0}, {3, 3});

                CHECK(path.size() == 7);
                CHECK(dist == 6);
                CHECK(path.source() == fiction::layouts::layout_base::coordinate{0, 0});
                CHECK(path.target() == fiction::layouts::layout_base::coordinate{3, 3});
            }
        }
    }
}

TEST_CASE("A* on 4x4 layouts with varying cost functions", "[A*]")
{

    const cartesian_gate_layout layout{cartesian_gate_layout::extent{4, 4, 1}, clocking::use()};

    SECTION("Unit cost")
    {
        const auto path = a_star<cartesian_gate_layout>(layout, {.source = {0, 0}, .target = {3, 3}},
                                                        manhattan_distance_functor(), unit_cost_functor<>());

        CHECK(path.size() == 7);
        CHECK(path.source() == fiction::layouts::layout_base::coordinate{0, 0});
        CHECK(path.target() == fiction::layouts::layout_base::coordinate{3, 3});
    }
    SECTION("Random cost")
    {
        const auto path = a_star<cartesian_gate_layout>(layout, {.source = {0, 0}, .target = {3, 3}},
                                                        manhattan_distance_functor(), random_cost_functor<>());

        CHECK(path.size() == 7);
        CHECK(path.source() == fiction::layouts::layout_base::coordinate{0, 0});
        CHECK(path.target() == fiction::layouts::layout_base::coordinate{3, 3});
    }
}

TEST_CASE("A* minimizes nonuniform path costs", "[A*]")
{
    /** @brief Two routes reach the target with costs six and five. */
    const cartesian_gate_layout layout{cartesian_gate_layout::extent{3, 2, 1}, clocking::twoddwave()};
    /** @brief Zero is an admissible heuristic for every nonnegative edge cost. */
    const distance_functor<uint64_t> estimate{[](const auto&, const auto&) { return uint64_t{0}; }};
    /** @brief An expensive target is queued before a cheaper route improves another open coordinate. */
    const cost_functor<uint64_t> cost{
        [](const layout_base::coordinate& source, const layout_base::coordinate& target) -> uint64_t
        {
            if (source == layout_base::coordinate{0, 0})
            {
                return target == layout_base::coordinate{1, 0} ? 1 : 3;
            }
            if (source == layout_base::coordinate{1, 0})
            {
                return target == layout_base::coordinate{2, 0} ? 1 : 10;
            }
            return source == layout_base::coordinate{2, 0} ? 4 : 1;
        }};
    /** @brief The minimum-cost route has three edges. */
    const auto path = a_star(layout, {.source = {0, 0}, .target = {2, 1}}, estimate, cost);
    REQUIRE(path.size() == 4);
    CHECK(path == layout_coordinate_path{{{0, 0}, {0, 1}, {1, 1}, {2, 1}}});
    CHECK(cost(path[0], path[1]) + cost(path[1], path[2]) + cost(path[2], path[3]) == 5);
}

TEST_CASE("A* on 10x10 layouts with varying distance functions", "[A*]")
{
    using lyt = cartesian_layout;

    SECTION("Manhattan distance")
    {
        SECTION("coordinate paths")
        {
            const lyt layout{lyt::extent{10, 10, 1}};

            SECTION("(0,0) to (9,9) without obstruction")  // path of length 19
            {
                const auto path = a_star(layout, {.source = {0, 0}, .target = {9, 9}}, manhattan_distance_functor());

                CHECK(path.size() == 19);
                CHECK(path.source() == fiction::layouts::layout_base::coordinate{0, 0});
                CHECK(path.target() == fiction::layouts::layout_base::coordinate{9, 9});
            }
        }
        SECTION("clocking paths")
        {
            SECTION("RES")
            {
                const gate_layout<lyt> layout{gate_layout<lyt>::extent{10, 10, 1}, clocking::res()};

                SECTION("(0,0) to (9,9) without obstruction")  // path of length 19
                {
                    const auto path = a_star<gate_layout<lyt>>(layout, {.source = {0, 0}, .target = {9, 9}},
                                                               manhattan_distance_functor());

                    CHECK(path.size() == 19);
                    CHECK(path.source() == fiction::layouts::layout_base::coordinate{0, 0});
                    CHECK(path.target() == fiction::layouts::layout_base::coordinate{9, 9});
                }
            }
            SECTION("ESP")
            {
                const gate_layout<lyt> layout{gate_layout<lyt>::extent{10, 10, 1}, clocking::esr()};

                SECTION("(0,0) to (9,9) without obstruction")  // path of length 19
                {
                    const auto path =
                        a_star(layout, {.source = {0, 0}, .target = {9, 9}}, manhattan_distance_functor());

                    CHECK(path.size() == 19);
                    CHECK(path.source() == fiction::layouts::layout_base::coordinate{0, 0});
                    CHECK(path.target() == fiction::layouts::layout_base::coordinate{9, 9});
                }
            }
        }
    }
    SECTION("Euclidean distance")
    {
        SECTION("coordinate paths")
        {
            const lyt layout{lyt::extent{10, 10, 1}};

            SECTION("(0,0) to (9,9) without obstruction")  // path of length 19
            {
                const auto path = a_star(layout, {.source = {0, 0}, .target = {9, 9}}, euclidean_distance_functor());

                CHECK(path.size() == 19);
                CHECK(path.source() == fiction::layouts::layout_base::coordinate{0, 0});
                CHECK(path.target() == fiction::layouts::layout_base::coordinate{9, 9});
            }
        }
        SECTION("clocking paths")
        {
            SECTION("RES")
            {
                const gate_layout<lyt> layout{gate_layout<lyt>::extent{10, 10, 1}, clocking::res()};

                SECTION("(0,0) to (9,9) without obstruction")  // path of length 19
                {
                    const auto path = a_star<gate_layout<lyt>>(layout, {.source = {0, 0}, .target = {9, 9}},
                                                               euclidean_distance_functor());

                    CHECK(path.size() == 19);
                    CHECK(path.source() == fiction::layouts::layout_base::coordinate{0, 0});
                    CHECK(path.target() == fiction::layouts::layout_base::coordinate{9, 9});
                }
            }
            SECTION("ESP")
            {
                const gate_layout<lyt> layout{gate_layout<lyt>::extent{10, 10, 1}, clocking::esr()};

                SECTION("(0,0) to (9,9) without obstruction")  // path of length 19
                {
                    const auto path =
                        a_star(layout, {.source = {0, 0}, .target = {9, 9}}, euclidean_distance_functor());

                    CHECK(path.size() == 19);
                    CHECK(path.source() == fiction::layouts::layout_base::coordinate{0, 0});
                    CHECK(path.target() == fiction::layouts::layout_base::coordinate{9, 9});
                }
            }
        }
    }
}

TEST_CASE("A* on 4x4 gate-level layouts with coordinate obstruction", "[A*]")
{

    SECTION("coordinate paths")
    {
        const cartesian_gate_layout layout{cartesian_gate_layout::extent{4, 4, 1}};

        SECTION("(0,0) to (3,3) with coordinate obstruction")  // path of length 7
        {
            auto         obstr_lyt = static_cast<cartesian_layout>(layout);
            obstructions search_obstructions{};

            // create some PIs as obstruction
            search_obstructions.obstruct_coordinate({3, 0});
            search_obstructions.obstruct_coordinate({3, 1});
            search_obstructions.obstruct_coordinate({1, 2});
            search_obstructions.obstruct_coordinate({2, 2});
            // effectively blocking (3,2) as well

            const auto path = a_star(obstr_lyt, {.source = {0, 0}, .target = {3, 3}}, manhattan_distance_functor(),
                                     unit_cost_functor<>(), {}, search_obstructions);  // only one path possible
            const auto dist = a_star_distance(obstr_lyt, {0, 0}, {3, 3}, search_obstructions);

            CHECK(path == layout_coordinate_path{{{0, 0}, {0, 1}, {0, 2}, {0, 3}, {1, 3}, {2, 3}, {3, 3}}});
            CHECK(dist == 6);
        }
    }
    SECTION("clocking paths")
    {
        SECTION("2DDWave")
        {
            const cartesian_gate_layout layout{cartesian_gate_layout::extent{4, 4, 1}, clocking::twoddwave()};

            SECTION("(0,0) to (3,3) with coordinate obstruction")  // path of length 7
            {
                auto obstr_lyt = layout;

                // create some PIs as obstruction
                obstr_lyt.create_pi("obstruction", {3, 0});
                obstr_lyt.create_pi("obstruction", {3, 1});
                obstr_lyt.create_pi("obstruction", {1, 2});
                obstr_lyt.create_pi("obstruction", {2, 2});
                // effectively blocking (3,2) as well

                const auto path = a_star(obstr_lyt, {.source = {0, 0}, .target = {3, 3}}, manhattan_distance_functor(),
                                         unit_cost_functor<>());  // only one path possible
                const auto dist = a_star_distance(obstr_lyt, {0, 0}, {3, 3});

                CHECK(path == layout_coordinate_path{{{0, 0}, {0, 1}, {0, 2}, {0, 3}, {1, 3}, {2, 3}, {3, 3}}});
                CHECK(dist == 6);
            }
        }
        SECTION("USE")
        {
            const cartesian_gate_layout layout{cartesian_gate_layout::extent{4, 4, 1}, clocking::use()};

            SECTION("(0,0) to (3,3) with coordinate obstruction")  // path of length 7
            {
                auto obstr_lyt = layout;

                // create a PI as obstruction
                obstr_lyt.create_pi("obstruction", {3, 0});  // blocks 3 paths

                const auto path = a_star(obstr_lyt, {.source = {0, 0}, .target = {3, 3}}, manhattan_distance_functor(),
                                         unit_cost_functor<>());  // only one path possible
                const auto dist = a_star_distance(obstr_lyt, {0, 0}, {3, 3});

                CHECK(path == layout_coordinate_path{{{0, 0}, {1, 0}, {1, 1}, {1, 2}, {2, 2}, {3, 2}, {3, 3}}});
                CHECK(dist == 6);
            }
        }
    }
}

TEST_CASE("A* on 4x4 gate-level layouts with connection obstruction", "[A*]")
{

    SECTION("coordinate paths")
    {
        const cartesian_gate_layout layout{cartesian_gate_layout::extent{4, 4, 1}};

        SECTION("(0,0) to (3,3) with connection obstruction")  // path of length 7
        {
            auto         obstr_lyt = static_cast<cartesian_layout>(layout);
            obstructions search_obstructions{};

            // create some connection obstructions
            search_obstructions.obstruct_connection({0, 0}, {1, 0});
            search_obstructions.obstruct_connection({0, 1}, {1, 1});
            search_obstructions.obstruct_connection({0, 2}, {1, 2});
            // leaving only one valid path via (0,4)

            const auto path = a_star(obstr_lyt, {.source = {0, 0}, .target = {3, 3}}, manhattan_distance_functor(),
                                     unit_cost_functor<>(), {}, search_obstructions);  // only one path possible

            CHECK(path == layout_coordinate_path{{{0, 0}, {0, 1}, {0, 2}, {0, 3}, {1, 3}, {2, 3}, {3, 3}}});
        }
    }
    SECTION("clocking paths")
    {
        SECTION("2DDWave")
        {
            const cartesian_gate_layout layout{cartesian_gate_layout::extent{4, 4, 1}, clocking::twoddwave()};

            SECTION("(0,0) to (3,3) with connection obstruction")  // path of length 7
            {
                const auto&  obstr_lyt = layout;
                obstructions search_obstructions{};

                // create some connection obstructions
                search_obstructions.obstruct_connection({0, 0}, {1, 0});
                search_obstructions.obstruct_connection({0, 1}, {1, 1});
                search_obstructions.obstruct_connection({0, 2}, {1, 2});
                // leaving only one valid path via (0,4)

                const auto path = a_star(obstr_lyt, {.source = {0, 0}, .target = {3, 3}}, manhattan_distance_functor(),
                                         unit_cost_functor<>(), {}, search_obstructions);  // only one path possible

                CHECK(path == layout_coordinate_path{{{0, 0}, {0, 1}, {0, 2}, {0, 3}, {1, 3}, {2, 3}, {3, 3}}});
            }
        }
        SECTION("USE")
        {
            const cartesian_gate_layout layout{cartesian_gate_layout::extent{4, 4, 1}, clocking::use()};

            SECTION("(0,0) to (3,3) with connection obstruction")  // path of length 7
            {
                const auto&  obstr_lyt = layout;
                obstructions search_obstructions{};

                // create a PI as obstruction
                search_obstructions.obstruct_connection({2, 0}, {3, 0});  // blocks 3 paths

                const auto path = a_star(obstr_lyt, {.source = {0, 0}, .target = {3, 3}}, manhattan_distance_functor(),
                                         unit_cost_functor<>(), {}, search_obstructions);  // only one path possible

                CHECK(path == layout_coordinate_path{{{0, 0}, {1, 0}, {1, 1}, {1, 2}, {2, 2}, {3, 2}, {3, 3}}});
            }
        }
    }
}

TEST_CASE("A* with coordinate obstruction but crossings enabled", "[A*]")
{

    using dist = manhattan_distance_functor;
    using cost = unit_cost_functor<uint8_t>;

    // enable crossings
    const a_star_params params{.crossings = true};

    SECTION("Single crossing")
    {
        SECTION("3x3")
        {
            SECTION("2DDWave")
            {
                const cartesian_gate_layout layout{cartesian_gate_layout::extent{3, 3, 2},
                                                   clocking::twoddwave()};  // create a crossing layer

                SECTION("(0,0) to (2,2) with obstruction and crossings")  // 1 valid path
                {
                    auto obstr_lyt = layout;

                    // create a path as obstruction
                    const auto pi = obstr_lyt.create_pi("obstruction PI", {1, 0});  // obstructs 1 coordinate
                    const auto w  = obstr_lyt.create_buf(pi, {1, 1});  // obstruction that can be crossed over
                    obstr_lyt.create_po(w, "obstruction PO", {1, 2});  // obstructs 1 coordinate

                    const auto path = a_star(obstr_lyt, {.source = {0, 0}, .target = {2, 2}}, dist(), cost(), params);

                    CHECK(path == layout_coordinate_path{{{0, 0}, {0, 1}, {1, 1, 1}, {2, 1}, {2, 2}}});
                }
            }
            SECTION("USE")
            {
                const cartesian_gate_layout layout{cartesian_gate_layout::extent{3, 3, 2},
                                                   clocking::use()};  // create a crossing layer

                SECTION("(0,0) to (2,2) with obstruction and crossings")  // 1 valid path
                {
                    auto obstr_lyt = layout;

                    // create a path as obstruction
                    const auto pi = obstr_lyt.create_pi("obstruction PI", {2, 1});  // obstructs 1 coordinate
                    const auto w  = obstr_lyt.create_buf(pi, {1, 1});  // obstruction that can be crossed over
                    obstr_lyt.create_po(w, "obstruction PO", {0, 1});  // obstructs 1 coordinate

                    const auto path = a_star(obstr_lyt, {.source = {0, 0}, .target = {2, 2}}, dist(), cost(), params);

                    CHECK(path == layout_coordinate_path{{{0, 0}, {1, 0}, {1, 1, 1}, {1, 2}, {2, 2}}});
                }
            }
        }
    }
    SECTION("Two consecutive crossings")
    {
        SECTION("4x4")
        {
            SECTION("2DDWave")
            {
                const cartesian_gate_layout layout{cartesian_gate_layout::extent{4, 4, 2},
                                                   clocking::twoddwave()};  // create a crossing layer

                SECTION("(0,0) to (3,3) with obstruction and crossings")  // 2 valid paths
                {
                    auto obstr_lyt = layout;

                    // create two paths as obstruction
                    const auto pi1 = obstr_lyt.create_pi("obstruction PI 1", {1, 0});  // obstructs 1 coordinate
                    const auto w11 = obstr_lyt.create_buf(pi1, {1, 1});  // obstruction that can be crossed over
                    const auto w12 = obstr_lyt.create_buf(w11, {1, 2});  // obstruction that can be crossed over
                    obstr_lyt.create_po(w12, "obstruction PO", {1, 3});  // obstructs 1 coordinate

                    const auto pi2 = obstr_lyt.create_pi("obstruction PI 1", {2, 0});  // obstructs 1 coordinate
                    const auto w21 = obstr_lyt.create_buf(pi2, {2, 1});  // obstruction that can be crossed over
                    const auto w22 = obstr_lyt.create_buf(w21, {2, 2});  // obstruction that can be crossed over
                    obstr_lyt.create_po(w22, "obstruction PO", {2, 3});  // obstructs 1 coordinate

                    const auto path = a_star(obstr_lyt, {.source = {0, 0}, .target = {3, 3}}, dist(), cost(), params);

                    CHECK((path ==
                               layout_coordinate_path{{{0, 0}, {0, 1}, {1, 1, 1}, {2, 1, 1}, {3, 1}, {3, 2}, {3, 3}}} ||
                           path ==
                               layout_coordinate_path{{{0, 0}, {0, 1}, {0, 2}, {1, 2, 1}, {2, 2, 1}, {3, 2}, {3, 3}}}));
                }
            }
        }
    }
    SECTION("Straight and corner crossing")
    {
        SECTION("4x3")
        {
            SECTION("2DDWave")
            {
                const cartesian_gate_layout layout{cartesian_gate_layout::extent{4, 3, 2},
                                                   clocking::twoddwave()};  // create a crossing layer

                SECTION("(0,0) to (3,2) with obstruction and crossings")  // 1 valid paths
                {
                    auto obstr_lyt = layout;

                    // create two paths as obstruction
                    const auto pi1 = obstr_lyt.create_pi("obstruction PI 1", {1, 0});  // obstructs 1 coordinate
                    const auto w1  = obstr_lyt.create_buf(pi1, {1, 1});  // obstruction that can be crossed over
                    obstr_lyt.create_po(w1, "obstruction PO", {1, 2});   // obstructs 1 coordinate

                    const auto pi2 = obstr_lyt.create_pi("obstruction PI 1", {2, 0});  // obstructs 1 coordinate
                    const auto w2  = obstr_lyt.create_buf(pi2, {2, 1});  // obstruction that can be crossed over
                    obstr_lyt.create_po(w2, "obstruction PO", {3, 1});   // obstructs 1 coordinate

                    const auto path = a_star(obstr_lyt, {.source = {0, 0}, .target = {3, 2}}, dist(), cost(), params);

                    CHECK(path == layout_coordinate_path{{{0, 0}, {0, 1}, {1, 1, 1}, {2, 1, 1}, {2, 2}, {3, 2}}});
                }
            }
        }
    }
}

TEST_CASE("A* path finding with the A* distance functor (don't do this!)", "[A*]")
{
    using lyt = cartesian_layout;

    SECTION("coordinate paths")
    {
        const lyt layout{lyt::extent{4, 4, 1}};

        SECTION("(0,0) to (3,3) without obstruction")  // path of length 7
        {
            const auto path =
                a_star(layout, {.source = {0, 0}, .target = {3, 3}}, a_star_distance_functor<lyt>(layout));

            CHECK(path.size() == 7);
            CHECK(path.source() == fiction::layouts::layout_base::coordinate{0, 0});
            CHECK(path.target() == fiction::layouts::layout_base::coordinate{3, 3});
        }
    }
    SECTION("clocking paths")
    {
        SECTION("2DDWave")
        {
            const gate_layout<lyt> layout{gate_layout<lyt>::extent{4, 4, 1}, clocking::twoddwave()};

            SECTION("(0,0) to (3,3) without obstruction")  // path of length 7
            {
                const auto path = a_star(layout, {.source = {0, 0}, .target = {3, 3}},
                                         a_star_distance_functor<gate_layout<lyt>>(layout));

                CHECK(path.size() == 7);
                CHECK(path.source() == fiction::layouts::layout_base::coordinate{0, 0});
                CHECK(path.target() == fiction::layouts::layout_base::coordinate{3, 3});
            }
        }
        SECTION("USE")
        {
            const gate_layout<lyt> layout{gate_layout<lyt>::extent{4, 4, 1}, clocking::use()};

            SECTION("(0,0) to (3,3) without obstruction")  // path of length 7
            {
                const auto path = a_star(layout, {.source = {0, 0}, .target = {3, 3}},
                                         a_star_distance_functor<gate_layout<lyt>>(layout));

                CHECK(path.size() == 7);
                CHECK(path.source() == fiction::layouts::layout_base::coordinate{0, 0});
                CHECK(path.target() == fiction::layouts::layout_base::coordinate{3, 3});
            }
        }
    }
}

TEST_CASE("A* invokes distance and cost functor overrides", "[A*]")
{
    /** @brief Heuristic that counts dynamic dispatch calls. */
    struct counting_distance : distance_functor<uint64_t>
    {
        /** @brief Builds a zero-cost base callback. */
        counting_distance() :
                distance_functor<uint64_t>{[](const layout_base::coordinate&, const layout_base::coordinate&)
                                           { return uint64_t{}; }}
        {}
        /** @brief Number of calls to the overridden heuristic. */
        mutable unsigned calls{};
        /** @brief Supplies the Manhattan heuristic. @param source Source. @param target Target. @return Distance. */
        uint64_t operator()(const layout_base::coordinate& source, const layout_base::coordinate& target) const override
        {
            ++calls;
            return manhattan_distance(source, target);
        }
    };
    /** @brief Edge cost that counts dynamic dispatch calls. */
    struct counting_cost : cost_functor<uint8_t>
    {
        /** @brief Builds a unit-cost base callback. */
        counting_cost() : cost_functor<uint8_t>{unit_cost<uint8_t>} {}
        /** @brief Number of calls to the overridden cost. */
        mutable unsigned calls{};
        /** @brief Supplies unit edge costs. @param source Source. @param target Target. @return Unit cost. */
        uint8_t operator()(const layout_base::coordinate& source, const layout_base::coordinate& target) const override
        {
            ++calls;
            return unit_cost(source, target);
        }
    };
    const cartesian_layout  layout{{3, 3}};
    const counting_distance heuristic{};
    const counting_cost     edge_cost{};
    const auto              path = a_star(layout, {.source = {0, 0}, .target = {2, 2}}, heuristic, edge_cost);
    CHECK(path.size() == 5);
    CHECK(heuristic.calls > 0);
    CHECK(edge_cost.calls > 0);
}

TEST_CASE("A* distance evaluations reject endpoints outside the layout", "[A*]")
{
    /** @brief Two-by-two geometry for endpoint validation. */
    const cartesian_layout layout{{2, 2}};
    /** @brief Borrowed-layout distance evaluator constructed before invocation. */
    const a_star_distance_functor<cartesian_layout> distance{layout};
    CHECK_THROWS_AS(a_star(layout, {.source = {2, 0}, .target = {0, 0}}), std::invalid_argument);
    CHECK_THROWS_AS(a_star(layout, {.source = {0, 0}, .target = {-1, 0}}), std::invalid_argument);
    CHECK_THROWS_AS(a_star_distance(layout, {2, 0}, {0, 0}), std::invalid_argument);
    CHECK_THROWS_AS(a_star_distance(layout, {0, 0}, {-1, 0}), std::invalid_argument);
    CHECK_THROWS_AS(distance({2, 0}, {0, 0}), std::invalid_argument);
    CHECK_THROWS_AS(distance({0, 0}, {-1, 0}), std::invalid_argument);
}

TEST_CASE("Default A* heuristics preserve shortest offset-coordinate paths", "[A*]")
{
    /** @brief Coordinate geometries with unit-cost diagonal steps. */
    const auto shifted = GENERATE(false, true);
    CAPTURE(shifted);
    /** @brief Checks an independent three-step route around one directed obstruction. */
    const auto check = [](auto layout)
    {
        /** @brief Directed edge that excludes the misleading vertical continuation. */
        layout.obstruct_connection({1, 1}, {1, 0});
        layout.foreach_coordinate([&layout](const auto& site) { layout.assign_synchronization_element(site, 1); });
        /** @brief Endpoints whose shortest route changes both axes in one step. */
        const routing_objective objective{.source = {0, 3}, .target = {1, 0}};
        /** @brief Independent route proving the three-step upper bound. */
        const layout_coordinate_path expected{{0, 3}, {1, 2}, {0, 1}, {1, 0}};
        for (std::size_t i = 1; i < expected.size(); ++i)
        {
            REQUIRE(layout.is_adjacent_of(expected[i - 1], expected[i]));
            REQUIRE(layout.is_outgoing_clocked(expected[i - 1], expected[i]));
            REQUIRE_FALSE(layout.is_obstructed_connection(expected[i - 1], expected[i]));
        }
        // Three is also a lower bound because each step changes y by at most one.
        CHECK(a_star(layout, objective).size() == expected.size());
        CHECK(a_star_distance(layout, objective.source, objective.target) == 3);
        const auto paths = yen_k_shortest_paths(layout, objective, 1);
        REQUIRE(paths.size() == 1);
        CHECK(paths.front().size() == expected.size());
    };
    if (shifted)
    {
        check(shifted_cartesian_gate_layout{arrangement::ODD_ROW, {4, 4}, clocking::open()});
    }
    else
    {
        check(hexagonal_gate_layout{arrangement::ODD_ROW, {4, 4}, clocking::open()});
    }
}
