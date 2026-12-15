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
 * @brief Benchmarks operational assessment and gate design on Bestagon gates.
 * @author Willem Lambooy (wlambooy)
 */

#include <catch2/benchmark/catch_benchmark.hpp>
#include <catch2/catch_test_macros.hpp>

#include "../utils/blueprints/layout_blueprints.hpp"

#include <fiction/synthesis/truth_tables.hpp>
#include <fiction/technology/sidb/generators/design_gates.hpp>
#include <fiction/technology/sidb/simulation/engine.hpp>
#include <fiction/technology/sidb/simulation/logic/is_operational.hpp>

using namespace fiction;
using namespace fiction::sidb;
using namespace fiction::sidb::generators;
using namespace fiction::sidb::model;
using namespace fiction::sidb::simulation;
using namespace fiction::sidb::simulation::logic;
using namespace fiction::synthesis;

namespace
{

/**
 * @brief Compare the cost of checking a gate with retaining the simulations used to check it.
 * @param sim_engine Engine used in both measurements.
 */
void benchmark_assessment(const engine sim_engine)
{
    for (const bool half_adder : {true, false})
    {
        DYNAMIC_SECTION((half_adder ? "Bestagon half adder" : "Bestagon crossing"))
        {
            const auto            gate = half_adder ? blueprints::bestagon_ha() : blueprints::bestagon_crossing();
            const auto            spec = half_adder ? create_half_adder_tt() : create_crossing_wire_tt();
            is_operational_params params{.sim_params = simulation_parameters{2, -0.32}, .sim_engine = sim_engine};
            const auto [status, calls] = is_operational(gate, spec, params);
            REQUIRE(status == operational_status::OPERATIONAL);
            BENCHMARK("Status and simulator count")
            {
                return is_operational(gate, spec, params);
            };
            params.simulation_results_retention =
                is_operational_params::simulation_results_mode::KEEP_SIMULATION_RESULTS;
            const auto assessment = assess_operationality(gate, spec, params);
            REQUIRE(assessment.status == status);
            REQUIRE(assessment.simulator_invocations == calls);
            REQUIRE((assessment.assessment_per_input &&
                     assessment.assessment_per_input->size() == spec.front().num_bits()));
            BENCHMARK("Detailed assessment with retained simulations")
            {
                return assess_operationality(gate, spec, params);
            };
        }
    }
}

/**
 * @brief Measure a complete QuickCell search with the original three-dot Bestagon design canvas.
 * @param sim_engine Engine used to check surviving candidates.
 */
void benchmark_design(const engine sim_engine)
{
    const auto                skeleton = blueprints::two_input_two_output_bestagon_skeleton();
    const design_gates_params params{
        .operational_params     = {.sim_params = simulation_parameters{2, -0.32}, .sim_engine = sim_engine},
        .design_mode            = design_gates_params::design_gates_mode::QUICKCELL,
        .canvas                 = {{16, 8, 0}, {22, 14, 0}},
        .number_of_canvas_sidbs = 3,
        .termination_cond       = design_gates_params::termination_condition::ALL_COMBINATIONS_ENUMERATED};
    BENCHMARK("Bestagon half adder")
    {
        return design_gates(skeleton, create_half_adder_tt(), params);
    };
    BENCHMARK("Bestagon crossing")
    {
        return design_gates(skeleton, create_crossing_wire_tt(), params);
    };
}

}  // namespace

TEST_CASE("QuickExact operational assessments", "[benchmark][assessment]")
{
    benchmark_assessment(engine::QUICKEXACT);
}

TEST_CASE("QuickCell design with QuickExact", "[benchmark][quickcell]")
{
    benchmark_design(engine::QUICKEXACT);
}

#if (FICTION_ALGLIB_ENABLED)
TEST_CASE("ClusterComplete operational assessments", "[benchmark][assessment][clustercomplete]")
{
    benchmark_assessment(engine::CLUSTERCOMPLETE);
}

TEST_CASE("QuickCell design with ClusterComplete", "[benchmark][quickcell][clustercomplete]")
{
    benchmark_design(engine::CLUSTERCOMPLETE);
}
#endif  // FICTION_ALGLIB_ENABLED
