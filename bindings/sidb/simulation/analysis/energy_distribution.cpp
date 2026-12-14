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
 * @brief Python bindings for `fiction/technology/sidb/simulation/analysis/energy_distribution.hpp`.
 * @author Marcel Walter (marcelwa)
 * @author Jan Drewniok (Drewniok)
 */

#include <fiction/technology/sidb/simulation/analysis/energy_distribution.hpp>

#include <cstdint>

#include <nanobind/nanobind.h>
#include <nanobind/stl/array.h>          // NOLINT(misc-include-cleaner)
#include <nanobind/stl/map.h>            // NOLINT(misc-include-cleaner)
#include <nanobind/stl/optional.h>       // NOLINT(misc-include-cleaner)
#include <nanobind/stl/pair.h>           // NOLINT(misc-include-cleaner)
#include <nanobind/stl/set.h>            // NOLINT(misc-include-cleaner)
#include <nanobind/stl/shared_ptr.h>     // NOLINT(misc-include-cleaner)
#include <nanobind/stl/unordered_map.h>  // NOLINT(misc-include-cleaner)
#include <nanobind/stl/vector.h>         // NOLINT(misc-include-cleaner)

/**
 * @brief Namespace alias for nanobind.
 */
namespace nb = nanobind;

namespace pyfiction
{

/**
 * @brief Binds energy distribution helpers.
 * @param m Python module.
 */
void register_energy_distribution(nb::module_& m)
{
    // Keep the GIL for scalar energy-state access and map insertion; distribution scans release it.
    nb::class_<fiction::sidb::simulation::analysis::energy_state>(
        m, "energy_state", R"doc(An electrostatic energy level and its degeneracy.)doc")
        .def(nb::init<double, uint64_t>(), nb::arg("electrostatic_potential_energy"), nb::arg("degeneracy"),
             R"doc(Create an energy level.

Args:
    electrostatic_potential_energy: Energy in eV.
    degeneracy: Number of distinct configurations at this energy.)doc")
        .def_rw("electrostatic_potential_energy",
                &fiction::sidb::simulation::analysis::energy_state::electrostatic_potential_energy,
                R"doc(Electrostatic energy in eV.)doc")
        .def_rw("degeneracy", &fiction::sidb::simulation::analysis::energy_state::degeneracy,
                R"doc(Number of distinct charge configurations at this energy.)doc");

    nb::class_<fiction::sidb::simulation::analysis::energy_distribution>(
        m, "energy_distribution", R"doc(Energy levels ordered from lowest to highest, each with a degeneracy.)doc")
        .def(nb::init<>(), R"doc(Create an empty energy distribution.)doc")
        .def("get_nth_state", &fiction::sidb::simulation::analysis::energy_distribution::get_nth_state,
             nb::call_guard<nb::gil_scoped_release>(), nb::arg("state_index"),
             R"doc(Look up an energy level by rank.

Args:
    state_index: Zero-based rank in ascending energy order.

Returns:
    The energy_state at this rank, or None if the rank is out of range.)doc")
        .def("degeneracy", &fiction::sidb::simulation::analysis::energy_distribution::degeneracy,
             nb::call_guard<nb::gil_scoped_release>(), nb::arg("energy"),
             R"doc(Count configurations at an energy level.

Args:
    energy: Energy in eV to look up.

Returns:
    The degeneracy of the lowest level differing from energy by less than
    1e-6 eV, or None if there is no match.)doc")
        .def("add_energy_state", &fiction::sidb::simulation::analysis::energy_distribution::add_energy_state,
             nb::arg("state"), R"doc(Insert an energy level or replace the level at exactly the same energy.

Args:
    state: Energy level and degeneracy to store.

Raises:
    ValueError: If the energy is not finite.)doc")
        .def("size", &fiction::sidb::simulation::analysis::energy_distribution::size,
             R"doc(Return the number of energy levels.)doc")
        .def("empty", &fiction::sidb::simulation::analysis::energy_distribution::empty,
             R"doc(Return True if the distribution contains no energy levels.)doc")
        .def("max_energy", &fiction::sidb::simulation::analysis::energy_distribution::max_energy,
             R"doc(Return the highest energy in eV.

Raises:
    ValueError: If the distribution is empty.)doc")
        .def("min_energy", &fiction::sidb::simulation::analysis::energy_distribution::min_energy,
             R"doc(Return the lowest energy in eV.

Raises:
    ValueError: If the distribution is empty.)doc")

        ;

    m.def("calculate_energy_distribution", &fiction::sidb::simulation::analysis::calculate_energy_distribution,
          nb::call_guard<nb::gil_scoped_release>(), nb::arg("charge_distributions"),
          R"doc(Group distinct charge configurations by energy.

Only the first occurrence of each configuration counts. An energy starts
a new level if it differs from all existing levels by at least 1e-6 eV.
Once the levels are known, each configuration counts toward the lowest
level less than 1e-6 eV from its energy.

Args:
    charge_distributions: Sequence of charge distributions for one layout.

Returns:
    An energy distribution counting each distinct configuration once at its
    lowest matching energy level.

Raises:
    ValueError: If any energy is not finite.)doc");
}

}  // namespace pyfiction
