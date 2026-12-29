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
 * @brief Python bindings for `fiction/physical_design/path_finding/distance.hpp`.
 * @author Marcel Walter (marcelwa)
 */

#include "pyfiction/types.hpp"  // NOLINT(misc-include-cleaner): defines the nanobind coordinate type casters

#include <fiction/physical_design/path_finding/distance.hpp>

#include <nanobind/nanobind.h>
#include <nanobind/stl/function.h>  // NOLINT(misc-include-cleaner)
#include <nanobind/stl/pair.h>      // NOLINT(misc-include-cleaner)

/**
 * @brief Namespace alias for nanobind.
 */
namespace nb = nanobind;

namespace pyfiction
{

/** @brief Binds distances between shared layout coordinates. @param m Physical-design module. */
void register_distance(nb::module_& m)
{
    // Keep the GIL: these coordinate distances do constant-time arithmetic.
    m.def("manhattan_distance", &fiction::physical_design::path_finding::manhattan_distance, nb::arg("source"),
          nb::arg("target"), R"doc(Measure the number of horizontal and vertical steps between two positions.

Args:
    source: Starting coordinate.
    target: Destination coordinate.

Returns:
    The sum of the absolute changes in x and y, ignoring the layer.)doc");
    m.def("euclidean_distance", &fiction::physical_design::path_finding::euclidean_distance, nb::arg("source"),
          nb::arg("target"), R"doc(Measure straight-line distance in the layout plane.

Args:
    source: Starting coordinate.
    target: Destination coordinate.

Returns:
    The distance as a float, ignoring the layer.)doc");
    m.def("squared_euclidean_distance", &fiction::physical_design::path_finding::squared_euclidean_distance,
          nb::arg("source"), nb::arg("target"), R"doc(Compute squared straight-line distance in the layout plane.

Args:
    source: Starting coordinate.
    target: Destination coordinate.

Returns:
    The sum of the squared x and y differences. The sum must fit in an
    unsigned 64-bit integer.)doc");
    m.def("twoddwave_distance", &fiction::physical_design::path_finding::twoddwave_distance, nb::arg("source"),
          nb::arg("target"), R"doc(Measure directed distance under 2DDWave clocking.

Args:
    source: Starting coordinate.
    target: Destination coordinate.

Returns:
    The Manhattan distance if neither x nor y decreases. Otherwise the
    result is ``2**32 - 1``, the marker for an unreachable target.)doc");
    m.def("chebyshev_distance", &fiction::physical_design::path_finding::chebyshev_distance, nb::arg("source"),
          nb::arg("target"), R"doc(Measure distance with equal costs for axial and diagonal moves.

Args:
    source: Starting coordinate.
    target: Destination coordinate.

Returns:
    The larger of the absolute x and y differences, ignoring the layer.)doc");
}

}  // namespace pyfiction
