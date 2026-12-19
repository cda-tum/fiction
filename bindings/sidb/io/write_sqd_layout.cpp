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
 * @brief Python bindings for `fiction/technology/sidb/io/write_sqd_layout.hpp`.
 * @author Marcel Walter (marcelwa)
 */

#include <fiction/technology/sidb/io/write_sqd_layout.hpp>
#include <fiction/technology/sidb/layout.hpp>
#include <fiction/utils/progress.hpp>

#include <string>

#include <nanobind/nanobind.h>
#include <nanobind/stl/function.h>     // NOLINT(misc-include-cleaner): enables callback conversion
#include <nanobind/stl/string.h>       // NOLINT(misc-include-cleaner)
#include <nanobind/stl/string_view.h>  // NOLINT(misc-include-cleaner): converts callback task names

/**
 * @brief Namespace alias for nanobind.
 */
namespace nb = nanobind;

namespace pyfiction
{

/**
 * @brief Binds write sqd layout helpers.
 * @param m Python module.
 */
void register_write_sqd_layout(nb::module_& m)
{
    m.def(
        "write_sqd_layout",
        [](const fiction::sidb::layout& lyt, const std::string& filename,
           const fiction::utils::progress_callback& on_progress)
        {
            if (on_progress)
            {
                /** @brief Layout snapshot taken while the GIL is held. */
                const auto snapshot = lyt;  // NOLINT(performance-unnecessary-copy-initialization): Callback isolation.
                /** @brief Releases the GIL while the snapshot is written. */
                const nb::gil_scoped_release release{};
                fiction::sidb::io::write_sqd_layout(snapshot, filename, on_progress);
            }
            else
            {
                /** @brief Releases the GIL while the borrowed layout is written. */
                const nb::gil_scoped_release release{};
                fiction::sidb::io::write_sqd_layout(lyt, filename, on_progress);
            }
        },
        nb::arg("layout"), nb::arg("filename"), nb::arg("on_progress").none() = nb::none(),
        R"doc(Save the lattice, tagged SiDBs, and surface defects in SiQAD's SQD format.

The file stores lattice vectors and basis offsets in angstroms. Dot and
defect sites use SiQAD's ``(n, m, l)`` lattice coordinates. Only defects
classified as charged by ``is_charged_defect_type`` retain their Coulomb
parameters.

With a callback, the writer takes a snapshot before the first report.
Callback changes to the layout cannot affect that snapshot. Without a
callback, keep the layout unchanged until the export finishes.

Exceptions from the initial report and progress updates propagate to
the caller. Exceptions from the final cleanup report are ignored.

Args:
    layout: Layout to export.
    filename: Destination file path.
    on_progress: Optional callable receiving ``(task, completed, total)``.
        Counts include both SiDBs and defects.

Raises:
    ValueError: If a lattice component is nonfinite or a charged defect
        has a negative or nonfinite material parameter. The destination
        remains unchanged.
    RuntimeError: If the file cannot be created, written, closed, or replaced.)doc");
}

}  // namespace pyfiction
