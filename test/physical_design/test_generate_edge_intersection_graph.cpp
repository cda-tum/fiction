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
 * @brief Tests for `fiction/physical_design/generate_edge_intersection_graph.hpp`.
 * @author Marcel Walter (marcelwa)
 */

#include <catch2/catch_message.hpp>
#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers.hpp>
#include <catch2/matchers/catch_matchers_range_equals.hpp>

#include <fiction/layouts/clocking_scheme.hpp>
#include <fiction/layouts/gate_layout.hpp>
#include <fiction/layouts/layout_base.hpp>
#include <fiction/physical_design/generate_edge_intersection_graph.hpp>
#include <fiction/physical_design/routing_utils.hpp>

#include <cstddef>
#include <cstdint>
#include <map>
#include <optional>
#include <stdexcept>
#include <vector>

using namespace fiction;
using namespace fiction::layouts;
using namespace fiction::physical_design;

TEST_CASE("EPG on 2x2 layouts", "[generate-edge-intersection-graph]")
{
    generate_edge_intersection_graph_stats st{};

    SECTION("2DDWave")
    {
        const cartesian_gate_layout layout{{2, 2}, clocking::twoddwave()};

        SECTION("Disjoint paths")
        {
            // (0,0) --> (0,1), (1,0) --> (1,1)
            const std::vector<routing_objective> objectives{{.source = {0, 0}, .target = {0, 1}},
                                                            {.source = {1, 0}, .target = {1, 1}}};

            const auto graph = generate_edge_intersection_graph(layout, objectives, {}, &st);

            CHECK(st.number_of_unroutable_objectives == 0);
            CHECK(st.cliques.size() == 2);

            CHECK(graph.size_vertices() == 2);
            CHECK(graph.size_edges() == 0);

            CHECK(graph.at_vertex(0) == layout_coordinate_path{{{0, 0}, {0, 1}}});
            CHECK(graph.at_vertex(1) == layout_coordinate_path{{{1, 0}, {1, 1}}});
        }
        SECTION("Non-disjoint paths")
        {
            // (0,0) --> (1,1), (1,0) --> (1,1)
            const std::vector<routing_objective> objectives{{.source = {0, 0}, .target = {1, 1}},
                                                            {.source = {1, 0}, .target = {1, 1}}};

            const auto graph = generate_edge_intersection_graph(layout, objectives, {}, &st);

            CHECK(st.number_of_unroutable_objectives == 0);
            CHECK(st.cliques.size() == 2);

            CHECK(graph.size_vertices() == 3);
            CHECK(graph.size_edges() == 2);

            /** @brief The same routes with the one-step objective enumerated first. */
            const auto reordered = generate_edge_intersection_graph(layout, {objectives.back(), objectives.front()});
            CHECK(reordered.size_edges() == graph.size_edges());
        }
        SECTION("Unsatisfiable objective")
        {
            // (0,0) --> (1,1), (1,1) --> (0,0)
            const std::vector<routing_objective> objectives{{.source = {0, 0}, .target = {1, 1}},
                                                            {.source = {1, 1}, .target = {0, 0}}};

            const auto graph = generate_edge_intersection_graph(layout, objectives, {}, &st);

            CHECK(st.number_of_unroutable_objectives == 1);
            CHECK(st.cliques.size() == 1);

            CHECK(graph.size_vertices() == 2);
            CHECK(graph.size_edges() == 1);
        }
    }
    SECTION("USE")
    {
        cartesian_gate_layout layout{{2, 2}, clocking::use()};

        SECTION("Disjoint paths")
        {
            // (0,0) --> (1,0), (1,1) --> (0,1)
            const std::vector<routing_objective> objectives{{.source = {0, 0}, .target = {1, 0}},
                                                            {.source = {1, 1}, .target = {0, 1}}};

            const auto graph = generate_edge_intersection_graph(layout, objectives, {}, &st);

            CHECK(st.number_of_unroutable_objectives == 0);
            CHECK(st.cliques.size() == 2);

            CHECK(graph.size_vertices() == 2);
            CHECK(graph.size_edges() == 0);

            CHECK(graph.at_vertex(0) == layout_coordinate_path{{{0, 0}, {1, 0}}});
            CHECK(graph.at_vertex(1) == layout_coordinate_path{{{1, 1}, {0, 1}}});
        }
        SECTION("Non-disjoint paths")
        {
            // (0,0) --> (0,1), (1,0) --> (1,1)
            const std::vector<routing_objective> objectives{{.source = {0, 0}, .target = {0, 1}},
                                                            {.source = {1, 0}, .target = {1, 1}}};

            const auto graph = generate_edge_intersection_graph(layout, objectives, {}, &st);

            CHECK(st.number_of_unroutable_objectives == 0);
            CHECK(st.cliques.size() == 2);

            CHECK(graph.size_vertices() == 2);
            CHECK(graph.size_edges() == 1);
        }
        SECTION("Unsatisfiable objective")
        {
            layout.resize({1, 3});
            // (0,2) --> (0,0), (0,0) --> (0,2)
            const std::vector<routing_objective> objectives{{.source = {0, 2}, .target = {0, 0}},
                                                            {.source = {0, 0}, .target = {0, 2}}};

            const auto graph = generate_edge_intersection_graph(layout, objectives, {}, &st);

            CHECK(st.number_of_unroutable_objectives == 1);
            CHECK(st.cliques.size() == 1);

            CHECK(graph.size_vertices() == 1);
            CHECK(graph.size_edges() == 0);
        }
    }
}

TEST_CASE("EPG on 3x3 layouts", "[generate-edge-intersection-graph]")
{
    generate_edge_intersection_graph_stats st{};

    SECTION("2DDWave")
    {
        const cartesian_gate_layout layout{{3, 3}, clocking::twoddwave()};

        SECTION("(0,1) to (2,1) and (1,0) to (1,2)")
        {
            const std::vector<routing_objective> objectives{{.source = {0, 1}, .target = {2, 1}},
                                                            {.source = {1, 0}, .target = {1, 2}}};

            SECTION("without crossings")
            {
                // disable crossings
                const generate_edge_intersection_graph_params ps{.crossings = false};

                const auto graph = generate_edge_intersection_graph(layout, objectives, ps, &st);

                REQUIRE(st.cliques.size() == 2);
                CHECK(st.cliques.front().size() == 1);
                CHECK(st.cliques.back().size() == 1);

                CHECK(graph.size_vertices() == 2);  // 2 valid paths == 2 vertices
                CHECK(graph.size_edges() == 1);     // paths are mutual exclusive
            }
            SECTION("with crossings")
            {
                // enable crossings
                const generate_edge_intersection_graph_params ps{.crossings = true};

                const auto graph = generate_edge_intersection_graph(layout, objectives, ps, &st);

                REQUIRE(st.cliques.size() == 2);
                CHECK(st.cliques.front().size() == 1);
                CHECK(st.cliques.back().size() == 1);

                CHECK(graph.size_vertices() == 2);  // 2 valid paths == 2 vertices
                CHECK(graph.size_edges() == 0);     // paths are NOT mutual exclusive due to crossings
            }
        }
    }
}

TEST_CASE("EPG on 4x4 layouts", "[generate-edge-intersection-graph]")
{
    generate_edge_intersection_graph_stats st{};

    SECTION("2DDWave")
    {
        const cartesian_gate_layout layout{{4, 4}, clocking::twoddwave()};

        SECTION("(0,0) to (3,3) without obstruction")
        {
            const std::vector<routing_objective> objectives{{.source = {0, 0}, .target = {3, 3}}};

            const auto graph = generate_edge_intersection_graph(layout, objectives, {}, &st);

            CHECK(st.number_of_unroutable_objectives == 0);
            REQUIRE(st.cliques.size() == 1);
            CHECK(st.cliques.front().size() == 20);

            CHECK(graph.size_vertices() == 20);  // 20 valid paths == 20 vertices
            CHECK(graph.size_edges() == 190);    // a complete graph has (n(n-1))/2 edges
        }
    }
    SECTION("USE")
    {
        const cartesian_gate_layout layout{{4, 4}, clocking::use()};

        SECTION("(0,0) to (3,3) without obstruction")
        {
            const std::vector<routing_objective> objectives{{.source = {0, 0}, .target = {3, 3}}};

            const auto graph = generate_edge_intersection_graph(layout, objectives, {}, &st);

            CHECK(st.number_of_unroutable_objectives == 0);
            REQUIRE(st.cliques.size() == 1);
            CHECK(st.cliques.front().size() == 4);

            CHECK(graph.size_vertices() == 4);  // 4 valid paths == 4 vertices
            CHECK(graph.size_edges() == 6);     // a complete graph has (n(n-1))/2 edges
        }
    }
}

TEST_CASE("EPG on 4x4 layouts with obstruction", "[generate-edge-intersection-graph]")
{
    generate_edge_intersection_graph_stats st{};

    SECTION("2DDWave")
    {
        cartesian_gate_layout layout{{4, 4}, clocking::twoddwave()};

        SECTION("(0,0) to (3,3) with obstruction")  // 19 valid paths
        {
            // create a PI as obstruction
            layout.create_pi("obstruction", {3, 0});  // blocks 1 path

            const std::vector<routing_objective> objectives{{.source = {0, 0}, .target = {3, 3}}};

            const auto graph = generate_edge_intersection_graph(layout, objectives, {}, &st);

            CHECK(st.number_of_unroutable_objectives == 0);
            REQUIRE(st.cliques.size() == 1);
            CHECK(st.cliques.front().size() == 19);

            CHECK(graph.size_vertices() == 19);  // 19 valid paths == 19 vertices
            CHECK(graph.size_edges() == 171);    // a complete graph has (n(n-1))/2 edges
        }
    }
    SECTION("USE")
    {
        cartesian_gate_layout layout{{4, 4}, clocking::use()};

        SECTION("(0,0) to (3,3) with obstruction")  // 1 valid path
        {
            // create a PI as obstruction
            layout.create_pi("obstruction", {3, 0});  // blocks 3 paths

            const std::vector<routing_objective> objectives{{.source = {0, 0}, .target = {3, 3}}};

            const auto graph = generate_edge_intersection_graph(layout, objectives, {}, &st);

            CHECK(st.number_of_unroutable_objectives == 0);
            REQUIRE(st.cliques.size() == 1);
            CHECK(st.cliques.front().size() == 1);

            CHECK(graph.size_vertices() == 1);  // 1 valid paths == 1 vertex
            CHECK(graph.size_edges() == 0);     // a complete graph has (n(n-1))/2 edges
        }
    }
}

TEST_CASE("Intersection graph connects only conflicting routes", "[generate-edge-intersection-graph]")
{
    const cartesian_gate_layout                   layout{{4, 4}, clocking::twoddwave()};
    const std::vector<routing_objective>          objectives{{.source = {0, 1}, .target = {2, 1}},
                                                             {.source = {1, 0}, .target = {1, 2}},
                                                             {.source = {0, 3}, .target = {1, 3}}};
    const auto                                    graph = generate_edge_intersection_graph(layout, objectives);
    const layout_coordinate_path                  horizontal{{{0, 1}, {1, 1}, {2, 1}}};
    const layout_coordinate_path                  vertical{{{1, 0}, {1, 1}, {1, 2}}};
    const layout_coordinate_path                  disjoint{{{0, 3}, {1, 3}}};
    std::map<layout_coordinate_path, std::size_t> vertices{};
    for (auto it = graph.begin_vertices(); it != graph.end_vertices(); ++it)
    {
        vertices.emplace(it->second, it->first);
    }
    REQUIRE(graph.size_vertices() == 3);
    REQUIRE(vertices.size() == 3);
    REQUIRE(vertices.contains(horizontal));
    REQUIRE(vertices.contains(vertical));
    REQUIRE(vertices.contains(disjoint));
    const auto connected = [&](const auto& first, const auto& second)
    {
        return graph.find_edge(edge_intersection_graph::make_edge_id(vertices.at(first), vertices.at(second))) !=
               graph.end_edges();
    };
    CHECK(connected(horizontal, vertical));
    CHECK_FALSE(connected(horizontal, disjoint));
    CHECK_FALSE(connected(vertical, disjoint));
    CHECK(graph.size_edges() == 1);
}

TEST_CASE("Limited paths retain interior conflicts", "[generate-edge-intersection-graph]")
{
    const cartesian_gate_layout          layout{{3, 3, 2}, clocking::twoddwave()};
    const std::vector<routing_objective> objectives{{.source = {0, 1}, .target = {2, 1}},
                                                    {.source = {1, 0}, .target = {1, 2}}};
    for (const auto limit : {1u, 2u})
    {
        CAPTURE(limit);
        const auto graph = generate_edge_intersection_graph(layout, objectives, {.path_limit = limit});
        CHECK(graph.size_vertices() == 2);
        CHECK(graph.size_edges() == 1);
    }
}

TEST_CASE("Candidate labels retain their routing objective", "[generate-edge-intersection-graph]")
{
    /** @brief Clocked geometry for routing-objective label checks. */
    const cartesian_gate_layout layout{{2, 2}, clocking::twoddwave()};
    /** @brief Routing objectives with two routable pairs and one unroutable pair. */
    const std::vector<routing_objective> objectives{{.source = {0, 0}, .target = {1, 1}},
                                                    {.source = {1, 1}, .target = {0, 0}},
                                                    {.source = {0, 0}, .target = {0, 1}}};
    /** @brief Whether this run limits path enumeration. */
    for (const auto limited : {false, true})
    {
        CAPTURE(limited);
        /** @brief Enumeration options for the current graph run. */
        const generate_edge_intersection_graph_params params{.path_limit =
                                                                 limited ? std::optional<uint32_t>{2u} : std::nullopt};
        /** @brief Graph statistics used to verify objective labels. */
        generate_edge_intersection_graph_stats st{};
        /** @brief Intersection graph for the current enumeration mode. */
        const auto graph = generate_edge_intersection_graph(layout, objectives, params, &st);
        CHECK(graph.size_vertices() == 3);
        CHECK(st.number_of_unroutable_objectives == 1);
        REQUIRE(st.cliques.size() == 2);
        CHECK(st.cliques[0].size() == 2);
        CHECK(st.cliques[1].size() == 1);
        CHECK_THAT(st.objective_indices, Catch::Matchers::UnorderedRangeEquals(std::vector<std::size_t>{0, 0, 2}));
        /** @brief Graph vertex IDs belonging to one routing objective. */
        for (const auto& clique : st.cliques)
        {
            /** @brief Vertex ID whose objective association is checked. */
            for (const auto id : clique)
            {
                /** @brief Routing objective associated with the current graph vertex. */
                const auto& objective = objectives.at(st.objective_indices.at(id));
                CHECK(graph.at_vertex(id).source() == objective.source);
                CHECK(graph.at_vertex(id).target() == objective.target);
            }
        }
    }
}

TEST_CASE("Intersection graph endpoint validation respects the path limit", "[generate-edge-intersection-graph]")
{
    /** @brief Clocked geometry for endpoint validation. */
    const cartesian_gate_layout layout{{2, 2}, clocking::twoddwave()};
    /** @brief Routing objective with an out-of-bounds target. */
    const std::vector<routing_objective> objectives{{.source = {0, 0}, .target = {2, 0}}};
    CHECK_THROWS_AS(generate_edge_intersection_graph(layout, objectives), std::invalid_argument);
    CHECK_THROWS_AS(generate_edge_intersection_graph(layout, objectives, {.path_limit = 1}), std::invalid_argument);
    /** @brief Statistics for the zero-limit graph. */
    generate_edge_intersection_graph_stats st{};
    /** @brief Empty graph returned without endpoint validation. */
    const auto graph = generate_edge_intersection_graph(layout, objectives, {.path_limit = 0}, &st);
    CHECK(graph.size_vertices() == 0);
    CHECK(graph.size_edges() == 0);
    CHECK(st.number_of_unroutable_objectives == 1);
    CHECK(st.num_vertices == 0);
    CHECK(st.num_edges == 0);
    CHECK(st.cliques.empty());
    CHECK(st.objective_indices.empty());
}
