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
 * @brief Checks graph coloring and routing through an installed fiction package.
 */

#include <fiction/layouts/clocking_scheme.hpp>
#include <fiction/layouts/gate_layout.hpp>
#include <fiction/physical_design/color_routing.hpp>
#include <fiction/physical_design/routing_utils.hpp>
#include <fiction/utils/graph/graph_coloring.hpp>

#include <cstddef>
#include <cstdint>

#include <undirected_graph.h>
#include <undirected_pair.h>

using namespace fiction;
using namespace fiction::layouts;
using namespace fiction::physical_design;
using namespace fiction::utils::graph;

/**
 * @brief Color a triangle and route a connection through an intermediate tile.
 * @return Zero if all adjacent vertices differ in color and the wire connects the endpoints.
 */
int main()
{
    undirected_graph<std::size_t, uint8_t, undirected_pair<std::size_t>, uint8_t> triangle{};
    for (std::size_t i = 0; i < 3; ++i)
    {
        triangle.insert_vertex(i, {});
    }
    for (std::size_t i = 0; i < 3; ++i)
    {
        triangle.insert_edge(i, (i + 1) % 3, {});
    }

    const auto colors = determine_vertex_coloring(triangle, {.engine = graph_coloring_engine::DSATUR});
    if (colors.size() != 3 || colors.at(0) == colors.at(1) || colors.at(1) == colors.at(2) ||
        colors.at(2) == colors.at(0))
    {
        return 1;
    }

    cartesian_gate_layout layout{{3, 1}, clocking::twoddwave()};
    const auto            input  = layout.create_pi("input", {0, 0});
    const auto            output = layout.create_buf(input, {2, 0});
    layout.disconnect({output, 0});
    if (!color_routing(layout, {{.source = {0, 0}, .target = {2, 0}, .input_index = 0}},
                       {.engine = graph_coloring_engine::DSATUR}))
    {
        return 2;
    }
    const auto wire = layout.source({output, 0});
    return wire && layout.source({*wire, 0}) == input ? 0 : 3;
}
