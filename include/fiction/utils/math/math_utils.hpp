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
#include <utility>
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
 * This function computes the Cartesian product of a list of vectors. Each vector in the input list
 * represents a dimension, and the function produces all possible combinations where each combination
 * consists of one element from each dimension vector.
 *
 * @tparam VectorDataType The type of elements in the vectors.
 * @param sets The sets to compute the Cartesian product for. In this implementation, a vector of vectors is utilized
 * for efficiency. Each inner vector represents one dimension. The function generates combinations using one element
 * from each dimension vector.
 * @return A vector of vectors, where each inner vector represents a combination of elements, one from each dimension.
 * The total number of combinations is the product of the sizes of the input vectors.
 */
template <typename VectorDataType>
[[nodiscard]] inline std::vector<std::vector<VectorDataType>>
cartesian_combinations(const std::vector<std::vector<VectorDataType>>& sets) noexcept
{
    std::vector<std::vector<VectorDataType>> all_combinations{{}};

    for (const auto& dimension : sets)
    {
        std::vector<std::vector<VectorDataType>> expanded_products{};
        expanded_products.reserve(all_combinations.size() * dimension.size());

        for (const auto& product : all_combinations)
        {
            for (const auto& element : dimension)
            {
                std::vector<VectorDataType> new_product = product;
                new_product.push_back(element);
                // Keep this copy: moving appended rows can retain excess capacity.
                expanded_products.push_back(new_product);
            }
        }
        all_combinations = std::move(expanded_products);
    }

    return all_combinations;  // Return the final list of combinations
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
