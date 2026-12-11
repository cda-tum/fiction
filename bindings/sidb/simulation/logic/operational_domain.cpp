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

#include "pyfiction/documentation.hpp"
#include "pyfiction/operational_parameters.hpp"
#include "pyfiction/parameter_domain.hpp"

#include <fiction/technology/sidb/layout.hpp>
#include <fiction/technology/sidb/simulation/logic/is_operational.hpp>
#include <fiction/technology/sidb/simulation/logic/operational_domain.hpp>

#include <fmt/format.h>
#include <kitty/dynamic_truth_table.hpp>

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
#include <nanobind/operators.h>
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

/**
 * @brief Namespace alias for nanobind.
 */
namespace nb = nanobind;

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

    domain_algorithm_registrar<>::register_algorithm<>(
        m, "operational_domain_grid_search", &logic::operational_domain_grid_search,
        PYFICTION_DOMAIN_DOC("Compute the operational domain by exhaustively sweeping every parameter combination.", "",
                             ""));
    domain_algorithm_registrar<>::register_algorithm<std::size_t>(
        m, "operational_domain_random_sampling", &logic::operational_domain_random_sampling,
        PYFICTION_DOMAIN_DOC("Compute the operational domain by randomly sampling parameter combinations.", "",
                             PYFICTION_DOMAIN_SEED_DOC));
    domain_algorithm_registrar<>::register_algorithm<std::size_t>(
        m, "operational_domain_adaptive_sampling", &logic::operational_domain_adaptive_sampling,
        PYFICTION_DOMAIN_DOC(
            "Compute the operational domain by adaptive random sampling that concentrates samples around operational "
            "points.\n"
            "A Latin hypercube design covers the range first. Later samples are Gaussian steps around operational "
            "samples,\n"
            "mixed with 10 % uniform draws, and each is the best of eight candidates by distance to all previous "
            "samples, so\n"
            "well-sampled regions receive fewer new samples. Evaluates up to `samples` distinct grid points.",
            "", PYFICTION_DOMAIN_SEED_DOC));
    domain_algorithm_registrar<>::register_algorithm<std::size_t>(
        m, "operational_domain_flood_fill", &logic::operational_domain_flood_fill,
        PYFICTION_DOMAIN_DOC("Compute the operational domain by expanding from sampled operational points.", "",
                             PYFICTION_DOMAIN_SEED_DOC));
    domain_algorithm_registrar<>::register_algorithm<std::size_t>(
        m, "operational_domain_contour_tracing", &logic::operational_domain_contour_tracing,
        PYFICTION_DOMAIN_DOC("Compute the operational domain by tracing operational boundaries.", "",
                             PYFICTION_DOMAIN_SEED_DOC));
}

}  // namespace detail

/**
 * @brief Binds operational domain helpers.
 * @param m Python module.
 */
void register_operational_domain(nb::module_& m)
{
    // Keep the GIL for domain lookups and Python conversion; native domain scans release it.
    nb::class_<fiction::sidb::simulation::parameter_point>(m, "parameter_point",
                                                           DOC(fiction_sidb_simulation_logic_parameter_point))
        .def(nb::init<>(), DOC(fiction_sidb_simulation_logic_parameter_point_parameter_point))
        .def(nb::init<const std::vector<double>>(), nb::arg("values"),
             DOC(fiction_sidb_simulation_logic_parameter_point_parameter_point_2))
        .def("get_parameters", &fiction::sidb::simulation::parameter_point::get_parameters,
             DOC(fiction_sidb_simulation_logic_parameter_point_get_parameters))

        // NOLINTBEGIN(misc-redundant-expression)
        .def(nb::self == nb::self, nb::arg("other"), DOC(fiction_sidb_simulation_logic_parameter_point_operator_eq))
        // C++20 derives `operator!=` from `operator==`, so inequality needs an explicit binding docstring.
        .def(nb::self != nb::self, nb::arg("other"),
             "Inequality operator. Returns the negation of equality.\n\n"
             ":param other: Other parameter point to compare with.\n"
             ":return: ``True`` iff the parameter points are not equal.")
        // NOLINTEND(misc-redundant-expression)

        .def(
            "__hash__", [](const fiction::sidb::simulation::parameter_point& self)
            { return std::hash<fiction::sidb::simulation::parameter_point>{}(self); },
            "Returns a hash value of the parameter point.")
        .def(
            "__str__", [](const fiction::sidb::simulation::parameter_point& self)
            { return fmt::format("{}", self.get_parameters()); },
            "Returns a string representation of the parameter point.")
        .def(
            "__getitem__",
            [](const fiction::sidb::simulation::parameter_point& self, const std::size_t index)
            {
                const auto& parameters = self.get_parameters();
                if (index >= parameters.size())
                {
                    throw nb::index_error("parameter index out of range");
                }
                return parameters[index];
            },
            "Returns the value of the parameter at the given index. Raises `IndexError` if the index is out of range.")

        ;

    nb::enum_<fiction::sidb::simulation::sweep_parameter>(m, "sweep_parameter",
                                                          DOC(fiction_sidb_simulation_logic_sweep_parameter))
        .value("EPSILON_R", fiction::sidb::simulation::sweep_parameter::EPSILON_R,
               DOC(fiction_sidb_simulation_logic_sweep_parameter_EPSILON_R))
        .value("LAMBDA_TF", fiction::sidb::simulation::sweep_parameter::LAMBDA_TF,
               DOC(fiction_sidb_simulation_logic_sweep_parameter_LAMBDA_TF))
        .value("MU_MINUS", fiction::sidb::simulation::sweep_parameter::MU_MINUS,
               DOC(fiction_sidb_simulation_logic_sweep_parameter_MU_MINUS))

        ;

    using fiction::sidb::simulation::logic::nearest_non_operational_sample;
    nb::class_<nearest_non_operational_sample>(m, "nearest_non_operational_sample",
                                               DOC(fiction_sidb_simulation_logic_nearest_non_operational_sample))
        .def_ro("point", &nearest_non_operational_sample::point,
                DOC(fiction_sidb_simulation_logic_nearest_non_operational_sample_point))
        .def_ro("displacement", &nearest_non_operational_sample::displacement,
                DOC(fiction_sidb_simulation_logic_nearest_non_operational_sample_displacement))
        .def_ro("distance", &nearest_non_operational_sample::distance,
                DOC(fiction_sidb_simulation_logic_nearest_non_operational_sample_distance));

    nb::class_<fiction::sidb::simulation::logic::operational_domain> op_domain{
        m, "operational_domain", DOC(fiction_sidb_simulation_logic_operational_domain)};
    op_domain.def(nb::init<>(), DOC(fiction_sidb_simulation_logic_operational_domain_operational_domain))
        .def(nb::init<const std::vector<fiction::sidb::simulation::sweep_parameter>>(), nb::arg("dims"),
             DOC(fiction_sidb_simulation_logic_operational_domain_operational_domain_2))
        .def("add_dimension", &fiction::sidb::simulation::logic::operational_domain::add_dimension, nb::arg("dim"),
             DOC(fiction_sidb_simulation_logic_operational_domain_add_dimension))
        .def("get_dimension", &fiction::sidb::simulation::logic::operational_domain::get_dimension, nb::arg("index"),
             DOC(fiction_sidb_simulation_logic_operational_domain_get_dimension))
        .def("get_number_of_dimensions",
             &fiction::sidb::simulation::logic::operational_domain::get_number_of_dimensions,
             DOC(fiction_sidb_simulation_logic_operational_domain_get_number_of_dimensions))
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
            "Return a row of bytes per y coordinate in input order. Columns follow x order. "
            "Values are 0 for unsampled, 1 for non-operational, and 2 for operational. "
            "Supply one fixed coordinate per remaining sweep dimension, in sweep order. "
            "A dimension mismatch raises ValueError.")
        .def("nearest_non_operational", &fiction::sidb::simulation::logic::operational_domain::nearest_non_operational,
             nb::arg("target"), DOC(fiction_sidb_simulation_logic_operational_domain_nearest_non_operational))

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
            "Returns the operational status stored for the given parameter point, raising a KeyError if it does "
            "not exist.")
        .def(
            "__setitem__",
            [](fiction::sidb::simulation::logic::operational_domain&       self,
               const fiction::sidb::simulation::parameter_point&           key,
               const fiction::sidb::simulation::logic::operational_status& value) { self.add_value(key, {value}); },
            "Sets the operational status stored for the given parameter point.");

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
            nb::call_guard<nb::gil_scoped_release>())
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
            nb::call_guard<nb::gil_scoped_release>())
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
            "Returns the domain as NumPy arrays: a float64 array of shape (points, dimensions) holding the sampled "
            "parameter values in dimension order, and a boolean array of length points that is True where the "
            "point is operational. Point order is unspecified. Requires NumPy; install it with "
            "uv add 'mnt-pyfiction[plot]'.\n\n"
            "Raises:\n"
            "    ImportError: NumPy is not installed or cannot be imported.\n"
            "    ValueError: A point does not match the domain dimension count.")

        ;

    nb::class_<fiction::sidb::simulation::logic::operational_domain_value_range>(
        m, "operational_domain_value_range", DOC(fiction_sidb_simulation_logic_operational_domain_value_range))
        .def(nb::init<fiction::sidb::simulation::sweep_parameter>(), nb::arg("dimension"))
        .def(nb::init<fiction::sidb::simulation::sweep_parameter, double, double, double>(), nb::arg("dimension"),
             nb::arg("min"), nb::arg("max"), nb::arg("step"))
        .def_rw("dimension", &fiction::sidb::simulation::logic::operational_domain_value_range::dimension,
                DOC(fiction_sidb_simulation_logic_operational_domain_value_range_dimension))
        .def_rw("min", &fiction::sidb::simulation::logic::operational_domain_value_range::min,
                DOC(fiction_sidb_simulation_logic_operational_domain_value_range_min))
        .def_rw("max", &fiction::sidb::simulation::logic::operational_domain_value_range::max,
                DOC(fiction_sidb_simulation_logic_operational_domain_value_range_max))
        .def_rw("step", &fiction::sidb::simulation::logic::operational_domain_value_range::step,
                DOC(fiction_sidb_simulation_logic_operational_domain_value_range_step))

        ;

    nb::class_<fiction::sidb::simulation::logic::operational_domain_stats>(
        m, "operational_domain_stats", DOC(fiction_sidb_simulation_logic_operational_domain_stats))
        .def(nb::init<>(), "Default constructor.")
        .def_ro("time_total", &fiction::sidb::simulation::logic::operational_domain_stats::time_total,
                DOC(fiction_sidb_simulation_logic_operational_domain_stats_time_total))
        .def_ro("num_simulator_invocations",
                &fiction::sidb::simulation::logic::operational_domain_stats::num_simulator_invocations,
                DOC(fiction_sidb_simulation_logic_operational_domain_stats_num_simulator_invocations))
        .def_ro("num_evaluated_parameter_combinations",
                &fiction::sidb::simulation::logic::operational_domain_stats::num_evaluated_parameter_combinations,
                DOC(fiction_sidb_simulation_logic_operational_domain_stats_num_evaluated_parameter_combinations))
        .def_ro("num_operational_parameter_combinations",
                &fiction::sidb::simulation::logic::operational_domain_stats::num_operational_parameter_combinations,
                DOC(fiction_sidb_simulation_logic_operational_domain_stats_num_operational_parameter_combinations))
        .def_ro("num_non_operational_parameter_combinations",
                &fiction::sidb::simulation::logic::operational_domain_stats::num_non_operational_parameter_combinations,
                DOC(fiction_sidb_simulation_logic_operational_domain_stats_num_non_operational_parameter_combinations))
        .def_ro("num_total_parameter_points",
                &fiction::sidb::simulation::logic::operational_domain_stats::num_total_parameter_points,
                DOC(fiction_sidb_simulation_logic_operational_domain_stats_num_total_parameter_points))

        ;

    // NOTE be careful with the order of the following calls! Python will resolve the first matching overload!

    detail::register_operational_domain_functions(m);
}

}  // namespace pyfiction
