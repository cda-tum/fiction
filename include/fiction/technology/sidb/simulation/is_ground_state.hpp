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
 * @brief Checks a heuristic simulation result against an exact one.
 * @author Jan Drewniok (Drewniok)
 * @author Marcel Walter (marcelwa)
 */

#pragma once

#include "fiction/technology/sidb/charge_distribution.hpp"
#include "fiction/technology/sidb/simulation/result.hpp"

#include <algorithm>
#include <vector>

namespace fiction::sidb::simulation
{

namespace detail
{

/**
 * Compares a heuristic result with the distinct ground states of its reference simulation.
 *
 * @param heuristic_results Result of a heuristic simulation of the reference layout.
 * @param exact Distinct reference ground states.
 * @return `true` iff the heuristic found the same nonempty set of ground states.
 */
[[nodiscard]] inline bool matches_ground_states(const result&                           heuristic_results,
                                                const std::vector<charge_distribution>& exact) noexcept
{
    if (exact.empty())
    {
        return false;
    }

    const auto heuristic = heuristic_results.groundstates();

    if (exact.size() != heuristic.size())
    {
        return false;
    }

    return std::ranges::all_of(
        exact, [&heuristic](const auto& e)
        { return std::ranges::any_of(heuristic, [&e](const auto& h) { return h.same_charge_states(e); }); });
}

}  // namespace detail

/**
 * Whether a heuristic simulation found every ground state an exact simulation found: the two results have the same
 * number of ground states and every exact ground state appears among the heuristic ones.
 *
 * @param heuristic_results Result of a heuristic simulation.
 * @param exact_results Result of an exact simulation of the same layout.
 * @return `true` iff both results contain the same nonempty set of ground states.
 */
[[nodiscard]] inline bool is_ground_state(const result& heuristic_results, const result& exact_results) noexcept
{
    return detail::matches_ground_states(heuristic_results, exact_results.groundstates());
}

}  // namespace fiction::sidb::simulation
