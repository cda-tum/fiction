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
 * @brief Decides whether an SiDB layout implements its Boolean function.
 * @author Jan Drewniok (Drewniok)
 * @author Marcel Walter (marcelwa)
 * @author Willem Lambooy (wlambooy)
 * @author Benjamin Hien (hibenj)
 * @author Simon Hofmann (simon1hofmann)
 */

#pragma once

#include "fiction/synthesis/truth_tables.hpp"
#include "fiction/technology/fcn/cell_ports.hpp"
#include "fiction/technology/sidb/charge_distribution.hpp"
#include "fiction/technology/sidb/lattice.hpp"
#include "fiction/technology/sidb/layout.hpp"
#include "fiction/technology/sidb/model/charge_state.hpp"
#include "fiction/technology/sidb/model/simulation_parameters.hpp"
#include "fiction/technology/sidb/simulation/analysis/can_positive_charges_occur.hpp"
#include "fiction/technology/sidb/simulation/detail/simulation_state.hpp"
#include "fiction/technology/sidb/simulation/engine.hpp"
#include "fiction/technology/sidb/simulation/engines/clustercomplete.hpp"
#include "fiction/technology/sidb/simulation/engines/exhaustive_ground_state_simulation.hpp"
#include "fiction/technology/sidb/simulation/engines/quickexact.hpp"
#include "fiction/technology/sidb/simulation/engines/quicksim.hpp"
#include "fiction/technology/sidb/simulation/logic/bdl_input_iterator.hpp"
#include "fiction/technology/sidb/simulation/logic/detect_bdl_pairs.hpp"
#include "fiction/technology/sidb/simulation/logic/detect_bdl_wires.hpp"
#include "fiction/technology/sidb/simulation/potential_landscape.hpp"
#include "fiction/technology/sidb/simulation/result.hpp"
#include "fiction/utils/execution_timeout.hpp"
#include "fiction/utils/math/math_utils.hpp"

#include <fmt/format.h>
#include <kitty/bit_operations.hpp>
#include <kitty/dynamic_truth_table.hpp>

#include <algorithm>
#include <cassert>
#include <chrono>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <limits>
#include <optional>
#include <ranges>
#include <set>
#include <stdexcept>
#include <utility>
#include <vector>

namespace fiction::sidb::simulation::logic
{

/**
 * Possible operational status of a layout.
 */
enum class operational_status : uint8_t
{
    /**
     * The layout is operational.
     */
    OPERATIONAL,
    /**
     * The layout is non-operational.
     */
    NON_OPERATIONAL
};

/**
 * Parameters for the `is_operational` algorithm.
 */
struct is_operational_params
{
    /**
     * Condition to decide whether a layout is operational or non-operational.
     */
    enum class operational_condition : uint8_t
    {
        /**
         * Even if the I/O pins show kinks, the layout is still considered as operational.
         */
        TOLERATE_KINKS,
        /**
         * The I/O pins are not allowed to show kinks. If kinks exist, the layout is considered non-operational.
         */
        REJECT_KINKS
    };

    /**
     * Simulation method to determine if the layout is operational or non-operational. There are three possible
     * strategies:
     *
     * - `SIMULATION_ONLY`: This setting does not apply any filtering strategies to determine if the layout is
     * operational. Instead, it relies solely on physical simulation to make this determination.
     * - `FILTER_ONLY`: This setting does only apply filtering strategies to determine if the layout is
     * non-operational. If the layout passes all filtering strategies, it is considered operational. This is only an
     * approximation. It may be possible that the layout is non-operational, but the filtering strategies do not detect
     * it. Sweeping a parameter space this way is called the operational domain sketch. The filtering steps are only
     * defined when kinks are rejected, and they enumerate the charge configurations of the canvas that the layout's
     * `LOGIC` dots define, so this setting is only effective with `REJECT_KINKS` on a layout that has such dots.
     * - `FILTER_THEN_SIMULATION`: Before a physical simulation is conducted, the algorithm checks if filtering
     * strategies have detected whether the layout is non-operational. This only provides any runtime benefits if kinks
     * are rejected.
     */
    enum class operational_analysis_strategy : uint8_t
    {
        /**
         * Do not apply filter strategies to determine whether the layout is operational.
         * Instead, rely solely on physical simulation.
         */
        SIMULATION_ONLY,
        /**
         * Apply filtering exclusively to determine whether the layout is non-operational. If the layout
         * passes all filter steps, it is considered operational. Sweeping a parameter space this way is called the
         * operational domain sketch.
         *
         * @note This is an extremely fast approximation that may sometimes lead to false positives. It requires
         * `REJECT_KINKS` and a layout with `LOGIC` dots; without either, no filter step runs.
         */
        FILTER_ONLY,
        /**
         * Before a physical simulation is conducted, the algorithm checks if filter strategies can determine that the
         * layout is non-operational. This only provides any runtime benefits if kinks are rejected.
         */
        FILTER_THEN_SIMULATION
    };
    /**
     * The simulation parameters for the physical simulation of the ground state.
     */
    sidb::model::simulation_parameters sim_params{};
    /**
     * The simulation engine to be used for the operational domain computation.
     */
    sidb::simulation::engine sim_engine{engine::QUICKEXACT};
    /**
     * Parameters for the BDL input iterator.
     */
    bdl_input_iterator_params input_bdl_iterator_params{};
    /**
     * Condition to decide whether a layout is operational or non-operational.
     */
    operational_condition op_condition = operational_condition::TOLERATE_KINKS;
    /**
     * Strategy to determine whether a layout is operational or non-operational.
     */
    operational_analysis_strategy strategy_to_analyze_operational_status{
        operational_analysis_strategy::SIMULATION_ONLY};
    /**
     * Shared caller deadline for pruning and simulation. `time_point::max()` leaves the check unlimited.
     * Finite deadlines support QuickExact, ExGS, and QuickSim; ClusterComplete is unsupported.
     */
    std::chrono::steady_clock::time_point deadline{std::chrono::steady_clock::time_point::max()};
    /**
     * Millisecond budget for the complete operation. Gate design, domains, and critical-temperature calculations
     * share this budget across all nested checks. The maximum value means unlimited; zero expires immediately.
     * Expiration throws `utils::timeout_error` without returning a partial result.
     */
    uint64_t timeout{std::numeric_limits<uint64_t>::max()};
    /** @brief Policy for checking whether positive charges can occur before simulation. */
    enum class operational_condition_positive_charges : uint8_t
    {
        /** @brief Reject potential positive charges in base 2 and simulate them in base 3. */
        DEFAULT,
        /** @brief Reject potential positive charges in either base. */
        REJECT_POSITIVE_CHARGES,
        /**
         * @brief Skip the positive-charge precheck and simulate in the selected base. A base-2 verdict covers only
         * negative and neutral charges. Use base 3 with a compatible engine to include positive charge states.
         */
        TOLERATE_POSITIVE_CHARGES
    };
    /** @brief Selects how many input patterns to assess. */
    enum class termination_condition : uint8_t
    {
        /** @brief Stop when an input pattern establishes non-operationality. */
        ON_FIRST_NON_OPERATIONAL,
        /** @brief Evaluate and report the status of every input pattern. */
        ALL_INPUT_COMBINATIONS_ASSESSED
    };
    /** @brief Selects whether per-input assessments retain the engine's results. */
    enum class simulation_results_mode : uint8_t
    {
        /** @brief Release the simulation result after checking its ground states. */
        DISCARD_SIMULATION_RESULTS,
        /** @brief Retain the simulation result for each simulated input pattern. */
        KEEP_SIMULATION_RESULTS
    };
    /** @brief Positive-charge policy for checks and filters. */
    operational_condition_positive_charges op_condition_positive_charges{
        operational_condition_positive_charges::DEFAULT};
    /** @brief Stop at the first non-operational input by default. */
    termination_condition termination_cond{termination_condition::ON_FIRST_NON_OPERATIONAL};
    /** @brief Discard simulation results by default. */
    simulation_results_mode simulation_results_retention{simulation_results_mode::DISCARD_SIMULATION_RESULTS};
};

/** @brief The overall verdict and optional evidence obtained during an operational assessment. */
struct operational_assessment
{
    /** @brief Verdict and optional simulation result for one input pattern. */
    // Moving the result's unordered_map can allocate on MSVC. The implicit move propagates that failure.
    struct operational_assessment_for_input  // NOLINT(bugprone-exception-escape)
    {
        /** @brief Whether this input pattern implements its specified outputs. */
        operational_status status{operational_status::OPERATIONAL};
        /** @brief The engine result if retention was enabled and simulation ran, including empty results. */
        std::optional<simulation::result> simulation_results{};
    };
    /** @brief Operational if every input pattern passes the selected checks. */
    operational_status status{operational_status::OPERATIONAL};
    /** @brief Input patterns in increasing binary order, populated for exhaustive assessment or result retention. */
    std::optional<std::vector<operational_assessment_for_input>> assessment_per_input{};
    /** @brief Number of physical simulations performed, excluding inputs decided by filters. */
    std::size_t simulator_invocations{};

    /**
     * @brief Copies the retained simulation results in input-pattern order.
     * @return One result per assessed input.
     * @throws std::bad_optional_access if per-input assessments or any simulation results are absent.
     */
    [[nodiscard]] std::vector<simulation::result> extract_simulation_results_per_input() const&
    {
        return operational_assessment{*this}.extract_simulation_results_per_input();
    }

    /**
     * @brief Moves the retained simulation results out of a consumed assessment in input-pattern order.
     * @return One result per assessed input.
     * @throws std::bad_optional_access if per-input assessments or any simulation results are absent.
     */
    [[nodiscard]] std::vector<simulation::result> extract_simulation_results_per_input() &&
    {
        // Check the whole assessment before moving any results out of it.
        if (!assessment_per_input ||
            std::ranges::any_of(*assessment_per_input, [](const auto& row) { return !row.simulation_results; }))
        {
            throw std::bad_optional_access{};
        }
        std::vector<simulation::result> simulations{};
        simulations.reserve(assessment_per_input->size());
        for (auto& row : *assessment_per_input)
        {
            if (row.simulation_results)
            {
                simulations.push_back(std::move(*row.simulation_results));
            }
        }
        return simulations;
    }
};

namespace detail
{

/**
 * @brief Whether an operational check rejects a layout when positive charges are possible.
 * @param params Selected charge policy and simulation base.
 * @return True when the positive-charge precheck applies.
 */
[[nodiscard]] inline bool rejects_positive_charges(const is_operational_params& params) noexcept
{
    using policy = is_operational_params::operational_condition_positive_charges;
    return params.op_condition_positive_charges == policy::REJECT_POSITIVE_CHARGES ||
           (params.op_condition_positive_charges == policy::DEFAULT && params.sim_params.base == 2);
}

/**
 * @brief Whether an operational check uses canvas pruning for the selected strategy and kink policy.
 * @param params Operational parameters.
 * @param has_canvas Whether there are canvas SiDBs to enumerate.
 * @return True when the check can apply its pruning filters.
 */
[[nodiscard]] inline bool canvas_filtering_applicable(const is_operational_params& params,
                                                      const bool                   has_canvas) noexcept
{
    return has_canvas &&
           params.strategy_to_analyze_operational_status !=
               is_operational_params::operational_analysis_strategy::SIMULATION_ONLY &&
           params.op_condition == is_operational_params::operational_condition::REJECT_KINKS;
}

/**
 * Starts the time budget without extending an enclosing deadline and validates the simulation engine.
 *
 * @param params Operational parameters.
 * @return The validated parameters.
 * @throws utils::timeout_error if the deadline expires.
 * @throws std::invalid_argument if ClusterComplete is selected with a finite deadline.
 */
[[nodiscard]] inline is_operational_params checked_parameters(is_operational_params params)
{
    params.deadline = utils::make_deadline(params.timeout, params.deadline);
    params.timeout  = std::numeric_limits<uint64_t>::max();
    utils::check_deadline(params.deadline);
#if (FICTION_ALGLIB_ENABLED)
    if (params.deadline != std::chrono::steady_clock::time_point::max() && params.sim_engine == engine::CLUSTERCOMPLETE)
    {
        throw std::invalid_argument("ClusterComplete does not support a shared deadline");
    }
#endif  // FICTION_ALGLIB_ENABLED
    return params;
}

/**
 * Starts one shared budget for an application that embeds operational parameters.
 *
 * @tparam Params Application parameter type.
 * @param params Application parameters.
 * @return Parameters with a validated shared deadline.
 */
template <typename Params>
[[nodiscard]] Params checked_parameters(Params params)
{
    params.operational_params = checked_parameters(params.operational_params);
    return params;
}

/**
 * Reasons why a layout is not operational.
 */
enum class non_operationality_reason : uint8_t
{
    /**
     * Kinks induced the layout to become non-operational.
     */
    KINKS,
    /**
     * The layout is non-operational because of logic mismatch.
     */
    LOGIC_MISMATCH,
    /**
     * Positive charges may occur.
     */
    POTENTIAL_POSITIVE_CHARGES,
    /**
     * No reason for non-operationality could be determined.
     */
    NONE,
};

/**
 * Reasons why a layout is invalid before any simulation ran.
 */
enum class layout_invalidity_reason : uint8_t
{
    /**
     * Positive charges may occur.
     */
    POTENTIAL_POSITIVE_CHARGES,
    /**
     * No physically valid charge distribution exists for the expected input and output pins.
     */
    PHYSICAL_INFEASIBILITY,
    /**
     * The I/O topology is invalid or a wrong I/O assignment is energetically preferred.
     */
    IO_INSTABILITY,
};

/**
 * Implementation of the operational check. It applies every input pattern to the input BDL pairs of the layout,
 * simulates the ground states, and compares the charge states of the output BDL pairs with the expected truth-table
 * entries. With a canvas, the three pruning filters (positive charges, physical infeasibility, I/O instability) run
 * before any simulation on the layout's potential landscape.
 */
class is_operational_impl
{
  public:
    /**
     * Detects the BDL pairs and wires of `lyt` itself.
     *
     * @param lyt The layout to check.
     * @param spec The Boolean function(s) to implement.
     * @param params Parameters.
     */
    is_operational_impl(const layout& lyt, const std::vector<kitty::dynamic_truth_table>& spec,
                        const is_operational_params& params) :
            sidb_layout{lyt},
            truth_table{spec},
            parameters{checked_parameters(params)},
            output_bdl_pairs{detect_bdl_pairs(lyt, dot_tag::OUTPUT,
                                              params.input_bdl_iterator_params.bdl_wire_params.bdl_pairs_params)},
            bii{lyt, params.input_bdl_iterator_params},
            input_bdl_wires{
                detect_bdl_wires(lyt, params.input_bdl_iterator_params.bdl_wire_params, bdl_wire_selection::INPUT)},
            output_bdl_wires{
                detect_bdl_wires(lyt, params.input_bdl_iterator_params.bdl_wire_params, bdl_wire_selection::OUTPUT)}
    {}
    /**
     * Takes the wires of `lyt` from the caller.
     *
     * @param lyt The layout to check.
     * @param spec The Boolean function(s) to implement.
     * @param params Parameters.
     * @param input_wires The input BDL wires of `lyt`.
     * @param output_wires The output BDL wires of `lyt`.
     * @param initialize_bii Whether to set up the input iterator. `verify_logic_match` passes `false` since it
     * checks a given charge distribution.
     */
    is_operational_impl(const layout& lyt, const std::vector<kitty::dynamic_truth_table>& spec,
                        const is_operational_params& params, const std::vector<bdl_wire>& input_wires,
                        const std::vector<bdl_wire>& output_wires, const bool initialize_bii = true) :
            sidb_layout{lyt},
            truth_table{spec},
            parameters{checked_parameters(params)},
            output_bdl_pairs{detect_bdl_pairs(lyt, dot_tag::OUTPUT,
                                              params.input_bdl_iterator_params.bdl_wire_params.bdl_pairs_params)},
            bii{initialize_bii ? bdl_input_iterator{lyt, params.input_bdl_iterator_params, input_wires} :
                                 bdl_input_iterator{layout{}}},
            input_bdl_wires{input_wires},
            output_bdl_wires{output_wires}
    {}
    /**
     * Takes the wires and the canvas of `lyt` from the caller.
     *
     * @param lyt The layout to check.
     * @param spec The Boolean function(s) to implement.
     * @param params Parameters.
     * @param input_wires The input BDL wires of `lyt`.
     * @param output_wires The output BDL wires of `lyt`.
     * @param c_lyt The canvas: the SiDBs of `lyt` whose charge states the pruning filters enumerate.
     */
    is_operational_impl(const layout& lyt, const std::vector<kitty::dynamic_truth_table>& spec,
                        const is_operational_params& params, const std::vector<bdl_wire>& input_wires,
                        const std::vector<bdl_wire>& output_wires, layout c_lyt) :
            sidb_layout{lyt},
            truth_table{spec},
            parameters{checked_parameters(params)},
            output_bdl_pairs{detect_bdl_pairs(lyt, dot_tag::OUTPUT,
                                              params.input_bdl_iterator_params.bdl_wire_params.bdl_pairs_params)},
            bii{lyt, params.input_bdl_iterator_params, input_wires},
            input_bdl_wires{input_wires},
            output_bdl_wires{output_wires},
            canvas_lyt{std::move(c_lyt)}
    {}
    /**
     * Detects the wires of `lyt` and takes the canvas from the caller.
     *
     * @param lyt The layout to check.
     * @param spec The Boolean function(s) to implement.
     * @param params Parameters.
     * @param c_lyt The canvas.
     */
    is_operational_impl(const layout& lyt, const std::vector<kitty::dynamic_truth_table>& spec,
                        const is_operational_params& params, layout c_lyt) :
            sidb_layout{lyt},
            truth_table{spec},
            parameters{checked_parameters(params)},
            output_bdl_pairs{detect_bdl_pairs(lyt, dot_tag::OUTPUT,
                                              params.input_bdl_iterator_params.bdl_wire_params.bdl_pairs_params)},
            bii{lyt, params.input_bdl_iterator_params},
            input_bdl_wires{
                detect_bdl_wires(lyt, params.input_bdl_iterator_params.bdl_wire_params, bdl_wire_selection::INPUT)},
            output_bdl_wires{
                detect_bdl_wires(lyt, params.input_bdl_iterator_params.bdl_wire_params, bdl_wire_selection::OUTPUT)},
            canvas_lyt{std::move(c_lyt)}
    {}
    /**
     * Takes one layout per input pattern instead of applying the patterns itself.
     *
     * @param input_pattern_lyts One layout per input pattern, pattern `0` first.
     * @param spec The Boolean function(s) to implement.
     * @param params Parameters.
     * @param input_wires The input BDL wires.
     * @param output_wires The output BDL wires.
     * @param c_lyt The canvas.
     */
    is_operational_impl(const std::vector<layout>&                     input_pattern_lyts,
                        const std::vector<kitty::dynamic_truth_table>& spec, const is_operational_params& params,
                        const std::vector<bdl_wire>& input_wires, const std::vector<bdl_wire>& output_wires,
                        layout c_lyt) :
            truth_table{spec},
            parameters{checked_parameters(params)},
            output_bdl_pairs{detect_bdl_pairs(input_pattern_lyts.front(), dot_tag::OUTPUT,
                                              params.input_bdl_iterator_params.bdl_wire_params.bdl_pairs_params)},
            // the input pattern layouts make the iterator redundant
            bii{layout{}},
            input_bdl_wires{input_wires},
            output_bdl_wires{output_wires},
            canvas_lyt{std::move(c_lyt)},
            input_pattern_layouts{&input_pattern_lyts}
    {}
    /**
     * Rejects an invalid I/O topology, then runs the pruning filters for one input pattern: positive charges,
     * physical infeasibility of the expected I/O charge states, and I/O instability. An empty canvas requires only
     * the topology check.
     *
     * @param input_pattern The input pattern.
     * @return The reason the layout is invalid, or `std::nullopt` if the filters accept it.
     * @throws std::invalid_argument If the filter cannot enumerate the output or canvas patterns.
     */
    [[nodiscard]] std::optional<layout_invalidity_reason> is_layout_invalid(const uint64_t input_pattern)
    {
        utils::check_deadline(parameters.deadline);
        if (!has_valid_bdl_configuration())
        {
            return layout_invalidity_reason::IO_INSTABILITY;
        }
        if (canvas_lyt.is_empty())
        {
            return std::nullopt;
        }

        // Each pattern count must fit in uint64_t. One canvas SiDB is dependent.
        if (output_bdl_wires.size() >= std::numeric_limits<uint64_t>::digits ||
            canvas_lyt.num_dots() > std::numeric_limits<uint64_t>::digits)
        {
            throw std::invalid_argument("SiDB filtering supports at most 63 output wires and 64 canvas SiDBs");
        }

        const auto& lyt_with_input_pattern = layout_with_input_pattern(input_pattern);

        const potential_landscape land{lyt_with_input_pattern, parameters.sim_params};

        const bool reject_positive = rejects_positive_charges(parameters);
        const bool positive_possible =
            (parameters.sim_params.base == 3 || reject_positive) && analysis::can_positive_charges_occur(land);
        if (reject_positive && positive_possible)
        {
            return layout_invalidity_reason::POTENTIAL_POSITIVE_CHARGES;
        }

        simulation::detail::simulation_state state{land, model::charge_state::NEGATIVE};
        if (state.base() == 3 && !positive_possible)
        {
            state.assign_base_number(2);
        }

        /** @brief Expected output bits for the current input pattern. */
        const auto output_index = synthesis::evaluate_output(truth_table, input_pattern);
        set_charge_distribution_of_input_pins(state, input_pattern);
        set_charge_distribution_of_output_pins(state, output_index);

        if (const auto physical_validity = is_physical_validity_feasible(state); physical_validity.has_value())
        {
            if (is_io_signal_unstable(state, truth_table.front().num_bits(), input_pattern, output_index,
                                      *physical_validity))
            {
                return layout_invalidity_reason::IO_INSTABILITY;
            }

            return std::nullopt;
        }

        return layout_invalidity_reason::PHYSICAL_INFEASIBILITY;
    }
    /**
     * Assesses the inputs and optionally retains their simulator results. Summary checks can discard a layout
     * during pruning before starting any simulation.
     *
     * @param operational_candidates_only Gate design needs evidence only for accepted gates. Prune all inputs
     * before simulation and stop on the first failure when this is true.
     * @return The assessment and the reason for the first non-operational input.
     */
    [[nodiscard]] std::pair<operational_assessment, non_operationality_reason>
    run(const bool operational_candidates_only = false)
    {
        utils::check_deadline(parameters.deadline);
        check_simulation_engine_support();
        operational_assessment assessment{};
        const bool assess_all       = !operational_candidates_only &&
                                      parameters.termination_cond ==
                                          is_operational_params::termination_condition::ALL_INPUT_COMBINATIONS_ASSESSED;
        const bool keep_simulations = parameters.simulation_results_retention ==
                                      is_operational_params::simulation_results_mode::KEEP_SIMULATION_RESULTS;
        const bool valid_topology   = has_valid_bdl_configuration();
        const bool filter_only =
            canvas_filtering_applicable && parameters.strategy_to_analyze_operational_status ==
                                               is_operational_params::operational_analysis_strategy::FILTER_ONLY;
        const auto num_inputs = truth_table.front().num_bits();

        const bool report_inputs = assess_all || keep_simulations;
        const bool prune_first   = !report_inputs || operational_candidates_only;
        if (prune_first)
        {
            if (!valid_topology)
            {
                return {operational_assessment{.status = operational_status::NON_OPERATIONAL},
                        non_operationality_reason::LOGIC_MISMATCH};
            }
            if (canvas_filtering_applicable)
            {
                for (uint64_t i = 0; i < num_inputs; ++i)
                {
                    if (is_layout_invalid(i))
                    {
                        return {operational_assessment{.status = operational_status::NON_OPERATIONAL},
                                non_operationality_reason::LOGIC_MISMATCH};
                    }
                }
                if (filter_only)
                {
                    return {std::move(assessment), non_operationality_reason::NONE};
                }
            }
        }

        if (report_inputs)
        {
            assessment.assessment_per_input.emplace();
            if (assess_all)
            {
                assessment.assessment_per_input->reserve(num_inputs);
            }
        }

        auto first_failure = non_operationality_reason::NONE;
        for (uint64_t i = 0; i < num_inputs; ++i)
        {
            utils::check_deadline(parameters.deadline);
            operational_assessment::operational_assessment_for_input row{};
            auto                                                     reason = non_operationality_reason::NONE;
            if (!valid_topology || (!prune_first && canvas_filtering_applicable && is_layout_invalid(i)))
            {
                reason = non_operationality_reason::LOGIC_MISMATCH;
            }
            else if (!filter_only)
            {
                reason = simulate_input(i, assessment.simulator_invocations,
                                        keep_simulations ? &row.simulation_results : nullptr);
            }

            if (reason != non_operationality_reason::NONE)
            {
                row.status        = operational_status::NON_OPERATIONAL;
                assessment.status = operational_status::NON_OPERATIONAL;
                if (first_failure == non_operationality_reason::NONE)
                {
                    first_failure = reason;
                }
            }
            if (assessment.assessment_per_input)
            {
                assessment.assessment_per_input->push_back(std::move(row));
            }
            if (!assess_all && reason != non_operationality_reason::NONE)
            {
                break;
            }
        }
        return {std::move(assessment), first_failure};
    }
    /**
     * Checks whether a charge distribution encodes the expected output for an input pattern, and, if kinks are
     * rejected, whether the wires are free of kinks. The positive-charge check of `run()` is not repeated here.
     *
     * @param cd The charge distribution to check.
     * @param input_pattern The input pattern it belongs to.
     * @return The status and, if non-operational, the reason.
     */
    [[nodiscard]] std::pair<operational_status, non_operationality_reason>
    verify_logic_match_of_cd(const charge_distribution& cd, const uint64_t input_pattern) const noexcept
    {
        if (output_bdl_pairs.size() != truth_table.size() || output_bdl_wires.size() != truth_table.size())
        {
            return {operational_status::NON_OPERATIONAL, non_operationality_reason::LOGIC_MISMATCH};
        }

        for (std::size_t output = 0; output < output_bdl_pairs.size(); ++output)
        {
            const auto upper = cd.get_charge_state(output_bdl_pairs[output].upper);
            const auto lower = cd.get_charge_state(output_bdl_pairs[output].lower);

            // if the output charge states are equal, the layout is not operational
            if (lower == upper)
            {
                return {operational_status::NON_OPERATIONAL, non_operationality_reason::LOGIC_MISMATCH};
            }

            if (kitty::get_bit(truth_table[output], input_pattern) != 0u)
            {
                if (!encodes_bit_one(cd, output_bdl_pairs[output], output_bdl_wires[output].port))
                {
                    return {operational_status::NON_OPERATIONAL, non_operationality_reason::LOGIC_MISMATCH};
                }
            }
            else if (!encodes_bit_zero(cd, output_bdl_pairs[output], output_bdl_wires[output].port))
            {
                return {operational_status::NON_OPERATIONAL, non_operationality_reason::LOGIC_MISMATCH};
            }
        }

        if (parameters.op_condition == is_operational_params::operational_condition::REJECT_KINKS)
        {
            assert(!input_bdl_wires.empty() && "No input wires provided.");
            assert(!output_bdl_wires.empty() && "No output wires provided.");
            assert((truth_table.size() == output_bdl_wires.size()) &&
                   "Number of truth tables and output BDL wires don't not match");

            if (check_existence_of_kinks_in_input_wires(cd, input_pattern) ||
                check_existence_of_kinks_in_output_wires(cd, input_pattern))
            {
                return {operational_status::NON_OPERATIONAL, non_operationality_reason::KINKS};
            }
        }

        return {operational_status::OPERATIONAL, non_operationality_reason::NONE};
    }
    /**
     * Simulates every input pattern and collects the non-operational ones with their reasons.
     *
     * @return The non-operational input patterns and the reason for each.
     */
    [[nodiscard]] std::vector<std::pair<uint64_t, non_operationality_reason>>
    determine_non_operational_input_patterns_and_non_operationality_reason()
    {
        utils::check_deadline(parameters.deadline);
        check_simulation_engine_support();
        std::vector<std::pair<uint64_t, non_operationality_reason>> non_operational{};

        if (!has_valid_bdl_configuration())
        {
            for (uint64_t i = 0; i < truth_table.front().num_bits(); ++i)
            {
                utils::check_deadline(parameters.deadline);
                non_operational.emplace_back(i, non_operationality_reason::LOGIC_MISMATCH);
            }

            return non_operational;
        }

        for (auto i = 0u; i < truth_table.front().num_bits(); ++i)
        {
            utils::check_deadline(parameters.deadline);
            const auto& lyt_with_input_pattern = layout_with_input_pattern(i);

            if (rejects_positive_charges(parameters) &&
                analysis::can_positive_charges_occur(lyt_with_input_pattern, parameters.sim_params))
            {
                non_operational.emplace_back(i, non_operationality_reason::POTENTIAL_POSITIVE_CHARGES);
                continue;
            }

            const auto simulation_results = physical_simulation_of_layout(lyt_with_input_pattern);

            if (simulation_results.charge_distributions.empty())
            {
                non_operational.emplace_back(i, non_operationality_reason::LOGIC_MISMATCH);
                continue;
            }

            for (const auto& gs : simulation_results.groundstates())
            {
                utils::check_deadline(parameters.deadline);
                const auto [op_status, non_op_reason] = verify_logic_match_of_cd(gs, i);

                if (op_status == operational_status::NON_OPERATIONAL)
                {
                    non_operational.emplace_back(i, non_op_reason);
                }
            }
        }

        return non_operational;
    }
    /**
     * Enumerates the charge states of the canvas SiDBs, with the remaining SiDBs' charges fixed as set in `state`,
     * and returns the lowest energy of a physically valid configuration. For a canvas of C dots the dependent dot
     * follows the others. This takes 2^(C-1) configurations in base 2 and 3^(C-1) when base 3 admits positive charges.
     *
     * @param state Simulation state over the layout with the current input pattern; the canvas charges are varied.
     * @return The minimum energy, or `std::nullopt` if no configuration is physically valid.
     * @throws std::invalid_argument if a canvas SiDB is absent from the state's layout.
     */
    [[nodiscard]] std::optional<double> is_physical_validity_feasible(simulation::detail::simulation_state& state)
    {
        assert(!canvas_lyt.is_empty() && "The canvas layout must not be empty.");

        const auto& lyt = state.landscape().get_layout();

        // the canvas SiDBs by their index in the layout; the first one is the dependent SiDB
        std::vector<std::size_t> canvas{};
        canvas.reserve(canvas_lyt.num_dots());

        for (const auto& site : canvas_lyt.sidbs())
        {
            const auto index = lyt.index_of(site);
            if (!index.has_value())
            {
                throw std::invalid_argument("canvas SiDB is not part of the layout");
            }
            canvas.push_back(*index);
        }

        state.assign_dependent_dot(canvas.front());

        auto min_energy = std::numeric_limits<double>::infinity();

        const auto     free_dots   = canvas | std::views::drop(1);
        constexpr auto keep_index  = simulation::detail::charge_index_mode::KEEP_CHARGE_INDEX;
        const auto     last_charge = state.base() == 3 ? model::charge_state::POSITIVE : model::charge_state::NEUTRAL;
        for (const auto i : free_dots)
        {
            state.assign_charge_state_by_index(i, model::charge_state::NEGATIVE, keep_index);
        }
        while (true)
        {
            utils::check_deadline(parameters.deadline);
            state.update_after_charge_change(simulation::detail::dependent_dot_mode::VARIABLE,
                                             simulation::detail::energy_calculation::KEEP_OLD_ENERGY_VALUE);

            if (state.is_physically_valid())
            {
                state.recompute_energy();

                if (state.energy() + utils::math::ERROR_MARGIN < min_energy)
                {
                    min_energy = state.energy();
                }
            }

            // Advance the canvas charges as base-2 or base-3 digits without packing them into an integer.
            const auto next = std::ranges::find_if(free_dots, [&](const auto i)
                                                   { return state.get_charge_state_by_index(i) != last_charge; });
            if (next == free_dots.end())
            {
                break;
            }
            for (const auto i : std::ranges::subrange{free_dots.begin(), next})
            {
                state.assign_charge_state_by_index(i, model::charge_state::NEGATIVE, keep_index);
            }
            const auto charge = state.get_charge_state_by_index(*next) == model::charge_state::NEGATIVE ?
                                    model::charge_state::NEUTRAL :
                                    model::charge_state::POSITIVE;
            state.assign_charge_state_by_index(*next, charge, keep_index);
        }

        if (std::isinf(min_energy))
        {
            return std::nullopt;
        }

        return min_energy;
    }
    /**
     * Sets the charge states of the input wires to encode an input pattern (the input pairs themselves are set by
     * the layout); every other SiDB becomes negative.
     *
     * @param state The state to modify.
     * @param current_input_index The input pattern.
     */
    void set_charge_distribution_of_input_pins(simulation::detail::simulation_state& state,
                                               const uint64_t                        current_input_index) const
    {
        state.assign_all_charge_states(model::charge_state::NEGATIVE,
                                       simulation::detail::charge_index_mode::KEEP_CHARGE_INDEX);

        const auto& lyt = state.landscape().get_layout();

        const auto number_of_input_wires = input_bdl_wires.size();

        for (std::size_t i = 0; i < number_of_input_wires; ++i)
        {
            const auto& wire = input_bdl_wires[number_of_input_wires - 1 - i];
            const bool  forward =
                wire.port.dir == fcn::port_direction::SOUTH || wire.port.dir == fcn::port_direction::EAST;
            const bool bit_set = (current_input_index & (uint64_t{1} << i)) != 0;

            // a set bit on a forward wire puts the neutral SiDB on top; a cleared bit or a backward wire flips that
            const bool upper_neutral = forward == bit_set;

            for (const auto& bdl : wire.pairs)
            {
                if (bdl.type == dot_tag::INPUT)
                {
                    continue;
                }

                assign(state, lyt, bdl.upper,
                       upper_neutral ? model::charge_state::NEUTRAL : model::charge_state::NEGATIVE);
                assign(state, lyt, bdl.lower,
                       upper_neutral ? model::charge_state::NEGATIVE : model::charge_state::NEUTRAL);
            }
        }
    }
    /**
     * Sets the charge states of the output wires to encode an output pattern.
     *
     * @param state The state to modify.
     * @param output_wire_index The output pattern.
     */
    void set_charge_distribution_of_output_pins(simulation::detail::simulation_state& state,
                                                const uint64_t                        output_wire_index) const
    {
        const auto& lyt = state.landscape().get_layout();

        for (std::size_t i = 0; i < output_bdl_wires.size(); ++i)
        {
            const auto& wire    = output_bdl_wires[i];
            const bool  forward = wire.port.dir == fcn::port_direction::SOUTH ||
                                  wire.port.dir == fcn::port_direction::EAST ||
                                  wire.port.dir == fcn::port_direction::NONE;
            const bool  bit_set = (output_wire_index & (uint64_t{1} << i)) != 0;

            const bool upper_neutral = forward == bit_set;

            for (const auto& bdl : wire.pairs)
            {
                // input pairs on an output wire keep the charge the input pattern gave them
                if (bit_set && wire.port.dir != fcn::port_direction::SOUTH &&
                    wire.port.dir != fcn::port_direction::EAST && bdl.type == dot_tag::INPUT)
                {
                    continue;
                }

                assign(state, lyt, bdl.upper,
                       upper_neutral ? model::charge_state::NEUTRAL : model::charge_state::NEGATIVE);
                assign(state, lyt, bdl.lower,
                       upper_neutral ? model::charge_state::NEGATIVE : model::charge_state::NEUTRAL);
            }
        }
    }
    /**
     * Checks whether any wrong I/O assignment has a physically valid configuration with lower energy than the
     * expected one.
     *
     * @param state Simulation state over the layout with the current input pattern.
     * @param max_input_pattern_index Number of input patterns.
     * @param input_pattern The current input pattern.
     * @param logical_correct_output_pattern The expected output pattern.
     * @param minimal_energy_of_physically_valid_layout The minimum energy of the expected I/O assignment.
     * @return `true` if a wrong assignment is energetically preferred.
     */
    [[nodiscard]] bool is_io_signal_unstable(simulation::detail::simulation_state& state,
                                             const uint64_t max_input_pattern_index, const uint64_t input_pattern,
                                             const uint64_t logical_correct_output_pattern,
                                             const double   minimal_energy_of_physically_valid_layout)
    {
        const uint64_t max_output_pattern_index{uint64_t{1} << output_bdl_wires.size()};
        for (uint64_t kink_states_input = 0; kink_states_input < max_input_pattern_index; ++kink_states_input)
        {
            for (uint64_t output_wire_index = 0; output_wire_index < max_output_pattern_index; ++output_wire_index)
            {
                if (output_wire_index == logical_correct_output_pattern && kink_states_input == input_pattern)
                {
                    continue;
                }

                set_charge_distribution_of_input_pins(state, kink_states_input);
                set_charge_distribution_of_output_pins(state, output_wire_index);

                if (const auto physical_validity = is_physical_validity_feasible(state);
                    physical_validity.has_value() &&
                    *physical_validity + utils::math::ERROR_MARGIN < minimal_energy_of_physically_valid_layout)
                {
                    return true;
                }
            }
        }

        return false;
    }

  private:
    /**
     * The layout to check.
     */
    const layout sidb_layout{};
    /**
     * The Boolean function(s) to implement.
     */
    const std::vector<kitty::dynamic_truth_table>& truth_table;
    /**
     * Parameters.
     */
    const is_operational_params parameters;
    /**
     * The output BDL pairs.
     */
    std::vector<bdl_pair> output_bdl_pairs;
    /**
     * Iterator over the input patterns.
     */
    bdl_input_iterator bii;
    /**
     * The input BDL wires.
     */
    std::vector<bdl_wire> input_bdl_wires;
    /**
     * The output BDL wires.
     */
    std::vector<bdl_wire> output_bdl_wires;
    /**
     * The canvas.
     */
    layout canvas_lyt{};
    /**
     * Whether the pruning filters apply: a canvas is given, the strategy asks for filtering, and kinks are rejected.
     */
    const bool canvas_filtering_applicable{detail::canvas_filtering_applicable(parameters, !canvas_lyt.is_empty())};
    /**
     * Caller-supplied layouts, one per input pattern, or `nullptr`.
     */
    const std::vector<layout>* input_pattern_layouts{nullptr};
    /**
     * @brief Simulates one input pattern and checks all its ground states against the specification.
     * @param input_pattern Binary input pattern.
     * @param invocations Counter incremented when the engine runs.
     * @param retained Destination for the complete engine result, or a null pointer to discard it.
     * @return The first failing ground state's reason, a precheck failure, or NONE if the pattern passes.
     */
    [[nodiscard]] non_operationality_reason simulate_input(const uint64_t input_pattern, std::size_t& invocations,
                                                           std::optional<result>* retained)
    {
        const auto& lyt = layout_with_input_pattern(input_pattern);
        if (rejects_positive_charges(parameters) && analysis::can_positive_charges_occur(lyt, parameters.sim_params))
        {
            return non_operationality_reason::POTENTIAL_POSITIVE_CHARGES;
        }
        ++invocations;
        auto simulation_results = physical_simulation_of_layout(lyt);
        auto reason = simulation_results.charge_distributions.empty() ? non_operationality_reason::LOGIC_MISMATCH :
                                                                        non_operationality_reason::NONE;
        for (const auto& gs : simulation_results.groundstates())
        {
            utils::check_deadline(parameters.deadline);
            reason = verify_logic_match_of_cd(gs, input_pattern).second;
            if (reason != non_operationality_reason::NONE)
            {
                break;
            }
        }
        if (retained != nullptr)
        {
            retained->emplace(std::move(simulation_results));
        }
        return reason;
    }
    /**
     * @brief Rejects layouts the selected simulation engine cannot simulate.
     *
     * @throws std::invalid_argument if QuickSim is selected for a layout with charged defects.
     */
    void check_simulation_engine_support() const
    {
        if (parameters.sim_engine == engine::QUICKSIM &&
            (input_pattern_layouts != nullptr ?
                 std::ranges::any_of(*input_pattern_layouts, &layout::num_charged_defects) :
                 sidb_layout.num_charged_defects() > 0))
        {
            throw std::invalid_argument("QuickSim does not support charged defects");
        }
    }
    /**
     * Whether the input and output BDL topology supports the requested Boolean function.
     *
     * @return `true` if every input pattern and output can be evaluated.
     */
    [[nodiscard]] bool has_valid_bdl_configuration() const noexcept
    {
        return (input_pattern_layouts != nullptr || bii.is_valid()) &&
               input_bdl_wires.size() == truth_table.front().num_vars() &&
               output_bdl_pairs.size() == truth_table.size() && output_bdl_wires.size() == truth_table.size();
    }
    /**
     * Assigns a charge state to the SiDB at `site` without touching the charge index.
     *
     * @param state The state to modify.
     * @param lyt The state's layout.
     * @param site The site.
     * @param cs The charge state.
     */
    static void assign(simulation::detail::simulation_state& state, const layout& lyt, const lattice_site& site,
                       const model::charge_state cs)
    {
        if (const auto index = lyt.index_of(site); index.has_value())
        {
            state.assign_charge_state_by_index(*index, cs, simulation::detail::charge_index_mode::KEEP_CHARGE_INDEX);
        }
    }
    /**
     * The layout with an input pattern applied.
     *
     * @param input_pattern The input pattern.
     * @return The layout.
     */
    [[nodiscard]] const layout& layout_with_input_pattern(const uint64_t input_pattern) noexcept
    {
        if (input_pattern_layouts != nullptr)
        {
            assert(input_pattern < input_pattern_layouts->size() && "input pattern out of range");

            return (*input_pattern_layouts)[input_pattern];
        }

        bii = input_pattern;

        return *bii;
    }
    /**
     * Simulates the layout with the configured engine.
     *
     * @param lyt_with_input_pattern The layout to simulate.
     * @return The simulation result; empty if the engine found no valid configuration.
     */
    [[nodiscard]] result physical_simulation_of_layout(const layout& lyt_with_input_pattern) const
    {
        if (parameters.sim_engine == engine::EXGS)
        {
            return engines::exhaustive_ground_state_simulation(lyt_with_input_pattern, parameters.sim_params, {},
                                                               parameters.deadline);
        }
        if (parameters.sim_engine == engine::QUICKEXACT)
        {
            const engines::quickexact_params qe_params{
                .sim_params            = parameters.sim_params,
                .base_number_detection = engines::quickexact_params::automatic_base_number_detection::OFF,
                .deadline              = parameters.deadline};

            return engines::quickexact(lyt_with_input_pattern, qe_params);
        }
#if (FICTION_ALGLIB_ENABLED)
        if (parameters.sim_engine == engine::CLUSTERCOMPLETE)
        {
            const engines::clustercomplete_params cc_params{.sim_params = parameters.sim_params};

            return engines::clustercomplete(lyt_with_input_pattern, cc_params);
        }
#endif  // FICTION_ALGLIB_ENABLED
        if (parameters.sim_engine == engine::QUICKSIM)
        {
            if (parameters.sim_params.base != 2)
            {
                throw std::invalid_argument("QuickSim does not support base-3 operational simulation");
            }

            const engines::quicksim_params qs_params{.sim_params      = parameters.sim_params,
                                                     .iteration_steps = 500,
                                                     .alpha           = 0.6,
                                                     .deadline        = parameters.deadline};

            if (const auto qs_result = engines::quicksim(lyt_with_input_pattern, qs_params); qs_result.has_value())
            {
                return *qs_result;
            }

            return result{};
        }

        assert(false && "unsupported simulation engine");

        return result{};
    }
    /**
     * Whether any pair of an input wire (the input pairs aside) does not encode the bit of the input pattern.
     *
     * @param cd The charge distribution.
     * @param current_input_index The input pattern.
     * @return `true` if a kink exists.
     */
    [[nodiscard]] bool check_existence_of_kinks_in_input_wires(const charge_distribution& cd,
                                                               const uint64_t current_input_index) const noexcept
    {
        return std::ranges::any_of(input_bdl_wires | std::views::reverse,
                                   [&cd, &current_input_index, i = 0u](const auto& wire) mutable
                                   {
                                       const auto current_bit_set = (current_input_index & (uint64_t{1} << i++)) != 0;

                                       return std::ranges::any_of(wire.pairs,
                                                                  [&cd, current_bit_set, &wire](const auto& bdl)
                                                                  {
                                                                      if (bdl.type == dot_tag::INPUT)
                                                                      {
                                                                          return false;
                                                                      }
                                                                      if (current_bit_set)
                                                                      {
                                                                          return !encodes_bit_one(cd, bdl, wire.port);
                                                                      }
                                                                      return !encodes_bit_zero(cd, bdl, wire.port);
                                                                  });
                                   });
    }
    /**
     * Whether any pair of an output wire does not encode the expected output bit.
     *
     * @param cd The charge distribution.
     * @param current_input_index The input pattern.
     * @return `true` if a kink exists.
     */
    [[nodiscard]] bool check_existence_of_kinks_in_output_wires(const charge_distribution& cd,
                                                                const uint64_t current_input_index) const noexcept
    {
        for (std::size_t i = 0; i < output_bdl_wires.size(); ++i)
        {
            for (const auto& bdl : output_bdl_wires[i].pairs)
            {
                if (kitty::get_bit(truth_table[i], current_input_index) != 0u)
                {
                    if (!encodes_bit_one(cd, bdl, output_bdl_wires[i].port))
                    {
                        return true;
                    }
                }
                else if (!encodes_bit_zero(cd, bdl, output_bdl_wires[i].port))
                {
                    return true;
                }
            }
        }

        return false;
    }
    /**
     * Whether a BDL pair encodes bit `0` given the wire's port direction.
     *
     * @param cd The charge distribution.
     * @param bdl The pair.
     * @param port The wire's port.
     * @return `true` if the pair encodes `0`.
     */
    [[nodiscard]] static bool encodes_bit_zero(const charge_distribution& cd, const bdl_pair& bdl,
                                               const fcn::port_direction port) noexcept
    {
        if (port.dir == fcn::port_direction::SOUTH || port.dir == fcn::port_direction::EAST ||
            port.dir == fcn::port_direction::NONE)
        {
            return cd.get_charge_state(bdl.upper) == model::charge_state::NEGATIVE &&
                   cd.get_charge_state(bdl.lower) == model::charge_state::NEUTRAL;
        }

        return cd.get_charge_state(bdl.upper) == model::charge_state::NEUTRAL &&
               cd.get_charge_state(bdl.lower) == model::charge_state::NEGATIVE;
    }
    /**
     * Whether a BDL pair encodes bit `1` given the wire's port direction.
     *
     * @param cd The charge distribution.
     * @param bdl The pair.
     * @param port The wire's port.
     * @return `true` if the pair encodes `1`.
     */
    [[nodiscard]] static bool encodes_bit_one(const charge_distribution& cd, const bdl_pair& bdl,
                                              const fcn::port_direction port) noexcept
    {
        if (port.dir == fcn::port_direction::SOUTH || port.dir == fcn::port_direction::EAST ||
            port.dir == fcn::port_direction::NONE)
        {
            return cd.get_charge_state(bdl.upper) == model::charge_state::NEUTRAL &&
                   cd.get_charge_state(bdl.lower) == model::charge_state::NEGATIVE;
        }

        return cd.get_charge_state(bdl.upper) == model::charge_state::NEGATIVE &&
               cd.get_charge_state(bdl.lower) == model::charge_state::NEUTRAL;
    }
};

/**
 * Collects the logic dots of a layout into a canvas layout on the same lattice.
 *
 * @param lyt The layout.
 * @return A layout holding only the logic dots of `lyt`.
 */
[[nodiscard]] inline layout canvas_of(const layout& lyt)
{
    layout canvas{lyt.get_lattice()};

    for (const auto& c : lyt.dots_with_tag(dot_tag::LOGIC))
    {
        canvas.assign_sidb(c, dot_tag::LOGIC);
    }

    return canvas;
}
/**
 * @brief Checks that a specification has truth tables with a common variable count.
 *
 * @param spec The specification.
 * @throws std::invalid_argument if `spec` is empty or the truth tables have different variable counts.
 */
inline void check_specification(const std::vector<kitty::dynamic_truth_table>& spec)
{
    if (spec.empty())
    {
        throw std::invalid_argument("spec is empty");
    }
    if (std::ranges::adjacent_find(spec, std::not_equal_to{}, &kitty::dynamic_truth_table::num_vars) != spec.cend())
    {
        throw std::invalid_argument("truth tables must have the same number of variables");
    }
}
/**
 * Sanity checks shared by every entry point.
 *
 * @param lyt The layout.
 * @param spec The specification.
 * @throws std::invalid_argument if `spec` is empty or truth-table variable counts differ.
 */
inline void check_arguments([[maybe_unused]] const layout& lyt, const std::vector<kitty::dynamic_truth_table>& spec)
{
    check_specification(spec);
    assert(lyt.num_pis() > 0 && "lyt needs input dots");
    assert(lyt.num_pos() > 0 && "lyt needs output dots");
}
/**
 * Builds the implementation for a layout with optional wires and canvas: the canvas defaults to the layout's logic
 * dots.
 *
 * @param lyt The layout.
 * @param spec The specification.
 * @param params Parameters.
 * @param input_wires The input wires, or `std::nullopt` to detect them.
 * @param output_wires The output wires, or `std::nullopt` to detect them.
 * @param canvas_lyt The canvas, or `std::nullopt` to use the logic dots.
 * @return The implementation object.
 */
[[nodiscard]] inline is_operational_impl
make_impl(const layout& lyt, const std::vector<kitty::dynamic_truth_table>& spec, const is_operational_params& params,
          const std::optional<std::vector<bdl_wire>>& input_wires,
          const std::optional<std::vector<bdl_wire>>& output_wires, const std::optional<layout>& canvas_lyt)
{
    const auto canvas = canvas_lyt.has_value() ? *canvas_lyt : canvas_of(lyt);

    if (input_wires.has_value() && output_wires.has_value())
    {
        if (!canvas.is_empty())
        {
            return is_operational_impl{lyt, spec, params, *input_wires, *output_wires, canvas};
        }

        return is_operational_impl{lyt, spec, params, *input_wires, *output_wires};
    }

    if (!canvas.is_empty())
    {
        return is_operational_impl{lyt, spec, params, canvas};
    }

    return is_operational_impl{lyt, spec, params};
}
/**
 * Collects the input patterns whose simulation results satisfy the operational check.
 *
 * @param p The implementation object.
 * @param num_patterns The number of input patterns.
 * @return All patterns that are operational.
 */
[[nodiscard]] inline std::set<uint64_t> operational_patterns_of(is_operational_impl& p, const uint64_t num_patterns)
{
    std::set<uint64_t> input_patterns{};

    for (uint64_t i = 0; i < num_patterns; ++i)
    {
        input_patterns.insert(i);
    }

    for (const auto& [input_pattern, _] : p.determine_non_operational_input_patterns_and_non_operationality_reason())
    {
        input_patterns.erase(input_pattern);
    }

    return input_patterns;
}
/**
 * The input patterns that kinks render non-operational.
 *
 * @param p The implementation object, configured to reject kinks.
 * @return The kink-induced non-operational patterns.
 */
[[nodiscard]] inline std::set<uint64_t> kink_patterns_of(is_operational_impl& p)
{
    std::set<uint64_t> patterns{};

    for (const auto& [input_pattern, reason] :
         p.determine_non_operational_input_patterns_and_non_operationality_reason())
    {
        if (reason == non_operationality_reason::KINKS)
        {
            patterns.insert(input_pattern);
        }
    }

    return patterns;
}

}  // namespace detail

/**
 * Determines whether an SiDB layout implements the given Boolean function(s). Every input pattern is applied to the
 * input BDL pairs, the ground states are simulated with the configured engine, and the charge states of the output
 * BDL pairs are compared with the expected truth-table entries. If the layout carries logic dots, they form the
 * canvas of the pruning filters that run before any simulation whenever the parameters ask for filtering and reject
 * kinks. When per-input evidence is requested, assess each pattern in binary order and retain the prefix through
 * the first failure, or every pattern in exhaustive mode. Filtered inputs have no simulation result. QuickSim
 * rejects charged defects before topology and filtering checks and requires base 2 for simulation.
 *
 * @param lyt The layout to check.
 * @param spec The Boolean function(s) it has to implement.
 * @param params Parameters.
 * @return The status, simulator invocation count, and any requested per-input assessments.
 * @throws std::invalid_argument if `spec` is empty, truth-table variable counts differ, QuickSim encounters charged
 * defects, or a QuickSim simulation requests base 3.
 */
[[nodiscard]] inline operational_assessment assess_operationality(const layout&                                  lyt,
                                                                  const std::vector<kitty::dynamic_truth_table>& spec,
                                                                  const is_operational_params& params = {})
{
    detail::check_arguments(lyt, spec);

    auto p = detail::make_impl(lyt, spec, params, std::nullopt, std::nullopt, std::nullopt);

    return p.run().first;
}
/**
 * Like the overload above, with the BDL wires and, optionally, the canvas given by the caller.
 *
 * @param lyt The layout to check.
 * @param spec The Boolean function(s) it has to implement.
 * @param params Parameters.
 * @param input_bdl_wire The input BDL wires of `lyt`.
 * @param output_bdl_wire The output BDL wires of `lyt`.
 * @param canvas_lyt The canvas; defaults to the logic dots of `lyt`.
 * @return The status, simulator invocation count, and any requested per-input assessments.
 * @throws std::invalid_argument if filtering with rejected kinks encounters a canvas site absent from the layout,
 * `spec` is empty, truth-table variable counts differ, QuickSim encounters charged
 * defects, or a QuickSim simulation requests base 3.
 */
[[nodiscard]] inline operational_assessment
assess_operationality(const layout& lyt, const std::vector<kitty::dynamic_truth_table>& spec,
                      const is_operational_params& params, const std::vector<bdl_wire>& input_bdl_wire,
                      const std::vector<bdl_wire>& output_bdl_wire,
                      const std::optional<layout>& canvas_lyt = std::nullopt)
{
    detail::check_arguments(lyt, spec);

    auto p = detail::make_impl(lyt, spec, params, input_bdl_wire, output_bdl_wire, canvas_lyt);

    return p.run().first;
}
/**
 * Like the overloads above, but with one layout per input pattern given by the caller instead of applying the
 * patterns to the input BDL pairs.
 *
 * @param input_pattern_layouts One layout per input pattern, pattern `0` first.
 * @param spec The Boolean function(s) to implement.
 * @param params Parameters.
 * @param input_bdl_wire The input BDL wires.
 * @param output_bdl_wire The output BDL wires.
 * @param canvas_lyt The canvas; defaults to the logic dots of the first layout.
 * @return The status, simulator invocation count, and any requested per-input assessments.
 * @throws std::invalid_argument if filtering with rejected kinks encounters a canvas site absent from the layout,
 * `spec` is empty, truth-table variable counts differ, the layout count does not
 * match the number of patterns, QuickSim encounters charged defects, or a QuickSim simulation requests base 3.
 */
[[nodiscard]] inline operational_assessment
assess_operationality(const std::vector<layout>&                     input_pattern_layouts,
                      const std::vector<kitty::dynamic_truth_table>& spec, const is_operational_params& params,
                      const std::vector<bdl_wire>& input_bdl_wire, const std::vector<bdl_wire>& output_bdl_wire,
                      const std::optional<layout>& canvas_lyt = std::nullopt)
{
    detail::check_specification(spec);
    if (input_pattern_layouts.size() != spec.front().num_bits())
    {
        throw std::invalid_argument(
            fmt::format("expected {} input pattern layouts for a {}-input specification, but got {}",
                        spec.front().num_bits(), spec.front().num_vars(), input_pattern_layouts.size()));
    }
    const auto canvas = canvas_lyt.has_value() ? *canvas_lyt : detail::canvas_of(input_pattern_layouts.front());

    detail::is_operational_impl p{input_pattern_layouts, spec, params, input_bdl_wire, output_bdl_wire, canvas};

    return p.run().first;
}
/**
 * Checks whether an SiDB layout implements the given Boolean functions. Simulation compares ground-state output
 * charges with the truth tables for each input pattern. Filtering requires kink rejection and a nonempty canvas,
 * which defaults to the logic dots. When filtering applies, `FILTER_ONLY` accepts layouts that pass the filters
 * without simulation and can yield false positives. Otherwise it falls back to simulation.
 * Filtering supports at most 63 output wires and 64 canvas SiDBs.
 * QuickSim rejects charged defects before topology and filtering checks and requires base 2 for simulation.
 *
 * @param lyt The layout to check.
 * @param spec The Boolean function(s) it has to implement.
 * @param params Parameters.
 * @return The operational status and the number of simulator invocations.
 * @throws std::invalid_argument If filtering requires more than 63 output wires or 64 canvas SiDBs.
 * @throws std::invalid_argument if `spec` is empty, truth-table variable counts differ, QuickSim encounters charged
 * defects, or a QuickSim simulation requests base 3.
 */
[[nodiscard]] inline std::pair<operational_status, std::size_t>
is_operational(const layout& lyt, const std::vector<kitty::dynamic_truth_table>& spec,
               const is_operational_params& params = {})
{
    const auto assessment = assess_operationality(lyt, spec, params);
    return {assessment.status, assessment.simulator_invocations};
}
/**
 * Like the overload above, with the BDL wires and, optionally, the canvas given by the caller.
 *
 * @param lyt The layout to check.
 * @param spec The Boolean function(s) it has to implement.
 * @param params Parameters.
 * @param input_bdl_wire The input BDL wires of `lyt`.
 * @param output_bdl_wire The output BDL wires of `lyt`.
 * @param canvas_lyt The canvas; defaults to the logic dots of `lyt`.
 * @return The operational status and the number of simulator invocations.
 * @throws std::invalid_argument If filtering requires more than 63 output wires or 64 canvas SiDBs.
 * @throws std::invalid_argument if filtering with rejected kinks encounters a canvas site absent from the layout,
 * `spec` is empty, truth-table variable counts differ, QuickSim encounters charged
 * defects, or a QuickSim simulation requests base 3.
 */
[[nodiscard]] inline std::pair<operational_status, std::size_t>
is_operational(const layout& lyt, const std::vector<kitty::dynamic_truth_table>& spec,
               const is_operational_params& params, const std::vector<bdl_wire>& input_bdl_wire,
               const std::vector<bdl_wire>& output_bdl_wire, const std::optional<layout>& canvas_lyt = std::nullopt)
{
    const auto assessment = assess_operationality(lyt, spec, params, input_bdl_wire, output_bdl_wire, canvas_lyt);
    return {assessment.status, assessment.simulator_invocations};
}
/**
 * Like the overloads above, but with one layout per input pattern given by the caller instead of applying the
 * patterns to the input BDL pairs.
 *
 * @param input_pattern_layouts One layout per input pattern, pattern `0` first.
 * @param spec The Boolean function(s) to implement.
 * @param params Parameters.
 * @param input_bdl_wire The input BDL wires.
 * @param output_bdl_wire The output BDL wires.
 * @param canvas_lyt The canvas; defaults to the logic dots of the first layout.
 * @return The operational status and the number of simulator invocations.
 * @throws std::invalid_argument If filtering requires more than 63 output wires or 64 canvas SiDBs.
 * @throws std::invalid_argument if filtering with rejected kinks encounters a canvas site absent from the layout,
 * `spec` is empty, truth-table variable counts differ, the layout count does not
 * match the number of patterns, QuickSim encounters charged defects, or a QuickSim simulation requests base 3.
 */
[[nodiscard]] inline std::pair<operational_status, std::size_t>
is_operational(const std::vector<layout>& input_pattern_layouts, const std::vector<kitty::dynamic_truth_table>& spec,
               const is_operational_params& params, const std::vector<bdl_wire>& input_bdl_wire,
               const std::vector<bdl_wire>& output_bdl_wire, const std::optional<layout>& canvas_lyt = std::nullopt)
{
    const auto assessment =
        assess_operationality(input_pattern_layouts, spec, params, input_bdl_wire, output_bdl_wire, canvas_lyt);
    return {assessment.status, assessment.simulator_invocations};
}
/**
 * Determines the input patterns for which the layout is operational.
 *
 * @param lyt The layout to check.
 * @param spec The Boolean function(s) it has to implement.
 * @param params Parameters.
 * @return The operational input patterns.
 * @throws std::invalid_argument if `spec` is empty, truth-table variable counts differ, QuickSim encounters charged
 * defects, or a QuickSim simulation requests base 3.
 */
[[nodiscard]] inline std::set<uint64_t> operational_input_patterns(const layout&                                  lyt,
                                                                   const std::vector<kitty::dynamic_truth_table>& spec,
                                                                   const is_operational_params& params = {})
{
    detail::check_arguments(lyt, spec);

    detail::is_operational_impl p{lyt, spec, params};

    return detail::operational_patterns_of(p, spec.front().num_bits());
}
/**
 * Like the overload above, with the BDL wires and, optionally, the canvas given by the caller.
 *
 * @param lyt The layout to check.
 * @param spec The Boolean function(s) it has to implement.
 * @param params Parameters.
 * @param input_bdl_wire The input BDL wires of `lyt`.
 * @param output_bdl_wire The output BDL wires of `lyt`.
 * @param canvas_lyt The canvas; defaults to none.
 * @return The operational input patterns.
 * @throws std::invalid_argument if `spec` is empty, truth-table variable counts differ, QuickSim encounters charged
 * defects, or a QuickSim simulation requests base 3.
 */
[[nodiscard]] inline std::set<uint64_t>
operational_input_patterns(const layout& lyt, const std::vector<kitty::dynamic_truth_table>& spec,
                           const is_operational_params& params, const std::vector<bdl_wire>& input_bdl_wire,
                           const std::vector<bdl_wire>& output_bdl_wire,
                           const std::optional<layout>& canvas_lyt = std::nullopt)
{
    detail::check_arguments(lyt, spec);

    if (canvas_lyt.has_value())
    {
        detail::is_operational_impl p{lyt, spec, params, input_bdl_wire, output_bdl_wire, *canvas_lyt};

        return detail::operational_patterns_of(p, spec.front().num_bits());
    }

    detail::is_operational_impl p{lyt, spec, params, input_bdl_wire, output_bdl_wire};

    return detail::operational_patterns_of(p, spec.front().num_bits());
}
/**
 * Determines the input patterns for which kinks render the layout non-operational.
 *
 * @param lyt The layout to check.
 * @param spec The Boolean function(s) it has to implement.
 * @param params Parameters; kinks are rejected regardless of `params.op_condition`.
 * @return The kink-induced non-operational input patterns.
 * @throws std::invalid_argument if `spec` is empty, truth-table variable counts differ, QuickSim encounters charged
 * defects, or a QuickSim simulation requests base 3.
 */
[[nodiscard]] inline std::set<uint64_t>
kink_induced_non_operational_input_patterns(const layout& lyt, const std::vector<kitty::dynamic_truth_table>& spec,
                                            const is_operational_params& params = {})
{
    detail::check_arguments(lyt, spec);

    is_operational_params params_with_rejecting_kinks = params;
    params_with_rejecting_kinks.op_condition          = is_operational_params::operational_condition::REJECT_KINKS;

    detail::is_operational_impl p{lyt, spec, params_with_rejecting_kinks};

    return detail::kink_patterns_of(p);
}
/**
 * Like the overload above, with the BDL wires and, optionally, the canvas given by the caller.
 *
 * @param lyt The layout to check.
 * @param spec The Boolean function(s) it has to implement.
 * @param params Parameters; kinks are rejected regardless of `params.op_condition`.
 * @param input_bdl_wire The input BDL wires of `lyt`.
 * @param output_bdl_wire The output BDL wires of `lyt`.
 * @param canvas_lyt The canvas; defaults to none.
 * @return The kink-induced non-operational input patterns.
 * @throws std::invalid_argument if `spec` is empty, truth-table variable counts differ, QuickSim encounters charged
 * defects, or a QuickSim simulation requests base 3.
 */
[[nodiscard]] inline std::set<uint64_t> kink_induced_non_operational_input_patterns(
    const layout& lyt, const std::vector<kitty::dynamic_truth_table>& spec, const is_operational_params& params,
    const std::vector<bdl_wire>& input_bdl_wire, const std::vector<bdl_wire>& output_bdl_wire,
    const std::optional<layout>& canvas_lyt = std::nullopt)
{
    detail::check_arguments(lyt, spec);

    is_operational_params params_with_rejecting_kinks = params;
    params_with_rejecting_kinks.op_condition          = is_operational_params::operational_condition::REJECT_KINKS;

    if (canvas_lyt.has_value())
    {
        detail::is_operational_impl p{lyt,        spec, params_with_rejecting_kinks, input_bdl_wire, output_bdl_wire,
                                      *canvas_lyt};

        return detail::kink_patterns_of(p);
    }

    detail::is_operational_impl p{lyt, spec, params_with_rejecting_kinks, input_bdl_wire, output_bdl_wire};

    return detail::kink_patterns_of(p);
}
/**
 * Determines whether kinks are the reason the layout is non-operational.
 *
 * @param lyt The layout to check.
 * @param spec The Boolean function(s) it has to implement.
 * @param params Parameters; kinks are rejected regardless of `params.op_condition`.
 * @return `true` if the layout is non-operational because of kinks.
 * @throws std::invalid_argument if `spec` is empty, truth-table variable counts differ, QuickSim encounters charged
 * defects, or a QuickSim simulation requests base 3.
 */
[[nodiscard]] inline bool is_kink_induced_non_operational(const layout&                                  lyt,
                                                          const std::vector<kitty::dynamic_truth_table>& spec,
                                                          const is_operational_params&                   params = {})
{
    detail::check_arguments(lyt, spec);

    is_operational_params params_with_rejecting_kinks = params;
    params_with_rejecting_kinks.op_condition          = is_operational_params::operational_condition::REJECT_KINKS;

    detail::is_operational_impl p{lyt, spec, params_with_rejecting_kinks};

    const auto [assessment, non_op_reason] = p.run();

    return assessment.status == operational_status::NON_OPERATIONAL &&
           non_op_reason == detail::non_operationality_reason::KINKS;
}
/**
 * Like the overload above, with the BDL wires and, optionally, the canvas given by the caller.
 *
 * @param lyt The layout to check.
 * @param spec The Boolean function(s) it has to implement.
 * @param params Parameters; kinks are rejected regardless of `params.op_condition`.
 * @param input_bdl_wire The input BDL wires of `lyt`.
 * @param output_bdl_wire The output BDL wires of `lyt`.
 * @param canvas_lyt The canvas; defaults to none.
 * @return `true` if the layout is non-operational because of kinks.
 * @throws std::invalid_argument if filtering encounters a canvas site absent from the layout,
 * `spec` is empty, truth-table variable counts differ, QuickSim encounters charged
 * defects, or a QuickSim simulation requests base 3.
 */
[[nodiscard]] inline bool is_kink_induced_non_operational(const layout&                                  lyt,
                                                          const std::vector<kitty::dynamic_truth_table>& spec,
                                                          const is_operational_params&                   params,
                                                          const std::vector<bdl_wire>&                   input_bdl_wire,
                                                          const std::vector<bdl_wire>& output_bdl_wire,
                                                          const std::optional<layout>& canvas_lyt = std::nullopt)
{
    detail::check_arguments(lyt, spec);

    is_operational_params params_with_rejecting_kinks = params;
    params_with_rejecting_kinks.op_condition          = is_operational_params::operational_condition::REJECT_KINKS;

    const auto run = [&](auto& p)
    {
        const auto [assessment, non_op_reason] = p.run();

        return assessment.status == operational_status::NON_OPERATIONAL &&
               non_op_reason == detail::non_operationality_reason::KINKS;
    };

    if (canvas_lyt.has_value())
    {
        detail::is_operational_impl p{lyt,        spec, params_with_rejecting_kinks, input_bdl_wire, output_bdl_wire,
                                      *canvas_lyt};

        return run(p);
    }

    detail::is_operational_impl p{lyt, spec, params_with_rejecting_kinks, input_bdl_wire, output_bdl_wire};

    return run(p);
}

}  // namespace fiction::sidb::simulation::logic
