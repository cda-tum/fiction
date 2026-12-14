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
 * @brief Python bindings for `fiction/technology/sidb/model/simulation_parameters.hpp`.
 * @author Marcel Walter (marcelwa)
 */

#include "pyfiction/simulation_parameters.hpp"

#include <fiction/technology/sidb/model/simulation_parameters.hpp>

#include <fmt/format.h>

#include <cstdint>
#include <memory>

#include <nanobind/nanobind.h>

/**
 * @brief Namespace alias for nanobind.
 */
namespace nb = nanobind;

namespace pyfiction
{

/**
 * @brief Binds simulation parameters helpers.
 * @param m Python module.
 */
void register_simulation_parameters(nb::module_& m)
{
    // Keep the GIL for scalar physical parameters; releasing it costs more than these operations.
    nb::class_<fiction::sidb::model::simulation_parameters>(
        m, "sidb_simulation_parameters",
        R"doc(Physical parameters for the screened Coulomb model of an SiDB system.)doc")
        .def(
            "__init__",
            [](fiction::sidb::model::simulation_parameters* self, const uint8_t base_number, const double mu_minus,
               const double relative_permittivity, const double screening_distance)
            {
                std::construct_at(
                    self, make_simulation_parameters(base_number, mu_minus, relative_permittivity, screening_distance));
            },
            nb::kw_only(), nb::arg("base_number") = fiction::sidb::model::simulation_parameters{}.base,
            nb::arg("mu_minus")              = fiction::sidb::model::simulation_parameters{}.mu_minus,
            nb::arg("relative_permittivity") = fiction::sidb::model::simulation_parameters{}.epsilon_r,
            nb::arg("screening_distance")    = fiction::sidb::model::simulation_parameters{}.lambda_tf,
            R"doc(Set the physical model using keyword arguments.

Args:
    base_number: Use 2 for negative and neutral states or 3 (the default)
        to include positive states.
    mu_minus: Finite neutral-to-negative transition energy in eV.
        Defaults to -0.32 eV.
    relative_permittivity: Positive, finite relative permittivity (dimensionless).
        Defaults to 5.6.
    screening_distance: Positive Thomas-Fermi screening distance in nm.
        Defaults to 5.0 nm. Use ``math.inf`` to disable screening.

Raises:
    TypeError: If ``base_number`` is outside the range 0 to 255.
    ValueError: If a physical parameter is invalid or ``base_number`` is
        representable but neither 2 nor 3.)doc")
        .def_prop_rw(
            "epsilon_r", [](const fiction::sidb::model::simulation_parameters& self) { return self.epsilon_r; },
            [](fiction::sidb::model::simulation_parameters& self, const double value)
            { self = make_simulation_parameters(self.base, self.mu_minus, value, self.lambda_tf); },
            R"doc(Relative permittivity of the silicon surface (dimensionless).

Raises:
    ValueError: If assigned a nonpositive or nonfinite value.)doc")
        .def_prop_rw(
            "lambda_tf", [](const fiction::sidb::model::simulation_parameters& self) { return self.lambda_tf; },
            [](fiction::sidb::model::simulation_parameters& self, const double value)
            { self = make_simulation_parameters(self.base, self.mu_minus, self.epsilon_r, value); },
            R"doc(Thomas-Fermi screening distance in nm, or ``math.inf`` for no screening.

Raises:
    ValueError: If assigned a nonpositive value or NaN.)doc")
        .def_prop_rw(
            "mu_minus", [](const fiction::sidb::model::simulation_parameters& self) { return self.mu_minus; },
            [](fiction::sidb::model::simulation_parameters& self, const double value)
            { self = make_simulation_parameters(self.base, value, self.epsilon_r, self.lambda_tf); },
            R"doc(Neutral-to-negative charge transition energy in eV.

Raises:
    ValueError: If assigned a nonfinite value.)doc")
        .def_prop_rw(
            "base", [](const fiction::sidb::model::simulation_parameters& self) { return self.base; },
            [](fiction::sidb::model::simulation_parameters& self, const uint8_t value)
            { self = make_simulation_parameters(value, self.mu_minus, self.epsilon_r, self.lambda_tf); },
            R"doc(Number of charge states per SiDB. Use 2 for negative and neutral
states or 3 to include positive states.

Raises:
    TypeError: If the value is outside the range 0 to 255.
    ValueError: If the value is in that range but is neither 2 nor 3.)doc")
        .def("k", &fiction::sidb::model::simulation_parameters::k,
             R"doc(Return the Coulomb constant divided by ``epsilon_r``, in N m²/C².)doc")
        .def("mu_plus", &fiction::sidb::model::simulation_parameters::mu_plus,
             R"doc(Return the positive-to-neutral transition energy, ``mu_minus - 0.59``, in eV.)doc");
}

}  // namespace pyfiction
