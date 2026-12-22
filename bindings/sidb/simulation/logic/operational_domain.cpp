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
 * @brief Python bindings for `fiction/technology/sidb/simulation/logic/operational_domain.hpp`.
 * @author Marcel Walter (marcelwa)
 * @author Jan Drewniok (Drewniok)
 * @author Willem Lambooy (wlambooy)
 */

#include "pyfiction/parameter_domain.hpp"

#include <fiction/technology/sidb/simulation/domain.hpp>
#include <fiction/technology/sidb/simulation/logic/is_operational.hpp>
#include <fiction/technology/sidb/simulation/logic/operational_domain.hpp>

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <optional>
#include <string>
#include <tuple>
#include <utility>
#include <vector>

#include <nanobind/nanobind.h>
#include <nanobind/ndarray.h>
#include <nanobind/stl/array.h>          // NOLINT(misc-include-cleaner)
#include <nanobind/stl/chrono.h>         // NOLINT(misc-include-cleaner)
#include <nanobind/stl/function.h>       // NOLINT(misc-include-cleaner)
#include <nanobind/stl/map.h>            // NOLINT(misc-include-cleaner)
#include <nanobind/stl/optional.h>       // NOLINT(misc-include-cleaner)
#include <nanobind/stl/pair.h>           // NOLINT(misc-include-cleaner)
#include <nanobind/stl/set.h>            // NOLINT(misc-include-cleaner)
#include <nanobind/stl/shared_ptr.h>     // NOLINT(misc-include-cleaner)
#include <nanobind/stl/string.h>         // NOLINT(misc-include-cleaner)
#include <nanobind/stl/string_view.h>    // NOLINT(misc-include-cleaner)
#include <nanobind/stl/tuple.h>          // NOLINT(misc-include-cleaner)
#include <nanobind/stl/unordered_map.h>  // NOLINT(misc-include-cleaner)
#include <nanobind/stl/unordered_set.h>  // NOLINT(misc-include-cleaner)
#include <nanobind/stl/vector.h>         // NOLINT(misc-include-cleaner)
#include <pyerrors.h>

namespace pyfiction
{

namespace detail
{

/**
 * Buffers behind the NumPy arrays of `operational_domain.to_numpy`. The operational flags are bytes because
 * `std::vector<bool>` has no contiguous storage.
 */
struct numpy_buffers
{
    /**
     * Row-major (points, dimensions) parameter values.
     */
    std::vector<double> coordinates;
    /**
     * One flag per point; 1 marks an operational point.
     */
    std::vector<std::uint8_t> operational;
};

/**
 * @brief Registers the operational domain algorithms on `sidb_layout`.
 *
 * @param m The module.
 */
inline void register_operational_domain_functions(nb::module_& m)
{
    namespace logic = fiction::sidb::simulation::logic;

    domain_algorithm_registrar<>::register_algorithm<>(m, "operational_domain_grid_search",
                                                       &logic::operational_domain_grid_search,
                                                       R"doc(Check the gate at every point of the parameter grid.

Provide at least one sweep dimension. The number of operational checks
is the product of the sample counts along all dimensions.)doc");
    domain_algorithm_registrar<>::register_algorithm<std::size_t>(
        m, "operational_domain_random_sampling", &logic::operational_domain_random_sampling,
        R"doc(Estimate the operational domain by sampling the grid at random.

Provide at least one sweep dimension. The number of distinct points
returned can be smaller than samples.)doc",
        R"doc(    samples: Maximum number of uniform random draws. Repeated points are
        evaluated once. Sampling stops when all points have been drawn.
)doc");
    domain_algorithm_registrar<>::register_algorithm<std::size_t>(
        m, "operational_domain_adaptive_sampling", &logic::operational_domain_adaptive_sampling,
        R"doc(Estimate the operational domain by adaptive sampling.

A budget covering the grid runs grid search directly. Otherwise, start with a
Latin hypercube design. In each round, favor points near operational samples
and keep the proposal farthest from its nearest sampled neighbor. Small
disconnected regions can be missed. Distance comparisons can grow quadratically
with the sample budget.)doc",
        R"doc(    samples: Maximum number of distinct grid points to evaluate.
)doc");
    domain_algorithm_registrar<>::register_algorithm<std::size_t>(
        m, "operational_domain_flood_fill", &logic::operational_domain_flood_fill,
        R"doc(Explore operational regions by flood fill from random seed points.

This search needs at least two dimensions. It includes every point in
each seeded operational region, its one-step non-operational border, and
the initial samples. Diagonal neighbors count. Unseeded regions can be missed.)doc",
        R"doc(    samples: Maximum number of uniform random draws for seed points.
        Duplicate draws are discarded. Sampling stops once the grid is covered.
)doc");
    domain_algorithm_registrar<>::register_algorithm<std::size_t>(
        m, "operational_domain_contour_tracing", &logic::operational_domain_contour_tracing,
        R"doc(Trace boundaries of operational regions found by random sampling.

This search needs at least two dimensions. It follows contours in two
dimensions and boundary surfaces in higher dimensions. Regions without
a seed can be missed. The search assumes regions have no holes. Inferred
interior points are omitted unless explicitly evaluated.)doc",
        R"doc(    samples: Maximum number of uniform random draws for seed points.
        Duplicate draws are discarded. Sampling stops once the grid is covered.
)doc");
}

}  // namespace detail

/**
 * @brief Binds operational domain helpers.
 * @param m Python module.
 */
void register_operational_domain(nb::module_& m)
{
    using fiction::sidb::simulation::logic::nearest_non_operational_sample;
    nb::class_<nearest_non_operational_sample>(
        m, "nearest_non_operational_sample", R"doc(A sampled non-operational point and its offset from the target.)doc")
        .def_ro("point", &nearest_non_operational_sample::point, R"doc(Sample coordinates in sweep order.)doc")
        .def_ro("displacement", &nearest_non_operational_sample::displacement,
                R"doc(Sample minus target on each axis in sweep order.)doc")
        .def_ro("distance", &nearest_non_operational_sample::distance,
                R"doc(Euclidean distance in the original numeric coordinates.)doc");

    nb::class_<fiction::sidb::simulation::logic::operational_domain> op_domain(
        m, "operational_domain", R"doc(Mapping from sampled parameter points to their operational status.

A gate must implement the specified outputs for all input patterns. With
n inputs, a point can require up to ``2**n`` ground-state simulations. The
FILTER_ONLY strategy estimates operation and can give false positives.)doc");
    op_domain.def(nb::init<>(), R"doc(Create an empty operational domain without dimensions.)doc")
        .def(nb::init<const std::vector<fiction::sidb::simulation::sweep_parameter>>(), nb::arg("dims"),
             R"doc(Create an empty operational domain with specified axes.

Args:
    dims: Sweep parameters in coordinate order.)doc")
        .def("add_dimension", &fiction::sidb::simulation::logic::operational_domain::add_dimension, nb::arg("dim"),
             R"doc(Append a sweep dimension in coordinate order, starting with x, then y.

Args:
    dim: Sweep parameter for the new axis.)doc")
        .def("get_dimension", &fiction::sidb::simulation::logic::operational_domain::get_dimension, nb::arg("index"),
             R"doc(Look up a sweep dimension by position.

Args:
    index: Zero-based position in sweep order.

Returns:
    The sweep parameter at this position.

Raises:
    IndexError: If index is at least the number of dimensions.)doc")
        .def("get_number_of_dimensions",
             &fiction::sidb::simulation::logic::operational_domain::get_number_of_dimensions,
             R"doc(Return the number of sweep dimensions.)doc")
        .def(
            "sample_status_grid",
            [](const fiction::sidb::simulation::logic::operational_domain& self, const std::vector<double>& x,
               const std::vector<double>& y, const std::vector<double>& fixed_coordinates)
            {
                using fiction::sidb::simulation::logic::operational_status;

                const auto             grid = self.sample_status_grid(x, y, fixed_coordinates);
                std::vector<nb::bytes> rows{};
                rows.reserve(grid.size());
                std::string bytes(x.size(), '\0');
                for (const auto& row : grid)
                {
                    std::ranges::transform(
                        row, bytes.begin(),
                        [](const auto status)
                        {
                            return status ? static_cast<char>(1 + (*status == operational_status::OPERATIONAL)) : '\0';
                        });
                    rows.emplace_back(bytes.data(), bytes.size());
                }
                return rows;
            },
            nb::arg("x"), nb::arg("y"), nb::arg("fixed_coordinates") = std::vector<double>{},
            R"doc(Look up a rectangular slice of the sampled domain.

Args:
    x: Coordinates on the first axis.
    y: Coordinates on the second axis.
    fixed_coordinates: One coordinate per remaining axis in sweep order.

Returns:
    One row of bytes per y coordinate, with columns in x order. Values are
    0 for unsampled, 1 for non-operational and 2 for operational.

Raises:
    ValueError: The axes do not match the domain dimensions.)doc")
        .def("nearest_non_operational", &fiction::sidb::simulation::logic::operational_domain::nearest_non_operational,
             nb::arg("target"), R"doc(Find the sampled failure nearest to a target by Euclidean distance.

Args:
    target: Finite coordinates in sweep order, possibly off the sampled grid.

Returns:
    The nearest non-operational sample or None if none exists. Ties select
    the lexicographically smallest point in sweep order.

Raises:
    ValueError: A target or sample lacks one finite coordinate per dimension.
    OverflowError: The nearest distance exceeds the range of a double.)doc")

        // Pythonic interface functions
        .def(
            "__getitem__",
            [](const fiction::sidb::simulation::logic::operational_domain& self,
               const fiction::sidb::simulation::parameter_point&           key)
            {
                const auto val = self.contains(key);
                if (!val.has_value())
                {
                    throw nb::key_error("Key not found");
                }

                return std::get<0>(val.value());
            },
            R"doc(Look up the operational status of a sample.

Args:
    arg: Parameter point to look up.

Returns:
    The operational status stored for this point.

Raises:
    KeyError: If the point has no stored sample.)doc")
        .def(
            "__setitem__",
            [](fiction::sidb::simulation::logic::operational_domain&       self,
               const fiction::sidb::simulation::parameter_point&           key,
               const fiction::sidb::simulation::logic::operational_status& value) { self.add_value(key, {value}); },
            R"doc(Insert an operational status, preserving any existing value at the same point.

Args:
    arg0: Parameter point to record.
    arg1: Operational status to store.)doc");

    detail::register_domain_keys(op_domain);

    op_domain
        .def(
            "values",
            [](const fiction::sidb::simulation::logic::operational_domain& self)
            {
                std::vector<fiction::sidb::simulation::logic::operational_status> values{};
                values.reserve(self.size());
                self.for_each([&values](const auto&, const auto& value) { values.push_back(std::get<0>(value)); });
                return values;
            },
            nb::call_guard<nb::gil_scoped_release>(), R"doc(Return a list of the stored operational statuses.)doc")
        .def(
            "items",
            [](const fiction::sidb::simulation::logic::operational_domain& self)
            {
                std::vector<std::pair<fiction::sidb::simulation::parameter_point,
                                      fiction::sidb::simulation::logic::operational_status>>
                    items{};
                items.reserve(self.size());
                self.for_each([&items](const auto& key, const auto& value)
                              { items.emplace_back(key, std::get<0>(value)); });
                return items;
            },
            nb::call_guard<nb::gil_scoped_release>(),
            R"doc(Return a list of (parameter point, operational status) pairs.)doc")
        .def(
            "to_numpy",
            [](const fiction::sidb::simulation::logic::operational_domain& self)
            {
                try
                {
                    static_cast<void>(nb::module_::import_("numpy"));
                }
                catch (const nb::python_error& error)
                {
                    if (error.matches(PyExc_ModuleNotFoundError) && error.value().attr("name").equal(nb::str("numpy")))
                    {
                        throw nb::import_error("operational_domain.to_numpy() requires NumPy; install it with "
                                               "uv add 'mnt-pyfiction[plot]'");
                    }
                    throw;
                }

                using fiction::sidb::simulation::logic::operational_status;

                const auto capacity   = self.size();
                const auto dimensions = self.get_number_of_dimensions();

                auto buffers = std::make_unique<detail::numpy_buffers>();
                buffers->coordinates.reserve(capacity * dimensions);
                buffers->operational.reserve(capacity);

                self.for_each(
                    [&buffers, dimensions](const auto& key, const auto& value)
                    {
                        const auto& parameters = key.get_parameters();
                        if (parameters.size() != dimensions)
                        {
                            throw nb::value_error("point dimensions must match the operational domain");
                        }
                        buffers->coordinates.insert(buffers->coordinates.end(), parameters.begin(), parameters.end());
                        buffers->operational.push_back(std::get<0>(value) == operational_status::OPERATIONAL);
                    });

                /** @brief Buffer address retained by both returned arrays. */
                auto* const       data = buffers.get();
                const nb::capsule owner{data, [](void* p) noexcept
                                        {
                                            // the capsule is the owner and runs this when the last array dies
                                            // NOLINTNEXTLINE(cppcoreguidelines-owning-memory)
                                            delete static_cast<detail::numpy_buffers*>(p);
                                        }};

                std::ignore = buffers.release();

                const auto points = data->operational.size();
                return std::make_tuple(
                    nb::ndarray<nb::numpy, double, nb::ndim<2>>{data->coordinates.data(), {points, dimensions}, owner},
                    nb::ndarray<nb::numpy, bool, nb::ndim<1>>{data->operational.data(), {points}, owner});
            },
            R"doc(Return a NumPy snapshot of the sampled domain.

Returns:
    A float64 array of shape (points, dimensions) in sweep order and a
    boolean array of length points that is True for operational samples.
    Row order is unspecified.

Raises:
    ImportError: NumPy cannot be imported. Install mnt-pyfiction[plot].
    ValueError: A point does not match the domain dimension count.)doc");

    nb::class_<fiction::sidb::simulation::logic::operational_domain_value_range>(
        m, "operational_domain_value_range", R"doc(Bounds and spacing for one sweep dimension.

The bounds and step are dimensionless for EPSILON_R, in nm for LAMBDA_TF,
and in eV for MU_MINUS. Domain searches raise ValueError if two generated
coordinates occupy the same parameter_point cell of width 1e-6.)doc")
        .def(nb::init<fiction::sidb::simulation::sweep_parameter>(), nb::arg("dimension"),
             R"doc(Create a range from 1.0 to 10.0 in steps of 0.1.

Args:
    dimension: Physical parameter to vary.)doc")
        .def(nb::init<fiction::sidb::simulation::sweep_parameter, double, double, double>(), nb::arg("dimension"),
             nb::arg("min"), nb::arg("max"), nb::arg("step"),
             R"doc(Configure an evenly spaced sweep range.

The sweep checks the bounds and step when it builds the grid.

Args:
    dimension: Physical parameter to vary.
    min: Finite lower bound.
    max: Finite upper bound at least as large as min.
    step: Positive, finite spacing between consecutive samples.)doc")
        .def_rw("dimension", &fiction::sidb::simulation::logic::operational_domain_value_range::dimension,
                R"doc(Physical parameter varied along this axis.)doc")
        .def_rw("min", &fiction::sidb::simulation::logic::operational_domain_value_range::min,
                R"doc(First value in the sweep, 1.0 by default.)doc")
        .def_rw("max", &fiction::sidb::simulation::logic::operational_domain_value_range::max,
                R"doc(Upper bound for the sweep, 10.0 by default. The last sample may fall below it.)doc")
        .def_rw("step", &fiction::sidb::simulation::logic::operational_domain_value_range::step,
                R"doc(Spacing between consecutive samples, 0.1 by default.)doc");

    nb::class_<fiction::sidb::simulation::logic::operational_domain_stats>(
        m, "operational_domain_stats", R"doc(Runtime, simulation counts, and grid coverage from a domain search.)doc")
        .def(nb::init<>(), R"doc(Initialize the runtime and all counters to zero.)doc")
        .def_ro("time_total", &fiction::sidb::simulation::logic::operational_domain_stats::time_total,
                R"doc(Total search time as a datetime.timedelta. Use total_seconds() for seconds.)doc")
        .def_ro("num_simulator_invocations",
                &fiction::sidb::simulation::logic::operational_domain_stats::num_simulator_invocations,
                R"doc(Number of simulator calls for operational checks and critical temperatures.)doc")
        .def_ro("num_evaluated_parameter_combinations",
                &fiction::sidb::simulation::logic::operational_domain_stats::num_evaluated_parameter_combinations,
                R"doc(Number of parameter combinations evaluated.)doc")
        .def_ro("num_operational_parameter_combinations",
                &fiction::sidb::simulation::logic::operational_domain_stats::num_operational_parameter_combinations,
                R"doc(Number of evaluated points at which the gate is operational.)doc")
        .def_ro("num_non_operational_parameter_combinations",
                &fiction::sidb::simulation::logic::operational_domain_stats::num_non_operational_parameter_combinations,
                R"doc(Number of evaluated points at which the gate is non-operational.)doc")
        .def_ro("num_total_parameter_points",
                &fiction::sidb::simulation::logic::operational_domain_stats::num_total_parameter_points,
                R"doc(Number of points in the full grid, including unevaluated points.)doc");

    detail::register_operational_domain_functions(m);
}

}  // namespace pyfiction
