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
 * @brief Tests for `fiction/technology/sidb/simulation/logic/is_operational.hpp`.
 * @author Jan Drewniok (Drewniok)
 * @author Willem Lambooy (wlambooy)
 * @author Marcel Walter (marcelwa)
 * @author Simon Hofmann (simon1hofmann)
 */

#include <fiction/technology/sidb/simulation/logic/is_operational.hpp>

// Test dependencies follow the defining header to expose missing direct includes.
#include <catch2/catch_message.hpp>
#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>

#include "utils/blueprints/layout_blueprints.hpp"

#include <fiction/synthesis/truth_tables.hpp>
#include <fiction/technology/sidb/lattice.hpp>
#include <fiction/technology/sidb/layout.hpp>
#include <fiction/technology/sidb/model/charge_state.hpp>
#include <fiction/technology/sidb/model/defect.hpp>
#include <fiction/technology/sidb/model/simulation_parameters.hpp>
#include <fiction/technology/sidb/simulation/detail/simulation_state.hpp>
#include <fiction/technology/sidb/simulation/engine.hpp>
#include <fiction/technology/sidb/simulation/logic/bdl_input_iterator.hpp>
#include <fiction/technology/sidb/simulation/logic/detect_bdl_wires.hpp>
#include <fiction/technology/sidb/simulation/potential_landscape.hpp>
#include <fiction/utils/execution_timeout.hpp>

#include <kitty/bit_operations.hpp>
#include <kitty/dynamic_truth_table.hpp>

#include <chrono>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <optional>
#include <set>
#include <stdexcept>
#include <vector>

using namespace fiction;
using namespace fiction::sidb;
using namespace fiction::sidb::model;
using namespace fiction::sidb::simulation;
using namespace fiction::sidb::simulation::logic;
using namespace fiction::synthesis;

namespace
{

/**
 * @brief Returns the per-input assessments expected by a test.
 * @param assessment Result of the operational check.
 * @return The rows in input-pattern order.
 * @throws std::runtime_error if the check omitted the requested rows.
 */
const auto& input_rows(const operational_assessment& assessment)
{
    if (!assessment.assessment_per_input)
    {
        throw std::runtime_error{"expected per-input assessment results"};
    }
    return *assessment.assessment_per_input;
}

}  // namespace

TEST_CASE("Operational checks honor a shared caller deadline", "[is-operational]")
{
    const auto lyt = blueprints::siqad_or_gate();

    for (const auto sim_engine : {engine::QUICKEXACT, engine::EXGS, engine::QUICKSIM})
    {
        CAPTURE(sim_engine);
        const is_operational_params params{.sim_params = simulation_parameters{2, -0.32},
                                           .sim_engine = sim_engine,
                                           .deadline   = std::chrono::steady_clock::now()};
        CHECK_THROWS_AS(is_operational(lyt, {create_or_tt()}, params), utils::timeout_error);
    }

#if (FICTION_ALGLIB_ENABLED)
    const is_operational_params params{.sim_engine = engine::CLUSTERCOMPLETE,
                                       .deadline   = std::chrono::steady_clock::now() + std::chrono::hours{1}};
    CHECK_THROWS_AS(is_operational(lyt, {create_or_tt()}, params), std::invalid_argument);
#endif  // FICTION_ALGLIB_ENABLED
}

TEST_CASE("Operational checks accept millisecond budgets", "[is-operational][application-timeout]")
{
    const auto                  lyt = blueprints::siqad_or_gate();
    const is_operational_params params{.timeout = 0};
    CHECK_THROWS_AS(is_operational(lyt, {create_or_tt()}, params), utils::timeout_error);
    CHECK_THROWS_AS(assess_operationality(lyt, {create_or_tt()}, params), utils::timeout_error);
    CHECK_THROWS_AS(operational_input_patterns(lyt, {create_or_tt()}, params), utils::timeout_error);
    CHECK(params.deadline == std::chrono::steady_clock::time_point::max());
}

TEST_CASE("Detailed operational assessments report the simulated input patterns in order", "[is-operational]")
{
    const auto                                    lyt = blueprints::siqad_or_gate();
    const std::vector<kitty::dynamic_truth_table> spec{create_and_tt()};
    is_operational_params                         params{
        .sim_params                = simulation_parameters{2, -0.32},
        .input_bdl_iterator_params = {
            .bdl_wire_params  = {.threshold_bdl_interdistance = 1.5},
            .input_bdl_config = bdl_input_iterator_params::input_bdl_configuration::PERTURBER_ABSENCE_ENCODED}};
    const auto summary = assess_operationality(lyt, spec, params);
    CHECK(summary.status == operational_status::NON_OPERATIONAL);
    CHECK(summary.simulator_invocations == 2);
    CHECK_FALSE(summary.assessment_per_input.has_value());

    params.simulation_results_retention = is_operational_params::simulation_results_mode::KEEP_SIMULATION_RESULTS;
    const auto  prefix                  = assess_operationality(lyt, spec, params);
    const auto& prefix_rows             = input_rows(prefix);
    REQUIRE(prefix_rows.size() == 2);
    CHECK(prefix_rows.back().status == operational_status::NON_OPERATIONAL);
    CHECK(prefix.extract_simulation_results_per_input().size() == 2);

    params.termination_cond             = is_operational_params::termination_condition::ALL_INPUT_COMBINATIONS_ASSESSED;
    params.simulation_results_retention = is_operational_params::simulation_results_mode::DISCARD_SIMULATION_RESULTS;
    const auto input_wires =
        detect_bdl_wires(lyt, params.input_bdl_iterator_params.bdl_wire_params, bdl_wire_selection::INPUT);
    const auto output_wires =
        detect_bdl_wires(lyt, params.input_bdl_iterator_params.bdl_wire_params, bdl_wire_selection::OUTPUT);
    const auto layouts = generate_bdl_input_pattern_layouts(lyt, params.input_bdl_iterator_params, input_wires);
    const auto all     = assess_operationality(layouts, spec, params, input_wires, output_wires);
    CHECK(all.status == operational_status::NON_OPERATIONAL);
    CHECK(all.simulator_invocations == 4);
    const auto& all_rows = input_rows(all);
    REQUIRE(all_rows.size() == 4);
    for (std::size_t i = 0; i < 4; ++i)
    {
        CAPTURE(i);
        const auto& row = all_rows.at(i);
        CHECK(row.status ==
              ((i == 0 || i == 3) ? operational_status::OPERATIONAL : operational_status::NON_OPERATIONAL));
        CHECK_FALSE(row.simulation_results.has_value());
    }
    CHECK_THROWS_AS(all.extract_simulation_results_per_input(), std::bad_optional_access);
}

TEST_CASE("Positive-charge policy controls which inputs reach simulation", "[is-operational]")
{
    const auto lyt = blueprints::siqad_and_gate();
    using policy   = is_operational_params::operational_condition_positive_charges;
    is_operational_params params{
        .sim_params                    = simulation_parameters{3, -0.28},
        .op_condition_positive_charges = policy::REJECT_POSITIVE_CHARGES,
        .termination_cond              = is_operational_params::termination_condition::ALL_INPUT_COMBINATIONS_ASSESSED,
        .simulation_results_retention  = is_operational_params::simulation_results_mode::KEEP_SIMULATION_RESULTS};
    params.sim_params.epsilon_r = 1.7;
    params.sim_params.lambda_tf = 6.9;
    const auto blocked          = assess_operationality(lyt, {create_and_tt()}, params);
    CHECK(blocked.status == operational_status::NON_OPERATIONAL);
    CHECK(blocked.simulator_invocations == 0);
    const auto& blocked_rows = input_rows(blocked);
    REQUIRE(blocked_rows.size() == 4);
    for (const auto& row : blocked_rows)
    {
        CHECK(row.status == operational_status::NON_OPERATIONAL);
        CHECK_FALSE(row.simulation_results.has_value());
    }

    params.op_condition_positive_charges = policy::TOLERATE_POSITIVE_CHARGES;
    params.sim_params.base               = 2;
    const auto simulated                 = assess_operationality(lyt, {create_and_tt()}, params);
    CHECK(simulated.simulator_invocations == 4);
    CHECK(simulated.extract_simulation_results_per_input().size() == 4);
}

TEST_CASE("Operational checks retain their validated parameters", "[is-operational]")
{
    const auto                                           lyt = blueprints::siqad_or_gate();
    const std::vector<kitty::dynamic_truth_table>        spec{create_or_tt()};
    is_operational_params                                params{.sim_params = simulation_parameters{2, -0.32}};
    sidb::simulation::logic::detail::is_operational_impl implementation{lyt, spec, params};

    params.deadline = std::chrono::steady_clock::now();
    CHECK_NOTHROW(implementation.run());
}

TEST_CASE("SiQAD OR gate", "[is-operational]")
{
    const auto or_gate = blueprints::siqad_or_gate();

    const auto& lat = or_gate;

    auto op_params = is_operational_params{
        .sim_params = simulation_parameters{2, -0.32},
        .sim_engine = engine::QUICKEXACT,
        .input_bdl_iterator_params =
            bdl_input_iterator_params{
                .bdl_wire_params  = detect_bdl_wires_params{.threshold_bdl_interdistance = 1.5},
                .input_bdl_config = bdl_input_iterator_params::input_bdl_configuration::PERTURBER_ABSENCE_ENCODED},
        .op_condition = is_operational_params::operational_condition::TOLERATE_KINKS};

    SECTION("determine if layout is operational, tolerate kinks")
    {
        CHECK(is_operational(lat, {create_or_tt()}, op_params).first == operational_status::OPERATIONAL);
    }

    // from now on, we will reject kinks
    op_params.op_condition = is_operational_params::operational_condition::REJECT_KINKS;

    SECTION("determine if layout is operational, reject kinks")
    {
        CHECK(is_operational(lat, std::vector<kitty::dynamic_truth_table>{create_or_tt()}, op_params).first ==
              operational_status::NON_OPERATIONAL);
    }

    SECTION("determine if kinks induce layout to become non-operational")
    {
        const auto kink_induced_non_operational =
            is_kink_induced_non_operational(lat, std::vector<kitty::dynamic_truth_table>{create_or_tt()}, op_params);
        CHECK(kink_induced_non_operational);
    }

    const auto input_wires =
        detect_bdl_wires(lat, detect_bdl_wires_params{.threshold_bdl_interdistance = 1.5}, bdl_wire_selection::INPUT);
    const auto output_wires =
        detect_bdl_wires(lat, detect_bdl_wires_params{.threshold_bdl_interdistance = 1.5}, bdl_wire_selection::OUTPUT);

    REQUIRE(input_wires.size() == 2);

    CHECK(input_wires[0].pairs.size() == 2);
    CHECK(input_wires[1].pairs.size() == 2);

    CHECK(output_wires.size() == 1);

    SECTION("use pre-determined I/O pins")
    {
        CHECK(is_operational(lat, std::vector<kitty::dynamic_truth_table>{create_and_tt()}, op_params, input_wires,
                             output_wires)
                  .first == operational_status::NON_OPERATIONAL);
    }

    SECTION("determine if kinks induce layout to become non-operational")
    {
        CHECK(is_kink_induced_non_operational(lat, std::vector<kitty::dynamic_truth_table>{create_or_tt()}, op_params,
                                              input_wires, output_wires));
    }

    SECTION("determine input patterns for which kinks induce layout to become non-operational")
    {
        const auto kink_induced_non_operational_input_pattern = kink_induced_non_operational_input_patterns(
            lat, std::vector<kitty::dynamic_truth_table>{create_or_tt()}, op_params);

        CHECK(kink_induced_non_operational_input_pattern.size() == 1);

        op_params.op_condition = is_operational_params::operational_condition::TOLERATE_KINKS;
        CHECK(is_operational(lat, std::vector<kitty::dynamic_truth_table>{create_or_tt()}, op_params).first ==
              operational_status::OPERATIONAL);
    }
}

TEST_CASE("Test is_physical_validity_feasible for empty canvas", "[is-operational]")
{
    const auto lyt = blueprints::two_input_two_output_bestagon_skeleton();

    const auto op_params =
        is_operational_params{.sim_params                = simulation_parameters{2, -0.32},
                              .sim_engine                = engine::QUICKEXACT,
                              .input_bdl_iterator_params = bdl_input_iterator_params{},
                              .op_condition              = is_operational_params::operational_condition::REJECT_KINKS,
                              .strategy_to_analyze_operational_status =
                                  is_operational_params::operational_analysis_strategy::FILTER_THEN_SIMULATION};

    CHECK(is_operational(lyt, create_crossing_wire_tt(), op_params).first == operational_status::NON_OPERATIONAL);
}

TEST_CASE("Incomplete BDL wire set is non-operational", "[is-operational]")
{
    const auto lyt = blueprints::siqad_or_gate();

    const auto [status, simulator_invocations] =
        is_operational(lyt, std::vector<kitty::dynamic_truth_table>{create_id_tt()}, is_operational_params{},
                       std::vector<bdl_wire>{}, std::vector<bdl_wire>{});

    CHECK(status == operational_status::NON_OPERATIONAL);
    CHECK(simulator_invocations == 0u);
}

TEST_CASE("Output patterns retain every bit of a 64-bit truth table vector", "[is-operational]")
{
    const std::vector<kitty::dynamic_truth_table> spec(64, create_id_tt());
    CHECK(evaluate_output(spec, 1) == std::numeric_limits<uint64_t>::max());
}

TEST_CASE("Canvas filtering rejects pattern counts that exceed 64 bits", "[is-operational]")
{
    layout lyt{};
    lyt.assign_sidb({0, 0, 0}, dot_tag::INPUT);
    lyt.assign_sidb({2, 0, 0}, dot_tag::INPUT);
    const is_operational_params params{.op_condition = is_operational_params::operational_condition::REJECT_KINKS,
                                       .strategy_to_analyze_operational_status =
                                           is_operational_params::operational_analysis_strategy::FILTER_ONLY};
    const auto                  outputs = GENERATE(1, 64);
    for (int i = 1; i <= outputs; ++i)
    {
        lyt.assign_sidb({20 * i, 0, 0}, dot_tag::OUTPUT);
        lyt.assign_sidb({(20 * i) + 2, 0, 0}, dot_tag::OUTPUT);
    }
    const auto canvas = outputs == 1 ? 65 : 1;
    for (int i = 1; i <= canvas; ++i)
    {
        lyt.assign_sidb({0, 20 * i, 0}, dot_tag::LOGIC);
    }
    const std::vector<kitty::dynamic_truth_table> spec(static_cast<std::size_t>(outputs), create_id_tt());
    CHECK_THROWS_AS(is_operational(lyt, spec, params), std::invalid_argument);
}

TEST_CASE("Canvas filtering rejects SiDBs outside the simulation state", "[is-operational]")
{
    const auto                                    lyt = blueprints::siqad_or_gate();
    const std::vector<kitty::dynamic_truth_table> spec{create_or_tt()};
    const is_operational_params                   params{};
    layout                                        canvas{};
    canvas.assign_sidb({1000, 0, 0}, dot_tag::LOGIC);

    const potential_landscape                            landscape{lyt, params.sim_params};
    sidb::simulation::detail::simulation_state           state{landscape, charge_state::NEGATIVE};
    sidb::simulation::logic::detail::is_operational_impl implementation{lyt, spec, params, canvas};

    CHECK_THROWS_AS(implementation.is_physical_validity_feasible(state), std::invalid_argument);
}

TEST_CASE("SiQAD NAND gate", "[is-operational]")
{
    const auto nand_gate = blueprints::siqad_nand_gate();

    const auto& lat = nand_gate;

    auto op_params = is_operational_params{
        .sim_params = simulation_parameters{2, -0.28},
        .sim_engine = engine::QUICKEXACT,
        .input_bdl_iterator_params =
            bdl_input_iterator_params{
                .bdl_wire_params  = detect_bdl_wires_params{.threshold_bdl_interdistance = 1.5},
                .input_bdl_config = bdl_input_iterator_params::input_bdl_configuration::PERTURBER_ABSENCE_ENCODED},
        .op_condition = is_operational_params::operational_condition::REJECT_KINKS,
        .strategy_to_analyze_operational_status =
            is_operational_params::operational_analysis_strategy::FILTER_THEN_SIMULATION};

    SECTION("Pruning and simulation")
    {
        CHECK(is_operational(lat, std::vector<kitty::dynamic_truth_table>{create_nand_tt()}, op_params).first ==
              operational_status::OPERATIONAL);
    }
    SECTION("Ranked candidates are pruned before retaining costly simulations")
    {
        auto late_failure = create_nand_tt();
        kitty::set_bit(late_failure, 3);
        const std::vector<kitty::dynamic_truth_table> spec{late_failure};
        op_params.simulation_results_retention =
            is_operational_params::simulation_results_mode::KEEP_SIMULATION_RESULTS;
        const auto  evidence = assess_operationality(lat, spec, op_params);
        const auto& rows     = input_rows(evidence);
        REQUIRE(rows.size() == 4);
        CHECK(evidence.simulator_invocations == 3);
        for (std::size_t i = 0; i < 3; ++i)
        {
            CHECK(rows.at(i).status == operational_status::OPERATIONAL);
            CHECK(rows.at(i).simulation_results.has_value());
        }
        CHECK(rows.back().status == operational_status::NON_OPERATIONAL);
        CHECK_FALSE(rows.back().simulation_results.has_value());

        auto candidate =
            sidb::simulation::logic::detail::make_impl(lat, spec, op_params, std::nullopt, std::nullopt, std::nullopt);
        const auto assessment = candidate.run(/* operational_candidates_only = */ true).first;
        CHECK(assessment.status == operational_status::NON_OPERATIONAL);
        CHECK(assessment.simulator_invocations == 0);
    }
    SECTION("only pruning")
    {
        op_params.strategy_to_analyze_operational_status =
            is_operational_params::operational_analysis_strategy::FILTER_ONLY;
        CHECK(is_operational(lat, std::vector<kitty::dynamic_truth_table>{create_nand_tt()}, op_params).first ==
              operational_status::OPERATIONAL);
    }

    const auto input_wires =
        detect_bdl_wires(lat, detect_bdl_wires_params{.threshold_bdl_interdistance = 2.0}, bdl_wire_selection::INPUT);
    const auto output_wires =
        detect_bdl_wires(lat, detect_bdl_wires_params{.threshold_bdl_interdistance = 2.0}, bdl_wire_selection::OUTPUT);

    layout canvas_lyt{};
    canvas_lyt.assign_sidb({10, 4, 1}, dot_tag::NORMAL);
    canvas_lyt.assign_sidb({10, 5, 1}, dot_tag::NORMAL);

    SECTION("use pre-determined I/O pins")
    {
        CHECK(is_operational(lat, std::vector<kitty::dynamic_truth_table>{create_nand_tt()}, op_params, input_wires,
                             output_wires, std::optional{canvas_lyt})
                  .first == operational_status::OPERATIONAL);
    }
}

TEST_CASE("SiQAD's AND gate with input BDL pairs of different size", "[is-operational]")
{

    layout lyt{};

    lyt.assign_sidb({0, 0, 1}, dot_tag::INPUT);
    lyt.assign_sidb({2, 1, 1}, dot_tag::INPUT);

    lyt.assign_sidb({20, 0, 1}, dot_tag::INPUT);
    lyt.assign_sidb({19, 1, 1}, dot_tag::INPUT);

    lyt.assign_sidb({4, 2, 1}, dot_tag::NORMAL);
    lyt.assign_sidb({6, 3, 1}, dot_tag::NORMAL);

    lyt.assign_sidb({14, 3, 1}, dot_tag::NORMAL);
    lyt.assign_sidb({16, 2, 1}, dot_tag::NORMAL);

    lyt.assign_sidb({10, 6, 0}, dot_tag::OUTPUT);
    lyt.assign_sidb({10, 7, 0}, dot_tag::OUTPUT);

    lyt.assign_sidb({10, 9, 1}, dot_tag::NORMAL);

    const auto& lat = lyt;

    CHECK(is_operational(lat, std::vector<kitty::dynamic_truth_table>{create_and_tt()},
                         is_operational_params{.sim_params = simulation_parameters{2, -0.28}})
              .first == operational_status::OPERATIONAL);
    CHECK(is_operational(lat, std::vector<kitty::dynamic_truth_table>{create_and_tt()},
                         is_operational_params{.sim_params = simulation_parameters{2, -0.1}})
              .first == operational_status::NON_OPERATIONAL);
}

TEST_CASE("Bestagon FO2 gate", "[is-operational]")
{
    const auto lyt = blueprints::bestagon_fo2();

    SECTION("using QuickExact")
    {
        CHECK(is_operational(lyt, std::vector<kitty::dynamic_truth_table>{create_fan_out_tt()},
                             is_operational_params{.sim_params = simulation_parameters{2, -0.32},
                                                   .sim_engine = engine::QUICKEXACT})
                  .first == operational_status::OPERATIONAL);
        CHECK(is_operational(lyt, std::vector<kitty::dynamic_truth_table>{create_fan_out_tt()},
                             is_operational_params{.sim_params = simulation_parameters{2, -0.30},
                                                   .sim_engine = engine::QUICKEXACT})
                  .first == operational_status::NON_OPERATIONAL);
    }

#if (FICTION_ALGLIB_ENABLED)

    SECTION("using ClusterComplete")
    {
        CHECK(is_operational(lyt, std::vector<kitty::dynamic_truth_table>{create_fan_out_tt()},
                             is_operational_params{.sim_params = simulation_parameters{3, -0.32},
                                                   .sim_engine = engine::CLUSTERCOMPLETE})
                  .first == operational_status::OPERATIONAL);
        CHECK(is_operational(lyt, std::vector<kitty::dynamic_truth_table>{create_fan_out_tt()},
                             is_operational_params{.sim_params = simulation_parameters{3, -0.30},
                                                   .sim_engine = engine::CLUSTERCOMPLETE})
                  .first == operational_status::NON_OPERATIONAL);
    }

#endif  // FICTION_ALGLIB_ENABLED
}

TEST_CASE("QuickSim checks both input patterns of a four-SiDB wire", "[is-operational]")
{
    layout wire{};
    wire.assign_sidb({0, 0, 0}, dot_tag::INPUT);
    wire.assign_sidb({2, 0, 0}, dot_tag::INPUT);
    wire.assign_sidb({4, 0, 0}, dot_tag::OUTPUT);
    wire.assign_sidb({6, 0, 0}, dot_tag::OUTPUT);

    // Both input patterns reach their unique ground state among QuickSim's starting configurations.
    const is_operational_params params{.sim_params = simulation_parameters{2, -0.28}, .sim_engine = engine::QUICKSIM};
    const kitty::dynamic_truth_table constant_zero{1};
    CHECK(is_operational(wire, {create_id_tt()}, params).first == operational_status::OPERATIONAL);
    CHECK(is_operational(wire, {constant_zero}, params).first == operational_status::NON_OPERATIONAL);
}

TEST_CASE("Bestagon CROSSING gate", "[is-operational]")
{
    const auto lyt = blueprints::bestagon_crossing();

    CHECK(lyt.num_dots() == 29);

    const auto& lat = lyt;

    CHECK(is_operational(
              lat, create_crossing_wire_tt(),
              is_operational_params{.sim_params = simulation_parameters{2, -0.32}, .sim_engine = engine::QUICKEXACT})
              .first == operational_status::OPERATIONAL);
    CHECK(is_operational(
              lat, create_crossing_wire_tt(),
              is_operational_params{.sim_params = simulation_parameters{2, -0.30}, .sim_engine = engine::QUICKEXACT})
              .first == operational_status::NON_OPERATIONAL);
}

TEST_CASE("Bestagon AND gate", "[is-operational]")
{
    auto lyt = blueprints::bestagon_and();

    const simulation_parameters params{2, -0.32};

    SECTION("Without defects")
    {
        CHECK(lyt.num_dots() == 23);

        CHECK(is_operational(lyt, std::vector<kitty::dynamic_truth_table>{create_and_tt()},
                             is_operational_params{.sim_params = simulation_parameters{2, -0.32},
                                                   .sim_engine = engine::QUICKEXACT})
                  .first == operational_status::OPERATIONAL);
        CHECK(is_operational(lyt, std::vector<kitty::dynamic_truth_table>{create_and_tt()},
                             is_operational_params{.sim_params = simulation_parameters{2, -0.30},
                                                   .sim_engine = engine::QUICKEXACT})
                  .first == operational_status::NON_OPERATIONAL);
    }
    SECTION("With defects")
    {
        lyt.assign_defect({3, 16, 1}, defect{defect_type::UNKNOWN, -1, params.epsilon_r, params.lambda_tf});
        CHECK(is_operational(lyt, std::vector<kitty::dynamic_truth_table>{create_and_tt()},
                             is_operational_params{.sim_params = params, .sim_engine = engine::QUICKEXACT})
                  .first == operational_status::OPERATIONAL);

        // move defect one to the right
        lyt.move_defect({3, 16, 1}, {4, 16, 1});
        CHECK(is_operational(lyt, std::vector<kitty::dynamic_truth_table>{create_and_tt()},
                             is_operational_params{.sim_params = params, .sim_engine = engine::QUICKEXACT})
                  .first == operational_status::OPERATIONAL);

        // move defect one to the right
        lyt.move_defect({4, 16, 1}, {5, 16, 1});
        CHECK(is_operational(lyt, std::vector<kitty::dynamic_truth_table>{create_and_tt()},
                             is_operational_params{.sim_params = params, .sim_engine = engine::QUICKEXACT})
                  .first == operational_status::NON_OPERATIONAL);
    }
    SECTION("Count the number of non-operational input combinations, accepting kinks")
    {
        const auto op_inputs = operational_input_patterns(
            lyt, std::vector<kitty::dynamic_truth_table>{create_and_tt()},
            is_operational_params{.sim_params = simulation_parameters{2, -0.30}, .sim_engine = engine::QUICKEXACT});
        CHECK(op_inputs == std::set<uint64_t>{3});
    }
}

TEST_CASE("SiQAD AND gate", "[is-operational]")
{
    auto lyt = blueprints::siqad_and_gate();

    simulation_parameters params{2, -0.28};

    SECTION("check in regime with positive charges")
    {
        SECTION("base 2")
        {
            params.base      = 2;
            params.epsilon_r = 1.7;
            params.lambda_tf = 6.9;
            CHECK(is_operational(lyt, std::vector<kitty::dynamic_truth_table>{create_and_tt()},
                                 is_operational_params{.sim_params = params})
                      .first == operational_status::NON_OPERATIONAL);
            CHECK(operational_input_patterns(lyt, std::vector<kitty::dynamic_truth_table>{create_and_tt()},
                                             is_operational_params{.sim_params = params})
                      .empty());

            params.epsilon_r = 3.5;
            params.lambda_tf = 5.9;
            CHECK(is_operational(lyt, std::vector<kitty::dynamic_truth_table>{create_and_tt()},
                                 is_operational_params{.sim_params = params})
                      .first == operational_status::NON_OPERATIONAL);
            CHECK(operational_input_patterns(lyt, std::vector<kitty::dynamic_truth_table>{create_and_tt()},
                                             is_operational_params{.sim_params = params})
                      .empty());
        }
        SECTION("base 3")
        {
            params.base      = 3;
            params.epsilon_r = 1.7;
            params.lambda_tf = 6.9;
            CHECK(is_operational(lyt, std::vector<kitty::dynamic_truth_table>{create_and_tt()},
                                 is_operational_params{.sim_params = params})
                      .first == operational_status::NON_OPERATIONAL);
            CHECK(operational_input_patterns(lyt, std::vector<kitty::dynamic_truth_table>{create_and_tt()},
                                             is_operational_params{.sim_params = params})
                      .empty());

            params.epsilon_r = 3.5;
            params.lambda_tf = 5.9;
            CHECK(is_operational(lyt, std::vector<kitty::dynamic_truth_table>{create_and_tt()},
                                 is_operational_params{.sim_params = params})
                      .first == operational_status::NON_OPERATIONAL);
            CHECK(operational_input_patterns(lyt, std::vector<kitty::dynamic_truth_table>{create_and_tt()},
                                             is_operational_params{.sim_params = params})
                      .size() == 2);
        }
    }
}

TEST_CASE("Not working diagonal Wire", "[is-operational]")
{

    layout lyt{};

    lyt.assign_sidb({0, 0, 0}, dot_tag::INPUT);
    lyt.assign_sidb({2, 1, 0}, dot_tag::INPUT);

    lyt.assign_sidb({6, 2, 0}, dot_tag::NORMAL);
    lyt.assign_sidb({8, 3, 0}, dot_tag::NORMAL);
    lyt.assign_sidb({12, 4, 0}, dot_tag::NORMAL);
    lyt.assign_sidb({14, 5, 0}, dot_tag::NORMAL);

    // canvas SiDB
    lyt.assign_sidb({14, 6, 0}, dot_tag::NORMAL);

    lyt.assign_sidb({24, 15, 0}, dot_tag::NORMAL);
    lyt.assign_sidb({26, 16, 0}, dot_tag::NORMAL);

    lyt.assign_sidb({30, 17, 0}, dot_tag::OUTPUT);
    lyt.assign_sidb({32, 18, 0}, dot_tag::OUTPUT);

    lyt.assign_sidb({36, 19, 0}, dot_tag::NORMAL);

    const auto& lat = lyt;

    CHECK(is_operational(
              lat, std::vector<kitty::dynamic_truth_table>{create_id_tt()},
              is_operational_params{.sim_params = simulation_parameters{2, -0.32}, .sim_engine = engine::QUICKEXACT})
              .first == operational_status::NON_OPERATIONAL);
}

TEST_CASE("AND gate on the H-Si(111)-1x1 surface", "[is-operational]")
{
    const auto lyt = blueprints::and_gate_111();

    SECTION("check operation for different values of mu")
    {
        const auto op_inputs = operational_input_patterns(
            lyt, std::vector<kitty::dynamic_truth_table>{create_and_tt()},
            is_operational_params{.sim_params = simulation_parameters{2, -0.32}, .sim_engine = engine::QUICKEXACT});
        CHECK(op_inputs == std::set<uint64_t>{0, 1, 2, 3});
    }
    SECTION("count the number of non-operational input combinations")
    {
        const auto op_inputs = operational_input_patterns(
            lyt, std::vector<kitty::dynamic_truth_table>{create_and_tt()},
            is_operational_params{.sim_params = simulation_parameters{2, -0.30}, .sim_engine = engine::QUICKEXACT});
        CHECK(op_inputs == std::set<uint64_t>{0, 3});
    }

    SECTION("verify the operational status of the AND gate, which is mirrored on the x-axis. Note that the input BDL "
            "pairs are located at the bottom, while the output BDL pairs are at the top.")
    {
        const auto lyt_mirrored_x = blueprints::and_gate_111_mirrored_on_the_x_axis();
        const auto op_inputs      = operational_input_patterns(
            lyt_mirrored_x, std::vector<kitty::dynamic_truth_table>{create_and_tt()},
            is_operational_params{.sim_params = simulation_parameters{2, -0.32}, .sim_engine = engine::QUICKEXACT});
        CHECK(op_inputs == std::set<uint64_t>{0, 1, 2, 3});
    }
}

TEST_CASE(
    "AND gate with Bestagon structure and kink state on right input wire for input 01 and left input wire for input 10",
    "[is-operational]")
{
    const auto lyt = blueprints::and_gate_with_kink_states();

    SECTION("allow kink states")
    {
        CHECK(is_operational(lyt, std::vector<kitty::dynamic_truth_table>{create_and_tt()},
                             is_operational_params{.sim_params = simulation_parameters{2, -0.32}})
                  .first == operational_status::OPERATIONAL);
    }
    SECTION("reject kink states")
    {
        CHECK(is_operational(
                  lyt, std::vector<kitty::dynamic_truth_table>{create_and_tt()},
                  is_operational_params{.sim_params                = simulation_parameters{2, -0.32},
                                        .sim_engine                = engine::QUICKEXACT,
                                        .input_bdl_iterator_params = bdl_input_iterator_params{},
                                        .op_condition = is_operational_params::operational_condition::REJECT_KINKS})
                  .first == operational_status::NON_OPERATIONAL);
    }
    SECTION("check if is_kink_induced_non_operational returns true")
    {
        // check if the function works correctly even if the parameter is wrong (kinks are accepted).
        CHECK(is_kink_induced_non_operational(
            lyt, std::vector<kitty::dynamic_truth_table>{create_and_tt()},
            is_operational_params{.sim_params                = simulation_parameters{2, -0.32},
                                  .sim_engine                = engine::QUICKEXACT,
                                  .input_bdl_iterator_params = bdl_input_iterator_params{},
                                  .op_condition = is_operational_params::operational_condition::TOLERATE_KINKS}));
    }

    SECTION("check input patterns for which kinks induce the layout to become non-operational")
    {
        CHECK(
            kink_induced_non_operational_input_patterns(
                lyt, std::vector<kitty::dynamic_truth_table>{create_and_tt()},
                is_operational_params{.sim_params                = simulation_parameters{2, -0.32},
                                      .sim_engine                = engine::QUICKEXACT,
                                      .input_bdl_iterator_params = bdl_input_iterator_params{},
                                      .op_condition = is_operational_params::operational_condition::TOLERATE_KINKS}) ==
            std::set<uint64_t>{1, 2});
    }
}

TEST_CASE("BDL wire", "[is-operational]")
{
    /** @brief BDL wire with an output perturber. */
    const auto lyt = blueprints::bdl_wire();

    simulation_parameters sim_params{};

    sim_params.base = 2;

    const is_operational_params params{.sim_params = sim_params};

    CHECK(is_operational(lyt, std::vector<kitty::dynamic_truth_table>{create_id_tt()}, params).first ==
          operational_status::OPERATIONAL);
}

TEST_CASE("Base-3 pruning agrees with exhaustive simulation for a positive free canvas SiDB", "[is-operational]")
{
    auto lyt = blueprints::bdl_wire();
    lyt.assign_sidb({100, 100, 0}, dot_tag::LOGIC);
    const lattice_site negative_dot{150, 150, 0};
    lyt.assign_sidb(negative_dot, dot_tag::LOGIC);
    const lattice_site positive_dot{200, 200, 0};
    lyt.assign_sidb(positive_dot, dot_tag::LOGIC);
    lyt.assign_defect({200, 203, 0}, defect{defect_type::UNKNOWN, -1, 0.3, 5.0});

    is_operational_params params{.sim_params   = simulation_parameters{3, -0.32},
                                 .sim_engine   = engine::EXGS,
                                 .op_condition = is_operational_params::operational_condition::REJECT_KINKS,
                                 .simulation_results_retention =
                                     is_operational_params::simulation_results_mode::KEEP_SIMULATION_RESULTS};
    const auto            exact = assess_operationality(lyt, {create_id_tt()}, params);
    REQUIRE(exact.status == operational_status::OPERATIONAL);
    const auto simulations = exact.extract_simulation_results_per_input();
    REQUIRE(simulations.size() == 2);
    for (const auto& simulation : simulations)
    {
        REQUIRE_FALSE(simulation.charge_distributions.empty());
        for (const auto& cd : simulation.charge_distributions)
        {
            CHECK(cd.get_charge_state(negative_dot) == charge_state::NEGATIVE);
            CHECK(cd.get_charge_state(positive_dot) == charge_state::POSITIVE);
        }
    }

    params.strategy_to_analyze_operational_status = is_operational_params::operational_analysis_strategy::FILTER_ONLY;
    const auto [filtered, calls]                  = is_operational(lyt, {create_id_tt()}, params);
    CHECK(filtered == exact.status);
    CHECK(calls == 0);
}

// to save runtime in the CI, this test is only run in RELEASE mode
#ifdef NDEBUG
TEST_CASE("flipped CX bestagon gate", "[is-operational]")
{
    const auto lyt = blueprints::crossing_bestagon_shape_input_down_output_up();

    CHECK(is_operational(
              lyt, create_crossing_wire_tt(),
              is_operational_params{.sim_params                = simulation_parameters{2, -0.32},
                                    .sim_engine                = engine::QUICKEXACT,
                                    .input_bdl_iterator_params = bdl_input_iterator_params{},
                                    .op_condition = is_operational_params::operational_condition::REJECT_KINKS})
              .first == operational_status::OPERATIONAL);

    const auto kink_induced_non_operational_input_pattern = kink_induced_non_operational_input_patterns(
        lyt, create_crossing_wire_tt(),
        is_operational_params{.sim_params                = simulation_parameters{2, -0.32},
                              .sim_engine                = engine::QUICKEXACT,
                              .input_bdl_iterator_params = bdl_input_iterator_params{},
                              .op_condition              = is_operational_params::operational_condition::REJECT_KINKS});

    CHECK(kink_induced_non_operational_input_pattern.empty());

    const auto kink_induced_non_operational = is_kink_induced_non_operational(
        lyt, create_crossing_wire_tt(),
        is_operational_params{.sim_params                = simulation_parameters{2, -0.32},
                              .sim_engine                = engine::QUICKEXACT,
                              .input_bdl_iterator_params = bdl_input_iterator_params{},
                              .op_condition              = is_operational_params::operational_condition::REJECT_KINKS});

    CHECK_FALSE(kink_induced_non_operational);
}

TEST_CASE("is operational check for Bestagon CX gate", "[is-operational], [quality]")
{
    const auto lyt = blueprints::bestagon_crossing();

    CHECK(lyt.num_dots() == 29);

    const auto& lat = lyt;

    SECTION("without predetermined wires")
    {
        CHECK(is_operational(lat, create_crossing_wire_tt(),
                             is_operational_params{.sim_params = simulation_parameters{2, -0.32},
                                                   .sim_engine = engine::QUICKEXACT})
                  .first == operational_status::OPERATIONAL);
        CHECK(is_operational(lat, create_crossing_wire_tt(),
                             is_operational_params{.sim_params = simulation_parameters{2, -0.30},
                                                   .sim_engine = engine::QUICKEXACT})
                  .first == operational_status::NON_OPERATIONAL);
    }

    SECTION("using predetermined wires")
    {
        const auto input_bdl_wires  = detect_bdl_wires(lat, detect_bdl_wires_params{}, bdl_wire_selection::INPUT);
        const auto output_bdl_wires = detect_bdl_wires(lat, detect_bdl_wires_params{}, bdl_wire_selection::OUTPUT);

        CHECK(is_operational(lat, create_crossing_wire_tt(),
                             is_operational_params{.sim_params = simulation_parameters{2, -0.32},
                                                   .sim_engine = engine::QUICKEXACT},
                             input_bdl_wires, output_bdl_wires)
                  .first == operational_status::OPERATIONAL);
        CHECK(is_operational(lat, create_crossing_wire_tt(),
                             is_operational_params{.sim_params = simulation_parameters{2, -0.30},
                                                   .sim_engine = engine::QUICKEXACT},
                             input_bdl_wires, output_bdl_wires)
                  .first == operational_status::NON_OPERATIONAL);
        CHECK_FALSE(is_kink_induced_non_operational(
            lat, create_crossing_wire_tt(),
            is_operational_params{.sim_params = simulation_parameters{2, -0.30}, .sim_engine = engine::QUICKEXACT},
            input_bdl_wires, output_bdl_wires));
    }

    SECTION("using predetermined wires and only applying pruning without simulation")
    {
        const auto input_bdl_wires  = detect_bdl_wires(lat, detect_bdl_wires_params{}, bdl_wire_selection::INPUT);
        const auto output_bdl_wires = detect_bdl_wires(lat, detect_bdl_wires_params{}, bdl_wire_selection::OUTPUT);

        auto op_params = is_operational_params{.sim_params = simulation_parameters{2, -0.32}};
        op_params.strategy_to_analyze_operational_status =
            is_operational_params::operational_analysis_strategy::FILTER_ONLY;

        CHECK(is_operational(lat, create_crossing_wire_tt(), op_params, input_bdl_wires, output_bdl_wires).first ==
              operational_status::OPERATIONAL);
    }
}

TEST_CASE("is operational check for Bestagon double wire", "[is-operational], [quality]")
{
    const auto lyt = blueprints::bestagon_double_wire();

    CHECK(lyt.num_dots() == 30);

    const auto& lat = lyt;

    CHECK(is_operational(
              lat, create_double_wire_tt(),
              is_operational_params{.sim_params = simulation_parameters{2, -0.32}, .sim_engine = engine::QUICKEXACT})
              .first == operational_status::OPERATIONAL);
    CHECK(is_operational(
              lat, create_double_wire_tt(),
              is_operational_params{.sim_params = simulation_parameters{2, -0.30}, .sim_engine = engine::QUICKEXACT})
              .first == operational_status::NON_OPERATIONAL);
}

TEST_CASE("is operational check for Bestagon half adder", "[is-operational], [quality]")
{
    const auto lyt = blueprints::bestagon_ha();

    CHECK(lyt.num_dots() == 26);

    const auto& lat = lyt;

    CHECK(is_operational(
              lat, create_half_adder_tt(),
              is_operational_params{.sim_params = simulation_parameters{2, -0.32}, .sim_engine = engine::QUICKEXACT})
              .first == operational_status::OPERATIONAL);
    CHECK(is_operational(
              lat, create_half_adder_tt(),
              is_operational_params{.sim_params = simulation_parameters{2, -0.25}, .sim_engine = engine::QUICKEXACT})
              .first == operational_status::NON_OPERATIONAL);
}
#endif

TEST_CASE("Operational checks reject a mismatched input count before simulation", "[is-operational]")
{
    const auto                  lyt = blueprints::siqad_and_gate();
    const is_operational_params params{.sim_params = simulation_parameters{3, -0.32}};

    const auto [status, calls] = is_operational(lyt, std::vector{create_id_tt()}, params);

    CHECK(status == operational_status::NON_OPERATIONAL);
    CHECK(calls == 0);
}

TEST_CASE("Pre-generated input pattern layouts match the layout-based overload", "[is-operational]")
{
    const auto check_agreement = [](const auto& lat, const auto& spec, const is_operational_params& params)
    {
        const auto input_wires =
            detect_bdl_wires(lat, params.input_bdl_iterator_params.bdl_wire_params, bdl_wire_selection::INPUT);
        const auto output_wires =
            detect_bdl_wires(lat, params.input_bdl_iterator_params.bdl_wire_params, bdl_wire_selection::OUTPUT);

        const auto [expected_status, expected_calls] = is_operational(lat, spec, params, input_wires, output_wires);

        const auto input_pattern_layouts =
            generate_bdl_input_pattern_layouts(lat, params.input_bdl_iterator_params, input_wires);

        const auto [status, calls] = is_operational(input_pattern_layouts, spec, params, input_wires, output_wires);

        CHECK(status == expected_status);
        CHECK(calls == expected_calls);
    };

    SECTION("SiQAD AND gate")
    {
        const layout lat{blueprints::siqad_and_gate()};

        for (const auto condition : {is_operational_params::operational_condition::TOLERATE_KINKS,
                                     is_operational_params::operational_condition::REJECT_KINKS})
        {
            // an operational and a non-operational parameter setting, so both the early-return and the
            // all-patterns-simulated paths are covered
            for (const auto mu_minus : {-0.32, -0.15})
            {
                CAPTURE(condition, mu_minus);
                const is_operational_params params{.sim_params   = simulation_parameters{2, mu_minus},
                                                   .sim_engine   = engine::QUICKEXACT,
                                                   .op_condition = condition};

                check_agreement(lat, std::vector<kitty::dynamic_truth_table>{create_and_tt()}, params);
            }
        }
    }

    SECTION("SiQAD OR gate")
    {
        const layout lat{blueprints::siqad_or_gate()};

        const is_operational_params params{
            .sim_params                = simulation_parameters{2, -0.28},
            .sim_engine                = engine::QUICKEXACT,
            .input_bdl_iterator_params = {.bdl_wire_params = {.threshold_bdl_interdistance = 1.5}}};

        check_agreement(lat, std::vector<kitty::dynamic_truth_table>{create_or_tt()}, params);
    }

    SECTION("Bestagon AND gate")
    {
        const layout lat{blueprints::bestagon_and_gate()};

        const is_operational_params params{.sim_params = simulation_parameters{2, -0.32},
                                           .sim_engine = engine::QUICKEXACT};

        check_agreement(lat, std::vector<kitty::dynamic_truth_table>{create_and_tt()}, params);
    }
}

TEST_CASE("Pre-generated input pattern layouts are validated", "[is-operational]")
{
    const layout lat{blueprints::siqad_and_gate()};

    const is_operational_params params{.sim_params = simulation_parameters{2, -0.32}, .sim_engine = engine::QUICKEXACT};

    const auto input_wires =
        detect_bdl_wires(lat, params.input_bdl_iterator_params.bdl_wire_params, bdl_wire_selection::INPUT);
    const auto output_wires =
        detect_bdl_wires(lat, params.input_bdl_iterator_params.bdl_wire_params, bdl_wire_selection::OUTPUT);

    const auto input_pattern_layouts =
        generate_bdl_input_pattern_layouts(lat, params.input_bdl_iterator_params, input_wires);

    REQUIRE(input_pattern_layouts.size() == 4);

    SECTION("Too few layouts for the specification")
    {
        const std::vector<layout> too_few{input_pattern_layouts.cbegin(), input_pattern_layouts.cbegin() + 2};

        CHECK_THROWS_AS(is_operational(too_few, std::vector<kitty::dynamic_truth_table>{create_and_tt()}, params,
                                       input_wires, output_wires),
                        std::invalid_argument);
    }

    SECTION("Empty specification")
    {
        CHECK_THROWS_AS(is_operational(input_pattern_layouts, std::vector<kitty::dynamic_truth_table>{}, params,
                                       input_wires, output_wires),
                        std::invalid_argument);
    }
}

TEST_CASE("Both is_operational entry points apply the same canvas rule", "[is-operational]")
{
    // a layout with canvas SiDBs, so that both entry points can build a canvas layout from its `LOGIC` cells
    layout lyt{};

    // input wires
    lyt.assign_sidb({0, 0, 0}, dot_tag::INPUT);
    lyt.assign_sidb({2, 1, 0}, dot_tag::INPUT);

    lyt.assign_sidb({6, 2, 0}, dot_tag::NORMAL);
    lyt.assign_sidb({8, 3, 0}, dot_tag::NORMAL);

    lyt.assign_sidb({14, 5, 0}, dot_tag::NORMAL);
    lyt.assign_sidb({12, 4, 0}, dot_tag::NORMAL);

    // canvas SiDBs
    lyt.assign_sidb({11, 7, 0}, dot_tag::LOGIC);
    lyt.assign_sidb({13, 13, 0}, dot_tag::LOGIC);

    // output wires
    lyt.assign_sidb({14, 15, 0}, dot_tag::NORMAL);
    lyt.assign_sidb({12, 16, 0}, dot_tag::NORMAL);

    lyt.assign_sidb({8, 17, 0}, dot_tag::OUTPUT);
    lyt.assign_sidb({6, 18, 0}, dot_tag::OUTPUT);

    lyt.assign_sidb({2, 19, 0}, dot_tag::NORMAL);

    const auto spec = std::vector<kitty::dynamic_truth_table>{create_id_tt()};

    for (const auto condition : {is_operational_params::operational_condition::TOLERATE_KINKS,
                                 is_operational_params::operational_condition::REJECT_KINKS})
    {
        for (const auto strategy : {is_operational_params::operational_analysis_strategy::SIMULATION_ONLY,
                                    is_operational_params::operational_analysis_strategy::FILTER_ONLY,
                                    is_operational_params::operational_analysis_strategy::FILTER_THEN_SIMULATION})
        {
            CAPTURE(condition, strategy);
            const is_operational_params params{.sim_params                             = simulation_parameters{2},
                                               .op_condition                           = condition,
                                               .strategy_to_analyze_operational_status = strategy};

            const auto input_wires =
                detect_bdl_wires(lyt, params.input_bdl_iterator_params.bdl_wire_params, bdl_wire_selection::INPUT);
            const auto output_wires =
                detect_bdl_wires(lyt, params.input_bdl_iterator_params.bdl_wire_params, bdl_wire_selection::OUTPUT);

            const auto [status_without_wires, calls_without_wires] = is_operational(lyt, spec, params);
            const auto [status_with_wires, calls_with_wires] =
                is_operational(lyt, spec, params, input_wires, output_wires);

            // both entry points must take the same path, so both the verdict and the number of simulator
            // invocations must agree; the invocation count is what distinguishes the filtering path from the
            // simulation path
            CHECK(status_with_wires == status_without_wires);
            CHECK(calls_with_wires == calls_without_wires);

            // FILTER_ONLY accepts this wire when kinks are rejected; every other row simulates and rejects it.
            const auto expected_status =
                (strategy == is_operational_params::operational_analysis_strategy::FILTER_ONLY &&
                 condition == is_operational_params::operational_condition::REJECT_KINKS) ?
                    operational_status::OPERATIONAL :
                    operational_status::NON_OPERATIONAL;

            CHECK(status_with_wires == expected_status);
            if (strategy == is_operational_params::operational_analysis_strategy::FILTER_ONLY &&
                condition == is_operational_params::operational_condition::REJECT_KINKS)
            {
                auto detailed = params;
                detailed.simulation_results_retention =
                    is_operational_params::simulation_results_mode::KEEP_SIMULATION_RESULTS;
                const auto assessment = assess_operationality(lyt, spec, detailed, input_wires, output_wires);
                CHECK(assessment.simulator_invocations == 0);
                const auto& rows = input_rows(assessment);
                REQUIRE(rows.size() == 2);
                for (const auto& row : rows)
                {
                    CHECK(row.status == operational_status::OPERATIONAL);
                    CHECK_FALSE(row.simulation_results.has_value());
                }
            }
        }
    }
}

TEST_CASE("Operational checks reject invalid specifications", "[is-operational][invalid-spec]")
{
    /** @brief AND layout checked by the operational APIs. */
    const auto lyt = blueprints::siqad_and_gate();
    /** @brief Input BDL wires of the AND layout. */
    const auto input_wires = detect_bdl_wires(lyt, {}, bdl_wire_selection::INPUT);
    /** @brief Output BDL wires of the AND layout. */
    const auto output_wires = detect_bdl_wires(lyt, {}, bdl_wire_selection::OUTPUT);
    /** @brief Layouts with the Boolean input patterns applied. */
    const auto layouts = generate_bdl_input_pattern_layouts(lyt, {}, input_wires);

    /** @brief Empty or mixed-variable specification rejected by each public entry point. */
    for (const auto& spec : {std::vector<kitty::dynamic_truth_table>{},
                             std::vector<kitty::dynamic_truth_table>{create_and_tt(), create_id_tt()}})
    {
        CAPTURE(spec.size());

        CHECK_THROWS_AS(is_operational(lyt, spec), std::invalid_argument);
        CHECK_THROWS_AS(is_operational(lyt, spec, {}, input_wires, output_wires), std::invalid_argument);
        CHECK_THROWS_AS(is_operational(layouts, spec, {}, input_wires, output_wires), std::invalid_argument);
        CHECK_THROWS_AS(operational_input_patterns(lyt, spec), std::invalid_argument);
        CHECK_THROWS_AS(operational_input_patterns(lyt, spec, {}, input_wires, output_wires), std::invalid_argument);
        CHECK_THROWS_AS(kink_induced_non_operational_input_patterns(lyt, spec), std::invalid_argument);
        CHECK_THROWS_AS(kink_induced_non_operational_input_patterns(lyt, spec, {}, input_wires, output_wires),
                        std::invalid_argument);
        CHECK_THROWS_AS(is_kink_induced_non_operational(lyt, spec), std::invalid_argument);
        CHECK_THROWS_AS(is_kink_induced_non_operational(lyt, spec, {}, input_wires, output_wires),
                        std::invalid_argument);
    }
}

TEST_CASE("Operational checks reject charged defects with QuickSim", "[is-operational][quicksim-defects]")
{
    /** @brief AND layout checked by the operational APIs. */
    auto lyt = blueprints::siqad_and_gate();
    lyt.assign_defect({100, 100, 0}, defect{defect_type::DB, -1});
    /** @brief Input BDL wires of the AND layout. */
    const auto input_wires = detect_bdl_wires(lyt, {}, bdl_wire_selection::INPUT);
    /** @brief Output BDL wires of the AND layout. */
    const auto output_wires = detect_bdl_wires(lyt, {}, bdl_wire_selection::OUTPUT);
    /** @brief Layouts with the Boolean input patterns applied. */
    auto layouts = generate_bdl_input_pattern_layouts(lyt, {}, input_wires);
    /** @brief AND truth-table specification. */
    const std::vector<kitty::dynamic_truth_table> spec{create_and_tt()};
    /** @brief Physical and simulation settings for the operational check. */
    const is_operational_params params{.sim_params = simulation_parameters{2, -0.28}, .sim_engine = engine::QUICKSIM};

    CHECK_THROWS_AS(is_operational(lyt, spec, params), std::invalid_argument);
    CHECK_THROWS_AS(is_operational(lyt, spec, params, input_wires, output_wires), std::invalid_argument);
    CHECK_THROWS_AS(is_operational(layouts, spec, params, input_wires, output_wires), std::invalid_argument);
    CHECK_THROWS_AS(operational_input_patterns(lyt, spec, params), std::invalid_argument);
    CHECK_THROWS_AS(operational_input_patterns(lyt, spec, params, input_wires, output_wires), std::invalid_argument);
    CHECK_THROWS_AS(kink_induced_non_operational_input_patterns(lyt, spec, params), std::invalid_argument);
    CHECK_THROWS_AS(is_kink_induced_non_operational(lyt, spec, params), std::invalid_argument);

    SECTION("A charged defect occurs only in a later supplied layout")
    {
        REQUIRE(layouts.size() == 4);
        /** @brief Input-pattern layout with its charged defect removed. */
        for (auto& pattern : layouts)
        {
            pattern.assign_defect({100, 100, 0}, defect{defect_type::NONE});
        }
        layouts.back().assign_defect({100, 100, 0}, defect{defect_type::DB, -1});
        CHECK_THROWS_AS(is_operational(layouts, spec, params, input_wires, output_wires), std::invalid_argument);
    }
}

TEST_CASE("An empty simulation result cannot establish an operational pattern", "[is-operational][empty-result]")
{
    /** @brief AND layout checked by the operational APIs. */
    const auto lyt = blueprints::siqad_and_gate();
    /** @brief Input BDL wires of the AND layout. */
    const auto input_wires = detect_bdl_wires(lyt, {}, bdl_wire_selection::INPUT);
    /** @brief Output BDL wires of the AND layout. */
    const auto output_wires = detect_bdl_wires(lyt, {}, bdl_wire_selection::OUTPUT);
    /** @brief Layouts with the Boolean input patterns applied. */
    auto layouts = generate_bdl_input_pattern_layouts(lyt, {}, input_wires);
    REQUIRE(layouts.size() == 4);
    layouts[1] = layout{};
    /** @brief AND truth-table specification. */
    const std::vector<kitty::dynamic_truth_table> spec{create_and_tt()};
    /** @brief Physical and simulation settings for the operational check. */
    const is_operational_params params{.sim_params = simulation_parameters{2, -0.28}, .sim_engine = engine::QUICKSIM};
    /** @brief Operational-pattern collector for the supplied layouts. */
    sidb::simulation::logic::detail::is_operational_impl implementation{layouts,     spec,         params,
                                                                        input_wires, output_wires, layout{}};

    CHECK_FALSE(sidb::simulation::logic::detail::operational_patterns_of(implementation, 4).contains(1));
    CHECK(is_operational(layouts, spec, params, input_wires, output_wires).first ==
          operational_status::NON_OPERATIONAL);
}

TEST_CASE("Operational QuickSim simulations reject base three", "[is-operational][quicksim-base]")
{
    /** @brief AND layout checked by the operational APIs. */
    const auto lyt = blueprints::siqad_and_gate();
    /** @brief Input BDL wires of the AND layout. */
    const auto input_wires = detect_bdl_wires(lyt, {}, bdl_wire_selection::INPUT);
    /** @brief Output BDL wires of the AND layout. */
    const auto output_wires = detect_bdl_wires(lyt, {}, bdl_wire_selection::OUTPUT);
    /** @brief Layouts with the Boolean input patterns applied. */
    const auto layouts = generate_bdl_input_pattern_layouts(lyt, {}, input_wires);
    /** @brief AND truth-table specification. */
    const std::vector<kitty::dynamic_truth_table> spec{create_and_tt()};
    /** @brief Physical and simulation settings for the operational check. */
    const is_operational_params params{.sim_params = simulation_parameters{3, -0.28}, .sim_engine = engine::QUICKSIM};

    CHECK_THROWS_AS(is_operational(lyt, spec, params), std::invalid_argument);
    CHECK_THROWS_AS(operational_input_patterns(lyt, spec, params), std::invalid_argument);
    CHECK_THROWS_AS(is_operational(layouts, spec, params, input_wires, output_wires), std::invalid_argument);
}
