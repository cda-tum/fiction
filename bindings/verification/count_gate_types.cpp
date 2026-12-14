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
 * @brief Python bindings for counting the gate types of logic networks and gate-level layouts.
 * @author Marcel Walter (marcelwa)
 */

#include <fiction/layouts/gate_layout.hpp>
#include <fiction/types.hpp>
#include <fiction/verification/count_gate_types.hpp>

#include <sstream>

#include <nanobind/nanobind.h>
#include <nanobind/stl/string.h>  // NOLINT(misc-include-cleaner): enables return-value conversion

/**
 * @brief Namespace alias for nanobind.
 */
namespace nb = nanobind;

namespace pyfiction
{

namespace detail
{

/** @brief Binds gate classification for an operand. @tparam NtkOrLyt Network or layout type. @param m Python module.
 */
template <typename NtkOrLyt>
void register_count_gate_types(nb::module_& m)
{
    m.def(
        "count_gate_types",
        [](const NtkOrLyt& ntk_or_lyt)
        {
            fiction::verification::count_gate_types_stats stats{};
            fiction::verification::count_gate_types(ntk_or_lyt, &stats);
            return stats;
        },
        nb::arg("ntk_or_lyt"), nb::call_guard<nb::gil_scoped_release>(),
        R"doc(Count gates and wires by type.

Primary terminals and network constants are excluded. A placed wire
driving multiple inputs counts as a fanout. Other wires count as buffers.

Args:
    ntk_or_lyt: Logic network or gate-level layout to inspect.

Returns:
    A count_gate_types_stats object with a separate count for each gate type.)doc");
}

}  // namespace detail

/** @brief Registers gate type counts and reports. @param m Python module. */
void register_count_gate_types(nb::module_& m)
{
    /** @brief Bound gate type statistics. */
    using stats = fiction::verification::count_gate_types_stats;

    // Keep the GIL for statistics construction, field access, and bounded report formatting.
    nb::class_<stats>(m, "count_gate_types_stats",
                      R"doc(Gate and wire counts for a logic network or gate-level layout.)doc")
        .def(nb::init<>(), R"doc(Initialize all gate and wire counts to zero.)doc")
        .def(
            "report",
            [](const stats& st, const bool detailed)
            {
                std::ostringstream os{};
                st.report(os, detailed);
                return os.str();
            },
            nb::arg("detailed") = false, R"doc(Return the gate-count report as a string.

Args:
    detailed: Set to True to list every gate type separately. By default,
        the report groups less common types under "other".

Returns:
    The formatted counts and their total.)doc")
        .def_ro("num_fanout", &stats::num_fanout,
                R"doc(Number of fanouts, including wires that drive multiple inputs.)doc")
        .def_ro("num_buf", &stats::num_buf, R"doc(Number of buffers, including wires that drive at most one input.)doc")
        .def_ro("num_inv", &stats::num_inv, R"doc(Number of inverters.)doc")
        .def_ro("num_and2", &stats::num_and2, R"doc(Number of two-input AND gates.)doc")
        .def_ro("num_or2", &stats::num_or2, R"doc(Number of two-input OR gates.)doc")
        .def_ro("num_nand2", &stats::num_nand2, R"doc(Number of two-input NAND gates.)doc")
        .def_ro("num_nor2", &stats::num_nor2, R"doc(Number of two-input NOR gates.)doc")
        .def_ro("num_xor2", &stats::num_xor2, R"doc(Number of two-input XOR gates.)doc")
        .def_ro("num_xnor2", &stats::num_xnor2, R"doc(Number of two-input XNOR gates.)doc")
        .def_ro("num_lt2", &stats::num_lt2, R"doc(Number of less-than comparators.)doc")
        .def_ro("num_gt2", &stats::num_gt2, R"doc(Number of greater-than comparators.)doc")
        .def_ro("num_le2", &stats::num_le2, R"doc(Number of less-than-or-equal comparators.)doc")
        .def_ro("num_ge2", &stats::num_ge2, R"doc(Number of greater-than-or-equal comparators.)doc")
        .def_ro("num_and3", &stats::num_and3, R"doc(Number of three-input AND gates.)doc")
        .def_ro("num_xor_and", &stats::num_xor_and, R"doc(Number of XOR-AND gates.)doc")
        .def_ro("num_or_and", &stats::num_or_and, R"doc(Number of OR-AND gates.)doc")
        .def_ro("num_onehot", &stats::num_onehot, R"doc(Number of one-hot gates.)doc")
        .def_ro("num_maj3", &stats::num_maj3, R"doc(Number of three-input majority gates.)doc")
        .def_ro("num_gamble", &stats::num_gamble, R"doc(Number of Gamble gates.)doc")
        .def_ro("num_dot", &stats::num_dot, R"doc(Number of Dot gates.)doc")
        .def_ro("num_mux", &stats::num_mux, R"doc(Number of multiplexers.)doc")
        .def_ro("num_and_xor", &stats::num_and_xor, R"doc(Number of AND-XOR gates.)doc")
        .def_ro("num_other", &stats::num_other, R"doc(Number of gates outside the recognized categories.)doc");

    detail::register_count_gate_types<fiction::networks::named_technology_network>(m);
    detail::register_count_gate_types<fiction::networks::named_aig_network>(m);
    detail::register_count_gate_types<fiction::networks::named_xag_network>(m);
    detail::register_count_gate_types<fiction::networks::named_mig_network>(m);
    detail::register_count_gate_types<fiction::layouts::cartesian_gate_layout>(m);
    detail::register_count_gate_types<fiction::layouts::shifted_cartesian_gate_layout>(m);
    detail::register_count_gate_types<fiction::layouts::hexagonal_gate_layout>(m);
}

}  // namespace pyfiction
