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
 * @brief Python bindings for `fiction/layouts/cartesian_layout.hpp`.
 * @author Marcel Walter (marcelwa)
 * @author Jan Drewniok (Drewniok)
 */

#include "pyfiction/grid.hpp"

#include <fiction/layouts/cartesian_layout.hpp>

#include <nanobind/nanobind.h>

namespace pyfiction
{

/**
 * @brief Register the Cartesian layout.
 * @param m Python module.
 */
void register_cartesian_layout(nanobind::module_& m)
{
    detail::register_grid<fiction::layouts::cartesian_layout>(
        m, "cartesian_layout", R"doc(A rectangular grid with four neighbors per interior position.

Columns increase to the east and rows increase to the south. The origin is (0, 0, 0).
A coordinate can also be given as an (x, y) or (x, y, z) tuple.)doc");
}

}  // namespace pyfiction
