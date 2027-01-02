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
 * @brief Tests for `fiction/physical_design/color_routing.hpp`.
 * @author Marcel Walter (marcelwa)
 */

#include <catch2/catch_message.hpp>
#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>

#include "utils/allocation_failure.hpp"
#include "utils/blueprints/layout_blueprints.hpp"
#include "utils/equivalence_checking_utils.hpp"

#include <fiction/layouts/arrangement.hpp>
#include <fiction/layouts/clocking_scheme.hpp>
#include <fiction/layouts/gate_layout.hpp>
#include <fiction/layouts/layout_base.hpp>
#include <fiction/physical_design/color_routing.hpp>
#include <fiction/physical_design/routing_utils.hpp>
#include <fiction/utils/graph/graph_coloring.hpp>

#include <algorithm>
#include <cstddef>
#include <new>
#include <optional>
#include <stdexcept>
#include <vector>

using namespace fiction;
using namespace fiction::layouts;
using namespace fiction::physical_design;
using namespace fiction::test;
using namespace fiction::utils::graph;

TEST_CASE("Color routing validates endpoints before changing the layout", "[color-routing]")
{
    /** @brief Layout whose existing connection must survive failed routing. */
    cartesian_gate_layout layout{{2, 2}, clocking::twoddwave()};
    /** @brief Existing input and buffer. */
    const auto input = layout.create_pi("input", {0, 0});
    /** @brief Existing connected buffer. */
    const auto output = layout.create_buf(input, {1, 1});
    /** @brief Objective with an out-of-extent source. */
    const std::vector<routing_objective> objectives{{.source = {2, 0}, .target = {1, 1}, .input_index = 0}};
    /** @brief Path limit for each contract check. */
    color_routing_params params{};
    CHECK_THROWS_AS(color_routing(layout, objectives, params), std::invalid_argument);
    params.path_limit = 1;
    CHECK_THROWS_AS(color_routing(layout, objectives, params), std::invalid_argument);
    params.path_limit = 0;
    /** @brief Statistics count every objective when no routing is applied. */
    color_routing_stats stats{};
    CHECK_FALSE(color_routing(layout, objectives, params, &stats));
    CHECK(stats.number_of_unsatisfied_objectives == objectives.size());
    CHECK(layout.source({output, 0}) == input);
    CHECK(layout.num_wires() == 1);
    CHECK(layout.get_tile(output) == layout_base::coordinate{1, 1});
}

TEST_CASE("Color routing rejects TabuCol before changing the layout", "[color-routing]")
{
    /** @brief Partial routing must not bypass unsupported-engine validation. */
    const auto partial = GENERATE(false, true);
    CAPTURE(partial);
    /** @brief Layout whose existing connection must survive the rejected engine. */
    cartesian_gate_layout layout{{2, 2}, clocking::twoddwave()};
    /** @brief Existing input. */
    const auto input = layout.create_pi("input", {0, 0});
    /** @brief Existing connected buffer. */
    const auto output = layout.create_buf(input, {1, 1});
    /** @brief Valid routing objective. */
    const std::vector<routing_objective> objectives{{.source = {0, 0}, .target = {1, 1}, .input_index = 0}};

    CHECK_THROWS_AS(color_routing(layout, objectives,
                                  {.conduct_partial_routing = partial, .engine = graph_coloring_engine::TABUCOL}),
                    std::invalid_argument);
    CHECK(layout.source({output, 0}) == input);
    CHECK(layout.num_wires() == 1);
    CHECK(layout.get_tile(output) == layout_base::coordinate{1, 1});
}

/**
 * @brief Requires routing success before checking functional equivalence.
 * @tparam Spec Specification layout type.
 * @tparam Impl Implementation layout type.
 * @param spec Specification layout.
 * @param impl Layout to route.
 * @param objectives Connections to route.
 * @param ps Routing parameters.
 */
template <typename Spec, typename Impl>
void check_color_routing(const Spec& spec, Impl& impl, const std::vector<routing_objective>& objectives,
                         color_routing_params ps = {})
{
    const auto success = color_routing(impl, objectives, ps);

    REQUIRE(success);

    check_eq(spec, impl);
}

TEST_CASE("Simple wire connection", "[color-routing]")
{
    auto spec_layout = blueprints::straight_wire_gate_layout<cartesian_gate_layout>();
    auto impl_layout = blueprints::straight_wire_gate_layout<cartesian_gate_layout>();

    const auto objectives = extract_routing_objectives(impl_layout);

    // remove the wire routing from the implementation
    clear_routing(impl_layout);

    /** @brief Independent graph-coloring backend. */
    const auto engine = GENERATE(graph_coloring_engine::MCS, graph_coloring_engine::SAT);
    CAPTURE(engine);
    const color_routing_params ps{.engine = engine};
    check_color_routing(spec_layout, impl_layout, objectives, ps);
}

TEST_CASE("Color routing preserves destination input indices", "[color-routing]")
{
    cartesian_gate_layout layout{{2, 2}, clocking::twoddwave()};
    const auto            a    = layout.create_pi("a", {0, 1});
    const auto            b    = layout.create_pi("b", {1, 0});
    const auto            gate = layout.create_lt(a, b, {1, 1});
    layout.disconnect({gate, 0});
    layout.disconnect({gate, 1});
    const std::vector<routing_objective> objectives{{.source = {1, 0}, .target = {1, 1}, .input_index = 1},
                                                    {.source = {0, 1}, .target = {1, 1}, .input_index = 0}};

    REQUIRE(color_routing(layout, objectives));
    CHECK(layout.source({gate, 0}) == a);
    CHECK(layout.source({gate, 1}) == b);
}

TEST_CASE("Only one routing objective can claim a destination input", "[color-routing]")
{
    /** @brief Both exact and heuristic coloring must respect port capacity. */
    const auto engine = GENERATE(graph_coloring_engine::MCS, graph_coloring_engine::SAT);
    /** @brief Partial mode may keep one driver. */
    const auto partial = GENERATE(false, true);
    /** @brief Two adjacent sources can each reach the gate directly. */
    cartesian_gate_layout layout{{2, 2}, clocking::twoddwave()};
    const auto            a    = layout.create_pi("a", {0, 1});
    const auto            b    = layout.create_pi("b", {1, 0});
    const auto            gate = layout.create_lt(a, b, {1, 1});
    layout.disconnect({gate, 0});
    layout.disconnect({gate, 1});
    /** @brief Competing drivers in either order, including identical requests. */
    const auto first  = GENERATE_COPY(a, b);
    const auto second = GENERATE_COPY(a, b);
    CAPTURE(engine, partial, first, second);
    const std::vector<routing_objective> objectives{{.source = layout.get_tile(first), .target = {1, 1}},
                                                    {.source = layout.get_tile(second), .target = {1, 1}}};
    color_routing_stats                  stats{};

    CHECK(color_routing(layout, objectives, {.conduct_partial_routing = partial, .engine = engine}, &stats) == partial);
    CHECK(stats.number_of_unsatisfied_objectives == (partial ? 1u : 2u));
    CHECK_FALSE(layout.source({gate, 1}).has_value());
    const auto driver = layout.source({gate, 0});
    if (partial)
    {
        CHECK((driver == first || driver == second));
    }
    else
    {
        CHECK_FALSE(driver.has_value());
    }
}

TEST_CASE("Color routing connects repeated sources to distinct inputs", "[color-routing]")
{
    cartesian_gate_layout layout{{2, 2}, clocking::twoddwave()};
    const auto            a          = layout.create_pi("a", {0, 0});
    const auto            gate       = layout.create_lt(a, a, {1, 1});
    const auto            objectives = extract_routing_objectives(layout);
    clear_routing(layout);

    /** @brief Crossing mode for this independent route. */
    const auto crossings = GENERATE(false, true);
    CAPTURE(crossings);
    const color_routing_params ps{.crossings = crossings};

    REQUIRE(color_routing(layout, objectives, ps));
    const auto first_source  = layout.source({gate, 0});
    const auto second_source = layout.source({gate, 1});
    REQUIRE(first_source.has_value());
    REQUIRE(second_source.has_value());
    CHECK(first_source != second_source);
    /** @brief Routed object on the first gate input. */
    const auto first_wire = *first_source;  // NOLINT(bugprone-unchecked-optional-access): REQUIRE passed.
    /** @brief Routed object on the second gate input. */
    const auto second_wire = *second_source;  // NOLINT(bugprone-unchecked-optional-access): REQUIRE passed.
    CHECK(layout.source({first_wire, 0}) == a);
    CHECK(layout.source({second_wire, 0}) == a);
}

TEST_CASE("Two paths wire connections", "[color-routing]")
{
    auto spec_layout = blueprints::unbalanced_and_layout<cartesian_gate_layout>();
    auto impl_layout = blueprints::unbalanced_and_layout<cartesian_gate_layout>();

    const auto objectives = extract_routing_objectives(impl_layout);

    // remove the wire routing from the implementation
    clear_routing(impl_layout);

    /** @brief Independent graph-coloring backend. */
    const auto engine = GENERATE(graph_coloring_engine::MCS, graph_coloring_engine::SAT);
    CAPTURE(engine);
    const color_routing_params ps{.engine = engine};
    check_color_routing(spec_layout, impl_layout, objectives, ps);
}

TEST_CASE("Three paths wire connections", "[color-routing]")
{
    auto spec_layout = blueprints::three_wire_paths_gate_layout<cartesian_gate_layout>();
    auto impl_layout = blueprints::three_wire_paths_gate_layout<cartesian_gate_layout>();

    const auto objectives = extract_routing_objectives(impl_layout);

    // remove the wire routing from the implementation
    clear_routing(impl_layout);

    /** @brief Independent graph-coloring backend. */
    const auto engine = GENERATE(graph_coloring_engine::MCS, graph_coloring_engine::SAT);
    CAPTURE(engine);
    const color_routing_params ps{.engine = engine};
    check_color_routing(spec_layout, impl_layout, objectives, ps);
}

TEST_CASE("Direct gate connections", "[color-routing]")
{
    auto spec_layout = blueprints::xor_maj_gate_layout<cartesian_gate_layout>();
    auto impl_layout = blueprints::xor_maj_gate_layout<cartesian_gate_layout>();

    const auto objectives = extract_routing_objectives(impl_layout);

    // remove the wire routing from the implementation
    clear_routing(impl_layout);

    /** @brief Independent graph-coloring backend. */
    const auto engine = GENERATE(graph_coloring_engine::MCS, graph_coloring_engine::SAT);
    CAPTURE(engine);
    const color_routing_params ps{.engine = engine};
    check_color_routing(spec_layout, impl_layout, objectives, ps);
}

TEST_CASE("Partial routing", "[color-routing]")
{
    auto spec_layout = blueprints::use_and_gate_layout<cartesian_gate_layout>();
    auto impl_layout = blueprints::use_and_gate_layout<cartesian_gate_layout>();

    auto objectives = extract_routing_objectives(impl_layout);
    objectives.push_back({.source = {0, 3}, .target = {3, 0}});  // additional unsatisfiable objective

    // remove the wire routing from the implementation
    clear_routing(impl_layout);

    /** @brief Independent graph-coloring backend. */
    const auto engine = GENERATE(graph_coloring_engine::MCS, graph_coloring_engine::SAT);
    CAPTURE(engine);
    const color_routing_params ps{.conduct_partial_routing = true, .engine = engine};
    check_color_routing(spec_layout, impl_layout, objectives, ps);
}

TEST_CASE("Routing with crossings", "[color-routing]")
{
    auto spec_layout = blueprints::crossing_layout<cartesian_gate_layout>();
    auto impl_layout = blueprints::crossing_layout<cartesian_gate_layout>();

    auto objectives = extract_routing_objectives(impl_layout);

    // remove the wire routing from the implementation
    clear_routing(impl_layout);

    SECTION("Without path limit")
    {
        color_routing_params ps{.crossings = true};
        SECTION("MCS")
        {
            ps.engine = graph_coloring_engine::MCS;
            check_color_routing(spec_layout, impl_layout, objectives, ps);
        }
        SECTION("SAT")
        {
            ps.engine = graph_coloring_engine::SAT;
            check_color_routing(spec_layout, impl_layout, objectives, ps);
        }
    }
    SECTION("With path limit")
    {
        color_routing_params ps{.crossings = true, .path_limit = 2};

        SECTION("MCS")
        {
            ps.engine = graph_coloring_engine::MCS;
            check_color_routing(spec_layout, impl_layout, objectives, ps);
        }
        SECTION("SAT")
        {
            ps.engine = graph_coloring_engine::SAT;
            check_color_routing(spec_layout, impl_layout, objectives, ps);
        }
    }
}

TEST_CASE("Color routing uses only available crossing layers", "[color-routing]")
{
    /** @brief Exercise exact and heuristic coloring, with and without partial routing. */
    const auto engine  = GENERATE(graph_coloring_engine::MCS, graph_coloring_engine::SAT);
    const auto partial = GENERATE(false, true);
    CAPTURE(engine, partial);
    cartesian_gate_layout                layout{{3, 3, 2}, clocking::twoddwave()};
    const auto                           west  = layout.create_pi("west", {0, 1});
    const auto                           north = layout.create_pi("north", {1, 0});
    const auto                           east  = layout.create_po("east", {2, 1});
    const auto                           south = layout.create_po("south", {1, 2});
    const std::vector<routing_objective> objectives{{.source = {0, 1}, .target = {2, 1}},
                                                    {.source = {1, 0}, .target = {1, 2}}};
    /** @brief Only the free second layer permits both routes. */
    bool available = false;
    SECTION("single layer")
    {
        layout.resize({3, 3});
    }
    SECTION("occupied crossing")
    {
        layout.create_buf({1, 1, 1});
    }
    SECTION("obstructed crossing")
    {
        layout.obstruct_coordinate({1, 1, 1});
    }
    SECTION("neither path may enter the crossing layer")
    {
        layout.obstruct_connection({0, 1}, {1, 1, 1});
        layout.obstruct_connection({1, 0}, {1, 1, 1});
    }
    SECTION("free crossing")
    {
        available = true;
    }
    const auto                 initial_size = layout.size();
    color_routing_stats        stats{};
    const color_routing_params params{.conduct_partial_routing = partial, .crossings = true, .engine = engine};
    CHECK(color_routing(layout, objectives, params, &stats) == (available || partial));
    const auto routed = available ? 2u : static_cast<unsigned>(partial);
    CHECK(stats.number_of_unsatisfied_objectives == objectives.size() - routed);
    CHECK(layout.size() == initial_size + routed);
    const auto horizontal = layout.source({east, 0});
    const auto vertical   = layout.source({south, 0});
    CHECK((horizontal ? 1u : 0u) + (vertical ? 1u : 0u) == routed);
    if (horizontal)
    {
        CHECK(layout.source({*horizontal, 0}) == west);
    }
    if (vertical)
    {
        CHECK(layout.source({*vertical, 0}) == north);
    }
}

TEST_CASE("Three paths cannot share two crossing layers", "[color-routing]")
{
    const auto engine  = GENERATE(graph_coloring_engine::MCS, graph_coloring_engine::SAT);
    const auto partial = GENERATE(false, true);
    CAPTURE(engine, partial);
    /** @brief The center is the only phase-one tile between three pairs of neighbors. */
    hexagonal_gate_layout layout{arrangement::ODD_ROW, {3, 3, 2}, clocking::open()};
    layout.assign_clock_number({1, 1}, 1);
    const std::vector<routing_objective> objectives{{.source = {0, 1}, .target = {2, 1}},
                                                    {.source = {1, 0}, .target = {2, 2}},
                                                    {.source = {2, 0}, .target = {1, 2}}};
    for (const auto& objective : objectives)
    {
        layout.assign_clock_number(objective.source, 0);
        layout.assign_clock_number(objective.target, 2);
        layout.create_pi("", objective.source);
        layout.create_po("", objective.target);
    }

    const auto                 initial_size = layout.size();
    color_routing_stats        stats{};
    const color_routing_params params{.conduct_partial_routing = partial, .crossings = true, .engine = engine};
    CHECK(color_routing(layout, objectives, params, &stats) == partial);
    const auto expected = partial ? 2u : 0u;
    CHECK(stats.number_of_unsatisfied_objectives == objectives.size() - expected);
    CHECK(layout.size() == initial_size + expected);
    std::size_t connected = 0;
    for (const auto& objective : objectives)
    {
        if (const auto target = layout.find_object(objective.target); !target)
        {
            FAIL("Color routing removed a destination");
        }
        else if (const auto wire = layout.source({*target, 0}))
        {
            ++connected;
            CHECK(layout.source({*wire, 0}) == layout.find_object(objective.source));
        }
    }
    CHECK(connected == expected);
}

TEST_CASE("Color routing rejects an empty source before placing wires", "[color-routing]")
{
    cartesian_gate_layout                layout{{3, 1}, clocking::twoddwave()};
    const auto                           output = layout.create_po("output", {2, 0});
    const std::vector<routing_objective> objectives{{.source = {0, 0}, .target = {2, 0}}};
    CHECK_THROWS_AS(color_routing(layout, objectives), std::invalid_argument);
    CHECK_FALSE(layout.source({output, 0}));
    CHECK(layout.num_wires() == 0);
}

TEST_CASE("Color routing can avoid a crossing when only one layer is available", "[color-routing]")
{
    /** @brief The route to the corner can pass below the vertical connection instead of crossing it. */
    cartesian_gate_layout layout{{4, 4}, clocking::twoddwave()};
    layout.create_pi("west", {0, 1});
    layout.create_pi("north", {1, 0});
    layout.create_po("corner", {3, 3});
    layout.create_po("south", {1, 2});
    const std::vector<routing_objective> objectives{{.source = {0, 1}, .target = {3, 3}},
                                                    {.source = {1, 0}, .target = {1, 2}}};

    REQUIRE(color_routing(layout, objectives, {.crossings = true}));
    CHECK(layout.num_crossings() == 0);
    CHECK(std::ranges::is_permutation(extract_routing_objectives(layout), objectives));
}

TEST_CASE("Color routing validates selected inputs before connecting any of them", "[color-routing]")
{
    /** @brief Two disjoint paths. One targets a nonexistent port. */
    cartesian_gate_layout layout{{3, 2}, clocking::twoddwave()};
    layout.create_pi("a", {0, 0});
    layout.create_pi("b", {0, 1});
    const auto                           x = layout.create_po("x", {2, 0});
    const auto                           y = layout.create_po("y", {2, 1});
    const std::vector<routing_objective> objectives{{.source = {0, 0}, .target = {2, 0}},
                                                    {.source = {0, 1}, .target = {2, 1}, .input_index = 1}};
    CHECK_THROWS_AS(color_routing(layout, objectives), std::out_of_range);
    CHECK_FALSE(layout.source({x, 0}));
    CHECK_FALSE(layout.source({y, 0}));
    CHECK(layout.num_wires() == 0);
}

TEST_CASE("A failed color routing batch restores replaced and disconnected inputs", "[color-routing]")
{
    require_allocation_failure_support();
    /** @brief The first route replaces an existing driver. The other routes connect empty inputs. */
    cartesian_gate_layout original{{3, 3}, clocking::twoddwave()};
    const auto            a = original.create_pi("a", {0, 0});
    original.create_pi("b", {0, 1});
    original.create_pi("c", {0, 2});
    const auto x = original.create_po(a, "x", {2, 0});
    const auto y = original.create_po("y", {2, 1});
    const auto z = original.create_po("z", {2, 2});
    /** @brief Inject failures only during route application, independently of graph coloring allocations. */
    const std::vector<physical_design::detail::planned_route> routes{
        {{{0, 0}, {1, 0}, {2, 0}}, {.object = x, .index = 0}, a},
        {{{0, 1}, {1, 1}, {2, 1}}, {.object = y, .index = 0}, std::nullopt},
        {{{0, 2}, {1, 2}, {2, 2}}, {.object = z, .index = 0}, std::nullopt}};
    for (std::size_t failure{};; ++failure)
    {
        REQUIRE(failure < ALLOCATION_FAILURE_ATTEMPT_LIMIT);
        auto layout = original;
        try
        {
            allocation_budget = failure;
            physical_design::detail::apply_routes(layout, routes);
            allocation_budget.reset();
            CHECK(layout.num_wires() == 3);
            break;
        }
        catch (const std::bad_alloc&)
        {
            allocation_budget.reset();
            CHECK(layout.num_wires() == 0);
            CHECK(layout.source({x, 0}) == a);
            CHECK_FALSE(layout.source({y, 0}));
            CHECK_FALSE(layout.source({z, 0}));
        }
        catch (...)
        {
            allocation_budget.reset();
            throw;
        }
    }
}

TEST_CASE("Routing failure", "[color-routing]")
{
    cartesian_gate_layout layout{{4, 5, 2}, clocking::twoddwave()};

    const auto x1 = layout.create_pi("x1", {0, 1});
    const auto x2 = layout.create_pi("x2", {1, 0});

    layout.create_pi("x3", {0, 2});
    layout.create_and(x1, x2, {1, 3});

    const std::vector<routing_objective> objectives{{.source = {0, 1}, .target = {1, 3}, .input_index = 0},
                                                    {.source = {1, 0}, .target = {1, 3}, .input_index = 1}};

    SECTION("MCS")
    {
        const color_routing_params ps{.crossings = true, .engine = graph_coloring_engine::MCS};
        // routing should fail
        CHECK_FALSE(color_routing(layout, objectives, ps));
    }
    SECTION("SAT")
    {
        const color_routing_params ps{.crossings = true, .engine = graph_coloring_engine::SAT};
        // routing should fail
        CHECK_FALSE(color_routing(layout, objectives, ps));
    }
}

TEST_CASE("Routing failure 2", "[color-routing]")
{
    cartesian_gate_layout layout{{4, 5, 2}, clocking::twoddwave()};

    const auto x1 = layout.create_pi("x1", {0, 1});
    const auto x2 = layout.create_pi("x2", {1, 0});

    layout.create_pi("x3", {0, 3});
    layout.create_and(x1, x2, {1, 3});

    const std::vector<routing_objective> objectives{{.source = {0, 1}, .target = {1, 3}, .input_index = 0},
                                                    {.source = {1, 0}, .target = {1, 3}, .input_index = 1}};

    SECTION("MCS")
    {
        const color_routing_params ps{.crossings = true, .engine = graph_coloring_engine::MCS};
        // routing should fail
        CHECK_FALSE(color_routing(layout, objectives, ps));
    }
    SECTION("SAT")
    {
        const color_routing_params ps{.crossings = true, .engine = graph_coloring_engine::SAT};
        // routing should fail
        CHECK_FALSE(color_routing(layout, objectives, ps));
    }
}

TEST_CASE("Routing failure 3", "[color-routing]")
{
    cartesian_gate_layout layout{{3, 5, 2}, clocking::twoddwave()};

    const auto x1 = layout.create_pi("x1", {0, 0});
    const auto w1 = layout.create_buf(x1, {0, 1});
    const auto x2 = layout.create_pi("x2", {1, 0});
    const auto w2 = layout.create_buf(x2, {1, 1});
    const auto a1 = layout.create_and(w1, w2, {2, 1});

    SECTION("Wires without connections")
    {
        color_routing_params ps{.crossings = true};
        layout.disconnect({a1, 0});
        layout.disconnect({a1, 1});

        const std::vector<routing_objective> objectives{{.source = {0, 1}, .target = {2, 1}, .input_index = 0},
                                                        {.source = {1, 1}, .target = {2, 1}, .input_index = 1}};

        SECTION("k = 3")
        {
            ps.path_limit = 3;
            CHECK_FALSE(color_routing(layout, objectives, ps));
        }
        SECTION("no path limit")
        {
            CHECK_FALSE(color_routing(layout, objectives, ps));
        }
    }
    SECTION("Goal node behind wire crossing")
    {
        color_routing_params ps{.crossings = true};
        layout.disconnect({a1, 0});

        const std::vector<routing_objective> objectives{{.source = {0, 1}, .target = {2, 1}, .input_index = 0},
                                                        {.source = {1, 1}, .target = {2, 1}, .input_index = 1}};

        SECTION("k = 3")
        {
            ps.path_limit = 3;
            CHECK_FALSE(color_routing(layout, objectives, ps));
        }
        SECTION("no path limit")
        {
            CHECK_FALSE(color_routing(layout, objectives, ps));
        }
    }
}
