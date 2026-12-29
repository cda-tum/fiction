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
 * @brief Python binding for the textual SiDB layout printer.
 * @author Marcel Walter (marcelwa)
 */

#include <fiction/technology/sidb/charge_distribution.hpp>
#include <fiction/technology/sidb/io/print_sidb_layout.hpp>
#include <fiction/technology/sidb/layout.hpp>

#include <optional>
#include <sstream>

#include <nanobind/nanobind.h>
#include <nanobind/stl/optional.h>  // NOLINT(misc-include-cleaner)
#include <nanobind/stl/string.h>    // NOLINT(misc-include-cleaner)

/**
 * @brief Namespace alias for nanobind.
 */
namespace nb = nanobind;

namespace pyfiction
{

/**
 * @brief Binds print sidb layout helpers.
 * @param m Python module.
 */
void register_print_sidb_layout(nb::module_& m)
{
    m.def(
        "print_sidb_layout",
        [](const fiction::sidb::layout& lyt, const std::optional<fiction::sidb::charge_distribution>& cd,
           const bool lat_color, const bool crop_layout, const bool draw_lattice)
        {
            std::ostringstream os{};
            fiction::sidb::io::print_sidb_layout(os, lyt, cd.has_value() ? &*cd : nullptr, lat_color, crop_layout,
                                                 draw_lattice);
            return os.str();
        },
        nb::call_guard<nb::gil_scoped_release>(), nb::arg("layout"), nb::arg("charge_distribution") = nb::none(),
        nb::arg("lat_color") = true, nb::arg("crop_layout") = false, nb::arg("draw_lattice") = true,
        R"doc(Render the SiDB layout as a string for terminal display.

The diagram separates H-Si(100)-2x1 dimer rows with blank lines and
indents alternate H-Si(111)-1x1 rows. It distinguishes SiDB roles,
defects, and empty sites. Runtime and output size grow with the area
of the bounding box, even for sparse layouts.

Args:
    layout: Layout to draw.
    charge_distribution: Charge states on the same SiDB sites. Charged
        dots appear filled and neutral dots hollow. Leave as None to
        show dot roles instead.
    lat_color: Include terminal color codes. Defaults to True.
    crop_layout: If True, pad the bounding box by two columns and one
        unit cell and include complete dimer rows. Defaults to False.
    draw_lattice: Show empty sites as dots. Defaults to True.

Returns:
    A multiline diagram, or an empty-layout message for a bare surface.

Raises:
    ValueError: If the charge distribution covers different SiDB sites.
    IndexError: If padding extends beyond the lattice coordinate range.)doc");
}

}  // namespace pyfiction
