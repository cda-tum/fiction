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
 * @brief Finds the physical parameters under which a charge distribution is valid.
 * @author Jan Drewniok (Drewniok)
 * @author Marcel Walter (marcelwa)
 */

#pragma once

#include "fiction/technology/sidb/charge_distribution.hpp"
#include "fiction/technology/sidb/layout.hpp"
#include "fiction/technology/sidb/simulation/domain.hpp"
#include "fiction/technology/sidb/simulation/engine.hpp"
#include "fiction/technology/sidb/simulation/logic/operational_domain.hpp"

#include <cstdint>
#include <stdexcept>

namespace fiction::sidb::simulation::analysis
{

/**
 * Determines the physical parameters under which a given charge distribution of a layout is physically valid:
 * every parameter point of the sweep dimensions in `params` is checked, and for each one where the charge
 * distribution is valid, its excited-state number (the number of distinct valid energy levels below its energy under
 * those parameters) is recorded. QuickSim searches two charge states and can miss valid points or lower energy
 * levels. Use QuickExact or EXGS for layouts with charged defects.
 *
 * @param lyt The layout.
 * @param cd The charge distribution whose validity is checked.
 * @param params Parameters; the sweep dimensions and the engine that determines the excited-state number.
 * @return The parameter points where `cd` is physically valid, each with its excited-state number; empty if `cd`
 * does not cover the layout's SiDBs in raster order.
 * @throws std::invalid_argument if a sweep range has non-finite or reversed bounds, a non-positive
 * or non-finite step, more points than the storage range permits, colliding `parameter_point` identities, or the
 * engine is not QuickExact, EXGS, or QuickSim. For matching sites, QuickSim also rejects a nonzero
 * `layout::num_charged_defects()`.
 */
[[nodiscard]] inline domain<parameter_point, uint64_t>
physically_valid_parameters(const layout& lyt, const charge_distribution& cd,
                            const logic::operational_domain_params& params = {})
{
    if (params.operational_params.sim_engine != engine::QUICKEXACT &&
        params.operational_params.sim_engine != engine::EXGS &&
        params.operational_params.sim_engine != engine::QUICKSIM)
    {
        throw std::invalid_argument("unsupported simulation engine for physical-validity sweeps");
    }
    if (lyt.sidbs() != cd.sites())
    {
        return {};
    }
    logic::detail::validate_sweep_defects(lyt, params.operational_params.sim_engine);

    logic::operational_domain_stats st{};

    logic::detail::operational_domain_impl<logic::operational_domain> p{lyt, params, st};

    return p.grid_search_for_physically_valid_parameters(cd);
}

}  // namespace fiction::sidb::simulation::analysis
