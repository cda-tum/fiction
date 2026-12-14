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
 * @brief Python bindings for `fiction/technology/qca/layout.hpp`.
 * @author Marcel Walter (marcelwa)
 */

#include "pyfiction/cell_grid.hpp"

#include <fiction/layouts/cartesian_layout.hpp>
#include <fiction/technology/qca/layout.hpp>

#include <nanobind/nanobind.h>

/**
 * @brief Namespace alias for nanobind.
 */
namespace nb = nanobind;

namespace pyfiction
{

/**
 * @brief Registers QCA cell types, cell modes, and layouts.
 *
 * @param m Python module.
 */
void register_qca_layout(nb::module_& m)
{
    // Keep the GIL for cell access and mutation so calls on one layout remain serialized.
    using fiction::qca::cell_mode;
    using fiction::qca::cell_type;
    using fiction::qca::layout;

    nb::enum_<cell_type>(m, "qca_cell_type", R"doc(Role of a cell in a QCA layout.)doc")
        .value("EMPTY", cell_type::EMPTY, R"doc(Vacant cell position.)doc")
        .value("NORMAL", cell_type::NORMAL, R"doc(Regular QCA cell.)doc")
        .value("INPUT", cell_type::INPUT, R"doc(Primary input cell.)doc")
        .value("OUTPUT", cell_type::OUTPUT, R"doc(Primary output cell.)doc")
        .value("CONST_0", cell_type::CONST_0, R"doc(Cell with polarization fixed at logic 0.)doc")
        .value("CONST_1", cell_type::CONST_1, R"doc(Cell with polarization fixed at logic 1.)doc");

    nb::enum_<cell_mode>(m, "qca_cell_mode", R"doc(Orientation or layer function of a QCADesigner cell.)doc")
        .value("NORMAL", cell_mode::NORMAL, R"doc(Cell in its standard orientation.)doc")
        .value("ROTATED", cell_mode::ROTATED, R"doc(Cell rotated by 45 degrees.)doc")
        .value("VERTICAL", cell_mode::VERTICAL, R"doc(Via connecting the ground and crossing layers.)doc")
        .value("CROSSOVER", cell_mode::CROSSOVER, R"doc(Cell on a multilayer crossing.)doc");

    nb::class_<layout, fiction::layouts::cartesian_layout> cls(
        m, "qca_layout", R"doc(A Cartesian grid of QCA cells with an optional crossing layer.

The ground layer is at z = 0 and the crossing layer at z = 1. Each cell has
a type and mode. Inputs and outputs can carry names. Tiles group cells into
clock zones. Use zone coordinates to assign a phase or synchronization delay
and cell coordinates to query the result. Copies of a layout are independent.)doc");

    detail::register_clocked_constructors(cls);
    detail::register_cell_grid(cls);
    detail::register_tile_clocking(cls);

    cls.def("assign_cell_type", &layout::assign_cell_type, nb::arg("c"), nb::arg("ct"),
            R"doc(Place or remove a QCA cell.

Args:
    c: Cell coordinate.
    ct: New cell type. Use qca_cell_type.EMPTY to remove the cell, its name, and its mode.)doc")
        .def("assign_cell_mode", &layout::assign_cell_mode, nb::arg("c"), nb::arg("m"),
             R"doc(Set the mode at a cell position.

Args:
    c: Cell coordinate.
    m: New cell mode. Use qca_cell_mode.NORMAL to clear a stored mode.)doc")
        .def("get_cell_mode", &layout::get_cell_mode, nb::arg("c"), R"doc(Look up a QCA cell mode.

Args:
    c: Cell coordinate.

Returns:
    The assigned mode, or qca_cell_mode.NORMAL if none was assigned.)doc")
        .def("assign_synchronization_element", &layout::assign_synchronization_element, nb::arg("cz"), nb::arg("se"),
             R"doc(Extend the Hold phase of a clock zone.

Args:
    cz: Zone coordinate. The layer index is ignored.
    se: Additional full clock cycles from 0 to 255. Zero removes the synchronization element.

Raises:
    TypeError: The delay is outside the range 0 to 255.
    MemoryError: The synchronization element cannot be allocated.)doc")
        .def("is_synchronization_element", &layout::is_synchronization_element, nb::arg("c"),
             R"doc(Check the clock zone containing a cell.

Args:
    c: Cell coordinate.

Returns:
    True if the zone has a nonzero Hold extension.)doc")
        .def("get_synchronization_element", &layout::get_synchronization_element, nb::arg("c"),
             R"doc(Look up the Hold extension for the clock zone containing a cell.

Args:
    c: Cell coordinate.

Returns:
    The number of extra clock cycles, or zero for a zone without a synchronization element.)doc")
        .def("num_se", &layout::num_se, R"doc(Return the number of clock zones with a nonzero Hold extension.)doc");
}

}  // namespace pyfiction
