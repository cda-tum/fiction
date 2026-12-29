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
 * @brief Defect clearance over the sites evaluated in a defect influence domain.
 * @author Jan Drewniok (Drewniok)
 * @author Marcel Walter (marcelwa)
 */

#pragma once

#include "fiction/technology/sidb/lattice.hpp"
#include "fiction/technology/sidb/layout.hpp"
#include "fiction/technology/sidb/simulation/defects/defect_influence.hpp"

#include <limits>

namespace fiction::sidb::simulation::defects
{

/**
 * The farthest influential site in the supplied domain and its distance to the closest SiDB.
 */
struct defect_clearance
{
    /**
     * A farthest influential site in the domain, or a default-constructed site if none was found.
     */
    lattice_site defect_position{};
    /**
     * Its distance to the closest SiDB (unit: nm).
     */
    double defect_clearance_distance{};
};

/**
 * Computes the largest distance from an influential defect site in the supplied domain to its nearest SiDB.
 * Unvisited sites may still influence the layout. To check every site in a scanning area, use
 * `defect_influence_grid_search` with a step size of one.
 *
 * @param lyt The layout.
 * @param defect_inf_domain The defect influence domain of `lyt`.
 * @return The defect clearance, with a distance of zero if the domain contains no influential sites.
 */
[[nodiscard]] inline defect_clearance
calculate_defect_clearance(const layout& lyt, const defect_influence_domain& defect_inf_domain) noexcept
{
    const auto& lat = lyt.get_lattice();

    double       max_distance          = 0;
    lattice_site max_distance_position = {};

    defect_inf_domain.for_each(
        [&](const auto& defect_pos, const auto& val)
        {
            if (std::get<0>(val) == defect_influence_status::NON_INFLUENTIAL)
            {
                return;
            }

            auto min_distance = std::numeric_limits<double>::infinity();

            lyt.foreach_dot(
                [&](const auto& c)
                {
                    if (const auto d = lat.nm_distance(c, defect_pos); d < min_distance)
                    {
                        min_distance = d;
                    }
                });

            if (min_distance > max_distance)
            {
                max_distance          = min_distance;
                max_distance_position = defect_pos;
            }
        });

    return defect_clearance{.defect_position = max_distance_position, .defect_clearance_distance = max_distance};
}

}  // namespace fiction::sidb::simulation::defects
