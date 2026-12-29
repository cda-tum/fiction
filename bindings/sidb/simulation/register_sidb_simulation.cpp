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
 * @brief Registers the bindings of the `mnt.pyfiction.sidb.simulation` submodule.
 * @author Marcel Walter (marcelwa)
 */

#include <nanobind/nanobind.h>

/**
 * @brief Namespace alias for nanobind.
 */
namespace nb = nanobind;

namespace pyfiction
{

/**
 * @brief Binds engine helpers.
 * @param m Python module.
 */
void register_engine(nb::module_& m);
/**
 * @brief Binds potential landscape helpers.
 * @param m Python module.
 */
void register_potential_landscape(nb::module_& m);
/**
 * @brief Binds result helpers.
 * @param m Python module.
 */
void register_result(nb::module_& m);
/**
 * @brief Binds is ground state helpers.
 * @param m Python module.
 */
void register_is_ground_state(nb::module_& m);
/**
 * @brief Binds check simulation results for equivalence helpers.
 * @param m Python module.
 */
void register_check_simulation_results_for_equivalence(nb::module_& m);
/**
 * @brief Binds the parameter space of the parameter domains.
 * @param m Python module.
 */
void register_domain(nb::module_& m);

void register_sidb_simulation(nb::module_& m)
{
    register_engine(m);
    register_potential_landscape(m);
    register_result(m);
    register_is_ground_state(m);
    register_check_simulation_results_for_equivalence(m);
    register_domain(m);
}

}  // namespace pyfiction
