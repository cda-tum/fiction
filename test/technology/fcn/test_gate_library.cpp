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
 * @brief Tests for `fiction/technology/fcn/gate_library.hpp`.
 * @author Marcel Walter (marcelwa)
 */

#include <catch2/catch_test_macros.hpp>

#include <fiction/technology/fcn/cell_ports.hpp>
#include <fiction/technology/fcn/gate_library.hpp>
#include <fiction/technology/qca/layout.hpp>

#include <stdexcept>
#include <type_traits>

using namespace fiction;
using namespace fiction::fcn;
using namespace fiction::qca;

/** @brief Gate libraries expose their layout type and compile-time tile dimensions. */
TEST_CASE("Construction & traits", "[fcn-gate-library]")
{
    /** @brief Rectangular QCA gate library. */
    using lib_t = gate_library<qca::layout, 2, 3>;

    STATIC_REQUIRE(std::is_same_v<lib_t::layout, qca::layout>);
    STATIC_REQUIRE(std::is_same_v<lib_t::cell_type, qca::cell_type>);
    STATIC_REQUIRE(lib_t::gate_x_size() == 2);
    STATIC_REQUIRE(lib_t::gate_y_size() == 3);
}

TEST_CASE("Gate rotation", "[fcn-gate-library]")
{
    using lib_t = gate_library<qca::layout, 3, 3>;

    // clang-format off

    constexpr const typename lib_t::gate wire{
        lib_t::cell_list_to_gate<char>({{{' ', 'x', ' '},
                                         {' ', 'x', 'x'},
                                         {' ', ' ', ' '}}})};

    constexpr const typename lib_t::gate wire_rotated_90{
        lib_t::cell_list_to_gate<char>({{{' ', ' ', ' '},
                                         {' ', 'x', 'x'},
                                         {' ', 'x', ' '}}})};

    constexpr const typename lib_t::gate wire_rotated_180{
        lib_t::cell_list_to_gate<char>({{{' ', ' ', ' '},
                                         {'x', 'x', ' '},
                                         {' ', 'x', ' '}}})};

    constexpr const typename lib_t::gate wire_rotated_270{
        lib_t::cell_list_to_gate<char>({{{' ', 'x', ' '},
                                         {'x', 'x', ' '},
                                         {' ', ' ', ' '}}})};

    // clang-format on

    CHECK(lib_t::rotate_90(wire) == wire_rotated_90);
    CHECK(lib_t::rotate_180(wire) == wire_rotated_180);
    CHECK(lib_t::rotate_270(wire) == wire_rotated_270);

    CHECK(lib_t::rotate_90(lib_t::rotate_90(wire)) == wire_rotated_180);
    CHECK(lib_t::rotate_90(lib_t::rotate_90(lib_t::rotate_90(wire))) == wire_rotated_270);
    CHECK(lib_t::rotate_90(lib_t::rotate_90(lib_t::rotate_90(lib_t::rotate_90(wire)))) == wire);

    CHECK(lib_t::rotate_180(lib_t::rotate_180(wire)) == wire);
    CHECK(lib_t::rotate_270(lib_t::rotate_270(lib_t::rotate_270(lib_t::rotate_270(wire)))) == wire);
}

/** @brief Quarter-turns swap a rectangular gate's dimensions and preserve its cells. */
TEST_CASE("Rectangular gate rotation", "[fcn-gate-library]")
{
    /** @brief QCA gates with two columns and three rows. */
    using lib_t = gate_library<qca::layout, 2, 3>;
    /** @brief QCA gates with three columns and two rows. */
    using rotated_lib_t = gate_library<qca::layout, 3, 2>;

    /** @brief Asymmetric rectangular gate with input and output cells. */
    constexpr auto gate{lib_t::cell_list_to_gate<char>({{{'i', 'x'}, {' ', 'x'}, {'o', ' '}}})};
    /** @brief Expected clockwise quarter-turn with three columns. */
    constexpr auto rotated_90{rotated_lib_t::cell_list_to_gate<char>({{{'o', ' ', 'i'}, {' ', 'x', 'x'}}})};
    /** @brief Expected counterclockwise quarter-turn with three columns. */
    constexpr auto rotated_270{rotated_lib_t::cell_list_to_gate<char>({{{'x', 'x', ' '}, {'i', ' ', 'o'}}})};

    STATIC_REQUIRE(lib_t::rotate_90(gate) == rotated_90);
    STATIC_REQUIRE(lib_t::rotate_270(gate) == rotated_270);
    STATIC_REQUIRE(rotated_lib_t::rotate_270(rotated_90) == gate);
    STATIC_REQUIRE(rotated_lib_t::rotate_90(rotated_270) == gate);
}

TEST_CASE("Gate merging", "[fcn-gate-library]")
{
    using lib_t = gate_library<qca::layout, 3, 3>;

    // clang-format off

    constexpr const typename lib_t::gate wire{
        lib_t::cell_list_to_gate<char>({{{' ', 'x', ' '},
                                         {' ', 'x', 'x'},
                                         {' ', ' ', ' '}}})};

    constexpr const typename lib_t::gate wire_rotated_90{
        lib_t::cell_list_to_gate<char>({{{' ', ' ', ' '},
                                         {' ', 'x', 'x'},
                                         {' ', 'x', ' '}}})};

    constexpr const typename lib_t::gate wire_rotated_180{
        lib_t::cell_list_to_gate<char>({{{' ', ' ', ' '},
                                         {'x', 'x', ' '},
                                         {' ', 'x', ' '}}})};

    constexpr const typename lib_t::gate wire_rotated_270{
        lib_t::cell_list_to_gate<char>({{{' ', 'x', ' '},
                                         {'x', 'x', ' '},
                                         {' ', ' ', ' '}}})};

    constexpr const typename lib_t::gate merged_wire{
        lib_t::cell_list_to_gate<char>({{{' ', 'x', ' '},
                                         {'x', 'x', 'x'},
                                         {' ', 'x', ' '}}})};

    // clang-format on

    CHECK(lib_t::merge({{wire, wire_rotated_90, wire_rotated_180, wire_rotated_270}}) == merged_wire);

    // clang-format off

    constexpr const typename lib_t::gate pi_pin{
        lib_t::cell_list_to_gate<char>({{{' ', ' ', ' '},
                                         {'i', 'x', ' '},
                                         {' ', ' ', ' '}}})};

    constexpr const typename lib_t::gate po_pin{
        lib_t::cell_list_to_gate<char>({{{' ', ' ', ' '},
                                         {' ', 'x', 'o'},
                                         {' ', ' ', ' '}}})};

    constexpr const typename lib_t::gate io_pin{
        lib_t::cell_list_to_gate<char>({{{' ', ' ', ' '},
                                         {'i', 'x', 'o'},
                                         {' ', ' ', ' '}}})};

    // clang-format on

    CHECK(lib_t::merge({{pi_pin, po_pin}}) == io_pin);
}

TEST_CASE("Cell marking checks both dimensions of a rectangular gate", "[fcn-gate-library]")
{
    /** @brief Two columns and three rows distinguish the horizontal and vertical bounds. */
    using lib_t                   = gate_library<qca::layout, 2, 3>;
    constexpr auto          empty = lib_t::cell_list_to_gate<char>({{{' ', ' '}, {' ', ' '}, {' ', ' '}}});
    constexpr port_position corner{1, 2};
    STATIC_REQUIRE(lib_t::mark_cell(empty, corner, cell_type::INPUT)[2][1] == cell_type::INPUT);

    REQUIRE_FALSE(noexcept(lib_t::mark_cell(empty, corner, cell_type::INPUT)));
    CHECK_THROWS_AS(lib_t::mark_cell(empty, port_position{2, 0}, cell_type::INPUT), std::out_of_range);
    CHECK_THROWS_AS(lib_t::mark_cell(empty, port_position{0, 3}, cell_type::INPUT), std::out_of_range);
}

TEST_CASE("Cell marking", "[fcn-gate-library]")
{
    using lib_t = gate_library<qca::layout, 3, 3>;

    // clang-format off

    constexpr const typename lib_t::gate empty{
        lib_t::cell_list_to_gate<char>({{{' ', ' ', ' '},
                                         {' ', ' ', ' '},
                                         {' ', ' ', ' '}}})};

    constexpr const typename lib_t::gate wire{
        lib_t::cell_list_to_gate<char>({{{' ', 'x', ' '},
                                         {' ', 'x', ' '},
                                         {' ', 'x', ' '}}})};

    constexpr const typename lib_t::gate pi_wire{
        lib_t::cell_list_to_gate<char>({{{' ', 'i', ' '},
                                         {' ', 'x', ' '},
                                         {' ', 'x', ' '}}})};

    constexpr const typename lib_t::gate io_wire{
        lib_t::cell_list_to_gate<char>({{{' ', 'i', ' '},
                                         {' ', 'x', ' '},
                                         {' ', 'o', ' '}}})};

    // clang-format on

    CHECK(lib_t::mark_cell(wire, port_position(1, 0), cell_type::INPUT) == pi_wire);
    CHECK(lib_t::mark_cell(pi_wire, port_position(1, 2), cell_type::OUTPUT) == io_wire);
    CHECK(lib_t::mark_cell(lib_t::mark_cell(wire, port_position(1, 0), cell_type::INPUT), port_position(1, 2),
                           cell_type::OUTPUT) == io_wire);
    CHECK(lib_t::mark_cell(lib_t::mark_cell(lib_t::mark_cell(wire, port_position(1, 0), cell_type::EMPTY),
                                            port_position(1, 1), cell_type::EMPTY),
                           port_position(1, 2), cell_type::EMPTY) == empty);
}

/** @brief Merging rectangular gates preserves every row and column. */
TEST_CASE("Rectangular gate merging", "[fcn-gate-library]")
{
    SECTION("Two columns and three rows")
    {
        /** @brief QCA gates with two cells per row. */
        using lib_t = gate_library<qca::layout, 2, 3>;
        /** @brief First nonoverlapping gate. */
        constexpr auto first = lib_t::cell_list_to_gate<char>({{{'i', ' '}, {' ', 'x'}, {' ', ' '}}});
        /** @brief Second nonoverlapping gate. */
        constexpr auto second = lib_t::cell_list_to_gate<char>({{{' ', ' '}, {'o', ' '}, {'x', 'x'}}});
        /** @brief Independent complete merged gate. */
        constexpr auto expected = lib_t::cell_list_to_gate<char>({{{'i', ' '}, {'o', 'x'}, {'x', 'x'}}});
        /** @brief Empty rectangular gate. */
        constexpr auto empty = lib_t::cell_list_to_gate<char>({{{' ', ' '}, {' ', ' '}, {' ', ' '}}});

        STATIC_REQUIRE(lib_t::merge({first, second}) == expected);
        STATIC_REQUIRE(lib_t::merge({}) == empty);
    }
    SECTION("Three columns and two rows")
    {
        /** @brief QCA gates with three cells per row. */
        using lib_t = gate_library<qca::layout, 3, 2>;
        /** @brief First nonoverlapping gate. */
        constexpr auto first = lib_t::cell_list_to_gate<char>({{{'i', ' ', 'x'}, {' ', ' ', ' '}}});
        /** @brief Second nonoverlapping gate. */
        constexpr auto second = lib_t::cell_list_to_gate<char>({{{' ', 'o', ' '}, {'x', ' ', 'x'}}});
        /** @brief Independent complete merged gate. */
        constexpr auto expected = lib_t::cell_list_to_gate<char>({{{'i', 'o', 'x'}, {'x', ' ', 'x'}}});
        /** @brief Empty rectangular gate. */
        constexpr auto empty = lib_t::cell_list_to_gate<char>({{{' ', ' ', ' '}, {' ', ' ', ' '}}});

        STATIC_REQUIRE(lib_t::merge({first, second}) == expected);
        STATIC_REQUIRE(lib_t::merge({}) == empty);
    }
}
