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
 * @brief NumPy snapshots of sampled SiDB domains.
 */

#pragma once

#include <fiction/technology/sidb/simulation/defects/defect_influence.hpp>
#include <fiction/technology/sidb/simulation/logic/critical_temperature_domain.hpp>
#include <fiction/technology/sidb/simulation/logic/is_operational.hpp>

#include <cstddef>
#include <cstdint>
#include <memory>
#include <tuple>
#include <type_traits>
#include <vector>

#include <nanobind/nanobind.h>
#include <nanobind/ndarray.h>
#include <nanobind/stl/tuple.h>  // NOLINT(misc-include-cleaner)
#include <pyerrors.h>

namespace pyfiction::detail
{

namespace nb = nanobind;

/**
 * @brief Shared storage for NumPy domain export. The status flags are bytes because
 * `std::vector<bool>` has no contiguous storage.
 *
 * @tparam Coordinate Physical parameter or signed lattice coordinate.
 */
template <typename Coordinate>
struct numpy_buffers
{
    /**
     * Row-major (points, dimensions) parameter values.
     */
    std::vector<Coordinate> coordinates;
    /**
     * One flag per point; 1 marks an operational point or influential site.
     */
    std::vector<std::uint8_t> flags;
    /** @brief Stored temperatures in kelvin, empty for an ordinary domain. */
    std::vector<double> temperatures;
};

/**
 * @brief Copies sampled values in a single traversal so every array uses the same point order.
 *
 * @tparam Domain Operational, critical temperature or defect influence domain.
 * @param self Domain to snapshot.
 * @return Sample coordinates and status flags, followed by kelvin values for a critical temperature domain.
 * @throws nb::import_error If NumPy is missing.
 * @throws nb::value_error If the coordinate count differs from the declared dimension count.
 */
template <typename Domain>
[[nodiscard]] auto domain_to_numpy(const Domain& self)
{
    constexpr bool is_defect = std::is_same_v<Domain, fiction::sidb::simulation::defects::defect_influence_domain>;
    using coordinate         = std::conditional_t<is_defect, std::int32_t, double>;
    constexpr bool has_temperature =
        std::is_same_v<Domain, fiction::sidb::simulation::logic::critical_temperature_domain>;
    try
    {
        static_cast<void>(nb::module_::import_("numpy"));
    }
    catch (const nb::python_error& error)
    {
        if (error.matches(PyExc_ModuleNotFoundError) && error.value().attr("name").equal(nb::str("numpy")))
        {
            throw nb::import_error("to_numpy() requires NumPy; install it with "
                                   "uv add 'mnt-pyfiction[plot]'");
        }
        throw;
    }

    const auto capacity   = self.size();
    const auto dimensions = [&self]()
    {
        if constexpr (is_defect)
        {
            return std::size_t{3};
        }
        else
        {
            return self.get_number_of_dimensions();
        }
    }();

    auto buffers = std::make_unique<numpy_buffers<coordinate>>();
    buffers->coordinates.reserve(capacity * dimensions);
    buffers->flags.reserve(capacity);
    if constexpr (has_temperature)
    {
        buffers->temperatures.reserve(capacity);
    }

    self.for_each(
        [&buffers, dimensions](const auto& key, const auto& value)
        {
            if constexpr (is_defect)
            {
                buffers->coordinates.insert(buffers->coordinates.end(), {key.x, key.y, key.z});
                buffers->flags.push_back(std::get<0>(value) ==
                                         fiction::sidb::simulation::defects::defect_influence_status::INFLUENTIAL);
            }
            else
            {
                const auto& parameters = key.get_parameters();
                if (parameters.size() != dimensions)
                {
                    throw nb::value_error("point dimensions must match the operational domain");
                }
                buffers->coordinates.insert(buffers->coordinates.end(), parameters.begin(), parameters.end());
                buffers->flags.push_back(std::get<0>(value) ==
                                         fiction::sidb::simulation::logic::operational_status::OPERATIONAL);
                if constexpr (has_temperature)
                {
                    buffers->temperatures.push_back(std::get<1>(value));
                }
            }
        });

    /** @brief Buffer address retained by all returned arrays. */
    auto* const       data = buffers.get();
    const nb::capsule owner{data, [](void* p) noexcept
                            {
                                // the capsule is the owner and runs this when the last array dies
                                // NOLINTNEXTLINE(cppcoreguidelines-owning-memory)
                                delete static_cast<numpy_buffers<coordinate>*>(p);
                            }};

    std::ignore = buffers.release();

    const auto                                            points = data->flags.size();
    const nb::ndarray<nb::numpy, coordinate, nb::ndim<2>> coordinates{data->coordinates.data(),
                                                                      {points, dimensions},
                                                                      owner};
    const nb::ndarray<nb::numpy, bool, nb::ndim<1>>       flags{data->flags.data(), {points}, owner};
    if constexpr (has_temperature)
    {
        return std::make_tuple(coordinates, flags,
                               nb::ndarray<nb::numpy, double, nb::ndim<1>>{data->temperatures.data(), {points}, owner});
    }
    else
    {
        return std::make_tuple(coordinates, flags);
    }
}

}  // namespace pyfiction::detail
