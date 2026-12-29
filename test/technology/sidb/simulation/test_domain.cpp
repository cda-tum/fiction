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
 * @brief Tests for `fiction/technology/sidb/simulation/domain.hpp`.
 * @author Marcel Walter (marcelwa)
 * @author Jan Drewniok (Drewniok)
 */

#include <catch2/catch_test_macros.hpp>

#include <fiction/technology/sidb/simulation/domain.hpp>
#include <fiction/utils/math/math_utils.hpp>

#include <cmath>
#include <cstddef>
#include <functional>
#include <limits>
#include <stdexcept>
#include <unordered_set>
#include <vector>

using namespace fiction;
using namespace fiction::sidb::simulation;
using namespace fiction::utils::math;

/** @brief Tests whether mapped values can form a simulation domain. @tparam Mapped Value types. */
template <typename... Mapped>
concept domain_values = requires { typename domain<int, Mapped...>; };

static_assert(domain_values<double>);
static_assert(!domain_values<>);

TEST_CASE("Test parameter point", "[domain]")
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

TEST_CASE("Parameter point identity covers extreme values", "[domain]")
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

TEST_CASE("Parameter hashes distribute regular sweeps across partitions", "[domain]")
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
