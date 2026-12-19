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
 * @brief Python bindings for `fiction/technology/sidb/simulation/logic/bdl_input_iterator.hpp`.
 * @author Marcel Walter (marcelwa)
 * @author Jan Drewniok (Drewniok)
 */

#include "pyfiction/bdl_parameters.hpp"

#include <fiction/technology/sidb/layout.hpp>
#include <fiction/technology/sidb/simulation/logic/bdl_input_iterator.hpp>
#include <fiction/technology/sidb/simulation/logic/detect_bdl_wires.hpp>

#include <cstdint>
#include <memory>
#include <vector>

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
using bdl_input_iterator_options = fiction::sidb::simulation::logic::bdl_input_iterator_params;

/**
 * @brief Binds bdl input iterator helpers.
 * @param m Python module.
 */
void register_bdl_input_iterator(nb::module_& m)
{
    // Keep the GIL for cursor queries, mutations, and iterator references; cursor advances must remain atomic.
    using fiction::sidb::layout;
    using fiction::sidb::simulation::logic::bdl_input_iterator;

    using fiction::sidb::simulation::logic::bdl_wire;

    nb::enum_<bdl_input_iterator_options::input_bdl_configuration>(
        m, "input_bdl_configuration", R"doc(How perturbers represent input bits on BDL wires.)doc")
        .value("PERTURBER_ABSENCE_ENCODED",
               bdl_input_iterator_options::input_bdl_configuration::PERTURBER_ABSENCE_ENCODED,
               R"doc(Use a perturber for 1 and no perturber for 0.)doc")
        .value("PERTURBER_DISTANCE_ENCODED",
               bdl_input_iterator_options::input_bdl_configuration::PERTURBER_DISTANCE_ENCODED,
               R"doc(Use the nearer perturber for 1 and the farther one for 0.)doc");

    nb::class_<bdl_input_iterator>(m, "bdl_input_iterator",
                                   R"doc(Iterate over layouts with successive binary input patterns applied.

The first input pair in layout order encodes the most significant bit.
For a 1, keep the SiDB nearer the wire end. For a 0, keep the farther
one with distance encoding (the default) or neither with absence encoding.
Each call to next() returns a layout and advances the current pattern.)doc")
        .def(
            "__init__",
            [](bdl_input_iterator* self, const layout& lyt,
               const decltype(bdl_input_iterator_options{}
                                  .bdl_wire_params.threshold_bdl_interdistance)       threshold_bdl_interdistance,
               const decltype(bdl_input_iterator_options{}
                                  .bdl_wire_params.bdl_pairs_params.minimum_distance) minimum_distance,
               const decltype(bdl_input_iterator_options{}
                                  .bdl_wire_params.bdl_pairs_params.maximum_distance) maximum_distance,
               const decltype(bdl_input_iterator_options{}.input_bdl_config)          input_bdl_config)
            {
                validate_bdl_pair_distances(minimum_distance, maximum_distance);
                const bdl_input_iterator_options params{
                    .bdl_wire_params  = {.threshold_bdl_interdistance = threshold_bdl_interdistance,
                                         .bdl_pairs_params            = {.minimum_distance = minimum_distance,
                                                                         .maximum_distance = maximum_distance}},
                    .input_bdl_config = input_bdl_config};
                const nb::gil_scoped_release release{};
                std::construct_at(self, lyt, params);
            },
            nb::arg("lyt"), nb::kw_only(),
            nb::arg("threshold_bdl_interdistance") =
                bdl_input_iterator_options{}.bdl_wire_params.threshold_bdl_interdistance,
            nb::arg("minimum_distance") =
                bdl_input_iterator_options{}.bdl_wire_params.bdl_pairs_params.minimum_distance,
            nb::arg("maximum_distance") =
                bdl_input_iterator_options{}.bdl_wire_params.bdl_pairs_params.maximum_distance,
            nb::arg("input_bdl_config") = bdl_input_iterator_options{}.input_bdl_config,
            R"doc(Start at input pattern zero and detect wires from the layout.

Args:
    lyt: SiDB layout whose input pairs encode the bits.
    threshold_bdl_interdistance: Adjacent BDL pairs must be closer than this distance in nm.
    minimum_distance: Lower bound in nm on the SiDB separation within a BDL pair.
    maximum_distance: Upper bound in nm on the SiDB separation within a BDL pair.
    input_bdl_config: Encode input bits by perturber presence or distance.

Raises:
    ValueError: If the layout has more than 63 input pairs, a distance bound
        is NaN, or minimum_distance exceeds maximum_distance.
    IndexError: If a site has an invalid lattice basis index.)doc")
        .def(
            "__iter__", [](bdl_input_iterator& self) -> bdl_input_iterator& { return self; },
            nb::rv_policy::reference_internal, R"doc(Return this iterator at its current position.)doc")
        .def(
            "__init__",
            [](bdl_input_iterator* self, const layout& lyt, const std::vector<bdl_wire>& input_wires,
               const decltype(bdl_input_iterator_options{}
                                  .bdl_wire_params.bdl_pairs_params.minimum_distance) minimum_distance,
               const decltype(bdl_input_iterator_options{}
                                  .bdl_wire_params.bdl_pairs_params.maximum_distance) maximum_distance,
               const decltype(bdl_input_iterator_options{}.input_bdl_config)          input_bdl_config)
            {
                validate_bdl_pair_distances(minimum_distance, maximum_distance);
                const bdl_input_iterator_options params{
                    .bdl_wire_params  = {.bdl_pairs_params = {.minimum_distance = minimum_distance,
                                                              .maximum_distance = maximum_distance}},
                    .input_bdl_config = input_bdl_config};
                const nb::gil_scoped_release release{};
                std::construct_at(self, lyt, params, input_wires);
            },
            nb::arg("lyt"), nb::arg("input_wires"), nb::kw_only(),
            nb::arg("minimum_distance") =
                bdl_input_iterator_options{}.bdl_wire_params.bdl_pairs_params.minimum_distance,
            nb::arg("maximum_distance") =
                bdl_input_iterator_options{}.bdl_wire_params.bdl_pairs_params.maximum_distance,
            nb::arg("input_bdl_config") = bdl_input_iterator_options{}.input_bdl_config,
            R"doc(Start at input pattern zero using known input wires.

Args:
    lyt: SiDB layout whose input pairs encode the bits.
    input_wires: Precomputed wires corresponding to the input pairs.
    minimum_distance: Lower bound in nm on the SiDB separation within a BDL pair.
    maximum_distance: Upper bound in nm on the SiDB separation within a BDL pair.
    input_bdl_config: Encode input bits by perturber presence or distance.

Raises:
    ValueError: If the layout has more than 63 input pairs, a distance bound
        is NaN, or minimum_distance exceeds maximum_distance.
    IndexError: If a site has an invalid lattice basis index.)doc")
        .def(
            "__next__",
            [](bdl_input_iterator& self) -> layout
            {
                // Serialize the snapshot and cursor advance across concurrent next() calls.
                if (self >= (uint64_t{1} << self.num_input_pairs()))
                {
                    throw nb::stop_iteration();
                }

                auto result = *self;
                ++self;

                return result;
            },
            nb::lock_self(), R"doc(Advance by one input pattern.

Returns:
    The layout for the pattern before advancement.

Raises:
    StopIteration: If all input patterns have been visited.)doc")
        .def(
            "__eq__", [](const bdl_input_iterator& self, const uint64_t n) { return self == n; }, nb::is_operator(),
            nb::arg("m"), R"doc(Check whether the current pattern equals an index.

Args:
    m: Pattern index to compare.

Returns:
    True if the current index equals m.)doc")
        .def(
            "__ne__", [](const bdl_input_iterator& self, const uint64_t n) { return self != n; }, nb::is_operator(),
            nb::arg("m"), R"doc(Check whether the current pattern differs from an index.

Args:
    m: Pattern index to compare.

Returns:
    True if the current index differs from m.)doc")
        .def(
            "__lt__", [](const bdl_input_iterator& self, const uint64_t n) { return self < n; }, nb::arg("m"),
            R"doc(Check whether the current pattern precedes an index.

Args:
    m: Pattern index to compare.

Returns:
    True if the current index is less than m.)doc")
        .def(
            "__le__", [](const bdl_input_iterator& self, const uint64_t n) { return self <= n; }, nb::arg("m"),
            R"doc(Check whether the current pattern is at or before an index.

Args:
    m: Pattern index to compare.

Returns:
    True if the current index is at most m.)doc")
        .def(
            "__gt__", [](const bdl_input_iterator& self, const uint64_t n) { return self > n; }, nb::arg("m"),
            R"doc(Check whether the current pattern follows an index.

Args:
    m: Pattern index to compare.

Returns:
    True if the current index exceeds m.)doc")
        .def(
            "__ge__", [](const bdl_input_iterator& self, const uint64_t n) { return self >= n; }, nb::arg("m"),
            R"doc(Check whether the current pattern is at or after an index.

Args:
    m: Pattern index to compare.

Returns:
    True if the current index is at least m.)doc")
        .def(
            // Callers must synchronize these snapshots with cursor updates because they release the GIL.
            "__add__", [](const bdl_input_iterator& self, const int n) { return self + n; },
            nb::call_guard<nb::gil_scoped_release>(), nb::arg("m"),
            R"doc(Advance a copy of this iterator.

Args:
    m: Number of input patterns to advance.

Returns:
    A new iterator at the current index plus m.)doc")
        .def(
            "__iadd__",
            [](bdl_input_iterator& self, const int n) -> bdl_input_iterator&
            {
                self += n;
                return self;
            },
            nb::arg("m"), R"doc(Advance this iterator in place.

Args:
    m: Number of input patterns to advance.

Returns:
    This iterator after updating its index.)doc")
        .def(
            "__sub__", [](const bdl_input_iterator& self, const int n) { return self - n; },
            nb::call_guard<nb::gil_scoped_release>(), nb::arg("m"),
            R"doc(Move a copy of this iterator backward.

Args:
    m: Number of input patterns to move back.

Returns:
    A new iterator at the current index minus m.)doc")
        .def(
            "__isub__",
            [](bdl_input_iterator& self, const int n) -> bdl_input_iterator&
            {
                self -= n;
                return self;
            },
            nb::arg("m"), R"doc(Move this iterator backward in place.

Args:
    m: Number of input patterns to move back.

Returns:
    This iterator after updating its index.)doc")
        .def(
            "__getitem__", [](const bdl_input_iterator& self, const int n) { return self[n]; },
            nb::call_guard<nb::gil_scoped_release>(), nb::arg("m"),
            R"doc(Look up an iterator by relative offset.

Args:
    m: Offset from the current input pattern.

Returns:
    A new iterator at the current index plus m. Call get_layout() on it
    to retrieve the corresponding layout.)doc")
        .def("num_input_pairs", &bdl_input_iterator::num_input_pairs,
             R"doc(Return the number of input BDL pairs, one per input bit.)doc")
        .def("get_current_input_index", &bdl_input_iterator::get_current_input_index,
             R"doc(Return the zero-based index of the current input pattern.)doc")
        .def(
            "get_layout", [](const bdl_input_iterator& self) -> const layout& { return *self; },
            R"doc(Return the layout for the current pattern without advancing the iterator.)doc")
        // The iterator compares equal to its integer position, which changes as it advances, so it must not be
        // hashable.
        .attr("__hash__") = nb::none();

    m.def(
        "generate_bdl_input_pattern_layouts",
        [](const layout&                                                          lyt,
           const decltype(bdl_input_iterator_options{}
                              .bdl_wire_params.threshold_bdl_interdistance)       threshold_bdl_interdistance,
           const decltype(bdl_input_iterator_options{}
                              .bdl_wire_params.bdl_pairs_params.minimum_distance) minimum_distance,
           const decltype(bdl_input_iterator_options{}
                              .bdl_wire_params.bdl_pairs_params.maximum_distance) maximum_distance,
           const decltype(bdl_input_iterator_options{}.input_bdl_config)          input_bdl_config)
        {
            validate_bdl_pair_distances(minimum_distance, maximum_distance);
            const bdl_input_iterator_options params{
                .bdl_wire_params  = {.threshold_bdl_interdistance = threshold_bdl_interdistance,
                                     .bdl_pairs_params            = {.minimum_distance = minimum_distance,
                                                                     .maximum_distance = maximum_distance}},
                .input_bdl_config = input_bdl_config};
            const nb::gil_scoped_release release{};
            return fiction::sidb::simulation::logic::generate_bdl_input_pattern_layouts(lyt, params);
        },
        nb::arg("lyt"), nb::kw_only(),
        nb::arg("threshold_bdl_interdistance") =
            bdl_input_iterator_options{}.bdl_wire_params.threshold_bdl_interdistance,
        nb::arg("minimum_distance") = bdl_input_iterator_options{}.bdl_wire_params.bdl_pairs_params.minimum_distance,
        nb::arg("maximum_distance") = bdl_input_iterator_options{}.bdl_wire_params.bdl_pairs_params.maximum_distance,
        nb::arg("input_bdl_config") = bdl_input_iterator_options{}.input_bdl_config,
        R"doc(Generate a layout for every input pattern using automatically detected wires.

Args:
    lyt: SiDB layout whose input pairs encode the bits.
    threshold_bdl_interdistance: Adjacent BDL pairs must be closer than this distance in nm.
    minimum_distance: Lower bound in nm on the SiDB separation within a BDL pair.
    maximum_distance: Upper bound in nm on the SiDB separation within a BDL pair.
    input_bdl_config: Encode input bits by perturber presence or distance.

Returns:
    A list of layouts in increasing pattern order, starting at zero. The list
    is empty if the input pairs and wire endpoints cannot be matched.

Raises:
    ValueError: If the layout has more than 63 input pairs, a distance bound
        is NaN, or minimum_distance exceeds maximum_distance.
    IndexError: If a site has an invalid lattice basis index.)doc");
    m.def(
        "generate_bdl_input_pattern_layouts",
        [](const layout& lyt, const std::vector<bdl_wire>& input_wires,
           const decltype(bdl_input_iterator_options{}
                              .bdl_wire_params.bdl_pairs_params.minimum_distance) minimum_distance,
           const decltype(bdl_input_iterator_options{}
                              .bdl_wire_params.bdl_pairs_params.maximum_distance) maximum_distance,
           const decltype(bdl_input_iterator_options{}.input_bdl_config)          input_bdl_config)
        {
            validate_bdl_pair_distances(minimum_distance, maximum_distance);
            const bdl_input_iterator_options params{
                .bdl_wire_params  = {.bdl_pairs_params = {.minimum_distance = minimum_distance,
                                                          .maximum_distance = maximum_distance}},
                .input_bdl_config = input_bdl_config};
            const nb::gil_scoped_release release{};
            return fiction::sidb::simulation::logic::generate_bdl_input_pattern_layouts(lyt, params, input_wires);
        },
        nb::arg("lyt"), nb::arg("input_wires"), nb::kw_only(),
        nb::arg("minimum_distance") = bdl_input_iterator_options{}.bdl_wire_params.bdl_pairs_params.minimum_distance,
        nb::arg("maximum_distance") = bdl_input_iterator_options{}.bdl_wire_params.bdl_pairs_params.maximum_distance,
        nb::arg("input_bdl_config") = bdl_input_iterator_options{}.input_bdl_config,
        R"doc(Generate a layout for every input pattern using known input wires.

Args:
    lyt: SiDB layout whose input pairs encode the bits.
    input_wires: Precomputed wires corresponding to the input pairs.
    minimum_distance: Lower bound in nm on the SiDB separation within a BDL pair.
    maximum_distance: Upper bound in nm on the SiDB separation within a BDL pair.
    input_bdl_config: Encode input bits by perturber presence or distance.

Returns:
    A list of layouts in increasing pattern order, starting at zero. The list
    is empty if the input pairs and wire endpoints cannot be matched.

Raises:
    ValueError: If the layout has more than 63 input pairs, a distance bound
        is NaN, or minimum_distance exceeds maximum_distance.
    IndexError: If a site has an invalid lattice basis index.)doc");
}

}  // namespace pyfiction
