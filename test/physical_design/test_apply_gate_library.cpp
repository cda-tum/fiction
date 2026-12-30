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
 * @brief Tests for `fiction/physical_design/apply_gate_library.hpp`.
 * @author Jan Drewniok (Drewniok)
 * @author Willem Lambooy (wlambooy)
 * @author Marcel Walter (marcelwa)
 * @author Benjamin Hien (hibenj)
 */

#include <catch2/catch_message.hpp>
#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>
#include <catch2/matchers/catch_matchers.hpp>
#include <catch2/matchers/catch_matchers_range_equals.hpp>

#include "utils/blueprints/layout_blueprints.hpp"

#include <fiction/layouts/arrangement.hpp>
#include <fiction/layouts/clocking_scheme.hpp>
#include <fiction/layouts/gate_layout.hpp>
#include <fiction/layouts/layout_base.hpp>
#include <fiction/physical_design/apply_gate_library.hpp>
#include <fiction/synthesis/truth_tables.hpp>
#include <fiction/technology/mol_qca/sim7_mol_library.hpp>
#include <fiction/technology/qca/qca_one_library.hpp>
#include <fiction/technology/sidb/bestagon_library.hpp>
#include <fiction/technology/sidb/generators/design_gates.hpp>
#include <fiction/technology/sidb/io/read_sqd_layout.hpp>
#include <fiction/technology/sidb/lattice.hpp>
#include <fiction/technology/sidb/layout.hpp>
#include <fiction/technology/sidb/model/defect.hpp>
#include <fiction/technology/sidb/on_the_fly_gate_library.hpp>
#include <fiction/technology/sidb/simulation/logic/is_operational.hpp>

#include <fmt/format.h>
#include <kitty/constructors.hpp>
#include <kitty/dynamic_truth_table.hpp>

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

using namespace fiction;
using namespace fiction::layouts;
using namespace fiction::physical_design;
using namespace fiction::qca;
using namespace fiction::sidb;
using namespace fiction::sidb::generators;
using namespace fiction::sidb::io;
using namespace fiction::sidb::model;
using namespace fiction::sidb::simulation::logic;
using namespace fiction::synthesis;

/** @brief Checks static library application without instantiating its body. @tparam Lyt Gate layout type. */
template <typename Lyt>
concept bestagon_mappable = requires(const Lyt& lyt) { apply_gate_library<bestagon_library>(lyt); };

/** @brief Checks static library application on a defective surface. @tparam Lyt Gate layout type. */
template <typename Lyt>
concept defective_bestagon_mappable = requires(const Lyt& lyt, const sidb::layout& surface) {
    apply_gate_library_to_defective_surface<bestagon_library>(lyt, surface);
};

/** @brief Checks parameterized library application. @tparam Lyt Gate layout type. */
template <typename Lyt>
concept on_the_fly_mappable = requires(const Lyt& lyt, const on_the_fly_gate_library_params& params) {
    apply_parameterized_gate_library<on_the_fly_gate_library>(lyt, params);
};

/** @brief Checks parameterized library application on a defective surface. @tparam Lyt Gate layout type. */
template <typename Lyt>
concept defective_on_the_fly_mappable =
    requires(const Lyt& lyt, const on_the_fly_gate_library_params& params, const sidb::layout& surface) {
        apply_parameterized_gate_library_to_defective_surface<on_the_fly_gate_library>(lyt, params, surface);
    };

static_assert(bestagon_mappable<hexagonal_gate_layout>);
static_assert(!bestagon_mappable<cartesian_gate_layout>);
static_assert(defective_bestagon_mappable<hexagonal_gate_layout>);
static_assert(!defective_bestagon_mappable<cartesian_gate_layout>);
static_assert(on_the_fly_mappable<hexagonal_gate_layout>);
static_assert(!on_the_fly_mappable<cartesian_gate_layout>);
static_assert(defective_on_the_fly_mappable<hexagonal_gate_layout>);
static_assert(!defective_on_the_fly_mappable<cartesian_gate_layout>);

namespace
{
/**
 * @brief Checks dot counts and fixed dot tags, allowing LOGIC dots to move among defect-free sites.
 * @param layout_designed Mapped SiDB layout.
 * @param path_layout_correct SQD reference with the expected fixed interface and dot counts.
 */
void check_sidb_interface(const sidb::layout& layout_designed, const std::string& path_layout_correct)
{
    INFO(path_layout_correct);
    const auto layout_correct = read_sqd_layout(path_layout_correct);

    CHECK(layout_designed.num_dots() == layout_correct.num_dots());

    CHECK(layout_designed.num_dots_with_tag(dot_tag::LOGIC) == layout_correct.num_dots_with_tag(dot_tag::LOGIC));

    layout_designed.foreach_dot(
        [&layout_correct, &layout_designed](const auto& c)
        {
            CAPTURE(c.x, c.y, c.z);
            // Gates designed on-the-fly are not necessarily identical each time.
            if (layout_designed.get_dot_tag(c) == dot_tag::LOGIC)
            {
                CHECK(layout_designed.get_defect(c).type == defect_type::NONE);
            }
            else
            {
                CHECK(layout_designed.get_dot_tag(c) == layout_correct.get_dot_tag(c));
            }
        });
}
}  // namespace

TEST_CASE("Gate-level layout with AND gate", "[apply-gate-library]")
{
    hexagonal_gate_layout layout{arrangement::EVEN_ROW, {3, 3}, clocking::row()};

    kitty::dynamic_truth_table function{2};
    kitty::create_from_hex_string(function, "8");
    layout.create_gate({}, function, {1, 2});

    SECTION("Apply static Bestagon gate library")
    {
        const auto bestagon_and = (apply_gate_library<bestagon_library>(layout));

        CHECK(bestagon_and.num_dots() == 18);

        sidb::layout surface{sidb::lattice::si_111_1x1()};
        surface.assign_defect(site_at_row(-2, -3), defect{defect_type::DB, -1, 4.1, 1.8});
        const auto placed = apply_gate_library_to_defective_surface<bestagon_library>(layout, surface);

        CHECK(placed.num_dots() == 18);
        CHECK(placed.get_lattice() == surface.get_lattice());
        CHECK_THAT(placed.defects(), Catch::Matchers::UnorderedRangeEquals(surface.defects()));
    }
    SECTION("Design SiDB circuit on-the-fly")
    {
        SECTION("AND gate can be designed successfully")
        {
            const design_gates_params design_gate_params{
                .operational_params     = {.sim_params = simulation_parameters{2, -0.32}},
                .canvas                 = {site_at_row(24, 17), site_at_row(34, 28)},
                .number_of_canvas_sidbs = 2,
                .termination_cond       = design_gates_params::termination_condition::AFTER_FIRST_SOLUTION};

            const on_the_fly_gate_library_params params{.design_gate_params = design_gate_params};

            const auto bestagon_and = (apply_parameterized_gate_library<on_the_fly_gate_library>(layout, params));

            check_sidb_interface(
                bestagon_and,
                fmt::format("{}/resources/on_the_fly_gate_library/single_tile_layout/AND_gate.sqd", TEST_PATH));

            CHECK(is_operational(bestagon_and, std::vector<kitty::dynamic_truth_table>{create_and_tt()},
                                 design_gate_params.operational_params)
                      .first == operational_status::OPERATIONAL);

            CHECK(bestagon_and.num_dots() == 19);

            SECTION("with defects")
            {
                sidb::layout surface{};

                surface.assign_defect(site_at_row(30, 20), defect{defect_type::DB, -1, 4.1, 1.8});
                surface.assign_defect(site_at_row(45, 55), defect{defect_type::DB, -1, 4.1, 1.8});

                const auto bestagon_and_with_defects =
                    apply_parameterized_gate_library_to_defective_surface<on_the_fly_gate_library>(layout, params,
                                                                                                   surface);

                CHECK_THAT(bestagon_and_with_defects.defects(),
                           Catch::Matchers::UnorderedRangeEquals(surface.defects()));

                CHECK(is_operational(bestagon_and_with_defects,
                                     std::vector<kitty::dynamic_truth_table>{create_and_tt()},
                                     design_gate_params.operational_params)
                          .first == operational_status::OPERATIONAL);

                CHECK(bestagon_and_with_defects.num_dots() == 19);
            }
        }
        SECTION("AND gate cannot be designed with one SiDB, exception handling on invalid parameters")
        {
            // Set up the parameters with an invalid configuration (1 SiDB for an AND gate)
            const design_gates_params design_gate_params{
                .operational_params     = {.sim_params = simulation_parameters{2, -0.32}},
                .canvas                 = {site_at_row(24, 17), site_at_row(34, 28)},
                .number_of_canvas_sidbs = 1,
                .termination_cond       = design_gates_params::termination_condition::AFTER_FIRST_SOLUTION};
            const on_the_fly_gate_library_params params{.design_gate_params = design_gate_params};

            CHECK_THROWS_AS(apply_parameterized_gate_library<on_the_fly_gate_library>(layout, params),
                            gate_design_exception);
        }
    }
}

TEST_CASE("Gate-level layout with two input wires, one double wire, and two output wires", "[apply-gate-library]")
{
    hexagonal_gate_layout layout{arrangement::EVEN_ROW, {3, 3, 2}, clocking::row()};

    const auto x1   = layout.create_pi("x1", {0, 0});
    const auto buf1 = layout.create_buf(x1, {1, 1, 0});
    layout.create_po(buf1, "f1", {0, 2, 0});

    const auto x2   = layout.create_pi("x2", {1, 0});
    const auto buf2 = layout.create_buf(x2, {1, 1, 1});
    layout.create_po(buf2, "f2", {1, 2, 0});

    SECTION("Apply static Bestagon gate library")
    {
        const auto double_wire = (apply_gate_library<bestagon_library>(layout));

        check_sidb_interface(double_wire,
                             fmt::format("{}/resources/bestagon_library/multi_tile_layout/double_wire.sqd", TEST_PATH));
    }

    SECTION("Use parameterized gate library")
    {
        SECTION("use predefined gate implementation for complex gates (double wire and crossing)")
        {
            const design_gates_params design_gate_params{
                .operational_params     = {.sim_params = simulation_parameters{2, -0.32}},
                .canvas                 = {site_at_row(24, 17), site_at_row(34, 28)},
                .number_of_canvas_sidbs = 2,
                .termination_cond       = design_gates_params::termination_condition::AFTER_FIRST_SOLUTION};
            const on_the_fly_gate_library_params params{
                .design_gate_params = design_gate_params,
                .using_predefined_crossing_and_double_wire_if_possible =
                    on_the_fly_gate_library_params::complex_gate_design_policy::USING_PREDEFINED};

            const auto bestagon_double_wire =
                (apply_parameterized_gate_library<on_the_fly_gate_library>(layout, params));

            check_sidb_interface(
                bestagon_double_wire,
                fmt::format("{}/resources/on_the_fly_gate_library/multi_tile_layout/predefined_double_wire.sqd",
                            TEST_PATH));
        }
        SECTION("Design all gates of the layout on-the-fly")
        {
            const design_gates_params design_gate_params{
                .operational_params     = {.sim_params = simulation_parameters{2, -0.32}},
                .design_mode            = design_gates_params::design_gates_mode::QUICKCELL,
                .canvas                 = {site_at_row(27, 18), site_at_row(29, 28)},
                .number_of_canvas_sidbs = 3,
                .termination_cond       = design_gates_params::termination_condition::AFTER_FIRST_SOLUTION};
            const on_the_fly_gate_library_params params{
                .design_gate_params = design_gate_params,
                .using_predefined_crossing_and_double_wire_if_possible =
                    on_the_fly_gate_library_params::complex_gate_design_policy::DESIGN_ON_THE_FLY};

            const auto bestagon_double_wire =
                (apply_parameterized_gate_library<on_the_fly_gate_library>(layout, params));

            check_sidb_interface(
                bestagon_double_wire,
                fmt::format("{}/resources/on_the_fly_gate_library/multi_tile_layout/double_wire.sqd", TEST_PATH));

            SECTION("with defects")
            {
                sidb::layout surface{};

                surface.assign_defect(site_at_row(30, 20), defect{defect_type::DB, -1, 4.1, 1.8});
                surface.assign_defect(site_at_row(45, 55), defect{defect_type::DB, -1, 4.1, 1.8});

                const auto bestagon_double_wire_with_defects =
                    apply_parameterized_gate_library_to_defective_surface<on_the_fly_gate_library>(layout, params,
                                                                                                   surface);

                CHECK_THAT(bestagon_double_wire_with_defects.defects(),
                           Catch::Matchers::UnorderedRangeEquals(surface.defects()));

                check_sidb_interface(
                    bestagon_double_wire_with_defects,
                    fmt::format("{}/resources/on_the_fly_gate_library/multi_tile_layout/double_wire_and_defects.sqd",
                                TEST_PATH));
            }
        }
    }
}

TEST_CASE("Gate-level layout with different gates", "[apply-gate-library]")
{
    SECTION("INV with input and output wire tile")
    {
        hexagonal_gate_layout layout{arrangement::EVEN_ROW, {3, 3, 2}, clocking::row()};

        const auto x1   = layout.create_pi("x1", {0, 0});
        const auto buf1 = layout.create_not(x1, {1, 1, 0});
        layout.create_po(buf1, "f1", {0, 2, 0});

        SECTION("Apply static Bestagon gate library")
        {
            const auto inverter = (apply_gate_library<bestagon_library>(layout));

            check_sidb_interface(inverter,
                                 fmt::format("{}/resources/bestagon_library/multi_tile_layout/INV.sqd", TEST_PATH));
        }

        SECTION("Use parameterized gate library")
        {
            const design_gates_params design_gate_params{
                .operational_params     = {.sim_params = simulation_parameters{2, -0.32}},
                .canvas                 = {site_at_row(25, 19), site_at_row(32, 25)},
                .number_of_canvas_sidbs = 3,
                .termination_cond       = design_gates_params::termination_condition::AFTER_FIRST_SOLUTION};

            const on_the_fly_gate_library_params params{.design_gate_params = design_gate_params};

            const auto inverter = (apply_parameterized_gate_library<on_the_fly_gate_library>(layout, params));

            check_sidb_interface(
                inverter, fmt::format("{}/resources/on_the_fly_gate_library/multi_tile_layout/INV.sqd", TEST_PATH));

            SECTION("with defects")
            {
                sidb::layout defect_layout{};
                defect_layout.assign_defect(site_at_row(25, 39),
                                            defect{defect_type::DB, -1,
                                                   design_gate_params.operational_params.sim_params.epsilon_r,
                                                   design_gate_params.operational_params.sim_params.lambda_tf});

                const auto inverter_with_defects =
                    apply_parameterized_gate_library_to_defective_surface<on_the_fly_gate_library>(layout, params,
                                                                                                   defect_layout);

                CHECK_THAT(inverter_with_defects.defects(),
                           Catch::Matchers::UnorderedRangeEquals(defect_layout.defects()));

                check_sidb_interface(
                    inverter_with_defects,
                    fmt::format("{}/resources/on_the_fly_gate_library/multi_tile_layout/INV_and_defects.sqd",
                                TEST_PATH));
            }
        }
    }

    SECTION("OR with input and output wire tile")
    {
        hexagonal_gate_layout layout{arrangement::EVEN_ROW, {3, 3, 2}, clocking::row()};

        const auto x1      = layout.create_pi("x1", {0, 0});
        const auto x2      = layout.create_pi("x2", {1, 0});
        const auto or_gate = layout.create_or(x1, x2, {1, 1, 0});
        layout.create_po(or_gate, "f1", {0, 2, 0});

        SECTION("Apply static Bestagon gate library")
        {
            const auto or_layout = (apply_gate_library<bestagon_library>(layout));

            check_sidb_interface(or_layout,
                                 fmt::format("{}/resources/bestagon_library/multi_tile_layout/OR.sqd", TEST_PATH));
        }

        SECTION("Use parameterized gate library")
        {
            const design_gates_params design_gate_params{
                .operational_params     = {.sim_params = simulation_parameters{2, -0.32}},
                .canvas                 = {site_at_row(24, 17), site_at_row(34, 28)},
                .number_of_canvas_sidbs = 3,
                .termination_cond       = design_gates_params::termination_condition::AFTER_FIRST_SOLUTION};

            const on_the_fly_gate_library_params params{.design_gate_params = design_gate_params};

            const auto or_layout = (apply_parameterized_gate_library<on_the_fly_gate_library>(layout, params));

            check_sidb_interface(
                or_layout, fmt::format("{}/resources/on_the_fly_gate_library/multi_tile_layout/OR.sqd", TEST_PATH));

            SECTION("with defects")
            {
                sidb::layout defect_layout{};
                defect_layout.assign_defect(site_at_row(50, 19),
                                            defect{defect_type::SI_VACANCY, -1,
                                                   design_gate_params.operational_params.sim_params.epsilon_r,
                                                   design_gate_params.operational_params.sim_params.lambda_tf});

                const auto or_layout_with_defects =
                    apply_parameterized_gate_library_to_defective_surface<on_the_fly_gate_library>(layout, params,
                                                                                                   defect_layout);

                CHECK_THAT(or_layout_with_defects.defects(),
                           Catch::Matchers::UnorderedRangeEquals(defect_layout.defects()));

                check_sidb_interface(
                    or_layout_with_defects,
                    fmt::format("{}/resources/on_the_fly_gate_library/multi_tile_layout/OR_and_defects.sqd",
                                TEST_PATH));
            }
        }
    }

    SECTION("NAND with input and output wire tile")
    {
        hexagonal_gate_layout layout{arrangement::EVEN_ROW, {3, 3, 2}, clocking::row()};

        const auto x1        = layout.create_pi("x1", {0, 0});
        const auto x2        = layout.create_pi("x2", {1, 0});
        const auto nand_gate = layout.create_nand(x1, x2, {1, 1, 0});
        layout.create_po(nand_gate, "f1", {0, 2, 0});

        SECTION("Apply static Bestagon gate library")
        {
            const auto nand_layout = (apply_gate_library<bestagon_library>(layout));

            check_sidb_interface(nand_layout,
                                 fmt::format("{}/resources/bestagon_library/multi_tile_layout/NAND.sqd", TEST_PATH));
        }

        SECTION("Use parameterized gate library")
        {
            const design_gates_params design_gate_params{
                .operational_params     = {.sim_params = simulation_parameters{2, -0.32}},
                .canvas                 = {site_at_row(24, 17), site_at_row(34, 28)},
                .number_of_canvas_sidbs = 3,
                .termination_cond       = design_gates_params::termination_condition::AFTER_FIRST_SOLUTION};

            const on_the_fly_gate_library_params params{.design_gate_params = design_gate_params};

            const auto nand_layout = (apply_parameterized_gate_library<on_the_fly_gate_library>(layout, params));

            check_sidb_interface(
                nand_layout, fmt::format("{}/resources/on_the_fly_gate_library/multi_tile_layout/NAND.sqd", TEST_PATH));

            SECTION("with defects")
            {
                sidb::layout defect_layout{};
                defect_layout.assign_defect(site_at_row(50, 19),
                                            defect{defect_type::SI_VACANCY, -1,
                                                   design_gate_params.operational_params.sim_params.epsilon_r,
                                                   design_gate_params.operational_params.sim_params.lambda_tf});

                defect_layout.assign_defect(site_at_row(50, 70),
                                            defect{defect_type::SI_VACANCY, -1,
                                                   design_gate_params.operational_params.sim_params.epsilon_r,
                                                   design_gate_params.operational_params.sim_params.lambda_tf});

                const auto nand_layout_with_defects =
                    apply_parameterized_gate_library_to_defective_surface<on_the_fly_gate_library>(layout, params,
                                                                                                   defect_layout);

                CHECK_THAT(nand_layout_with_defects.defects(),
                           Catch::Matchers::UnorderedRangeEquals(defect_layout.defects()));

                check_sidb_interface(
                    nand_layout_with_defects,
                    fmt::format("{}/resources/on_the_fly_gate_library/multi_tile_layout/NAND_and_defects.sqd",
                                TEST_PATH));
            }
        }
    }

    SECTION("NOR with input and output wire tile")
    {
        hexagonal_gate_layout layout{arrangement::EVEN_ROW, {3, 3, 2}, clocking::row()};

        const auto x1       = layout.create_pi("x1", {0, 0});
        const auto x2       = layout.create_pi("x2", {1, 0});
        const auto nor_gate = layout.create_nor(x1, x2, {1, 1, 0});
        layout.create_po(nor_gate, "f1", {0, 2, 0});

        SECTION("Apply static Bestagon gate library")
        {
            const auto nor_layout = (apply_gate_library<bestagon_library>(layout));

            check_sidb_interface(nor_layout,
                                 fmt::format("{}/resources/bestagon_library/multi_tile_layout/NOR.sqd", TEST_PATH));
        }

        SECTION("Use parameterized gate library")
        {
            const design_gates_params design_gate_params{
                .operational_params     = {.sim_params = simulation_parameters{2, -0.32}},
                .canvas                 = {site_at_row(24, 17), site_at_row(34, 28)},
                .number_of_canvas_sidbs = 3,
                .termination_cond       = design_gates_params::termination_condition::AFTER_FIRST_SOLUTION};

            const on_the_fly_gate_library_params params{.design_gate_params = design_gate_params};

            const auto nor_layout = (apply_parameterized_gate_library<on_the_fly_gate_library>(layout, params));

            check_sidb_interface(
                nor_layout, fmt::format("{}/resources/on_the_fly_gate_library/multi_tile_layout/NOR.sqd", TEST_PATH));
        }
    }

    SECTION("XOR with input and output wire tile")
    {
        hexagonal_gate_layout layout{arrangement::EVEN_ROW, {3, 3, 2}, clocking::row()};

        const auto x1       = layout.create_pi("x1", {0, 0});
        const auto x2       = layout.create_pi("x2", {1, 0});
        const auto xor_gate = layout.create_xor(x1, x2, {1, 1, 0});
        layout.create_po(xor_gate, "f1", {0, 2, 0});

        SECTION("Apply static Bestagon gate library")
        {
            const auto xor_layout = (apply_gate_library<bestagon_library>(layout));

            check_sidb_interface(xor_layout,
                                 fmt::format("{}/resources/bestagon_library/multi_tile_layout/XOR.sqd", TEST_PATH));
        }

        SECTION("Use parameterized gate library")
        {
            const design_gates_params design_gate_params{
                .operational_params     = {.sim_params = simulation_parameters{2, -0.32}},
                .canvas                 = {site_at_row(24, 17), site_at_row(34, 28)},
                .number_of_canvas_sidbs = 3,
                .termination_cond       = design_gates_params::termination_condition::AFTER_FIRST_SOLUTION};

            const on_the_fly_gate_library_params params{.design_gate_params = design_gate_params};

            const auto xor_layout = (apply_parameterized_gate_library<on_the_fly_gate_library>(layout, params));

            check_sidb_interface(
                xor_layout, fmt::format("{}/resources/on_the_fly_gate_library/multi_tile_layout/XOR.sqd", TEST_PATH));
        }

        SECTION("Use parameterized gate library, reject kinks")
        {
            const design_gates_params design_gate_params{
                .operational_params     = {.sim_params   = simulation_parameters{2, -0.32},
                                           .op_condition = is_operational_params::operational_condition::REJECT_KINKS},
                .canvas                 = {site_at_row(24, 17), site_at_row(34, 28)},
                .number_of_canvas_sidbs = 3,
                .termination_cond       = design_gates_params::termination_condition::AFTER_FIRST_SOLUTION};

            const on_the_fly_gate_library_params params{.design_gate_params = design_gate_params};

            const auto xor_layout = (apply_parameterized_gate_library<on_the_fly_gate_library>(layout, params));

            check_sidb_interface(
                xor_layout,
                fmt::format("{}/resources/on_the_fly_gate_library/multi_tile_layout/XOR_rejecting_kinks.sqd",
                            TEST_PATH));
        }
    }

    SECTION("XNOR with input and output wire tile")
    {
        hexagonal_gate_layout layout{arrangement::EVEN_ROW, {3, 3, 2}, clocking::row()};

        const auto x1        = layout.create_pi("x1", {0, 0});
        const auto x2        = layout.create_pi("x2", {1, 0});
        const auto xnor_gate = layout.create_xnor(x1, x2, {1, 1, 0});
        layout.create_po(xnor_gate, "f1", {0, 2, 0});

        SECTION("Apply static Bestagon gate library")
        {
            const auto xnor_layout = (apply_gate_library<bestagon_library>(layout));

            check_sidb_interface(xnor_layout,
                                 fmt::format("{}/resources/bestagon_library/multi_tile_layout/XNOR.sqd", TEST_PATH));
        }

        SECTION("Use parameterized gate library")
        {
            const design_gates_params design_gate_params{
                .operational_params     = {.sim_params = simulation_parameters{2, -0.32}},
                .canvas                 = {site_at_row(24, 17), site_at_row(34, 28)},
                .number_of_canvas_sidbs = 3,
                .termination_cond       = design_gates_params::termination_condition::AFTER_FIRST_SOLUTION};

            const on_the_fly_gate_library_params params{.design_gate_params = design_gate_params};

            const auto xnor_layout = (apply_parameterized_gate_library<on_the_fly_gate_library>(layout, params));

            check_sidb_interface(
                xnor_layout, fmt::format("{}/resources/on_the_fly_gate_library/multi_tile_layout/XNOR.sqd", TEST_PATH));
        }
    }
}

TEST_CASE("Applying the QCA ONE gate library", "[apply-gate-library]")
{
    SECTION("Without crossings")
    {
        const auto gate_lyt = blueprints::straight_wire_gate_layout<shifted_cartesian_gate_layout>();

        const auto layout = apply_gate_library<qca_one_library>(gate_lyt);

        CHECK(layout.width() == 17);
        CHECK(layout.height() == 15);
        CHECK(layout.layers() == 1);
    }

    SECTION("With crossings")
    {
        const auto gate_lyt = blueprints::optimization_layout_corner_case_outputs_2<shifted_cartesian_gate_layout>();

        const auto layout = apply_gate_library<qca_one_library>(gate_lyt);

        CHECK(layout.width() == 22);
        CHECK(layout.height() == 15);
        CHECK(layout.layers() == 2);
    }
}

TEST_CASE("Apply molecular QCA gate library end-to-end", "[apply-gate-library]")
{
    const auto layout = blueprints::and_or_inv_gate_layout<cartesian_gate_layout>();

    const auto cell_layout = apply_gate_library<mol_qca::sim7_mol_library>(layout);

    CHECK(cell_layout.num_cells() > 0u);
}

TEST_CASE("Gate-library application assigns synchronization to clock zones", "[apply-gate-library]")
{
    const auto check_zone_delay = [](const auto& cells, const fiction::layouts::layout_base::coordinate& delayed_tile)
    {
        REQUIRE(cells.width() > 0);
        REQUIRE(cells.height() > 0);
        REQUIRE(cells.layers() > 0);
        for (int32_t z = 0; std::cmp_less(z, cells.layers()); ++z)
        {
            for (int32_t y = 0; std::cmp_less(y, cells.height()); ++y)
            {
                for (int32_t x = 0; std::cmp_less(x, cells.width()); ++x)
                {
                    const layout_base::coordinate c{x, y, z};
                    CAPTURE(c);
                    const auto delayed = c.x / qca_one_library::gate_x_size() == delayed_tile.x &&
                                         c.y / qca_one_library::gate_y_size() == delayed_tile.y;
                    CHECK(cells.get_synchronization_element(c) == (delayed ? 2 : 0));
                }
            }
        }
        CHECK(cells.num_se() == 1);
    };

    SECTION("Wire")
    {
        cartesian_gate_layout layout{{3, 1}, clocking::twoddwave()};
        const auto            input = layout.create_pi("x", {0, 0});
        const auto            wire  = layout.create_buf(input, {1, 0});
        layout.create_po(wire, "f", {2, 0});
        layout.assign_synchronization_element({1, 0}, 2);

        check_zone_delay(apply_gate_library<qca_one_library>(layout), {1, 0});
    }
    SECTION("Crossing")
    {
        // the ground tile carries the delay, as in layouts generated by exact; the crossing wire shares its clock zone
        auto layout = blueprints::crossing_layout<cartesian_gate_layout>();
        layout.assign_synchronization_element({2, 1}, 2);

        const auto cells = apply_gate_library<qca_one_library>(layout);

        check_zone_delay(cells, {2, 1});

        auto crossing_cells = 0u;
        cells.foreach_cell(
            [&cells, &crossing_cells](const auto& c)
            {
                if (c.z == 1)
                {
                    ++crossing_cells;
                    CHECK(cells.is_synchronization_element(c));
                }
            });
        CHECK(crossing_cells > 0);
    }
}

TEST_CASE("On-the-fly SiDB fanout gate", "[apply-gate-library]")
{
    hexagonal_gate_layout layout{arrangement::EVEN_ROW, {3, 3}, clocking::row()};

    const auto input  = layout.create_pi("input", {0, 0});
    const auto fanout = layout.create_buf(input, {1, 1});
    layout.create_po(fanout, "output1", {0, 2});
    layout.create_po(fanout, "output2", {1, 2});

    const on_the_fly_gate_library_params params{
        .design_gate_params = {.operational_params     = {.sim_params = simulation_parameters{2, -0.32}},
                               .design_mode            = design_gates_params::design_gates_mode::QUICKCELL,
                               .canvas                 = {site_at_row(27, 21), site_at_row(34, 26)},
                               .number_of_canvas_sidbs = 3}};

    const auto fanout_gate = on_the_fly_gate_library::set_up_gate(layout, {1, 1}, params);

    CHECK(std::ranges::any_of(
        fanout_gate, [](const auto& row)
        { return std::ranges::any_of(row, [](const auto cell) { return cell == sidb::dot_tag::LOGIC; }); }));

    sidb::layout surface{};
    surface.assign_defect(site_at_row(0, 0), defect{defect_type::DB, -1, 2, 5});

    const auto fanout_gate_with_defect = on_the_fly_gate_library::set_up_gate(layout, {1, 1}, params, surface);

    CHECK(std::ranges::any_of(
        fanout_gate_with_defect, [](const auto& row)
        { return std::ranges::any_of(row, [](const auto cell) { return cell == sidb::dot_tag::LOGIC; }); }));
}

TEST_CASE("On-the-fly SiDB crossing gate", "[apply-gate-library]")
{
    hexagonal_gate_layout layout{arrangement::EVEN_ROW, {3, 3, 2}, clocking::row()};

    const auto input1 = layout.create_pi("input1", {0, 0});
    const auto wire1  = layout.create_buf(input1, {1, 1, 0});
    layout.create_po(wire1, "output1", {1, 2, 0});

    const auto input2 = layout.create_pi("input2", {1, 0});
    const auto wire2  = layout.create_buf(input2, {1, 1, 1});
    layout.create_po(wire2, "output2", {0, 2, 0});

    const on_the_fly_gate_library_params params{
        .design_gate_params = {.operational_params = {.sim_params = simulation_parameters{2, -0.32}}},
        .using_predefined_crossing_and_double_wire_if_possible =
            on_the_fly_gate_library_params::complex_gate_design_policy::USING_PREDEFINED};

    const auto crossing_gate = on_the_fly_gate_library::set_up_gate(layout, {1, 1, 0}, params);

    CHECK(std::ranges::any_of(
        crossing_gate, [](const auto& row)
        { return std::ranges::any_of(row, [](const auto cell) { return cell == sidb::dot_tag::LOGIC; }); }));

    sidb::layout surface{};
    surface.assign_defect(site_at_row(0, 0), defect{defect_type::DB, -1, 2, 5});

    CHECK(on_the_fly_gate_library::set_up_gate(layout, {1, 1, 0}, params, surface) == crossing_gate);
}

TEST_CASE("On-the-fly complex SiDB gates honor the design policy", "[apply-gate-library]")
{
    const auto [crossing, surface_kind] = GENERATE(
        (Catch::Generators::table<bool, int>({{false, 0}, {false, 1}, {false, 2}, {true, 0}, {true, 1}, {true, 2}})));
    CAPTURE(crossing, surface_kind);

    hexagonal_gate_layout layout{arrangement::EVEN_ROW, {3, 3, 2}, clocking::row()};
    const auto            input1 = layout.create_pi("input1", {0, 0});
    const auto            input2 = layout.create_pi("input2", {1, 0});
    const auto            wire1  = layout.create_buf(input1, {1, 1, 0});
    const auto            wire2  = layout.create_buf(input2, {1, 1, 1});
    layout.create_po(wire1, "output1", {crossing ? 1 : 0, 2, 0});
    layout.create_po(wire2, "output2", {crossing ? 0 : 1, 2, 0});

    std::optional<sidb::layout> surface{};
    if (surface_kind != 0)
    {
        surface.emplace();
        if (surface_kind == 2)
        {
            surface->assign_defect(site_at_row(0, 0), defect{defect_type::DB, -1, 2, 5});
        }
    }

    on_the_fly_gate_library_params params{
        .design_gate_params        = {.operational_params     = {.sim_params = simulation_parameters{2, -0.32}},
                                      .canvas                 = {site_at_row(24, 17), site_at_row(24, 17)},
                                      .number_of_canvas_sidbs = 2},
        .canvas_sidb_complex_gates = 2};
    const auto predefined = on_the_fly_gate_library::set_up_gate(layout, {1, 1, 0}, params);
    CHECK(on_the_fly_gate_library::set_up_gate(layout, {1, 1, 0}, params, surface) == predefined);

    params.using_predefined_crossing_and_double_wire_if_possible =
        on_the_fly_gate_library_params::complex_gate_design_policy::DESIGN_ON_THE_FLY;
    CHECK_THROWS_AS(on_the_fly_gate_library::set_up_gate(layout, {1, 1, 0}, params, surface), gate_design_exception);
}

TEST_CASE("Gate-library progress counts completed mappings", "[apply-gate-library]")
{
    const auto  gate_lyt = blueprints::straight_wire_gate_layout<shifted_cartesian_gate_layout>(arrangement::EVEN_ROW);
    const auto  expected = gate_lyt.size();
    std::size_t completed{};
    std::size_t reports{};
    const auto  layout = apply_gate_library<qca_one_library>(gate_lyt,
                                                             [&](const auto, const auto done, const auto total)
                                                             {
                                                                CHECK(total == expected);
                                                                CHECK(done >= completed);
                                                                CHECK(done <= total);
                                                                completed = done;
                                                                ++reports;
                                                             });
    CHECK(reports >= 2);
    CHECK(completed == expected);
    CHECK(layout.num_cells() == apply_gate_library<qca_one_library>(gate_lyt).num_cells());
}

TEST_CASE("Bestagon library rejects layouts that shift columns", "[apply-gate-library]")
{
    const auto a = GENERATE(arrangement::ODD_COLUMN, arrangement::EVEN_COLUMN);
    CAPTURE(a);

    hexagonal_gate_layout layout{a, {3, 3}, clocking::row()};
    layout.create_pi("x", {0, 0});

    CHECK_THROWS_AS(apply_gate_library<bestagon_library>(layout), std::invalid_argument);
}
