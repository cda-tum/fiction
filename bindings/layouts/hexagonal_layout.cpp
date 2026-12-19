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
 * @brief Python bindings for `fiction/layouts/hexagonal_layout.hpp`.
 * @author Marcel Walter (marcelwa)
 */

#include "pyfiction/grid.hpp"

#include <fiction/layouts/hexagonal_layout.hpp>

#include <nanobind/nanobind.h>

namespace pyfiction
{

/**
 * @brief Register the hexagonal layout.
 * @param m Python module.
 */
void register_hexagonal_layout(nanobind::module_& m)
{
    detail::register_grid<fiction::layouts::hexagonal_layout>(
        m, "hexagonal_layout", R"doc(A grid of hexagons addressed by column, row, and layer.

Shifting rows gives pointy-top hexagons. Shifting columns gives flat-top hexagons.
Coordinates start at (0, 0, 0). An (x, y) tuple refers to layer zero.)doc");
}

}  // namespace pyfiction
