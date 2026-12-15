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
 * @brief Orders operational SiDB gates by properties of their simulated input patterns.
 * @author Willem Lambooy (wlambooy)
 */

#pragma once

#include "fiction/technology/sidb/layout.hpp"
#include "fiction/technology/sidb/simulation/analysis/minimum_energy.hpp"
#include "fiction/technology/sidb/simulation/result.hpp"
#include "fiction/utils/math/math_utils.hpp"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <limits>
#include <optional>
#include <stdexcept>
#include <vector>

namespace fiction::sidb::generators
{

/** @brief A gate score to maximize. */
enum class gate_ordering_metric : uint8_t
{
    /** Smallest energy gap between the ground state and first excited state across inputs. */
    MINIMUM_GROUND_STATE_ISOLATION,
    /** Mean energy gap over inputs with an excited state. */
    AVERAGE_GROUND_STATE_ISOLATION,
    /** Score supplied by the caller. */
    CUSTOM
};

/** @brief One criterion of a lexicographic gate ordering, highest score first. */
struct gate_ordering_criterion
{
    /** @brief The property used to rank the gate. */
    gate_ordering_metric metric{gate_ordering_metric::MINIMUM_GROUND_STATE_ISOLATION};
    /**
     * @brief Width of score intervals starting at integer multiples of this value. Earlier criteria pass ties within
     * an interval to the next criterion. Zero and the final criterion compare exact scores.
     */
    double sensitivity{0.0};
    /**
     * @brief For CUSTOM, scores the gate and its simulation results in input-pattern order. May run on concurrent
     * workers. The score may be infinite. NaN raises std::invalid_argument. Callback exceptions propagate.
     */
    std::function<double(const layout&, const std::vector<simulation::result>&)> custom_score{};
};

/** @brief The minimum and the mean of the finite ground-state gaps in eV. Both are infinite if no input is excited. */
struct ground_state_isolation_scores
{
    /** @brief The smallest gap over the inputs. */
    double minimum{std::numeric_limits<double>::infinity()};
    /** @brief The mean gap over inputs with an excited state. */
    double average{std::numeric_limits<double>::infinity()};
};

/**
 * @brief Computes the minimum and average ground-state isolation in two linear scans per input. As in
 * simulation::result::groundstates(), energies less than the simulation error margin above the minimum are degenerate.
 * Inputs with no excited level have infinite isolation and do not enter the finite mean.
 *
 * @param inputs Simulation result for each gate input pattern.
 * @return Minimum and mean isolation in eV.
 * @throws std::invalid_argument If the input list or a charge distribution list is empty, or an energy is non-finite.
 */
[[nodiscard]] inline ground_state_isolation_scores ground_state_isolation(const std::vector<simulation::result>& inputs)
{
    if (inputs.empty())
    {
        throw std::invalid_argument{"Ground-state isolation requires simulated inputs"};
    }

    ground_state_isolation_scores scores{};
    std::size_t                   finite_gaps{};
    for (const auto& input : inputs)
    {
        const auto& distributions = input.charge_distributions;
        if (distributions.empty())
        {
            throw std::invalid_argument{"Ground-state isolation requires a charge distribution for every input"};
        }

        const auto minimum = simulation::analysis::minimum_energy(distributions.begin(), distributions.end());
        double     gap     = std::numeric_limits<double>::infinity();
        for (const auto& distribution : distributions)
        {
            if (!std::isfinite(distribution.energy()))
            {
                throw std::invalid_argument{"Ground-state isolation requires finite energies"};
            }
            const auto difference = distribution.energy() - minimum;
            if (difference >= utils::math::ERROR_MARGIN)
            {
                gap = std::min(gap, difference);
            }
        }
        if (std::isfinite(gap))
        {
            scores.minimum = std::min(scores.minimum, gap);
            ++finite_gaps;
            scores.average =
                finite_gaps == 1 ? gap : std::lerp(scores.average, gap, 1.0 / static_cast<double>(finite_gaps));
        }
    }
    return scores;
}

namespace detail
{

/**
 * @brief Checks an ordering recipe before starting any worker.
 * @param recipe Criteria in descending precedence.
 * @throws std::invalid_argument If a metric or sensitivity is invalid or a custom score is missing.
 */
inline void validate_ordering_recipe(const std::vector<gate_ordering_criterion>& recipe)
{
    for (const auto& criterion : recipe)
    {
        if (!std::isfinite(criterion.sensitivity) || criterion.sensitivity < 0.0)
        {
            throw std::invalid_argument{"Gate ordering sensitivity must be finite and nonnegative"};
        }
        switch (criterion.metric)
        {
            case gate_ordering_metric::MINIMUM_GROUND_STATE_ISOLATION:
            case gate_ordering_metric::AVERAGE_GROUND_STATE_ISOLATION: break;
            case gate_ordering_metric::CUSTOM:
                if (!criterion.custom_score)
                {
                    throw std::invalid_argument{"CUSTOM gate ordering requires a score function"};
                }
                break;
            default: throw std::invalid_argument{"Unknown gate ordering metric"};
        }
    }
}

/**
 * @brief Computes sortable keys once for one gate. Both built-in criteria share the same isolation calculation.
 * @param gate Operational gate.
 * @param inputs Its simulation results.
 * @param recipe Validated ordering criteria.
 * @return The lexicographic sorting key.
 * @throws std::invalid_argument If a custom score returns NaN.
 */
[[nodiscard]] inline std::vector<double> gate_ordering_key(const layout&                               gate,
                                                           const std::vector<simulation::result>&      inputs,
                                                           const std::vector<gate_ordering_criterion>& recipe)
{
    std::vector<double> key{};
    key.reserve(recipe.size());
    std::optional<ground_state_isolation_scores> isolation{};
    for (const auto& criterion : recipe)
    {
        double score{};
        if (criterion.metric == gate_ordering_metric::CUSTOM)
        {
            score = criterion.custom_score(gate, inputs);
            if (std::isnan(score))
            {
                throw std::invalid_argument{"A gate ordering score must not be NaN"};
            }
        }
        else
        {
            if (!isolation)
            {
                isolation = ground_state_isolation(inputs);
            }
            score = criterion.metric == gate_ordering_metric::MINIMUM_GROUND_STATE_ISOLATION ? isolation->minimum :
                                                                                               isolation->average;
        }
        if (key.size() + 1 < recipe.size() && criterion.sensitivity > 0.0 && std::isfinite(score))
        {
            // The interval's lower endpoint avoids overflowing score / sensitivity for very narrow intervals.
            const auto remainder = std::fmod(score, criterion.sensitivity);
            score -= remainder;
            if (remainder < 0.0)
            {
                // Keep a finite bucket below the representable range distinct from negative infinity.
                score = std::max(std::numeric_limits<double>::lowest(), score - criterion.sensitivity);
            }
        }
        key.push_back(score);
    }
    return key;
}

}  // namespace detail

}  // namespace fiction::sidb::generators
