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
 * @brief Boltzmann occupation probability of the excited states of an SiDB layout.
 * @author Jan Drewniok (Drewniok)
 * @author Marcel Walter (marcelwa)
 */

#pragma once

#include "fiction/technology/sidb/model/physical_constants.hpp"
#include "fiction/technology/sidb/simulation/analysis/calculate_energy_and_state_type.hpp"
#include "fiction/technology/sidb/simulation/analysis/energy_distribution.hpp"
#include "fiction/utils/math/math_utils.hpp"

#include <algorithm>
#include <cassert>
#include <cmath>
#include <cstdint>
#include <utility>

namespace fiction::sidb::simulation::analysis
{

/**
 * This function computes the Boltzmann factor for a given energy, the minimal energy, and the temperature.
 *
 * @param energy Energy of the state in eV.
 * @param min_energy Minimum energy of the system in eV.
 * @param temperature Positive absolute temperature in K.
 * @return Boltzmann factor.
 */
[[nodiscard]] inline double calculate_boltzmann_factor(const double energy, const double min_energy,
                                                       const double temperature) noexcept
{
    // Form the ratio first so tiny positive temperatures do not round the thermal energy in joules to zero.
    return std::exp(-((energy - min_energy) / temperature) * (model::EV_TO_JOULE / model::BOLTZMANN_CONSTANT));
}

/**
 * This function computes the occupation probability of erroneous charge distributions (output charge does not match the
 * expected output according the truth table) at a given temperature.
 *
 * @param est This contains the energies of all possible charge distributions together with the
 * information if the charge distribution (state) is transparent or erroneous.
 * @param temperature Positive absolute temperature in K.
 * @return Combined probability of erroneous states, or zero for an empty sequence.
 */
[[nodiscard]] inline double occupation_probability_gate_based(const energy_and_state_type& est,
                                                              const double                 temperature) noexcept
{
    assert((temperature > 0.0) && "temperature should be slightly above 0 K");

    if (est.empty())
    {
        return 0.0;
    }

    const auto min_energy         = std::ranges::min_element(est, {}, &energy_and_state_type::value_type::first)->first;
    double     partition_function = 0.0;
    double     rejected_weight    = 0.0;

    for (const auto& [energy, state] : est)
    {
        const auto weight = calculate_boltzmann_factor(energy, min_energy, temperature);
        partition_function += weight;
        if (state == state_type::REJECTED)
        {
            rejected_weight += weight;
        }
    }

    return rejected_weight / partition_function;
}

/**
 * Computes the occupation probability of states at least 1e-6 eV above the ground state, weighted by degeneracy.
 *
 * @param energy_dist This contains the energies in eV of all possible charge distributions with the degeneracy.
 * @param temperature Positive absolute temperature in K.
 * @return Combined probability of excited states, or zero for an empty distribution.
 */
[[nodiscard]] inline double occupation_probability_non_gate_based(const energy_distribution& energy_dist,
                                                                  const double               temperature) noexcept
{
    assert((temperature > 0.0) && "Temperature should be slightly above 0 K");

    const auto ground = energy_dist.get_nth_state(0);
    if (!ground.has_value())
    {
        return 0.0;
    }

    const auto min_energy         = ground->electrostatic_potential_energy;
    double     partition_function = 0.0;
    double     excited_weight     = 0.0;

    energy_dist.for_each(
        [&partition_function, &excited_weight, min_energy, temperature](const double   energy,
                                                                        const uint64_t degeneracy) noexcept
        {
            const auto weight =
                static_cast<double>(degeneracy) * calculate_boltzmann_factor(energy, min_energy, temperature);
            partition_function += weight;
            if (energy - min_energy >= fiction::utils::math::ERROR_MARGIN)
            {
                excited_weight += weight;
            }
        });

    return excited_weight / partition_function;
}

}  // namespace fiction::sidb::simulation::analysis
