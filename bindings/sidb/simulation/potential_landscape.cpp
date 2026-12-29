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
 * @brief Python bindings for `fiction/technology/sidb/simulation/potential_landscape.hpp`.
 * @author Marcel Walter (marcelwa)
 */

#include "pyfiction/simulation_parameters.hpp"

#include <fiction/technology/sidb/charge_distribution.hpp>
#include <fiction/technology/sidb/lattice.hpp>
#include <fiction/technology/sidb/layout.hpp>
#include <fiction/technology/sidb/simulation/potential_landscape.hpp>

#include <memory>
#include <optional>
#include <unordered_map>
#include <vector>

#include <nanobind/nanobind.h>
#include <nanobind/stl/array.h>          // NOLINT(misc-include-cleaner)
#include <nanobind/stl/optional.h>       // NOLINT(misc-include-cleaner): enables optional potentials
#include <nanobind/stl/pair.h>           // NOLINT(misc-include-cleaner)
#include <nanobind/stl/unordered_map.h>  // NOLINT(misc-include-cleaner)
#include <nanobind/stl/vector.h>         // NOLINT(misc-include-cleaner)

/**
 * @brief Namespace alias for nanobind.
 */
namespace nb = nanobind;

namespace pyfiction
{

/**
 * @brief Registers SiDB potential landscapes and charge-transition bounds.
 *
 * @param m Python module.
 */
void register_potential_landscape(nb::module_& m)
{
    // Keep the GIL for indexed potential lookups and properties; bulk electrostatic computations release it.
    using fiction::sidb::simulation::potential_landscape;

    nb::enum_<fiction::sidb::simulation::charge_transition_threshold_bounds>(
        m, "charge_transition_threshold_bounds",
        R"doc(Indices of the voltage thresholds used to check population stability.)doc")
        .value("NEGATIVE_UPPER_BOUND",
               fiction::sidb::simulation::charge_transition_threshold_bounds::NEGATIVE_UPPER_BOUND,
               R"doc(Upper bound from mu_minus for a negative SiDB.)doc")
        .value("POSITIVE_LOWER_BOUND",
               fiction::sidb::simulation::charge_transition_threshold_bounds::POSITIVE_LOWER_BOUND,
               R"doc(Lower bound from mu_plus for a positive SiDB.)doc")
        .value("NEUTRAL_LOWER_BOUND",
               fiction::sidb::simulation::charge_transition_threshold_bounds::NEUTRAL_LOWER_BOUND,
               R"doc(Lower bound from mu_minus for a neutral SiDB.)doc")
        .value("NEUTRAL_UPPER_BOUND",
               fiction::sidb::simulation::charge_transition_threshold_bounds::NEUTRAL_UPPER_BOUND,
               R"doc(Upper bound from mu_plus for a neutral SiDB.)doc");

    nb::class_<potential_landscape>(m, "potential_landscape",
                                    R"doc(Static electrostatics shared by the charge distributions of one SiDB layout.

The screened Coulomb potentials, defect contributions, and external biases
are independent of charge states. You can reuse the same landscape across
worker threads for read-only calculations. Distances are in nm, potentials
in V, and energies in eV. Indices follow the zero-based raster order of sites().)doc")
        .def(
            "__init__",
            [](potential_landscape* self, const fiction::sidb::layout& layout,
               const decltype(simulation_model{}.base) base, const decltype(simulation_model{}.mu_minus) mu_minus,
               const decltype(simulation_model{}.epsilon_r)                                  epsilon_r,
               const decltype(simulation_model{}.lambda_tf)                                  lambda_tf,
               const std::optional<std::unordered_map<fiction::sidb::lattice_site, double>>& local_external_potential,
               double                                                                        global_external_potential)
            {
                const auto                   params = make_simulation_parameters(base, mu_minus, epsilon_r, lambda_tf);
                const nb::gil_scoped_release release{};
                std::construct_at(
                    self, layout, params,
                    local_external_potential.value_or(std::unordered_map<fiction::sidb::lattice_site, double>{}),
                    global_external_potential);
            },
            nb::arg("layout"), nb::kw_only(), nb::arg("base") = simulation_model{}.base,
            nb::arg("mu_minus") = simulation_model{}.mu_minus, nb::arg("epsilon_r") = simulation_model{}.epsilon_r,
            nb::arg("lambda_tf") = simulation_model{}.lambda_tf, nb::arg("local_external_potential") = nb::none(),
            nb::arg("global_external_potential") = 0.0,
            R"doc(Precompute pairwise potentials, defect contributions, and transition thresholds.

Args:
    layout: SiDB layout including any surface defects.
    base: Number of charge states. Use 2 for negative and neutral, or 3 to include positive charges.
    mu_minus: Finite neutral-to-negative transition energy in eV.
    epsilon_r: Positive, finite relative permittivity (dimensionless).
    lambda_tf: Positive Thomas-Fermi screening length in nm. Use math.inf to disable screening.
    local_external_potential: Map each biased SiDB or charged defect site to its
        applied potential in V, or pass None for no local bias.
    global_external_potential: Additional potential in V at every SiDB.

Raises:
    ValueError: If base is not 2 or 3, mu_minus is nonfinite, epsilon_r is nonpositive
        or nonfinite, or lambda_tf is nonpositive or NaN. A defect with nonzero
        charge on a site without an SiDB also requires its own positive relative
        permittivity. Zero-charge defects need no material parameters.
    IndexError: If an SiDB or defect has an invalid lattice basis index.)doc")
        .def("get_layout", &potential_landscape::get_layout,
             R"doc(Return the SiDB layout used to build the landscape.)doc")
        .def("params", &potential_landscape::params,
             R"doc(Return the physical simulation parameters used to compute the potentials.)doc")
        .def("num_sidbs", &potential_landscape::num_sidbs, R"doc(Return the number of SiDBs in the landscape.)doc")
        .def(
            "sites", [](const potential_landscape& land) { return *land.sites(); },
            nb::call_guard<nb::gil_scoped_release>(),
            R"doc(Return a copy of the list of SiDB sites in raster order.)doc")
        .def("defects", &potential_landscape::defects,
             R"doc(Return (site, defect) pairs for charged defects at sites without an SiDB.)doc")
        .def("nm_distance", &potential_landscape::nm_distance, nb::arg("i"), nb::arg("j"),
             R"doc(Measure the separation between two SiDBs.

Args:
    i: Index of the first SiDB.
    j: Index of the second SiDB.

Returns:
    The distance in nm.

Raises:
    IndexError: If either index is at least the number of SiDBs.)doc")
        .def("chargeless_potential", &potential_landscape::chargeless_potential, nb::arg("i"), nb::arg("j"),
             R"doc(Look up the screened potential between two SiDBs for a unit charge.

Args:
    i: Index of the SiDB where the potential is measured.
    j: Index of the SiDB carrying the unit charge.

Returns:
    The potential in V, or 0.0 if the indices are equal.

Raises:
    IndexError: If either index is at least the number of SiDBs.)doc")
        .def("local_external_potential", &potential_landscape::local_external_potential, nb::arg("i"),
             R"doc(Look up the applied potential at one SiDB.

Args:
    i: SiDB index.

Returns:
    The sum of the local and global external potentials in V.

Raises:
    IndexError: If i is at least the number of SiDBs.)doc")
        .def("local_potential_caused_by_defects", &potential_landscape::local_potential_caused_by_defects, nb::arg("i"),
             R"doc(Look up the contribution from charged surface defects.

Args:
    i: SiDB index.

Returns:
    The potential in V induced at this SiDB by all charged defects.

Raises:
    IndexError: If i is at least the number of SiDBs.)doc")
        .def("effective_charge_transition_thresholds", &potential_landscape::effective_charge_transition_thresholds,
             nb::arg("i"), R"doc(Look up the stability bounds for one SiDB.

Args:
    i: SiDB index.

Returns:
    A list of four thresholds in V, in charge_transition_threshold_bounds order.

Raises:
    IndexError: If i is at least the number of SiDBs.)doc")
        .def("chargeless_potential_at_distance", &potential_landscape::chargeless_potential_at_distance,
             nb::arg("distance"), R"doc(Compute the screened potential of a unit charge at a given distance.

Args:
    distance: Separation in nm.

Returns:
    The potential in V, or 0.0 at zero distance.)doc")
        .def("local_internal_potentials", &potential_landscape::local_internal_potentials,
             nb::call_guard<nb::gil_scoped_release>(), nb::arg("cd"),
             R"doc(Compute the potentials due to SiDB charges and charged defects.

This takes O(N²) time for N SiDBs.

Args:
    cd: Charge distribution over the SiDBs in this landscape.

Returns:
    A list of internal potentials in V in raster order.

Raises:
    ValueError: If the sites of cd differ from the landscape's sites.)doc")
        .def("local_potentials", &potential_landscape::local_potentials, nb::call_guard<nb::gil_scoped_release>(),
             nb::arg("cd"), R"doc(Compute the total potential at each SiDB, including external sources.

This takes O(N²) time for N SiDBs.

Args:
    cd: Charge distribution over the SiDBs in this landscape.

Returns:
    A list of total potentials in V in raster order.

Raises:
    ValueError: If the sites of cd differ from the landscape's sites.)doc")
        .def(
            "energy", [](const potential_landscape& land, const fiction::sidb::charge_distribution& cd)
            { return land.energy(cd); }, nb::call_guard<nb::gil_scoped_release>(), nb::arg("cd"),
            R"doc(Compute the electrostatic energy including defects and external sources.

This takes O(N² + D·N + D²) time for N SiDBs and D charged defects.

Args:
    cd: Charge distribution over the SiDBs in this landscape.

Returns:
    The energy in eV.

Raises:
    ValueError: If the sites of cd differ from the landscape's sites.)doc")
        .def(
            "is_physically_valid", [](const potential_landscape& land, const fiction::sidb::charge_distribution& cd)
            { return land.is_physically_valid(cd); }, nb::call_guard<nb::gil_scoped_release>(), nb::arg("cd"),
            R"doc(Check population and configuration stability.

This takes O(N²) time for N SiDBs.

Args:
    cd: Charge distribution over the SiDBs in this landscape.

Returns:
    True if the distribution satisfies both stability conditions, otherwise False.

Raises:
    ValueError: If the sites of cd differ from the landscape's sites.)doc")
        .def("evaluate", &potential_landscape::evaluate, nb::call_guard<nb::gil_scoped_release>(), nb::arg("cd"),
             R"doc(Evaluate a charge distribution without modifying it.

This takes O(N² + D·N + D²) time for N SiDBs and D charged defects.

Args:
    cd: Charge distribution over the SiDBs in this landscape.

Returns:
    A copy of cd with its energy set to the computed value in eV.

Raises:
    ValueError: If the sites of cd differ from the landscape's sites.)doc")

        ;
}

}  // namespace pyfiction
