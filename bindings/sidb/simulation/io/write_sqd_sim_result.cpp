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
 * @brief Python bindings for `fiction/technology/sidb/simulation/io/write_sqd_sim_result.hpp`.
 * @author Marcel Walter (marcelwa)
 */

#include <fiction/technology/sidb/simulation/io/write_sqd_sim_result.hpp>
#include <fiction/technology/sidb/simulation/result.hpp>

#include <string_view>

#include <nanobind/nanobind.h>
#include <nanobind/stl/string_view.h>  // NOLINT(misc-include-cleaner)

/**
 * @brief Namespace alias for nanobind.
 */
namespace nb = nanobind;

namespace pyfiction
{

/**
 * @brief Binds write sqd sim result helpers.
 * @param m Python module.
 */
void register_write_sqd_sim_result(nb::module_& m)
{
    m.def("write_sqd_sim_result",
          nb::overload_cast<const fiction::sidb::simulation::result&, const std::string_view&>(
              &fiction::sidb::simulation::io::write_sqd_sim_result),
          nb::call_guard<nb::gil_scoped_release>(), nb::arg("sim_result"), nb::arg("filename"),
          R"doc(Save a simulation result in SiQAD XML format.

The file uses ångströms for SiDB coordinates, eV for energies, and seconds
for runtime. Distributions are sorted by energy, with no guaranteed order
for ties. Invalid input leaves an existing file unchanged.

Args:
    sim_result: Simulation result to export.
    filename: Path of the SiQAD result file.

Raises:
    ValueError: If distribution sites differ from the layout, a parameter name is
        invalid for XML, or the metadata contains invalid UTF-8 or XML characters.
    IndexError: If a site has an invalid lattice basis index.
    RuntimeError: If the output file cannot be created, written, closed, or replaced.)doc");
}

}  // namespace pyfiction
