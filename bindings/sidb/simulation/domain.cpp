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

#include <fiction/technology/sidb/simulation/domain.hpp>

#include <fmt/format.h>
#include <fmt/ranges.h>  // IWYU pragma: keep for the vector formatter in __str__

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
    nb::class_<fiction::sidb::simulation::parameter_point>(m, "parameter_point",
                                                           R"doc(Hashable parameter values in sweep order.

Use dimensionless values for EPSILON_R, nm for LAMBDA_TF, and eV for MU_MINUS.

Equality and hashing group coordinates into cells of width 1e-6.
Coordinates outside the quantization grid compare exactly. All NaNs
are treated as equal.)doc")
        .def(nb::init<>(), R"doc(Create a point with no coordinates.)doc")
        .def(nb::init<const std::vector<double>>(), nb::arg("values"),
             R"doc(Create a point from ordered parameter values.

Args:
    values: One numeric value for each sweep dimension.)doc")
        .def("get_parameters", &fiction::sidb::simulation::parameter_point::get_parameters,
             R"doc(Return a copy of the coordinates as a list in sweep order.)doc")

        // NOLINTBEGIN(misc-redundant-expression)
        .def(nb::self == nb::self, nb::arg("other"),
             R"doc(Compare two parameter points using the same rounding as hashing.

Args:
    other: Point to compare with this one.

Returns:
    True if the points have the same dimensions and all coordinates match.)doc")
        .def(nb::self != nb::self, nb::arg("other"),
             R"doc(Check whether two parameter points differ.

Args:
    other: Point to compare with this one.

Returns:
    True if the dimensions or any coordinate differ after rounding.)doc")
        // NOLINTEND(misc-redundant-expression)

        .def(
            "__hash__", [](const fiction::sidb::simulation::parameter_point& self)
            { return std::hash<fiction::sidb::simulation::parameter_point>{}(self); },
            R"doc(Return a hash of the coordinate identities used in equality comparisons.)doc")
        .def(
            "__str__", [](const fiction::sidb::simulation::parameter_point& self)
            { return fmt::format("{}", self.get_parameters()); },
            R"doc(Return the coordinates as a string in sweep order.)doc")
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
            R"doc(Read one coordinate.

Args:
    arg: Zero-based coordinate index.

Returns:
    The parameter value at that position.

Raises:
    IndexError: If arg is at least the number of coordinates.)doc");

    nb::enum_<fiction::sidb::simulation::sweep_parameter>(m, "sweep_parameter",
                                                          R"doc(Physical parameters available as sweep dimensions.)doc")
        .value("EPSILON_R", fiction::sidb::simulation::sweep_parameter::EPSILON_R,
               R"doc(Relative permittivity of the dielectric material (dimensionless).)doc")
        .value("LAMBDA_TF", fiction::sidb::simulation::sweep_parameter::LAMBDA_TF,
               R"doc(Thomas-Fermi screening length in nm.)doc")
        .value("MU_MINUS", fiction::sidb::simulation::sweep_parameter::MU_MINUS,
               R"doc(Neutral-to-negative transition energy in eV.)doc");
}

}  // namespace pyfiction
