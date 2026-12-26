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
 * @brief Python bindings for `fiction/technology/sidb/io/read_sqd_layout.hpp`.
 * @author Marcel Walter (marcelwa)
 * @author Jan Drewniok (Drewniok)
 */

#include <fiction/technology/sidb/io/read_sqd_layout.hpp>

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
 * @brief Binds read sqd layout helpers.
 * @param m Python module.
 */
void register_read_sqd_layout(nb::module_& m)
{
    // NOLINTBEGIN(bugprone-throw-keyword-missing,bugprone-unused-raii): registers the exception
    // translator with the module; it is not meant to be thrown here
    nb::exception<fiction::sidb::io::sqd_parsing_error>(
        m, "sqd_parsing_error",
        PyExc_RuntimeError);  // NOLINT(misc-include-cleaner): Included through nanobind.h
    // NOLINTEND(bugprone-throw-keyword-missing,bugprone-unused-raii)
    m.attr("sqd_parsing_error").attr("__doc__") = R"doc(The SQD file contains invalid SiQAD data.)doc";

    m.def("read_sqd_layout",
          nb::overload_cast<const std::string_view&, const std::string_view&>(&fiction::sidb::io::read_sqd_layout),
          nb::arg("filename"), nb::arg("layout_name") = "",
          R"doc(Load a SiQAD design from an SQD file.

The file must have one ``siqad`` root, no text outside it, and no NUL
bytes. Explicit geometry requires two lattice vectors and two basis
sites with finite coordinates in angstroms. Without geometry, the reader
accepts ``Si(100) 2x1`` and ``Si(111) 1x1`` and defaults to the former
if the name is absent.

Args:
    filename: Path to the SQD file.
    layout_name: Name to assign to the layout. Defaults to an empty string.

Returns:
    An SiDB layout with the file's lattice geometry, tagged dots, and defects.

Raises:
    sqd_parsing_error: If the SQD data is malformed or a lattice specified
        only by name is unknown.
    RuntimeError: If the filename contains a NUL byte or the file cannot
        be opened.)doc",
          nb::call_guard<nb::gil_scoped_release>());
}

}  // namespace pyfiction
