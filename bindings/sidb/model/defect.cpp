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
 * @brief Python bindings for `fiction/technology/sidb/model/defect.hpp`.
 * @author Marcel Walter (marcelwa)
 * @author Jan Drewniok (Drewniok)
 */

#include <fiction/technology/sidb/model/defect.hpp>

#include <cstdint>
#include <functional>
#include <memory>

#include <nanobind/nanobind.h>
#include <nanobind/operators.h>
#include <nanobind/stl/optional.h>  // NOLINT(misc-include-cleaner)
#include <nanobind/stl/pair.h>      // NOLINT(misc-include-cleaner)

/**
 * @brief Namespace alias for nanobind.
 */
namespace nb = nanobind;

namespace pyfiction
{

/**
 * @brief Binds defect helpers.
 * @param m Python module.
 */
void register_defect(nb::module_& m)
{
    // Keep the GIL for defect properties and scalar predicates; these calls do no substantial native work.
    nb::enum_<fiction::sidb::model::defect_type>(
        m, "sidb_defect_type", R"doc(Defect types on H-Si(100)-2x1 as classified by Croshaw et al. (2020).)doc")
        .value("NONE", fiction::sidb::model::defect_type::NONE, R"doc(A defect-free site.)doc")
        .value("DB", fiction::sidb::model::defect_type::DB, R"doc(A stray dangling bond.)doc")
        .value("SI_VACANCY", fiction::sidb::model::defect_type::SI_VACANCY, R"doc(A missing silicon atom.)doc")
        .value("SINGLE_DIHYDRIDE", fiction::sidb::model::defect_type::SINGLE_DIHYDRIDE,
               R"doc(A silicon atom passivated by two hydrogen atoms.)doc")
        .value("DIHYDRIDE_PAIR", fiction::sidb::model::defect_type::DIHYDRIDE_PAIR,
               R"doc(Two dihydrides at a missing bond.)doc")
        .value("ONE_BY_ONE", fiction::sidb::model::defect_type::ONE_BY_ONE,
               R"doc(A group of dihydride pairs in a 1x1 reconstruction.)doc")
        .value("THREE_BY_ONE", fiction::sidb::model::defect_type::THREE_BY_ONE,
               R"doc(A group of 1x1 regions in a 3x1 reconstruction.)doc")
        .value("SILOXANE", fiction::sidb::model::defect_type::SILOXANE, R"doc(An oxidized silicon dimer.)doc")
        .value("RAISED_SI", fiction::sidb::model::defect_type::RAISED_SI,
               R"doc(A silicon dimer raised above the surface.)doc")
        .value("MISSING_DIMER", fiction::sidb::model::defect_type::MISSING_DIMER, R"doc(A missing silicon dimer.)doc")
        .value("ETCH_PIT", fiction::sidb::model::defect_type::ETCH_PIT, R"doc(A cluster of missing dimers.)doc")
        .value("STEP_EDGE", fiction::sidb::model::defect_type::STEP_EDGE,
               R"doc(A step interrupting the surface reconstruction.)doc")
        .value("GUNK", fiction::sidb::model::defect_type::GUNK, R"doc(Residual material on the surface.)doc")
        .value("UNKNOWN", fiction::sidb::model::defect_type::UNKNOWN, R"doc(A defect of unknown type.)doc")

        ;

    nb::class_<fiction::sidb::model::defect>(
        m, "sidb_defect", R"doc(A defect on H-Si(100)-2x1 with a fixed type, charge, and screening parameters.

The charge, relative permittivity, and screening length follow the
SiQAD model described by Ng et al. in IEEE Transactions on Nanotechnology.)doc")
        .def(
            "__init__",
            [](nb::pointer_and_handle<fiction::sidb::model::defect> self,
               const fiction::sidb::model::defect_type defect_type, const int64_t electric_charge,
               const double relative_permittivity, const double screening_distance)
            {
                if (!(relative_permittivity >= 0.0))
                {
                    throw nb::value_error("relative_permittivity must be nonnegative");
                }
                if (!(screening_distance >= 0.0))
                {
                    throw nb::value_error("screening_distance must be nonnegative");
                }
                std::construct_at(self.p, defect_type, electric_charge, relative_permittivity, screening_distance);
            },
            nb::arg("defect_type") = fiction::sidb::model::defect_type::UNKNOWN, nb::arg("electric_charge") = 0,
            nb::arg("relative_permittivity") = 0.0, nb::arg("screening_distance") = 0.0,
            R"doc(Describe a defect independently of its location on the surface.

Args:
    defect_type: Kind of defect, defaulting to ``sidb_defect_type.UNKNOWN``.
    electric_charge: Signed number of elementary charges. Defaults to zero.
    relative_permittivity: Nonnegative relative permittivity (dimensionless).
        Defaults to zero.
    screening_distance: Nonnegative Thomas-Fermi screening length in nm.
        Defaults to zero.

Raises:
    ValueError: The relative permittivity or screening distance is negative or NaN.)doc")

        .def_ro("type", &fiction::sidb::model::defect::type, R"doc(Kind of surface defect.)doc")
        .def_ro("charge", &fiction::sidb::model::defect::charge,
                R"doc(Signed charge in units of the elementary charge.)doc")
        .def_ro("epsilon_r", &fiction::sidb::model::defect::epsilon_r,
                R"doc(Relative permittivity of the defect (dimensionless).)doc")
        .def_ro("lambda_tf", &fiction::sidb::model::defect::lambda_tf,
                R"doc(Thomas-Fermi screening distance in nm.)doc")

        // NOLINTNEXTLINE(misc-redundant-expression)
        .def(nb::self == nb::self, nb::arg("rhs"), R"doc(Compare the properties of two defects.

Args:
    rhs: Defect to compare.

Returns:
    True if the type, charge, permittivity, and screening distance match.)doc")
        // NOLINTNEXTLINE(misc-redundant-expression)
        .def(nb::self != nb::self, nb::arg("rhs"),
             R"doc(Check whether two defects differ.

Args:
    rhs: Defect to compare.

Returns:
    True if the type, charge, permittivity, or screening distance differs.)doc")
        // Defects are immutable in Python, so equal defects can share a value hash.
        .def(
            "__hash__",
            [](const fiction::sidb::model::defect& d) { return std::hash<fiction::sidb::model::defect>{}(d); },
            R"doc(Return a hash of the defect properties.)doc")

        ;

    m.def("is_charged_defect_type", &fiction::sidb::model::is_charged_defect_type, nb::arg("defect"),
          R"doc(Check whether a defect requires the spacing for charged defects.

Args:
    defect: Surface defect to classify.

Returns:
    True for any nonzero charge. Among the Python defect types, ``DB``
    and ``SI_VACANCY`` also count at zero charge.)doc");
    m.def("is_neutral_defect_type", &fiction::sidb::model::is_neutral_defect_type, nb::arg("defect"),
          R"doc(Check whether a defect uses the spacing for neutral defects.

Args:
    defect: Surface defect to classify.

Returns:
    True if the defect is present and ``is_charged_defect_type`` is False.)doc");

    m.def("is_positively_charged_defect", &fiction::sidb::model::is_positively_charged_defect, nb::arg("defect"),
          R"doc(Check the charge independently of the defect type.

Args:
    defect: Surface defect to inspect.

Returns:
    True if ``defect.charge`` is positive.)doc");
    m.def("is_negatively_charged_defect", &fiction::sidb::model::is_negatively_charged_defect, nb::arg("defect"),
          R"doc(Check the charge independently of the defect type.

Args:
    defect: Surface defect to inspect.

Returns:
    True if ``defect.charge`` is negative.)doc");
    m.def("is_neutrally_charged_defect", &fiction::sidb::model::is_neutrally_charged_defect, nb::arg("defect"),
          R"doc(Check the charge independently of the defect type.

Args:
    defect: Surface defect to inspect.

Returns:
    True if ``defect.charge`` is zero, even for a charged defect type.)doc");

    m.def("defect_extent", &fiction::sidb::model::defect_extent, nb::arg("defect"),
          nb::arg("charged_defect_spacing_overwrite"), nb::arg("neutral_defect_spacing_overwrite"),
          R"doc(Determine how far a defect affects neighboring lattice sites.

The extents count unit cells in both directions along each lattice
vector, keeping the basis index fixed. Each extent must be an integer
from 0 to 65535. Pass None for each override you want to leave at its default.

Args:
    defect: Surface defect to classify.
    charged_defect_spacing_overwrite: Pair of extents for charged defects,
        or None to use ``(26, 13)``.
    neutral_defect_spacing_overwrite: Pair of extents for neutral defects,
        or None to use ``(1, 0)``.

Returns:
    The horizontal and vertical extents in unit cells as a tuple.
    A defect-free site with zero charge gives ``(0, 0)``.

Raises:
    TypeError: If an extent is outside the allowed range.)doc");
}

}  // namespace pyfiction
