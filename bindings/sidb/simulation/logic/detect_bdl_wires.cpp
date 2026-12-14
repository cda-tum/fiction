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
 * @brief Python bindings for `fiction/technology/sidb/simulation/logic/detect_bdl_wires.hpp`.
 * @author Jan Drewniok (Drewniok)
 * @author Marcel Walter (marcelwa)
 */

#include "pyfiction/bdl_parameters.hpp"

#include <fiction/technology/fcn/cell_ports.hpp>
#include <fiction/technology/sidb/layout.hpp>
#include <fiction/technology/sidb/simulation/logic/detect_bdl_pairs.hpp>
#include <fiction/technology/sidb/simulation/logic/detect_bdl_wires.hpp>

#include <vector>

#include <nanobind/nanobind.h>
#include <nanobind/stl/optional.h>       // NOLINT(misc-include-cleaner)
#include <nanobind/stl/pair.h>           // NOLINT(misc-include-cleaner)
#include <nanobind/stl/set.h>            // NOLINT(misc-include-cleaner)
#include <nanobind/stl/string.h>         // NOLINT(misc-include-cleaner)
#include <nanobind/stl/tuple.h>          // NOLINT(misc-include-cleaner)
#include <nanobind/stl/unordered_map.h>  // NOLINT(misc-include-cleaner)
#include <nanobind/stl/unordered_set.h>  // NOLINT(misc-include-cleaner)
#include <nanobind/stl/vector.h>         // NOLINT(misc-include-cleaner)

/**
 * @brief Namespace alias for nanobind.
 */
namespace nb = nanobind;

namespace pyfiction
{

/** @brief Native options constructed for each Python call. */
using detect_bdl_wires_options = fiction::sidb::simulation::logic::detect_bdl_wires_params;

/**
 * @brief Binds detect bdl wires helpers.
 * @param m Python module.
 */
void register_detect_bdl_wires(nb::module_& m)
{
    // Keep the GIL for wire properties converted through the Python API; native pair scans and updates release it.
    using fiction::sidb::layout;
    using fiction::sidb::simulation::logic::bdl_wire;

    nb::enum_<fiction::sidb::simulation::logic::bdl_wire_selection>(m, "bdl_wire_selection",
                                                                    R"doc(Which kinds of BDL wires to detect.)doc")
        .value("ALL", fiction::sidb::simulation::logic::bdl_wire_selection::ALL, R"doc(Find all wires.)doc")
        .value("INPUT", fiction::sidb::simulation::logic::bdl_wire_selection::INPUT,
               R"doc(Find wires with an input pair.)doc")
        .value("OUTPUT", fiction::sidb::simulation::logic::bdl_wire_selection::OUTPUT,
               R"doc(Find wires with an output pair.)doc")
        .export_values();

    auto wire = nb::class_<bdl_wire>(m, "bdl_wire", R"doc(A chain of BDL pairs with a port and optional endpoints.

Input and output pairs form the endpoints when present. For a wire with
only one port, the opposite end is the farthest pair by Euclidean distance
in lattice indices x and y, ignoring the basis index. Wires with fewer
than two pairs or only normal pairs have no port. Direction updates leave
their endpoints unchanged, so adding only normal pairs to an empty wire
leaves both endpoints unset.)doc");
    // The port belongs to the wire's Python API; importing fcn here would cycle through sidb.
    auto port = nb::class_<fiction::fcn::port_direction>(
        wire, "port_direction", R"doc(Orientation and primary input and output flags for a wire port.)doc");
    nb::enum_<fiction::fcn::port_direction::cardinal>(port, "cardinal",
                                                      R"doc(Compass directions available for a wire port.)doc")
        .value("NORTH", fiction::fcn::port_direction::NORTH, R"doc(Point north.)doc")
        .value("NORTH_EAST", fiction::fcn::port_direction::NORTH_EAST, R"doc(Point northeast.)doc")
        .value("EAST", fiction::fcn::port_direction::EAST, R"doc(Point east.)doc")
        .value("SOUTH_EAST", fiction::fcn::port_direction::SOUTH_EAST, R"doc(Point southeast.)doc")
        .value("SOUTH", fiction::fcn::port_direction::SOUTH, R"doc(Point south.)doc")
        .value("SOUTH_WEST", fiction::fcn::port_direction::SOUTH_WEST, R"doc(Point southwest.)doc")
        .value("WEST", fiction::fcn::port_direction::WEST, R"doc(Point west.)doc")
        .value("NORTH_WEST", fiction::fcn::port_direction::NORTH_WEST, R"doc(Point northwest.)doc")
        .value("NONE", fiction::fcn::port_direction::NONE, R"doc(Leave the port unoriented.)doc");
    port.def(nb::init<fiction::fcn::port_direction::cardinal, bool, bool>(),
             nb::arg("direction") = fiction::fcn::port_direction::NORTH, nb::arg("pi") = false, nb::arg("po") = false,
             R"doc(Create a wire port.

Args:
    direction: Compass direction of the port.
    pi: True for a primary input.
    po: True for a primary output.)doc")
        .def_rw("dir", &fiction::fcn::port_direction::dir, R"doc(Integer code of the compass direction.)doc")
        .def_rw("pi", &fiction::fcn::port_direction::pi, R"doc(True if the port is a primary input.)doc")
        .def_rw("po", &fiction::fcn::port_direction::po, R"doc(True if the port is a primary output.)doc");
    wire.def(nb::init<>(), R"doc(Create an empty wire without endpoints.)doc")
        .def(nb::init<std::vector<fiction::sidb::simulation::logic::bdl_pair>>(),
             nb::call_guard<nb::gil_scoped_release>(), nb::arg("p"),
             R"doc(Create a wire and determine its direction.

Args:
    p: Sequence of BDL pairs. The first and last pairs initialize the endpoints.)doc")
        .def_rw("pairs", &bdl_wire::pairs, R"doc(List of BDL pairs in the wire, initially empty.)doc")
        .def_rw("direction", &bdl_wire::port, R"doc(Port orientation (initially NONE) and input and output flags.)doc")
        .def_rw("first_bdl_pair", &bdl_wire::first_bdl_pair, R"doc(First pair in signal order, or None if unset.)doc")
        .def_rw("last_bdl_pair", &bdl_wire::last_bdl_pair, R"doc(Last pair in signal order, or None if unset.)doc")
        .def("add_bdl_pair", &bdl_wire::add_bdl_pair, nb::call_guard<nb::gil_scoped_release>(), nb::arg("pair"),
             R"doc(Add a pair, sort the pairs, and update the wire direction.

Args:
    pair: BDL pair to add.)doc")
        .def("erase_bdl_pair", &bdl_wire::erase_bdl_pair, nb::call_guard<nb::gil_scoped_release>(), nb::arg("pair"),
             R"doc(Remove all matching pairs and update the direction if the wire changed.

Args:
    pair: BDL pair to remove.)doc")
        .def("find_bdl_pair_by_type", &bdl_wire::find_bdl_pair_by_type, nb::call_guard<nb::gil_scoped_release>(),
             nb::arg("t"), R"doc(Find the first pair with a given tag.

Args:
    t: SiDB tag to search for.

Returns:
    The first matching BDL pair, or None if there is no match.)doc")
        .def(
            "__eq__", [](const bdl_wire& lhs, const bdl_wire& rhs) { return lhs == rhs; }, nb::is_operator(),
            nb::call_guard<nb::gil_scoped_release>(), R"doc(Compare wires for equality.

Args:
    arg: Object to compare with this wire.

Returns:
    True if the pairs, port, and endpoints match.)doc")
        .def(
            "__ne__", [](const bdl_wire& lhs, const bdl_wire& rhs) { return lhs != rhs; }, nb::is_operator(),
            nb::call_guard<nb::gil_scoped_release>(), R"doc(Compare wires for inequality.

Args:
    arg: Object to compare with this wire.

Returns:
    True if the pairs, port, or endpoints differ.)doc")
        // Mutable wires compare by value, so they must not be hashable.
        .attr("__hash__") = nb::none();

    m.def(
        "detect_bdl_wires",
        [](const layout&                                                                lyt,
           const decltype(detect_bdl_wires_options{}.threshold_bdl_interdistance)       threshold_bdl_interdistance,
           const decltype(detect_bdl_wires_options{}.bdl_pairs_params.minimum_distance) minimum_distance,
           const decltype(detect_bdl_wires_options{}.bdl_pairs_params.maximum_distance) maximum_distance,
           const fiction::sidb::simulation::logic::bdl_wire_selection                   wire_selection)
        {
            validate_bdl_pair_distances(minimum_distance, maximum_distance);
            const detect_bdl_wires_options params{
                .threshold_bdl_interdistance = threshold_bdl_interdistance,
                .bdl_pairs_params = {.minimum_distance = minimum_distance, .maximum_distance = maximum_distance}};
            const nb::gil_scoped_release release{};
            return fiction::sidb::simulation::logic::detect_bdl_wires(lyt, params, wire_selection);
        },
        nb::arg("lyt"), nb::kw_only(),
        nb::arg("threshold_bdl_interdistance") = detect_bdl_wires_options{}.threshold_bdl_interdistance,
        nb::arg("minimum_distance")            = detect_bdl_wires_options{}.bdl_pairs_params.minimum_distance,
        nb::arg("maximum_distance")            = detect_bdl_wires_options{}.bdl_pairs_params.maximum_distance,
        nb::arg("wire_selection")              = fiction::sidb::simulation::logic::bdl_wire_selection::ALL,
        R"doc(Connect neighboring BDL pairs into wires.

Args:
    lyt: SiDB layout to inspect.
    threshold_bdl_interdistance: Adjacent BDL pairs must be closer than this distance in nm.
    minimum_distance: Lower bound in nm on the SiDB separation within a BDL pair.
    maximum_distance: Upper bound in nm on the SiDB separation within a BDL pair.
    wire_selection: Select all wires or restrict the search to input or output wires.

Returns:
    A list of BDL wires matching the selection.

Raises:
    ValueError: If either distance bound is NaN or minimum_distance exceeds maximum_distance.
    IndexError: If a site has an invalid lattice basis index.)doc");
}

}  // namespace pyfiction
