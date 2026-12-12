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
 * @brief Compares two SiDB simulation results for equivalence.
 * @author Jan Drewniok (Drewniok)
 * @author Willem Lambooy (wlambooy)
 * @author Marcel Walter (marcelwa)
 */

#pragma once

#include "fiction/technology/sidb/charge_distribution.hpp"
#include "fiction/technology/sidb/simulation/result.hpp"
#include "fiction/utils/math/math_utils.hpp"

#include <algorithm>
#include <cmath>

namespace fiction::sidb::simulation
{

/**
 * Whether two simulation results of the same layout are equivalent: the same number of distinct charge distributions,
 * and, sorted by charge states, pairwise the same charge states and energies within `ERROR_MARGIN`.
 *
 * @param result1 First result.
 * @param result2 Second result.
 * @return `true` iff both results hold the same charge distributions.
 */
[[nodiscard]] inline bool check_simulation_results_for_equivalence(result result1, result result2)
{
    if (result1.charge_distributions.size() != result2.charge_distributions.size())
    {
        return false;
    }

    if (!result1.charge_distributions.empty() &&
        result1.charge_distributions.front().size() != result2.charge_distributions.front().size())
    {
        return false;
    }

    for (auto* res : {&result1, &result2})
    {
        std::ranges::sort(res->charge_distributions, {}, &charge_distribution::charge_states);
        if (std::ranges::adjacent_find(res->charge_distributions, &charge_distribution::same_charge_states) !=
            res->charge_distributions.cend())
        {
            return false;
        }
    }

    return std::ranges::equal(result1.charge_distributions, result2.charge_distributions,
                              [](const auto& cd1, const auto& cd2)
                              {
                                  return cd1.sites() == cd2.sites() &&
                                         std::abs(cd1.energy() - cd2.energy()) <= utils::math::ERROR_MARGIN &&
                                         cd1.same_charge_states(cd2);
                              });
}

}  // namespace fiction::sidb::simulation
