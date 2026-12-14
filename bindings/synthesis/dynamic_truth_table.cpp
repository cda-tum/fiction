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
 * @brief Python bindings for `kitty`'s dynamic truth tables.
 * @author Marcel Walter (marcelwa)
 */

#include <fmt/format.h>
#include <kitty/constructors.hpp>
#include <kitty/dynamic_truth_table.hpp>
#include <kitty/print.hpp>

#include <cstdint>
#include <memory>
#include <stdexcept>
#include <string>
#include <string_view>
#include <utility>

#include <nanobind/nanobind.h>
#include <nanobind/stl/string.h>  // NOLINT(misc-include-cleaner)

/**
 * @brief Namespace alias for nanobind.
 */
namespace nb = nanobind;

namespace pyfiction
{

namespace detail
{

/**
 * Rejects a string that holds a character outside the alphabet of the respective truth table constructor.
 *
 * `kitty` reads every character it is given: a binary character other than `1` becomes a `0`, and an invalid
 * hexadecimal character becomes `-1`, which sets every bit of its block. Both produce a wrong truth table
 * instead of an error, so the characters are checked here.
 *
 * @param text The string to check.
 * @param alphabet The characters the constructor accepts.
 * @param what The name of the string in the error message.
 * @throws std::invalid_argument If `text` holds a character outside `alphabet`.
 */
inline void check_alphabet(const std::string& text, const std::string_view alphabet, const std::string_view what)
{
    const auto pos = text.find_first_not_of(alphabet);

    if (pos != std::string::npos)
    {
        throw std::invalid_argument(fmt::format("'{}' is not a {} character", text.at(pos), what));
    }
}

}  // namespace detail

/**
 * @brief Register dynamic truth tables and their constructors.
 * @param m Python module.
 */
void register_dynamic_truth_table(nb::module_& m)
{
    // Keep the GIL for the constant constructor and size queries; each does bounded work.
    nb::class_<kitty::dynamic_truth_table>(m, "dynamic_truth_table",
                                           R"doc(A mutable Boolean truth table with one bit per input assignment.)doc")
        .def(
            "__init__", [](kitty::dynamic_truth_table* tt) { std::construct_at(tt, 0u); },
            R"doc(Create the constant-zero table with no input variables.)doc")
        .def(
            "__init__",
            [](kitty::dynamic_truth_table* tt, const uint32_t num_vars)
            {
                if (num_vars >= 38u)
                {
                    throw std::invalid_argument("truth tables require fewer than 38 variables");
                }
                std::construct_at(tt, num_vars);
            },
            nb::arg("num_vars"), nb::call_guard<nb::gil_scoped_release>(),
            R"doc(Create a zero-filled truth table.

Args:
    num_vars: Number of input variables, from 0 to 37. Each additional
        variable doubles the number of entries. A table with 37 variables
        needs 16 GiB just for its bits.

Raises:
    ValueError: The table would have 38 or more variables.)doc")

        .def("num_vars", &kitty::dynamic_truth_table::num_vars, R"doc(Return the number of input variables.)doc")
        .def("num_blocks", &kitty::dynamic_truth_table::num_blocks,
             R"doc(Return the number of 64-bit blocks used to store the table.)doc")
        .def("num_bits", &kitty::dynamic_truth_table::num_bits,
             R"doc(Return the number of entries, equal to ``2 ** num_vars()``.)doc")

        .def(
            "create_from_binary_string",
            [](kitty::dynamic_truth_table& tt, const std::string& binary)
            {
                if (binary.size() != tt.num_bits())
                {
                    throw std::invalid_argument(fmt::format("a truth table of {} variables needs {} bits, got {}",
                                                            tt.num_vars(), tt.num_bits(), binary.size()));
                }

                detail::check_alphabet(binary, "01", "binary");

                kitty::create_from_binary_string(tt, binary);
            },
            nb::arg("binary"), nb::call_guard<nb::gil_scoped_release>(),
            R"doc(Replace the table contents with binary digits.

Args:
    binary: Exactly ``num_bits()`` zeros and ones, most significant bit first.

Raises:
    ValueError: The string has the wrong length or contains another character.)doc")
        .def(
            "create_from_hex_string",
            [](kitty::dynamic_truth_table& tt, const std::string& hex)
            {
                // truth tables of fewer than two variables occupy a single hex digit
                const auto expected = tt.num_vars() < 2 ? 1u : tt.num_bits() / 4u;

                if (hex.size() != expected)
                {
                    throw std::invalid_argument(fmt::format("a truth table of {} variables needs {} hex digits, got {}",
                                                            tt.num_vars(), expected, hex.size()));
                }

                detail::check_alphabet(hex, "0123456789abcdefABCDEF", "hexadecimal");

                kitty::create_from_hex_string(tt, hex);
            },
            nb::arg("hex"), nb::call_guard<nb::gil_scoped_release>(),
            R"doc(Replace the table contents with hexadecimal digits.

Args:
    hex: Most significant digit first, without a prefix. Supply one digit
        for fewer than two variables and ``num_bits() // 4`` otherwise.

Raises:
    ValueError: The length is wrong or a digit is not hexadecimal.)doc")
        .def(
            "create_from_expression",
            [](kitty::dynamic_truth_table& tt, const std::string& expression)
            {
                for (const auto variable : expression)
                {
                    if (variable >= 'a' && variable <= 'p' && static_cast<uint32_t>(variable - 'a') >= tt.num_vars())
                    {
                        throw std::invalid_argument(
                            fmt::format("variable '{}' exceeds the table's {} variables", variable, tt.num_vars()));
                    }
                }
                kitty::dynamic_truth_table parsed{tt.num_vars()};
                if (!kitty::create_from_expression(parsed, expression))
                {
                    throw std::invalid_argument(fmt::format("could not parse expression '{}'", expression));
                }
                tt = std::move(parsed);
            },
            nb::arg("expression"), nb::call_guard<nb::gil_scoped_release>(),
            R"doc(Evaluate a Boolean expression and replace the table contents.

Args:
    expression: Use variables a through p, constants 0 and 1, and
        expressions such as ``!a`` (NOT), ``(ab)`` (AND), ``{ab}`` (OR),
        ``[ab]`` (XOR), and ``<abc>`` (majority). Variables are indexed from
        ``a`` at zero, so using ``c`` requires at least three variables.

Raises:
    ValueError: The expression is invalid or references a variable
        outside this table. The original contents are preserved.)doc")
        .def(
            "create_random", [](kitty::dynamic_truth_table& tt) { kitty::create_random(tt); },
            nb::call_guard<nb::gil_scoped_release>(), R"doc(Randomize all bits in place.)doc")

        .def(
            "to_binary", [](const kitty::dynamic_truth_table& tt) { return kitty::to_binary(tt); },
            nb::call_guard<nb::gil_scoped_release>(),
            R"doc(Return the binary digits as a string, most significant bit first.)doc")
        .def(
            "to_hex", [](const kitty::dynamic_truth_table& tt) { return kitty::to_hex(tt); },
            nb::call_guard<nb::gil_scoped_release>(),
            R"doc(Return the hexadecimal digits as a string, most significant digit first.)doc")

        ;
}

}  // namespace pyfiction
