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
 * @brief Python bindings for the parameter space of `fiction/technology/sidb/simulation/domain.hpp`.
 * @author Marcel Walter (marcelwa)
 * @author Jan Drewniok (Drewniok)
 * @author Willem Lambooy (wlambooy)
 */

#include "pyfiction/documentation.hpp"

#include <fiction/technology/sidb/simulation/domain.hpp>

#include <fmt/format.h>
#include <fmt/ranges.h>

#include <cstddef>
#include <functional>
#include <vector>

#include <nanobind/nanobind.h>
#include <nanobind/operators.h>
#include <nanobind/stl/string.h>  // NOLINT(misc-include-cleaner)
#include <nanobind/stl/vector.h>  // NOLINT(misc-include-cleaner)

/**
 * @brief Namespace alias for nanobind.
 */
namespace nb = nanobind;

namespace pyfiction
{

/**
 * @brief Binds the parameter points and sweep parameters of the parameter domains.
 * @param m Python module.
 */
void register_domain(nb::module_& m)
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
}

}  // namespace pyfiction
