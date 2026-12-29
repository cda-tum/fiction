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
 * @brief The static electrostatics of an SiDB layout under one set of physical parameters.
 * @author Marcel Walter (marcelwa)
 * @author Jan Drewniok (Drewniok)
 */

#pragma once

#include "fiction/technology/sidb/charge_distribution.hpp"
#include "fiction/technology/sidb/lattice.hpp"
#include "fiction/technology/sidb/layout.hpp"
#include "fiction/technology/sidb/model/charge_state.hpp"
#include "fiction/technology/sidb/model/defect.hpp"
#include "fiction/technology/sidb/model/physical_constants.hpp"
#include "fiction/technology/sidb/model/simulation_parameters.hpp"
#include "fiction/utils/math/math_utils.hpp"

#include <array>
#include <cassert>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <span>
#include <stdexcept>
#include <unordered_map>
#include <utility>
#include <vector>

namespace fiction::sidb::simulation
{

namespace detail
{
/** @brief Simulation state that applies charge changes to its cached potentials. */
class simulation_state;
}  // namespace detail

/**
 * @brief The bounds a local potential is tested against to decide whether a charge state is population stable.
 */
enum class charge_transition_threshold_bounds : uint8_t
{
    /**
     * @brief The upper bound check against `mu_minus` to validate DB-.
     */
    NEGATIVE_UPPER_BOUND = 0,
    /**
     * @brief The lower bound check against `mu_plus` to validate DB+.
     */
    POSITIVE_LOWER_BOUND = 1,
    /**
     * @brief The lower bound check against `mu_minus` to validate DB0.
     */
    NEUTRAL_LOWER_BOUND = 2,
    /**
     * @brief The upper bound check against `mu_plus` to validate DB0.
     */
    NEUTRAL_UPPER_BOUND = 3
};

/**
 * @brief The static electrostatics of an SiDB layout under one set of physical parameters: the screened Coulomb
 * potential every SiDB exerts on every other, the potential the charged surface defects and the external sources exert
 * on every SiDB, and the resulting charge transition thresholds. Nothing in it depends on the charge states, so one
 * landscape serves every charge distribution of the layout and can be shared read-only by worker threads.
 *
 * Distances are stored in nm, potentials in V, energies in eV.
 */
class potential_landscape
{
  public:
    /**
     * @brief Builds the landscape of a layout.
     *
     * @param lyt Layout; its charged surface defects enter the landscape.
     * @param params Physical parameters.
     * @param local_external_potential External potential per site (unit: V). A site holding a defect shifts the
     * potential at that defect; a site holding an SiDB shifts the potential at that SiDB.
     * @param global_external_potential External potential applied to every SiDB (unit: V).
     * @throws std::out_of_range if a SiDB or defect site has an invalid lattice basis index.
     */
    explicit potential_landscape(const layout&                       lyt,
                                 const model::simulation_parameters& params = model::simulation_parameters{},
                                 const std::unordered_map<lattice_site, double>& local_external_potential  = {},
                                 const double                                    global_external_potential = 0.0) :
            layout_data{lyt},
            simulation_parameters_data{params},
            site_storage{std::make_shared<const std::vector<lattice_site>>(lyt.sidbs())},
            num_sites{site_storage->size()},
            distances(num_sites * num_sites, 0.0),
            potentials(num_sites * num_sites, 0.0),
            local_external_potentials(num_sites, 0.0),
            defect_induced_potentials(num_sites, 0.0),
            charge_transition_thresholds(num_sites)
    {
        assert(simulation_parameters_data.lambda_tf > 0.0 && "lambda_tf has to be > 0.0");

        for (std::size_t i = 0; i < num_sites; ++i)
        {
            static_cast<void>(lyt.get_lattice().nm_position((*site_storage)[i]));
            for (std::size_t j = i + 1; j < num_sites; ++j)
            {
                const auto d   = lyt.get_lattice().nm_distance((*site_storage)[i], (*site_storage)[j]);
                const auto pot = chargeless_potential_at_distance(d);

                distances[(i * num_sites) + j]  = d;
                distances[(j * num_sites) + i]  = d;
                potentials[(i * num_sites) + j] = pot;
                potentials[(j * num_sites) + i] = pot;
            }
        }

        for (const auto& [s, d] : lyt.defects())
        {
            static_cast<void>(lyt.get_lattice().nm_position(s));
            if (model::is_charged_defect_type(d) && !lyt.index_of(s).has_value())
            {
                charged_defects.emplace_back(s, d);
            }
        }

        defect_sidb_potentials.resize(charged_defects.size() * num_sites, 0.0);
        defect_defect_potentials.resize(charged_defects.size() * charged_defects.size(), 0.0);
        local_external_potentials_at_defects.resize(charged_defects.size(), 0.0);

        for (std::size_t d = 0; d < charged_defects.size(); ++d)
        {
            const auto& [ds, defect] = charged_defects[d];

            for (std::size_t i = 0; i < num_sites; ++i)
            {
                const auto dist = lyt.get_lattice().nm_distance((*site_storage)[i], ds);

                defect_induced_potentials[i] +=
                    chargeless_potential_of_defect_at_distance(dist, defect) * static_cast<double>(defect.charge);

                // an SiDB acts on a defect like a DB-type defect with the surface's own parameters
                defect_sidb_potentials[(d * num_sites) + i] = chargeless_potential_of_defect_at_distance(
                    dist, model::defect{model::defect_type::DB, 0, simulation_parameters_data.epsilon_r,
                                        simulation_parameters_data.lambda_tf});
            }

            for (std::size_t e = 0; e < charged_defects.size(); ++e)
            {
                defect_defect_potentials[(d * charged_defects.size()) + e] = chargeless_potential_of_defect_at_distance(
                    lyt.get_lattice().nm_distance(ds, charged_defects[e].first), charged_defects[e].second);
            }
        }

        for (const auto& [s, pot] : local_external_potential)
        {
            if (const auto i = lyt.index_of(s); i.has_value())
            {
                local_external_potentials[*i] += pot;
            }
            else
            {
                for (std::size_t d = 0; d < charged_defects.size(); ++d)
                {
                    if (charged_defects[d].first == s)
                    {
                        local_external_potentials_at_defects[d] += pot;
                    }
                }
            }
        }

        for (auto& pot : local_external_potentials)
        {
            pot += global_external_potential;
        }

        for (std::size_t i = 0; i < num_sites; ++i)
        {
            charge_transition_thresholds[i] = {
                local_external_potentials[i] - simulation_parameters_data.mu_minus +
                    utils::math::ERROR_MARGIN,  // DB- (UB)
                local_external_potentials[i] - simulation_parameters_data.mu_plus() -
                    utils::math::ERROR_MARGIN,  // DB+ (LB)
                local_external_potentials[i] - simulation_parameters_data.mu_minus -
                    utils::math::ERROR_MARGIN,  // DB0 (LB)
                local_external_potentials[i] - simulation_parameters_data.mu_plus() +
                    utils::math::ERROR_MARGIN,  // DB0 (UB)
            };
        }
    }
    /**
     * @brief The layout the landscape describes.
     *
     * @return The layout.
     */
    [[nodiscard]] const layout& get_layout() const noexcept
    {
        return layout_data;
    }
    /**
     * @brief The physical parameters.
     *
     * @return The parameters.
     */
    [[nodiscard]] const model::simulation_parameters& params() const noexcept
    {
        return simulation_parameters_data;
    }
    /**
     * @brief Number of SiDBs.
     *
     * @return Number of SiDBs.
     */
    [[nodiscard]] std::size_t num_sidbs() const noexcept
    {
        return num_sites;
    }
    /**
     * @brief The SiDB sites in raster order, shared with the charge distributions built over this landscape.
     *
     * @return The shared site list.
     */
    [[nodiscard]] const charge_distribution::site_list& sites() const noexcept
    {
        return site_storage;
    }
    /**
     * @brief The charged surface defects that enter the landscape.
     *
     * @return Site-defect pairs.
     */
    [[nodiscard]] const std::vector<std::pair<lattice_site, model::defect>>& defects() const noexcept
    {
        return charged_defects;
    }
    /**
     * @brief Distance between two SiDBs.
     *
     * @param i Index of the first SiDB.
     * @param j Index of the second SiDB.
     * @return Distance (unit: nm).
     * @throws std::out_of_range if an SiDB index is out of range.
     */
    [[nodiscard]] double nm_distance(const std::size_t i, const std::size_t j) const
    {
        validate_index(i);
        validate_index(j);
        return distances[(i * num_sites) + j];
    }
    /**
     * @brief The chargeless potential one SiDB exerts on another, i.e., the potential of a unit charge at the distance
     * of the two.
     *
     * @param i Index of the SiDB the potential acts on.
     * @param j Index of the SiDB that exerts it.
     * @return Chargeless potential (unit: V).
     * @throws std::out_of_range if an SiDB index is out of range.
     */
    [[nodiscard]] double chargeless_potential(const std::size_t i, const std::size_t j) const
    {
        validate_index(i);
        validate_index(j);
        return potentials[(i * num_sites) + j];
    }
    /**
     * @brief The external potential at an SiDB: its local external potential plus the global one.
     *
     * @param i Index of the SiDB.
     * @return External potential (unit: V).
     * @throws std::out_of_range if an SiDB index is out of range.
     */
    [[nodiscard]] double local_external_potential(const std::size_t i) const
    {
        return local_external_potentials.at(i);
    }
    /**
     * @brief The potential the charged surface defects exert on an SiDB.
     *
     * @param i Index of the SiDB.
     * @return Defect potential (unit: V).
     * @throws std::out_of_range if an SiDB index is out of range.
     */
    [[nodiscard]] double local_potential_caused_by_defects(const std::size_t i) const
    {
        return defect_induced_potentials.at(i);
    }
    /**
     * @brief The charge transition thresholds of an SiDB, indexed by `charge_transition_threshold_bounds`.
     *
     * @param i Index of the SiDB.
     * @return The four thresholds (unit: V).
     * @throws std::out_of_range if an SiDB index is out of range.
     */
    [[nodiscard]] const std::array<double, 4>& effective_charge_transition_thresholds(const std::size_t i) const
    {
        return charge_transition_thresholds.at(i);
    }
    /**
     * @brief The chargeless potential of a unit charge at a distance under the landscape's parameters.
     *
     * @param distance Distance (unit: nm).
     * @return Chargeless potential (unit: V); 0 at distance 0.
     */
    [[nodiscard]] double chargeless_potential_at_distance(const double distance) const noexcept
    {
        if (distance == 0.0)
        {
            return 0.0;
        }

        return (simulation_parameters_data.k() / (distance * 1E-9) *
                std::exp(-distance / simulation_parameters_data.lambda_tf) * model::ELEMENTARY_CHARGE);
    }
    /**
     * @brief The chargeless potential a defect exerts at a distance, screened by the defect's own permittivity and
     * screening length.
     *
     * @param distance Distance (unit: nm).
     * @param defect Defect.
     * @return Chargeless potential (unit: V); 0 at distance 0.
     */
    [[nodiscard]] double chargeless_potential_of_defect_at_distance(const double         distance,
                                                                    const model::defect& defect) const noexcept
    {
        if (distance == 0.0)
        {
            return 0.0;
        }

        return simulation_parameters_data.k() * simulation_parameters_data.epsilon_r / defect.epsilon_r /
               (distance * 1e-9) * std::exp(-distance / defect.lambda_tf) * model::ELEMENTARY_CHARGE;
    }
    /**
     * @brief The local internal potentials of a charge distribution: at every SiDB, the potential of the charged SiDBs
     * plus the potential of the charged defects. O(N²).
     *
     * @param cd Charge distribution over this landscape's SiDBs.
     * @throws std::invalid_argument if the distribution sites differ from the landscape.
     * @return Local internal potential per SiDB (unit: V).
     */
    [[nodiscard]] std::vector<double> local_internal_potentials(const charge_distribution& cd) const
    {
        validate_distribution(cd);
        std::vector<double> pot{defect_induced_potentials};

        for (std::size_t i = 0; i < num_sites; ++i)
        {
            double collect = 0.0;

            for (std::size_t j = 0; j < num_sites; ++j)
            {
                collect += potentials[(i * num_sites) + j] *
                           static_cast<double>(model::charge_state_to_sign(cd.charge_states()[j]));
            }

            pot[i] += collect;
        }

        return pot;
    }
    /**
     * @brief The local potentials of a charge distribution: internal plus external potential per SiDB. O(N²).
     *
     * @param cd Charge distribution over this landscape's SiDBs.
     * @throws std::invalid_argument if the distribution sites differ from the landscape.
     * @return Local potential per SiDB (unit: V).
     */
    [[nodiscard]] std::vector<double> local_potentials(const charge_distribution& cd) const
    {
        auto pot = local_internal_potentials(cd);

        for (std::size_t i = 0; i < num_sites; ++i)
        {
            pot[i] += local_external_potentials[i];
        }

        return pot;
    }
    /**
     * @brief The electrostatic potential energy of a charge distribution given its local internal potentials, i.e., the
     * energy of the SiDB charges in the potential of the other SiDBs, the defects, and the external sources, plus the
     * energy of the defect charges. O(N + D·N + D²) for N SiDBs and D charged defects.
     *
     * @param cd Charge distribution over this landscape's SiDBs.
     * @throws std::invalid_argument if the distribution sites differ from the landscape.
     * @throws std::invalid_argument if the potential vector does not contain one value per SiDB.
     * @param local_internal_potential Local internal potential per SiDB, as `local_internal_potentials` computes it.
     * @return Energy (unit: eV).
     */
    [[nodiscard]] double energy(const charge_distribution& cd,
                                const std::vector<double>& local_internal_potential) const
    {
        validate_distribution(cd, local_internal_potential);

        double collect     = 0.0;
        double collect_ext = 0.0;

        for (std::size_t i = 0; i < num_sites; ++i)
        {
            const auto q = static_cast<double>(model::charge_state_to_sign(cd.charge_states()[i]));

            collect_ext += local_external_potentials[i] * q;
            collect += local_internal_potential[i] * q;
        }

        for (std::size_t d = 0; d < charged_defects.size(); ++d)
        {
            const auto q = static_cast<double>(charged_defects[d].second.charge);

            double pot_at_defect = 0.0;

            for (std::size_t e = 0; e < charged_defects.size(); ++e)
            {
                pot_at_defect += defect_defect_potentials[(d * charged_defects.size()) + e] *
                                 static_cast<double>(charged_defects[e].second.charge);
            }
            for (std::size_t i = 0; i < num_sites; ++i)
            {
                pot_at_defect += defect_sidb_potentials[(d * num_sites) + i] *
                                 static_cast<double>(model::charge_state_to_sign(cd.charge_states()[i]));
            }

            collect_ext += local_external_potentials_at_defects[d] * q;
            collect += pot_at_defect * q;
        }

        return collect_ext + (0.5 * collect);
    }
    /**
     * @brief The electrostatic potential energy of a charge distribution. O(N² + D·N + D²) for N SiDBs and D charged
     * defects.
     *
     * @param cd Charge distribution over this landscape's SiDBs.
     * @throws std::invalid_argument if the distribution sites differ from the landscape.
     * @return Energy (unit: eV).
     */
    [[nodiscard]] double energy(const charge_distribution& cd) const
    {
        return energy(cd, local_internal_potentials(cd));
    }
    /**
     * @brief Whether every SiDB's charge state is population stable under its local potential: a negative SiDB below
     * the (0/-) transition, a positive one above the (+/0) transition, a neutral one in between.
     *
     * @param cd Charge distribution over this landscape's SiDBs.
     * @throws std::invalid_argument if the distribution sites differ from the landscape.
     * @throws std::invalid_argument if the potential vector does not contain one value per SiDB.
     * @param local_internal_potential Local internal potential per SiDB.
     * @return `true` iff the population stability holds for every SiDB.
     */
    [[nodiscard]] bool is_population_stable(const charge_distribution& cd,
                                            const std::vector<double>& local_internal_potential) const
    {
        validate_distribution(cd, local_internal_potential);

        for (std::size_t i = 0; i < num_sites; ++i)
        {
            const auto  v = -local_internal_potential[i];
            const auto& t = charge_transition_thresholds[i];

            const bool valid =
                (cd.charge_states()[i] == model::charge_state::NEGATIVE &&
                 v < t[static_cast<std::size_t>(charge_transition_threshold_bounds::NEGATIVE_UPPER_BOUND)]) ||
                (cd.charge_states()[i] == model::charge_state::POSITIVE &&
                 v > t[static_cast<std::size_t>(charge_transition_threshold_bounds::POSITIVE_LOWER_BOUND)]) ||
                (cd.charge_states()[i] == model::charge_state::NEUTRAL &&
                 v > t[static_cast<std::size_t>(charge_transition_threshold_bounds::NEUTRAL_LOWER_BOUND)] &&
                 v < t[static_cast<std::size_t>(charge_transition_threshold_bounds::NEUTRAL_UPPER_BOUND)]);

            if (!valid)
            {
                return false;
            }
        }

        return true;
    }
    /**
     * @brief Whether no charge hop between two SiDBs lowers the energy, i.e., the distribution is configuration stable.
     *
     * @param cd Charge distribution over this landscape's SiDBs.
     * @throws std::invalid_argument if the distribution sites differ from the landscape.
     * @throws std::invalid_argument if the potential vector does not contain one value per SiDB.
     * @param local_internal_potential Local internal potential per SiDB.
     * @return `true` iff no energetically favored hop exists.
     */
    [[nodiscard]] bool is_configuration_stable(const charge_distribution& cd,
                                               const std::vector<double>& local_internal_potential) const
    {
        validate_distribution(cd, local_internal_potential);

        for (std::size_t i = 0; i < num_sites; ++i)
        {
            if (cd.charge_states()[i] == model::charge_state::POSITIVE)  // we do nothing with SiDB+
            {
                continue;
            }

            for (std::size_t j = 0; j < num_sites; ++j)
            {
                if (model::charge_state_to_sign(cd.charge_states()[j]) <=
                    model::charge_state_to_sign(cd.charge_states()[i]))
                {
                    continue;
                }

                // energy change when a charge hops from i to j
                const auto hop_del = local_external_potentials[i] - local_external_potentials[j] +
                                     (0.5 * (local_internal_potential[i] - local_internal_potential[j] -
                                             potentials[(i * num_sites) + j]));

                if (hop_del < -utils::math::ERROR_MARGIN)
                {
                    return false;
                }
            }
        }

        return true;
    }
    /**
     * @brief Whether a charge distribution is physically valid: population stable and configuration stable.
     *
     * @param cd Charge distribution over this landscape's SiDBs.
     * @throws std::invalid_argument if the distribution sites differ from the landscape.
     * @throws std::invalid_argument if the potential vector does not contain one value per SiDB.
     * @param local_internal_potential Local internal potential per SiDB.
     * @return `true` iff both stability criteria hold.
     */
    [[nodiscard]] bool is_physically_valid(const charge_distribution& cd,
                                           const std::vector<double>& local_internal_potential) const
    {
        return is_population_stable(cd, local_internal_potential) &&
               is_configuration_stable(cd, local_internal_potential);
    }
    /**
     * @brief Whether a charge distribution is physically valid. O(N²).
     *
     * @param cd Charge distribution over this landscape's SiDBs.
     * @throws std::invalid_argument if the distribution sites differ from the landscape.
     * @return `true` iff both stability criteria hold.
     */
    [[nodiscard]] bool is_physically_valid(const charge_distribution& cd) const
    {
        return is_physically_valid(cd, local_internal_potentials(cd));
    }
    /**
     * @brief Evaluates a charge distribution: returns a copy with its energy set. O(N² + D·N + D²) for N SiDBs and D
     * charged defects.
     *
     * @param cd Charge distribution over this landscape's SiDBs.
     * @throws std::invalid_argument if the distribution sites differ from the landscape.
     * @return `cd` with its energy assigned.
     */
    [[nodiscard]] charge_distribution evaluate(charge_distribution cd) const
    {
        cd.assign_energy(energy(cd));

        return cd;
    }

  private:
    friend class detail::simulation_state;

    /**
     * @brief Adds the potential change from one SiDB to the cached internal potentials.
     *
     * The matrix is symmetric with a zero diagonal. Its contiguous row gives the contribution to every
     * site, including zero at the changed site. Validate the dimensions once per charge change.
     *
     * @param changed Index of the SiDB whose charge changed.
     * @param delta Change in its signed charge.
     * @param values One internal potential per SiDB, in landscape order.
     * @throws std::out_of_range if the SiDB index is out of range.
     * @throws std::invalid_argument if the number of potentials differs from the site count.
     */
    void apply_charge_change(const std::size_t changed, const double delta, const std::span<double> values) const
    {
        validate_index(changed);
        validate_potential_count(values.size());

        const auto offset = changed * num_sites;
        for (std::size_t i = 0; i < num_sites; ++i)
        {
            values[i] += potentials[offset + i] * delta;
        }
    }

    /**
     * @brief Validates an SiDB index before matrix indexing.
     *
     * @param index SiDB index.
     * @throws std::out_of_range if the index is out of range.
     */
    void validate_index(const std::size_t index) const
    {
        if (index >= num_sites)
        {
            throw std::out_of_range("SiDB index out of range");
        }
    }
    /**
     * @brief Checks that a distribution covers the landscape's sites.
     *
     * @param cd Charge distribution.
     * @throws std::invalid_argument if the site lists or cardinalities differ.
     */
    void validate_distribution(const charge_distribution& cd) const
    {
        if (cd.size() != num_sites || (cd.shared_sites() != site_storage && cd.sites() != *site_storage))
        {
            throw std::invalid_argument("Charge distribution must cover the landscape's SiDB sites");
        }
    }
    /**
     * @brief Checks a distribution and its cached local internal potentials.
     *
     * @param cd Charge distribution.
     * @param internal_potentials Local internal potential per SiDB.
     * @throws std::invalid_argument if the sites differ or the potential count differs from the SiDB count.
     */
    void validate_distribution(const charge_distribution& cd, const std::vector<double>& internal_potentials) const
    {
        validate_distribution(cd);
        validate_potential_count(internal_potentials.size());
    }
    /**
     * @brief Checks that every SiDB has one cached internal potential.
     * @param count Number of cached potentials.
     * @throws std::invalid_argument if the count differs from the number of SiDBs.
     */
    void validate_potential_count(const std::size_t count) const
    {
        if (count != num_sites)
        {
            throw std::invalid_argument("One local internal potential per SiDB required");
        }
    }
    /**
     * @brief The layout.
     */
    layout layout_data;
    /**
     * @brief Physical parameters.
     */
    model::simulation_parameters simulation_parameters_data;
    /**
     * @brief SiDB sites in raster order.
     */
    charge_distribution::site_list site_storage;
    /**
     * @brief Number of SiDBs.
     */
    std::size_t num_sites;
    /**
     * @brief Distances between SiDBs, row-major N×N (unit: nm).
     */
    std::vector<double> distances;
    /**
     * @brief Chargeless potentials between SiDBs, row-major N×N (unit: V).
     */
    std::vector<double> potentials;
    /**
     * @brief External potential per SiDB (unit: V).
     */
    std::vector<double> local_external_potentials;
    /**
     * @brief Potential of the charged defects per SiDB (unit: V).
     */
    std::vector<double> defect_induced_potentials;
    /**
     * @brief Charge transition thresholds per SiDB (unit: V).
     */
    std::vector<std::array<double, 4>> charge_transition_thresholds;
    /**
     * @brief The charged defects with their sites.
     */
    std::vector<std::pair<lattice_site, model::defect>> charged_defects{};
    /**
     * @brief Chargeless potential every SiDB exerts on every defect, row-major D×N (unit: V).
     */
    std::vector<double> defect_sidb_potentials{};
    /**
     * @brief Chargeless potential every defect exerts on every defect, row-major D×D (unit: V).
     */
    std::vector<double> defect_defect_potentials{};
    /**
     * @brief External potential per defect (unit: V).
     */
    std::vector<double> local_external_potentials_at_defects{};
};

}  // namespace fiction::sidb::simulation
