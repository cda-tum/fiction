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
 * @brief Checks a charge distribution against the logic expected for an input pattern.
 * @author Jan Drewniok (Drewniok)
 * @author Marcel Walter (marcelwa)
 */

#pragma once

#include "fiction/technology/sidb/charge_distribution.hpp"
#include "fiction/technology/sidb/layout.hpp"
#include "fiction/technology/sidb/simulation/analysis/can_positive_charges_occur.hpp"
#include "fiction/technology/sidb/simulation/logic/detect_bdl_wires.hpp"
#include "fiction/technology/sidb/simulation/logic/is_operational.hpp"
#include "fiction/utils/execution_timeout.hpp"

#include <kitty/dynamic_truth_table.hpp>

#include <cstdint>
#include <stdexcept>
#include <vector>

namespace fiction::sidb::simulation::logic
{

/**
 * Checks whether a given charge distribution of a layout implements the expected output for an input pattern: the
 * output BDL pairs have to encode the truth-table entries and, if the parameters reject kinks, the wires have to be
 * free of kinks. The positive-charge policy rejects a layout before checking its outputs when the selected policy
 * disallows potential positive charges. The default applies that precheck in base 2.
 *
 * @param lyt The layout the charge distribution belongs to.
 * @param cd The charge distribution to check.
 * @param params Parameters.
 * @param spec The Boolean function(s) to implement.
 * @param input_pattern The input pattern `cd` was simulated for.
 * @param input_wires The input BDL wires of `lyt`.
 * @param output_wires The output BDL wires of `lyt`.
 * @return The operational status.
 * @throws std::invalid_argument if `spec` is empty or truth-table variable counts differ.
 * @throws std::out_of_range if `input_pattern` exceeds the specification or a lattice basis index is invalid.
 * @throws utils::timeout_error if the shared deadline expires.
 */
[[nodiscard]] inline operational_status
verify_logic_match(const layout& lyt, const charge_distribution& cd, const is_operational_params& params,
                   const std::vector<kitty::dynamic_truth_table>& spec, const uint64_t input_pattern,
                   const std::vector<bdl_wire>& input_wires, const std::vector<bdl_wire>& output_wires)
{
    detail::check_specification(spec);
    if (input_pattern >= spec.front().num_bits())
    {
        throw std::out_of_range("input pattern exceeds the specification");
    }

    const auto checked = detail::checked_parameters(params);
    if (detail::rejects_positive_charges(checked) && analysis::can_positive_charges_occur(lyt, checked.sim_params))
    {
        utils::check_deadline(checked.deadline);
        return operational_status::NON_OPERATIONAL;
    }

    const detail::is_operational_impl p{lyt, spec, checked, input_wires, output_wires, false};

    const auto [op_status, _] = p.verify_logic_match_of_cd(cd, input_pattern);
    utils::check_deadline(checked.deadline);
    return op_status;
}

}  // namespace fiction::sidb::simulation::logic
