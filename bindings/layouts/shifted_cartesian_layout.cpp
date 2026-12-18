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
 * @brief Python bindings for `fiction/layouts/shifted_cartesian_layout.hpp`.
 * @author Marcel Walter (marcelwa)
 */

#include "pyfiction/grid.hpp"

#include <fiction/layouts/shifted_cartesian_layout.hpp>

#include <nanobind/nanobind.h>

namespace pyfiction
{

/**
 * @brief Register the shifted Cartesian layout.
 * @param m Python module.
 */
void register_shifted_cartesian_layout(nanobind::module_& m)
{
    detail::register_grid<fiction::layouts::shifted_cartesian_layout>(
        m, "shifted_cartesian_layout", R"doc(A rectangular grid with alternating rows or columns offset by half a tile.

Each interior position has six neighbors. Coordinates use zero-based column, row,
and layer indices. An (x, y) tuple refers to layer zero.)doc");
}

}  // namespace pyfiction
