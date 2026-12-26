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
 * @brief Tests for SiDB simulation engine name lookup.
 * @author Marcel Walter (marcelwa)
 */

#include <catch2/catch_message.hpp>
#include <catch2/catch_test_macros.hpp>

#include <fiction/technology/sidb/simulation/engine.hpp>

#include <string>

using namespace fiction;
using namespace fiction::sidb::simulation;

/** @brief Tests simulation-engine name API availability. @tparam Engine Engine type. */
template <typename Engine>
concept named_engine = requires(const Engine& value) { engine_name(value); };

static_assert(named_engine<engine>);
static_assert(named_engine<exact_engine>);
static_assert(named_engine<heuristic_engine>);
static_assert(!named_engine<int>);

TEST_CASE("Look up SiDB simulation engines by case-insensitive name", "[sidb-simulation-engine]")
{
    CHECK(get_engine("eXgS") == engine::EXGS);
    CHECK(get_engine("quickexact") == engine::QUICKEXACT);
    CHECK(get_engine("QUICKSIM") == engine::QUICKSIM);
    CHECK(get_engine("clustercomplete") == engine::CLUSTERCOMPLETE);
    CHECK(engine_name(engine::CLUSTERCOMPLETE) == "ClusterComplete");
    CHECK(engine_name(exact_engine::CLUSTERCOMPLETE) == "ClusterComplete");
    CHECK_FALSE(get_engine("").has_value());
    CHECK_FALSE(get_engine("unknown").has_value());

    for (unsigned int value = 0; value <= 255; ++value)
    {
        CAPTURE(value);
        CHECK_FALSE(get_engine(std::string(1, static_cast<char>(value))).has_value());
    }
}
