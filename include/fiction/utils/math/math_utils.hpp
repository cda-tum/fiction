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
 * @brief Rounding, absolute value, and Cartesian product helpers.
 * @author Jan Drewniok (Drewniok)
 * @author Willem Lambooy (wlambooy)
 * @author Marcel Walter (marcelwa)
 */

#pragma once

#include <algorithm>
#include <cmath>
#include <concepts>
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <limits>
#include <numeric>
#include <stdexcept>
#include <type_traits>
#include <vector>

namespace fiction::utils::math
{

/**
 * The tolerance for comparing floating-point numbers.
 */
inline constexpr double ERROR_MARGIN = 1E-6;

/**
 * Rounds a number to a specified number of decimal places. Integral inputs retain their exact value for every
 * precision. Floating-point inputs use double precision, and scaling by a power of ten can overflow.
 *
 * @tparam T The type of the number to round.
 * @param number The number to round.
 * @param n The number of decimal places to round to.
 * @return The number rounded to n decimal places.
 */
template <typename T>
    requires std::integral<T> || std::floating_point<T>
[[nodiscard]] inline T round_to_n_decimal_places(const T number, const uint64_t n) noexcept
{
    if constexpr (std::integral<T>)
    {
        return number;
    }
    else
    {
        const auto factor = std::pow(10.0, static_cast<double>(n));
        return static_cast<T>(std::round(static_cast<double>(number) * factor) / factor);
    }
}
/**
 * Takes the absolute value of an integral number if it is signed, and otherwise computes the identity. This avoids a
 * compiler warning when taking the absolute value of an unsigned number.
 * @tparam T The type of the number to take the absolute value of. Must be integral.
 * @param n The number to take the absolute value of.
 * @pre The absolute value of `n` is representable in `T`; signed minimum values are excluded.
 * @return |n|.
 */
template <std::integral T>
[[nodiscard]] inline T integral_abs(const T n) noexcept
{
    if constexpr (std::is_unsigned_v<T>)
    {
        return n;
    }
    else
    {
        return static_cast<T>(std::abs(static_cast<int64_t>(n)));  // needed to solve ambiguity of std::abs
    }
}
/**
 * Calculates the binomial coefficient \f$\binom{n}{k}\f$.
 *
 * @param n The total number of items.
 * @param k The number of items to choose from n.
 * @return The binomial coefficient \f$\binom{n}{k}\f$, saturated at `uint64_t`'s maximum.
 */
[[nodiscard]] inline uint64_t binomial_coefficient(const uint64_t n, uint64_t k) noexcept
{
    if (k > n)
    {
        return 0;
    }

    uint64_t result = 1;

    k = std::min(k, n - k);

    for (uint64_t i = 1; i <= k; i++)
    {
        const auto numerator = n - i + 1;
        const auto divisor   = std::gcd(numerator, i);
        // The remaining denominator divides the preceding coefficient exactly.
        result /= i / divisor;
        const auto factor = numerator / divisor;
        if (result > std::numeric_limits<uint64_t>::max() / factor)
        {
            return std::numeric_limits<uint64_t>::max();
        }
        result *= factor;
    }

    return result;
}

/**
 * Computes the Cartesian product of the dimensions in input order. The last dimension varies fastest.
 *
 * @tparam VectorDataType The type of elements in the vectors.
 * @param sets One vector of values per dimension.
 * @return One row for each choice of a value from every dimension. Zero dimensions yield one empty row.
 * An empty dimension yields zero rows.
 * @throws std::length_error If the result would exceed the vector's capacity.
 * @throws std::bad_alloc If the result cannot be allocated.
 */
template <typename VectorDataType>
[[nodiscard]] inline std::vector<std::vector<VectorDataType>>
cartesian_combinations(const std::vector<std::vector<VectorDataType>>& sets)
{
    std::vector<std::vector<VectorDataType>> all_combinations{};
    if (std::ranges::any_of(sets, [](const auto& dimension) { return dimension.empty(); }))
    {
        return all_combinations;
    }

    std::size_t count{1};
    for (const auto& dimension : sets)
    {
        if (count > all_combinations.max_size() / dimension.size())
        {
            throw std::length_error{"Cartesian product exceeds vector capacity"};
        }
        count *= dimension.size();
    }
    all_combinations.reserve(count);
    std::vector<std::size_t> indices(sets.size());
    while (all_combinations.size() < count)
    {
        auto& row = all_combinations.emplace_back();
        row.reserve(sets.size());
        for (std::size_t i = 0; i < sets.size(); ++i)
        {
            row.push_back(sets[i][indices[i]]);
        }
        for (auto i = sets.size(); i > 0; --i)
        {
            if (++indices[i - 1] < sets[i - 1].size())
            {
                break;
            }
            indices[i - 1] = 0;
        }
    }
    return all_combinations;
}

/**
 * Calculates the cost function \f$ \chi = \sum_{i=1} w_{i} \cdot \chi_{i} \f$ by summing the product of normalized chi
 * values \f$ \chi_{i} \f$ and weights \f$ w_{i} \f$.
 *
 * @param chis The vector containing the chi values.
 * @param weights The vector containing the weights.
 * @return The calculated cost function \f$ \chi(L) \f$.
 *
 * @throws std::invalid_argument If the sizes of chis and weights vectors are different.
 */
[[nodiscard]] inline double cost_function_chi(const std::vector<double>& chis, const std::vector<double>& weights)
{
    if (chis.size() != weights.size())
    {
        throw std::invalid_argument("chis and weights must have the same size.");
    }

    double chi = 0.0;
    for (std::size_t i = 0; i < chis.size(); ++i)
    {
        chi += weights.at(i) * chis.at(i);
    }
    return chi;
}

}  // namespace fiction::utils::math
