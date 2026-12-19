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
 * @brief Python bindings for `fiction/technology/sidb/charge_distribution.hpp`.
 * @author Marcel Walter (marcelwa)
 */

#include <fiction/technology/sidb/charge_distribution.hpp>
#include <fiction/technology/sidb/layout.hpp>
#include <fiction/technology/sidb/model/charge_state.hpp>

#include <nanobind/nanobind.h>
#include <nanobind/operators.h>
// These headers register nanobind type casters without exposing directly referenced symbols.
#include <nanobind/stl/optional.h>  // NOLINT(misc-include-cleaner)
#include <nanobind/stl/string.h>    // NOLINT(misc-include-cleaner)
#include <nanobind/stl/vector.h>    // NOLINT(misc-include-cleaner)

/**
 * @brief Namespace alias for nanobind.
 */
namespace nb = nanobind;

namespace pyfiction
{

/**
 * @brief Registers SiDB charge distributions.
 *
 * @param m Python module.
 */
void register_charge_distribution(nb::module_& m)
{
    // Keep the GIL for scalar access, binary searches, and views converted through the Python API.
    using fiction::sidb::charge_distribution;

    auto charge_distribution_class =
        nb::class_<charge_distribution>(m, "charge_distribution",
                                        R"doc(Charge states and electrostatic energy for the SiDBs of a layout.

Distributions from the same simulation result share a fixed site list.
Use the same index in ``sites()`` and ``charge_states()`` to pair a site with
its charge state. Changing charge states leaves the stored energy in eV
unchanged.)doc")
            .def(nb::init<>(), R"doc(Create an empty distribution with zero energy.)doc")
            .def(nb::init<const fiction::sidb::layout&, fiction::sidb::model::charge_state>(),
                 nb::call_guard<nb::gil_scoped_release>(), nb::arg("layout"),
                 nb::arg("charge_state") = fiction::sidb::model::charge_state::NEGATIVE,
                 R"doc(Give every SiDB the same initial charge state and set the energy to zero.

Args:
    layout: Layout whose current SiDB sites to copy in raster order.
    charge_state: Initial state, defaulting to ``sidb_charge_state.NEGATIVE``.)doc")
            .def("sites", &charge_distribution::sites, R"doc(Return the list of SiDB sites in raster order.)doc")
            .def("size", &charge_distribution::size, R"doc(Return the number of SiDBs in the distribution.)doc")
            .def("empty", &charge_distribution::empty, R"doc(Return True if the distribution contains no SiDBs.)doc")
            .def("index_of", &charge_distribution::index_of, nb::arg("site"),
                 R"doc(Look up an SiDB by lattice site.

Args:
    site: Lattice site to locate.

Returns:
    The zero-based index in ``sites()``, or None if the site is absent.)doc")
            .def("get_charge_state", &charge_distribution::get_charge_state, nb::arg("site"),
                 R"doc(Look up the charge state at a lattice site.

Args:
    site: Lattice site to inspect.

Returns:
    The assigned state, or ``sidb_charge_state.NONE`` if the site is absent.)doc")
            .def("get_charge_state_by_index", &charge_distribution::get_charge_state_by_index, nb::arg("index"),
                 R"doc(Look up a charge state in raster order.

Args:
    index: Nonnegative position in ``sites()``, starting at zero.

Returns:
    The assigned state, or ``sidb_charge_state.NONE`` past the last site.

Raises:
    TypeError: If ``index`` is negative.)doc")
            .def("assign_charge_state", &charge_distribution::assign_charge_state, nb::arg("site"),
                 nb::arg("charge_state"),
                 R"doc(Change the charge at a site if the distribution includes it.

Args:
    site: Lattice site to update. An absent site is ignored.
    charge_state: New state of the SiDB.)doc")
            .def("assign_charge_state_by_index", &charge_distribution::assign_charge_state_by_index, nb::arg("index"),
                 nb::arg("charge_state"),
                 R"doc(Change a charge state by position in raster order.

Args:
    index: Nonnegative position in ``sites()``, starting at zero.
    charge_state: New state of the SiDB.

Raises:
    TypeError: If ``index`` is negative.
    IndexError: If ``index`` is at least the number of SiDBs.)doc")
            .def("assign_all_charge_states", &charge_distribution::assign_all_charge_states,
                 nb::call_guard<nb::gil_scoped_release>(), nb::arg("charge_state"),
                 R"doc(Set all SiDBs to the same charge state.

Args:
    charge_state: State to assign to each SiDB.)doc")
            .def("charge_states", &charge_distribution::charge_states,
                 R"doc(Return the list of charge states in the order of ``sites()``.)doc")
            .def("energy", &charge_distribution::energy, R"doc(Return the stored electrostatic energy in eV.)doc")
            .def("assign_energy", &charge_distribution::assign_energy, nb::arg("energy"),
                 R"doc(Record the electrostatic energy of the distribution.

Args:
    energy: New energy in eV.)doc")
            .def("charge_exists", &charge_distribution::charge_exists, nb::call_guard<nb::gil_scoped_release>(),
                 nb::arg("charge_state"),
                 R"doc(Check whether any SiDB has a particular charge state.

Args:
    charge_state: State to look for.

Returns:
    True if at least one SiDB has this state.)doc")
            .def("num_negative_sidbs", &charge_distribution::num_negative_sidbs,
                 nb::call_guard<nb::gil_scoped_release>(), R"doc(Return the number of negatively charged SiDBs.)doc")
            .def("num_neutral_sidbs", &charge_distribution::num_neutral_sidbs, nb::call_guard<nb::gil_scoped_release>(),
                 R"doc(Return the number of neutral SiDBs.)doc")
            .def("num_positive_sidbs", &charge_distribution::num_positive_sidbs,
                 nb::call_guard<nb::gil_scoped_release>(), R"doc(Return the number of positively charged SiDBs.)doc")
            .def("charge_index", &charge_distribution::charge_index, nb::call_guard<nb::gil_scoped_release>(),
                 nb::arg("base"), R"doc(Encode the charge states as digits in raster order.

Negative, neutral, and positive states map to 0, 1, and 2. The first
SiDB gives the most significant digit.

Args:
    base: Use 2 for negative and neutral states or 3 to include positive states.

Returns:
    The index modulo ``2**64``. It uniquely identifies configurations of up
    to 64 SiDBs in base 2 or 40 SiDBs in base 3.)doc")
            .def("same_charge_states", &charge_distribution::same_charge_states,
                 nb::call_guard<nb::gil_scoped_release>(), nb::arg("other"),
                 R"doc(Compare the ordered charge states, ignoring sites and energy.

Args:
    other: Distribution to compare with this one.

Returns:
    True if both lists of charge states match.)doc")
            // nanobind uses `nb::self` on both sides to declare same-type operators.
            .def(nb::self == nb::self, nb::call_guard<nb::gil_scoped_release>(),  // NOLINT(misc-redundant-expression)
                 R"doc(Compare the charge states and stored energy.

Args:
    arg: Distribution to compare with this one.

Returns:
    True if the ordered states and energy match, regardless of site coordinates.)doc")
            .def(nb::self != nb::self, nb::call_guard<nb::gil_scoped_release>(),  // NOLINT(misc-redundant-expression)
                 R"doc(Check for different charge states or energies.

Args:
    arg: Distribution to compare with this one.

Returns:
    True if the ordered states or energy differ.)doc")
            .def("__len__", &charge_distribution::size,
                 R"doc(Return the number of charge states in the distribution.)doc")
            .def(
                "__repr__", [](const charge_distribution& cd)
                { return fiction::sidb::model::charge_configuration_to_string(cd.charge_states()); },
                nb::call_guard<nb::gil_scoped_release>(),
                R"doc(Return the charge sequence as ``-``, ``0``, and ``+``, skipping empty sites.)doc")

        ;

    charge_distribution_class.attr("__hash__") = nb::none();
}

}  // namespace pyfiction
