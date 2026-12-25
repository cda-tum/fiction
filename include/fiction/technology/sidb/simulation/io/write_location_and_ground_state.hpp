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
 * @brief Writer that pairs SiDB positions with their ground state charge distributions.
 * @author Jan Drewniok (Drewniok)
 * @author Marcel Walter (marcelwa)
 */

#pragma once

#include "fiction/technology/sidb/charge_distribution.hpp"
#include "fiction/technology/sidb/lattice.hpp"
#include "fiction/technology/sidb/model/charge_state.hpp"
#include "fiction/technology/sidb/simulation/analysis/minimum_energy.hpp"
#include "fiction/technology/sidb/simulation/result.hpp"
#include "fiction/utils/atomic_write.hpp"
#include "fiction/utils/math/math_utils.hpp"
#include "fmt/format.h"

#include <cmath>
#include <compare>
#include <cstddef>
#include <ostream>
#include <ranges>
#include <stdexcept>
#include <string_view>
#include <vector>

namespace fiction::sidb::simulation::io
{

namespace detail
{

/**
 * @brief Writes the SiDB positions and charge states of every ground state as CSV.
 */
class location_and_ground_state_writer
{
  public:
    /**
     * @brief Selects the simulation result and output stream.
     *
     * @param src Simulation result whose ground states are written.
     * @param s Output stream.
     */
    location_and_ground_state_writer(const sidb::simulation::result& src, std::ostream& s) : sim_result{src}, os{s} {}

    /**
     * @brief Writes positions in nanometers and one column per minimum-energy entry.
     *
     * Preserves input order and duplicates; writes nothing for an empty result.
     * @throws std::out_of_range If an SiDB has an invalid lattice basis index.
     * @throws std::invalid_argument If a distribution has different sites from the result layout or a nonfinite energy.
     */
    void run()
    {
        /** @brief Last validated site vector; shared site storage is immutable. */
        const std::vector<lattice_site>* previous_sites{nullptr};
        for (const auto& cd : sim_result.charge_distributions)
        {
            if (!std::isfinite(cd.energy()))
            {
                throw std::invalid_argument("Charge distribution energies must be finite");
            }
            const auto* sites = &cd.sites();
            if (sites != previous_sites && *sites != sim_result.lyt.sidbs())
            {
                throw std::invalid_argument("Charge distribution sites do not match the result layout");
            }
            previous_sites = sites;
        }
        const auto min_energy = simulation::analysis::minimum_energy(sim_result.charge_distributions.cbegin(),
                                                                     sim_result.charge_distributions.cend());
        /** @brief Minimum energy rounded to six decimal places. */
        const auto rounded_min_energy = fiction::utils::math::round_to_n_decimal_places(min_energy, 6);

        std::vector<const charge_distribution*> ground_states{};

        for (const auto& cd : sim_result.charge_distributions)
        {
            // Rounding can overflow for finite energies. Keep every exact minimum even in that case.
            if (std::is_eq(cd.energy() <=> min_energy) ||
                std::fabs(fiction::utils::math::round_to_n_decimal_places(cd.energy(), 6) - rounded_min_energy) <
                    utils::math::ERROR_MARGIN)
            {
                ground_states.push_back(&cd);
            }
        }

        if (ground_states.empty())
        {
            return;
        }

        os << "x [nm]; y [nm];";

        for (const auto i : std::views::iota(std::size_t{0}, ground_states.size()))
        {
            os << fmt::format("GS_{};", i);
        }
        os << '\n';

        for (std::size_t i = 0; i < sim_result.lyt.num_dots(); ++i)
        {
            const auto pos = sim_result.lyt.get_lattice().nm_position(sim_result.lyt.sidbs()[i]);
            os << fmt::format("{:.3f};{:.3f};", pos.first, pos.second);

            for (const auto* cd : ground_states)
            {
                os << fmt::format("{};", sidb::model::charge_state_to_sign(cd->get_charge_state_by_index(i)));
            }
            os << "\n";
        }
    }

  private:
    /**
     * @brief Simulation result to serialize.
     */
    const sidb::simulation::result& sim_result;
    /**
     * @brief Destination of the CSV output.
     */
    std::ostream& os;
};

}  // namespace detail

/**
 * @brief Writes SiDB positions in nm and minimum-energy charge distributions as semicolon-separated CSV to a stream.
 *
 * Compares energies in eV rounded to six decimal places, with a tolerance of `utils::math::ERROR_MARGIN`.
 * Preserves input order and duplicate minimum-energy entries. Inconsistent sites or nonfinite energies leave
 * the stream unchanged.
 *
 * @param sim_result Result to write.
 * @param os Output stream to write into.
 * @throws std::out_of_range If an SiDB has an invalid lattice basis index.
 * @throws std::invalid_argument If a distribution has different sites from the result layout or a nonfinite energy.
 */
inline void write_location_and_ground_state(const sidb::simulation::result& sim_result, std::ostream& os)
{
    detail::location_and_ground_state_writer p{sim_result, os};

    p.run();
}
/**
 * @brief Writes SiDB positions in nm and minimum-energy charge distributions as semicolon-separated CSV.
 *
 * Compares energies in eV rounded to six decimal places, with a tolerance of `utils::math::ERROR_MARGIN`.
 * Preserves input order and duplicate minimum-energy entries. Invalid input preserves an existing file.
 *
 * @param sim_result Result to write.
 * @param filename File to write into.
 * @throws std::ios_base::failure If creating, writing, closing, or replacing the output file fails.
 * @throws std::out_of_range If an SiDB has an invalid lattice basis index.
 * @throws std::invalid_argument If a distribution has different sites from the result layout or a nonfinite energy.
 */
inline void write_location_and_ground_state(const sidb::simulation::result& sim_result,
                                            const std::string_view&         filename)
{
    fiction::detail::atomic_write(filename, [&](std::ostream& os) { write_location_and_ground_state(sim_result, os); });
}

}  // namespace fiction::sidb::simulation::io
