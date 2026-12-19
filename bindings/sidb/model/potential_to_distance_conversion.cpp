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
 * @brief Python bindings for `fiction/technology/sidb/model/potential_to_distance_conversion.hpp`.
 * @author Jan Drewniok (Drewniok)
 * @author Marcel Walter (marcelwa)
 */

#include "pyfiction/simulation_parameters.hpp"

#include <fiction/technology/sidb/model/potential_to_distance_conversion.hpp>

#include <cstdint>

#include <nanobind/nanobind.h>

/**
 * @brief Namespace alias for nanobind.
 */
namespace nb = nanobind;

namespace pyfiction
{

/**
 * @brief Binds potential to distance conversion helpers.
 * @param m Python module.
 */
void register_potential_to_distance_conversion(nb::module_& m)
{
    m.def(
        "potential_to_distance_conversion",
        [](const double potential, const uint64_t precision, const decltype(simulation_model{}.base) base,
           const decltype(simulation_model{}.mu_minus) mu_minus, const decltype(simulation_model{}.epsilon_r) epsilon_r,
           const decltype(simulation_model{}.lambda_tf) lambda_tf)
        {
            const auto params = make_simulation_parameters(base, mu_minus, epsilon_r, lambda_tf);
            /** @brief Releases the GIL during native distance conversion. */
            const nb::gil_scoped_release release{};
            return fiction::sidb::model::potential_to_distance_conversion(potential, params, precision);
        },
        nb::arg("potential"), nb::arg("precision"), nb::kw_only(), nb::arg("base") = simulation_model{}.base,
        nb::arg("mu_minus") = simulation_model{}.mu_minus, nb::arg("epsilon_r") = simulation_model{}.epsilon_r,
        nb::arg("lambda_tf") = simulation_model{}.lambda_tf,
        R"doc(Find the distance at which one elementary charge produces a given potential.

The search bisects an interval of distances until it locates the inverse
of the screened Coulomb potential. The result rounds upward to the requested
precision. Floating-point resolution can limit the accuracy.

Args:
    potential: Nonnegative potential magnitude in volts.
    precision: Number of decimal places in the distance, from 0 to 15.
    base: Number of charge states, either 2 or 3.
    mu_minus: Finite neutral-to-negative charge transition energy in eV.
    epsilon_r: Positive, finite relative permittivity (dimensionless).
    lambda_tf: Positive Thomas-Fermi screening length in nm. Use ``math.inf``
        to disable screening.

Returns:
    The distance in nm, with a minimum of ``10 ** -precision`` for very large
    or infinite potentials. Zero potential or a distance too large to
    represent gives ``math.inf``.

Raises:
    TypeError: If ``precision`` is negative.
    ValueError: If ``potential`` is negative or NaN, ``precision`` exceeds 15,
        or a physical parameter is outside its allowed range.)doc");
}

}  // namespace pyfiction
