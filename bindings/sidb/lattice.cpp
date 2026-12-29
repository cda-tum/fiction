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
 * @brief Python bindings for `fiction/technology/sidb/lattice.hpp`.
 * @author Marcel Walter (marcelwa)
 */

#include <fiction/technology/sidb/lattice.hpp>

#include <array>
#include <cstdint>
#include <functional>
#include <stdexcept>
#include <string>

#include <nanobind/nanobind.h>
#include <nanobind/operators.h>
#include <nanobind/stl/array.h>   // NOLINT(misc-include-cleaner)
#include <nanobind/stl/pair.h>    // NOLINT(misc-include-cleaner)
#include <nanobind/stl/string.h>  // NOLINT(misc-include-cleaner)
#include <nanobind/stl/vector.h>  // NOLINT(misc-include-cleaner)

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
void register_lattice(nb::module_& m)
{
    // Keep the GIL for scalar lattice arithmetic and properties; releasing it costs more than these operations.
    nb::class_<fiction::sidb::lattice_site>(m, "lattice_site",
                                            R"doc(A site on the silicon surface, identified by ``(x, y, z)``.

The coordinates correspond to SiQAD's ``(n, m, l)`` in SQD files. The first
two select a unit cell. The third picks one of its two basis sites.
Sorting sites gives raster order by ``y``, then ``z``, then ``x``.)doc")
        .def(nb::init<>(), R"doc(Create the site at the origin, ``(0, 0, 0)``.)doc")
        .def(nb::init<int32_t, int32_t, int8_t>(), nb::arg("x"), nb::arg("y"), nb::arg("z"),
             R"doc(Select a basis site in a unit cell.

Args:
    x: Steps along the first lattice vector.
    y: Steps along the second lattice vector.
    z: Basis index, either 0 or 1.

Raises:
    TypeError: The x or y value does not fit in 32 signed bits, or z
        does not fit in 8 signed bits.
    IndexError: The signed 8-bit basis index is neither 0 nor 1.)doc")
        .def(nb::init<int32_t, int32_t>(), nb::arg("x"), nb::arg("y"),
             R"doc(Select the first basis site, ``(x, y, 0)``.

Args:
    x: Steps along the first lattice vector.
    y: Steps along the second lattice vector.

Raises:
    TypeError: A coordinate is outside the signed 32-bit range.)doc")
        .def_rw("x", &fiction::sidb::lattice_site::x,
                R"doc(Signed 32-bit step count along the first lattice vector.)doc")
        .def_rw("y", &fiction::sidb::lattice_site::y,
                R"doc(Signed 32-bit step count along the second lattice vector.)doc")
        .def_prop_rw(
            "z", [](const fiction::sidb::lattice_site& s) { return s.z; },
            [](fiction::sidb::lattice_site& s, const int64_t z)
            {
                if (z != 0 && z != 1)
                {
                    throw std::out_of_range("Invalid lattice basis index");
                }
                s.z = static_cast<int8_t>(z);
            },
            R"doc(Basis index within the unit cell.

Raises:
    TypeError: The value is outside the signed 64-bit range.
    IndexError: The signed 64-bit index is neither 0 nor 1.)doc")
        // NOLINTBEGIN(misc-redundant-expression): nanobind operator bindings intentionally compare placeholder objects.
        .def(nb::self == nb::self, R"doc(Compare all three coordinates.

Args:
    arg: Site to compare.

Returns:
    True if both sites have the same coordinates.)doc")
        .def(nb::self != nb::self, R"doc(Check whether two sites differ.

Args:
    arg: Site to compare.

Returns:
    True if any coordinate differs.)doc")
        .def(nb::self < nb::self, R"doc(Compare sites in raster order.

Args:
    arg: Site to compare.

Returns:
    True if this site comes before ``arg``.)doc")
        .def(nb::self <= nb::self, R"doc(Compare sites in raster order.

Args:
    arg: Site to compare.

Returns:
    True if this site comes before or equals ``arg``.)doc")
        .def(nb::self > nb::self, R"doc(Compare sites in raster order.

Args:
    arg: Site to compare.

Returns:
    True if this site comes after ``arg``.)doc")
        .def(nb::self >= nb::self, R"doc(Compare sites in raster order.

Args:
    arg: Site to compare.

Returns:
    True if this site comes after or equals ``arg``.)doc")
        .def(nb::self + nb::self, R"doc(Add the column and row coordinates of two sites.

Args:
    arg: Site to add.

Returns:
    A new site. If both basis indices are 1, the result has basis index 0
    and advances one cell along the second lattice vector.

Raises:
    IndexError: If the resulting unit cell exceeds the signed 32-bit range.)doc")
        .def(nb::self - nb::self, R"doc(Subtract the column and row coordinates of two sites.

Args:
    arg: Site to subtract.

Returns:
    A new site. Subtracting basis index 1 from 0 gives index 1 in the
    previous cell along the second lattice vector.

Raises:
    IndexError: If the resulting unit cell exceeds the signed 32-bit range.)doc")
        // NOLINTEND(misc-redundant-expression)
        .def(
            "__hash__",
            [](const fiction::sidb::lattice_site& s) { return std::hash<fiction::sidb::lattice_site>{}(s); },
            R"doc(Return a hash of the current coordinates.)doc")
        .def("__repr__", &fiction::sidb::lattice_site::str, R"doc(Return the site as ``(x,y,z)``.)doc")

        ;

    m.def("row_of", &fiction::sidb::row_of, nb::arg("site"),
          R"doc(Return the single-SiDB row used by gate libraries.

Args:
    site: Site on the two-site lattice.

Returns:
    The signed row number ``2 * site.y + site.z``.)doc");
    m.def("site_at_row", &fiction::sidb::site_at_row, nb::arg("x"), nb::arg("row"),
          R"doc(Convert a column and raster row to a lattice site.

Args:
    x: Column along the first lattice vector.
    row: Signed row number, including the basis offset.

Returns:
    The site at ``(x, row // 2, row % 2)``. For example, row -1 selects
    the site ``(x, -1, 1)``.

Raises:
    IndexError: If ``row // 2`` is outside the signed 32-bit range.)doc");
    m.def("sites_in_area", &fiction::sidb::sites_in_area, nb::call_guard<nb::gil_scoped_release>(),
          nb::arg("first_corner"), nb::arg("second_corner"), R"doc(List all lattice sites in an inclusive rectangle.

Args:
    first_corner: One corner of the rectangle.
    second_corner: Diagonally opposite corner, in either direction.

Returns:
    A list of sites ordered by raster row and then column.

Raises:
    ValueError: If the rectangle contains too many sites to represent.
    MemoryError: If there is insufficient memory to store the sites.)doc");

    nb::class_<fiction::sidb::lattice>(m, "lattice", R"doc(Geometry of a silicon surface with two sites per unit cell.

The position of site ``(x, y, z)`` in angstroms is the vector sum
``x * a1 + y * a2 + basis[z]``. Both ``nm_position`` and ``nm_distance``
return values in nanometers. Use ``si_100_2x1()`` or ``si_111_1x1()`` for
SiQAD's predefined surfaces, or supply your own vectors and basis.)doc")
        .def(nb::init<>(), R"doc(Create an unnamed lattice with all vectors and offsets set to zero.)doc")
        .def(nb::init<const std::string&, const fiction::sidb::lattice::vector&, const fiction::sidb::lattice::vector&,
                      const std::array<fiction::sidb::lattice::vector, 2>&>(),
             nb::arg("name"), nb::arg("a1"), nb::arg("a2"), nb::arg("basis"),
             R"doc(Define a custom two-site surface lattice.

Supply the vectors and offsets in angstroms. Position and distance
queries return nanometers.

Args:
    name: Reconstruction name as used in SQD files.
    a1: First lattice vector as an ``(x, y)`` pair in angstroms.
    a2: Second lattice vector as an ``(x, y)`` pair in angstroms.
    basis: Two ``(x, y)`` offsets from the cell origin in angstroms.)doc")
        .def_static("si_100_2x1", &fiction::sidb::lattice::si_100_2x1,
                    R"doc(Return the H-Si(100)-2x1 lattice.

Dimer rows are 7.68 angstroms apart. The atoms are spaced 3.84 angstroms
apart along each row and 2.25 angstroms apart within a dimer.)doc")
        .def_static("si_111_1x1", &fiction::sidb::lattice::si_111_1x1,
                    R"doc(Return the hexagonal H-Si(111)-1x1 lattice.

Neighboring sites are about 3.84 angstroms apart. The rectangular unit
cell measures 6.65 by 3.84 angstroms, with a second site near its center.)doc")
        .def_rw("name", &fiction::sidb::lattice::name,
                R"doc(Reconstruction name in SQD files, such as ``"Si(100) 2x1"``. Empty by default.)doc")
        .def_rw("a1", &fiction::sidb::lattice::a1, R"doc(First lattice vector as an ``(x, y)`` pair in angstroms.)doc")
        .def_rw("a2", &fiction::sidb::lattice::a2, R"doc(Second lattice vector as an ``(x, y)`` pair in angstroms.)doc")
        .def_rw("basis", &fiction::sidb::lattice::basis,
                R"doc(Offsets of the two basis sites from the cell origin in angstroms.)doc")
        .def("nm_position", &fiction::sidb::lattice::nm_position, nb::arg("site"),
             R"doc(Convert lattice coordinates to a physical position.

Args:
    site: Lattice site to locate.

Returns:
    An ``(x, y)`` pair in nanometers.

Raises:
    IndexError: If the site has an invalid basis index.)doc")
        .def("nm_distance", &fiction::sidb::lattice::nm_distance, nb::arg("source"), nb::arg("target"),
             R"doc(Measure the straight-line distance between two sites.

Args:
    source: First site on this lattice.
    target: Second site on this lattice.

Returns:
    The distance in nanometers.

Raises:
    IndexError: If either site has an invalid basis index.)doc")
        // NOLINTBEGIN(misc-redundant-expression): nanobind operator bindings intentionally compare placeholder objects.
        .def(nb::self == nb::self, R"doc(Compare two named surface lattices.

Args:
    arg: Lattice to compare.

Returns:
    True if their names, lattice vectors, and basis offsets match.)doc")
        .def(nb::self != nb::self, R"doc(Check for differences between two named surface lattices.

Args:
    arg: Lattice to compare.

Returns:
    True if their names, lattice vectors, or basis offsets differ.)doc")
        // NOLINTEND(misc-redundant-expression)
        .def(
            "__repr__", [](const fiction::sidb::lattice& lat) { return lat.name; },
            R"doc(Return the name of the surface reconstruction.)doc")
        // Mutable lattices compare by value, so they must not be hashable.
        .attr("__hash__") = nb::none();
}

}  // namespace pyfiction
