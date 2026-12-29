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
 * @brief Constructors for the truth tables of the Boolean functions the library uses.
 * @author Marcel Walter (marcelwa)
 * @author Jan Drewniok (Drewniok)
 */

#pragma once

#include <kitty/bit_operations.hpp>
#include <kitty/constructors.hpp>
#include <kitty/dynamic_truth_table.hpp>

#include <bitset>
#include <cassert>
#include <cstdint>
#include <vector>

namespace fiction::synthesis
{

// NOLINTBEGIN(*-pointer-arithmetic)

/**
 * Creates and returns a truth table that implements the identity function in one variable.
 *
 * @return Identity function in one variable.
 * @throws std::bad_alloc If the truth table data cannot be allocated.
 */
[[nodiscard]] inline kitty::dynamic_truth_table create_id_tt()
{
    constexpr const uint64_t lit = 0x2;

    kitty::dynamic_truth_table table{1};
    kitty::create_from_words(table, &lit, &lit + 1);

    return table;
}
/**
 * Creates and returns a truth table that implements the negation in one variable.
 *
 * @return Negation in one variable.
 * @throws std::bad_alloc If the truth table data cannot be allocated.
 */
[[nodiscard]] inline kitty::dynamic_truth_table create_not_tt()
{
    constexpr const uint64_t lit = 0x1;

    kitty::dynamic_truth_table table{1};
    kitty::create_from_words(table, &lit, &lit + 1);

    return table;
}
/**
 * Creates and returns a truth table that implements the conjunction in two variables.
 *
 * @return Conjunction in two variables.
 * @throws std::bad_alloc If the truth table data cannot be allocated.
 */
[[nodiscard]] inline kitty::dynamic_truth_table create_and_tt()
{
    constexpr const uint64_t lit = 0x8;

    kitty::dynamic_truth_table table{2};
    kitty::create_from_words(table, &lit, &lit + 1);

    return table;
}
/**
 * Creates and returns a truth table that implements the disjunction in two variables.
 *
 * @return Disjunction in two variables.
 * @throws std::bad_alloc If the truth table data cannot be allocated.
 */
[[nodiscard]] inline kitty::dynamic_truth_table create_or_tt()
{
    constexpr const uint64_t lit = 0xe;

    kitty::dynamic_truth_table table{2};
    kitty::create_from_words(table, &lit, &lit + 1);

    return table;
}
/**
 * Creates and returns a truth table that implements the negated conjunction in two variables.
 *
 * @return Negated conjunction in two variables.
 * @throws std::bad_alloc If the truth table data cannot be allocated.
 */
[[nodiscard]] inline kitty::dynamic_truth_table create_nand_tt()
{
    constexpr const uint64_t lit = 0x7;

    kitty::dynamic_truth_table table{2};
    kitty::create_from_words(table, &lit, &lit + 1);

    return table;
}
/**
 * Creates and returns a truth table that implements the negated disjunction in two variables.
 *
 * @return Negated disjunction in two variables.
 * @throws std::bad_alloc If the truth table data cannot be allocated.
 */
[[nodiscard]] inline kitty::dynamic_truth_table create_nor_tt()
{
    constexpr const uint64_t lit = 0x1;

    kitty::dynamic_truth_table table{2};
    kitty::create_from_words(table, &lit, &lit + 1);

    return table;
}
/**
 * Creates and returns a truth table that implements the exclusive disjunction in two variables.
 *
 * @return Exclusive disjunction in two variables.
 * @throws std::bad_alloc If the truth table data cannot be allocated.
 */
[[nodiscard]] inline kitty::dynamic_truth_table create_xor_tt()
{
    constexpr const uint64_t lit = 0x6;

    kitty::dynamic_truth_table table{2};
    kitty::create_from_words(table, &lit, &lit + 1);

    return table;
}
/**
 * Creates and returns a truth table that implements the negated exclusive disjunction in two variables.
 *
 * @return Negated exclusive disjunction in two variables.
 * @throws std::bad_alloc If the truth table data cannot be allocated.
 */
[[nodiscard]] inline kitty::dynamic_truth_table create_xnor_tt()
{
    constexpr const uint64_t lit = 0x9;

    kitty::dynamic_truth_table table{2};
    kitty::create_from_words(table, &lit, &lit + 1);

    return table;
}
/**
 * Creates and returns a truth table that implements the less-than function in two variables.
 * Variable 0 is a and variable 1 is b; the function is `a & !b`.
 *
 * @return Less-than function in two variables.
 * @throws std::bad_alloc If the truth table data cannot be allocated.
 */
[[nodiscard]] inline kitty::dynamic_truth_table create_lt_tt()
{
    constexpr const uint64_t lit = 0x2;

    kitty::dynamic_truth_table table{2};
    kitty::create_from_words(table, &lit, &lit + 1);

    return table;
}
/**
 * Creates and returns a truth table that implements the greater-than function in two variables.
 * Variable 0 is a and variable 1 is b; the function is `!a & b`.
 *
 * @return Greater-than function in two variables.
 * @throws std::bad_alloc If the truth table data cannot be allocated.
 */
[[nodiscard]] inline kitty::dynamic_truth_table create_gt_tt()
{
    constexpr const uint64_t lit = 0x4;

    kitty::dynamic_truth_table table{2};
    kitty::create_from_words(table, &lit, &lit + 1);

    return table;
}
/**
 * Creates and returns a truth table that implements the less-than-or-equal function in two variables.
 * Variable 0 is a and variable 1 is b; the function is `a | !b`.
 *
 * @return Less-than-or-equal function in two variables.
 * @throws std::bad_alloc If the truth table data cannot be allocated.
 */
[[nodiscard]] inline kitty::dynamic_truth_table create_le_tt()
{
    constexpr const uint64_t lit = 0xb;

    kitty::dynamic_truth_table table{2};
    kitty::create_from_words(table, &lit, &lit + 1);

    return table;
}
/**
 * Creates and returns a truth table that implements the greater-than-or-equal function in two variables.
 * Variable 0 is a and variable 1 is b; the function is `!a | b`.
 *
 * @return Greater-than-or-equal function in two variables.
 * @throws std::bad_alloc If the truth table data cannot be allocated.
 */
[[nodiscard]] inline kitty::dynamic_truth_table create_ge_tt()
{
    constexpr const uint64_t lit = 0xd;

    kitty::dynamic_truth_table table{2};
    kitty::create_from_words(table, &lit, &lit + 1);

    return table;
}
/**
 * Creates and returns a truth table that implements the conjunction in three variables.
 *
 * @return Conjunction in three variables.
 * @throws std::bad_alloc If the truth table data cannot be allocated.
 */
[[nodiscard]] inline kitty::dynamic_truth_table create_and3_tt()
{
    constexpr const uint64_t lit = 0x80;

    kitty::dynamic_truth_table table{3};
    kitty::create_from_words(table, &lit, &lit + 1);

    return table;
}
/**
 * Creates and returns a truth table that implements the XOR-AND function (a and (b xor c)) in three variables.
 *
 * @return XOR-AND in three variables.
 * @throws std::bad_alloc If the truth table data cannot be allocated.
 */
[[nodiscard]] inline kitty::dynamic_truth_table create_xor_and_tt()
{
    constexpr const uint64_t lit = 0x28;

    kitty::dynamic_truth_table table{3};
    kitty::create_from_words(table, &lit, &lit + 1);

    return table;
}
/**
 * Creates and returns a truth table that implements the OR-AND function (a and (b or c)) in three variables.
 *
 * @return OR-AND in three variables.
 * @throws std::bad_alloc If the truth table data cannot be allocated.
 */
[[nodiscard]] inline kitty::dynamic_truth_table create_or_and_tt()
{
    constexpr const uint64_t lit = 0xa8;

    kitty::dynamic_truth_table table{3};
    kitty::create_from_words(table, &lit, &lit + 1);

    return table;
}
/**
 * Creates and returns a truth table that implements the Onehot function (exactly one of a,b,c) in three variables.
 *
 * @return Onehot in three variables.
 * @throws std::bad_alloc If the truth table data cannot be allocated.
 */
[[nodiscard]] inline kitty::dynamic_truth_table create_onehot_tt()
{
    constexpr const uint64_t lit = 0x16;

    kitty::dynamic_truth_table table{3};
    kitty::create_from_words(table, &lit, &lit + 1);

    return table;
}
/**
 * Creates and returns a truth table that implements the majority function in three variables.
 *
 * @return Majority function in three variables.
 * @throws std::bad_alloc If the truth table data cannot be allocated.
 */
[[nodiscard]] inline kitty::dynamic_truth_table create_maj_tt()
{
    constexpr const uint64_t lit = 0xe8;

    kitty::dynamic_truth_table table{3};
    kitty::create_from_words(table, &lit, &lit + 1);

    return table;
}
/**
 * Creates and returns a truth table that implements the Gamble function (all or none of a,b,c) in three variables.
 *
 * @return Gamble in three variables.
 * @throws std::bad_alloc If the truth table data cannot be allocated.
 */
[[nodiscard]] inline kitty::dynamic_truth_table create_gamble_tt()
{
    constexpr const uint64_t lit = 0x81;

    kitty::dynamic_truth_table table{3};
    kitty::create_from_words(table, &lit, &lit + 1);

    return table;
}
/**
 * Creates and returns a truth table that implements the Dot function (a xor (c or a and b)) in three variables.
 *
 * @return Dot function in three variables.
 * @throws std::bad_alloc If the truth table data cannot be allocated.
 */
[[nodiscard]] inline kitty::dynamic_truth_table create_dot_tt()
{
    constexpr const uint64_t lit = 0x52;

    kitty::dynamic_truth_table table{3};
    kitty::create_from_words(table, &lit, &lit + 1);

    return table;
}
/**
 * Creates and returns a truth table that implements the ITE (MUX) function (if a then b else c) in three variables.
 *
 * @return ITE (MUX) in three variables.
 * @throws std::bad_alloc If the truth table data cannot be allocated.
 */
[[nodiscard]] inline kitty::dynamic_truth_table create_ite_tt()
{
    constexpr const uint64_t lit = 0xd8;

    kitty::dynamic_truth_table table{3};
    kitty::create_from_words(table, &lit, &lit + 1);

    return table;
}
/**
 * Creates and returns a truth table that implements the AND-XOR function (a xor b and c) in three variables.
 *
 * @return AND-XOR in three variables.
 * @throws std::bad_alloc If the truth table data cannot be allocated.
 */
[[nodiscard]] inline kitty::dynamic_truth_table create_and_xor_tt()
{
    constexpr const uint64_t lit = 0x6a;

    kitty::dynamic_truth_table table{3};
    kitty::create_from_words(table, &lit, &lit + 1);

    return table;
}
/**
 * Creates and returns a truth table that implements the exclusive disjunction in three variables.
 *
 * @return Exclusive disjunction in three variables.
 * @throws std::bad_alloc If the truth table data cannot be allocated.
 */
[[nodiscard]] inline kitty::dynamic_truth_table create_xor3_tt()
{
    constexpr const uint64_t lit = 0x96;

    kitty::dynamic_truth_table table{3};
    kitty::create_from_words(table, &lit, &lit + 1);

    return table;
}
/**
 * Creates and returns a vector of truth tables for a double wire multi-output function.
 *
 * This function generates a vector of truth tables, each representing one of the outputs
 * of a double wire multi-output function in two variables. The function returns a vector containing
 * two truth tables.
 *
 * @return Truth tables for output ports 0 and 1, passing bits 1 and 0 of the input index, respectively.
 * @throws std::bad_alloc If the truth table data cannot be allocated.
 */
[[nodiscard]] inline std::vector<kitty::dynamic_truth_table> create_double_wire_tt()
{
    static constexpr const char* truth_table_string1 = "1100";  // Output 1
    static constexpr const char* truth_table_string2 = "1010";  // Output 2

    kitty::dynamic_truth_table table1{2};  // 2 input variables for Output 1
    kitty::dynamic_truth_table table2{2};  // 2 input variables for Output 2

    kitty::create_from_binary_string(table1, truth_table_string1);
    kitty::create_from_binary_string(table2, truth_table_string2);

    return std::vector<kitty::dynamic_truth_table>{table1, table2};
}
/**
 * Creates and returns a vector of truth tables for a crossing wire multi-output function.
 *
 * This function generates a vector of truth tables, each representing one of the outputs
 * of a crossing wire multi-output function in two variables. The function returns a vector containing
 * two truth tables.
 *
 * @return Truth tables for output ports 0 and 1, passing bits 0 and 1 of the input index, respectively.
 * @throws std::bad_alloc If the truth table data cannot be allocated.
 */
[[nodiscard]] inline std::vector<kitty::dynamic_truth_table> create_crossing_wire_tt()
{
    static constexpr const char* truth_table_string1 = "1010";  // Output 1
    static constexpr const char* truth_table_string2 = "1100";  // Output 2

    kitty::dynamic_truth_table table1{2};  // 2 input variables for Output 1
    kitty::dynamic_truth_table table2{2};  // 2 input variables for Output 2

    kitty::create_from_binary_string(table1, truth_table_string1);
    kitty::create_from_binary_string(table2, truth_table_string2);

    return std::vector<kitty::dynamic_truth_table>{table1, table2};
}
/**
 * Creates the truth tables of a fanout with one input and two outputs.
 *
 * @return Two copies of the one-variable identity truth table.
 * @throws std::bad_alloc If the truth table data cannot be allocated.
 */
[[nodiscard]] inline std::vector<kitty::dynamic_truth_table> create_fan_out_tt()
{
    static constexpr const char* truth_table_string = "10";  // Output 1

    kitty::dynamic_truth_table table{1};

    kitty::create_from_binary_string(table, truth_table_string);

    return std::vector<kitty::dynamic_truth_table>{table, table};
}
/**
 * Creates and returns a vector of truth tables for a half adder multi-output function.
 *
 * This function generates a vector of truth tables, each representing one of the outputs
 * of a half adder multi-output function in two variables. The function returns a vector containing
 * two truth tables.
 *
 * @return Truth tables for output ports 0 (sum, XOR) and 1 (carry, AND).
 * @throws std::bad_alloc If the truth table data cannot be allocated.
 */
[[nodiscard]] inline std::vector<kitty::dynamic_truth_table> create_half_adder_tt()
{
    static constexpr const char* truth_table_string1 = "0110";  // Output 1
    static constexpr const char* truth_table_string2 = "1000";  // Output 2

    kitty::dynamic_truth_table table1{2};  // 2 input variables for Output 1
    kitty::dynamic_truth_table table2{2};  // 2 input variables for Output 2

    kitty::create_from_binary_string(table1, truth_table_string1);
    kitty::create_from_binary_string(table2, truth_table_string2);

    return std::vector<kitty::dynamic_truth_table>{table1, table2};
};
/**
 * This function evaluates the given multi-output truth table at the given input index.
 *
 * @param truth_tables The truth tables to evaluate.
 * @param current_input_index The index representing the current input pattern.
 * @return Output of the truth tables.
 */
[[nodiscard]] inline uint64_t evaluate_output(const std::vector<kitty::dynamic_truth_table>& truth_tables,
                                              const uint64_t current_input_index) noexcept
{
    assert(truth_tables.size() <= 64 && "Number of truth tables exceeds 64");

    std::bitset<64> bits{};
    for (auto i = 0u; i < truth_tables.size(); i++)
    {
        bits[i] = (kitty::get_bit(truth_tables[i], current_input_index) != 0u);
    }
    return bits.to_ullong();
}

// NOLINTEND(*-pointer-arithmetic)

}  // namespace fiction::synthesis
