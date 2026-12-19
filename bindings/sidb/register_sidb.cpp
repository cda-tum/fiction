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
 * @brief Entry point of the `mnt.pyfiction.sidb` extension module.
 * @author Marcel Walter (marcelwa)
 */

#include "pyfiction/execution_timeout.hpp"
#include "pyfiction/submodule.hpp"

#include <nanobind/nanobind.h>

/**
 * @brief Namespace alias for nanobind.
 */
namespace nb = nanobind;

namespace pyfiction
{

/**
 * @brief Registers SiDB lattice sites, lattice geometry, and row conversions.
 *
 * @param m Python module.
 */
void register_lattice(nb::module_& m);
/**
 * @brief Registers SiDB layouts and their cell and defect operations.
 *
 * @param m Python module.
 */
void register_layout(nb::module_& m);
/**
 * @brief Registers SiDB charge distributions.
 *
 * @param m Python module.
 */
void register_charge_distribution(nb::module_& m);

/**
 * @brief Registers the bindings of the `mnt.pyfiction.sidb.model` submodule.
 *
 * @param m Python submodule.
 */
void register_sidb_model(nb::module_& m);
/**
 * @brief Registers the bindings of the `mnt.pyfiction.sidb.simulation` submodule.
 *
 * @param m Python submodule.
 */
void register_sidb_simulation(nb::module_& m);
/**
 * @brief Registers the bindings of the `mnt.pyfiction.sidb.io` submodule.
 *
 * @param m Python submodule.
 */
void register_sidb_io(nb::module_& m);
/**
 * @brief Registers the bindings of the `mnt.pyfiction.sidb.simulation.io` submodule.
 *
 * @param m Python submodule.
 */
void register_sidb_simulation_io(nb::module_& m);
/**
 * @brief Registers the bindings of the `mnt.pyfiction.sidb.simulation.engines` submodule.
 *
 * @param m Python submodule.
 */
void register_sidb_simulation_engines(nb::module_& m);
/**
 * @brief Registers the bindings of the `mnt.pyfiction.sidb.simulation.logic` submodule.
 *
 * @param m Python submodule.
 */
void register_sidb_simulation_logic(nb::module_& m);
/**
 * @brief Registers the bindings of the `mnt.pyfiction.sidb.simulation.analysis` submodule.
 *
 * @param m Python submodule.
 */
void register_sidb_simulation_analysis(nb::module_& m);
/**
 * @brief Registers the bindings of the `mnt.pyfiction.sidb.simulation.defects` submodule.
 *
 * @param m Python submodule.
 */
void register_sidb_simulation_defects(nb::module_& m);
/**
 * @brief Registers the bindings of the `mnt.pyfiction.sidb.generators` submodule.
 *
 * @param m Python submodule.
 */
void register_sidb_generators(nb::module_& m);

}  // namespace pyfiction

NB_MODULE(sidb, m)
{
    m.doc() = R"doc(Silicon dangling bond (SiDB) lattices, layouts, charge distributions, and simulations.)doc";

    pyfiction::register_execution_timeout();

    // Registers the types this module names in signatures and default arguments.
    nb::module_::import_("mnt.pyfiction.layouts");
    nb::module_::import_("mnt.pyfiction.synthesis");

    auto model = pyfiction::def_submodule(
        m, "model", R"doc(Charge states, defect types, and physical parameters for SiDB simulation.)doc");
    pyfiction::register_sidb_model(model);
    pyfiction::register_lattice(m);
    pyfiction::register_layout(m);
    pyfiction::register_charge_distribution(m);
    auto simulation = pyfiction::def_submodule(
        m, "simulation", R"doc(Simulation engines, results, and analysis tools for SiDB layouts.)doc");
    pyfiction::register_sidb_simulation(simulation);
    auto io = pyfiction::def_submodule(m, "io", R"doc(Read, write, and render SiDB layouts and surface defects.)doc");
    pyfiction::register_sidb_io(io);
    auto simulation_io =
        pyfiction::def_submodule(simulation, "io", R"doc(Export SiDB simulation results and sampled domains.)doc");
    pyfiction::register_sidb_simulation_io(simulation_io);
    auto engines =
        pyfiction::def_submodule(simulation, "engines", R"doc(Simulate the charge configurations of SiDB layouts.)doc");
    pyfiction::register_sidb_simulation_engines(engines);
    auto logic = pyfiction::def_submodule(simulation, "logic",
                                          R"doc(Analyze the logical behavior of SiDB gates and circuits.)doc");
    pyfiction::register_sidb_simulation_logic(logic);
    auto analysis = pyfiction::def_submodule(simulation, "analysis",
                                             R"doc(Analyze physical properties of simulated SiDB layouts.)doc");
    pyfiction::register_sidb_simulation_analysis(analysis);
    auto defects =
        pyfiction::def_submodule(simulation, "defects", R"doc(Evaluate how surface defects affect SiDB operation.)doc");
    pyfiction::register_sidb_simulation_defects(defects);
    auto generators = pyfiction::def_submodule(m, "generators", R"doc(Generate SiDB layouts, gates, and circuits.)doc");
    pyfiction::register_sidb_generators(generators);
}
