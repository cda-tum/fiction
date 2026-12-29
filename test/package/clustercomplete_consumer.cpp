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
 * @brief Runs ClusterComplete through an installed fiction package.
 */

#include <fiction/technology/sidb/layout.hpp>
#include <fiction/technology/sidb/model/simulation_parameters.hpp>
#include <fiction/technology/sidb/simulation/engines/clustercomplete.hpp>

using namespace fiction;
using namespace fiction::sidb;
using namespace fiction::sidb::model;
using namespace fiction::sidb::simulation::engines;

/**
 * @brief Simulate a BDL pair through the installed ALGLIB target.
 * @return Zero if both ground states are found.
 */
int main()
{
    layout lyt{};
    lyt.assign_sidb({1, 3, 0}, dot_tag::NORMAL);
    lyt.assign_sidb({3, 3, 0}, dot_tag::NORMAL);
    const clustercomplete_params params{.sim_params = simulation_parameters{3, -0.25}, .available_threads = 1};
    return clustercomplete(lyt, params).charge_distributions.size() == 2 ? 0 : 1;
}
