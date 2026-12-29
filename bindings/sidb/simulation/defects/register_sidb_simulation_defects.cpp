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
 * @brief Registers the bindings of the `mnt.pyfiction.sidb.simulation.defects` submodule.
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
 * @brief Binds defect influence domains and grid search.
 * @param m Python module.
 */
void register_defect_influence(nb::module_& m);

/**
 * @brief Binds displacement robustness domain helpers.
 * @param m Python module.
 */
void register_displacement_robustness_domain(nb::module_& m);

void register_sidb_simulation_defects(nb::module_& m)
{
    register_defect_influence(m);
    register_displacement_robustness_domain(m);
}

}  // namespace pyfiction
