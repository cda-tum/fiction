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

#include "pyfiction/documentation.hpp"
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

// NOLINTBEGIN(cppcoreguidelines-macro-usage)

/**
 * @brief Documentation of the critical temperature arguments of the critical temperature domain algorithms.
 */
#define PYFICTION_CT_DOMAIN_ARGS_DOC                                                                   \
    "    confidence_level: Required probability of a correct gate output, strictly between 0 and 1.\n" \
    "    max_temperature: Maximum temperature examined in K.\n"

// NOLINTEND(cppcoreguidelines-macro-usage)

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
        PYFICTION_DOMAIN_DOC(
            "Compute the critical-temperature domain by exhaustively sweeping every parameter combination.", "",
            PYFICTION_CT_DOMAIN_ARGS_DOC));
    domain_algorithm_registrar<double>::register_algorithm<std::size_t>(
        m, "critical_temperature_domain_random_sampling", &logic::critical_temperature_domain_random_sampling,
        PYFICTION_DOMAIN_DOC("Compute the critical-temperature domain by randomly sampling parameter combinations.", "",
                             PYFICTION_DOMAIN_SEED_DOC PYFICTION_CT_DOMAIN_ARGS_DOC));
    domain_algorithm_registrar<double>::register_algorithm<std::size_t>(
        m, "critical_temperature_domain_adaptive_sampling", &logic::critical_temperature_domain_adaptive_sampling,
        PYFICTION_DOMAIN_DOC("Compute a partial critical-temperature domain by adaptive random sampling.\n"
                             "Samples are chosen as in operational_domain_adaptive_sampling: denser around\n"
                             "operational samples than uniform sampling with the same budget. Evaluates up to\n"
                             "`samples` distinct grid points and computes the critical temperature of each\n"
                             "operational one.",
                             "", PYFICTION_DOMAIN_SEED_DOC PYFICTION_CT_DOMAIN_ARGS_DOC));
    domain_algorithm_registrar<double>::register_algorithm<std::size_t>(
        m, "critical_temperature_domain_flood_fill", &logic::critical_temperature_domain_flood_fill,
        PYFICTION_DOMAIN_DOC("Compute the critical-temperature domain by expanding from sampled operational points.",
                             "", PYFICTION_DOMAIN_SEED_DOC PYFICTION_CT_DOMAIN_ARGS_DOC));
    domain_algorithm_registrar<double>::register_algorithm<std::size_t>(
        m, "critical_temperature_domain_contour_tracing", &logic::critical_temperature_domain_contour_tracing,
        PYFICTION_DOMAIN_DOC("Compute the critical-temperature domain by tracing operational boundaries.", "",
                             PYFICTION_DOMAIN_SEED_DOC PYFICTION_CT_DOMAIN_ARGS_DOC));
}

#undef PYFICTION_CT_DOMAIN_ARGS_DOC

}  // namespace detail

/**
 * @brief Binds the critical temperature domain and its algorithms.
 * @param m Python module.
 */
void register_critical_temperature_domain(nb::module_& m)
{
    nb::class_<fiction::sidb::simulation::logic::critical_temperature_domain> ct_domain{
        m, "critical_temperature_domain", DOC(fiction_sidb_simulation_logic_critical_temperature_domain)};
    ct_domain.def(nb::init<>(), DOC(fiction_sidb_simulation_parameter_domain_parameter_domain))
        .def(nb::init<const std::vector<fiction::sidb::simulation::sweep_parameter>>(), nb::arg("dims"),
             DOC(fiction_sidb_simulation_parameter_domain_parameter_domain_2))
        .def("get_dimension", &fiction::sidb::simulation::logic::critical_temperature_domain::get_dimension,
             nb::arg("index"), DOC(fiction_sidb_simulation_parameter_domain_get_dimension))
        .def("get_number_of_dimensions",
             &fiction::sidb::simulation::logic::critical_temperature_domain::get_number_of_dimensions,
             DOC(fiction_sidb_simulation_parameter_domain_get_number_of_dimensions))
        .def("minimum_ct", &fiction::sidb::simulation::logic::critical_temperature_domain::minimum_ct,
             nb::call_guard<nb::gil_scoped_release>(),
             DOC(fiction_sidb_simulation_logic_critical_temperature_domain_minimum_ct))
        .def("maximum_ct", &fiction::sidb::simulation::logic::critical_temperature_domain::maximum_ct,
             nb::call_guard<nb::gil_scoped_release>(),
             DOC(fiction_sidb_simulation_logic_critical_temperature_domain_maximum_ct))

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
            "Returns the value stored for the given parameter point, raising a KeyError if it does not exist.")
        .def(
            "__setitem__",
            [](fiction::sidb::simulation::logic::critical_temperature_domain&                  self,
               const fiction::sidb::simulation::parameter_point&                               key,
               const std::tuple<fiction::sidb::simulation::logic::operational_status, double>& value)
            { self.add_value(key, value); },
            "Sets the value stored for the given parameter point.");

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
            nb::call_guard<nb::gil_scoped_release>())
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
            nb::call_guard<nb::gil_scoped_release>())
        .def("to_numpy", &detail::domain_to_numpy<fiction::sidb::simulation::logic::critical_temperature_domain>,
             "Return three NumPy arrays in the same unspecified sample order. Coordinates are float64 with shape "
             "(points, dimensions) in sweep order. Operational flags are bool and stored temperatures in kelvin are "
             "float64, both with shape (points,). Use the flags to select operational temperatures. Unsampled points "
             "are omitted. The arrays outlive the domain.\n\n"
             "Raises:\n"
             "    ImportError: NumPy is not installed or cannot be imported.\n"
             "    ValueError: A point does not match the domain dimension count.")

        ;

    detail::register_critical_temperature_domain_functions(m);
}

}  // namespace pyfiction
