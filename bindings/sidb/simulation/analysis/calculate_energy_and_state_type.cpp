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
 * @brief Python bindings for `fiction/technology/sidb/simulation/analysis/calculate_energy_and_state_type.hpp`.
 * @author Marcel Walter (marcelwa)
 * @author Jan Drewniok (Drewniok)
 */

#include <fiction/technology/sidb/simulation/analysis/calculate_energy_and_state_type.hpp>

#include <nanobind/nanobind.h>
#include <nanobind/stl/pair.h>    // NOLINT(misc-include-cleaner): nanobind return-value caster.
#include <nanobind/stl/vector.h>  // NOLINT(misc-include-cleaner): nanobind return-value caster.

/**
 * @brief Namespace alias for nanobind.
 */
namespace nb = nanobind;

namespace pyfiction
{

/**
 * @brief Registers charge-distribution energy labels and logic classification.
 *
 * @param m The Python module.
 */
void register_calculate_energy_and_state_type(nb::module_& m)
{
    nb::enum_<fiction::sidb::simulation::analysis::state_type>(
        m, "state_type", R"doc(Classification of a charge configuration for a given input pattern.)doc")
        .value("ACCEPTED", fiction::sidb::simulation::analysis::state_type::ACCEPTED,
               R"doc(The configuration implements the specified outputs under the selected kink policy.)doc")
        .value("REJECTED", fiction::sidb::simulation::analysis::state_type::REJECTED,
               R"doc(An output is wrong or the configuration contains a forbidden wire kink.)doc");

    m.def("calculate_energy_and_state_type_with_kinks_accepted",
          &fiction::sidb::simulation::analysis::calculate_energy_and_state_type_with_kinks_accepted,
          nb::call_guard<nb::gil_scoped_release>(), nb::arg("energy_distribution"),
          nb::arg("valid_charge_distributions"), nb::arg("output_bdl_pairs"), nb::arg("spec"), nb::arg("input_index"),
          R"doc(Classify charge distributions by their outputs while tolerating wire kinks.

Args:
    energy_distribution: Energy levels in eV to consider.
    valid_charge_distributions: Physically valid configurations for the input pattern.
    output_bdl_pairs: Nonempty sequence of output pairs in truth table order.
    spec: One truth table per output pair.
    input_index: Zero-based input pattern index, valid for every truth table.

Returns:
    A list of (energy in eV, state_type) pairs in ascending energy order,
    one per distribution at each level that differs from its energy by less
    than 1e-6 eV. Equal-energy distributions retain separate entries for
    thermal weighting. An empty list means no energies matched.)doc");
    m.def("calculate_energy_and_state_type_with_kinks_rejected",
          &fiction::sidb::simulation::analysis::calculate_energy_and_state_type_with_kinks_rejected,
          nb::call_guard<nb::gil_scoped_release>(), nb::arg("lyt"), nb::arg("energy_distribution"),
          nb::arg("valid_charge_distributions"), nb::arg("spec"), nb::arg("input_index"), nb::arg("input_bdl_wires"),
          nb::arg("output_bdl_wires"),
          R"doc(Classify charge distributions and reject wire kinks even when the outputs match.

Args:
    lyt: SiDB layout for the simulated input pattern.
    energy_distribution: Energy levels in eV to consider.
    valid_charge_distributions: Physically valid configurations for the input pattern.
    spec: Expected output truth tables with the same number of inputs.
    input_index: Zero-based input pattern index.
    input_bdl_wires: Input wires of the layout.
    output_bdl_wires: Output wires in the same order as the truth tables.

Returns:
    A list of (energy in eV, state_type) pairs in ascending energy order,
    one per distribution at each level that differs from its energy by less
    than 1e-6 eV. Equal-energy distributions retain separate entries for
    thermal weighting. An empty list means no energies matched.

Raises:
    ValueError: If logic validation encounters an empty spec or inconsistent input counts.
    IndexError: If the input index or a lattice basis index is out of range during validation.)doc");
}

}  // namespace pyfiction
