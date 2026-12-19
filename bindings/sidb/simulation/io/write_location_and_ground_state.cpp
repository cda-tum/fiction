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
 * @brief Python bindings for `fiction/technology/sidb/simulation/io/write_location_and_ground_state.hpp`.
 * @author Marcel Walter (marcelwa)
 */

#include <fiction/technology/sidb/simulation/io/write_location_and_ground_state.hpp>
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
 * @brief Binds write location and ground state helpers.
 * @param m Python module.
 */
void register_write_location_and_ground_state(nb::module_& m)
{
    m.def("write_location_and_ground_state",
          nb::overload_cast<const fiction::sidb::simulation::result&, const std::string_view&>(
              &fiction::sidb::simulation::io::write_location_and_ground_state),
          nb::call_guard<nb::gil_scoped_release>(), nb::arg("sim_result"), nb::arg("filename"),
          R"doc(Write SiDB positions in nm and ground-state charges as semicolon-separated CSV.

Each ground state gets a column, preserving duplicates and input order.
The writer compares energies in eV rounded to six decimal places and
includes states less than 1e-6 eV above the rounded minimum. An empty
result produces an empty file.
Invalid input leaves an existing file unchanged.

Args:
    sim_result: Simulation result to export.
    filename: Path of the CSV file.

Raises:
    ValueError: If a distribution has nonfinite energy or its sites differ from the layout.
    IndexError: If a site has an invalid lattice basis index.
    RuntimeError: If the output file cannot be created, written, closed, or replaced.)doc");
}

}  // namespace pyfiction
