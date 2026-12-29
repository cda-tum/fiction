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
 * @brief Python bindings for `fiction/technology/sidb/simulation/logic/critical_temperature_domain.hpp`.
 * @author Marcel Walter (marcelwa)
 * @author Jan Drewniok (Drewniok)
 * @author Willem Lambooy (wlambooy)
 */

#include "pyfiction/domain_numpy.hpp"
#include "pyfiction/parameter_domain.hpp"

#include <fiction/technology/sidb/simulation/domain.hpp>
#include <fiction/technology/sidb/simulation/logic/critical_temperature_domain.hpp>
#include <fiction/technology/sidb/simulation/logic/is_operational.hpp>

#include <cstddef>
#include <tuple>
#include <utility>
#include <vector>

#include <nanobind/nanobind.h>
#include <nanobind/stl/function.h>  // NOLINT(misc-include-cleaner)
#include <nanobind/stl/optional.h>  // NOLINT(misc-include-cleaner)
#include <nanobind/stl/pair.h>      // NOLINT(misc-include-cleaner)
#include <nanobind/stl/tuple.h>     // NOLINT(misc-include-cleaner)
#include <nanobind/stl/vector.h>    // NOLINT(misc-include-cleaner)

namespace pyfiction
{

namespace detail
{

/**
 * @brief Registers the critical temperature domain algorithms on `sidb_layout`.
 *
 * @param m The module.
 */
inline void register_critical_temperature_domain_functions(nb::module_& m)
{
    namespace logic = fiction::sidb::simulation::logic;

    domain_algorithm_registrar<double>::register_algorithm<>(
        m, "critical_temperature_domain_grid_search", &logic::critical_temperature_domain_grid_search,
        R"doc(Compute critical temperatures across the entire parameter grid.

Provide at least one sweep dimension.)doc");
    domain_algorithm_registrar<double>::register_algorithm<std::size_t>(
        m, "critical_temperature_domain_random_sampling", &logic::critical_temperature_domain_random_sampling,
        R"doc(Compute critical temperatures at randomly sampled grid points.

Provide at least one sweep dimension.)doc",
        R"doc(    samples: Maximum number of uniform random draws. Repeated points are
        evaluated once. Sampling stops when all points have been drawn.
)doc");
    domain_algorithm_registrar<double>::register_algorithm<std::size_t>(
        m, "critical_temperature_domain_adaptive_sampling", &logic::critical_temperature_domain_adaptive_sampling,
        R"doc(Compute critical temperatures at adaptively sampled points.

A budget covering the grid runs grid search directly. Otherwise, start with a
Latin hypercube design. In each round, favor points near operational samples
and keep the proposal farthest from its nearest sampled neighbor. Small
disconnected regions can be missed. Distance comparisons can grow quadratically
with the sample budget.)doc",
        R"doc(    samples: Maximum number of distinct grid points to evaluate.
)doc");
    domain_algorithm_registrar<double>::register_algorithm<std::size_t>(
        m, "critical_temperature_domain_flood_fill", &logic::critical_temperature_domain_flood_fill,
        R"doc(Compute critical temperatures while flooding connected operational regions.

Flood fill needs at least two dimensions and explores all neighbors,
including diagonals, of each operational point. It includes a one-step
border and can miss regions without an operational seed.)doc",
        R"doc(    samples: Maximum number of uniform random draws for seed points.
        Duplicate draws are discarded. Sampling stops once the grid is covered.
)doc");
    domain_algorithm_registrar<double>::register_algorithm<std::size_t>(
        m, "critical_temperature_domain_contour_tracing", &logic::critical_temperature_domain_contour_tracing,
        R"doc(Compute critical temperatures while tracing operational boundaries.

At least two dimensions are required. The search follows contours in two
dimensions and boundary surfaces in higher dimensions. It can miss unseeded
regions and assumes regions have no holes. Only evaluated points are returned.)doc",
        R"doc(    samples: Maximum number of uniform random draws for seed points.
        Duplicate draws are discarded. Sampling stops once the grid is covered.
)doc");
}

}  // namespace detail

/**
 * @brief Binds the critical temperature domain and its algorithms.
 * @param m Python module.
 */
void register_critical_temperature_domain(nb::module_& m)
{
    nb::class_<fiction::sidb::simulation::logic::critical_temperature_domain> ct_domain(
        m, "critical_temperature_domain",
        R"doc(Map parameter points to (operational status, critical temperature in K) tuples.

Use the map to compare how changes in the physical parameters affect
the layout's critical temperature, as described in "The Operational Domain
Explorer" by Walter, Drewniok, and Wille (IEEE-NANO 2025).)doc");
    ct_domain.def(nb::init<>(), R"doc(Create an empty critical temperature domain without dimensions.)doc")
        .def(nb::init<const std::vector<fiction::sidb::simulation::sweep_parameter>>(), nb::arg("dims"),
             R"doc(Create an empty critical temperature domain with specified axes.

Args:
    dims: Sweep parameters in coordinate order.)doc")
        .def("get_dimension", &fiction::sidb::simulation::logic::critical_temperature_domain::get_dimension,
             nb::arg("index"), R"doc(Look up a sweep dimension by position.

Args:
    index: Zero-based position in sweep order.

Returns:
    The sweep parameter at this position.

Raises:
    IndexError: If index is at least the number of dimensions.)doc")
        .def("get_number_of_dimensions",
             &fiction::sidb::simulation::logic::critical_temperature_domain::get_number_of_dimensions,
             R"doc(Return the number of sweep dimensions.)doc")
        .def("minimum_ct", &fiction::sidb::simulation::logic::critical_temperature_domain::minimum_ct,
             nb::call_guard<nb::gil_scoped_release>(),
             R"doc(Return the lowest temperature in K among operational points, or math.inf if there are none.)doc")
        .def("maximum_ct", &fiction::sidb::simulation::logic::critical_temperature_domain::maximum_ct,
             nb::call_guard<nb::gil_scoped_release>(),
             R"doc(Return the highest temperature in K among operational points, or 0.0 if there are none.)doc")

        // Pythonic interface functions
        .def(
            "__getitem__",
            [](const fiction::sidb::simulation::logic::critical_temperature_domain& self,
               const fiction::sidb::simulation::parameter_point&                    key)
            {
                const auto val = self.contains(key);
                if (!val.has_value())
                {
                    throw nb::key_error("Key not found");
                }
                return val.value();
            },
            R"doc(Look up a temperature sample.

Args:
    arg: Parameter point to look up.

Returns:
    A tuple of operational status and critical temperature in K.

Raises:
    KeyError: If the point has no stored sample.)doc")
        .def(
            "__setitem__",
            [](fiction::sidb::simulation::logic::critical_temperature_domain&                  self,
               const fiction::sidb::simulation::parameter_point&                               key,
               const std::tuple<fiction::sidb::simulation::logic::operational_status, double>& value)
            { self.add_value(key, value); },
            R"doc(Insert a temperature sample, preserving any existing value at the same point.

Args:
    arg0: Parameter point to record.
    arg1: Tuple of operational status and critical temperature in K.)doc");

    detail::register_domain_keys(ct_domain);

    ct_domain
        .def(
            "values",
            [](const fiction::sidb::simulation::logic::critical_temperature_domain& self)
            {
                std::vector<std::tuple<fiction::sidb::simulation::logic::operational_status, double>> values{};
                values.reserve(self.size());
                self.for_each([&values](const auto&, const auto& value) { values.push_back(value); });
                return values;
            },
            nb::call_guard<nb::gil_scoped_release>(),
            R"doc(Return a list of (operational status, critical temperature in K) tuples.)doc")
        .def(
            "items",
            [](const fiction::sidb::simulation::logic::critical_temperature_domain& self)
            {
                std::vector<std::pair<fiction::sidb::simulation::parameter_point,
                                      std::tuple<fiction::sidb::simulation::logic::operational_status, double>>>
                    items{};
                items.reserve(self.size());
                self.for_each([&items](const auto& key, const auto& value) { items.emplace_back(key, value); });
                return items;
            },
            nb::call_guard<nb::gil_scoped_release>(),
            R"doc(Return a list of (point, (operational status, critical temperature in K)) pairs.)doc")
        .def("to_numpy", &detail::domain_to_numpy<fiction::sidb::simulation::logic::critical_temperature_domain>,
             R"doc(Return a NumPy snapshot of the sampled domain.

Returns:
    A float64 array of shape (points, dimensions) in sweep order, a Boolean
    array of operational flags and a float64 array of temperatures in K.
    The last two arrays have shape (points,). All three arrays use the same
    unspecified point order and outlive the domain.

Raises:
    ImportError: NumPy cannot be imported. Install mnt-pyfiction[plot].
    ValueError: A point does not match the domain dimension count.)doc");

    detail::register_critical_temperature_domain_functions(m);
}

}  // namespace pyfiction
