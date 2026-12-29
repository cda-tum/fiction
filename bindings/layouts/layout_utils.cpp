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
 * @brief Python bindings for `fiction/layouts/layout_utils.hpp`.
 * @author Marcel Walter (marcelwa)
 * @author Willem Lambooy (wlambooy)
 */

#include "fiction/layouts/layout_base.hpp"
#include "pyfiction/types.hpp"  // NOLINT(misc-include-cleaner): preserves coordinate tuple input signatures.

#include <fiction/layouts/gate_layout.hpp>
#include <fiction/layouts/layout_utils.hpp>
#include <fiction/technology/inml/layout.hpp>
#include <fiction/technology/mol_qca/layout.hpp>
#include <fiction/technology/qca/layout.hpp>

#include <nanobind/nanobind.h>
#include <nanobind/stl/array.h>          // NOLINT(misc-include-cleaner)
#include <nanobind/stl/optional.h>       // NOLINT(misc-include-cleaner)
#include <nanobind/stl/pair.h>           // NOLINT(misc-include-cleaner)
#include <nanobind/stl/set.h>            // NOLINT(misc-include-cleaner)
#include <nanobind/stl/shared_ptr.h>     // NOLINT(misc-include-cleaner)
#include <nanobind/stl/unordered_map.h>  // NOLINT(misc-include-cleaner)
#include <nanobind/stl/unordered_set.h>  // NOLINT(misc-include-cleaner)
#include <nanobind/stl/vector.h>         // NOLINT(misc-include-cleaner)

/**
 * @brief Namespace alias for nanobind.
 */
namespace nb = nanobind;

namespace pyfiction
{

namespace detail
{

/**
 * @brief Registers the number of adjacent coordinates for a geometry.
 * @tparam Lyt Layout type.
 * @param m Python module.
 */
template <typename Lyt>
void register_num_adjacent_coordinates(nb::module_& m)
{
    // Keep the GIL for bounded neighbor queries; a release adds overhead.
    m.def("num_adjacent_coordinates", &fiction::layouts::num_adjacent_coordinates<Lyt>, nb::arg("lyt"), nb::arg("c"),
          R"doc(Count neighboring positions on the same layer.

Args:
    lyt: Gate layout defining the grid.
    c: Center coordinate.

Returns:
    The number of in-bounds neighbors, whether occupied or empty.)doc");
}

/**
 * @brief Registers occupied coordinate normalization for a cell layout.
 * @tparam Lyt Layout type.
 * @param m Python module.
 */
template <typename Lyt>
void register_normalize_layout_coordinates(nb::module_& m)
{
    m.def("normalize_layout_coordinates", &fiction::layouts::normalize_layout_coordinates<Lyt>, nb::arg("lyt"),
          R"doc(Translate the occupied cells so their minimum column and row indices are both zero.

Cells keep their types, names, modes, and layer indices. The extent preserves
trailing padding and grows as needed to cover occupied layers. The layout
keeps its name and clocking scheme. Clock settings stay at their original
zone coordinates, so a moved cell can change phase.

Args:
    lyt: QCA, molQCA, or iNML layout to copy.

Returns:
    A normalized copy. An empty layout keeps its original dimensions.

Raises:
    ValueError: The translated dimensions exceed the coordinate range.
    IndexError: The translated layout would require more than two layers.)doc",
          nb::call_guard<nb::gil_scoped_release>());
}

}  // namespace detail

/**
 * @brief Registers layout coordinate utilities.
 * @param m Python module.
 */
void register_layout_utils(nb::module_& m)
{
    // NOTE be careful with the order of the following calls! Python will resolve the first matching overload!

    detail::register_num_adjacent_coordinates<fiction::layouts::cartesian_gate_layout>(m);
    detail::register_num_adjacent_coordinates<fiction::layouts::shifted_cartesian_gate_layout>(m);
    detail::register_num_adjacent_coordinates<fiction::layouts::hexagonal_gate_layout>(m);

    detail::register_normalize_layout_coordinates<fiction::qca::layout>(m);
    detail::register_normalize_layout_coordinates<fiction::mol_qca::layout>(m);
    detail::register_normalize_layout_coordinates<fiction::inml::layout>(m);

    // Keep the GIL for this constant-size random draw.
    m.def("random_coordinate", &fiction::layouts::random_coordinate<fiction::layouts::layout_base::coordinate>,
          nb::arg("corner1"), nb::arg("corner2"), R"doc(Sample a coordinate uniformly between two opposite corners.

Args:
    corner1: First corner of the bounding box.
    corner2: Opposite corner. Either corner can have the larger index on each axis.

Returns:
    A coordinate drawn independently on each axis, including both endpoints.)doc");
}

}  // namespace pyfiction
