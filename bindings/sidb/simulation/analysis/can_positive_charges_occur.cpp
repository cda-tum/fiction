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
 * @brief Python bindings for `fiction/technology/sidb/simulation/analysis/can_positive_charges_occur.hpp`.
 * @author Marcel Walter (marcelwa)
 * @author Jan Drewniok (Drewniok)
 */

#include "pyfiction/simulation_parameters.hpp"

#include <fiction/technology/sidb/layout.hpp>
#include <fiction/technology/sidb/simulation/analysis/can_positive_charges_occur.hpp>

#include <nanobind/nanobind.h>
#include <nanobind/stl/optional.h>  // NOLINT(misc-include-cleaner): enables keyword options

/**
 * @brief Namespace alias for nanobind.
 */
namespace nb = nanobind;

namespace pyfiction
{

/**
 * @brief Binds can positive charges occur helpers.
 * @param m Python module.
 */
void register_can_positive_charges_occur(nb::module_& m)
{
    m.def(
        "can_positive_charges_occur",
        [](const fiction::sidb::layout& lyt, const decltype(simulation_model{}.base) base,
           const decltype(simulation_model{}.mu_minus) mu_minus, const decltype(simulation_model{}.epsilon_r) epsilon_r,
           const decltype(simulation_model{}.lambda_tf) lambda_tf)
        {
            const auto                   sim_params = make_simulation_parameters(base, mu_minus, epsilon_r, lambda_tf);
            const nb::gil_scoped_release release{};
            return fiction::sidb::simulation::analysis::can_positive_charges_occur(lyt, sim_params);
        },
        nb::arg("lyt"), nb::kw_only(), nb::arg("base") = simulation_model{}.base,
        nb::arg("mu_minus") = simulation_model{}.mu_minus, nb::arg("epsilon_r") = simulation_model{}.epsilon_r,
        nb::arg("lambda_tf") = simulation_model{}.lambda_tf,
        R"doc(Check whether any SiDB can carry positive charge.

The fully negative configuration maximizes band bending. If no SiDB crosses
its positive transition threshold in this case, none can do so in any other
configuration. This check also works when base is 2.

Args:
    lyt: SiDB layout to inspect.
    base: Number of charge states. Use 2 for negative and neutral, or 3 to include positive charges.
    mu_minus: Finite neutral-to-negative transition energy in eV.
    epsilon_r: Positive, finite relative permittivity (dimensionless).
    lambda_tf: Positive Thomas-Fermi screening length in nm. Use math.inf to disable screening.

Returns:
    True if at least one SiDB can become positively charged, otherwise False.

Raises:
    ValueError: If base is not 2 or 3, mu_minus is nonfinite, epsilon_r is nonpositive
        or nonfinite, or lambda_tf is nonpositive or NaN.
    IndexError: If a site has an invalid lattice basis index.)doc");
}

}  // namespace pyfiction
