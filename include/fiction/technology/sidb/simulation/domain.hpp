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
 * @brief Generic containers mapping simulation keys and swept parameter points to their outcomes.
 * @author Jan Drewniok (Drewniok)
 * @author Marcel Walter (marcelwa)
 */

#pragma once

#include "fiction/utils/math/math_utils.hpp"
#include "fiction/utils/stl/hash.hpp"
#include "fiction/utils/stl/phmap_utils.hpp"

#include <phmap_utils.h>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <functional>
#include <optional>
#include <stdexcept>
#include <tuple>
#include <utility>
#include <variant>
#include <vector>

namespace fiction::sidb::simulation
{

/**
 * The `domain` is designed to represent a generic simulation domain where keys are
 * associated with values stored as tuples. It uses a `locked_parallel_flat_hash_map` to ensure
 * thread-safe access to the stored data. All methods of this class are thread-safe.
 *
 * @tparam Key The type of the key used to identify entries in the domain.
 * @tparam MappedTypes Nonempty pack of value types stored in the tuple.
 */
template <typename Key, typename... MappedTypes>
    requires(sizeof...(MappedTypes) > 0)
class domain
{
  public:
    /**
     * Constructs a new `domain` instance.
     */
    domain() = default;
    /**
     * Adds a value to the operational domain. This function is thread-safe and uses the `try_emplace` method.
     *
     * @param key The key to associate with the value.
     * @param value The value to add, which must be a tuple.
     */
    void add_value(const Key& key, const std::tuple<MappedTypes...>& value)
    {
        domain_values.try_emplace(key, value);
    }
    /**
     * Counts the number of key-value pairs in the operational domain.
     *
     * @return The size of the operational domain.
     */
    [[nodiscard]] std::size_t size() const
    {
        return domain_values.size();
    }
    /**
     * Checks whether the operational domain is empty.
     *
     * @return `true` if the operational domain is empty, `false` otherwise.
     */
    [[nodiscard]] bool empty() const noexcept
    {
        return domain_values.empty();
    }
    /**
     * Applies a callable to all key-value pairs in the container. For thread-safety, this function operates on a copy
     * of the underlying map created at the time of the function call.
     *
     * @tparam Fn Functor type.
     * @param fn Functor to apply to each key-value pair.
     */
    template <typename Fn>
    void for_each(Fn&& fn) const
    {
        // copy for thread-safety
        const auto domain_values_copy = domain_values;

        std::ranges::for_each(domain_values_copy,
                              [&fn](const auto& pair) { std::invoke(std::forward<Fn>(fn), pair.first, pair.second); });
    }
    /**
     * Checks whether a specified key exists in the given map and retrieves its associated value if present.
     * This function utilizes the `if_contains` method of the map to ensure thread-safe access.
     *
     * @param key The key to search for in the map.
     * @return The value associated with the key if it exists, `std::nullopt` otherwise.
     */
    [[nodiscard]] std::optional<std::tuple<MappedTypes...>> contains(const Key& key) const
    {
        std::optional<std::tuple<MappedTypes...>> result;

        domain_values.if_contains(key, [&result](const auto& entry) { result = entry.second; });

        return result;
    }

  protected:
    /**
     * The domain values stored in a thread-safe map.
     */
    fiction::utils::stl::locked_parallel_flat_hash_map<Key, std::tuple<MappedTypes...>> domain_values{};
};

namespace detail
{
/**
 * Returns the identity of a parameter value. Finite values within the integer grid use cells of width `ERROR_MARGIN`;
 * values outside the grid compare exactly, and all NaNs share one identity.
 *
 * @param value Parameter value.
 * @return Grid cell, exact value, or NaN identity.
 */
[[nodiscard]] inline std::variant<int64_t, double, std::monostate> parameter_value_identity(const double value) noexcept
{
    if (std::isnan(value))
    {
        return std::monostate{};
    }
    const auto scaled = value / fiction::utils::math::ERROR_MARGIN;
    if (scaled >= -0x1p63 && scaled < 0x1p63)
    {
        return static_cast<int64_t>(std::llround(scaled));
    }
    return value;
}
}  // namespace detail

/**
 * The parameter point holds one parameter value per sweep dimension.
 */
struct parameter_point
{
    /**
     * Default constructor.
     */
    parameter_point() = default;
    /**
     * Standard constructor.
     *
     * @param values Parameter values for each dimension.
     */
    explicit parameter_point(std::vector<double> values) : parameters{std::move(values)} {}
    // The variant holds only non-throwing scalar alternatives; its comparison lacks a noexcept declaration.
    /**
     * Equality operator. Finite values within the integer grid use cells of width `ERROR_MARGIN`. Values outside the
     * grid compare exactly, and all NaN values compare equal.
     *
     * @param other Other parameter point to compare with.
     * @return `true` iff the parameter points are equal.
     */
    [[nodiscard]] bool operator==(const parameter_point& other) const noexcept  // NOLINT(bugprone-exception-escape)
    {
        return std::ranges::equal(
            parameters, other.parameters, [](const auto lhs, const auto rhs)
            { return detail::parameter_value_identity(lhs) == detail::parameter_value_identity(rhs); });
    }
    /**
     * Maps a parameter value onto the grid of `ERROR_MARGIN`-wide cells used by equality and hashing for values whose
     * cell indices fit in `int64_t`.
     *
     * Comparing parameter values with a tolerance, as in `std::fabs(lhs - rhs) < constants::ERROR_MARGIN`, does not
     * yield an equivalence relation: it is not transitive, and two values that compare equal can still fall on
     * opposite sides of a cell boundary and therefore hash differently. That breaks the invariant every hash-based
     * container relies on, namely that equal keys hash equally. Deciding both on the same quantized value restores it.
     *
     * @param value Parameter value to quantize.
     * @return The index of the cell `value` falls into.
     * @throws std::out_of_range If the value is non-finite or its cell index does not fit in `int64_t`.
     */
    [[nodiscard]] static int64_t quantize(const double value)
    {
        const auto key = detail::parameter_value_identity(value);
        if (const auto* cell = std::get_if<int64_t>(&key); cell != nullptr)
        {
            return *cell;
        }
        throw std::out_of_range{"parameter value is outside the quantization grid"};
    }
    /**
     * Returns the parameter values for each dimension.
     *
     * @return The parameter values for each dimension.
     */
    [[nodiscard]] const std::vector<double>& get_parameters() const noexcept
    {
        return parameters;
    }

  private:
    /**
     * Parameter values for each dimension.
     */
    std::vector<double> parameters;
};

}  // namespace fiction::sidb::simulation

namespace std
{

/**
 * @brief Hashes parameter points by their equality identities.
 */
template <>
struct hash<fiction::sidb::simulation::parameter_point>
{
    /**
     * @brief Mixes parameter value identities across the hash bits for partitioned processing.
     *
     * @param pp Parameter point to hash.
     * @return Hash of the parameter value identities.
     */
    [[nodiscard]] size_t operator()(const fiction::sidb::simulation::parameter_point& pp) const noexcept
    {
        size_t hash_value = 0;
        for (const auto& parameter : pp.get_parameters())
        {
            fiction::utils::stl::hash_combine(hash_value,
                                              fiction::sidb::simulation::detail::parameter_value_identity(parameter));
        }

        return phmap::phmap_mix<sizeof(size_t)>{}(hash_value);
    }
};

}  // namespace std

namespace fiction::sidb::simulation
{
/**
 * Possible sweep parameters for the operational domain computation.
 */
enum class sweep_parameter : uint8_t
{
    /**
     * The relative permittivity of the dielectric material.
     */
    EPSILON_R,
    /**
     * The Thomas-Fermi screening length.
     */
    LAMBDA_TF,
    /**
     * The energy transition level.
     */
    MU_MINUS
};
/**
 * A domain over the parameter points of a sweep. It stores the swept dimensions in addition to the values of the
 * generic `sidb::simulation::domain`. `logic::operational_domain` and `logic::critical_temperature_domain` derive from
 * it.
 *
 * @tparam MappedTypes Value types stored for each parameter point.
 */
template <typename... MappedTypes>
class parameter_domain : public domain<parameter_point, MappedTypes...>
{
  public:
    /**
     * Default constructor.
     */
    parameter_domain() = default;
    /**
     * Standard constructor.
     *
     * @param dims Dimensions.
     */
    explicit parameter_domain(const std::vector<sweep_parameter>& dims) : dimensions(dims) {}
    /**
     * Adds a dimension to sweep over. The first dimension is the x dimension, the second dimension is the y dimension,
     * etc.
     *
     * @param dim The dimension to add.
     */
    void add_dimension(const sweep_parameter& dim)
    {
        dimensions.push_back(dim);
    }
    /**
     * Returns a specific dimension by index.
     *
     * @param index The index of the dimension to return.
     * @return The dimension at the specified index.
     * @throws std::out_of_range if the index is out of range.
     */
    [[nodiscard]] const sweep_parameter& get_dimension(const std::size_t index) const
    {
        return dimensions.at(index);
    }
    /**
     * Returns the number of dimensions to sweep over.
     *
     * @return The number of dimensions to sweep over.
     */
    [[nodiscard]]
    std::size_t get_number_of_dimensions() const noexcept
    {
        return dimensions.size();
    }

  private:
    /**
     * The dimensions to sweep over, ordered by priority. The first dimension is the x dimension, the second dimension
     * is the y dimension, etc.
     */
    std::vector<sweep_parameter> dimensions;
};

}  // namespace fiction::sidb::simulation
