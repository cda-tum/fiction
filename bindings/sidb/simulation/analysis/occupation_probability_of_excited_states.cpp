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
 * @brief Python bindings for `occupation_probability_of_excited_states.hpp`.
 * @author Marcel Walter (marcelwa)
 * @author Jan Drewniok (Drewniok)
 */

#include <fiction/technology/sidb/simulation/analysis/occupation_probability_of_excited_states.hpp>

#include <nanobind/nanobind.h>
#include <nanobind/stl/map.h>       // NOLINT(misc-include-cleaner)
#include <nanobind/stl/optional.h>  // NOLINT(misc-include-cleaner)
#include <nanobind/stl/pair.h>      // NOLINT(misc-include-cleaner)
#include <nanobind/stl/set.h>       // NOLINT(misc-include-cleaner)
#include <nanobind/stl/vector.h>    // NOLINT(misc-include-cleaner)

/**
 * @brief Namespace alias for nanobind.
 */
namespace nb = nanobind;

namespace pyfiction
{

/**
 * @brief Binds occupation probability of excited states helpers.
 * @param m Python module.
 */
void register_occupation_probability_of_excited_states(nb::module_& m)
{
    m.def("occupation_probability_gate_based", &fiction::sidb::simulation::analysis::occupation_probability_gate_based,
          nb::call_guard<nb::gil_scoped_release>(), nb::arg("energy_and_state_type"), nb::arg("temperature"),
          R"doc(Compute the probability of a rejected gate configuration at thermal equilibrium.

Args:
    energy_and_state_type: Sequence of (energy in eV, state_type) pairs.
        Supply a separate entry for each configuration, even at equal energies.
    temperature: Positive absolute temperature in K.

Returns:
    The combined Boltzmann probability of all rejected states, or 0.0 for an empty sequence.)doc");

    m.def("occupation_probability_non_gate_based",
          &fiction::sidb::simulation::analysis::occupation_probability_non_gate_based,
          nb::call_guard<nb::gil_scoped_release>(), nb::arg("calculate_energy_distribution"), nb::arg("temperature"),
          R"doc(Compute the probability of occupying an excited state at thermal equilibrium.

Args:
    calculate_energy_distribution: Distribution of energy levels in eV and their degeneracies.
    temperature: Positive absolute temperature in K.

Returns:
    The combined probability of levels at least 1e-6 eV above the ground
    state, weighted by degeneracy, or 0.0 for an empty distribution.)doc");
}

}  // namespace pyfiction
