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
 * @brief Python bindings for `fiction/technology/inml/layout.hpp`.
 * @author Marcel Walter (marcelwa)
 */

#include "pyfiction/cell_grid.hpp"

#include <fiction/layouts/cartesian_layout.hpp>
#include <fiction/technology/inml/layout.hpp>

#include <nanobind/nanobind.h>

/**
 * @brief Namespace alias for nanobind.
 */
namespace nb = nanobind;

namespace pyfiction
{

/**
 * @brief Registers iNML magnet types and layouts.
 *
 * @param m Python module.
 */
void register_inml_layout(nb::module_& m)
{
    // Keep the GIL for cell access and mutation so calls on one layout remain serialized.
    using fiction::inml::layout;
    using fiction::inml::magnet_type;

    nb::enum_<magnet_type>(m, "inml_magnet_type", R"doc(Role or shape of an iNML magnet.)doc")
        .value("EMPTY", magnet_type::EMPTY, R"doc(Vacant magnet position.)doc")
        .value("NORMAL", magnet_type::NORMAL, R"doc(Regular nanomagnet.)doc")
        .value("INPUT", magnet_type::INPUT, R"doc(Primary input magnet.)doc")
        .value("OUTPUT", magnet_type::OUTPUT, R"doc(Primary output magnet.)doc")
        .value("SLANTED_EDGE_UP_MAGNET", magnet_type::SLANTED_EDGE_UP_MAGNET,
               R"doc(Magnet with a slanted upper edge.)doc")
        .value("SLANTED_EDGE_DOWN_MAGNET", magnet_type::SLANTED_EDGE_DOWN_MAGNET,
               R"doc(Magnet with a slanted lower edge.)doc")
        .value("INVERTER_MAGNET", magnet_type::INVERTER_MAGNET, R"doc(Magnet that inverts the signal.)doc")
        .value("CROSSWIRE_MAGNET", magnet_type::CROSSWIRE_MAGNET, R"doc(Magnet used in a coplanar wire crossing.)doc")
        .value("FANOUT_COUPLER_MAGNET", magnet_type::FANOUT_COUPLER_MAGNET,
               R"doc(Coupling magnet that distributes a signal to multiple wires.)doc");

    nb::class_<layout, fiction::layouts::cartesian_layout> cls(
        m, "inml_layout",
        R"doc(A planar grid of in-plane nanomagnets with tile-based clocking and coplanar crossings.

Clock zones group magnets into tiles. Inputs and outputs can carry names.
Cross-wire magnets connect paths on the same layer. Construction preserves
a layer count of zero. Requesting one or two layers creates a single layer.
Copies of a layout are independent.)doc");

    detail::register_clocked_constructors(cls);
    detail::register_cell_grid(cls);
    detail::register_tile_clocking(cls);

    cls.def("assign_cell_type", &layout::assign_cell_type, nb::arg("c"), nb::arg("ct"),
            R"doc(Place or remove an iNML magnet.

Args:
    c: Magnet coordinate.
    ct: New magnet type. Use inml_magnet_type.EMPTY to remove the magnet and its name.)doc");
}

}  // namespace pyfiction
