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
 * @brief Python bindings for `fiction/technology/sidb/simulation/is_ground_state.hpp`.
 * @author Marcel Walter (marcelwa)
 */

#include <fiction/technology/sidb/simulation/is_ground_state.hpp>

#include <nanobind/nanobind.h>

/**
 * @brief Namespace alias for nanobind.
 */
namespace nb = nanobind;

namespace pyfiction
{

/**
 * @brief Binds is ground state helpers.
 * @param m Python module.
 */
void register_is_ground_state(nb::module_& m)
{
    m.def("is_ground_state", &fiction::sidb::simulation::is_ground_state, nb::call_guard<nb::gil_scoped_release>(),
          nb::arg("heuristic_results"), nb::arg("exhaustive_results"),
          R"doc(Check whether a heuristic simulation recovered all the exact ground states.

Args:
    heuristic_results: Result of the heuristic simulation.
    exhaustive_results: Exact reference result for the same layout.

Returns:
    True if the two sets of ground states are equal and nonempty, otherwise False.)doc");
}

}  // namespace pyfiction
