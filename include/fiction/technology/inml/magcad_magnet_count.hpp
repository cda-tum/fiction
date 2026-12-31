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
 * @brief Computes the magnet count used by the iNML QCC writer.
 * @author Marcel Walter (marcelwa)
 */

#pragma once

#include "fiction/technology/inml/layout.hpp"

#include <cstdint>

namespace fiction::inml
{
/**
 * @brief Computes the QCC `MagnetsCount` attribute for an iNML layout.
 *
 * The count includes every occupied cell and adds one for every four inverter cells across the layout.
 * The calculation ignores their positions. The QCC writer separately groups a horizontal chain of four
 * inverter cells into one inverter component of length four.
 *
 * @param lyt The iNML layout whose magnets are counted.
 * @return The magnet count written to the QCC header.
 */
[[nodiscard]] inline uint64_t magcad_magnet_count(const layout& lyt) noexcept
{
    uint64_t num_inv_cells{0ull};

    // count inverter magnets
    lyt.foreach_cell(
        [&lyt, &num_inv_cells](const auto& c)
        {
            if (lyt.get_cell_type(c) == magnet_type::INVERTER_MAGNET)
            {
                ++num_inv_cells;
            }
        });

    return lyt.num_cells() + (num_inv_cells / 4);
}

}  // namespace fiction::inml
