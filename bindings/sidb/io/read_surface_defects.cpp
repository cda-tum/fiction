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
 * @brief Python bindings for `fiction/technology/sidb/io/read_surface_defects.hpp`.
 * @author Marcel Walter (marcelwa)
 */

#include <fiction/technology/sidb/io/read_surface_defects.hpp>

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
 * @brief Registers surface-defect import.
 *
 * @param m Python module.
 */
void register_read_surface_defects(nb::module_& m)
{
    // NOLINTBEGIN(bugprone-throw-keyword-missing,bugprone-unused-raii): registers the exception
    // translators with the module; they are not meant to be thrown here
    nb::exception<fiction::sidb::io::unsupported_defect_index_exception>(
        m, "unsupported_defect_index_exception",
        PyExc_ValueError);  // NOLINT(misc-include-cleaner): Included through nanobind.h
    nb::exception<fiction::sidb::io::missing_position_exception>(
        m, "missing_position_exception",
        PyExc_ValueError);  // NOLINT(misc-include-cleaner): Included through nanobind.h
    // NOLINTEND(bugprone-throw-keyword-missing,bugprone-unused-raii)
    m.attr("unsupported_defect_index_exception").attr("__doc__") =
        R"doc(A defect index lies outside the supported range of 0 through 10.)doc";
    m.attr("missing_position_exception").attr("__doc__") =
        R"doc(A row of the defect matrix is shorter than a preceding row.)doc";

    m.def("read_surface_defects",
          nb::overload_cast<const std::string_view&, const std::string_view&>(&fiction::sidb::io::read_surface_defects),
          nb::call_guard<nb::gil_scoped_release>(), nb::arg("filename"), nb::arg("layout_name") = "",
          R"doc(Read a surface defect matrix from a text file.

Each bracketed row contains whitespace-separated indices from 0 to 10.
Zero marks a defect-free site. Column ``x`` of row ``y`` maps to
``site_at_row(x, y)``, counting from zero. Rows with negative or
nonnumeric entries are skipped without advancing the row number.

Indices 1 through 10 denote a stray dangling bond, silicon vacancy,
dihydride pair, single dihydride, 1x1 region, 3x1 region, siloxane,
raised silicon, etch pit, and missing dimer, respectively. This order
can differ from the numeric values in ``sidb_defect_type``.

Args:
    filename: Path to the matrix file.
    layout_name: Name to assign to the layout. Defaults to an empty string.

Returns:
    An H-Si(100)-2x1 layout containing the defects and no SiDBs.

Raises:
    unsupported_defect_index_exception: If an index exceeds 10.
    missing_position_exception: If a row is shorter than an earlier row.
    RuntimeError: If the filename contains a NUL byte or the file cannot
        be opened.)doc");
}

}  // namespace pyfiction
