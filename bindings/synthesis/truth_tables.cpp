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
 * @brief Python bindings for `fiction/synthesis/truth_tables.hpp`.
 * @author Marcel Walter (marcelwa)
 */

#include <fiction/synthesis/truth_tables.hpp>

#include <nanobind/nanobind.h>
#include <nanobind/stl/vector.h>  // NOLINT(misc-include-cleaner)

/**
 * @brief Namespace alias for nanobind.
 */
namespace nb = nanobind;

namespace pyfiction
{

/**
 * @brief Binds truth tables helpers.
 * @param m Python module.
 */
void register_truth_tables(nb::module_& m)
{
    // Keep the GIL: these fixed-size gate truth tables require only bounded native work.
    m.def("create_id_tt", &fiction::synthesis::create_id_tt, R"doc(Return the one-input identity truth table.

Raises:
    MemoryError: The truth table data could not be allocated.)doc");
    m.def("create_not_tt", &fiction::synthesis::create_not_tt, R"doc(Return the one-input inverter truth table.

Raises:
    MemoryError: The truth table data could not be allocated.)doc");
    m.def("create_and_tt", &fiction::synthesis::create_and_tt, R"doc(Return the two-input AND truth table.

Raises:
    MemoryError: The truth table data could not be allocated.)doc");
    m.def("create_or_tt", &fiction::synthesis::create_or_tt, R"doc(Return the two-input OR truth table.

Raises:
    MemoryError: The truth table data could not be allocated.)doc");
    m.def("create_nand_tt", &fiction::synthesis::create_nand_tt, R"doc(Return the two-input NAND truth table.

Raises:
    MemoryError: The truth table data could not be allocated.)doc");
    m.def("create_nor_tt", &fiction::synthesis::create_nor_tt, R"doc(Return the two-input NOR truth table.

Raises:
    MemoryError: The truth table data could not be allocated.)doc");
    m.def("create_xor_tt", &fiction::synthesis::create_xor_tt, R"doc(Return the two-input XOR truth table.

Raises:
    MemoryError: The truth table data could not be allocated.)doc");
    m.def("create_xnor_tt", &fiction::synthesis::create_xnor_tt,
          R"doc(Return the two-input equality (XNOR) truth table.

Raises:
    MemoryError: The truth table data could not be allocated.)doc");
    m.def("create_lt_tt", &fiction::synthesis::create_lt_tt,
          R"doc(Return the less-than table ``b < a`` (0010) for variables 0 (``a``) and 1 (``b``).

Raises:
    MemoryError: The truth table data could not be allocated.)doc");
    m.def("create_gt_tt", &fiction::synthesis::create_gt_tt,
          R"doc(Return the greater-than table ``b > a`` (0100) for variables 0 (``a``) and 1 (``b``).

Raises:
    MemoryError: The truth table data could not be allocated.)doc");
    m.def("create_le_tt", &fiction::synthesis::create_le_tt,
          R"doc(Return the less-than-or-equal table ``b <= a`` (1011) for variables 0 (``a``) and 1 (``b``).

Raises:
    MemoryError: The truth table data could not be allocated.)doc");
    m.def("create_ge_tt", &fiction::synthesis::create_ge_tt,
          R"doc(Return the greater-than-or-equal table ``b >= a`` (1101) for variables 0 (``a``) and 1 (``b``).

Raises:
    MemoryError: The truth table data could not be allocated.)doc");
    m.def("create_and3_tt", &fiction::synthesis::create_and3_tt, R"doc(Return the three-input AND truth table.

Raises:
    MemoryError: The truth table data could not be allocated.)doc");
    m.def("create_xor_and_tt", &fiction::synthesis::create_xor_and_tt,
          R"doc(Return the XOR-AND table ``a & (b ^ c)`` (00101000) for variables ``a``, ``b``, ``c`` in that order.

Raises:
    MemoryError: The truth table data could not be allocated.)doc");
    m.def("create_or_and_tt", &fiction::synthesis::create_or_and_tt,
          R"doc(Return the OR-AND table ``a & (b | c)`` (10101000) for variables ``a``, ``b``, ``c`` in that order.

Raises:
    MemoryError: The truth table data could not be allocated.)doc");
    m.def("create_onehot_tt", &fiction::synthesis::create_onehot_tt,
          R"doc(Return the truth table that accepts exactly one of three inputs being high.

Raises:
    MemoryError: The truth table data could not be allocated.)doc");
    m.def("create_maj_tt", &fiction::synthesis::create_maj_tt,
          R"doc(Return the truth table for a majority vote among three inputs.

Raises:
    MemoryError: The truth table data could not be allocated.)doc");
    m.def("create_gamble_tt", &fiction::synthesis::create_gamble_tt,
          R"doc(Return the GAMBLE truth table, true when all three inputs agree.

Raises:
    MemoryError: The truth table data could not be allocated.)doc");
    m.def("create_dot_tt", &fiction::synthesis::create_dot_tt,
          R"doc(Return the DOT table ``a ^ (c | (a & b))`` (01010010) for variables ``a``, ``b``, ``c`` in that order.

Raises:
    MemoryError: The truth table data could not be allocated.)doc");
    m.def("create_ite_tt", &fiction::synthesis::create_ite_tt,
          R"doc(Return the multiplexer table ``b if a else c`` for variables ``a``, ``b``, ``c`` in that order.

Raises:
    MemoryError: The truth table data could not be allocated.)doc");
    m.def("create_and_xor_tt", &fiction::synthesis::create_and_xor_tt,
          R"doc(Return the AND-XOR table ``a ^ (b & c)`` (01101010) for variables ``a``, ``b``, ``c`` in that order.

Raises:
    MemoryError: The truth table data could not be allocated.)doc");
    m.def("create_xor3_tt", &fiction::synthesis::create_xor3_tt,
          R"doc(Return the odd-parity truth table for three inputs.

Raises:
    MemoryError: The truth table data could not be allocated.)doc");
    m.def("create_double_wire_tt", &fiction::synthesis::create_double_wire_tt,
          R"doc(Return parallel wire tables for ports 0 and 1, passing input bits 1 (1100) and 0 (1010).

Raises:
    MemoryError: The truth table data could not be allocated.)doc");
    m.def("create_crossing_wire_tt", &fiction::synthesis::create_crossing_wire_tt,
          R"doc(Return crossing wire tables for ports 0 and 1, passing input bits 0 (1010) and 1 (1100).

Raises:
    MemoryError: The truth table data could not be allocated.)doc");
    m.def("create_fan_out_tt", &fiction::synthesis::create_fan_out_tt,
          R"doc(Return a list of two identical one-input truth tables for a fanout.

Raises:
    MemoryError: The truth table data could not be allocated.)doc");
    m.def("create_half_adder_tt", &fiction::synthesis::create_half_adder_tt,
          R"doc(Return a list containing the sum (XOR) and carry (AND) truth tables, in that order.

Raises:
    MemoryError: The truth table data could not be allocated.)doc");
}

}  // namespace pyfiction
