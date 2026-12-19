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
 * @brief Temperature above which an SiDB layout stops behaving as intended.
 * @author Jan Drewniok (Drewniok)
 * @author Marcel Walter (marcelwa)
 * @author Willem Lambooy (wlambooy)
 * @author Simon Hofmann (simon1hofmann)
 */

#pragma once

#include "fiction/technology/sidb/layout.hpp"
#include "fiction/technology/sidb/model/simulation_parameters.hpp"
#include "fiction/technology/sidb/simulation/analysis/calculate_energy_and_state_type.hpp"
#include "fiction/technology/sidb/simulation/analysis/can_positive_charges_occur.hpp"
#include "fiction/technology/sidb/simulation/analysis/energy_distribution.hpp"
#include "fiction/technology/sidb/simulation/analysis/occupation_probability_of_excited_states.hpp"
#include "fiction/technology/sidb/simulation/engine.hpp"
#include "fiction/technology/sidb/simulation/engines/clustercomplete.hpp"
#include "fiction/technology/sidb/simulation/engines/exhaustive_ground_state_simulation.hpp"
#include "fiction/technology/sidb/simulation/engines/quickexact.hpp"
#include "fiction/technology/sidb/simulation/engines/quicksim.hpp"
#include "fiction/technology/sidb/simulation/logic/bdl_input_iterator.hpp"
#include "fiction/technology/sidb/simulation/logic/detect_bdl_pairs.hpp"
#include "fiction/technology/sidb/simulation/logic/detect_bdl_wires.hpp"
#include "fiction/technology/sidb/simulation/logic/is_operational.hpp"
#include "fiction/technology/sidb/simulation/logic/verify_logic_match.hpp"
#include "fiction/technology/sidb/simulation/result.hpp"
#include "fiction/utils/execution_timeout.hpp"
#include "fiction/utils/math/math_utils.hpp"
#include "fiction/utils/progress.hpp"

#include <fmt/format.h>
#include <kitty/dynamic_truth_table.hpp>
#include <mockturtle/utils/stopwatch.hpp>

#include <algorithm>
#include <cassert>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <iostream>
#include <limits>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

namespace fiction::sidb::simulation::analysis
{

/**
 * This struct stores the parameters for the *Critical Temperature* algorithm.
 */
struct critical_temperature_params
{
    /**
     * Operational parameters. Their timeout bounds the entire temperature calculation, including every input pattern
     * and temperature step. Finite budgets reject ClusterComplete and throw `utils::timeout_error` on expiration.
     */
    sidb::simulation::logic::is_operational_params operational_params{};
    /**
     * Minimum probability of correct operation for a gate, or of ground-state occupation for a non-gate
     * simulation. The critical temperature is the first temperature at which the probability falls below
     * this threshold.
     */
    double confidence_level{0.99};
    /**
     * Maximum simulation temperature beyond which no simulation will be conducted (~ 126 °C by default) (unit: K).
     * Must be nonnegative and fit the centikelvin iteration range.
     */
    double max_temperature{400};
    /**
     * Number of iteration steps for the *QuickSim* algorithm (only applicable if engine == QUICKSIM).
     */
    uint64_t iteration_steps{80};
    /**
     * Alpha parameter for the *QuickSim* algorithm (only applicable if engine == QUICKSIM).
     */
    double alpha{0.7};
    /**
     * Callback that receives the number of simulated input patterns (gate-based) or the progress of the physical
     * simulation (non-gate-based).
     */
    utils::progress_callback on_progress{};
    /** @brief Reports logical worker activity with a fixed worker count for each invocation. */
    utils::worker_progress_callback on_worker_progress{};
};

/**
 * This struct stores the result of the temperature simulation.
 */
struct critical_temperature_stats
{
    /**
     * The total runtime of the critical temperature computation.
     */
    mockturtle::stopwatch<>::duration time_total{0};
    /**
     * All parameters for physical SiDB simulations.
     */
    sidb::model::simulation_parameters sim_params{};
    /**
     * Name of the algorithm used to compute the physically valid charge distributions.
     */
    std::string algorithm_name{};
    /**
     * Number of physically valid charge configurations in the last nonempty simulation.
     */
    uint64_t num_valid_lyt{};
    /**
     * Minimum energy gap in meV to an erroneous excited state, or to the first excited state for a non-gate
     * simulation. The value is infinite if no such gap was found.
     */
    double energy_between_ground_state_and_first_erroneous = std::numeric_limits<double>::infinity();
    /**
     * Number of physical simulations performed. Gate-based simulation makes at most one call per input pattern.
     * Non-gate-based simulation makes one call.
     */
    std::size_t num_simulator_invocations{0};
    /**
     * Prints the simulation results to the given output stream.
     *
     * @param out Output stream.
     */
    void report(std::ostream& out = std::cout) const
    {
        if (num_valid_lyt != 0)
        {
            out << fmt::format("'# of physically valid charge configurations': {} | Energy between ground state and "
                               "first erroneous in meV: {}\n",
                               num_valid_lyt, energy_between_ground_state_and_first_erroneous);
        }
        else
        {
            out << "no state found | if two-state simulation was used, try re-running with three states\n";
        }

        out << "_____________________________________________________\n";
    }
};

namespace detail
{

/**
 * @brief Checks whether the temperature search fits the centikelvin counter.
 * @param maximum Upper temperature in K.
 * @throws std::invalid_argument If the limit is negative, non-finite or too large.
 */
inline void check_max_temperature(const double maximum)
{
    if (std::isnan(maximum) || maximum < 0 ||
        maximum >= static_cast<double>(std::numeric_limits<uint64_t>::max()) / 100)
    {
        throw std::invalid_argument("max_temperature must be nonnegative and fit the centikelvin iteration range");
    }
}

/**
 * @brief Starts the shared budget and validates the centikelvin iteration range.
 *
 * @param params Critical temperature parameters.
 * @return Parameters with a validated shared deadline and temperature range.
 * @throws utils::timeout_error If the deadline expires.
 * @throws std::invalid_argument If the operational parameters or temperature range are invalid.
 */
[[nodiscard]] inline critical_temperature_params checked_parameters(critical_temperature_params params)
{
    params = logic::detail::checked_parameters(std::move(params));
    check_max_temperature(params.max_temperature);
    return params;
}

/**
 * @brief Computes the temperature limit for SiDB ground-state occupation or gate operation.
 */
class critical_temperature_impl
{
  public:
    /**
     * Initializes the algorithm for a layout.
     *
     * @param source_layout The layout to simulate.
     * @param ps Parameters for the critical temperature algorithm.
     * @param st Statistics of the process.
     */
    critical_temperature_impl(layout source_layout, const critical_temperature_params& ps,
                              critical_temperature_stats& st) :
            sidb_layout{std::move(source_layout)},
            params{checked_parameters(ps)},
            stats{st},
            bii(logic::bdl_input_iterator{sidb_layout, params.operational_params.input_bdl_iterator_params}),
            critical_temperature{ps.max_temperature}
    {
        stats.sim_params     = params.operational_params.sim_params;
        stats.algorithm_name = sidb::simulation::engine_name(params.operational_params.sim_engine);
    }

    /**
     * Constructor to initialize the algorithm with a pre-generated input configuration.
     *
     * None of the BDL detection results depend on the simulation parameters, so a caller that simulates the same
     * layout under many parameter settings can determine them once and pass them to every call. The layouts and
     * the detection results are not copied, are only read, and must outlive this object; the same ones may be shared by
     * concurrently running instances.
     *
     * @param input_pattern_lyts One layout per input pattern, indexed by input pattern, as generated by
     * `generate_bdl_input_pattern_layouts`.
     * @param ps Parameters for the critical temperature algorithm.
     * @param st Statistics of the process.
     * @param output_pairs Output BDL pairs of the layout.
     * @param input_wires BDL input wires of the layout.
     * @param output_wires BDL output wires of the layout.
     */
    critical_temperature_impl(const std::vector<layout>& input_pattern_lyts, const critical_temperature_params& ps,
                              critical_temperature_stats& st, const std::vector<logic::bdl_pair>& output_pairs,
                              const std::vector<logic::bdl_wire>& input_wires,
                              const std::vector<logic::bdl_wire>& output_wires) :
            // a shallow copy, so that the `is_empty()`, `num_pos()` and `num_dots()` guards keep working
            sidb_layout{input_pattern_lyts.front()},
            params{checked_parameters(ps)},
            stats{st},
            // the input pattern layouts make the iterator redundant; this is the same no-op instantiation that
            // `is_operational_impl` uses on its pre-generated-layouts path
            bii(logic::bdl_input_iterator{layout{}}),
            critical_temperature{ps.max_temperature},
            input_pattern_layouts{&input_pattern_lyts},
            pre_detected_output_bdl_pairs{&output_pairs},
            pre_detected_input_bdl_wires{&input_wires},
            pre_detected_output_bdl_wires{&output_wires}
    {
        stats.sim_params     = params.operational_params.sim_params;
        stats.algorithm_name = sidb::simulation::engine_name(params.operational_params.sim_engine);
    }

    /**
     * *Gate-based Critical Temperature* Simulation of a SiDB layout for a given Boolean function.
     *
     * Each distinct simulated charge configuration contributes once to the thermal weights.
     *
     * @param spec Expected Boolean function of the layout given as a multi-output truth table.
     */
    void gate_based_simulation(const std::vector<kitty::dynamic_truth_table>& spec)
    {
        utils::check_deadline(params.operational_params.deadline);
        const mockturtle::stopwatch stop{stats.time_total};
        if (sidb_layout.is_empty())
        {
            critical_temperature = 0.0;
            return;
        }

        if (input_pattern_layouts == nullptr && (!bii.is_valid() || bii.num_input_pairs() != spec.front().num_vars()))
        {
            throw std::invalid_argument("expected one input BDL wire per truth table variable");
        }
        if (params.operational_params.sim_engine == engine::QUICKSIM && params.operational_params.sim_params.base != 2)
        {
            throw std::invalid_argument("QuickSim requires base 2 for gate-based critical temperature simulation");
        }

        // the BDL detection results are taken from the caller when it supplied them, and determined here
        // otherwise. None of them depend on the simulation parameters
        const auto detected_output_bdl_pairs =
            pre_detected_output_bdl_pairs != nullptr ?
                std::vector<logic::bdl_pair>{} :
                sidb::simulation::logic::detect_bdl_pairs(
                    sidb_layout, sidb::dot_tag::OUTPUT,
                    params.operational_params.input_bdl_iterator_params.bdl_wire_params.bdl_pairs_params);

        const auto& output_bdl_pairs =
            pre_detected_output_bdl_pairs != nullptr ? *pre_detected_output_bdl_pairs : detected_output_bdl_pairs;

        if (output_bdl_pairs.size() != spec.size())
        {
            throw std::invalid_argument("expected one output BDL pair per truth table");
        }

        auto detected_input_bdl_wires  = std::vector<logic::bdl_wire>{};
        auto detected_output_bdl_wires = std::vector<logic::bdl_wire>{};

        if (params.operational_params.op_condition ==
                sidb::simulation::logic::is_operational_params::operational_condition::REJECT_KINKS &&
            pre_detected_input_bdl_wires == nullptr)
        {
            detected_input_bdl_wires = sidb::simulation::logic::detect_bdl_wires(
                sidb_layout, params.operational_params.input_bdl_iterator_params.bdl_wire_params,
                sidb::simulation::logic::bdl_wire_selection::INPUT);
            detected_output_bdl_wires = sidb::simulation::logic::detect_bdl_wires(
                sidb_layout, params.operational_params.input_bdl_iterator_params.bdl_wire_params,
                sidb::simulation::logic::bdl_wire_selection::OUTPUT);
        }

        const auto& input_bdl_wires =
            pre_detected_input_bdl_wires != nullptr ? *pre_detected_input_bdl_wires : detected_input_bdl_wires;
        const auto& output_bdl_wires =
            pre_detected_output_bdl_wires != nullptr ? *pre_detected_output_bdl_wires : detected_output_bdl_wires;

        utils::progress_reporter progress{params.on_progress, "input patterns", spec.front().num_bits()};

        // number of different input combinations
        for (auto i = 0u; i < spec.front().num_bits(); ++i)
        {
            utils::check_deadline(params.operational_params.deadline);
            const auto& lyt_with_input_pattern = layout_with_input_pattern(i);

            // if positively charged SiDBs can occur, the SiDB layout is considered as non-operational
            if (can_positive_charges_occur(lyt_with_input_pattern, params.operational_params.sim_params))
            {
                critical_temperature = 0.0;
                return;
            }

            // performs physical simulation of a given SiDB layout at a given input combination
            ++stats.num_simulator_invocations;
            const auto sim_result = physical_simulation_of_layout(lyt_with_input_pattern);

            if (sim_result.charge_distributions.empty())
            {
                critical_temperature = 0.0;
                return;
            }
            stats.num_valid_lyt     = sim_result.charge_distributions.size();
            const bool reject_kinks = params.operational_params.op_condition ==
                                      logic::is_operational_params::operational_condition::REJECT_KINKS;
            const logic::is_operational_params kink_check{
                .op_condition = logic::is_operational_params::operational_condition::REJECT_KINKS};

            const auto energy_state_type = calculate_distinct_energy_and_state_type(
                sim_result.charge_distributions,
                [&](const auto& cd)
                {
                    if (reject_kinks)
                    {
                        const auto status = logic::verify_logic_match(lyt_with_input_pattern, cd, kink_check, spec, i,
                                                                      input_bdl_wires, output_bdl_wires);
                        return status == logic::operational_status::OPERATIONAL ? state_type::ACCEPTED :
                                                                                  state_type::REJECTED;
                    }
                    return classify_outputs(cd, output_bdl_pairs, spec, i);
                });

            assert(!energy_state_type.empty() && "A nonempty simulation has at least one energy label.");
            const auto min_energy = energy_state_type.cbegin()->first;

            auto ground_state_is_transparent = is_ground_state_transparent(energy_state_type, min_energy);

            if (ground_state_is_transparent)
            {
                this->determine_critical_temperature(energy_state_type);
            }

            else
            {
                critical_temperature = 0.0;  // If no ground state fulfills the logic, the Critical
                                             // Temperature is zero. May be worth it to change µ_.
            }

            progress.advance();
        }
    }

    /**
     * Computes the critical temperature for ground-state occupation.
     */
    void non_gate_based_simulation()
    {
        utils::check_deadline(params.operational_params.deadline);
        const mockturtle::stopwatch stop{stats.time_total};
        result                      simulation_results{};

        ++stats.num_simulator_invocations;

        if (params.operational_params.sim_engine == engine::QUICKEXACT)
        {
            const sidb::simulation::engines::quickexact_params qe_params{
                .sim_params = params.operational_params.sim_params,
                .base_number_detection =
                    sidb::simulation::engines::quickexact_params::automatic_base_number_detection::OFF,
                .deadline    = params.operational_params.deadline,
                .on_progress = params.on_progress};

            // All physically valid charge configurations are determined for the given layout (`QuickExact`
            // simulation is used to provide 100 % accuracy for the Critical Temperature).
            simulation_results = sidb::simulation::engines::quickexact(sidb_layout, qe_params);
        }
#if (FICTION_ALGLIB_ENABLED)
        else if (params.operational_params.sim_engine == engine::CLUSTERCOMPLETE)
        {
            const sidb::simulation::engines::clustercomplete_params cc_params{
                .sim_params         = params.operational_params.sim_params,
                .on_progress        = params.on_progress,
                .on_worker_progress = params.on_worker_progress};

            // All physically valid charge configurations are determined for the given layout (`ClusterComplete`
            // simulation is used to provide 100 % accuracy for the Critical Temperature).
            simulation_results = sidb::simulation::engines::clustercomplete(sidb_layout, cc_params);
        }
#endif  // FICTION_ALGLIB_ENABLED
        else if (params.operational_params.sim_engine == engine::QUICKSIM)
        {
            const sidb::simulation::engines::quicksim_params qs_params{.sim_params =
                                                                           params.operational_params.sim_params,
                                                                       .iteration_steps = params.iteration_steps,
                                                                       .alpha           = params.alpha,
                                                                       .deadline = params.operational_params.deadline,
                                                                       .on_progress        = params.on_progress,
                                                                       .on_worker_progress = params.on_worker_progress};

            // All physically valid charge configurations are determined for the given layout (probabilistic ground
            // state simulation is used).
            if (const auto result = sidb::simulation::engines::quicksim(sidb_layout, qs_params); result.has_value())
            {
                simulation_results = result.value();
            }
            else
            {
                return;
            }
        }
        else
        {
            throw std::invalid_argument("unsupported simulation engine for non-gate-based critical temperature");
        }

        // The number of physically valid charge configurations is stored.
        stats.num_valid_lyt = simulation_results.charge_distributions.size();

        const auto distribution = calculate_energy_distribution(simulation_results.charge_distributions);

        // if there is more than one metastable state
        if (distribution.size() > 1)
        {
            const auto ground_state        = distribution.get_nth_state(0);
            const auto first_excited_state = distribution.get_nth_state(1);

            if (!ground_state.has_value() || !first_excited_state.has_value())
            {
                return;
            }

            const auto ground_state_energy        = ground_state->electrostatic_potential_energy;
            const auto first_excited_state_energy = first_excited_state->electrostatic_potential_energy;

            // The energy difference between the first excited and the ground state in meV.
            stats.energy_between_ground_state_and_first_erroneous =
                std::min(stats.energy_between_ground_state_and_first_erroneous,
                         (first_excited_state_energy - ground_state_energy) * 1000);
        }

        const auto num_iterations = static_cast<uint64_t>(std::round(params.max_temperature * 100));
        for (uint64_t i = 1; i <= num_iterations; ++i)
        {
            utils::check_deadline(params.operational_params.deadline);
            const auto temp = static_cast<double>(i) / 100.0;
            // If the occupation probability of excited states exceeds the given threshold.
            if (occupation_probability_non_gate_based(distribution, temp) > (1 - params.confidence_level) &&
                (temp < critical_temperature))
            {
                // The current temperature is stored as the critical temperature.
                critical_temperature = temp;

                break;
            }

            if (std::abs(temp - params.max_temperature) < 0.001 && (temp < critical_temperature))
            {
                // Maximal temperature is stored as the Critical Temperature.
                critical_temperature = params.max_temperature;
            }
        }
    }
    /**
     * Returns the critical temperature.
     *
     * @return The critical temperature (unit: K).
     */
    [[nodiscard]] double get_critical_temperature() const noexcept
    {
        return critical_temperature;
    }

  private:
    /**
     * The energy difference between the ground state and the first erroneous state is determined. Additionally, the
     * state type of the ground state is determined and returned.
     *
     * @param est All energies of all physically valid charge distributions with the corresponding
     * state type (i.e. transparent, erroneous).
     * @param min_energy Minimal energy of all physically valid charge distributions of a given layout (unit: eV).
     * @return State type (i.e. transparent, erroneous) of the ground state is returned.
     */
    [[nodiscard]] bool is_ground_state_transparent(const energy_and_state_type& est,
                                                   const double                 min_energy) const noexcept
    {
        bool ground_state_is_transparent = false;

        for (const auto& [energy, state_type] : est)
        {
            if (energy - min_energy < fiction::utils::math::ERROR_MARGIN && state_type == state_type::ACCEPTED)
            {
                ground_state_is_transparent = true;
            }

            if ((state_type == state_type::REJECTED) && (energy > min_energy) && ground_state_is_transparent &&
                (((energy - min_energy) * 1000) < stats.energy_between_ground_state_and_first_erroneous))
            {
                // The energy difference is stored in meV.
                stats.energy_between_ground_state_and_first_erroneous = (energy - min_energy) * 1000;
                break;
            }
        }
        return ground_state_is_transparent;
    };
    /**
     * The *Critical Temperature* is determined.
     *
     * @param energy_state_type All energies of all physically valid charge distributions with the corresponding
     * state type (i.e. transparent, erroneous).
     */
    void determine_critical_temperature(const energy_and_state_type& energy_state_type)
    {
        const auto num_iterations = static_cast<uint64_t>(params.max_temperature * 100);
        for (uint64_t i = 1; i <= num_iterations; ++i)
        {
            utils::check_deadline(params.operational_params.deadline);
            const auto temp = static_cast<double>(i) / 100.0;
            // If the occupation probability of erroneous states exceeds the given threshold...
            if (occupation_probability_gate_based(energy_state_type, temp) > (1 - params.confidence_level) &&
                (temp < critical_temperature))
            {
                // The current temperature is stored as Critical Temperature.
                critical_temperature = temp;
                break;
            }
            if (std::abs(temp - params.max_temperature) < 0.001 && (temp < critical_temperature))
            {
                // Maximal temperature is stored as Critical Temperature.
                critical_temperature = params.max_temperature;
            }
        }
    }

    /**
     * SiDB layout.
     */
    layout sidb_layout;
    /**
     * Parameters for the critical_temperature algorithm.
     */
    const critical_temperature_params params;
    /**
     * Statistics.
     */
    critical_temperature_stats& stats;
    /**
     * Iterator that iterates over all possible input states.
     */
    logic::bdl_input_iterator bii;
    /**
     * Critical temperature [K].
     */
    double critical_temperature;
    /**
     * Pre-generated layouts, one per input pattern, or `nullptr` if the BDL input iterator is used instead. Not owned
     * by this object and only ever read.
     */
    const std::vector<layout>* input_pattern_layouts{nullptr};
    /**
     * Pre-detected output BDL pairs, or `nullptr` if they are to be detected here. Not owned by this object.
     */
    const std::vector<logic::bdl_pair>* pre_detected_output_bdl_pairs{nullptr};
    /**
     * Pre-detected input BDL wires, or `nullptr` if they are to be detected here. Not owned by this object.
     */
    const std::vector<logic::bdl_wire>* pre_detected_input_bdl_wires{nullptr};
    /**
     * Pre-detected output BDL wires, or `nullptr` if they are to be detected here. Not owned by this object.
     */
    const std::vector<logic::bdl_wire>* pre_detected_output_bdl_wires{nullptr};

    /**
     * Returns the layout with the given input pattern applied.
     *
     * Reads from the pre-generated input pattern layouts if they were supplied, and drives the BDL input iterator to
     * the requested pattern otherwise.
     *
     * @param input_pattern The input pattern to apply.
     * @return The layout with `input_pattern` applied.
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
     * This function conducts physical simulation of the given layout (gate layout with certain input
     * combination). The simulation results are stored in the `sim_result_100` variable.
     *
     * @param lyt_with_input_pattern The SiDB layout with a given input combination applied.
     * @return Simulation results.
     */
    [[nodiscard]] result physical_simulation_of_layout(const layout& lyt_with_input_pattern)
    {
        if (params.operational_params.sim_engine == engine::EXGS)
        {
            // perform exhaustive ground state simulation
            return sidb::simulation::engines::exhaustive_ground_state_simulation(
                lyt_with_input_pattern, params.operational_params.sim_params, {}, params.operational_params.deadline);
        }
        if (params.operational_params.sim_engine == engine::QUICKEXACT)
        {
            // perform QuickExact exact simulation
            const sidb::simulation::engines::quickexact_params qe_params{
                .sim_params = params.operational_params.sim_params,
                .base_number_detection =
                    fiction::sidb::simulation::engines::quickexact_params::automatic_base_number_detection::OFF,
                .deadline = params.operational_params.deadline};
            return sidb::simulation::engines::quickexact(lyt_with_input_pattern, qe_params);
        }
#if (FICTION_ALGLIB_ENABLED)
        if (params.operational_params.sim_engine == engine::CLUSTERCOMPLETE)
        {
            // perform ClusterComplete exact simulation
            const sidb::simulation::engines::clustercomplete_params cc_params{
                .sim_params         = params.operational_params.sim_params,
                .on_worker_progress = params.on_worker_progress};
            return sidb::simulation::engines::clustercomplete(lyt_with_input_pattern, cc_params);
        }
#endif  // FICTION_ALGLIB_ENABLED
        if (params.operational_params.sim_engine == engine::QUICKSIM)
        {
            const sidb::simulation::engines::quicksim_params qs_params{.sim_params =
                                                                           params.operational_params.sim_params,
                                                                       .iteration_steps = params.iteration_steps,
                                                                       .alpha           = params.alpha,
                                                                       .deadline = params.operational_params.deadline,
                                                                       .on_worker_progress = params.on_worker_progress};

            if (const auto result = sidb::simulation::engines::quicksim(lyt_with_input_pattern, qs_params))
            {
                return result.value();
            }
            return result{};  // return empty result if no valid charge distribution was
                              // found
        }

        throw std::invalid_argument("unsupported simulation engine for gate-based critical temperature");
    }
};

}  // namespace detail

/**
 * This algorithm performs temperature-aware SiDB simulation as proposed in \"Temperature Behavior of Silicon Dangling
 * Bond Logic\" by J. Drewniok, M. Walter, and R. Wille in IEEE NANO 2023
 * (https://ieeexplore.ieee.org/document/10231259). It comes in two flavors: gate-based and non-gate based.
 *
 * For *Gate-based Critical Temperature* Simulation, the Critical Temperature is defined as follows:
 * The temperature at which the erroneous charge distributions are populated by more than \f$1 - \eta\f$, where
 * \f$\eta \in [0,1]\f$.
 *
 * @param lyt The layout to simulate.
 * @param spec Expected Boolean function of the layout given as a multi-output truth table.
 * @param params Simulation and physical parameters.
 * @param pst Statistics.
 * @return The critical temperature (unit: K).
 * @throws std::invalid_argument If the specification is empty or incompatible with the gate's inputs or outputs,
 * QuickSim requests base 3, or `max_temperature` is negative, non-finite, or exceeds the centikelvin iteration range.
 */
inline double critical_temperature_gate_based(const layout& lyt, const std::vector<kitty::dynamic_truth_table>& spec,
                                              const critical_temperature_params& params = {},
                                              critical_temperature_stats*        pst    = nullptr)
{

    logic::detail::check_specification(spec);

    critical_temperature_stats st{};

    detail::critical_temperature_impl p{lyt, params, st};

    p.gate_based_simulation(spec);

    const auto result = p.get_critical_temperature();

    if (pst != nullptr)
    {
        *pst = st;
    }

    return result;
}
/**
 * *Gate-based Critical Temperature* simulation of an SiDB layout from its pre-generated input pattern layouts.
 *
 * This overload takes one layout per input pattern together with the BDL detection results, instead of deriving all of
 * them from the layout. Since neither the input configuration nor the BDL pairs and wires depend on the simulation
 * parameters, a caller that simulates the same layout under many parameter settings can determine them once with
 * `generate_bdl_input_pattern_layouts`, `detect_bdl_pairs` and `detect_bdl_wires` and pass them to every call, instead
 * of re-deriving them each time.
 *
 * The layouts and the detection results are only read and may be shared by concurrent calls.
 *
 * @param input_pattern_layouts One layout per input pattern, indexed by input pattern, as generated by
 * `generate_bdl_input_pattern_layouts`.
 * @param spec Expected Boolean function of the layout given as a multi-output truth table.
 * @param params Simulation and physical parameters.
 * @param output_bdl_pairs Output BDL pairs of the layout.
 * @param input_bdl_wires BDL input wires of the layout.
 * @param output_bdl_wires BDL output wires of the layout.
 * @param pst Statistics.
 * @return The critical temperature (unit: K).
 * @throws std::invalid_argument If `spec` is empty, truth-table variable counts differ, the number of input pattern
 * layouts does not match the number of input combinations, or the number of output BDL pairs does not match the
 * number of truth tables, QuickSim requests base 3, or `max_temperature` is negative, non-finite, or exceeds the
 * centikelvin iteration range.
 */
inline double critical_temperature_gate_based(const std::vector<layout>&                     input_pattern_layouts,
                                              const std::vector<kitty::dynamic_truth_table>& spec,
                                              const critical_temperature_params&             params,
                                              const std::vector<logic::bdl_pair>&            output_bdl_pairs,
                                              const std::vector<logic::bdl_wire>&            input_bdl_wires,
                                              const std::vector<logic::bdl_wire>&            output_bdl_wires,
                                              critical_temperature_stats*                    pst = nullptr)
{

    logic::detail::check_specification(spec);

    if (input_pattern_layouts.size() != spec.front().num_bits())
    {
        throw std::invalid_argument(
            fmt::format("expected {} input pattern layouts for a {}-input specification, but got {}",
                        spec.front().num_bits(), spec.front().num_vars(), input_pattern_layouts.size()));
    }

    if (output_bdl_pairs.size() != spec.size())
    {
        throw std::invalid_argument(fmt::format("expected {} output BDL pairs, one per truth table, but got {}",
                                                spec.size(), output_bdl_pairs.size()));
    }

    critical_temperature_stats st{};

    detail::critical_temperature_impl p{input_pattern_layouts, params,          st,
                                        output_bdl_pairs,      input_bdl_wires, output_bdl_wires};

    p.gate_based_simulation(spec);

    const auto result = p.get_critical_temperature();

    if (pst != nullptr)
    {
        *pst = st;
    }

    return result;
}
/**
 * For *Non-gate-based Critical Temperature* simulation, the Critical Temperature is defined as follows: The temperature
 * at which the excited charge distributions are populated by more than \f$1 - \eta\f$, where \f$\eta \in [0,1]\f$
 * is the confidence level for ground-state occupation.
 *
 * @param lyt The layout to simulate.
 * @param params Simulation and physical parameters.
 * @param pst Statistics.
 * @return The critical temperature (unit: K).
 * @throws std::invalid_argument If the engine is unsupported or `max_temperature` is negative, non-finite, or
 * exceeds the centikelvin iteration range.
 */
inline double critical_temperature_non_gate_based(const layout& lyt, const critical_temperature_params& params = {},
                                                  critical_temperature_stats* pst = nullptr)
{

    critical_temperature_stats st{};

    detail::critical_temperature_impl p{lyt, params, st};

    p.non_gate_based_simulation();

    const auto result = p.get_critical_temperature();

    if (pst != nullptr)
    {
        *pst = st;
    }

    return result;
}

}  // namespace fiction::sidb::simulation::analysis
