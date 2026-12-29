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
 * @brief Tests for `fiction/technology/sidb/generators/design_gates.hpp`.
 * @author Jan Drewniok (Drewniok)
 * @author Marcel Walter (marcelwa)
 * @author Willem Lambooy (wlambooy)
 * @author Benjamin Hien (hibenj)
 * @author Simon Hofmann (simon1hofmann)
 */

#include <catch2/catch_message.hpp>
#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>
#include <catch2/matchers/catch_matchers.hpp>
#include <catch2/matchers/catch_matchers_range_equals.hpp>

#include "utils/blueprints/layout_blueprints.hpp"
#include "utils/progress_recorder.hpp"

#include <fiction/synthesis/truth_tables.hpp>
#include <fiction/technology/sidb/generators/design_gates.hpp>
#include <fiction/technology/sidb/generators/gate_ordering.hpp>
#include <fiction/technology/sidb/lattice.hpp>
#include <fiction/technology/sidb/layout.hpp>
#include <fiction/technology/sidb/model/defect.hpp>
#include <fiction/technology/sidb/model/simulation_parameters.hpp>
#include <fiction/technology/sidb/simulation/engine.hpp>
#include <fiction/technology/sidb/simulation/logic/bdl_input_iterator.hpp>
#include <fiction/technology/sidb/simulation/logic/detect_bdl_wires.hpp>
#include <fiction/technology/sidb/simulation/logic/is_operational.hpp>
#include <fiction/technology/sidb/simulation/result.hpp>
#include <fiction/utils/execution_timeout.hpp>

#include <kitty/dynamic_truth_table.hpp>

#include <algorithm>
#include <atomic>
#include <chrono>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <future>
#include <limits>
#include <stdexcept>
#include <thread>
#include <utility>
#include <vector>

using namespace fiction;
using namespace fiction::sidb;
using namespace fiction::sidb::generators;
using namespace fiction::sidb::model;
using namespace fiction::sidb::simulation;
using namespace fiction::sidb::simulation::logic;
using namespace fiction::synthesis;

TEST_CASE("Gate design propagates worker failures", "[design-sidb-gates]")
{
    auto         lyt = blueprints::two_input_one_output_skeleton_west_west();
    lattice_site invalid{100, 100, 0};
    invalid.z = 2;
    lyt.assign_defect(invalid, defect{defect_type::SI_VACANCY, -1, 5.6, 5.0});

    design_gates_params params{.canvas = {site_at_row(27, 12), site_at_row(28, 12)}, .number_of_canvas_sidbs = 1};

    for (const auto mode :
         {design_gates_params::design_gates_mode::AUTOMATIC_EXHAUSTIVE_GATE_DESIGNER,
          design_gates_params::design_gates_mode::QUICKCELL, design_gates_params::design_gates_mode::PRUNING_ONLY,
          design_gates_params::design_gates_mode::RANDOM})
    {
        CAPTURE(mode);
        params.design_mode = mode;
        CHECK_THROWS_AS(design_gates(lyt, std::vector{create_and_tt()}, params), std::out_of_range);
    }

    params.design_mode = design_gates_params::design_gates_mode::RANDOM;
    CHECK_THROWS_AS(design_gates(lyt, std::vector{create_id_tt()}, params), std::invalid_argument);
}

TEST_CASE("Reject an empty gate specification", "[design-sidb-gates]")
{
    CHECK_THROWS_AS(design_gates(layout{}, std::vector<kitty::dynamic_truth_table>{}), std::invalid_argument);
}

TEST_CASE("Pruning an empty canvas checks the skeleton output topology", "[design-sidb-gates]")
{
    const auto                skeleton = blueprints::two_input_one_output_skeleton_west_west();
    const design_gates_params params{.design_mode            = design_gates_params::design_gates_mode::PRUNING_ONLY,
                                     .number_of_canvas_sidbs = 0};
    design_gates_stats        stats{};

    CHECK(design_gates(skeleton, std::vector{create_and_tt()}, params, &stats) == std::vector{skeleton});
    CHECK(stats.number_of_layouts_after_third_pruning == 1);
    CHECK(design_gates(skeleton, std::vector{create_and_tt(), create_and_tt()}, params, &stats).empty());
    CHECK(stats.number_of_layouts_after_second_pruning == 1);
    CHECK(stats.number_of_layouts_after_third_pruning == 0);
}

TEST_CASE("QuickCell retains a base-3 gate whose added SiDB must be positive", "[design-sidb-gates]")
{
    auto skeleton = blueprints::bdl_wire();
    skeleton.assign_sidb({100, 100, 0}, dot_tag::LOGIC);
    skeleton.assign_defect({200, 203, 0}, defect{defect_type::UNKNOWN, -1, 0.3, 5.0});
    const lattice_site added{200, 200, 0};
    auto               expected = skeleton;
    expected.assign_sidb(added, dot_tag::LOGIC);
    const auto          spec = std::vector{create_id_tt()};
    design_gates_params params{
        .operational_params = {.sim_params   = simulation_parameters{3, -0.32},
                               .sim_engine   = engine::EXGS,
                               .op_condition = is_operational_params::operational_condition::REJECT_KINKS},
        .canvas             = {added, added}};
    const auto exact = design_gates(skeleton, spec, params);
    REQUIRE(exact == std::vector{expected});
    params.design_mode = design_gates_params::design_gates_mode::PRUNING_ONLY;
    CHECK(design_gates(skeleton, spec, params) == exact);
    params.design_mode = design_gates_params::design_gates_mode::QUICKCELL;
    CHECK(design_gates(skeleton, spec, params) == exact);
}

TEST_CASE("A gate worker failure cancels siblings and preserves the first error", "[design-sidb-gates]")
{
    std::atomic<bool>  stop{false};
    std::promise<void> sibling_started{};
    const auto         started = sibling_started.get_future();
    bool               sibling_saw_stop{false};

    const auto worker = [&](const std::size_t index)
    {
        if (index == 1)
        {
            if (started.wait_for(std::chrono::seconds{5}) != std::future_status::ready)
            {
                throw std::runtime_error{"Sibling did not start"};
            }
            throw std::out_of_range{"Scoring failed"};
        }
        sibling_started.set_value();
        const auto deadline = std::chrono::steady_clock::now() + std::chrono::seconds{5};
        while (!stop && std::chrono::steady_clock::now() < deadline)
        {
            std::this_thread::yield();
        }
        sibling_saw_stop = stop;
        throw std::runtime_error{"Secondary failure while completing the in-flight candidate"};
    };

    CHECK_THROWS_AS(generators::detail::run_gate_design_workers(2, stop, worker), std::out_of_range);
    CHECK(sibling_saw_stop);
}

TEST_CASE("Gate-design timeouts cover every search mode", "[design-sidb-gates]")
{
    const auto lyt = blueprints::two_input_one_output_skeleton_west_west();

    /** @brief Timeout scenarios retain their canvas and controlled progress delay. */
    const auto [scenario, delayed_progress] = GENERATE(Catch::Generators::table<const char*, bool>(
        {{"Zero expires immediately", false}, {"One positive budget covers setup and every candidate", true}}));
    CAPTURE(scenario, delayed_progress);

    design_gates_params params{.operational_params = {.timeout = 0}};
    if (delayed_progress)
    {
        params = design_gates_params{.operational_params     = {.timeout = 20},
                                     .canvas                 = {site_at_row(27, 12), site_at_row(28, 13)},
                                     .number_of_canvas_sidbs = 1,
                                     .on_progress            = [](auto, auto, auto)
                                     { std::this_thread::sleep_for(std::chrono::milliseconds{25}); }};
    }

    for (const auto mode :
         {design_gates_params::design_gates_mode::QUICKCELL,
          design_gates_params::design_gates_mode::AUTOMATIC_EXHAUSTIVE_GATE_DESIGNER,
          design_gates_params::design_gates_mode::RANDOM, design_gates_params::design_gates_mode::PRUNING_ONLY})
    {
        CAPTURE(mode);
        params.design_mode = mode;
        /** @brief Timeout leaves the caller's statistics unchanged. */
        design_gates_stats stats{.number_of_layouts = 42};
        const auto         start = std::chrono::steady_clock::now();
        CHECK_THROWS_AS(design_gates(lyt, std::vector{create_and_tt()}, params, &stats), utils::timeout_error);
        CHECK(std::chrono::steady_clock::now() - start < std::chrono::seconds{10});
        CHECK(stats.number_of_layouts == 42);
    }
}

TEST_CASE("Design AND gate with skeleton, where one input wire and the output wire are orientated to the east.",
          "[design-sidb-gates]")
{
    const auto lyt = blueprints::two_input_one_output_skeleton_west_west();

    design_gates_params params{
        .operational_params =
            is_operational_params{.sim_params                = simulation_parameters{2, -0.31},
                                  .sim_engine                = engine::QUICKEXACT,
                                  .input_bdl_iterator_params = bdl_input_iterator_params{},
                                  .op_condition = is_operational_params::operational_condition::REJECT_KINKS},
        .design_mode            = design_gates_params::design_gates_mode::QUICKCELL,
        .canvas                 = {{27, 6, 0}, {30, 8, 0}},
        .number_of_canvas_sidbs = 3,
        .termination_cond       = design_gates_params::termination_condition::ALL_COMBINATIONS_ENUMERATED};

    SECTION("QuickCell")
    {
        design_gates_stats design_gates_stats{};
        const auto         found_gate_layouts =
            design_gates(lyt, std::vector<kitty::dynamic_truth_table>{create_and_tt()}, params, &design_gates_stats);
        REQUIRE(found_gate_layouts.size() == 10);
        for (std::size_t i = 0; i < found_gate_layouts.size(); ++i)
        {
            CAPTURE(i);
            CHECK(is_operational(found_gate_layouts[i], std::vector<kitty::dynamic_truth_table>{create_and_tt()},
                                 params.operational_params)
                      .first == operational_status::OPERATIONAL);
        }

        CHECK(design_gates_stats.number_of_layouts == 1140);
        CHECK(design_gates_stats.number_of_layouts_after_first_pruning == 167);
        CHECK(design_gates_stats.number_of_layouts_after_second_pruning == 46);
        CHECK(design_gates_stats.number_of_layouts_after_third_pruning == 11);
        CHECK(design_gates_stats.pruning_total > std::chrono::seconds::zero());
        CHECK(design_gates_stats.time_total >= design_gates_stats.pruning_total);
    }

    SECTION("Automatic Exhaustive Gate Designer")
    {
        params.design_mode      = design_gates_params::design_gates_mode::AUTOMATIC_EXHAUSTIVE_GATE_DESIGNER;
        params.termination_cond = design_gates_params::termination_condition::ALL_COMBINATIONS_ENUMERATED;

        const auto found_gate_layouts =
            design_gates(lyt, std::vector<kitty::dynamic_truth_table>{create_and_tt()}, params);
        REQUIRE(found_gate_layouts.size() == 10);
        for (std::size_t i = 0; i < found_gate_layouts.size(); ++i)
        {
            CAPTURE(i);
            CHECK(is_operational(found_gate_layouts[i], std::vector<kitty::dynamic_truth_table>{create_and_tt()},
                                 params.operational_params)
                      .first == operational_status::OPERATIONAL);
        }
    }
}

TEST_CASE("Use SiQAD XNOR skeleton and generate SiQAD XNOR gate, exhaustive", "[design-sidb-gates]")
{
    layout lyt{};

    lyt.assign_sidb({0, 0, 0}, dot_tag::INPUT);
    lyt.assign_sidb({2, 1, 0}, dot_tag::INPUT);

    lyt.assign_sidb({20, 0, 0}, dot_tag::INPUT);
    lyt.assign_sidb({18, 1, 0}, dot_tag::INPUT);

    lyt.assign_sidb({6, 3, 0}, dot_tag::NORMAL);
    lyt.assign_sidb({14, 3, 0}, dot_tag::NORMAL);

    lyt.assign_sidb({4, 2, 0}, dot_tag::NORMAL);
    lyt.assign_sidb({16, 2, 0}, dot_tag::NORMAL);

    lyt.assign_sidb({10, 6, 0}, dot_tag::NORMAL);
    lyt.assign_sidb({10, 7, 0}, dot_tag::NORMAL);

    lyt.assign_sidb({10, 9, 0}, dot_tag::OUTPUT);
    lyt.assign_sidb({10, 10, 0}, dot_tag::OUTPUT);

    lyt.assign_sidb({10, 12, 1}, dot_tag::NORMAL);

    CHECK(lyt.num_dots() == 13);

    SECTION("One cell in canvas")
    {
        const auto params = design_gates_params{
            .operational_params =
                is_operational_params{.sim_params = simulation_parameters{2, -0.32}, .sim_engine = engine::QUICKEXACT},
            .design_mode            = design_gates_params::design_gates_mode::AUTOMATIC_EXHAUSTIVE_GATE_DESIGNER,
            .canvas                 = {{10, 4, 0}, {10, 4, 0}},
            .number_of_canvas_sidbs = 1,
            .termination_cond       = design_gates_params::termination_condition::ALL_COMBINATIONS_ENUMERATED};

        const auto found_gate_layouts =
            design_gates(lyt, std::vector<kitty::dynamic_truth_table>{create_xnor_tt()}, params);

        REQUIRE(found_gate_layouts.size() == 1);
        CHECK(found_gate_layouts[0].num_dots() == 14);
        CHECK(found_gate_layouts[0].get_dot_tag({10, 4, 0}) == dot_tag::LOGIC);
        /** @brief The only available canvas site completes this skeleton. */
        auto expected = lyt;
        expected.assign_sidb({10, 4, 0}, dot_tag::LOGIC);
        CHECK(found_gate_layouts.front() == expected);
    }
    SECTION("Four cells in canvas, design all gates with one SiDB in the canvas")
    {
        const auto params = design_gates_params{
            .operational_params =
                is_operational_params{.sim_params = simulation_parameters{2, -0.32}, .sim_engine = engine::QUICKEXACT},
            .design_mode            = design_gates_params::design_gates_mode::AUTOMATIC_EXHAUSTIVE_GATE_DESIGNER,
            .canvas                 = {{10, 4, 0}, {13, 4, 0}},
            .number_of_canvas_sidbs = 1,
            .termination_cond       = design_gates_params::termination_condition::ALL_COMBINATIONS_ENUMERATED};

        const auto found_gate_layouts =
            design_gates(lyt, std::vector<kitty::dynamic_truth_table>{create_xnor_tt()}, params);

        REQUIRE(found_gate_layouts.size() == 4);
        /** @brief Every candidate places the only canvas SiDB at a distinct site. */
        std::vector<layout> expected{};
        for (int32_t x = 10; x <= 13; ++x)
        {
            CAPTURE(x);
            auto candidate = lyt;
            candidate.assign_sidb({x, 4, 0}, dot_tag::LOGIC);
            CHECK(is_operational(candidate, std::vector{create_xnor_tt()}, params.operational_params).first ==
                  operational_status::OPERATIONAL);
            expected.push_back(std::move(candidate));
        }
        CHECK_THAT(found_gate_layouts, Catch::Matchers::UnorderedRangeEquals(expected));
    }
    SECTION("Gate limits count distinct solutions across workers")
    {
        const auto mode =
            GENERATE(design_gates_params::design_gates_mode::EXHAUSTIVE,
                     design_gates_params::design_gates_mode::QUICKCELL, design_gates_params::design_gates_mode::RANDOM);
        design_gates_params params{.operational_params = {.sim_params = simulation_parameters{2, -0.32}},
                                   .design_mode        = mode,
                                   .canvas             = {{10, 4, 0}, {13, 4, 0}},
                                   .termination_cond = design_gates_params::termination_condition::OBTAINED_N_SOLUTIONS,
                                   .maximum_number_of_solutions = 2,
                                   .available_threads           = 4};
        if (mode == design_gates_params::design_gates_mode::RANDOM)
        {
            params.termination_cond = design_gates_params::termination_condition::AFTER_FIRST_SOLUTION;
        }
        const auto gates = design_gates(lyt, std::vector{create_xnor_tt()}, params);
        REQUIRE(gates.size() == 2);
        CHECK(gates.front() != gates.back());
        params.maximum_number_of_solutions = 0;
        CHECK(design_gates(lyt, std::vector{create_xnor_tt()}, params).empty());
    }
    SECTION("The recipe ranks each gate using the simulations for its own inputs")
    {
        const auto          mode = GENERATE(design_gates_params::design_gates_mode::EXHAUSTIVE,
                                            design_gates_params::design_gates_mode::QUICKCELL);
        design_gates_params params{.operational_params = {.sim_params = simulation_parameters{2, -0.32}},
                                   .design_mode        = mode,
                                   .canvas             = {{10, 4, 0}, {13, 4, 0}},
                                   .termination_cond =
                                       design_gates_params::termination_condition::ALL_COMBINATIONS_ENUMERATED,
                                   .available_threads = 4};
        params.post_design_process = {{.metric      = gate_ordering_metric::CUSTOM,
                                       .sensitivity = 2.0,
                                       .custom_score =
                                           [](const layout& gate, const std::vector<result>& inputs)
                                       {
                                           if (inputs.size() != 4)
                                           {
                                               throw std::logic_error{"Missing simulation for an input"};
                                           }
                                           const auto site = gate.dots_with_tag(dot_tag::LOGIC).front();
                                           for (const auto& input : inputs)
                                           {
                                               if (input.lyt.get_dot_tag(site) != dot_tag::LOGIC)
                                               {
                                                   throw std::logic_error{"Unrelated gate simulations"};
                                               }
                                           }
                                           return static_cast<double>(site.x);
                                       }},
                                      {.metric       = gate_ordering_metric::CUSTOM,
                                       .custom_score = [](const layout& gate, const std::vector<result>&)
                                       { return -static_cast<double>(gate.dots_with_tag(dot_tag::LOGIC).front().x); }}};
        const auto gates           = design_gates(lyt, std::vector{create_xnor_tt()}, params);
        REQUIRE(gates.size() == 4);
        const std::vector<int32_t> expected{12, 13, 10, 11};
        for (std::size_t i = 0; i < expected.size(); ++i)
        {
            CHECK(gates[i].get_dot_tag({expected[i], 4, 0}) == dot_tag::LOGIC);
        }
    }
    SECTION("Negative score bins resolve ties and infinite scores retain their order")
    {
        const bool                extreme  = GENERATE(false, true);
        const auto                largest  = std::numeric_limits<double>::max();
        const auto                infinity = std::numeric_limits<double>::infinity();
        const std::vector<double> scores   = extreme ?
                                                 std::vector<double>{-largest, -infinity, infinity, -largest / 4.0} :
                                                 std::vector<double>{-1.0, -0.5, infinity, -infinity};
        design_gates_params       params{.operational_params = {.sim_params = simulation_parameters{2, -0.32}},
                                         .canvas             = {{10, 4, 0}, {13, 4, 0}},
                                         .termination_cond =
                                             design_gates_params::termination_condition::ALL_COMBINATIONS_ENUMERATED};
        params.post_design_process = {
            {.metric       = gate_ordering_metric::CUSTOM,
             .sensitivity  = extreme ? largest * 0.75 : 1.0,
             .custom_score = [&](const layout& gate, const std::vector<result>&)
             { return scores.at(static_cast<std::size_t>(gate.dots_with_tag(dot_tag::LOGIC).front().x - 10)); }},
            {.metric       = gate_ordering_metric::CUSTOM,
             .custom_score = [&](const layout& gate, const std::vector<result>&)
             {
                 const auto x = static_cast<double>(gate.dots_with_tag(dot_tag::LOGIC).front().x);
                 return extreme ? x : -x;
             }}};
        const auto gates = design_gates(lyt, std::vector{create_xnor_tt()}, params);
        REQUIRE(gates.size() == 4);
        const auto expected = extreme ? std::vector<int32_t>{12, 13, 10, 11} : std::vector<int32_t>{12, 10, 11, 13};
        for (std::size_t i = 0; i < expected.size(); ++i)
        {
            CHECK(gates[i].get_dot_tag({expected[i], 4, 0}) == dot_tag::LOGIC);
        }
    }
    SECTION("Zero canvas SiDBs assess the unmodified skeleton")
    {
        lyt.assign_sidb({10, 4, 0}, dot_tag::LOGIC);
        const auto mode = GENERATE(
            design_gates_params::design_gates_mode::EXHAUSTIVE, design_gates_params::design_gates_mode::QUICKCELL,
            design_gates_params::design_gates_mode::RANDOM, design_gates_params::design_gates_mode::PRUNING_ONLY);
        const design_gates_params params{.operational_params     = {.sim_params = simulation_parameters{2, -0.32}},
                                         .design_mode            = mode,
                                         .number_of_canvas_sidbs = 0};
        design_gates_stats        stats{};
        CHECK(design_gates(lyt, std::vector{create_xnor_tt()}, params, &stats) == std::vector{lyt});
        CHECK(stats.number_of_layouts == 1);
    }
    SECTION("Built-in criteria order the gates by worst input gap, then by mean gap")
    {
        design_gates_params params{
            .operational_params  = {.sim_params = simulation_parameters{2, -0.32}},
            .canvas              = {{10, 4, 0}, {13, 4, 0}},
            .termination_cond    = design_gates_params::termination_condition::ALL_COMBINATIONS_ENUMERATED,
            .post_design_process = {{.metric = gate_ordering_metric::MINIMUM_GROUND_STATE_ISOLATION},
                                    {.metric = gate_ordering_metric::AVERAGE_GROUND_STATE_ISOLATION}}};
        const auto spec  = std::vector{create_xnor_tt()};
        const auto gates = design_gates(lyt, spec, params);
        REQUIRE(gates.size() == 4);
        params.operational_params.simulation_results_retention =
            is_operational_params::simulation_results_mode::KEEP_SIMULATION_RESULTS;
        std::vector<std::pair<double, double>> measured{};
        for (const auto& gate : gates)
        {
            const auto scores = ground_state_isolation(
                assess_operationality(gate, spec, params.operational_params).extract_simulation_results_per_input());
            measured.emplace_back(scores.minimum, scores.average);
        }
        CHECK(std::ranges::is_sorted(measured, std::greater{}));
        CHECK(measured.front() != measured.back());
    }
    SECTION("Ranked FILTER_ONLY search follows the effective simulation mode")
    {
        const auto mode =
            GENERATE(design_gates_params::design_gates_mode::EXHAUSTIVE,
                     design_gates_params::design_gates_mode::QUICKCELL, design_gates_params::design_gates_mode::RANDOM);
        const auto         spec = std::vector{create_xnor_tt()};
        const lattice_site added{10, 4, 0};
        auto               expected = lyt;
        expected.assign_sidb(added, dot_tag::LOGIC);
        design_gates_params params{
            .operational_params  = {.sim_params = simulation_parameters{2, -0.32},
                                    .strategy_to_analyze_operational_status =
                                        is_operational_params::operational_analysis_strategy::FILTER_ONLY},
            .design_mode         = mode,
            .canvas              = {added, added},
            .post_design_process = {{}}};
        SECTION("Tolerating kinks uses physical simulation")
        {
            CHECK(design_gates(lyt, spec, params) == std::vector{expected});
        }
        SECTION("Without any logic dots the operational check simulates even when kinks are rejected")
        {
            lyt.assign_sidb(added, dot_tag::NORMAL);
            params.number_of_canvas_sidbs          = 0;
            params.operational_params.op_condition = is_operational_params::operational_condition::REJECT_KINKS;
            CHECK(design_gates(lyt, spec, params) == std::vector{lyt});
        }
        SECTION("An applicable filter-only assessment provides no ranking evidence")
        {
            const auto logic_dot_on_skeleton = GENERATE(false, true);
            if (logic_dot_on_skeleton)
            {
                lyt                           = expected;
                params.number_of_canvas_sidbs = 0;
            }
            params.operational_params.op_condition = is_operational_params::operational_condition::REJECT_KINKS;
            if (mode == design_gates_params::design_gates_mode::QUICKCELL)
            {
                CHECK(design_gates(lyt, spec, params) == std::vector{expected});
            }
            else
            {
                CHECK_THROWS_AS(design_gates(lyt, spec, params), std::invalid_argument);
            }
        }
    }
    SECTION("Gate ordering rejects incompatible recipes and NaN scores")
    {
        design_gates_params params{.operational_params  = {.sim_params = simulation_parameters{2, -0.32}},
                                   .canvas              = {{10, 4, 0}, {10, 4, 0}},
                                   .post_design_process = {{.sensitivity = -1.0}}};
        const auto          spec = std::vector{create_xnor_tt()};
        CHECK_THROWS_AS(design_gates(lyt, spec, params), std::invalid_argument);
        params.post_design_process = {{.metric = gate_ordering_metric::CUSTOM}};
        CHECK_THROWS_AS(design_gates(lyt, spec, params), std::invalid_argument);
        params.post_design_process.front().custom_score = [](const layout&, const std::vector<result>&)
        { return std::numeric_limits<double>::quiet_NaN(); };
        CHECK_THROWS_AS(design_gates(lyt, spec, params), std::invalid_argument);

        params.post_design_process = {{}};
        params.design_mode         = design_gates_params::design_gates_mode::PRUNING_ONLY;
        CHECK_THROWS_AS(design_gates(lyt, spec, params), std::invalid_argument);
        params.design_mode                   = design_gates_params::design_gates_mode::EXHAUSTIVE;
        params.operational_params.sim_engine = engine::QUICKSIM;
        CHECK_THROWS_AS(design_gates(lyt, spec, params), std::invalid_argument);
    }
    SECTION("Occupied canvas sites are excluded from exhaustive combinations")
    {
        auto occupied_lyt = lyt;
        occupied_lyt.assign_sidb({10, 4, 0}, dot_tag::LOGIC);

        const auto params = design_gates_params{
            .operational_params =
                is_operational_params{.sim_params = simulation_parameters{2, -0.32}, .sim_engine = engine::QUICKEXACT},
            .design_mode            = design_gates_params::design_gates_mode::AUTOMATIC_EXHAUSTIVE_GATE_DESIGNER,
            .canvas                 = {{10, 4, 0}, {13, 4, 0}},
            .number_of_canvas_sidbs = 1,
            .termination_cond       = design_gates_params::termination_condition::ALL_COMBINATIONS_ENUMERATED};

        design_gates_stats stats{};
        const auto         found_gate_layouts =
            design_gates(occupied_lyt, std::vector<kitty::dynamic_truth_table>{create_xnor_tt()}, params, &stats);

        CHECK(stats.number_of_layouts == 3);
        REQUIRE(!found_gate_layouts.empty());

        for (std::size_t candidate_index = 0; candidate_index < found_gate_layouts.size(); ++candidate_index)
        {
            CAPTURE(candidate_index);
            const auto& gate = found_gate_layouts[candidate_index];
            CHECK(gate.num_dots() == occupied_lyt.num_dots() + 1);
        }
        // This canvas yields at most three candidates; use digest buckets if the case grows.
        for (std::size_t i = 0; i < found_gate_layouts.size(); ++i)
        {
            for (std::size_t j = i + 1; j < found_gate_layouts.size(); ++j)
            {
                CHECK(found_gate_layouts[i] != found_gate_layouts[j]);
            }
        }
    }
    SECTION("Random design samples only available canvas sites")
    {
        auto sparse_lyt = lyt;
        sparse_lyt.assign_defect({11, 4, 0}, defect{defect_type::DB, 0});
        sparse_lyt.assign_defect({12, 4, 0}, defect{defect_type::DB, 0});
        sparse_lyt.assign_defect({13, 4, 0}, defect{defect_type::DB, 0});

        const auto params = design_gates_params{
            .operational_params =
                is_operational_params{.sim_params = simulation_parameters{2, -0.32}, .sim_engine = engine::QUICKEXACT},
            .design_mode                    = design_gates_params::design_gates_mode::RANDOM,
            .canvas                         = {{10, 4, 0}, {13, 4, 0}},
            .number_of_canvas_sidbs         = 1,
            .maximal_random_design_attempts = 1};

        design_gates_stats stats{};
        const auto         found_gate_layouts =
            design_gates(sparse_lyt, std::vector<kitty::dynamic_truth_table>{create_xnor_tt()}, params, &stats);

        CHECK(stats.number_of_layouts == 1);
        REQUIRE(found_gate_layouts.size() == 1);
        CHECK(found_gate_layouts.front().get_dot_tag({10, 4, 0}) == dot_tag::LOGIC);
        CHECK(found_gate_layouts.front().defects() == sparse_lyt.defects());
    }
    SECTION("one SiDB in the canvas, terminate after first solution is found")
    {
        /** @brief Both physical simulation backends exercise the same singleton canvas. */
        const auto sim_engine = GENERATE(engine::QUICKEXACT, engine::QUICKSIM);
        CAPTURE(sim_engine);
        const auto params = design_gates_params{
            .operational_params =
                is_operational_params{.sim_params = simulation_parameters{2, -0.32}, .sim_engine = sim_engine},
            .design_mode            = design_gates_params::design_gates_mode::AUTOMATIC_EXHAUSTIVE_GATE_DESIGNER,
            .canvas                 = {{10, 4, 0}, {10, 4, 0}},
            .number_of_canvas_sidbs = 1,
            .termination_cond       = design_gates_params::termination_condition::AFTER_FIRST_SOLUTION};

        design_gates_stats stats{};

        const auto found_gate_layouts =
            design_gates(lyt, std::vector<kitty::dynamic_truth_table>{create_xnor_tt()}, params, &stats);

        REQUIRE(found_gate_layouts.size() == 1);
        CHECK(found_gate_layouts[0].num_dots() == 14);
        CHECK(found_gate_layouts[0].get_dot_tag({10, 4, 0}) == dot_tag::LOGIC);
        /** @brief Expected complete layout for the singleton canvas. */
        auto expected = lyt;
        expected.assign_sidb({10, 4, 0}, dot_tag::LOGIC);
        CHECK(found_gate_layouts.front() == expected);
        CHECK(stats.sim_engine == sim_engine);
    }
}

TEST_CASE("Use SiQAD's AND gate skeleton to generate all possible AND gates", "[design-sidb-gates]")
{
    layout lyt{};

    lyt.assign_sidb({0, 0, 1}, dot_tag::INPUT);
    lyt.assign_sidb({2, 1, 1}, dot_tag::INPUT);

    lyt.assign_sidb({20, 0, 1}, dot_tag::INPUT);
    lyt.assign_sidb({18, 1, 1}, dot_tag::INPUT);

    lyt.assign_sidb({4, 2, 1}, dot_tag::NORMAL);
    lyt.assign_sidb({6, 3, 1}, dot_tag::NORMAL);

    lyt.assign_sidb({14, 3, 1}, dot_tag::NORMAL);
    lyt.assign_sidb({16, 2, 1}, dot_tag::NORMAL);

    lyt.assign_sidb({10, 6, 0}, dot_tag::OUTPUT);
    lyt.assign_sidb({10, 7, 0}, dot_tag::OUTPUT);

    lyt.assign_sidb({10, 9, 1}, dot_tag::NORMAL);

    design_gates_params params{
        .operational_params =
            is_operational_params{
                .sim_params                = simulation_parameters{2, -0.28},
                .sim_engine                = engine::EXGS,
                .input_bdl_iterator_params = {.bdl_wire_params =
                                                  detect_bdl_wires_params{.threshold_bdl_interdistance = 2.0}}},
        .design_mode            = design_gates_params::design_gates_mode::AUTOMATIC_EXHAUSTIVE_GATE_DESIGNER,
        .canvas                 = {{4, 4, 0}, {14, 5, 1}},
        .number_of_canvas_sidbs = 1};

    SECTION("Exhaustive Generation")
    {
        const auto found_gate_layouts =
            design_gates(lyt, std::vector<kitty::dynamic_truth_table>{create_and_tt()}, params);
        CHECK(!found_gate_layouts.empty());
    }

    SECTION("Random Generation")
    {
        params.design_mode = design_gates_params::design_gates_mode::RANDOM;
        const auto found_gate_layouts =
            design_gates(lyt, std::vector<kitty::dynamic_truth_table>{create_and_tt()}, params);
        CHECK(!found_gate_layouts.empty());
    }

    SECTION("no canvas")
    {
        params.canvas                 = {{4, 4, 0}, {4, 4, 0}};
        params.number_of_canvas_sidbs = 0;
        params.design_mode            = design_gates_params::design_gates_mode::AUTOMATIC_EXHAUSTIVE_GATE_DESIGNER;
        const auto found_gate_layouts_exhaustive =
            design_gates(lyt, std::vector<kitty::dynamic_truth_table>{create_and_tt()}, params);
        REQUIRE(is_operational(lyt, std::vector{create_and_tt()}, params.operational_params).first ==
                operational_status::OPERATIONAL);
        CHECK(found_gate_layouts_exhaustive == std::vector{lyt});
        params.design_mode = design_gates_params::design_gates_mode::QUICKCELL;
        design_gates_stats stats{};
        const auto         found_gate_layouts_quickcell =
            design_gates(lyt, std::vector<kitty::dynamic_truth_table>{create_and_tt()}, params, &stats);
        CHECK(found_gate_layouts_quickcell == std::vector{lyt});
        CHECK(stats.number_of_layouts == 1);
        CHECK(stats.number_of_layouts_after_first_pruning == 1);
        CHECK(stats.number_of_layouts_after_second_pruning == 1);
        CHECK(stats.number_of_layouts_after_third_pruning == 1);
    }

    SECTION("canvas hits wires and defect lies inside the canvas")
    {
        params.canvas                 = {{4, 2, 0}, {14, 8, 1}};
        params.number_of_canvas_sidbs = 2;
        params.design_mode            = design_gates_params::design_gates_mode::QUICKCELL;
        params.termination_cond       = design_gates_params::termination_condition::ALL_COMBINATIONS_ENUMERATED;
        const auto baseline = design_gates(lyt, std::vector<kitty::dynamic_truth_table>{create_and_tt()}, params);
        CHECK(std::ranges::any_of(baseline, [](const auto& candidate)
                                  { return candidate.get_dot_tag({12, 8, 0}) == dot_tag::LOGIC; }));
        params.design_mode      = design_gates_params::design_gates_mode::AUTOMATIC_EXHAUSTIVE_GATE_DESIGNER;
        params.termination_cond = design_gates_params::termination_condition::AFTER_FIRST_SOLUTION;
        layout defect_layout{lyt};
        REQUIRE(defect_layout.get_dot_tag({12, 8, 0}) == dot_tag::EMPTY);
        defect_layout.assign_defect({12, 8, 0}, defect{defect_type::SINGLE_DIHYDRIDE, 0,
                                                       params.operational_params.sim_params.epsilon_r,
                                                       params.operational_params.sim_params.lambda_tf});

        const auto found_gate_layouts_exhaustive =
            design_gates(defect_layout, std::vector<kitty::dynamic_truth_table>{create_and_tt()}, params);
        CHECK(!found_gate_layouts_exhaustive.empty());
        params.design_mode = design_gates_params::design_gates_mode::QUICKCELL;
        const auto found_gate_layouts_quickcell =
            design_gates(defect_layout, std::vector<kitty::dynamic_truth_table>{create_and_tt()}, params);
        REQUIRE(!found_gate_layouts_quickcell.empty());
        for (std::size_t i = 0; i < found_gate_layouts_quickcell.size(); ++i)
        {
            CAPTURE(i);
            CHECK(found_gate_layouts_quickcell[i].defects() == defect_layout.defects());
            CHECK(found_gate_layouts_quickcell[i].get_dot_tag({12, 8, 0}) == dot_tag::EMPTY);
            CHECK(found_gate_layouts_quickcell[i].get_dot_tag({10, 6, 0}) == dot_tag::OUTPUT);
        }
    }
}

TEST_CASE("Use FO2 Bestagon gate without SiDB at {17, 11, 0} and generate original one", "[design-sidb-gates]")
{
    layout lyt{};

    lyt.assign_sidb({0, 0, 0}, dot_tag::INPUT);
    lyt.assign_sidb({2, 1, 0}, dot_tag::INPUT);

    lyt.assign_sidb({6, 2, 0}, dot_tag::NORMAL);
    lyt.assign_sidb({8, 3, 0}, dot_tag::NORMAL);
    lyt.assign_sidb({12, 4, 0}, dot_tag::NORMAL);
    lyt.assign_sidb({14, 5, 0}, dot_tag::NORMAL);
    lyt.assign_sidb({18, 6, 0}, dot_tag::NORMAL);
    lyt.assign_sidb({19, 7, 0}, dot_tag::NORMAL);

    // The canvas supplies the missing SiDB at {17, 11, 0}.
    lyt.assign_sidb({21, 11, 1}, dot_tag::LOGIC);
    lyt.assign_sidb({18, 13, 0}, dot_tag::LOGIC);

    lyt.assign_sidb({24, 15, 0}, dot_tag::NORMAL);
    lyt.assign_sidb({26, 16, 0}, dot_tag::NORMAL);

    lyt.assign_sidb({12, 16, 0}, dot_tag::NORMAL);
    lyt.assign_sidb({14, 15, 0}, dot_tag::NORMAL);

    lyt.assign_sidb({8, 17, 0}, dot_tag::OUTPUT);
    lyt.assign_sidb({6, 18, 0}, dot_tag::OUTPUT);

    lyt.assign_sidb({30, 17, 0}, dot_tag::OUTPUT);
    lyt.assign_sidb({32, 18, 0}, dot_tag::OUTPUT);

    lyt.assign_sidb({36, 19, 0}, dot_tag::NORMAL);
    lyt.assign_sidb({2, 19, 0}, dot_tag::NORMAL);

    SECTION("generate original FO2")
    {
        const design_gates_params params{
            .operational_params =
                is_operational_params{.sim_params = simulation_parameters{2, -0.32}, .sim_engine = engine::QUICKEXACT},
            .design_mode            = design_gates_params::design_gates_mode::AUTOMATIC_EXHAUSTIVE_GATE_DESIGNER,
            .canvas                 = {{17, 11, 0}, {17, 11, 0}},
            .number_of_canvas_sidbs = 1};

        CHECK(lyt.get_dot_tag({17, 11, 0}) == dot_tag::EMPTY);

        // generate gate by placing one SiDB
        const auto found_gate_layouts =
            design_gates(lyt, std::vector<kitty::dynamic_truth_table>{create_fan_out_tt()}, params);

        REQUIRE(found_gate_layouts.size() == 1);
        CHECK(found_gate_layouts[0].num_dots() == 21);
        CHECK(found_gate_layouts[0].get_dot_tag({17, 11, 0}) == dot_tag::LOGIC);
    }

#if (FICTION_ALGLIB_ENABLED)
    SECTION("replace the output perturbers by equivalent negatively charged defects")
    {
        design_gates_params params{
            .operational_params     = is_operational_params{.sim_params = simulation_parameters{2, -0.32},
                                                            .sim_engine = engine::CLUSTERCOMPLETE},
            .design_mode            = design_gates_params::design_gates_mode::AUTOMATIC_EXHAUSTIVE_GATE_DESIGNER,
            .canvas                 = {{17, 11, 0}, {17, 11, 0}},
            .number_of_canvas_sidbs = 1};

        layout defect_layout{lyt};
        defect_layout.assign_sidb({36, 19, 0}, dot_tag::EMPTY);
        defect_layout.assign_sidb({2, 19, 0}, dot_tag::EMPTY);
        CHECK(defect_layout.get_dot_tag({36, 19, 0}) == dot_tag::EMPTY);
        CHECK(defect_layout.get_dot_tag({2, 19, 0}) == dot_tag::EMPTY);

        defect_layout.assign_defect({36, 19, 0},
                                    defect{defect_type::DB, -1, params.operational_params.sim_params.epsilon_r,
                                           params.operational_params.sim_params.lambda_tf});
        defect_layout.assign_defect({2, 19, 0},
                                    defect{defect_type::DB, -1, params.operational_params.sim_params.epsilon_r,
                                           params.operational_params.sim_params.lambda_tf});

        const auto found_gate_layouts_exhaustive =
            design_gates(defect_layout, std::vector<kitty::dynamic_truth_table>{create_fan_out_tt()}, params);

        REQUIRE(found_gate_layouts_exhaustive.size() == 1);
        CHECK(found_gate_layouts_exhaustive[0].num_dots() == 19);
        CHECK(found_gate_layouts_exhaustive[0].get_dot_tag({17, 11, 0}) == dot_tag::LOGIC);

        params.design_mode = design_gates_params::design_gates_mode::QUICKCELL;

        const auto found_gate_layouts_quickcell =
            design_gates(defect_layout, std::vector<kitty::dynamic_truth_table>{create_fan_out_tt()}, params);
        REQUIRE(found_gate_layouts_quickcell.size() == 1);
        CHECK(found_gate_layouts_quickcell[0].num_dots() == 19);
        CHECK(found_gate_layouts_quickcell[0].get_dot_tag({17, 11, 0}) == dot_tag::LOGIC);
    }
#endif  // FICTION_ALGLIB_ENABLED
}

TEST_CASE("Design AND Bestagon shaped gate", "[design-sidb-gates]")
{
    const auto lyt = blueprints::two_input_one_output_bestagon_skeleton();

    SECTION("Random Generation")
    {
        const design_gates_params params{
            .operational_params =
                is_operational_params{.sim_params                = simulation_parameters{2, -0.32},
                                      .sim_engine                = engine::QUICKEXACT,
                                      .input_bdl_iterator_params = bdl_input_iterator_params{},
                                      .op_condition = is_operational_params::operational_condition::TOLERATE_KINKS},
            .design_mode            = design_gates_params::design_gates_mode::RANDOM,
            .canvas                 = {{14, 6, 0}, {24, 12, 0}},
            .number_of_canvas_sidbs = 3};

        const auto found_gate_layouts =
            design_gates(lyt, std::vector<kitty::dynamic_truth_table>{create_and_tt()}, params);
        REQUIRE(!found_gate_layouts.empty());
        for (std::size_t candidate_index = 0; candidate_index < found_gate_layouts.size(); ++candidate_index)
        {
            CAPTURE(candidate_index);
            const auto& gate = found_gate_layouts[candidate_index];
            CHECK(gate.num_dots() == lyt.num_dots() + 3);
        }
    }

    SECTION("Random generation attempt limit")
    {
        const design_gates_params params{
            .operational_params =
                is_operational_params{.sim_params = simulation_parameters{2, -0.32}, .sim_engine = engine::QUICKEXACT},
            .design_mode                    = design_gates_params::design_gates_mode::RANDOM,
            .canvas                         = {{14, 6, 0}, {24, 12, 0}},
            .number_of_canvas_sidbs         = 3,
            .maximal_random_design_attempts = 0};

        CHECK(design_gates(lyt, std::vector<kitty::dynamic_truth_table>{create_and_tt()}, params).empty());
    }

    SECTION("Random and QuickCell with defects")
    {
        layout defect_layout{lyt};

        design_gates_params params{
            .operational_params =
                is_operational_params{.sim_params                = simulation_parameters{2, -0.32},
                                      .sim_engine                = engine::QUICKEXACT,
                                      .input_bdl_iterator_params = bdl_input_iterator_params{},
                                      .op_condition = is_operational_params::operational_condition::REJECT_KINKS},
            .design_mode            = design_gates_params::design_gates_mode::RANDOM,
            .canvas                 = {{18, 8, 1}, {22, 12, 0}},
            .number_of_canvas_sidbs = 2};

        defect_layout.assign_defect({14, 10, 0},
                                    defect{defect_type::DB, -1, params.operational_params.sim_params.epsilon_r,
                                           params.operational_params.sim_params.lambda_tf});

        const auto found_gate_layouts =
            design_gates(defect_layout, std::vector<kitty::dynamic_truth_table>{create_and_tt()}, params);
        REQUIRE(!found_gate_layouts.empty());
        for (std::size_t candidate_index = 0; candidate_index < found_gate_layouts.size(); ++candidate_index)
        {
            CAPTURE(candidate_index);
            const auto& gate = found_gate_layouts[candidate_index];
            CHECK(gate.defects() == defect_layout.defects());
            CHECK(gate.num_dots() == lyt.num_dots() + 2);
            CHECK(gate.is_empty_site({14, 10, 0}));
        }

        params.design_mode = design_gates_params::design_gates_mode::QUICKCELL;
        const auto found_gate_layouts_quickcell =
            design_gates(defect_layout, std::vector<kitty::dynamic_truth_table>{create_and_tt()}, params);
        REQUIRE(!found_gate_layouts_quickcell.empty());
        for (std::size_t candidate_index = 0; candidate_index < found_gate_layouts_quickcell.size(); ++candidate_index)
        {
            CAPTURE(candidate_index);
            const auto& gate = found_gate_layouts_quickcell[candidate_index];
            CHECK(gate.defects() == defect_layout.defects());
            CHECK(gate.num_dots() == lyt.num_dots() + 2);
            CHECK(gate.is_empty_site({14, 10, 0}));
        }
    }

    SECTION("Random design with defect blocking canvas SiDB placement")
    {
        layout defect_layout{lyt};

        const design_gates_params params{
            .operational_params =
                is_operational_params{.sim_params                = simulation_parameters{2, -0.32},
                                      .sim_engine                = engine::QUICKEXACT,
                                      .input_bdl_iterator_params = bdl_input_iterator_params{},
                                      .op_condition = is_operational_params::operational_condition::REJECT_KINKS},
            .design_mode            = design_gates_params::design_gates_mode::RANDOM,
            .canvas                 = {{14, 10, 0}, {14, 10, 0}},
            .number_of_canvas_sidbs = 1};

        defect_layout.assign_defect({14, 10, 0},
                                    defect{defect_type::DB, -1, params.operational_params.sim_params.epsilon_r,
                                           params.operational_params.sim_params.lambda_tf});

        const auto found_gate_layouts =
            design_gates(defect_layout, std::vector<kitty::dynamic_truth_table>{create_and_tt()}, params);
        REQUIRE(found_gate_layouts.empty());
    }
}

TEST_CASE("Design NOR Bestagon shaped gate on H-Si 111", "[design-sidb-gates]")
{
    auto lyt = blueprints::and_gate_111();

    // delete canvas SiDBs
    for (const auto& c : lyt.dots_with_tag(dot_tag::LOGIC))
    {
        lyt.assign_sidb(c, dot_tag::EMPTY);
    }

    SECTION("Random Generation")
    {
        const design_gates_params params{
            .operational_params =
                is_operational_params{.sim_params = simulation_parameters{2, -0.32}, .sim_engine = engine::QUICKEXACT},
            .design_mode            = design_gates_params::design_gates_mode::RANDOM,
            .canvas                 = {{10, 11, 0}, {14, 15, 0}},
            .number_of_canvas_sidbs = 3};

        const auto found_gate_layouts =
            design_gates(lyt, std::vector<kitty::dynamic_truth_table>{create_nor_tt()}, params);
        REQUIRE(!found_gate_layouts.empty());
        for (std::size_t candidate_index = 0; candidate_index < found_gate_layouts.size(); ++candidate_index)
        {
            CAPTURE(candidate_index);
            const auto& gate = found_gate_layouts[candidate_index];
            CHECK(gate.num_dots() == lyt.num_dots() + 3);
        }
    }

    SECTION("Exhaustive Generation, allowing kinks")
    {
        design_gates_params params{
            .operational_params =
                is_operational_params{.sim_params = simulation_parameters{2, -0.32}, .sim_engine = engine::QUICKEXACT},
            .design_mode            = design_gates_params::design_gates_mode::AUTOMATIC_EXHAUSTIVE_GATE_DESIGNER,
            .canvas                 = {{10, 13, 0}, {14, 17, 0}},
            .number_of_canvas_sidbs = 3,
            .termination_cond       = design_gates_params::termination_condition::ALL_COMBINATIONS_ENUMERATED};
// to save runtime in the CI, this test is only run in RELEASE mode
#ifdef NDEBUG
        SECTION("all design")
        {
            const auto found_gate_layouts =
                design_gates(lyt, std::vector<kitty::dynamic_truth_table>{create_nor_tt()}, params);
            REQUIRE(found_gate_layouts.size() == 14);
            for (std::size_t candidate_index = 0; candidate_index < found_gate_layouts.size(); ++candidate_index)
            {
                CAPTURE(candidate_index);
                const auto& gate = found_gate_layouts[candidate_index];
                CHECK(gate.num_dots() == lyt.num_dots() + 3);
            }
        }
#endif

        SECTION("terminate after first solution is found")
        {
            params.termination_cond = design_gates_params::termination_condition::AFTER_FIRST_SOLUTION;
            const auto found_gate_layouts =
                design_gates(lyt, std::vector<kitty::dynamic_truth_table>{create_nor_tt()}, params);
            REQUIRE(!found_gate_layouts.empty());
            for (std::size_t candidate_index = 0; candidate_index < found_gate_layouts.size(); ++candidate_index)
            {
                CAPTURE(candidate_index);
                const auto& gate = found_gate_layouts[candidate_index];
                CHECK(gate.num_dots() == lyt.num_dots() + 3);
            }
        }
    }

// to save runtime in the CI, this test is only run in RELEASE mode
#ifdef NDEBUG
    SECTION("Exhaustive Generation, forbidding kinks")
    {
        const design_gates_params params{
            .operational_params =
                is_operational_params{.sim_params                = simulation_parameters{2, -0.32},
                                      .sim_engine                = engine::QUICKEXACT,
                                      .input_bdl_iterator_params = bdl_input_iterator_params{},
                                      .op_condition = is_operational_params::operational_condition::REJECT_KINKS},
            .design_mode            = design_gates_params::design_gates_mode::AUTOMATIC_EXHAUSTIVE_GATE_DESIGNER,
            .canvas                 = {{10, 13, 0}, {15, 17, 0}},
            .number_of_canvas_sidbs = 3,
            .termination_cond       = design_gates_params::termination_condition::ALL_COMBINATIONS_ENUMERATED};

        const auto found_gate_layouts =
            design_gates(lyt, std::vector<kitty::dynamic_truth_table>{create_nor_tt()}, params);
        REQUIRE(found_gate_layouts.size() == 3);
        for (std::size_t candidate_index = 0; candidate_index < found_gate_layouts.size(); ++candidate_index)
        {
            CAPTURE(candidate_index);
            const auto& gate = found_gate_layouts[candidate_index];
            CHECK(gate.num_dots() == lyt.num_dots() + 3);
        }
    }
#endif

    SECTION("Exhaustive Generation, QuickCell")
    {
        const design_gates_params params{
            .operational_params     = is_operational_params{.sim_params                = simulation_parameters{2, -0.32},
                                                            .sim_engine                = engine::QUICKEXACT,
                                                            .input_bdl_iterator_params = bdl_input_iterator_params{}},
            .design_mode            = design_gates_params::design_gates_mode::QUICKCELL,
            .canvas                 = {{10, 13, 0}, {15, 17, 0}},
            .number_of_canvas_sidbs = 3,
            .termination_cond       = design_gates_params::termination_condition::ALL_COMBINATIONS_ENUMERATED};

        const auto found_gate_layouts =
            design_gates(lyt, std::vector<kitty::dynamic_truth_table>{create_nor_tt()}, params);
        REQUIRE(found_gate_layouts.size() == 3);
        for (std::size_t candidate_index = 0; candidate_index < found_gate_layouts.size(); ++candidate_index)
        {
            CAPTURE(candidate_index);
            const auto& gate = found_gate_layouts[candidate_index];
            CHECK(gate.num_dots() == lyt.num_dots() + 3);
        }
    }
    SECTION("Stop after first gate design is finished, QuickCell")
    {
        const design_gates_params params{
            .operational_params     = is_operational_params{.sim_params                = simulation_parameters{2, -0.32},
                                                            .sim_engine                = engine::QUICKEXACT,
                                                            .input_bdl_iterator_params = bdl_input_iterator_params{}},
            .design_mode            = design_gates_params::design_gates_mode::QUICKCELL,
            .canvas                 = {{8, 13, 0}, {17, 17, 0}},
            .number_of_canvas_sidbs = 3,
            .termination_cond       = design_gates_params::termination_condition::AFTER_FIRST_SOLUTION};

        const auto found_gate_layouts =
            design_gates(lyt, std::vector<kitty::dynamic_truth_table>{create_nor_tt()}, params);
        REQUIRE(!found_gate_layouts.empty());
        for (std::size_t candidate_index = 0; candidate_index < found_gate_layouts.size(); ++candidate_index)
        {
            CAPTURE(candidate_index);
            const auto& gate = found_gate_layouts[candidate_index];
            CHECK(gate.num_dots() == lyt.num_dots() + 3);
        }
    }
}

TEST_CASE("Design hexagonal CX gate with pruning only", "[design-sidb-gates]")
{
    const auto lyt = blueprints::two_input_two_output_bestagon_skeleton();

    const design_gates_params params{
        .operational_params     = is_operational_params{.sim_params                = simulation_parameters{2, -0.32},
                                                        .sim_engine                = engine::QUICKEXACT,
                                                        .input_bdl_iterator_params = bdl_input_iterator_params{}},
        .design_mode            = design_gates_params::design_gates_mode::PRUNING_ONLY,
        .canvas                 = {{16, 8, 0}, {22, 14, 0}},
        .number_of_canvas_sidbs = 3};

    design_gates_stats stats{};
    const auto         found_gate_layouts =
        design_gates(lyt, std::vector<kitty::dynamic_truth_table>{create_crossing_wire_tt()}, params, &stats);
    REQUIRE(found_gate_layouts.size() == 3);
    CHECK(stats.number_of_layouts_after_third_pruning == found_gate_layouts.size());
    for (std::size_t candidate_index = 0; candidate_index < found_gate_layouts.size(); ++candidate_index)
    {
        CAPTURE(candidate_index);
        const auto& gate = found_gate_layouts[candidate_index];
        CHECK(gate.num_dots() == lyt.num_dots() + 3);
    }
}

// to save runtime in the CI, this test is only run in RELEASE mode
#ifdef NDEBUG
TEST_CASE("Design Bestagon shaped CX gate with QuickCell", "[design-sidb-gates]")
{
    const auto lyt = blueprints::two_input_two_output_bestagon_skeleton();

    SECTION("Exhaustive Generation, QuickCell")
    {
        const design_gates_params params{
            .operational_params     = is_operational_params{.sim_params                = simulation_parameters{2, -0.32},
                                                            .sim_engine                = engine::QUICKEXACT,
                                                            .input_bdl_iterator_params = bdl_input_iterator_params{}},
            .design_mode            = design_gates_params::design_gates_mode::QUICKCELL,
            .canvas                 = {{16, 8, 0}, {22, 14, 0}},
            .number_of_canvas_sidbs = 3,
            .termination_cond       = design_gates_params::termination_condition::ALL_COMBINATIONS_ENUMERATED};

        const auto found_gate_layouts =
            design_gates(lyt, std::vector<kitty::dynamic_truth_table>{create_crossing_wire_tt()}, params);
        REQUIRE(found_gate_layouts.size() == 3);
        for (std::size_t candidate_index = 0; candidate_index < found_gate_layouts.size(); ++candidate_index)
        {
            CAPTURE(candidate_index);
            const auto& gate = found_gate_layouts[candidate_index];
            CHECK(gate.num_dots() == lyt.num_dots() + 3);
        }
    }
}

TEST_CASE("Design Bestagon shaped CX gate with QuickCell (flipped)", "[design-sidb-gates]")
{
    const auto lyt = blueprints::two_input_two_output_bestagon_skeleton_input_down_output_up();

    SECTION("Exhaustive Generation, QuickCell")
    {
        const design_gates_params params{
            .operational_params     = is_operational_params{.sim_params                = simulation_parameters{2, -0.32},
                                                            .sim_engine                = engine::QUICKEXACT,
                                                            .input_bdl_iterator_params = bdl_input_iterator_params{}},
            .design_mode            = design_gates_params::design_gates_mode::QUICKCELL,
            .canvas                 = {{16, 7, 0}, {22, 15, 0}},
            .number_of_canvas_sidbs = 3,
            .termination_cond       = design_gates_params::termination_condition::ALL_COMBINATIONS_ENUMERATED};

        const auto found_gate_layouts = design_gates(lyt, create_crossing_wire_tt(), params);
        REQUIRE(found_gate_layouts.size() == 3);
        for (std::size_t candidate_index = 0; candidate_index < found_gate_layouts.size(); ++candidate_index)
        {
            CAPTURE(candidate_index);
            const auto& gate = found_gate_layouts[candidate_index];
            CHECK(gate.num_dots() == lyt.num_dots() + 3);
        }
    }
}

TEST_CASE("Design AND gate with input left and output top-right with QuickCell (flipped)", "[design-sidb-gates]")
{
    const auto lyt = blueprints::two_input_left_one_output_right_top_skeleton();

    SECTION("Exhaustive Generation, QuickCell")
    {
        const design_gates_params params{
            .operational_params =
                is_operational_params{.sim_params                = simulation_parameters{2, -0.32},
                                      .sim_engine                = engine::QUICKEXACT,
                                      .input_bdl_iterator_params = bdl_input_iterator_params{},
                                      .op_condition = is_operational_params::operational_condition::REJECT_KINKS},
            .design_mode            = design_gates_params::design_gates_mode::QUICKCELL,
            .canvas                 = {{17, 5, 0}, {24, 8, 0}},
            .number_of_canvas_sidbs = 3,
            .termination_cond       = design_gates_params::termination_condition::ALL_COMBINATIONS_ENUMERATED};

        const auto found_gate_layouts =
            design_gates(lyt, std::vector<kitty::dynamic_truth_table>{create_and_tt()}, params);
        REQUIRE(found_gate_layouts.size() == 234);
        const auto& first_gate = found_gate_layouts.front();
        CHECK(is_operational(first_gate, std::vector<kitty::dynamic_truth_table>{create_and_tt()},
                             params.operational_params)
                  .first == operational_status::OPERATIONAL);
    }
}

#endif

TEST_CASE("Gate design propagates worker simulation errors", "[design-sidb-gates]")
{
    auto lyt = blueprints::two_input_one_output_skeleton_west_west();
    lyt.assign_defect({100, 100}, defect{defect_type::DB, -1});
    const design_gates_params params{
        .operational_params     = {.sim_params = simulation_parameters{2}, .sim_engine = engine::QUICKSIM},
        .design_mode            = design_gates_params::design_gates_mode::AUTOMATIC_EXHAUSTIVE_GATE_DESIGNER,
        .canvas                 = {{27, 6, 0}, {27, 6, 0}},
        .number_of_canvas_sidbs = 1};
    CHECK_THROWS_AS(design_gates(lyt, std::vector<kitty::dynamic_truth_table>{create_and_tt()}, params),
                    std::invalid_argument);
}

TEST_CASE("Random gate design bounds work without enumerating canvas layouts", "[design-sidb-gates]")
{
    auto                lyt = blueprints::two_input_one_output_bestagon_skeleton();
    design_gates_params params{.design_mode                    = design_gates_params::design_gates_mode::RANDOM,
                               .canvas                         = {{0, 0, 0}, {49, 0, 0}},
                               .number_of_canvas_sidbs         = 25,
                               .maximal_random_design_attempts = 0};
    design_gates_stats  stats{};

    CHECK(design_gates(lyt, std::vector<kitty::dynamic_truth_table>{create_and_tt()}, params, &stats).empty());
    CHECK(stats.number_of_layouts == 30'957'699'535'776ULL);

    params.canvas                 = {{0, 0, 0}, {67, 0, 0}};
    params.number_of_canvas_sidbs = 34;
    CHECK(design_gates(lyt, std::vector<kitty::dynamic_truth_table>{create_and_tt()}, params, &stats).empty());
    CHECK(stats.number_of_layouts == 7'007'092'303'604'022'630ULL);

    params.canvas                 = {{100, 100, 0}, {103, 100, 0}};
    params.number_of_canvas_sidbs = 2;
    lyt.assign_sidb({100, 100, 0}, dot_tag::LOGIC);
    lyt.assign_defect({101, 100, 0}, defect{defect_type::DB, -1, 5.6, 5.0});
    CHECK(design_gates(lyt, std::vector<kitty::dynamic_truth_table>{create_and_tt()}, params, &stats).empty());
    CHECK(stats.number_of_layouts == 1);

    params.number_of_canvas_sidbs         = 3;
    params.maximal_random_design_attempts = 1;
    CHECK(design_gates(lyt, std::vector<kitty::dynamic_truth_table>{create_and_tt()}, params, &stats).empty());
    CHECK(stats.number_of_layouts == 0);
}

TEST_CASE("Gate design reports progress", "[design-sidb-gates]")
{
    const auto lyt = blueprints::two_input_one_output_skeleton_west_west();

    progress_recorder rec{};

    design_gates_params params{
        .operational_params =
            is_operational_params{.sim_params                = simulation_parameters{2, -0.31},
                                  .sim_engine                = engine::QUICKEXACT,
                                  .input_bdl_iterator_params = bdl_input_iterator_params{},
                                  .op_condition = is_operational_params::operational_condition::REJECT_KINKS},
        .canvas                 = {{27, 6, 0}, {30, 8, 0}},
        .number_of_canvas_sidbs = 3,
        .termination_cond       = design_gates_params::termination_condition::ALL_COMBINATIONS_ENUMERATED,
        .on_progress            = rec.callback()};

    SECTION("QuickCell")
    {
        params.design_mode = design_gates_params::design_gates_mode::QUICKCELL;

        const auto found_gate_layouts =
            design_gates(lyt, std::vector<kitty::dynamic_truth_table>{create_and_tt()}, params);

        CHECK(found_gate_layouts.size() == 10);

        // every canvas layout is pruned, and every survivor is simulated
        CHECK(rec.is_consistent("pruning"));
        CHECK(rec.final_count("pruning") == 1140);
        CHECK(rec.is_consistent("candidates"));
        CHECK(rec.final_count("candidates") == 11);
    }

    SECTION("Automatic Exhaustive Gate Designer")
    {
        params.design_mode = design_gates_params::design_gates_mode::AUTOMATIC_EXHAUSTIVE_GATE_DESIGNER;

        const auto found_gate_layouts =
            design_gates(lyt, std::vector<kitty::dynamic_truth_table>{create_and_tt()}, params);

        CHECK(found_gate_layouts.size() == 10);

        CHECK(rec.is_consistent("canvas layouts"));
        CHECK(rec.final_count("canvas layouts") == 1140);
    }

    SECTION("Random")
    {
        params.design_mode      = design_gates_params::design_gates_mode::RANDOM;
        params.termination_cond = design_gates_params::termination_condition::AFTER_FIRST_SOLUTION;

        const auto found_gate_layouts =
            design_gates(lyt, std::vector<kitty::dynamic_truth_table>{create_and_tt()}, params);

        CHECK(!found_gate_layouts.empty());

        // the number of attempts is unknown in advance
        CHECK(rec.is_consistent("attempts"));
        CHECK(rec.final_count("attempts") > 0);
    }
}
