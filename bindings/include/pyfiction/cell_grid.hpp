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
 * @brief Binding helpers for the methods that the QCA, molQCA, and iNML layouts share through `layouts::cell_grid` and
 * `layouts::tile_clocking`.
 * @author Marcel Walter (marcelwa)
 */

#pragma once

#include "pyfiction/types.hpp"  // NOLINT(misc-include-cleaner): preserves coordinate/extent tuple input signatures.

#include <fiction/layouts/bounding_box.hpp>
#include <fiction/layouts/cartesian_layout.hpp>
#include <fiction/layouts/clocking_scheme.hpp>
#include <fiction/layouts/io/print_layout.hpp>

#include <cstdint>
#include <functional>
#include <memory>
#include <sstream>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

#include <nanobind/nanobind.h>
#include <nanobind/operators.h>
#include <nanobind/stl/optional.h>     // NOLINT(misc-include-cleaner): converts empty occupied bounds
#include <nanobind/stl/pair.h>         // NOLINT(misc-include-cleaner)
#include <nanobind/stl/string.h>       // NOLINT(misc-include-cleaner)
#include <nanobind/stl/string_view.h>  // NOLINT(misc-include-cleaner): converts clocking scheme names
#include <nanobind/stl/vector.h>       // NOLINT(misc-include-cleaner)

/**
 * @brief Namespace alias for nanobind.
 */
namespace nb = nanobind;

namespace pyfiction::detail
{

/**
 * @brief Binds the cell types, cell names, inputs and outputs, and layout name of a cell grid layout.
 *
 * Each technology binds `assign_cell_type` itself, because a QCA layout also clears the cell mode.
 *
 * @tparam Lyt Cell grid layout type.
 * @param cls Python class of `Lyt`.
 */
template <typename Lyt>
void register_cell_grid(nb::class_<Lyt, fiction::layouts::cartesian_layout>& cls)
{
    using cell = typename Lyt::cell;

    // Keep the GIL for cached counts, local cell queries, and mutations; a release adds overhead.
    cls.def("get_cell_type", &Lyt::get_cell_type, nb::arg("c"), R"doc(Look up the cell type at a position.

Args:
    c: Cell coordinate.

Returns:
    The technology-specific cell type, or EMPTY for a vacant position.)doc")
        .def("is_empty_cell", &Lyt::is_empty_cell, nb::arg("c"), R"doc(Check a position for occupancy.

Args:
    c: Cell coordinate.

Returns:
    True if no cell occupies the position.)doc")
        .def("assign_cell_name", &Lyt::assign_cell_name, nb::arg("c"), nb::arg("n"), R"doc(Name a cell.

Args:
    c: Cell coordinate.
    n: New name. Use an empty string to remove the name.)doc")
        .def("get_cell_name", &Lyt::get_cell_name, nb::arg("c"), R"doc(Look up a cell name.

Args:
    c: Cell coordinate.

Returns:
    The assigned name, or an empty string if unnamed.)doc")
        .def("set_layout_name", &Lyt::set_layout_name, nb::arg("name"), R"doc(Rename the layout.

Args:
    name: New layout name. Use an empty string to clear it.)doc")
        .def("get_layout_name", &Lyt::get_layout_name,
             R"doc(Return the layout name, or an empty string if unnamed.)doc")
        .def("num_cells", &Lyt::num_cells, R"doc(Return the number of occupied positions.)doc")
        .def("is_empty", &Lyt::is_empty, R"doc(Return True if the grid contains no cells.)doc")
        .def("num_pis", &Lyt::num_pis, R"doc(Return the number of primary input cells.)doc")
        .def("num_pos", &Lyt::num_pos, R"doc(Return the number of primary output cells.)doc")
        .def("is_pi", &Lyt::is_pi, nb::arg("c"), R"doc(Check for a primary input.

Args:
    c: Cell coordinate.

Returns:
    True if the position holds an input cell.)doc")
        .def("is_po", &Lyt::is_po, nb::arg("c"), R"doc(Check for a primary output.

Args:
    c: Cell coordinate.

Returns:
    True if the position holds an output cell.)doc")
        .def(
            "cells",
            [](const Lyt& lyt)
            {
                std::vector<cell> cells{};
                cells.reserve(lyt.num_cells());
                lyt.foreach_cell([&cells](const auto& c) { cells.push_back(c); });
                return cells;
            },
            R"doc(Return a list of all occupied coordinates in unspecified order.)doc",
            nb::call_guard<nb::gil_scoped_release>())
        .def(
            "pis",
            [](const Lyt& lyt)
            {
                std::vector<cell> pis{};
                lyt.foreach_pi([&pis](const auto& c) { pis.push_back(c); });
                return pis;
            },
            R"doc(Return a list of input cell coordinates in unspecified order.)doc",
            nb::call_guard<nb::gil_scoped_release>())
        .def(
            "pos",
            [](const Lyt& lyt)
            {
                std::vector<cell> pos{};
                lyt.foreach_po([&pos](const auto& c) { pos.push_back(c); });
                return pos;
            },
            R"doc(Return a list of output cell coordinates in unspecified order.)doc",
            nb::call_guard<nb::gil_scoped_release>())
        .def(
            "bounding_box",
            [](const Lyt& lyt)
            {
                const auto bb = fiction::layouts::bounding_box<Lyt>(lyt);
                return std::make_pair(bb.get_min(), bb.get_max());
            },
            R"doc(Find the smallest rectangle covering occupied positions on all layers, including those outside the grid.

Returns:
    The inclusive minimum and maximum corners at z = 0, or (None, None) for an empty layout.)doc",
            nb::call_guard<nb::gil_scoped_release>())
        .def(
            "__copy__", [](const Lyt& lyt) { return Lyt{lyt}; }, R"doc(Copy the layout and its contents.

Returns:
    An independent layout.)doc",
            nb::call_guard<nb::gil_scoped_release>())
        .def(
            "__deepcopy__", [](const Lyt& lyt, const nb::dict&) { return Lyt{lyt}; }, nb::arg("memo"),
            R"doc(Copy the layout and its contents.

Args:
    memo: Dictionary supplied by copy.deepcopy.

Returns:
    An independent layout.)doc",
            nb::call_guard<nb::gil_scoped_release>())
        // NOLINTBEGIN(misc-redundant-expression): nanobind compares placeholders to register same-type operators.
        .def(nb::self == nb::self,
             R"doc(Compare the two layouts.

For tile-based clocking, only tile dimensions and the scheme name matter.
Phase counts, clock overrides, and synchronization delays are ignored.

Args:
    arg: Layout to compare with this one.

Returns:
    True if the extent, layout name, cell types, names, modes, and tile clocking match where applicable.)doc",
             nb::call_guard<nb::gil_scoped_release>())
        .def(nb::self != nb::self,
             R"doc(Compare the two layouts.

For tile-based clocking, only tile dimensions and the scheme name matter.
Phase counts, clock overrides, and synchronization delays are ignored.

Args:
    arg: Layout to compare with this one.

Returns:
    True if the extent, layout name, cell types, names, modes, or tile clocking differ where applicable.)doc",
             nb::call_guard<nb::gil_scoped_release>())
        // NOLINTEND(misc-redundant-expression)
        .def(
            "__repr__",
            [](const Lyt& lyt) -> std::string
            {
                std::stringstream stream{};

                fiction::layouts::io::print_layout(lyt, stream);

                return stream.str();
            },
            R"doc(Return a text drawing of the cell layout.)doc", nb::call_guard<nb::gil_scoped_release>())
        .def(
            "__hash__", [](const Lyt& lyt) { return std::hash<Lyt>{}(lyt); },
            R"doc(Hash the layout name and the positions and types of occupied cells.

Keep the layout unchanged while using it as a dictionary key or set member.)doc",
            nb::call_guard<nb::gil_scoped_release>());
}
/**
 * @brief Binds the tile-based clocking of a cell grid layout.
 *
 * @tparam Lyt Cell grid layout type with tile-based clocking.
 * @param cls Python class of `Lyt`.
 */
template <typename Lyt>
void register_tile_clocking(nb::class_<Lyt, fiction::layouts::cartesian_layout>& cls)
{
    // Keep the GIL for short clocking lookups and updates; a release adds overhead.
    cls.def("get_tile_size_x", &Lyt::get_tile_size_x, R"doc(Return the width of one clock zone in cells.)doc")
        .def("set_tile_size_x", &Lyt::set_tile_size_x, nb::arg("size"), R"doc(Set the width of each clock zone.

Args:
    size: Number of cell columns per zone, from 1 to 65535.

Raises:
    ValueError: The width is zero.
    TypeError: The width is negative or exceeds 65535.)doc")
        .def("get_tile_size_y", &Lyt::get_tile_size_y, R"doc(Return the height of one clock zone in cells.)doc")
        .def("set_tile_size_y", &Lyt::set_tile_size_y, nb::arg("size"), R"doc(Set the height of each clock zone.

Args:
    size: Number of cell rows per zone, from 1 to 65535.

Raises:
    ValueError: The height is zero.
    TypeError: The height is negative or exceeds 65535.)doc")
        .def("get_clock_zone", &Lyt::get_clock_zone, nb::arg("c"), R"doc(Locate the clock zone containing a cell.

Args:
    c: Cell coordinate.

Returns:
    The zone on layer zero. Divide the column and row by their respective
    tile dimensions and round down, including for negative indices.)doc")
        .def("assign_clock_number", &Lyt::assign_clock_number, nb::arg("cz"), nb::arg("cn"),
             R"doc(Override the phase of a clock zone.

Args:
    cz: Clock zone coordinate. The layer index is ignored.
    cn: Clock number from 0 to 255, reduced modulo the number of phases.

Raises:
    TypeError: The clock number is outside the range 0 to 255.
    MemoryError: The clock override cannot be allocated.)doc")
        .def("get_clock_number", &Lyt::get_clock_number, nb::arg("c"), R"doc(Look up the clock phase at a cell.

Args:
    c: Cell coordinate.

Returns:
    The clock number of the zone containing the cell.)doc")
        .def("num_clocks", &Lyt::num_clocks, R"doc(Return the number of clock phases per cycle, either 3 or 4.)doc")
        .def("is_regularly_clocked", &Lyt::is_regularly_clocked,
             R"doc(Return True if the scheme is regular and no clock numbers have been overridden.)doc")
        .def("is_clocking_scheme", &Lyt::is_clocking_scheme, nb::arg("name"),
             R"doc(Check the active clocking scheme by name.

Args:
    name: Exact uppercase scheme name without a phase suffix, such as ``2DDWAVE``.

Returns:
    True if the active scheme has this name.)doc")
        .def(
            "get_clocking_scheme_name", [](const Lyt& lyt) { return std::string{lyt.get_clocking_scheme().name()}; },
            R"doc(Return the uppercase scheme name without a phase suffix, such as ``2DDWAVE`` or ``USE``.

Raises:
    MemoryError: The clocking scheme cannot be copied.)doc")
        .def(
            "replace_clocking_scheme",
            [](Lyt& lyt, const std::string& name)
            {
                if (const auto scheme = fiction::layouts::clocking::get_scheme(name); scheme)
                {
                    lyt.replace_clocking_scheme(*scheme);
                }
                else
                {
                    throw std::invalid_argument("Unknown clocking scheme");
                }
            },
            nb::arg("name"), R"doc(Apply a predefined clocking scheme and discard clock number overrides.

Any synchronization elements stay in place.

Args:
    name: Case-insensitive scheme name. Append 3 or 4 to select a supported
        phase count. BANCS defaults to 3 phases and other schemes to 4.
        ``2DDWAVEHEX`` selects ``2DDWAVE`` on a cell grid.

Raises:
    ValueError: The scheme name or requested phase count is unsupported.
    MemoryError: The new scheme cannot be allocated.)doc");
}
/**
 * @brief Binds the constructors of a cell grid layout with tile-based clocking: an empty layout, a layout of the given
 * axis sizes with open clocking, and a layout clocked by a predefined scheme.
 *
 * @tparam Lyt Cell grid layout type with tile-based clocking.
 * @param cls Python class of `Lyt`.
 */
template <typename Lyt>
void register_clocked_constructors(nb::class_<Lyt, fiction::layouts::cartesian_layout>& cls)
{
    // Keep the GIL for construction and clocking validation; these create no cells.
    cls.def(nb::init<>(), R"doc(Create an empty cell grid with four-phase open clocking and one cell per zone.)doc")
        .def(nb::init<const typename Lyt::extent&>(), nb::arg("extent"),
             R"doc(Create a cell grid with four-phase open clocking and one cell per zone.

Every zone starts at phase zero. Use ``assign_clock_number`` to set individual phases.

Args:
    extent: Axis counts as an extent or a (width, height) or (width, height, layers) tuple.
        QCA keeps the layer count. iNML keeps zero and maps one or two layers to one.

Raises:
    IndexError: The layout would have more than two layers.)doc")
        .def(
            "__init__",
            [](Lyt* self, const typename Lyt::extent& extent, const std::string& scheme_name,
               const std::string& layout_name, const uint16_t tile_size_x, const uint16_t tile_size_y)
            {
                if (const auto scheme = fiction::layouts::clocking::get_scheme(scheme_name); scheme.has_value())
                {
                    std::construct_at(self, extent, *scheme, layout_name, tile_size_x, tile_size_y);
                    return;
                }

                throw std::invalid_argument("Given name does not refer to a supported clocking scheme");
            },
            nb::arg("extent"), nb::arg("clocking_scheme") = "2DDWave", nb::arg("layout_name") = "",
            nb::arg("tile_size_x") = 1u, nb::arg("tile_size_y") = 1u,
            R"doc(Create an empty cell grid with a predefined clocking scheme.

Args:
    extent: Axis counts as an extent or a (width, height) or (width, height, layers) tuple.
        QCA keeps the layer count. iNML keeps zero and maps one or two layers to one.
    clocking_scheme: Case-insensitive scheme name, optionally ending in 3 or 4 to
        select the phase count. Defaults to 2DDWave for this overload.
    layout_name: Name of the new layout. Defaults to an empty string.
    tile_size_x: Cell columns per clock zone, from 1 to 65535. Defaults to 1.
    tile_size_y: Cell rows per clock zone, from 1 to 65535. Defaults to 1.

Raises:
    ValueError: The scheme name or phase count is unsupported, or a tile dimension is zero.
    TypeError: A tile dimension is negative or exceeds 65535.
    IndexError: The layout would have more than two layers.)doc");
}

}  // namespace pyfiction::detail
