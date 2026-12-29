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
 * @brief Python bindings for `fiction/technology/sidb/simulation/engines/exhaustive_ground_state_simulation.hpp`.
 * @author Marcel Walter (marcelwa)
 */

#include "pyfiction/simulation_parameters.hpp"

#include <fiction/technology/sidb/layout.hpp>
#include <fiction/technology/sidb/simulation/engines/exhaustive_ground_state_simulation.hpp>
#include <fiction/utils/progress.hpp>

#include <nanobind/nanobind.h>
#include <nanobind/stl/function.h>       // NOLINT(misc-include-cleaner)
#include <nanobind/stl/optional.h>       // NOLINT(misc-include-cleaner): enables keyword options
#include <nanobind/stl/string_view.h>    // NOLINT(misc-include-cleaner)
#include <nanobind/stl/unordered_map.h>  // NOLINT(misc-include-cleaner)
#include <nanobind/stl/vector.h>         // NOLINT(misc-include-cleaner)

/**
 * @brief Namespace alias for nanobind.
 */
namespace nb = nanobind;

namespace pyfiction
{

/**
 * @brief Registers exhaustive ground-state simulation without an internal deadline argument.
 *
 * @param m Python module.
 */
void register_exhaustive_ground_state_simulation(nb::module_& m)
{
    m.def(
        "exhaustive_ground_state_simulation",
        [](const fiction::sidb::layout& lyt, const decltype(simulation_model{}.base) base,
           const decltype(simulation_model{}.mu_minus) mu_minus, const decltype(simulation_model{}.epsilon_r) epsilon_r,
           const decltype(simulation_model{}.lambda_tf) lambda_tf, const fiction::utils::progress_callback& on_progress)
        {
            const auto                   params = make_simulation_parameters(base, mu_minus, epsilon_r, lambda_tf);
            const nb::gil_scoped_release release{};
            return fiction::sidb::simulation::engines::exhaustive_ground_state_simulation(lyt, params, on_progress);
        },
        nb::arg("lyt"), nb::kw_only(), nb::arg("base") = simulation_model{}.base,
        nb::arg("mu_minus") = simulation_model{}.mu_minus, nb::arg("epsilon_r") = simulation_model{}.epsilon_r,
        nb::arg("lambda_tf") = simulation_model{}.lambda_tf, nb::arg("on_progress").none() = nb::none(),
        R"doc(Enumerate all charge configurations and keep the physically valid ones.

The search includes charged surface defects and grows exponentially
with the number of SiDBs.

Args:
    lyt: SiDB layout to simulate.
    base: Number of charge states. Use 2 for negative and neutral, or 3 to include positive charges.
    mu_minus: Finite neutral-to-negative transition energy in eV.
    epsilon_r: Positive, finite relative permittivity (dimensionless).
    lambda_tf: Positive Thomas-Fermi screening length in nm. Use math.inf to disable screening.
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
