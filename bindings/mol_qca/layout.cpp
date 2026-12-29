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
 * @brief Python bindings for `fiction/technology/mol_qca/layout.hpp`.
 * @author Marcel Walter (marcelwa)
 */

#include "pyfiction/cell_grid.hpp"

#include <fiction/layouts/cartesian_layout.hpp>
#include <fiction/technology/mol_qca/layout.hpp>

#include <string>

#include <nanobind/nanobind.h>
#include <nanobind/stl/string.h>  // NOLINT(misc-include-cleaner)

/**
 * @brief Namespace alias for nanobind.
 */
namespace nb = nanobind;

namespace pyfiction
{

/**
 * @brief Registers molQCA cell types and layouts.
 *
 * @param m Python module.
 */
void register_mol_qca_layout(nb::module_& m)
{
    // Keep the GIL for cell access and mutation so calls on one layout remain serialized.
    using fiction::mol_qca::cell_type;
    using fiction::mol_qca::layout;

    nb::enum_<cell_type>(m, "mol_qca_cell_type", R"doc(Role and clock phase of a molecular QCA cell.

``NORMAL1`` through ``NORMAL4`` select phases 0 through 3 for individual
cells, as used by SCERPA and by SIM(7) gates with multiple phases per tile.)doc")
        .value("EMPTY", cell_type::EMPTY, R"doc(Vacant cell position.)doc")
        .value("NORMAL1", cell_type::NORMAL1, R"doc(Regular cell in clock phase 0.)doc")
        .value("NORMAL2", cell_type::NORMAL2, R"doc(Regular cell in clock phase 1.)doc")
        .value("NORMAL3", cell_type::NORMAL3, R"doc(Regular cell in clock phase 2.)doc")
        .value("NORMAL4", cell_type::NORMAL4, R"doc(Regular cell in clock phase 3.)doc")
        .value("INPUT", cell_type::INPUT, R"doc(Primary input cell.)doc")
        .value("OUTPUT", cell_type::OUTPUT, R"doc(Primary output cell.)doc")
        .value("CONST_0", cell_type::CONST_0, R"doc(Cell with polarization fixed at logic 0.)doc")
        .value("CONST_1", cell_type::CONST_1, R"doc(Cell with polarization fixed at logic 1.)doc");

    m.def("mol_qca_clock_number", &fiction::mol_qca::clock_number, nb::arg("ct"),
          R"doc(Decode the clock phase of a molecular QCA cell.

Args:
    ct: Cell type to inspect.

Returns:
    The phase from 0 to 3 for NORMAL1 through NORMAL4, or 0 for other types.)doc");

    nb::class_<layout, fiction::layouts::cartesian_layout> cls(
        m, "mol_qca_layout",
        R"doc(A planar molecular QCA grid where each regular cell type specifies its clock phase.

Inputs and outputs can carry names. Crossings are coplanar. The grid has
no cell modes or tile-based clocking. Construction preserves a layer count
of zero. Requesting one or two layers creates a single layer. Copies of a
layout are independent.)doc");

    cls.def(nb::init<>(), R"doc(Create a molecular QCA layout with all dimensions set to zero.)doc")
        .def(nb::init<const layout::extent&, std::string>(), nb::arg("extent"), nb::arg("layout_name") = "",
             R"doc(Create an empty molecular QCA grid.

Args:
    extent: Axis counts as an extent or a (width, height) or (width, height, layers) tuple.
    layout_name: Name of the layout. Defaults to an empty string.

Raises:
    IndexError: The layout would have more than two layers.)doc");

    detail::register_cell_grid(cls);

    cls.def("assign_cell_type", &layout::assign_cell_type, nb::arg("c"), nb::arg("ct"),
            R"doc(Place or remove a molecular QCA cell.

Args:
    c: Cell coordinate.
    ct: New cell type. Use mol_qca_cell_type.EMPTY to remove the cell and its name.)doc");
}

}  // namespace pyfiction
