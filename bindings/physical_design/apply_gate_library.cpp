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
 * @brief Python bindings for `fiction/physical_design/apply_gate_library.hpp`.
 * @author Marcel Walter (marcelwa)
 * @author Benjamin Hien (hibenj)
 */

#include "fiction/layouts/layout_base.hpp"

#include <fiction/layouts/gate_layout.hpp>
#include <fiction/physical_design/apply_gate_library.hpp>
#include <fiction/technology/fcn/cell_ports.hpp>
#include <fiction/technology/fcn/gate_library.hpp>
#include <fiction/technology/inml/topolinano_library.hpp>
#include <fiction/technology/mol_qca/sim7_mol_library.hpp>
#include <fiction/technology/qca/qca_one_library.hpp>
#include <fiction/technology/sidb/bestagon_library.hpp>
#include <fiction/utils/progress.hpp>

#include <fmt/format.h>

#include <stdexcept>
#include <string>

#include <nanobind/nanobind.h>
#include <nanobind/stl/array.h>          // NOLINT(misc-include-cleaner)
#include <nanobind/stl/function.h>       // NOLINT(misc-include-cleaner)
#include <nanobind/stl/optional.h>       // NOLINT(misc-include-cleaner)
#include <nanobind/stl/pair.h>           // NOLINT(misc-include-cleaner)
#include <nanobind/stl/set.h>            // NOLINT(misc-include-cleaner)
#include <nanobind/stl/shared_ptr.h>     // NOLINT(misc-include-cleaner)
#include <nanobind/stl/string.h>         // NOLINT(misc-include-cleaner)
#include <nanobind/stl/string_view.h>    // NOLINT(misc-include-cleaner): converts callback task names
#include <nanobind/stl/unordered_map.h>  // NOLINT(misc-include-cleaner)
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
 * Apply a gate library and report unsupported gates with their tile coordinates.
 *
 * @tparam GateLibrary Gate library.
 * @tparam GateLyt Source gate-level layout.
 * @param layout Source layout.
 * @param on_progress Receives completed gate mappings.
 * @return The layout type that `GateLibrary` produces.
 * @throws std::invalid_argument If the library cannot implement a gate or its orientation.
 */
template <typename GateLibrary, typename GateLyt>
typename GateLibrary::layout checked_apply_gate_library(const GateLyt&                           layout,
                                                        const fiction::utils::progress_callback& on_progress = {})
{
    try
    {
        return fiction::physical_design::apply_gate_library<GateLibrary>(layout, on_progress);
    }
    catch (const fiction::fcn::unsupported_gate_type_exception<fiction::layouts::layout_base::coordinate>& error)
    {
        throw std::invalid_argument(fmt::format("unsupported gate type at tile {}", error.where()));
    }
    catch (const fiction::fcn::unsupported_gate_orientation_exception<fiction::layouts::layout_base::coordinate,
                                                                      fiction::fcn::port_position>& error)
    {
        throw std::invalid_argument(fmt::format("unsupported gate orientation at tile {}", error.where()));
    }
    catch (const fiction::fcn::unsupported_gate_orientation_exception<fiction::layouts::layout_base::coordinate,
                                                                      fiction::fcn::port_direction>& error)
    {
        throw std::invalid_argument(fmt::format("unsupported gate orientation at tile {}", error.where()));
    }
}

/**
 * @brief Bind a gate library for its supported topology.
 * @tparam GateLibrary Gate library.
 * @tparam GateLyt Source layout.
 * @param m Python module.
 * @param lib_name Library name.
 * @param docstring Python documentation for this library.
 */
template <typename GateLibrary, typename GateLyt>
void register_apply_gate_library(nb::module_& m, const std::string& lib_name, const char* docstring)
{
    m.def(fmt::format("apply_{}_library", lib_name).c_str(), &checked_apply_gate_library<GateLibrary, GateLyt>,
          nb::arg("layout"), nb::arg("on_progress").none() = nb::none(), nb::call_guard<nb::gil_scoped_release>(),
          docstring);
}

}  // namespace detail

/**
 * @brief Register the four supported gate libraries.
 * @param m Python module.
 */
void register_apply_gate_library(nb::module_& m)
{
    detail::register_apply_gate_library<fiction::qca::qca_one_library, fiction::layouts::cartesian_gate_layout>(
        m, "qca_one", R"doc(Map a Cartesian gate layout to QCA cells with the QCA ONE library.

Args:
    layout: Cartesian gate layout to map.
    on_progress: Optional callable receiving ``(task, completed, total)``
        as objects are mapped.

Returns:
    A QCA grid spanning the gate layout, with named input and output
    cells. Each clock zone inherits its tile's clocking and synchronization
    delay, including for cells added later. Crossing wires share a zone
    with the wire below and use the larger delay.

Raises:
    ValueError: If a gate type or orientation is unsupported. The message
        identifies the affected tile.
    OverflowError: If the cell grid exceeds the coordinate range.)doc");
    detail::register_apply_gate_library<fiction::mol_qca::sim7_mol_library, fiction::layouts::cartesian_gate_layout>(
        m, "sim7_mol", R"doc(Map a Cartesian gate layout to molecular QCA cells with the SIM(7) library.

Args:
    layout: Cartesian gate layout to map.
    on_progress: Optional callable receiving ``(task, completed, total)``
        as objects are mapped.

Returns:
    A molecular QCA grid spanning the gate layout, with named input and
    output cells. Cell types encode the library's clock phases.

Raises:
    ValueError: If a gate type or orientation is unsupported. The message
        identifies the affected tile.
    OverflowError: If the cell grid exceeds the coordinate range.)doc");
    detail::register_apply_gate_library<fiction::inml::topolinano_library,
                                        fiction::layouts::shifted_cartesian_gate_layout>(
        m, "topolinano", R"doc(Map a shifted Cartesian gate layout to iNML cells with ToPoliNano.

Args:
    layout: Shifted Cartesian gate layout with staggered columns.
    on_progress: Optional callable receiving ``(task, completed, total)``
        as objects are mapped.

Returns:
    An iNML grid spanning the gate layout, with named input and output
    cells. Its clock zones follow the gate layout's clocking scheme.

Raises:
    ValueError: If the layout shifts rows or a gate type or orientation
        is unsupported.
    OverflowError: If the cell grid exceeds the coordinate range.)doc");
    detail::register_apply_gate_library<fiction::sidb::bestagon_library, fiction::layouts::hexagonal_gate_layout>(
        m, "bestagon", R"doc(Map a pointy-top hexagonal gate layout to SiDBs with Bestagon.

Args:
    layout: Hexagonal gate layout with staggered rows.
    on_progress: Optional callable receiving ``(task, completed, total)``
        as objects are mapped.

Returns:
    An SiDB layout on the H-Si(100)-2x1 surface.

Raises:
    ValueError: If the layout shifts columns or a gate type or orientation
        is unsupported.
    OverflowError: If a mapped cell exceeds the coordinate range.)doc");
}

}  // namespace pyfiction
