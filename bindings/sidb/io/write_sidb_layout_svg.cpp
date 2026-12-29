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
 * @brief Python bindings for `fiction/technology/sidb/io/write_sidb_layout_svg.hpp`.
 * @author Marcel Walter (marcelwa)
 */

#include <fiction/technology/sidb/charge_distribution.hpp>
#include <fiction/technology/sidb/io/write_sidb_layout_svg.hpp>
#include <fiction/technology/sidb/layout.hpp>

#include <sstream>
#include <string_view>

#include <nanobind/nanobind.h>
#include <nanobind/stl/array.h>          // NOLINT(misc-include-cleaner)
#include <nanobind/stl/function.h>       // NOLINT(misc-include-cleaner): enables callback conversion
#include <nanobind/stl/optional.h>       // NOLINT(misc-include-cleaner)
#include <nanobind/stl/pair.h>           // NOLINT(misc-include-cleaner)
#include <nanobind/stl/string.h>         // NOLINT(misc-include-cleaner)
#include <nanobind/stl/string_view.h>    // NOLINT(misc-include-cleaner)
#include <nanobind/stl/tuple.h>          // NOLINT(misc-include-cleaner)
#include <nanobind/stl/unordered_map.h>  // NOLINT(misc-include-cleaner)
#include <nanobind/stl/vector.h>         // NOLINT(misc-include-cleaner)

/**
 * @brief Namespace alias for nanobind.
 */
namespace nb = nanobind;

namespace pyfiction
{

/** @brief Native options constructed for each Python call. */
using write_sidb_layout_svg_options = fiction::sidb::io::write_sidb_layout_svg_params;

/**
 * @brief Registers SVG export and its rendering parameters.
 *
 * @param m Python module.
 */
void register_write_sidb_layout_svg(nb::module_& m)
{
    nb::enum_<write_sidb_layout_svg_options::color_mode>(m, "color_mode",
                                                         R"doc(Background and dot palette for SVG output.)doc")
        .value("LIGHT", write_sidb_layout_svg_options::color_mode::LIGHT, R"doc(Use a light background.)doc")
        .value("DARK", write_sidb_layout_svg_options::color_mode::DARK, R"doc(Use a dark background.)doc");

    nb::enum_<write_sidb_layout_svg_options::sidb_lattice_mode>(m, "sidb_lattice_mode",
                                                                R"doc(Visibility of lattice points in the SVG.)doc")
        .value("SHOW_LATTICE", write_sidb_layout_svg_options::sidb_lattice_mode::SHOW_LATTICE,
               R"doc(Draw lattice points beneath the SiDBs.)doc")
        .value("HIDE_LATTICE", write_sidb_layout_svg_options::sidb_lattice_mode::HIDE_LATTICE,
               R"doc(Draw the SiDBs without the underlying lattice.)doc");

    m.def(
        "write_sidb_layout_svg",
        [](const fiction::sidb::layout& layout, const std::string_view& filename,
           const decltype(fiction::sidb::io::write_sidb_layout_svg_params{}.on_progress)&       on_progress,
           const decltype(fiction::sidb::io::write_sidb_layout_svg_params{}.lattice_point_size) lattice_point_size,
           const decltype(fiction::sidb::io::write_sidb_layout_svg_params{}.sidb_size)          sidb_size,
           const decltype(fiction::sidb::io::write_sidb_layout_svg_params{}.sidb_border_width)  sidb_border_width,
           const decltype(fiction::sidb::io::write_sidb_layout_svg_params{}.color_background)   color_background,
           const decltype(fiction::sidb::io::write_sidb_layout_svg_params{}.lattice_mode)       lattice_mode)
        {
            const fiction::sidb::io::write_sidb_layout_svg_params ps{.lattice_point_size = lattice_point_size,
                                                                     .sidb_size          = sidb_size,
                                                                     .sidb_border_width  = sidb_border_width,
                                                                     .color_background   = color_background,
                                                                     .lattice_mode       = lattice_mode,
                                                                     .on_progress        = on_progress};
            const nb::gil_scoped_release                          release{};
            fiction::sidb::io::write_sidb_layout_svg(layout, filename, ps);
        },
        nb::arg("layout"), nb::arg("filename"), nb::kw_only(), nb::arg("on_progress").none() = nb::none(),
        nb::arg("lattice_point_size") = fiction::sidb::io::write_sidb_layout_svg_params{}.lattice_point_size,
        nb::arg("sidb_size")          = fiction::sidb::io::write_sidb_layout_svg_params{}.sidb_size,
        nb::arg("sidb_border_width")  = fiction::sidb::io::write_sidb_layout_svg_params{}.sidb_border_width,
        nb::arg("color_background")   = fiction::sidb::io::write_sidb_layout_svg_params{}.color_background,
        nb::arg("lattice_mode")       = fiction::sidb::io::write_sidb_layout_svg_params{}.lattice_mode,
        R"doc(Write a drawing of the SiDBs at their physical positions to an SVG file.

One SVG unit corresponds to one angstrom. The drawing omits surface
defects, but their positions contribute to the bounding box. Showing
the lattice draws every site in that box.

Args:
    layout: Layout to draw. Keep it unchanged while rendering.
    filename: Destination file path.
    on_progress: Optional callable receiving ``(task, completed, total)``.
        Lattice sites and SiDBs are reported separately.
    lattice_point_size: Radius of each lattice point in SVG units.
    sidb_size: Radius of each SiDB in SVG units.
    sidb_border_width: Stroke width of the SiDB outlines in SVG units.
    color_background: Background palette. Defaults to ``color_mode.DARK``.
    lattice_mode: Whether to draw the lattice. Defaults to
        ``sidb_lattice_mode.SHOW_LATTICE``.

Raises:
    IndexError: If padding exceeds the lattice coordinate range.
    RuntimeError: If the file cannot be created, written, closed, or replaced.)doc");

    m.def(
        "write_sidb_layout_svg_to_string",
        [](const fiction::sidb::layout&                                       layout,
           const decltype(write_sidb_layout_svg_options{}.on_progress)&       on_progress,
           const decltype(write_sidb_layout_svg_options{}.lattice_point_size) lattice_point_size,
           const decltype(write_sidb_layout_svg_options{}.sidb_size)          sidb_size,
           const decltype(write_sidb_layout_svg_options{}.sidb_border_width)  sidb_border_width,
           const decltype(write_sidb_layout_svg_options{}.color_background)   color_background,
           const decltype(write_sidb_layout_svg_options{}.lattice_mode)       lattice_mode)
        {
            const write_sidb_layout_svg_options params{.lattice_point_size = lattice_point_size,
                                                       .sidb_size          = sidb_size,
                                                       .sidb_border_width  = sidb_border_width,
                                                       .color_background   = color_background,
                                                       .lattice_mode       = lattice_mode,
                                                       .on_progress        = on_progress};
            const nb::gil_scoped_release        release{};

            std::ostringstream oss;
            fiction::sidb::io::write_sidb_layout_svg(layout, oss, params);
            return oss.str();
        },
        nb::arg("layout"), nb::kw_only(), nb::arg("on_progress").none() = nb::none(),
        nb::arg("lattice_point_size") = write_sidb_layout_svg_options{}.lattice_point_size,
        nb::arg("sidb_size")          = write_sidb_layout_svg_options{}.sidb_size,
        nb::arg("sidb_border_width")  = write_sidb_layout_svg_options{}.sidb_border_width,
        nb::arg("color_background")   = write_sidb_layout_svg_options{}.color_background,
        nb::arg("lattice_mode")       = write_sidb_layout_svg_options{}.lattice_mode,
        R"doc(Render the SiDBs at their physical positions as SVG text.

One SVG unit corresponds to one angstrom. The drawing omits surface
defects, but their positions contribute to the bounding box. Showing
the lattice draws every site in that box.

Args:
    layout: Layout to draw. Keep it unchanged while rendering.
    on_progress: Optional callable receiving ``(task, completed, total)``.
        Lattice sites and SiDBs are reported separately.
    lattice_point_size: Radius of each lattice point in SVG units.
    sidb_size: Radius of each SiDB in SVG units.
    sidb_border_width: Stroke width of the SiDB outlines in SVG units.
    color_background: Background palette. Defaults to ``color_mode.DARK``.
    lattice_mode: Whether to draw the lattice. Defaults to
        ``sidb_lattice_mode.SHOW_LATTICE``.

Returns:
    The complete SVG document as a string.

Raises:
    IndexError: If padding exceeds the lattice coordinate range.)doc");

    m.def(
        "write_sidb_layout_svg",
        [](const fiction::sidb::layout& layout, const fiction::sidb::charge_distribution& charge_distribution,
           const std::string_view&                                                              filename,
           const decltype(fiction::sidb::io::write_sidb_layout_svg_params{}.on_progress)&       on_progress,
           const decltype(fiction::sidb::io::write_sidb_layout_svg_params{}.lattice_point_size) lattice_point_size,
           const decltype(fiction::sidb::io::write_sidb_layout_svg_params{}.sidb_size)          sidb_size,
           const decltype(fiction::sidb::io::write_sidb_layout_svg_params{}.sidb_border_width)  sidb_border_width,
           const decltype(fiction::sidb::io::write_sidb_layout_svg_params{}.color_background)   color_background,
           const decltype(fiction::sidb::io::write_sidb_layout_svg_params{}.lattice_mode)       lattice_mode)
        {
            const fiction::sidb::io::write_sidb_layout_svg_params ps{.lattice_point_size = lattice_point_size,
                                                                     .sidb_size          = sidb_size,
                                                                     .sidb_border_width  = sidb_border_width,
                                                                     .color_background   = color_background,
                                                                     .lattice_mode       = lattice_mode,
                                                                     .on_progress        = on_progress};
            const nb::gil_scoped_release                          release{};
            fiction::sidb::io::write_sidb_layout_svg(layout, charge_distribution, filename, ps);
        },
        nb::arg("layout"), nb::arg("charge_distribution"), nb::arg("filename"), nb::kw_only(),
        nb::arg("on_progress").none() = nb::none(),
        nb::arg("lattice_point_size") = fiction::sidb::io::write_sidb_layout_svg_params{}.lattice_point_size,
        nb::arg("sidb_size")          = fiction::sidb::io::write_sidb_layout_svg_params{}.sidb_size,
        nb::arg("sidb_border_width")  = fiction::sidb::io::write_sidb_layout_svg_params{}.sidb_border_width,
        nb::arg("color_background")   = fiction::sidb::io::write_sidb_layout_svg_params{}.color_background,
        nb::arg("lattice_mode")       = fiction::sidb::io::write_sidb_layout_svg_params{}.lattice_mode,
        R"doc(Write an SVG file with SiDBs colored by charge and neutral sites hollow.

One SVG unit corresponds to one angstrom. The drawing omits surface
defects, but their positions contribute to the bounding box. Showing
the lattice draws every site in that box.

Args:
    layout: Layout to draw. Keep it unchanged while rendering.
    charge_distribution: Charge states on the layout's SiDB sites.
        Keep them unchanged while rendering.
    filename: Destination file path.
    on_progress: Optional callable receiving ``(task, completed, total)``.
        Lattice sites and SiDBs are reported separately.
    lattice_point_size: Radius of each lattice point in SVG units.
    sidb_size: Radius of each SiDB in SVG units.
    sidb_border_width: Stroke width of the SiDB outlines in SVG units.
    color_background: Background palette. Defaults to ``color_mode.DARK``.
    lattice_mode: Whether to draw the lattice. Defaults to
        ``sidb_lattice_mode.SHOW_LATTICE``.

Raises:
    ValueError: If the charge distribution covers different SiDB sites.
    IndexError: If padding exceeds the lattice coordinate range.
    RuntimeError: If the file cannot be created, written, closed, or replaced.)doc");

    m.def(
        "write_sidb_layout_svg_to_string",
        [](const fiction::sidb::layout& layout, const fiction::sidb::charge_distribution& cd,
           const decltype(write_sidb_layout_svg_options{}.on_progress)&       on_progress,
           const decltype(write_sidb_layout_svg_options{}.lattice_point_size) lattice_point_size,
           const decltype(write_sidb_layout_svg_options{}.sidb_size)          sidb_size,
           const decltype(write_sidb_layout_svg_options{}.sidb_border_width)  sidb_border_width,
           const decltype(write_sidb_layout_svg_options{}.color_background)   color_background,
           const decltype(write_sidb_layout_svg_options{}.lattice_mode)       lattice_mode)
        {
            const write_sidb_layout_svg_options params{.lattice_point_size = lattice_point_size,
                                                       .sidb_size          = sidb_size,
                                                       .sidb_border_width  = sidb_border_width,
                                                       .color_background   = color_background,
                                                       .lattice_mode       = lattice_mode,
                                                       .on_progress        = on_progress};
            const nb::gil_scoped_release        release{};

            std::ostringstream oss;
            fiction::sidb::io::write_sidb_layout_svg(layout, cd, oss, params);
            return oss.str();
        },
        nb::arg("layout"), nb::arg("charge_distribution"), nb::kw_only(), nb::arg("on_progress").none() = nb::none(),
        nb::arg("lattice_point_size") = write_sidb_layout_svg_options{}.lattice_point_size,
        nb::arg("sidb_size")          = write_sidb_layout_svg_options{}.sidb_size,
        nb::arg("sidb_border_width")  = write_sidb_layout_svg_options{}.sidb_border_width,
        nb::arg("color_background")   = write_sidb_layout_svg_options{}.color_background,
        nb::arg("lattice_mode")       = write_sidb_layout_svg_options{}.lattice_mode,
        R"doc(Render the SiDB charge distribution as SVG text.

One SVG unit corresponds to one angstrom. The drawing omits surface
defects, but their positions contribute to the bounding box. Showing
the lattice draws every site in that box.

Args:
    layout: Layout to draw. Keep it unchanged while rendering.
    charge_distribution: Charge states on the layout's SiDB sites.
        Keep them unchanged while rendering.
    on_progress: Optional callable receiving ``(task, completed, total)``.
        Lattice sites and SiDBs are reported separately.
    lattice_point_size: Radius of each lattice point in SVG units.
    sidb_size: Radius of each SiDB in SVG units.
    sidb_border_width: Stroke width of the SiDB outlines in SVG units.
    color_background: Background palette. Defaults to ``color_mode.DARK``.
    lattice_mode: Whether to draw the lattice. Defaults to
        ``sidb_lattice_mode.SHOW_LATTICE``.

Returns:
    An SVG string with SiDBs colored by charge and neutral sites hollow.

Raises:
    ValueError: If the charge distribution covers different SiDB sites.
    IndexError: If padding exceeds the lattice coordinate range.)doc");
}

}  // namespace pyfiction
