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
 * @brief Python bindings for `fiction/verification/equivalence_checking.hpp`.
 * @author Marcel Walter (marcelwa)
 * @author Simon Hofmann (simon1hofmann)
 */

#include <fiction/layouts/gate_layout.hpp>
#include <fiction/types.hpp>
#include <fiction/verification/equivalence_checking.hpp>

#include <cstdint>
#include <utility>
#include <vector>

#include <nanobind/nanobind.h>
#include <nanobind/stl/array.h>   // NOLINT(misc-include-cleaner)
#include <nanobind/stl/chrono.h>  // NOLINT(misc-include-cleaner)
#include <nanobind/stl/pair.h>    // NOLINT(misc-include-cleaner)
#include <nanobind/stl/vector.h>  // NOLINT(misc-include-cleaner)

/**
 * @brief Namespace alias for nanobind.
 */
namespace nb = nanobind;

namespace pyfiction
{

namespace detail
{

/**
 * @brief Bind equivalence checking for a pair of network or layout types.
 * @tparam Spec Specification type.
 * @tparam Impl Implementation type.
 * @param m Python module.
 */
template <typename Spec, typename Impl>
void register_equivalence_checking_impl(nb::module_& m)
{
    m.def(
        "equivalence_checking",
        [](const Spec& spec, const Impl& impl, fiction::verification::equivalence_checking_stats* pst,
           std::vector<uint32_t> input_mapping) -> fiction::verification::eq_type
        {
            const fiction::verification::equivalence_checking_params parameters{.input_mapping =
                                                                                    std::move(input_mapping)};
            fiction::verification::equivalence_checking_stats        stats{};
            {
                const nb::gil_scoped_release release{};
                fiction::verification::equivalence_checking(spec, impl, parameters, &stats);
            }

            if (pst != nullptr)
            {
                *pst = stats;
            }

            return stats.eq;
        },
        nb::arg("specification"), nb::arg("implementation"), nb::arg("statistics") = nullptr, nb::kw_only(),
        nb::arg("input_mapping") = std::vector<uint32_t>{},
        R"doc(Check logical equivalence with a SAT solver and compare throughput.

Inputs and outputs match first by names unique on both sides, then by
remaining declaration order. An explicit mapping overrides input matching
only. A technology network produces one result per clock cycle.

The check follows "Verification for Field-coupled Nanocomputing Circuits"
by Walter et al. (DAC 2020).

Args:
    specification: Reference technology network or gate-level layout.
    implementation: Technology network or gate-level layout to verify.
    statistics: An equivalence_checking_stats object to fill in place, or None.
    input_mapping: Sequence of zero-based specification input indices in
        implementation input order. Repeated indices allow duplicated inputs.
        The default empty sequence uses automatic matching and requires equal
        input counts.

Returns:
    eq_type.STRONG for matching functions and throughput, eq_type.WEAK for
    matching functions with different throughput, or eq_type.NO for a logic
    mismatch, incompatible interfaces, or a layout that fails verification.

Raises:
    ValueError: If a nonempty input_mapping has the wrong length or refers
        to a specification input that does not exist.)doc");
}

/**
 * @brief Bind one specification type against every supported implementation type.
 * @tparam Spec Specification network or layout type.
 * @param m Python module.
 */
template <typename Spec>
void register_equivalence_checking_for(nb::module_& m)
{
    register_equivalence_checking_impl<Spec, fiction::networks::named_technology_network>(m);
    register_equivalence_checking_impl<Spec, fiction::layouts::cartesian_gate_layout>(m);
    register_equivalence_checking_impl<Spec, fiction::layouts::shifted_cartesian_gate_layout>(m);
    register_equivalence_checking_impl<Spec, fiction::layouts::hexagonal_gate_layout>(m);
}

}  // namespace detail

/**
 * @brief Register equivalence checking, its result enum, and statistics.
 * @param m Python module.
 */
void register_equivalence_checking(nb::module_& m)
{
    /**
     * Result type for equivalence checking.
     */
    nb::enum_<fiction::verification::eq_type>(
        m, "eq_type", R"doc(Logical and timing relationship between the specification and implementation.)doc")
        .value("NO", fiction::verification::eq_type::NO, R"doc(Equivalence failed or could not be established.)doc")
        .value("WEAK", fiction::verification::eq_type::WEAK, R"doc(The functions match but throughputs differ.)doc")
        .value("STRONG", fiction::verification::eq_type::STRONG, R"doc(Both functions and throughputs match.)doc")

        ;

    // Keep the GIL for statistics construction and field access; conversions can create Python objects.
    nb::class_<fiction::verification::equivalence_checking_stats>(
        m, "equivalence_checking_stats",
        R"doc(Equivalence result, throughput measurements, and verification diagnostics.)doc")
        .def(nb::init<>(), R"doc(Initialize the result to eq_type.NO and both throughput denominators to one.)doc")
        .def_ro("eq", &fiction::verification::equivalence_checking_stats::eq,
                R"doc(Equivalence classification returned by the check.)doc")
        .def_ro("tp_spec", &fiction::verification::equivalence_checking_stats::tp_spec,
                R"doc(Specification clock cycles per result. Defaults to one.)doc")
        .def_ro("tp_impl", &fiction::verification::equivalence_checking_stats::tp_impl,
                R"doc(Implementation clock cycles per result. Defaults to one.)doc")
        .def_ro("tp_diff", &fiction::verification::equivalence_checking_stats::tp_diff,
                R"doc(Absolute difference in clock cycles per result. Defaults to zero.)doc")
        .def_ro("counter_example", &fiction::verification::equivalence_checking_stats::counter_example,
                R"doc(List of Boolean inputs exposing a mismatch, empty if no counterexample was recorded.)doc")
        .def_ro("runtime", &fiction::verification::equivalence_checking_stats::runtime,
                R"doc(Elapsed verification time as a datetime.timedelta.)doc")
        .def_ro("spec_drv_stats", &fiction::verification::equivalence_checking_stats::spec_drv_stats,
                R"doc(Design rule statistics for the specification layout.)doc")
        .def_ro("impl_drv_stats", &fiction::verification::equivalence_checking_stats::impl_drv_stats,
                R"doc(Design rule statistics for the implementation layout.)doc")

        ;

    detail::register_equivalence_checking_for<fiction::networks::named_technology_network>(m);
    detail::register_equivalence_checking_for<fiction::layouts::cartesian_gate_layout>(m);
    detail::register_equivalence_checking_for<fiction::layouts::shifted_cartesian_gate_layout>(m);
    detail::register_equivalence_checking_for<fiction::layouts::hexagonal_gate_layout>(m);
}

}  // namespace pyfiction
