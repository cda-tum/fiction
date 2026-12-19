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
 * @brief Looks up composite keys with the explicit container hasher.
 */

#include <catch2/catch_test_macros.hpp>

#include <fiction/utils/stl/hash.hpp>

#include <array>
#include <set>
#include <unordered_map>
#include <utility>

using namespace fiction;
using namespace fiction::utils::stl;

TEST_CASE("Explicit hashers support nested standard container keys", "[hash]")
{
    /** @brief Composite key covering all four supported container types. */
    using key = std::pair<std::array<const int, 2>, std::set<std::multiset<int>>>;
    const key                                     first{{1, 2}, {{3, 3}, {4}}};
    const key                                     equal{{1, 2}, {{4}, {3, 3}}};
    const key                                     different{{1, 2}, {{3}, {4}}};
    const std::unordered_map<key, int, hash<key>> values{{first, 7}, {different, 9}};
    CHECK(values.at(equal) == 7);
    CHECK(values.at(different) == 9);
}
