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
 * @brief Python bindings for `fiction/technology/sidb/simulation/engines/quickexact.hpp`.
 * @author Marcel Walter (marcelwa)
 * @author Willem Lambooy (wlambooy)
 */

#include "pyfiction/simulation_parameters.hpp"

#include <fiction/technology/sidb/layout.hpp>
#include <fiction/technology/sidb/simulation/engines/quickexact.hpp>

#include <optional>

#include <nanobind/nanobind.h>
#include <nanobind/stl/function.h>     // NOLINT(misc-include-cleaner)
#include <nanobind/stl/string_view.h>  // NOLINT(misc-include-cleaner)
// These headers register nanobind type casters without exposing directly referenced symbols.
#include <nanobind/stl/optional.h>       // NOLINT(misc-include-cleaner)
#include <nanobind/stl/unordered_map.h>  // NOLINT(misc-include-cleaner)
#include <nanobind/stl/vector.h>         // NOLINT(misc-include-cleaner)

/**
 * @brief Namespace alias for nanobind.
 */
namespace nb = nanobind;

namespace pyfiction
{

/** @brief Native options constructed for each Python call. */
using quickexact_options = fiction::sidb::simulation::engines::quickexact_params;

/**
 * @brief Binds quickexact helpers.
 * @param m Python module.
 */
void register_quickexact(nb::module_& m)
{

    nb::enum_<quickexact_options::automatic_base_number_detection>(
        m, "automatic_base_number_detection", R"doc(How QuickExact selects the number of charge states.)doc")
        .value("ON", quickexact_options::automatic_base_number_detection::ON,
               R"doc(Use three states if positive charges are possible and two otherwise.)doc")
        .value("OFF", quickexact_options::automatic_base_number_detection::OFF,
               R"doc(Use the requested base without checking for positive charges.)doc");
    m.def(
        "quickexact",
        [](const fiction::sidb::layout& lyt, const decltype(quickexact_options{}.sim_params.base) base,
           const decltype(quickexact_options{}.sim_params.mu_minus)                      mu_minus,
           const decltype(quickexact_options{}.sim_params.epsilon_r)                     epsilon_r,
           const decltype(quickexact_options{}.sim_params.lambda_tf)                     lambda_tf,
           const decltype(quickexact_options{}.base_number_detection)                    base_number_detection,
           const std::optional<decltype(quickexact_options{}.local_external_potential)>& local_external_potential,
           const decltype(quickexact_options{}.global_potential)                         global_potential,
           const decltype(quickexact_options{}.on_progress)&                             on_progress)
        {
            const quickexact_options params{
                .sim_params               = make_simulation_parameters(base, mu_minus, epsilon_r, lambda_tf),
                .base_number_detection    = base_number_detection,
                .local_external_potential = local_external_potential ? *local_external_potential :
                                                                       quickexact_options{}.local_external_potential,
                .global_potential         = global_potential,
                .on_progress              = on_progress};
            const nb::gil_scoped_release release{};
            return fiction::sidb::simulation::engines::quickexact(lyt, params);
        },
        nb::arg("lyt"), nb::kw_only(), nb::arg("base") = quickexact_options{}.sim_params.base,
        nb::arg("mu_minus")                 = quickexact_options{}.sim_params.mu_minus,
        nb::arg("epsilon_r")                = quickexact_options{}.sim_params.epsilon_r,
        nb::arg("lambda_tf")                = quickexact_options{}.sim_params.lambda_tf,
        nb::arg("base_number_detection")    = quickexact_options{}.base_number_detection,
        nb::arg("local_external_potential") = nb::none(),
        nb::arg("global_potential") = quickexact_options{}.global_potential, nb::arg("on_progress").none() = nb::none(),
        R"doc(Find all physically valid charge distributions with QuickExact.

Args:
    lyt: SiDB layout to simulate.
    base: Number of charge states. Use 2 for negative and neutral, or 3 to include positive charges.
    mu_minus: Finite neutral-to-negative transition energy in eV.
    epsilon_r: Positive, finite relative permittivity (dimensionless).
    lambda_tf: Positive Thomas-Fermi screening length in nm. Use math.inf to disable screening.
    base_number_detection: By default, use three charge states only when positive
        charges are possible. Set automatic_base_number_detection.OFF to force the requested base.
    local_external_potential: Map each biased SiDB or charged defect site to its
        applied potential in V, or pass None for no local bias.
    global_potential: Additional potential in V at every SiDB.
    on_progress: Optional callback receiving (task, completed, total).
        Counts enumerated charge configurations. A zero total means the total is unknown.

Returns:
    A simulation result containing all valid distributions and their energies in eV.

Raises:
    ValueError: If base is not 2 or 3, mu_minus is nonfinite, epsilon_r is nonpositive
        or nonfinite, or lambda_tf is nonpositive or NaN.
    IndexError: If a site has an invalid lattice basis index.)doc");
}

}  // namespace pyfiction
