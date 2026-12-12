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
 * @brief Hash combination and explicit hashes for standard container keys.
 * @author Marcel Walter (marcelwa)
 * @author Willem Lambooy (wlambooy)
 */

#pragma once

#include <array>
#include <cstddef>
#include <functional>
#include <set>
#include <utility>

namespace fiction::utils::stl
{

/**
 * @brief Hashes a key with its standard hash or a specialization for composite keys.
 * @tparam T Key type.
 */
template <typename T>
struct hash
{
    /** @brief Returns the standard hash of the key. */
    std::size_t operator()(const T& key) const noexcept(noexcept(std::hash<T>{}(key)))
    {
        return std::hash<T>{}(key);
    }
};

/**
 * Combines hash values into a seed in argument order.
 * @tparam T First value type.
 * @tparam Rest Remaining value types.
 * @param seed Hash seed to update.
 * @param value First value.
 * @param rest Remaining values.
 */
template <typename T, typename... Rest>
void hash_combine(std::size_t& seed, const T& value,
                  const Rest&... rest) noexcept(noexcept(hash<T>{}(value)) && (noexcept(hash<Rest>{}(rest)) && ...))
{
    seed ^= hash<T>{}(value) + 0x9e3779b9 + (seed << 6u) + (seed >> 2u);
    (hash_combine(seed, rest), ...);
}

namespace detail
{
/** @brief Hashes elements in iteration order. @tparam Range Ordered container type. */
template <typename Range>
struct range_hash
{
    /** @brief Returns the combined hash of the elements in the container. */
    std::size_t operator()(const Range& values) const
        noexcept(noexcept(hash_combine(std::declval<std::size_t&>(), *values.begin())))
    {
        std::size_t seed{0};
        for (const auto& value : values)
        {
            hash_combine(seed, value);
        }
        return seed;
    }
};
}  // namespace detail

/** @brief Hashes an array in element order. @tparam T Element type. @tparam N Array size. */
template <typename T, std::size_t N>
struct hash<std::array<T, N>> : detail::range_hash<std::array<T, N>>
{};
/** @brief Hashes an ordered set. @tparam T Element type. @tparam Compare Ordering. @tparam Alloc Allocator. */
template <typename T, typename Compare, typename Alloc>
struct hash<std::set<T, Compare, Alloc>> : detail::range_hash<std::set<T, Compare, Alloc>>
{};
/** @brief Hashes a multiset in order. @tparam T Element type. @tparam Compare Ordering. @tparam Alloc Allocator. */
template <typename T, typename Compare, typename Alloc>
struct hash<std::multiset<T, Compare, Alloc>> : detail::range_hash<std::multiset<T, Compare, Alloc>>
{};
/** @brief Hashes the two elements of a pair in order. @tparam First First type. @tparam Second Second type. */
template <typename First, typename Second>
struct hash<std::pair<First, Second>>
{
    /** @brief Returns the combined hash of the first and second elements. */
    std::size_t operator()(const std::pair<First, Second>& key) const
        noexcept(noexcept(hash_combine(std::declval<std::size_t&>(), key.first, key.second)))
    {
        std::size_t seed{0};
        hash_combine(seed, key.first, key.second);
        return seed;
    }
};

}  // namespace fiction::utils::stl
