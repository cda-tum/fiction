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
 * @brief Python bindings for `fiction/technology/sidb/simulation/analysis/physical_population_stability.hpp`.
 * @author Jan Drewniok (Drewniok)
 * @author Marcel Walter (marcelwa)
 */

#include "pyfiction/simulation_parameters.hpp"

#include <fiction/technology/sidb/layout.hpp>
#include <fiction/technology/sidb/simulation/analysis/physical_population_stability.hpp>

#include <nanobind/nanobind.h>
#include <nanobind/stl/array.h>          // NOLINT(misc-include-cleaner)
#include <nanobind/stl/optional.h>       // NOLINT(misc-include-cleaner)
#include <nanobind/stl/pair.h>           // NOLINT(misc-include-cleaner)
#include <nanobind/stl/set.h>            // NOLINT(misc-include-cleaner)
#include <nanobind/stl/shared_ptr.h>     // NOLINT(misc-include-cleaner)
#include <nanobind/stl/string.h>         // NOLINT(misc-include-cleaner)
#include <nanobind/stl/unordered_map.h>  // NOLINT(misc-include-cleaner)
#include <nanobind/stl/vector.h>         // NOLINT(misc-include-cleaner)

/**
 * @brief Namespace alias for nanobind.
 */
namespace nb = nanobind;

namespace pyfiction
{

/** @brief Native options constructed for each Python call. */
using physical_population_stability_options = fiction::sidb::simulation::analysis::physical_population_stability_params;

/**
 * @brief Registers the population stability information and the analysis on `sidb_layout`.
 *
 * @param m The module.
 */
void register_physical_population_stability(nb::module_& m)
{
    // Keep the GIL for population-stability properties; the native analysis releases it.
    nb::enum_<fiction::sidb::simulation::analysis::transition_type>(
        m, "transition_type", R"doc(Possible changes in the charge of a single SiDB.)doc")
        .value("NEUTRAL_TO_NEGATIVE", fiction::sidb::simulation::analysis::transition_type::NEUTRAL_TO_NEGATIVE,
               R"doc(A neutral SiDB gains an electron.)doc")
        .value("NEGATIVE_TO_NEUTRAL", fiction::sidb::simulation::analysis::transition_type::NEGATIVE_TO_NEUTRAL,
               R"doc(A negative SiDB loses an electron.)doc")
        .value("NEUTRAL_TO_POSITIVE", fiction::sidb::simulation::analysis::transition_type::NEUTRAL_TO_POSITIVE,
               R"doc(A neutral SiDB loses an electron.)doc")
        .value("POSITIVE_TO_NEUTRAL", fiction::sidb::simulation::analysis::transition_type::POSITIVE_TO_NEUTRAL,
               R"doc(A positive SiDB gains an electron.)doc");

    using fiction::sidb::simulation::analysis::population_stability_information;

    nb::class_<population_stability_information>(
        m, "population_stability_information",
        R"doc(Potential margins and transition distances for one charge distribution.)doc")
        .def(nb::init<>(), R"doc(Create empty transition data with zero system energy.)doc")
        .def_rw("critical_dot", &population_stability_information::critical_dot,
                R"doc(Site closest to a charge transition threshold, initially (0, 0, 0).)doc")
        .def_rw("transition_potentials", &population_stability_information::transition_potentials,
                R"doc(Dictionary mapping each transition type to (site, required potential change in V).

Each site is the SiDB closest to that transition. Unavailable transitions
have a potential change of math.inf. The dictionary is initially empty.)doc")
        .def_rw("distance_corresponding_to_potential",
                &population_stability_information::distance_corresponding_to_potential,
                R"doc(Distance in nm from a unit charge needed to trigger each transition.

The initially empty dictionary maps each transition type to the distance
at which one elementary charge induces the required potential change, with
all other charges fixed. A zero change or an unavailable transition gives
math.inf.)doc")
        .def_rw("system_energy", &population_stability_information::system_energy,
                R"doc(Electrostatic energy of the charge distribution in eV, initially 0.0.)doc");

    m.def(
        "physical_population_stability",
        [](const fiction::sidb::layout& lyt, const decltype(physical_population_stability_options{}.timeout) timeout,
           const decltype(physical_population_stability_options{}.sim_params.base)      base,
           const decltype(physical_population_stability_options{}.sim_params.mu_minus)  mu_minus,
           const decltype(physical_population_stability_options{}.sim_params.epsilon_r) epsilon_r,
           const decltype(physical_population_stability_options{}.sim_params.lambda_tf) lambda_tf,
           const decltype(physical_population_stability_options{}.precision_for_distance_corresponding_to_potential)
               precision_for_distance_corresponding_to_potential)
        {
            const physical_population_stability_options params{
                .sim_params = make_simulation_parameters(base, mu_minus, epsilon_r, lambda_tf),
                .precision_for_distance_corresponding_to_potential = precision_for_distance_corresponding_to_potential,
                .timeout                                           = timeout};
            const nb::gil_scoped_release release{};
            return fiction::sidb::simulation::analysis::physical_population_stability(lyt, params);
        },
        nb::arg("lyt"), nb::kw_only(), nb::arg("timeout") = physical_population_stability_options{}.timeout,
        nb::arg("base")      = physical_population_stability_options{}.sim_params.base,
        nb::arg("mu_minus")  = physical_population_stability_options{}.sim_params.mu_minus,
        nb::arg("epsilon_r") = physical_population_stability_options{}.sim_params.epsilon_r,
        nb::arg("lambda_tf") = physical_population_stability_options{}.sim_params.lambda_tf,
        nb::arg("precision_for_distance_corresponding_to_potential") =
            physical_population_stability_options{}.precision_for_distance_corresponding_to_potential,
        R"doc(Find the SiDBs most susceptible to each type of charge transition.

Args:
    lyt: SiDB layout to analyze.
    timeout: Total time budget in milliseconds. The default is unlimited and zero expires immediately.
    base: Requested number of charge states, 2 or 3. QuickExact automatically
        detects whether to include positive charges.
    mu_minus: Finite neutral-to-negative transition energy in eV.
    epsilon_r: Positive, finite relative permittivity (dimensionless).
    lambda_tf: Positive Thomas-Fermi screening length in nm. Use math.inf to disable screening.
    precision_for_distance_corresponding_to_potential: Decimal places for distance
        conversion in nm, from 0 to 15. Distances round upward after bisection
        to floating-point resolution.

Returns:
    A list of population_stability_information objects, one for each distinct
    physically valid configuration, in ascending order of energy.

Raises:
    ValueError: If the physical parameters violate the stated bounds or precision exceeds 15.
    IndexError: If a site has an invalid lattice basis index.
    TimeoutError: If the total time budget expires.)doc");
}

}  // namespace pyfiction
