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
 * @brief Python bindings for `fiction/technology/sidb/simulation/logic/detect_bdl_pairs.hpp`.
 * @author Marcel Walter (marcelwa)
 * @author Jan Drewniok (Drewniok)
 */

#include "pyfiction/bdl_parameters.hpp"

#include <fiction/technology/sidb/lattice.hpp>
#include <fiction/technology/sidb/layout.hpp>
#include <fiction/technology/sidb/simulation/logic/detect_bdl_pairs.hpp>

#include <functional>
#include <optional>

#include <nanobind/nanobind.h>
#include <nanobind/stl/optional.h>       // NOLINT(misc-include-cleaner)
#include <nanobind/stl/pair.h>           // NOLINT(misc-include-cleaner)
#include <nanobind/stl/set.h>            // NOLINT(misc-include-cleaner)
#include <nanobind/stl/string.h>         // NOLINT(misc-include-cleaner)
#include <nanobind/stl/tuple.h>          // NOLINT(misc-include-cleaner)
#include <nanobind/stl/unordered_map.h>  // NOLINT(misc-include-cleaner)
#include <nanobind/stl/unordered_set.h>  // NOLINT(misc-include-cleaner)
#include <nanobind/stl/vector.h>         // NOLINT(misc-include-cleaner)

/**
 * @brief Namespace alias for nanobind.
 */
namespace nb = nanobind;

namespace pyfiction
{

/** @brief Native options constructed for each Python call. */
using detect_bdl_pairs_options = fiction::sidb::simulation::logic::detect_bdl_pairs_params;

/**
 * @brief Binds detect bdl pairs helpers.
 * @param m Python module.
 */
void register_detect_bdl_pairs(nb::module_& m)
{
    // Keep the GIL for BDL pair properties and comparisons; native pair detection releases it.
    using fiction::sidb::lattice_site;
    using fiction::sidb::layout;
    using bdl_pair_t = fiction::sidb::simulation::logic::bdl_pair;

    nb::class_<bdl_pair_t>(m, "bdl_pair",
                           R"doc(Two SiDBs with the same tag that can share a charge in binary-dot logic (BDL).)doc")
        .def(nb::init<>(), R"doc(Create a pair with default sites and tag.)doc")
        .def(nb::init<fiction::sidb::dot_tag, lattice_site, lattice_site>(), nb::arg("t"), nb::arg("u"), nb::arg("l"),
             R"doc(Group two SiDB sites into a BDL pair.

Args:
    t: Tag shared by the two SiDBs.
    u: Upper lattice site.
    l: Lower lattice site.)doc")
        .def_ro("type", &bdl_pair_t::type, R"doc(Tag shared by the two SiDBs.)doc")
        .def_ro("upper", &bdl_pair_t::upper, R"doc(Upper site of the pair in lattice order.)doc")
        .def_ro("lower", &bdl_pair_t::lower, R"doc(Lower site of the pair in lattice order.)doc")
        .def(
            "__eq__", [](const bdl_pair_t& lhs, const bdl_pair_t& rhs) { return lhs == rhs; }, nb::is_operator(),
            R"doc(Compare a pair for equality.

Args:
    arg: Object to compare with this pair.

Returns:
    True if the tag and both sites match.)doc")
        .def(
            "__ne__", [](const bdl_pair_t& lhs, const bdl_pair_t& rhs) { return lhs != rhs; }, nb::is_operator(),
            R"doc(Compare a pair for inequality.

Args:
    arg: Object to compare with this pair.

Returns:
    True if the tag or either site differs.)doc")
        .def(
            "__lt__", [](const bdl_pair_t& lhs, const bdl_pair_t& rhs) { return lhs < rhs; },
            R"doc(Compare pairs by upper site and then by lower site.

Args:
    arg: Another BDL pair.

Returns:
    True if this pair precedes arg in lattice order, ignoring the tags.)doc")
        .def(
            "__hash__", [](const bdl_pair_t& p)
            { return std::hash<lattice_site>{}(p.upper) ^ (std::hash<lattice_site>{}(p.lower) << 1U); },
            R"doc(Return a hash based on the upper and lower lattice sites.)doc")
        .def(
            "__repr__", [](const bdl_pair_t& p) { return "bdl_pair(" + p.upper.str() + ", " + p.lower.str() + ")"; },
            R"doc(Return a string showing the two sites of this pair.)doc");

    m.def(
        "detect_bdl_pairs",
        [](const layout& lyt, const std::optional<fiction::sidb::dot_tag>& type,
           const decltype(detect_bdl_pairs_options{}.minimum_distance) minimum_distance,
           const decltype(detect_bdl_pairs_options{}.maximum_distance) maximum_distance)
        {
            validate_bdl_pair_distances(minimum_distance, maximum_distance);
            const detect_bdl_pairs_options params{.minimum_distance = minimum_distance,
                                                  .maximum_distance = maximum_distance};
            const nb::gil_scoped_release   release{};
            return fiction::sidb::simulation::logic::detect_bdl_pairs(lyt, type, params);
        },
        nb::arg("lyt"), nb::arg("type") = std::nullopt, nb::kw_only(),
        nb::arg("minimum_distance") = detect_bdl_pairs_options{}.minimum_distance,
        nb::arg("maximum_distance") = detect_bdl_pairs_options{}.maximum_distance,
        R"doc(Find disjoint BDL pairs by considering the shortest eligible distances first.

Distances follow the layout's lattice. The lower bound excludes closely
spaced dots such as those in atomic wires.

Args:
    lyt: SiDB layout to inspect.
    type: Dot tag to match, or None to search input, output, and normal SiDBs separately.
    minimum_distance: Lower bound in nm on the SiDB separation within a BDL pair.
    maximum_distance: Upper bound in nm on the SiDB separation within a BDL pair.

Returns:
    Pairs within the inclusive distance bounds, sorted in lattice order
    within each tag. With type=None, input pairs come first, followed by
    output pairs and then normal pairs.

Raises:
    ValueError: If either distance bound is NaN or minimum_distance exceeds maximum_distance.
    IndexError: If a site has an invalid lattice basis index.)doc");
}

}  // namespace pyfiction
