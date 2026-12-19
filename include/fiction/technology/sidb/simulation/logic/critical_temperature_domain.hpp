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
 * @brief The critical temperature at each point of the parameter region in which an SiDB layout stays operational.
 * @author Marcel Walter (marcelwa)
 * @author Jan Drewniok (Drewniok)
 * @author Simon Hofmann (simon1hofmann)
 */

#pragma once

#include "fiction/technology/sidb/layout.hpp"
#include "fiction/technology/sidb/simulation/analysis/critical_temperature.hpp"
#include "fiction/technology/sidb/simulation/domain.hpp"
#include "fiction/technology/sidb/simulation/logic/is_operational.hpp"
#include "fiction/technology/sidb/simulation/logic/operational_domain.hpp"

#include <kitty/dynamic_truth_table.hpp>

#include <cmath>
#include <cstddef>
#include <limits>
#include <stdexcept>
#include <tuple>
#include <vector>

namespace fiction::sidb::simulation::logic
{

/**
 * The `critical_temperature_domain` class collects the critical temperature and the operational status for a range of
 * different physical parameters of a given SiDB layout. It allows for the evaluation of how the critical temperature
 * depends on variations in the underlying parameter points. This enables simulations to explore the critical
 * temperature's behavior across different conditions and configurations.
 *
 * It was proposed in \"The Operational Domain Explorer: A Comprehensive Framework to Unveil the Thermal Landscape of
 * Silicon Dangling Bond Logic Beyond Conventional Operability\" by M. Walter, J. Drewniok, and R. Wille in IEEE-NANO
 * 2025 (https://ieeexplore.ieee.org/abstract/document/11113672).
 */
class critical_temperature_domain : public parameter_domain<operational_status, double>
{
  public:
    using parameter_domain::parameter_domain;
    /**
     * Finds the minimum critical temperature in the domain.
     *
     * @return The minimum critical temperature.
     */
    [[nodiscard]] double minimum_ct() const
    {
        double min_ct = std::numeric_limits<double>::infinity();

        this->for_each(
            [&min_ct](const auto&, const auto& op_value)
            {
                if (std::get<0>(op_value) == operational_status::OPERATIONAL)
                {
                    min_ct = std::min(min_ct, std::get<1>(op_value));
                }
            });

        return min_ct;
    }
    /**
     * Finds the maximum critical temperature in the domain.
     *
     * @return The maximum critical temperature.
     */
    [[nodiscard]] double maximum_ct() const
    {
        double max_ct = 0.0;

        this->for_each(
            [&max_ct](const auto&, const auto& op_value)
            {
                if (std::get<0>(op_value) == operational_status::OPERATIONAL)
                {
                    max_ct = std::max(max_ct, std::get<1>(op_value));
                }
            });

        return max_ct;
    }
};

namespace detail
{

/**
 * Stores the critical temperature of each operational parameter point, and 0 K for each non-operational one.
 */
template <>
struct domain_sample_traits<critical_temperature_domain>
{
    /**
     * Validates the critical temperature parameters and rejects the operational domain sketch.
     *
     * @param params Parameters of the domain computation.
     * @throws std::invalid_argument if the sketch is requested, or `confidence_level` or `max_temperature` are invalid.
     */
    static void validate(const operational_domain_params& params)
    {
        // the critical temperature step simulates every point the filters accept, so the sketch would neither save
        // simulations nor stay consistent: a point the filters accept wrongly would be stored as operational at 0 K
        if (params.operational_params.strategy_to_analyze_operational_status ==
            is_operational_params::operational_analysis_strategy::FILTER_ONLY)
        {
            throw std::invalid_argument("The critical temperature domain cannot be computed with the operational "
                                        "domain sketch ('FILTER_ONLY')");
        }
        if (std::isnan(params.confidence_level) || params.confidence_level <= 0 || params.confidence_level >= 1)
        {
            throw std::invalid_argument("confidence_level must be strictly between 0 and 1");
        }
        // the critical temperature computation validates its temperature range when the first operational point is
        // found; checking it here rejects it before any simulation
        static_cast<void>(sidb::simulation::analysis::detail::checked_parameters(
            sidb::simulation::analysis::critical_temperature_params{.max_temperature = params.max_temperature}));
    }
    /**
     * Computes the critical temperature of an operational parameter point.
     *
     * @param sample The sampled parameter point.
     * @param num_simulator_invocations Incremented by the number of physical simulations performed.
     * @return The operational status and the critical temperature in K, which is 0 K for a non-operational point.
     */
    [[nodiscard]] static std::tuple<operational_status, double> evaluate(const domain_sample& sample,
                                                                         std::size_t&         num_simulator_invocations)
    {
        if (sample.status != operational_status::OPERATIONAL)
        {
            return std::make_tuple(sample.status, 0.0);
        }

        sidb::simulation::analysis::critical_temperature_stats ct_stats{};

        const auto ct = sidb::simulation::analysis::critical_temperature_gate_based(
            sample.input_pattern_layouts, sample.spec,
            sidb::simulation::analysis::critical_temperature_params{.operational_params = sample.operational_params,
                                                                    .confidence_level = sample.params.confidence_level,
                                                                    .max_temperature  = sample.params.max_temperature},
            sample.output_bdl_pairs, sample.input_bdl_wires, sample.output_bdl_wires, &ct_stats);

        num_simulator_invocations += ct_stats.num_simulator_invocations;

        return std::make_tuple(sample.status, ct);
    }
};

}  // namespace detail

/**
 * Computes the critical temperature domain of the given SiDB layout like `operational_domain_grid_search`, i.e., by
 * exhaustively sweeping all sweep dimensions. The critical temperature domain consists of all parameter combinations
 * for which the layout is logically operational, along with the critical temperature of each operational point.
 * Computing the critical temperature of an operational point requires further simulations.
 *
 * @param lyt Layout to compute the critical temperature domain for.
 * @param spec Expected Boolean function of the layout given as a multi-output truth table.
 * @param params Operational domain computation parameters.
 * @param stats Operational domain computation statistics.
 * @return The critical temperature domain of the layout.
 * @throws std::invalid_argument if the given sweep parameters, `confidence_level`, or `max_temperature` are invalid,
 * or if the operational domain sketch (`FILTER_ONLY`) is requested. At least one sweep
 * dimension is required.
 */
[[nodiscard]] inline critical_temperature_domain
critical_temperature_domain_grid_search(const layout& lyt, const std::vector<kitty::dynamic_truth_table>& spec,
                                        const operational_domain_params& params = {},
                                        operational_domain_stats*        stats  = nullptr)
{
    return detail::compute_domain<critical_temperature_domain>(lyt, spec, params, stats,
                                                               [](auto& impl) { return impl.grid_search(); });
}
/**
 * Computes a partial critical temperature domain of the given SiDB layout like `operational_domain_random_sampling`,
 * i.e., by uniformly-distributed random sampling. The critical temperature domain consists of all parameter
 * combinations for which the layout is logically operational, along with the critical temperature of each operational
 * point. Computing the critical temperature of an operational point requires further simulations.
 *
 * @param lyt Layout to compute the critical temperature domain for.
 * @param spec Expected Boolean function of the layout given as a multi-output truth table.
 * @param samples Number of samples to perform.
 * @param params Operational domain computation parameters.
 * @param stats Operational domain computation statistics.
 * @return The critical temperature domain of the layout.
 * @throws std::invalid_argument if the given sweep parameters, `confidence_level`, or `max_temperature` are invalid,
 * or if the operational domain sketch (`FILTER_ONLY`) is requested. At least one sweep
 * dimension is required.
 */
[[nodiscard]] inline critical_temperature_domain
critical_temperature_domain_random_sampling(const layout& lyt, const std::vector<kitty::dynamic_truth_table>& spec,
                                            const std::size_t samples, const operational_domain_params& params = {},
                                            operational_domain_stats* stats = nullptr)
{
    return detail::compute_domain<critical_temperature_domain>(lyt, spec, params, stats, [samples](auto& impl)
                                                               { return impl.random_sampling(samples); });
}
/**
 * Computes a partial critical temperature domain of the given SiDB layout like
 * `operational_domain_adaptive_sampling`, i.e., by adaptive random sampling that is denser in and around the
 * operational domain than uniform random sampling with the same budget. The critical temperature domain consists of
 * all parameter combinations for which the layout is logically operational, along with the critical temperature of
 * each operational point. Computing the critical temperature of an operational point requires further simulations.
 *
 * @param lyt Layout to compute the critical temperature domain for.
 * @param spec Expected Boolean function of the layout given as a multi-output truth table.
 * @param samples Maximum number of distinct grid points to evaluate.
 * @param params Operational domain computation parameters.
 * @param stats Operational domain computation statistics.
 * @return The (partial) critical temperature domain of the layout.
 * @throws std::invalid_argument if the given sweep parameters, `confidence_level`, or `max_temperature` are invalid,
 * or if the operational domain sketch (`FILTER_ONLY`) is requested. At least one sweep
 * dimension is required.
 */
[[nodiscard]] inline critical_temperature_domain
critical_temperature_domain_adaptive_sampling(const layout& lyt, const std::vector<kitty::dynamic_truth_table>& spec,
                                              const std::size_t samples, const operational_domain_params& params = {},
                                              operational_domain_stats* stats = nullptr)
{
    return detail::compute_domain<critical_temperature_domain>(lyt, spec, params, stats, [samples](auto& impl)
                                                               { return impl.adaptive_sampling(samples); });
}
/**
 * Computes the critical temperature domain of the given SiDB layout like `operational_domain_flood_fill`, i.e., by
 * flood fill from randomly sampled operational points. The critical temperature domain consists of all parameter
 * combinations for which the layout is logically operational, along with the critical temperature of each operational
 * point. Computing the critical temperature of an operational point requires further simulations.
 *
 * @param lyt Layout to compute the critical temperature domain for.
 * @param spec Expected Boolean function of the layout given as a multi-output truth table.
 * @param samples Number of samples to perform.
 * @param params Operational domain computation parameters.
 * @param stats Operational domain computation statistics.
 * @return The critical temperature domain of the layout.
 * @throws std::invalid_argument if the given sweep parameters, `confidence_level`, or `max_temperature` are invalid,
 * or if the operational domain sketch (`FILTER_ONLY`) is requested. Flood fill and contour
 * tracing additionally require at least two sweep dimensions; grid search and random sampling require
 * at least one.
 */
[[nodiscard]] inline critical_temperature_domain
critical_temperature_domain_flood_fill(const layout& lyt, const std::vector<kitty::dynamic_truth_table>& spec,
                                       const std::size_t samples, const operational_domain_params& params = {},
                                       operational_domain_stats* stats = nullptr)
{
    return detail::compute_domain<critical_temperature_domain>(
        lyt, spec, params, stats, [samples](auto& impl) { return impl.flood_fill(samples); }, std::size_t{2},
        "Flood fill");
}
/**
 * Computes the critical temperature domain of the given SiDB layout like `operational_domain_contour_tracing`, i.e.,
 * by tracing the contours of the operational domain from randomly sampled operational points. The critical
 * temperature domain consists of all parameter combinations for which the layout is logically operational, along with
 * the critical temperature of each operational point. Computing the critical temperature of an operational point
 * requires further simulations.
 *
 * @param lyt Layout to compute the critical temperature domain for.
 * @param spec Expected Boolean function of the layout given as a multi-output truth table.
 * @param samples Number of samples to perform.
 * @param params Operational domain computation parameters.
 * @param stats Operational domain computation statistics.
 * @return The critical temperature domain of the layout.
 * @throws std::invalid_argument if the given sweep parameters, `confidence_level`, or `max_temperature` are invalid,
 * or if the operational domain sketch (`FILTER_ONLY`) is requested. Flood fill and contour
 * tracing additionally require at least two sweep dimensions; grid search and random sampling require
 * at least one.
 */
[[nodiscard]] inline critical_temperature_domain
critical_temperature_domain_contour_tracing(const layout& lyt, const std::vector<kitty::dynamic_truth_table>& spec,
                                            const std::size_t samples, const operational_domain_params& params = {},
                                            operational_domain_stats* stats = nullptr)
{
    return detail::compute_domain<critical_temperature_domain>(
        lyt, spec, params, stats, [samples](auto& impl) { return impl.contour_tracing(samples); }, std::size_t{2},
        "Contour tracing");
}

}  // namespace fiction::sidb::simulation::logic
