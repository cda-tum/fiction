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
 * @brief Python bindings for `fiction/technology/sidb/layout.hpp`.
 * @author Marcel Walter (marcelwa)
 */

#include <fiction/technology/sidb/io/print_sidb_layout.hpp>
#include <fiction/technology/sidb/lattice.hpp>
#include <fiction/technology/sidb/layout.hpp>

#include <functional>
#include <optional>
#include <sstream>
#include <string>

#include <nanobind/nanobind.h>
#include <nanobind/operators.h>
#include <nanobind/stl/optional.h>       // NOLINT(misc-include-cleaner)
#include <nanobind/stl/pair.h>           // NOLINT(misc-include-cleaner)
#include <nanobind/stl/string.h>         // NOLINT(misc-include-cleaner)
#include <nanobind/stl/unordered_set.h>  // NOLINT(misc-include-cleaner)
#include <nanobind/stl/vector.h>         // NOLINT(misc-include-cleaner)

/**
 * @brief Namespace alias for nanobind.
 */
namespace nb = nanobind;

namespace pyfiction
{

/**
 * @brief Registers SiDB layouts and their dot and defect operations.
 *
 * @param m Python module.
 */
void register_layout(nb::module_& m)
{
    // Keep the GIL for scalar queries, binary searches, and views converted through the Python API.
    using fiction::sidb::layout;

    nb::enum_<fiction::sidb::dot_tag>(m, "sidb_dot_tag",
                                      R"doc(Role of an SiDB in a layout, including an empty site.)doc")
        .value("EMPTY", fiction::sidb::dot_tag::EMPTY, R"doc(No SiDB occupies this site.)doc")
        .value("NORMAL", fiction::sidb::dot_tag::NORMAL, R"doc(An SiDB without a special role.)doc")
        .value("INPUT", fiction::sidb::dot_tag::INPUT, R"doc(A primary input SiDB.)doc")
        .value("OUTPUT", fiction::sidb::dot_tag::OUTPUT, R"doc(A primary output SiDB.)doc")
        .value("LOGIC", fiction::sidb::dot_tag::LOGIC,
               R"doc(An SiDB used for logic, such as a dot in a gate design canvas.)doc");

    nb::class_<layout>(m, "sidb_layout", R"doc(Tagged SiDBs and surface defects on a silicon lattice.

The layout lists SiDBs and defects in raster order. Charge distributions
use the order of ``sidbs()`` at creation. Adding or removing an SiDB can
change the indices of sites that follow it.)doc")
        .def(nb::init<>(), R"doc(Create an unnamed, empty layout on the H-Si(100)-2x1 lattice.)doc")
        .def(nb::init<const fiction::sidb::lattice&, std::string>(), nb::arg("lattice"), nb::arg("name") = "",
             R"doc(Create an empty layout on a chosen surface.

Args:
    lattice: Surface geometry for the SiDBs and defects.
    name: Optional layout name. The default is an empty string.)doc")
        .def("get_lattice", &layout::get_lattice,
             R"doc(Return the surface lattice used to locate dots and defects.)doc")
        .def("set_lattice", &layout::set_lattice, nb::arg("lattice"),
             R"doc(Change the surface geometry while keeping all lattice coordinates.

Args:
    lattice: New lattice for converting sites to physical positions.)doc")
        .def("get_layout_name", &layout::get_layout_name,
             R"doc(Return the layout name, or an empty string for an unnamed layout.)doc")
        .def("set_layout_name", &layout::set_layout_name, nb::arg("name"), R"doc(Rename the layout.

Args:
    name: New layout name.)doc")

        // Keep the GIL for individual site updates; a release adds overhead to these common mutations.
        .def("assign_sidb", &layout::assign_sidb, nb::arg("site"), nb::arg("dot_tag") = fiction::sidb::dot_tag::NORMAL,
             R"doc(Place, retag, or remove an SiDB.

Args:
    site: Lattice site to update.
    dot_tag: New role, defaulting to ``sidb_dot_tag.NORMAL``. Use
        ``sidb_dot_tag.EMPTY`` to remove the SiDB.

Raises:
    MemoryError: If the new SiDB cannot be allocated. Existing dots are unchanged.)doc")
        .def("get_dot_tag", &layout::get_dot_tag, nb::arg("site"),
             R"doc(Look up the role of an SiDB.

Args:
    site: Lattice site to inspect.

Returns:
    The dot tag, or ``sidb_dot_tag.EMPTY`` if the site has no SiDB.)doc")
        .def("is_empty_site", &layout::is_empty_site, nb::arg("site"),
             R"doc(Check whether a site is free of SiDBs.

Args:
    site: Lattice site to inspect.

Returns:
    True if the site has no SiDB, even if it has a defect.)doc")
        .def("is_empty", &layout::is_empty,
             R"doc(Return True if the layout contains no SiDBs, regardless of defects.)doc")
        .def("num_dots", &layout::num_dots, R"doc(Return the number of SiDBs in the layout.)doc")
        .def("num_dots_with_tag", &layout::num_dots_with_tag, nb::call_guard<nb::gil_scoped_release>(),
             nb::arg("dot_tag"),
             R"doc(Count SiDBs with a given role.

Args:
    dot_tag: Role to count.

Returns:
    The number of matching SiDBs. Empty sites never count.)doc")
        .def("dots_with_tag", &layout::dots_with_tag, nb::call_guard<nb::gil_scoped_release>(), nb::arg("dot_tag"),
             R"doc(Find SiDBs with a given role.

Args:
    dot_tag: Role to select.

Returns:
    A list of matching sites in raster order. Empty sites are omitted.)doc")
        .def("sidbs", &layout::sidbs, R"doc(Return all SiDB sites in raster order, sorted by row and then column.)doc")
        .def("index_of", &layout::index_of, nb::arg("site"),
             R"doc(Find the position of an SiDB in raster order.

Args:
    site: Lattice site to locate.

Returns:
    The zero-based index in ``sidbs()``, or None if the site has no SiDB.)doc")
        .def("num_pis", &layout::num_pis, nb::call_guard<nb::gil_scoped_release>(),
             R"doc(Return the number of primary input SiDBs.)doc")
        .def("num_pos", &layout::num_pos, nb::call_guard<nb::gil_scoped_release>(),
             R"doc(Return the number of primary output SiDBs.)doc")
        .def("is_pi", &layout::is_pi, nb::arg("site"),
             R"doc(Check for a primary input.

Args:
    site: Lattice site to inspect.

Returns:
    True if the SiDB at this site has the input tag.)doc")
        .def("is_po", &layout::is_po, nb::arg("site"),
             R"doc(Check for a primary output.

Args:
    site: Lattice site to inspect.

Returns:
    True if the SiDB at this site has the output tag.)doc")
        .def(
            "pis", [](const layout& lyt) { return lyt.dots_with_tag(fiction::sidb::dot_tag::INPUT); },
            nb::call_guard<nb::gil_scoped_release>(),
            R"doc(Return the list of primary input sites in raster order.)doc")
        .def(
            "pos", [](const layout& lyt) { return lyt.dots_with_tag(fiction::sidb::dot_tag::OUTPUT); },
            nb::call_guard<nb::gil_scoped_release>(),
            R"doc(Return the list of primary output sites in raster order.)doc")

        // Keep individual defect updates under the GIL, as with individual dot updates.
        .def("assign_defect", &layout::assign_defect, nb::arg("site"), nb::arg("defect"),
             R"doc(Place, replace, or remove a surface defect.

Args:
    site: Lattice site to update.
    defect: Defect to place. A defect of type ``sidb_defect_type.NONE``
        removes the current defect.)doc")
        .def("move_defect", &layout::move_defect, nb::arg("source"), nb::arg("target"),
             R"doc(Move a surface defect, replacing any defect at the destination.

Args:
    source: Site of the defect. If absent, the layout stays unchanged.
    target: Destination site. Moving a defect to its own site has no effect.)doc")
        .def("get_defect", &layout::get_defect, nb::arg("site"),
             R"doc(Look up a surface defect.

Args:
    site: Lattice site to inspect.

Returns:
    The defect at this site, or a defect of type ``sidb_defect_type.NONE``.)doc")
        .def("num_defects", &layout::num_defects, R"doc(Return the number of surface defects.)doc")
        .def("num_positively_charged_defects", &layout::num_positively_charged_defects,
             nb::call_guard<nb::gil_scoped_release>(), R"doc(Return the number of defects with positive charge.)doc")
        .def("num_negatively_charged_defects", &layout::num_negatively_charged_defects,
             nb::call_guard<nb::gil_scoped_release>(), R"doc(Return the number of defects with negative charge.)doc")
        .def("num_charged_defects", &layout::num_charged_defects, nb::call_guard<nb::gil_scoped_release>(),
             R"doc(Count defects with nonzero charge or a charged defect type.

This uses ``is_charged_defect_type``. At zero charge, stray dangling bonds
and silicon vacancies count toward both this total and ``num_neutral_defects()``.)doc")
        .def("num_neutral_defects", &layout::num_neutral_defects, nb::call_guard<nb::gil_scoped_release>(),
             R"doc(Return the number of defects with zero charge, including charged types.)doc")
        .def("defects", &layout::defects, R"doc(Return a list of ``(site, defect)`` pairs in raster order.)doc")
        .def("affected_sidbs", &layout::affected_sidbs, nb::call_guard<nb::gil_scoped_release>(), nb::arg("site"),
             nb::arg("charged_defect_spacing_overwrite") = std::nullopt,
             nb::arg("neutral_defect_spacing_overwrite") = std::nullopt,
             R"doc(Find the lattice sites within the reach of one defect.

The rectangle extends in both directions along each lattice vector and
stops at the signed 32-bit coordinate limits. Every site keeps the defect's
basis index. The set includes empty sites and can use substantial memory.

Args:
    site: Location of the defect.
    charged_defect_spacing_overwrite: Horizontal and vertical extents in
        unit cells for charged defects. None selects ``(26, 13)``.
    neutral_defect_spacing_overwrite: Horizontal and vertical extents in
        unit cells for neutral defects. None selects ``(1, 0)``.

Returns:
    A set of affected sites, empty if the site has no defect.

Raises:
    TypeError: If an extent is outside the range 0 to 65535.)doc")
        .def("all_affected_sidbs", &layout::all_affected_sidbs, nb::call_guard<nb::gil_scoped_release>(),
             nb::arg("charged_defect_spacing_overwrite") = std::nullopt,
             nb::arg("neutral_defect_spacing_overwrite") = std::nullopt,
             R"doc(Find the sites within reach of any surface defect.

The result includes every affected site and can use substantial memory.

Args:
    charged_defect_spacing_overwrite: Horizontal and vertical extents in
        unit cells for charged defects. None selects ``(26, 13)``.
    neutral_defect_spacing_overwrite: Horizontal and vertical extents in
        unit cells for neutral defects. None selects ``(1, 0)``.

Returns:
    The union of the sets from ``affected_sidbs()``, including empty sites.

Raises:
    TypeError: If an extent is outside the range 0 to 65535.)doc")

        .def("bounding_box", &layout::bounding_box, nb::call_guard<nb::gil_scoped_release>(),
             R"doc(Return the smallest rectangle covering all SiDBs and defects.

Returns:
    A pair of sites at the northwest and southeast corners. Both are
    the origin if there are no SiDBs or defects.)doc")
        // NOLINTBEGIN(misc-redundant-expression): nanobind operator bindings intentionally compare placeholder objects.
        .def(nb::self == nb::self, nb::call_guard<nb::gil_scoped_release>(), R"doc(Compare the contents of two layouts.

Args:
    arg: Layout to compare.

Returns:
    True if the lattices, names, tagged SiDBs, and defects match.)doc")
        .def(nb::self != nb::self, nb::call_guard<nb::gil_scoped_release>(), R"doc(Check whether two layouts differ.

Args:
    arg: Layout to compare.

Returns:
    True if the lattices, names, tagged SiDBs, or defects differ.)doc")
        // NOLINTEND(misc-redundant-expression)
        .def(
            "__hash__", [](const layout& lyt) { return std::hash<layout>{}(lyt); },
            nb::call_guard<nb::gil_scoped_release>(), R"doc(Return a hash of the current SiDB sites and tags.)doc")
        .def(
            "__repr__",
            [](const layout& lyt)
            {
                std::stringstream stream{};
                fiction::sidb::io::print_sidb_layout(stream, lyt, false);
                return stream.str();
            },
            nb::call_guard<nb::gil_scoped_release>(), R"doc(Return a plain-text drawing of the layout.)doc")

        ;
}

}  // namespace pyfiction
