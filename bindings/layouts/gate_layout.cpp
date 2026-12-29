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
 * @brief Python bindings for `fiction/layouts/gate_layout.hpp`.
 * @author Marcel Walter (marcelwa)
 * @author Simon Hofmann (simon1hofmann)
 */

#include "fiction/layouts/layout_base.hpp"
#include "pyfiction/types.hpp"  // NOLINT(misc-include-cleaner): preserves coordinate/extent tuple input signatures.

#include <fiction/layouts/arrangement.hpp>
#include <fiction/layouts/bounding_box.hpp>
#include <fiction/layouts/cartesian_layout.hpp>
#include <fiction/layouts/clocking_scheme.hpp>
#include <fiction/layouts/gate_layout.hpp>
#include <fiction/layouts/hexagonal_layout.hpp>
#include <fiction/layouts/io/print_layout.hpp>
#include <fiction/layouts/shifted_cartesian_layout.hpp>

#include <fmt/format.h>

#include <concepts>
#include <cstdint>
#include <memory>
#include <optional>
#include <sstream>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

#include <nanobind/nanobind.h>
#include <nanobind/stl/optional.h>  // NOLINT(misc-include-cleaner): Converts absent objects, input sources, and bounds to None.
#include <nanobind/stl/pair.h>  // NOLINT(misc-include-cleaner): Converts obstruction connections and bounding-box coordinate pairs.
#include <nanobind/stl/string.h>  // NOLINT(misc-include-cleaner): Converts layout names and clocking scheme arguments.
#include <nanobind/stl/string_view.h>  // NOLINT(misc-include-cleaner): Converts Python scheme names to string views.
#include <nanobind/stl/vector.h>  // NOLINT(misc-include-cleaner): Converts ordered ports, interfaces, and coordinate collections.

/**
 * @brief Namespace alias for nanobind.
 */
namespace nb = nanobind;

namespace pyfiction
{

namespace detail
{

/**
 * @brief Registers gate layouts with their owned clocking and obstruction capabilities.
 * @tparam LytBase Coordinate geometry.
 * @tparam GateLyt Gate layout type.
 * @param m Python module.
 * @param topology Name identifying the coordinate geometry.
 */
template <typename LytBase, typename GateLyt>
void register_gate_layout(nb::module_& m, const std::string& topology)
{
    // Keep the GIL for constructors, cached counts, local queries, and mutations; a release adds overhead.
    nb::class_<GateLyt, LytBase> cls(m, fmt::format("{}_gate_layout", topology).c_str(),
                                     R"doc(A clocked grid of logic gates, wires, and primary inputs and outputs.

Moving an object preserves its ID. Methods that need a live object raise
``ValueError`` for a removed object, a stale generation, or an invalid slot.
Use ``contains`` to check an ID. Copies have independent state.

Input ports are numbered from zero in truth-table variable order. Each
connected port counts as a sink, even when several share a source. You can
place objects outside the grid and connect them without enforcing adjacency
or clocking. Data flow queries check both adjacency and clocking.)doc");

    if constexpr (std::derived_from<GateLyt, fiction::layouts::cartesian_layout>)
    {
        cls.def(nb::init<>(), R"doc(Create an empty gate layout with four-phase open clocking.)doc")
            .def(nb::init<const fiction::layouts::layout_base::extent&>(), nb::arg("extent"),
                 R"doc(Create a gate layout with four-phase open clocking.

Every zone starts at phase zero. Use ``assign_clock_number`` to set individual phases.

Args:
    extent: Axis counts as an extent or a (width, height) or (width, height, layers) tuple.

Raises:
    IndexError: The layout would have more than two layers.)doc")
            .def(
                "__init__",
                [](nb::pointer_and_handle<GateLyt> self, const fiction::layouts::layout_base::extent& extent,
                   const std::string& scheme_name, const std::string& layout_name)
                {
                    if (const auto scheme = fiction::layouts::clocking::get_scheme(scheme_name); scheme.has_value())
                    {
                        std::construct_at(self.p, extent, *scheme, layout_name);
                        return;
                    }

                    throw std::invalid_argument("Unknown clocking scheme");
                },
                nb::arg("extent"), nb::arg("clocking_scheme") = "2DDWave", nb::arg("layout_name") = "",
                R"doc(Create a gate layout with a predefined clocking scheme.

Args:
    extent: Axis counts as an extent or a (width, height) or (width, height, layers) tuple.
    clocking_scheme: Case-insensitive scheme name, optionally ending in 3 or 4 to
        select the phase count. Defaults to 2DDWave for this overload.
    layout_name: Name for the layout. Defaults to an empty string.

Raises:
    ValueError: The clocking scheme name or requested phase count is unsupported.
    IndexError: The layout would have more than two layers.)doc");
    }
    else
    {
        cls.def(nb::init<fiction::layouts::arrangement>(), nb::arg("arrangement"),
                R"doc(Create an empty gate layout with four-phase open clocking.

Args:
    arrangement: Which rows or columns to shift.)doc")
            .def(nb::init<fiction::layouts::arrangement, const fiction::layouts::layout_base::extent&>(),
                 nb::arg("arrangement"), nb::arg("extent"), R"doc(Create a gate layout with four-phase open clocking.

Every zone starts at phase zero. Use ``assign_clock_number`` to set individual phases.

Args:
    arrangement: Which rows or columns to shift.
    extent: Axis counts as an extent or a (width, height) or (width, height, layers) tuple.

Raises:
    IndexError: The layout would have more than two layers.)doc")
            .def(
                "__init__",
                [](nb::pointer_and_handle<GateLyt> self, const fiction::layouts::arrangement a,
                   const fiction::layouts::layout_base::extent& extent, const std::string& scheme_name,
                   const std::string& layout_name)
                {
                    // only hexagonal layouts take their arrangement into account for clocking scheme lookup
                    if (const auto scheme = fiction::layouts::clocking::get_scheme(
                            scheme_name, (std::derived_from<GateLyt, fiction::layouts::hexagonal_layout> &&
                                          !std::derived_from<GateLyt, fiction::layouts::shifted_cartesian_layout>) ?
                                             std::optional{a} :
                                             std::nullopt);
                        scheme.has_value())
                    {
                        std::construct_at(self.p, a, extent, *scheme, layout_name);
                        return;
                    }

                    throw std::invalid_argument("Unknown clocking scheme");
                },
                nb::arg("arrangement"), nb::arg("extent"), nb::arg("clocking_scheme") = "2DDWave",
                nb::arg("layout_name") = "",
                R"doc(Create a gate layout with a predefined clocking scheme.

Args:
    arrangement: Which rows or columns to shift.
    extent: Axis counts as an extent or a (width, height) or (width, height, layers) tuple.
    clocking_scheme: Case-insensitive scheme name, optionally ending in 3 or 4 to
        select the phase count. Defaults to 2DDWave for this overload.
    layout_name: Name for the layout. Defaults to an empty string.

Raises:
    ValueError: The clocking scheme name or requested phase count is unsupported.
    IndexError: The layout would have more than two layers.)doc");
    }

    cls.def("assign_clock_number", &GateLyt::assign_clock_number, nb::arg("cz"), nb::arg("cn"),
            R"doc(Override the phase of a clock zone.

Args:
    cz: Clock zone coordinate. The layer index is ignored.
    cn: Clock number from 0 to 255, reduced modulo the number of phases.

Raises:
    TypeError: The clock number is outside the range 0 to 255.
    MemoryError: The clock override cannot be allocated.)doc")
        .def("get_clock_number", &GateLyt::get_clock_number, nb::arg("cz"), R"doc(Look up a clock phase.

Args:
    cz: Clock zone coordinate. The layer index is ignored.

Returns:
    The clock number for this row and column, including any override.)doc")
        .def("num_clocks", &GateLyt::num_clocks, R"doc(Return the number of clock phases per cycle, either 3 or 4.)doc")
        .def("is_regularly_clocked", &GateLyt::is_regularly_clocked,
             R"doc(Return True if the scheme is regular and no clock numbers have been overridden.)doc")

        .def("is_clocking_scheme", &GateLyt::is_clocking_scheme, nb::arg("name"),
             R"doc(Check the active clocking scheme by name.

Args:
    name: Exact uppercase scheme name without a phase suffix, such as ``2DDWAVE``.

Returns:
    True if the active scheme has this name.)doc")
        .def(
            "get_clocking_scheme_name", [](const GateLyt& lyt) { return lyt.get_clocking_scheme().name(); },
            R"doc(Return the uppercase scheme name without a phase suffix, such as ``2DDWAVE`` or ``USE``.)doc")

        .def("is_incoming_clocked", &GateLyt::is_incoming_clocked, nb::arg("cz1"), nb::arg("cz2"),
             R"doc(Check whether clocking permits flow from cz2 into cz1.

Args:
    cz1: Receiving zone.
    cz2: Sending zone.

Returns:
    True for distinct coordinates if the phase of cz1 is one greater than
    that of cz2 modulo ``num_clocks()``, or either has a synchronization element.)doc")
        .def("is_outgoing_clocked", &GateLyt::is_outgoing_clocked, nb::arg("cz1"), nb::arg("cz2"),
             R"doc(Check whether clocking permits flow from cz1 into cz2.

Args:
    cz1: Sending zone.
    cz2: Receiving zone.

Returns:
    True for distinct coordinates if the phase of cz2 is one greater than
    that of cz1 modulo ``num_clocks()``, or either has a synchronization element.)doc")

        .def("incoming_clocked_zones", &GateLyt::incoming_clocked_zones, nb::arg("cz"),
             R"doc(Find neighbors that can drive this zone.

Args:
    cz: Clock zone coordinate.

Returns:
    A list of adjacent zones whose clocking permits incoming signals, regardless of occupancy.)doc")
        .def("outgoing_clocked_zones", &GateLyt::outgoing_clocked_zones, nb::arg("cz"),
             R"doc(Find neighbors that this zone can drive.

Args:
    cz: Clock zone coordinate.

Returns:
    A list of adjacent zones whose clocking permits outgoing signals, regardless of occupancy.)doc")

        .def("in_degree", &GateLyt::in_degree, nb::arg("cz"), R"doc(Count possible incoming directions.

Args:
    cz: Clock zone coordinate.

Returns:
    The number of adjacent zones that can drive this zone under the current clocking.)doc")
        .def("out_degree", &GateLyt::out_degree, nb::arg("cz"), R"doc(Count possible outgoing directions.

Args:
    cz: Clock zone coordinate.

Returns:
    The number of adjacent zones this zone can drive under the current clocking.)doc")
        .def("degree", &GateLyt::degree, nb::arg("cz"), R"doc(Count distinct clock-compatible neighbors.

Args:
    cz: Clock zone coordinate.

Returns:
    The number of neighbors allowing flow in either direction. Bidirectional neighbors count once.)doc")

        .def(
            "replace_clocking_scheme",
            [](GateLyt& lyt, const std::string& name)
            {
                if (const auto scheme = fiction::layouts::clocking::get_scheme(
                        name,
                        []([[maybe_unused]] const GateLyt& layout) -> std::optional<fiction::layouts::arrangement>
                        {
                            if constexpr ((std::derived_from<GateLyt, fiction::layouts::hexagonal_layout> &&
                                           !std::derived_from<GateLyt, fiction::layouts::shifted_cartesian_layout>))
                            {
                                return layout.get_arrangement();
                            }
                            else
                            {
                                return std::nullopt;
                            }
                        }(lyt));
                    scheme)
                {
                    lyt.replace_clocking_scheme(*scheme);
                }
                else
                {
                    throw std::invalid_argument("Unknown clocking scheme");
                }
            },
            nb::arg("name"),
            R"doc(Change the scheme and discard clock number overrides. Synchronization elements stay in place.

Args:
    name: Case-insensitive scheme name. Append 3 or 4 to select a supported
        phase count. BANCS defaults to 3 phases and other schemes to 4.
        ``2DDWAVEHEX`` selects ``2DDWAVE`` on non-hexagonal layouts.

Raises:
    ValueError: The clocking scheme name or requested phase count is unsupported.
    MemoryError: The new scheme cannot be allocated.)doc")
        .def("obstruct_coordinate", &GateLyt::obstruct_coordinate, nb::arg("c"), R"doc(Block a position for routing.

Args:
    c: Coordinate to block.

Raises:
    MemoryError: The restriction cannot be allocated.)doc")
        .def("obstruct_connection", &GateLyt::obstruct_connection, nb::arg("src"), nb::arg("tgt"),
             R"doc(Block a directed routing step without changing the reverse direction.

Args:
    src: Starting coordinate.
    tgt: Destination coordinate.

Raises:
    MemoryError: The restriction cannot be allocated.)doc")
        .def("clear_obstructed_coordinate", &GateLyt::clear_obstructed_coordinate, nb::arg("c"),
             R"doc(Remove an explicit position restriction if present.

Args:
    c: Coordinate to unblock.)doc")
        .def("clear_obstructed_connection", &GateLyt::clear_obstructed_connection, nb::arg("src"), nb::arg("tgt"),
             R"doc(Remove an explicit directed restriction if present.

Args:
    src: Starting coordinate.
    tgt: Destination coordinate.)doc")
        .def("clear_obstructed_coordinates", &GateLyt::clear_obstructed_coordinates,
             R"doc(Remove all explicit position restrictions and leave connection restrictions in place.)doc")
        .def("clear_obstructed_connections", &GateLyt::clear_obstructed_connections,
             R"doc(Remove all explicit connection restrictions and leave position restrictions in place.)doc")
        .def(
            "obstructed_coordinates",
            [](const GateLyt& lyt)
            {
                std::vector<typename GateLyt::tile> coordinates{};
                lyt.foreach_obstructed_coordinate([&coordinates](const auto& c) { coordinates.push_back(c); });
                return coordinates;
            },
            R"doc(Return a list of explicitly blocked coordinates in unspecified order.)doc",
            nb::call_guard<nb::gil_scoped_release>())
        .def(
            "obstructed_connections",
            [](const GateLyt& lyt)
            {
                std::vector<std::pair<typename GateLyt::tile, typename GateLyt::tile>> connections{};
                lyt.foreach_obstructed_connection([&connections](const auto& source, const auto& target)
                                                  { connections.emplace_back(source, target); });
                return connections;
            },
            R"doc(Return a list of explicitly blocked (source, destination) pairs in unspecified order.)doc",
            nb::call_guard<nb::gil_scoped_release>())
        .def("is_obstructed_coordinate", &GateLyt::is_obstructed_coordinate, nb::arg("c"),
             R"doc(Check whether a tile is blocked for routing.

Args:
    c: Tile coordinate.

Returns:
    True if the tile is occupied or explicitly blocked.)doc")
        .def("is_obstructed_connection", &GateLyt::is_obstructed_connection, nb::arg("src"), nb::arg("tgt"),
             R"doc(Check whether a directed step is blocked for routing.

Args:
    src: Starting coordinate.
    tgt: Destination coordinate.

Returns:
    True if the step is explicitly blocked or already carries a physical signal.)doc")

        .def("create_pi", &GateLyt::create_pi, nb::arg("name"), nb::arg("t"), R"doc(Place a primary input.

Args:
    name: Input name.
    t: Placement coordinate.

Returns:
    The new input ID.

Raises:
    ValueError: The tile is occupied.)doc")
        .def("create_po",
             nb::overload_cast<typename GateLyt::object_id, const std::string&,
                               const fiction::layouts::layout_base::coordinate&>(&GateLyt::create_po),
             nb::arg("s"), nb::arg("name"), nb::arg("t"), R"doc(Place a primary output and connect its input.

Args:
    s: ID of the object driving this output.
    name: Output name.
    t: Placement coordinate.

Returns:
    The new output ID.

Raises:
    ValueError: The tile is occupied or the source ID is invalid.)doc")
        .def("is_pi", &GateLyt::is_pi, nb::arg("n"), R"doc(Check whether an object is a primary input.

Args:
    n: Object ID.

Returns:
    True for an input terminal.

Raises:
    ValueError: The ID does not refer to a live object in this layout.)doc")
        .def("is_po", &GateLyt::is_po, nb::arg("n"), R"doc(Check whether an object is a primary output.

Args:
    n: Object ID.

Returns:
    True for an output terminal.

Raises:
    ValueError: The ID does not refer to a live object in this layout.)doc")
        .def("is_pi_tile", &GateLyt::is_pi_tile, nb::arg("t"), R"doc(Check a tile for a primary input.

Args:
    t: Tile coordinate.

Returns:
    True if an input terminal occupies the tile.)doc")
        .def("is_po_tile", &GateLyt::is_po_tile, nb::arg("t"), R"doc(Check a tile for a primary output.

Args:
    t: Tile coordinate.

Returns:
    True if an output terminal occupies the tile.)doc")

        .def("is_inv", &GateLyt::is_inv, R"doc(Check for an inverter.

Args:
    arg: Object ID, passed positionally.

Returns:
    True if the object negates its input.

Raises:
    ValueError: The ID does not refer to a live object in this layout.)doc")
        .def("is_and", &GateLyt::is_and, R"doc(Check for an AND gate.

Args:
    arg: Object ID, passed positionally.

Returns:
    True if the object computes the conjunction of two inputs.

Raises:
    ValueError: The ID does not refer to a live object in this layout.)doc")
        .def("is_nand", &GateLyt::is_nand, R"doc(Check for a NAND gate.

Args:
    arg: Object ID, passed positionally.

Returns:
    True if the object computes the negated conjunction of two inputs.

Raises:
    ValueError: The ID does not refer to a live object in this layout.)doc")
        .def("is_or", &GateLyt::is_or, R"doc(Check for an OR gate.

Args:
    arg: Object ID, passed positionally.

Returns:
    True if the object computes the disjunction of two inputs.

Raises:
    ValueError: The ID does not refer to a live object in this layout.)doc")
        .def("is_nor", &GateLyt::is_nor, R"doc(Check for a NOR gate.

Args:
    arg: Object ID, passed positionally.

Returns:
    True if the object computes the negated disjunction of two inputs.

Raises:
    ValueError: The ID does not refer to a live object in this layout.)doc")
        .def("is_xor", &GateLyt::is_xor, R"doc(Check for an XOR gate.

Args:
    arg: Object ID, passed positionally.

Returns:
    True if the object computes the exclusive OR of two inputs.

Raises:
    ValueError: The ID does not refer to a live object in this layout.)doc")
        .def("is_xnor", &GateLyt::is_xnor, R"doc(Check for an XNOR gate.

Args:
    arg: Object ID, passed positionally.

Returns:
    True if the object tests its two inputs for equality.

Raises:
    ValueError: The ID does not refer to a live object in this layout.)doc")
        .def("is_lt", &GateLyt::is_lt, R"doc(Check for a less-than gate.

Args:
    arg: Object ID, passed positionally.

Returns:
    True if the object tests whether the second input is less than the first.

Raises:
    ValueError: The ID does not refer to a live object in this layout.)doc")
        .def("is_le", &GateLyt::is_le, R"doc(Check for a less-than-or-equal gate.

Args:
    arg: Object ID, passed positionally.

Returns:
    True if the object tests whether the second input is at most the first.

Raises:
    ValueError: The ID does not refer to a live object in this layout.)doc")
        .def("is_gt", &GateLyt::is_gt, R"doc(Check for a greater-than gate.

Args:
    arg: Object ID, passed positionally.

Returns:
    True if the object tests whether the second input is greater than the first.

Raises:
    ValueError: The ID does not refer to a live object in this layout.)doc")
        .def("is_ge", &GateLyt::is_ge, R"doc(Check for a greater-than-or-equal gate.

Args:
    arg: Object ID, passed positionally.

Returns:
    True if the object tests whether the second input is at least the first.

Raises:
    ValueError: The ID does not refer to a live object in this layout.)doc")
        .def("is_maj", &GateLyt::is_maj, R"doc(Check for a majority gate.

Args:
    arg: Object ID, passed positionally.

Returns:
    True if the object computes the majority of three inputs.

Raises:
    ValueError: The ID does not refer to a live object in this layout.)doc")
        .def("is_fanout", &GateLyt::is_fanout, R"doc(Check for a branching buffer.

Args:
    arg: Object ID, passed positionally.

Returns:
    True if the object computes the identity function and drives more than one input port.

Raises:
    ValueError: The ID does not refer to a live object in this layout.)doc")
        .def("is_buf", &GateLyt::is_buf, R"doc(Check the buffer function.

Args:
    arg: Object ID, passed positionally.

Returns:
    True if the object passes a single input through unchanged.

Raises:
    ValueError: The ID does not refer to a live object in this layout.)doc")
        .def("is_wire", &GateLyt::is_wire, R"doc(Check the object role.

Args:
    arg: Object ID, passed positionally.

Returns:
    True if the object is a wire.

Raises:
    ValueError: The ID does not refer to a live object in this layout.)doc")

        .def("set_layout_name", &GateLyt::set_layout_name, nb::arg("name"), R"doc(Rename the layout.

Args:
    name: New layout name. Use an empty string to clear it.)doc")
        .def("get_layout_name", &GateLyt::get_layout_name,
             R"doc(Return the layout name, or an empty string if unnamed.)doc")
        .def("clone", &GateLyt::clone, R"doc(Copy the grid, clocking, restrictions, and all placed objects.

Returns:
    An independent layout with the same object IDs and connections.)doc",
             nb::call_guard<nb::gil_scoped_release>())
        .def("__copy__", &GateLyt::clone, R"doc(Copy the layout and its contents.

Returns:
    An independent layout.)doc",
             nb::call_guard<nb::gil_scoped_release>())
        .def(
            "__deepcopy__", [](const GateLyt& lyt, const nb::dict&) { return lyt.clone(); }, nb::arg("memo"),
            R"doc(Copy the layout and its contents.

Args:
    memo: Dictionary supplied by copy.deepcopy.

Returns:
    An independent layout.)doc",
            nb::call_guard<nb::gil_scoped_release>())
        .def("set_input_name", &GateLyt::set_input_name, nb::arg("index"), nb::arg("name"),
             R"doc(Rename a primary input.

Args:
    index: Zero-based position in the declared input order.
    name: New name. Use an empty string to remove the name.

Raises:
    IndexError: The input index is out of range.)doc")
        .def("get_input_name", &GateLyt::get_input_name, nb::arg("index"), R"doc(Look up a primary input name.

Args:
    index: Zero-based position in the declared input order.

Returns:
    The input name, or an empty string if unnamed.

Raises:
    IndexError: The input index is out of range.)doc")
        .def("set_output_name", &GateLyt::set_output_name, nb::arg("index"), nb::arg("name"),
             R"doc(Rename a primary output.

Args:
    index: Zero-based position in the declared output order.
    name: New name. Use an empty string to remove the name.

Raises:
    IndexError: The output index is out of range.)doc")
        .def("get_output_name", &GateLyt::get_output_name, nb::arg("index"), R"doc(Look up a primary output name.

Args:
    index: Zero-based position in the declared output order.

Returns:
    The output name, or an empty string if unnamed.

Raises:
    IndexError: The output index is out of range.)doc")
        .def("get_name", nb::overload_cast<typename GateLyt::object_id>(&GateLyt::get_name, nb::const_),
             nb::arg("object"), R"doc(Look up a placed object by ID.

Args:
    object: ID of the object in this layout.

Returns:
    The object name, or an empty string if unnamed.

Raises:
    ValueError: The ID does not refer to a live object in this layout.)doc")

        .def("create_buf",
             nb::overload_cast<typename GateLyt::object_id, const fiction::layouts::layout_base::coordinate&>(
                 &GateLyt::create_buf),
             nb::arg("a"), nb::arg("t"), R"doc(Place a wire driven by an existing object.

Args:
    a: Source object ID.
    t: Placement coordinate.

Returns:
    The new wire ID.

Raises:
    ValueError: The tile is occupied or the source ID is invalid.)doc")
        .def("create_not", &GateLyt::create_not, nb::arg("a"), nb::arg("t"), R"doc(Place an inverter.

Args:
    a: Input object ID.
    t: Placement coordinate.

Returns:
    The new inverter ID.

Raises:
    ValueError: The tile is occupied or the input ID is invalid.)doc")
        .def("create_and", &GateLyt::create_and, nb::arg("a"), nb::arg("b"), nb::arg("t"),
             R"doc(Place a two-input AND gate.

Args:
    a: First input object ID.
    b: Second input object ID.
    t: Placement coordinate.

Returns:
    The new gate ID.

Raises:
    ValueError: The tile is occupied or an input ID is invalid.)doc")
        .def("create_nand", &GateLyt::create_nand, nb::arg("a"), nb::arg("b"), nb::arg("t"),
             R"doc(Place a two-input NAND gate.

Args:
    a: First input object ID.
    b: Second input object ID.
    t: Placement coordinate.

Returns:
    The new gate ID.

Raises:
    ValueError: The tile is occupied or an input ID is invalid.)doc")
        .def("create_or", &GateLyt::create_or, nb::arg("a"), nb::arg("b"), nb::arg("t"),
             R"doc(Place a two-input OR gate.

Args:
    a: First input object ID.
    b: Second input object ID.
    t: Placement coordinate.

Returns:
    The new gate ID.

Raises:
    ValueError: The tile is occupied or an input ID is invalid.)doc")
        .def("create_nor", &GateLyt::create_nor, nb::arg("a"), nb::arg("b"), nb::arg("t"),
             R"doc(Place a two-input NOR gate.

Args:
    a: First input object ID.
    b: Second input object ID.
    t: Placement coordinate.

Returns:
    The new gate ID.

Raises:
    ValueError: The tile is occupied or an input ID is invalid.)doc")
        .def("create_xor", &GateLyt::create_xor, nb::arg("a"), nb::arg("b"), nb::arg("t"),
             R"doc(Place a two-input XOR gate.

Args:
    a: First input object ID.
    b: Second input object ID.
    t: Placement coordinate.

Returns:
    The new gate ID.

Raises:
    ValueError: The tile is occupied or an input ID is invalid.)doc")
        .def("create_xnor", &GateLyt::create_xnor, nb::arg("a"), nb::arg("b"), nb::arg("t"),
             R"doc(Place a two-input XNOR gate.

Args:
    a: First input object ID.
    b: Second input object ID.
    t: Placement coordinate.

Returns:
    The new gate ID.

Raises:
    ValueError: The tile is occupied or an input ID is invalid.)doc")
        .def("create_lt", &GateLyt::create_lt, nb::arg("a"), nb::arg("b"), nb::arg("t"),
             R"doc(Place a gate that computes ``b < a``.

Args:
    a: First input object ID.
    b: Second input object ID.
    t: Placement coordinate.

Returns:
    The new gate ID.

Raises:
    ValueError: The tile is occupied or an input ID is invalid.)doc")
        .def("create_le", &GateLyt::create_le, nb::arg("a"), nb::arg("b"), nb::arg("t"),
             R"doc(Place a gate that computes ``b <= a``.

Args:
    a: First input object ID.
    b: Second input object ID.
    t: Placement coordinate.

Returns:
    The new gate ID.

Raises:
    ValueError: The tile is occupied or an input ID is invalid.)doc")
        .def("create_gt", &GateLyt::create_gt, nb::arg("a"), nb::arg("b"), nb::arg("t"),
             R"doc(Place a gate that computes ``b > a``.

Args:
    a: First input object ID.
    b: Second input object ID.
    t: Placement coordinate.

Returns:
    The new gate ID.

Raises:
    ValueError: The tile is occupied or an input ID is invalid.)doc")
        .def("create_ge", &GateLyt::create_ge, nb::arg("a"), nb::arg("b"), nb::arg("t"),
             R"doc(Place a gate that computes ``b >= a``.

Args:
    a: First input object ID.
    b: Second input object ID.
    t: Placement coordinate.

Returns:
    The new gate ID.

Raises:
    ValueError: The tile is occupied or an input ID is invalid.)doc")
        .def("create_maj", &GateLyt::create_maj, nb::arg("a"), nb::arg("b"), nb::arg("c"), nb::arg("t"),
             R"doc(Place a gate that outputs the majority of its three inputs.

Args:
    a: First input object ID.
    b: Second input object ID.
    c: Third input object ID.
    t: Placement coordinate.

Returns:
    The new gate ID.

Raises:
    ValueError: The tile is occupied or an input ID is invalid.)doc")

        .def("num_pis", &GateLyt::num_pis, R"doc(Return the number of primary inputs.)doc")
        .def("num_pos", &GateLyt::num_pos, R"doc(Return the number of primary outputs.)doc")
        .def("num_gates", &GateLyt::num_gates,
             R"doc(Return the number of logic gates, excluding wires and terminals.)doc")
        .def("num_wires", &GateLyt::num_wires, R"doc(Return the number of wires, including branching wires.)doc")
        .def("num_crossings", &GateLyt::num_crossings,
             R"doc(Return the number of wires on layer one directly above occupied ground tiles.)doc")
        .def("is_empty", &GateLyt::is_empty, R"doc(Return True if there are no placed objects.)doc")

        // A truth-table argument implies that synthesis is loaded. Import synthesis only when returning a table;
        // importing it during layouts registration would create a cycle through networks.
        .def("create_gate", &GateLyt::create_gate, nb::arg("inputs"), nb::arg("function"), nb::arg("t"),
             nb::sig(
                 "def create_gate(self, inputs: collections.abc.Sequence[layout_object_id], function: "
                 "mnt.pyfiction.synthesis.dynamic_truth_table, t: mnt.pyfiction.layouts.coordinate | tuple[int, int] | "
                 "tuple[int, int, int]) -> "
                 "layout_object_id"),
             R"doc(Place a gate defined by a truth table.

Args:
    inputs: Source IDs in truth-table variable order. Omitted trailing ports remain disconnected.
    function: Truth table defining the gate function and the number of input ports.
    t: Placement coordinate.

Returns:
    The new object ID. The one-input identity function creates a wire.

Raises:
    ValueError: The tile is occupied, an input ID is invalid, or there are too many inputs.)doc")
        .def(
            "object_function",
            [](const GateLyt& lyt, const typename GateLyt::object_id id)
            {
                // Keep the GIL: importing synthesis accesses Python module state.
                nb::module_::import_("mnt.pyfiction.synthesis");
                return lyt.object_function(id);
            },
            nb::arg("object"),
            nb::sig(
                "def object_function(self, object: layout_object_id) -> mnt.pyfiction.synthesis.dynamic_truth_table"),
            R"doc(Look up the Boolean function of an object.

Args:
    object: ID of the object in this layout.

Returns:
    The dynamic truth table for the object.

Raises:
    ValueError: The ID does not refer to a live object in this layout.)doc")
        .def("size", &GateLyt::size,
             R"doc(Return the number of placed objects, including gates, wires, and terminals.)doc")
        .def("fanin_size", &GateLyt::fanin_size, nb::arg("object"), R"doc(Count connected input ports.

Args:
    object: ID of the object in this layout.

Returns:
    The number of connected inputs, counting repeated sources separately.

Raises:
    ValueError: The ID does not refer to a live object in this layout.)doc")
        .def("fanout_size", &GateLyt::fanout_size, nb::arg("object"), R"doc(Count the input ports driven by an object.

Args:
    object: ID of the object in this layout.

Returns:
    The number of sinks, counting multiple ports on the same destination separately.

Raises:
    ValueError: The ID does not refer to a live object in this layout.)doc")
        .def("input_count", &GateLyt::input_count, nb::arg("object"), R"doc(Look up the number of input ports.

Args:
    object: ID of the object in this layout.

Returns:
    The total number of ports, including disconnected ones.

Raises:
    ValueError: The ID does not refer to a live object in this layout.)doc")
        .def("find_object", &GateLyt::find_object, nb::arg("t"), R"doc(Look up a tile occupant.

Args:
    t: Tile coordinate.

Returns:
    The object ID, or None if the tile is empty.)doc")
        .def("contains", &GateLyt::contains, nb::arg("object"),
             R"doc(Check an object ID without raising an exception for a stale ID.

Args:
    object: ID of the object in this layout.

Returns:
    True if the index and generation identify a live object in this layout.)doc")
        .def("get_tile", &GateLyt::get_tile, nb::arg("object"), R"doc(Locate a placed object.

Args:
    object: ID of the object in this layout.

Returns:
    The coordinate of the occupied tile.

Raises:
    ValueError: The ID does not refer to a live object in this layout.)doc")
        .def("source", &GateLyt::source, nb::arg("input"), R"doc(Look up the driver of an input port.

Args:
    input: Destination input port.

Returns:
    The source object ID, or None if disconnected.

Raises:
    ValueError: An object ID does not refer to a live object in this layout.
    IndexError: The input index exceeds the destination's input range.)doc")
        .def("connect", &GateLyt::connect, nb::arg("source"), nb::arg("input"),
             R"doc(Connect a source to an input port, replacing any existing connection.

Args:
    source: ID of the object supplying the signal.
    input: Destination input port.

Raises:
    ValueError: An object ID does not refer to a live object in this layout.
    IndexError: The input index exceeds the destination's input range.)doc")
        .def("disconnect", &GateLyt::disconnect, nb::arg("input"),
             R"doc(Remove the connection to an input port if present.

Args:
    input: Destination input port.

Raises:
    ValueError: An object ID does not refer to a live object in this layout.
    IndexError: The input index exceeds the destination's input range.)doc")
        .def("remove", &GateLyt::remove, nb::arg("object"),
             R"doc(Delete an object and its connections, invalidating its ID.

Args:
    object: ID of the object in this layout.

Raises:
    ValueError: The ID does not refer to a live object in this layout.)doc")
        .def("move_object", &GateLyt::move_object, nb::arg("object"), nb::arg("t"),
             R"doc(Move an object without changing its ID or connections.

Args:
    object: ID of the object in this layout.
    t: Destination coordinate.

Returns:
    The original object ID.

Raises:
    ValueError: The ID is invalid or another object occupies the destination.)doc")
        .def("pi_at", &GateLyt::pi_at, nb::arg("index"), R"doc(Look up a primary input by position.

Args:
    index: Zero-based position in the declared input order.

Returns:
    The input object ID.

Raises:
    IndexError: The input index is out of range.)doc")
        .def("po_at", &GateLyt::po_at, nb::arg("index"), R"doc(Look up a primary output by position.

Args:
    index: Zero-based position in the declared output order.

Returns:
    The output object ID.

Raises:
    IndexError: The output index is out of range.)doc")
        .def(
            "set_input_order", [](GateLyt& lyt, const std::vector<typename GateLyt::object_id>& order)
            { lyt.set_input_order(order); }, nb::arg("order"), R"doc(Set the declared primary input order.

Args:
    order: Sequence containing each primary input ID exactly once.

Raises:
    ValueError: The sequence is not a permutation of all primary input IDs.)doc",
            nb::call_guard<nb::gil_scoped_release>())
        .def(
            "set_output_order", [](GateLyt& lyt, const std::vector<typename GateLyt::object_id>& order)
            { lyt.set_output_order(order); }, nb::arg("order"), R"doc(Set the declared primary output order.

Args:
    order: Sequence containing each primary output ID exactly once.

Raises:
    ValueError: The sequence is not a permutation of all primary output IDs.)doc",
            nb::call_guard<nb::gil_scoped_release>())
        .def("create_po",
             nb::overload_cast<const std::string&, const fiction::layouts::layout_base::coordinate&>(
                 &GateLyt::create_po),
             nb::arg("name"), nb::arg("t"), R"doc(Place a primary output with a disconnected input.

Args:
    name: Output name.
    t: Placement coordinate.

Returns:
    The new output ID.

Raises:
    ValueError: The tile is occupied.)doc")
        .def("create_buf", nb::overload_cast<const fiction::layouts::layout_base::coordinate&>(&GateLyt::create_buf),
             nb::arg("t"), R"doc(Place a wire with a disconnected input.

Args:
    t: Placement coordinate.

Returns:
    The new wire ID.

Raises:
    ValueError: The tile is occupied.)doc")
        .def("set_name", nb::overload_cast<typename GateLyt::object_id, const std::string&>(&GateLyt::set_name),
             nb::arg("object"), nb::arg("name"), R"doc(Rename a placed object.

Args:
    object: ID of the object in this layout.
    name: New name. Use an empty string to remove the name.

Raises:
    ValueError: The ID does not refer to a live object in this layout.)doc")
        .def(
            "inputs",
            [](const GateLyt& lyt, const typename GateLyt::object_id object)
            {
                /** @brief Number of ordered input slots. */
                const auto                                              input_count = lyt.input_count(object);
                std::vector<std::optional<typename GateLyt::object_id>> inputs{};
                inputs.reserve(input_count);
                for (uint32_t i = 0; i < input_count; ++i)
                {
                    inputs.push_back(lyt.source({object, i}));
                }
                return inputs;
            },
            nb::arg("object"), R"doc(List the sources connected to an object.

Args:
    object: ID of the object in this layout.

Returns:
    A list of source IDs in port order, with None for each disconnected port.

Raises:
    ValueError: The ID does not refer to a live object in this layout.)doc",
            nb::call_guard<nb::gil_scoped_release>())
        .def(
            "sinks",
            [](const GateLyt& lyt, const typename GateLyt::object_id object)
            {
                std::vector<typename GateLyt::input_port> sinks{};
                sinks.reserve(lyt.fanout_size(object));
                lyt.foreach_sink(object, [&](const auto& input) { sinks.push_back(input); });
                return sinks;
            },
            nb::arg("object"), R"doc(List the ports driven by an object, regardless of physical routing constraints.

Args:
    object: ID of the object in this layout.

Returns:
    A list of destination input ports in unspecified order. Several ports can belong to one destination.

Raises:
    ValueError: The ID does not refer to a live object in this layout.)doc",
            nb::call_guard<nb::gil_scoped_release>())
        .def("clear_tile", &GateLyt::clear_tile, nb::arg("t"),
             R"doc(Remove the occupant and all its connections if the tile is occupied.

Args:
    t: Tile coordinate.)doc")

        .def("is_gate_tile", &GateLyt::is_gate_tile, nb::arg("t"), R"doc(Check a tile for logic.

Args:
    t: Tile coordinate.

Returns:
    True if a logic gate occupies the tile.)doc")
        .def("is_wire_tile", &GateLyt::is_wire_tile, nb::arg("t"), R"doc(Check a tile for wiring.

Args:
    t: Tile coordinate.

Returns:
    True if a wire occupies the tile.)doc")
        .def("is_empty_tile", &GateLyt::is_empty_tile, nb::arg("t"), R"doc(Check a tile for occupancy.

Args:
    t: Tile coordinate.

Returns:
    True if the tile contains no object.)doc")

        .def(
            "pis",
            [](const GateLyt& lyt)
            {
                std::vector<typename GateLyt::object_id> pis{};
                pis.reserve(lyt.num_pis());
                lyt.foreach_pi([&pis](const auto& pi) { pis.push_back(pi); });
                return pis;
            },
            R"doc(Return the list of primary input IDs in declared order.)doc",
            nb::call_guard<nb::gil_scoped_release>())
        .def(
            "pos",
            [](const GateLyt& lyt)
            {
                std::vector<typename GateLyt::object_id> pos{};
                pos.reserve(lyt.num_pos());
                lyt.foreach_po([&pos](const auto& po) { pos.push_back(po); });
                return pos;
            },
            R"doc(Return the list of primary output IDs in declared order.)doc",
            nb::call_guard<nb::gil_scoped_release>())
        .def(
            "gates",
            [](const GateLyt& lyt)
            {
                std::vector<typename GateLyt::object_id> gates{};
                gates.reserve(lyt.num_gates());
                lyt.foreach_gate([&gates](const auto& g) { gates.push_back(g); });
                return gates;
            },
            R"doc(Return a list of logic gate IDs, excluding wires and terminals.)doc",
            nb::call_guard<nb::gil_scoped_release>())
        .def(
            "wires",
            [](const GateLyt& lyt)
            {
                std::vector<typename GateLyt::object_id> wires{};
                wires.reserve(lyt.num_wires());
                lyt.foreach_wire([&wires](const auto& w) { wires.push_back(w); });
                return wires;
            },
            R"doc(Return a list of wire IDs, including branching wires.)doc", nb::call_guard<nb::gil_scoped_release>())

        .def(
            "incoming_data_flow", [](const GateLyt& layout, const fiction::layouts::layout_base::coordinate& tile)
            { return layout.template incoming_data_flow<true>(tile); }, nb::arg("t"),
            R"doc(List physically adjacent sources that satisfy the clocking rules.

Args:
    t: Tile coordinate.

Returns:
    A list of source coordinates in input order. Repeated connections give repeated coordinates.)doc")

        .def(
            "outgoing_data_flow", [](const GateLyt& layout, const fiction::layouts::layout_base::coordinate& tile)
            { return layout.template outgoing_data_flow<true>(tile); }, nb::arg("t"),
            R"doc(List physically adjacent destinations that satisfy the clocking rules.

Args:
    t: Tile coordinate.

Returns:
    A list of destination coordinates in unspecified order, repeated once per connected input port.)doc")

        .def(
            "is_incoming_signal",
            [](const GateLyt& layout, const fiction::layouts::layout_base::coordinate& tile,
               const std::optional<fiction::layouts::layout_base::coordinate>& source)
            { return layout.template is_incoming_signal<true>(tile, source); },
            nb::arg("t"), nb::arg("s"), R"doc(Check for an incoming signal with valid adjacency and clocking.

Args:
    t: Tile coordinate.
    s: Source coordinate to match. None never matches.

Returns:
    True if a driver matches the given column and row and differs from s by at most one layer.)doc")

        .def(
            "has_no_incoming_signal", [](const GateLyt& layout, const fiction::layouts::layout_base::coordinate& tile)
            { return layout.template has_no_incoming_signal<true>(tile); }, nb::arg("t"),
            R"doc(Check for missing incoming signals.

Args:
    t: Tile coordinate.

Returns:
    True if no adjacent driver satisfies the clocking rules.)doc")

        .def(
            "has_northern_incoming_signal",
            [](const GateLyt& layout, const fiction::layouts::layout_base::coordinate& tile)
            { return layout.template has_northern_incoming_signal<true>(tile); }, nb::arg("t"),
            R"doc(Check for a signal from the north.

Args:
    t: Tile coordinate.

Returns:
    True if the northern neighbor drives the tile under the current clocking.)doc")

        .def(
            "has_north_eastern_incoming_signal",
            [](const GateLyt& layout, const fiction::layouts::layout_base::coordinate& tile)
            { return layout.template has_north_eastern_incoming_signal<true>(tile); }, nb::arg("t"),
            R"doc(Check for a signal from the northeast.

Args:
    t: Tile coordinate.

Returns:
    True if the northeastern neighbor drives the tile under the current clocking.)doc")

        .def(
            "has_eastern_incoming_signal",
            [](const GateLyt& layout, const fiction::layouts::layout_base::coordinate& tile)
            { return layout.template has_eastern_incoming_signal<true>(tile); }, nb::arg("t"),
            R"doc(Check for a signal from the east.

Args:
    t: Tile coordinate.

Returns:
    True if the eastern neighbor drives the tile under the current clocking.)doc")

        .def(
            "has_south_eastern_incoming_signal",
            [](const GateLyt& layout, const fiction::layouts::layout_base::coordinate& tile)
            { return layout.template has_south_eastern_incoming_signal<true>(tile); }, nb::arg("t"),
            R"doc(Check for a signal from the southeast.

Args:
    t: Tile coordinate.

Returns:
    True if the southeastern neighbor drives the tile under the current clocking.)doc")

        .def(
            "has_southern_incoming_signal",
            [](const GateLyt& layout, const fiction::layouts::layout_base::coordinate& tile)
            { return layout.template has_southern_incoming_signal<true>(tile); }, nb::arg("t"),
            R"doc(Check for a signal from the south.

Args:
    t: Tile coordinate.

Returns:
    True if the southern neighbor drives the tile under the current clocking.)doc")

        .def(
            "has_south_western_incoming_signal",
            [](const GateLyt& layout, const fiction::layouts::layout_base::coordinate& tile)
            { return layout.template has_south_western_incoming_signal<true>(tile); }, nb::arg("t"),
            R"doc(Check for a signal from the southwest.

Args:
    t: Tile coordinate.

Returns:
    True if the southwestern neighbor drives the tile under the current clocking.)doc")

        .def(
            "has_western_incoming_signal",
            [](const GateLyt& layout, const fiction::layouts::layout_base::coordinate& tile)
            { return layout.template has_western_incoming_signal<true>(tile); }, nb::arg("t"),
            R"doc(Check for a signal from the west.

Args:
    t: Tile coordinate.

Returns:
    True if the western neighbor drives the tile under the current clocking.)doc")

        .def(
            "has_north_western_incoming_signal",
            [](const GateLyt& layout, const fiction::layouts::layout_base::coordinate& tile)
            { return layout.template has_north_western_incoming_signal<true>(tile); }, nb::arg("t"),
            R"doc(Check for a signal from the northwest.

Args:
    t: Tile coordinate.

Returns:
    True if the northwestern neighbor drives the tile under the current clocking.)doc")

        .def(
            "is_outgoing_signal",
            [](const GateLyt& layout, const fiction::layouts::layout_base::coordinate& tile,
               const std::optional<fiction::layouts::layout_base::coordinate>& destination)
            { return layout.template is_outgoing_signal<true>(tile, destination); },
            nb::arg("t"), nb::arg("s"), R"doc(Check for an outgoing signal with valid adjacency and clocking.

Args:
    t: Tile coordinate.
    s: Destination coordinate to match. None never matches.

Returns:
    True if a sink matches the given column and row and differs from s by at most one layer.)doc")

        .def(
            "has_no_outgoing_signal", [](const GateLyt& layout, const fiction::layouts::layout_base::coordinate& tile)
            { return layout.template has_no_outgoing_signal<true>(tile); }, nb::arg("t"),
            R"doc(Check for missing outgoing signals.

Args:
    t: Tile coordinate.

Returns:
    True if no adjacent sink satisfies the clocking rules.)doc")

        .def(
            "has_northern_outgoing_signal",
            [](const GateLyt& layout, const fiction::layouts::layout_base::coordinate& tile)
            { return layout.template has_northern_outgoing_signal<true>(tile); }, nb::arg("t"),
            R"doc(Check for a signal to the north.

Args:
    t: Tile coordinate.

Returns:
    True if the tile drives its northern neighbor under the current clocking.)doc")

        .def(
            "has_north_eastern_outgoing_signal",
            [](const GateLyt& layout, const fiction::layouts::layout_base::coordinate& tile)
            { return layout.template has_north_eastern_outgoing_signal<true>(tile); }, nb::arg("t"),
            R"doc(Check for a signal to the northeast.

Args:
    t: Tile coordinate.

Returns:
    True if the tile drives its northeastern neighbor under the current clocking.)doc")

        .def(
            "has_eastern_outgoing_signal",
            [](const GateLyt& layout, const fiction::layouts::layout_base::coordinate& tile)
            { return layout.template has_eastern_outgoing_signal<true>(tile); }, nb::arg("t"),
            R"doc(Check for a signal to the east.

Args:
    t: Tile coordinate.

Returns:
    True if the tile drives its eastern neighbor under the current clocking.)doc")

        .def(
            "has_south_eastern_outgoing_signal",
            [](const GateLyt& layout, const fiction::layouts::layout_base::coordinate& tile)
            { return layout.template has_south_eastern_outgoing_signal<true>(tile); }, nb::arg("t"),
            R"doc(Check for a signal to the southeast.

Args:
    t: Tile coordinate.

Returns:
    True if the tile drives its southeastern neighbor under the current clocking.)doc")

        .def(
            "has_southern_outgoing_signal",
            [](const GateLyt& layout, const fiction::layouts::layout_base::coordinate& tile)
            { return layout.template has_southern_outgoing_signal<true>(tile); }, nb::arg("t"),
            R"doc(Check for a signal to the south.

Args:
    t: Tile coordinate.

Returns:
    True if the tile drives its southern neighbor under the current clocking.)doc")

        .def(
            "has_south_western_outgoing_signal",
            [](const GateLyt& layout, const fiction::layouts::layout_base::coordinate& tile)
            { return layout.template has_south_western_outgoing_signal<true>(tile); }, nb::arg("t"),
            R"doc(Check for a signal to the southwest.

Args:
    t: Tile coordinate.

Returns:
    True if the tile drives its southwestern neighbor under the current clocking.)doc")

        .def(
            "has_western_outgoing_signal",
            [](const GateLyt& layout, const fiction::layouts::layout_base::coordinate& tile)
            { return layout.template has_western_outgoing_signal<true>(tile); }, nb::arg("t"),
            R"doc(Check for a signal to the west.

Args:
    t: Tile coordinate.

Returns:
    True if the tile drives its western neighbor under the current clocking.)doc")

        .def(
            "has_north_western_outgoing_signal",
            [](const GateLyt& layout, const fiction::layouts::layout_base::coordinate& tile)
            { return layout.template has_north_western_outgoing_signal<true>(tile); }, nb::arg("t"),
            R"doc(Check for a signal to the northwest.

Args:
    t: Tile coordinate.

Returns:
    True if the tile drives its northwestern neighbor under the current clocking.)doc")

        .def(
            "bounding_box",
            [](const GateLyt& layout)
            {
                const auto bb = fiction::layouts::bounding_box<GateLyt>(layout);
                return std::make_pair(bb.get_min(), bb.get_max());
            },
            R"doc(Find the smallest rectangle covering occupied positions on all layers, including those outside the grid.

Returns:
    The inclusive minimum and maximum corners at z = 0, or (None, None) for an empty layout.)doc",
            nb::call_guard<nb::gil_scoped_release>())
        .def(
            "__repr__",
            [](const GateLyt& lyt) -> std::string
            {
                std::stringstream stream{};
                fiction::layouts::io::print_layout(lyt, stream);
                return stream.str();
            },
            R"doc(Return a text drawing of the gate layout.)doc", nb::call_guard<nb::gil_scoped_release>())

        .def("assign_synchronization_element", &GateLyt::assign_synchronization_element, nb::arg("coordinate"),
             nb::arg("delay"), R"doc(Extend the Hold phase of a clock zone.

Args:
    coordinate: Clock zone coordinate, including its layer.
    delay: Additional full clock cycles from 0 to 255. Zero removes the synchronization element.

Raises:
    TypeError: The delay is outside the range 0 to 255.
    MemoryError: The synchronization element cannot be allocated.)doc")
        .def("is_synchronization_element", &GateLyt::is_synchronization_element, nb::arg("coordinate"),
             R"doc(Check whether a zone has a synchronization element.

Args:
    coordinate: Clock zone coordinate, including its layer.

Returns:
    True if the zone has a nonzero Hold extension.)doc")
        .def("get_synchronization_element", &GateLyt::get_synchronization_element, nb::arg("coordinate"),
             R"doc(Look up the Hold extension of a clock zone.

Args:
    coordinate: Clock zone coordinate, including its layer.

Returns:
    The number of extra clock cycles, or zero if no synchronization element is present.)doc")
        .def("num_se", &GateLyt::num_se, R"doc(Return the number of clock zones with a nonzero Hold extension.)doc");
}

}  // namespace detail

/** @brief Register object IDs, ports, and gate layouts. @param m Python module. */
void register_gate_layout(nb::module_& m)
{
    /** @brief Layout-local object identity. */
    using object_id = fiction::layouts::layout_object_id;
    /** @brief Ordered input endpoint. */
    using input_port = fiction::layouts::layout_input_port;
    // Keep the GIL for these value operations; the input-port hash also creates a Python tuple.
    nb::class_<object_id>(m, "layout_object_id", R"doc(An object ID valid within a gate layout.

Moving an object preserves its ID. Removing it invalidates the ID, even if a
new object later occupies the same slot.)doc")
        .def(nb::init<uint32_t, uint32_t>(), nb::arg("index"), nb::arg("generation"),
             R"doc(Build an ID without checking it against a layout.

Args:
    index: Object slot.
    generation: Generation of the slot when the ID was issued.)doc")
        .def_ro("index", &object_id::index, R"doc(Slot number within the layout.)doc")
        .def_ro("generation", &object_id::generation,
                R"doc(Generation distinguishing successive occupants of the same slot.)doc")
        .def(
            "__eq__", [](const object_id a, const object_id b) { return a == b; }, nb::is_operator(),
            R"doc(Compare two IDs.

Args:
    arg: Object ID to compare.

Returns:
    True if the index and generation match.)doc")
        .def(
            "__hash__", [](const object_id id) { return std::hash<object_id>{}(id); },
            R"doc(Return a hash of the index and generation.)doc");
    nb::class_<input_port>(m, "layout_input_port",
                           R"doc(A destination object and its zero-based input port in truth-table variable order.)doc")
        .def(nb::init<object_id, uint32_t>(), nb::arg("object"), nb::arg("index"),
             R"doc(Identify an input port without checking it against a layout.

Args:
    object: Destination object ID.
    index: Zero-based input number.)doc")
        .def_ro("object", &input_port::object, R"doc(ID of the object receiving the signal.)doc")
        .def_ro("index", &input_port::index, R"doc(Zero-based input number on the destination object.)doc")
        .def(
            "__eq__", [](const input_port a, const input_port b) { return a == b; }, nb::is_operator(),
            R"doc(Compare two input ports.

Args:
    arg: Input port to compare.

Returns:
    True if both ports refer to the same destination ID and input index.)doc")
        .def(
            "__hash__", [](const input_port input) { return nb::hash(nb::make_tuple(input.object, input.index)); },
            R"doc(Return a hash of the destination ID and input index.)doc");

    /**
     * Gate-level clocked Cartesian layout.
     */
    detail::register_gate_layout<fiction::layouts::cartesian_layout, fiction::layouts::cartesian_gate_layout>(
        m, "cartesian");
    /**
     * Gate-level clocked shifted Cartesian layout.
     */
    detail::register_gate_layout<fiction::layouts::shifted_cartesian_layout,
                                 fiction::layouts::shifted_cartesian_gate_layout>(m, "shifted_cartesian");
    /**
     * Gate-level clocked hexagonal layout.
     */
    detail::register_gate_layout<fiction::layouts::hexagonal_layout, fiction::layouts::hexagonal_gate_layout>(
        m, "hexagonal");
}

}  // namespace pyfiction
