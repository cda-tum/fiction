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
 * @brief Python bindings for `fiction/layouts/arrangement.hpp`.
 * @author Marcel Walter (marcelwa)
 */

#include <fiction/layouts/arrangement.hpp>

#include <nanobind/nanobind.h>

/**
 * @brief Namespace alias for nanobind.
 */
namespace nb = nanobind;

namespace pyfiction
{

/**
 * @brief Registers the arrangement of shifted rows or columns.
 *
 * @param m Python module.
 */
void register_arrangement(nb::module_& m)
{
    using fiction::layouts::arrangement;

    // Keep the GIL while constructing Python enum members.
    nb::enum_<arrangement>(m, "arrangement",
                           R"doc(Which rows or columns are offset in a shifted Cartesian or hexagonal grid.)doc")
        .value("ODD_ROW", arrangement::ODD_ROW, R"doc(Shift rows 1, 3, 5, and so on half a tile to the right.)doc")
        .value("EVEN_ROW", arrangement::EVEN_ROW, R"doc(Shift rows 0, 2, 4, and so on half a tile to the right.)doc")
        .value("ODD_COLUMN", arrangement::ODD_COLUMN, R"doc(Shift columns 1, 3, 5, and so on half a tile down.)doc")
        .value("EVEN_COLUMN", arrangement::EVEN_COLUMN, R"doc(Shift columns 0, 2, 4, and so on half a tile down.)doc");
}

}  // namespace pyfiction
