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
 * @brief The parameter region in which an SiDB layout stays operational.
 * @author Marcel Walter (marcelwa)
 * @author Jan Drewniok (Drewniok)
 * @author Simon Hofmann (simon1hofmann)
 */

#pragma once

#include "fiction/technology/sidb/charge_distribution.hpp"
#include "fiction/technology/sidb/layout.hpp"
#include "fiction/technology/sidb/model/simulation_parameters.hpp"
#include "fiction/technology/sidb/simulation/analysis/critical_temperature.hpp"
#include "fiction/technology/sidb/simulation/analysis/energy_distribution.hpp"
#include "fiction/technology/sidb/simulation/domain.hpp"
#include "fiction/technology/sidb/simulation/engine.hpp"
#include "fiction/technology/sidb/simulation/engines/exhaustive_ground_state_simulation.hpp"
#include "fiction/technology/sidb/simulation/engines/quickexact.hpp"
#include "fiction/technology/sidb/simulation/engines/quicksim.hpp"
#include "fiction/technology/sidb/simulation/logic/bdl_input_iterator.hpp"
#include "fiction/technology/sidb/simulation/logic/detect_bdl_pairs.hpp"
#include "fiction/technology/sidb/simulation/logic/detect_bdl_wires.hpp"
#include "fiction/technology/sidb/simulation/logic/is_operational.hpp"
#include "fiction/technology/sidb/simulation/potential_landscape.hpp"
#include "fiction/technology/sidb/simulation/result.hpp"
#include "fiction/utils/execution_timeout.hpp"
#include "fiction/utils/math/math_utils.hpp"
#include "fiction/utils/progress.hpp"
#include "fiction/utils/stl/hash.hpp"

#include <btree.h>
#include <fmt/format.h>
#include <kitty/dynamic_truth_table.hpp>
#include <mockturtle/utils/stopwatch.hpp>
#include <phmap.h>  // IWYU pragma: keep, defines the container behind the parallel_flat_hash_set_m alias
#include <phmap_fwd_decl.h>
#include <phmap_utils.h>

#include <algorithm>
#include <array>
#include <atomic>
#include <cassert>
#include <cmath>
#include <condition_variable>
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <deque>
#include <functional>
#include <future>
#include <iterator>
#include <limits>
#include <mutex>
#include <numeric>
#include <optional>
#include <random>
#include <ranges>
#include <stdexcept>
#include <string_view>
#include <thread>
#include <tuple>
#include <type_traits>
#include <utility>
#include <variant>
#include <vector>

namespace fiction::sidb::simulation::logic
{

namespace detail
{
/**
 * Returns the identity of a parameter value. Finite values within the integer grid use cells of width `ERROR_MARGIN`;
 * values outside the grid compare exactly, and all NaNs share one identity.
 *
 * @param value Parameter value.
 * @return Grid cell, exact value, or NaN identity.
 */
[[nodiscard]] inline std::variant<int64_t, double, std::monostate> parameter_value_identity(const double value) noexcept
{
    if (std::isnan(value))
    {
        return std::monostate{};
    }
    const auto scaled = value / fiction::utils::math::ERROR_MARGIN;
    if (scaled >= -0x1p63 && scaled < 0x1p63)
    {
        return static_cast<int64_t>(std::llround(scaled));
    }
    return value;
}
}  // namespace detail

/**
 * The parameter point holds one parameter value per sweep dimension.
 */
struct parameter_point
{
    /**
     * Default constructor.
     */
    parameter_point() = default;
    /**
     * Standard constructor.
     *
     * @param values Parameter values for each dimension.
     */
    explicit parameter_point(std::vector<double> values) : parameters{std::move(values)} {}
    // The variant holds only non-throwing scalar alternatives; its comparison lacks a noexcept declaration.
    /**
     * Equality operator. Finite values within the integer grid use cells of width `ERROR_MARGIN`. Values outside the
     * grid compare exactly, and all NaN values compare equal.
     *
     * @param other Other parameter point to compare with.
     * @return `true` iff the parameter points are equal.
     */
    [[nodiscard]] bool operator==(const parameter_point& other) const noexcept  // NOLINT(bugprone-exception-escape)
    {
        return std::ranges::equal(
            parameters, other.parameters, [](const auto lhs, const auto rhs)
            { return detail::parameter_value_identity(lhs) == detail::parameter_value_identity(rhs); });
    }
    /**
     * Maps a parameter value onto the grid of `ERROR_MARGIN`-wide cells used by equality and hashing for values whose
     * cell indices fit in `int64_t`.
     *
     * Comparing parameter values with a tolerance, as in `std::fabs(lhs - rhs) < constants::ERROR_MARGIN`, does not
     * yield an equivalence relation: it is not transitive, and two values that compare equal can still fall on
     * opposite sides of a cell boundary and therefore hash differently. That breaks the invariant every hash-based
     * container relies on, namely that equal keys hash equally. Deciding both on the same quantized value restores it.
     *
     * @param value Parameter value to quantize.
     * @return The index of the cell `value` falls into.
     * @throws std::out_of_range If the value is non-finite or its cell index does not fit in `int64_t`.
     */
    [[nodiscard]] static int64_t quantize(const double value)
    {
        const auto key = detail::parameter_value_identity(value);
        if (const auto* cell = std::get_if<int64_t>(&key); cell != nullptr)
        {
            return *cell;
        }
        throw std::out_of_range{"parameter value is outside the quantization grid"};
    }
    /**
     * Returns the parameter values for each dimension.
     *
     * @return The parameter values for each dimension.
     */
    [[nodiscard]] const std::vector<double>& get_parameters() const noexcept
    {
        return parameters;
    }

  private:
    /**
     * Parameter values for each dimension.
     */
    std::vector<double> parameters;
};

}  // namespace fiction::sidb::simulation::logic

namespace std
{

/**
 * @brief Hashes parameter points by their equality identities.
 */
template <>
struct hash<fiction::sidb::simulation::logic::parameter_point>
{
    /**
     * @brief Mixes parameter value identities across the hash bits for partitioned processing.
     *
     * @param pp Parameter point to hash.
     * @return Hash of the parameter value identities.
     */
    [[nodiscard]] size_t operator()(const fiction::sidb::simulation::logic::parameter_point& pp) const noexcept
    {
        size_t hash_value = 0;
        for (const auto& parameter : pp.get_parameters())
        {
            fiction::utils::stl::hash_combine(
                hash_value, fiction::sidb::simulation::logic::detail::parameter_value_identity(parameter));
        }

        return phmap::phmap_mix<sizeof(size_t)>{}(hash_value);
    }
};

}  // namespace std

namespace fiction::sidb::simulation::logic
{
/**
 * Possible sweep parameters for the operational domain computation.
 */
enum class sweep_parameter : uint8_t
{
    /**
     * The relative permittivity of the dielectric material.
     */
    EPSILON_R,
    /**
     * The Thomas-Fermi screening length.
     */
    LAMBDA_TF,
    /**
     * The energy transition level.
     */
    MU_MINUS
};
/**
 * A sampled non-operational point and its offset from a query target.
 */
struct nearest_non_operational_sample
{
    /** Stored coordinates in sweep dimension order. */
    parameter_point point{};
    /** Sample coordinate minus target coordinate on each axis. */
    std::vector<double> displacement{};
    /** Euclidean norm of the displacement in the original numeric coordinates. */
    double distance{};
};
/**
 * An operational domain is a set of simulation parameter values for which a given SiDB layout is logically operational.
 * This means that a layout is deemed operational if the layout's ground state corresponds with a given Boolean function
 * at the layout's outputs for all possible input combinations. In this implementation, \f$n\f$ BDL input wires and a
 * single BDL output wire are assumed for a given layout. Any operational domain computation algorithm toggles through
 * all \f$2^n\f$ input combinations and evaluates the layout's output behavior in accordance with the given Boolean
 * function. The layout is only considered operational for a certain parameter combination, if the output behavior is
 * correct for all input combinations. The operational domain can be computed by sweeping over specified simulation
 * parameters and checking the operational status of the layout for each parameter combination. The operational domain
 * is then defined as the set of all parameter combinations for which the layout is operational. Different techniques
 * for performing these sweep are implemented.
 */
class operational_domain : public sidb::simulation::domain<parameter_point, operational_status>
{
  public:
    /**
     * Default constructor.
     */
    operational_domain() = default;
    /**
     * Standard constructor.
     *
     * @param dims Dimensions.
     */
    explicit operational_domain(const std::vector<sweep_parameter>& dims) : dimensions(dims) {}
    /**
     * Adds a dimension to sweep over. The first dimension is the x dimension, the second dimension is the y dimension,
     * etc.
     *
     * @param dim The dimension to add.
     */
    void add_dimension(const sweep_parameter& dim)
    {
        dimensions.push_back(dim);
    }
    /**
     * Returns a specific dimension by index.
     *
     * @param index The index of the dimension to return.
     * @return The dimension at the specified index.
     * @throws std::out_of_range if the index is out of range.
     */
    [[nodiscard]] const sweep_parameter& get_dimension(const std::size_t index) const
    {
        return dimensions.at(index);
    }
    /**
     * Returns the number of dimensions to sweep over.
     *
     * @return The number of dimensions to sweep over.
     */
    [[nodiscard]]
    std::size_t get_number_of_dimensions() const noexcept
    {
        return dimensions.size();
    }
    /**
     * Looks up a rectangular slice of sampled statuses without interpolating or simulating new points.
     *
     * @param x Coordinates along the first sweep dimension.
     * @param y Coordinates along the second sweep dimension.
     * @param fixed_coordinates Coordinates for all subsequent dimensions, in sweep order.
     * @return One row per y coordinate and one status per x coordinate, in input order. Unsampled points are
     * `std::nullopt`.
     * @throws std::invalid_argument If the domain has fewer than two dimensions or the fixed coordinates have the
     * wrong count.
     */
    [[nodiscard]] std::vector<std::vector<std::optional<operational_status>>>
    sample_status_grid(const std::vector<double>& x, const std::vector<double>& y,
                       const std::vector<double>& fixed_coordinates = {}) const
    {
        if (dimensions.size() < 2 || fixed_coordinates.size() != dimensions.size() - 2)
        {
            throw std::invalid_argument{"expected two sweep axes and one coordinate per remaining sweep dimension"};
        }

        std::vector<double> coordinates{0.0, 0.0};
        coordinates.insert(coordinates.end(), fixed_coordinates.begin(), fixed_coordinates.end());
        std::vector<std::vector<std::optional<operational_status>>> grid{};
        grid.reserve(y.size());
        for (const auto y_coord : y)
        {
            coordinates[1] = y_coord;
            auto& row      = grid.emplace_back();
            row.reserve(x.size());
            for (const auto x_coord : x)
            {
                coordinates[0]   = x_coord;
                const auto value = this->contains(parameter_point{coordinates});
                row.push_back(value ? std::optional{std::get<0>(*value)} : std::nullopt);
            }
        }
        return grid;
    }

    /**
     * Finds the closest sampled non-operational point using Euclidean distance in the original numeric coordinates.
     * Equal distances select the lexicographically smallest coordinate vector in sweep dimension order.
     *
     * @param target Coordinates in sweep dimension order. The target may be off the sampled grid.
     * @return The nearest sampled failure, or `std::nullopt` if no sampled point is non-operational.
     * @throws std::invalid_argument If the target or any sample lacks a finite coordinate for each dimension.
     * @throws std::overflow_error If the distance to the nearest sampled failure exceeds the range of a double.
     */
    [[nodiscard]] std::optional<nearest_non_operational_sample>
    nearest_non_operational(const parameter_point& target) const
    {
        const auto validate = [count = dimensions.size()](const std::vector<double>& coordinates)
        {
            if (coordinates.size() != count ||
                !std::ranges::all_of(coordinates, [](const double value) { return std::isfinite(value); }))
            {
                throw std::invalid_argument{"expected one finite coordinate per sweep dimension"};
            }
        };
        const auto& origin = target.get_parameters();
        validate(origin);

        std::optional<nearest_non_operational_sample> nearest{};
        std::vector<double>                           displacement(origin.size());
        this->for_each(
            [&](const parameter_point& sample, const auto& value)
            {
                const auto& coordinates = sample.get_parameters();
                validate(coordinates);
                if (std::get<0>(value) != operational_status::NON_OPERATIONAL)
                {
                    return;
                }
                double largest{};
                for (std::size_t i = 0; i < coordinates.size(); ++i)
                {
                    displacement[i] = coordinates[i] - origin[i];
                    largest         = std::max(largest, std::abs(displacement[i]));
                }
                double distance = largest;
                if (largest != 0.0 && std::isfinite(largest))
                {
                    // Power-of-two scaling keeps large and tiny offsets representable when squaring.
                    const int exponent = std::ilogb(largest);
                    double    sum{};
                    for (const auto offset : displacement)
                    {
                        const auto scaled = std::scalbn(offset, -exponent);
                        sum += scaled * scaled;
                    }
                    distance = std::scalbn(std::sqrt(sum), exponent);
                }
                if (!nearest ||
                    std::tie(distance, coordinates) < std::tie(nearest->distance, nearest->point.get_parameters()))
                {
                    nearest = nearest_non_operational_sample{.point        = sample,
                                                             .displacement = displacement,
                                                             .distance     = distance};
                }
            });
        if (nearest && !std::isfinite(nearest->distance))
        {
            throw std::overflow_error{"distance to nearest non-operational sample exceeds the range of a double"};
        }
        return nearest;
    }

  private:
    /**
     * The dimensions to sweep over. The first dimension is the x dimension, the second dimension is the y dimension,
     * etc.
     */
    std::vector<sweep_parameter> dimensions;
};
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
class critical_temperature_domain : public sidb::simulation::domain<parameter_point, operational_status, double>
{
  public:
    /**
     * Default constructor.
     */
    critical_temperature_domain() = default;
    /**
     * Standard constructor.
     *
     * @param dims Dimensions.
     */
    explicit critical_temperature_domain(const std::vector<sweep_parameter>& dims) : dimensions(dims) {}
    /**
     * Adds a dimension to sweep over. The first dimension is the x dimension, the second dimension is the y dimension,
     * etc.
     *
     * @param param The dimension to add.
     */
    void add_dimension(const sweep_parameter& param)
    {
        dimensions.push_back(param);
    }
    /**
     * Returns a specific dimension by index.
     *
     * @param index The index of the dimension to return.
     * @return The dimension at the specified index.
     * @throws std::out_of_range if the index is out of range.
     */
    [[nodiscard]] const sweep_parameter& get_dimension(const std::size_t index) const
    {
        return dimensions.at(index);
    }
    /**
     * Returns the number of dimensions to sweep over.
     *
     * @return The number of dimensions to sweep over.
     */
    [[nodiscard]]
    std::size_t get_number_of_dimensions() const noexcept
    {
        return dimensions.size();
    }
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

  private:
    /**
     * The dimensions to sweep over, ordered by priority. The first dimension is the x dimension, the second dimension
     * is the y dimension, etc.
     */
    std::vector<sweep_parameter> dimensions;
};

/**
 * A range of values for a dimension sweep. The range is defined by a minimum value, a maximum value and a step size.
 * Generated coordinates must occupy distinct `parameter_point` identity cells, whose width is
 * `utils::math::ERROR_MARGIN`. Domain algorithms throw `std::invalid_argument` if coordinates collide.
 */
struct operational_domain_value_range
{
    /**
     * The sweep parameter of the dimension.
     */
    sweep_parameter dimension;
    /**
     * The minimum value of the dimension sweep.
     * Defaults to 1.0.
     */
    double min{1.0};
    /**
     * The maximum value of the dimension sweep.
     * Defaults to 10.0.
     */
    double max{10.0};
    /**
     * The step size of the dimension sweep.
     * Defaults to 0.1.
     */
    double step{0.1};
};
/**
 * Parameters for the operational domain computation. The parameters are used across the different operational domain
 * computation algorithms.
 */
struct operational_domain_params
{
    /**
     * Operational parameters. Their timeout bounds the entire domain calculation across all parameter points and
     * workers. Finite budgets reject ClusterComplete and throw `utils::timeout_error` on expiration.
     */
    is_operational_params operational_params{};
    /**
     * @brief Dimensions to sweep over together with their value ranges, ordered by priority.
     *
     * The first dimension is the x dimension, the second dimension is the y dimension, etc.
     * The default sweeps relative permittivity and screening
     * distance from 1.0 to 10.0 in steps of 0.1.
     */
    std::vector<operational_domain_value_range> sweep_dimensions{
        operational_domain_value_range{.dimension = sweep_parameter::EPSILON_R},
        operational_domain_value_range{.dimension = sweep_parameter::LAMBDA_TF}};
    /**
     * @brief Number of worker threads to distribute the parameter points over.
     *
     * Defaults to the number of hardware threads, or `1` when that count is unavailable. Values below `1` are treated
     * as `1`.
     *
     * Pinning it makes wall-clock comparisons reproducible across runs and machines, and allows an operational domain
     * computation to leave cores free for other work.
     */
    std::size_t number_of_threads{std::max(std::size_t{std::thread::hardware_concurrency()}, std::size_t{1})};
    /**
     * Callback that receives the number of evaluated parameter points. The total is known for grid search, random
     * sampling, and adaptive sampling only.
     */
    utils::progress_callback on_progress{};
    /** @brief Reports logical worker activity with a fixed worker count for each invocation. */
    utils::worker_progress_callback on_worker_progress{};
    /**
     * @brief Seed of the random number generator that selects samples. Generated randomly if not specified.
     *
     * Within one build, a fixed seed reproduces the samples drawn by random sampling, adaptive sampling, flood fill,
     * and contour tracing, and thereby their resulting domains and statistics. Grid search evaluates every point
     * regardless of the seed. Timeouts and deadlines can still end a run at a different point.
     */
    std::optional<uint64_t> seed = std::nullopt;
};
/**
 * Statistics for the operational domain computation. The statistics are used across the different operational domain
 * computation algorithms.
 */
struct operational_domain_stats
{
    /**
     * The total runtime of the operational domain computation.
     */
    mockturtle::stopwatch<>::duration time_total{0};
    /**
     * Number of simulator invocations.
     */
    std::size_t num_simulator_invocations{0};
    /**
     * Number of evaluated parameter combinations.
     */
    std::size_t num_evaluated_parameter_combinations{0};
    /**
     * Number of parameter combinations, for which the layout is operational.
     */
    std::size_t num_operational_parameter_combinations{0};
    /**
     * Number of parameter combinations, for which the layout is non-operational.
     */
    std::size_t num_non_operational_parameter_combinations{0};
    /**
     * Total number of parameter points in the parameter space.
     */
    std::size_t num_total_parameter_points{0};
};

namespace detail
{

/**
 * Validates a sweep range and calculates its rounded number of steps.
 *
 * @param range Sweep bounds and step size.
 * @return The number of steps, excluding the initial point.
 * @throws std::invalid_argument if bounds are non-finite or reversed, the step is not finite and positive, or
 * the number of points exceeds the storage range.
 */
[[nodiscard]] inline std::size_t num_sweep_steps(const operational_domain_value_range& range)
{
    if (!std::isfinite(range.min) || !std::isfinite(range.max) || !std::isfinite(range.step) || range.max < range.min ||
        range.step <= 0.0)
    {
        throw std::invalid_argument("Invalid sweep range: finite ordered bounds and a positive finite step required");
    }
    const auto steps      = std::round((range.max - range.min) / range.step);
    const auto max_points = std::min(std::vector<std::size_t>{}.max_size(), std::vector<double>{}.max_size());
    if (!std::isfinite(steps) || steps >= static_cast<double>(max_points))
    {
        throw std::invalid_argument("Sweep point count exceeds the storage range");
    }
    return static_cast<std::size_t>(steps);
}

/**
 * Validates the sweep count, finite ordered bounds, positive finite steps, point counts, and the preconditions
 * of the operational domain sketch.
 *
 * The sketch, i.e., `operational_analysis_strategy::FILTER_ONLY`, determines the operational status by filtering
 * alone. It has two preconditions: the filtering steps are only defined when kinks are rejected, and they enumerate
 * the charge configurations of the canvas, which the layout's `LOGIC` dots define. If either is unmet, the sketch
 * evaluates nothing and silently falls back to a full simulation of the entire parameter space. Since that is the
 * exhaustive cost the sketch exists to avoid, an unmet precondition is rejected instead of being absorbed.
 *
 * @param lyt The layout the operational domain is computed for.
 * @param params The operational domain parameters to validate.
 * @param min_sweep_dimensions The number of sweep dimensions the calling algorithm requires at least. Grid search and
 * random sampling require at least one; flood fill and contour tracing need at least two.
 * @param algorithm_name The name of the calling algorithm, used to phrase the sweep dimension count error.
 * @throws std::invalid_argument if the parameters are invalid.
 */
inline void validate_operational_domain_params(const layout& lyt, const operational_domain_params& params,
                                               const std::size_t      min_sweep_dimensions = 1,
                                               const std::string_view algorithm_name       = "The operational domain")
{
    if (params.operational_params.sim_engine == engine::QUICKSIM && lyt.num_charged_defects() > 0)
    {
        throw std::invalid_argument("QuickSim does not support charged defects");
    }
    if (params.sweep_dimensions.size() < min_sweep_dimensions)
    {
        throw std::invalid_argument(
            fmt::format("{} is only applicable to {} or more dimensions", algorithm_name, min_sweep_dimensions));
    }

    if (params.operational_params.strategy_to_analyze_operational_status ==
        is_operational_params::operational_analysis_strategy::FILTER_ONLY)
    {
        if (params.operational_params.op_condition != is_operational_params::operational_condition::REJECT_KINKS)
        {
            throw std::invalid_argument("The operational domain sketch requires that kinks are rejected: the "
                                        "filtering steps are only defined for 'REJECT_KINKS'");
        }
        if (lyt.num_dots_with_tag(dot_tag::LOGIC) == 0)
        {
            throw std::invalid_argument("The operational domain sketch requires a canvas: the layout has no 'LOGIC' "
                                        "dots for the filtering steps to enumerate");
        }
    }

    for (const auto& range : params.sweep_dimensions)
    {
        static_cast<void>(num_sweep_steps(range));
    }
}

/**
 * @brief Evaluates SiDB operation or critical temperature across a parameter domain.
 *
 * @tparam OpDomain Domain that stores operational statuses or critical temperatures.
 */
template <typename OpDomain = operational_domain>
class operational_domain_impl
{
  public:
    /**
     * Standard constructor. Initializes the layout, the truth table, the parameters and the statistics. Also
     * detects the output BDL pair, which is necessary for the operational domain computation. The layout must
     * have exactly one output BDL pair.
     *
     * @param source_layout SiDB layout to be evaluated.
     * @param tt Expected Boolean function of the layout given as a multi-output truth table.
     * @param ps Parameters for the operational domain computation.
     * @param st Statistics of the process.
     */
    operational_domain_impl(const layout& source_layout, const std::vector<kitty::dynamic_truth_table>& tt,
                            const operational_domain_params& ps, operational_domain_stats& st) :
            sidb_layout{source_layout},
            truth_table{tt},
            params{checked_parameters(ps)},
            stats{st},
            output_bdl_pairs{
                detect_bdl_pairs(source_layout, sidb::dot_tag::OUTPUT,
                                 ps.operational_params.input_bdl_iterator_params.bdl_wire_params.bdl_pairs_params)},
            num_dimensions{params.sweep_dimensions.size()},
            input_bdl_wires{detect_bdl_wires(source_layout,
                                             params.operational_params.input_bdl_iterator_params.bdl_wire_params,
                                             bdl_wire_selection::INPUT)},
            output_bdl_wires{detect_bdl_wires(source_layout,
                                              params.operational_params.input_bdl_iterator_params.bdl_wire_params,
                                              bdl_wire_selection::OUTPUT)},
            input_pattern_layouts{generate_bdl_input_pattern_layouts(
                source_layout, params.operational_params.input_bdl_iterator_params, input_bdl_wires)},
            generator{params.seed ? *params.seed : std::random_device{}()}
    {
        // The canvas contains the LOGIC sites that the filter-only operational analysis evaluates. The entry points
        // in `is_operational` build theirs with the same helper, so the two agree by construction.
        canvas_lyt = canvas_of(source_layout);

        // the public entry points reject a `FILTER_ONLY` request on a layout without `LOGIC` dots, so this may only
        // be empty for the strategies that do not need a canvas
        assert(((params.operational_params.strategy_to_analyze_operational_status !=
                 is_operational_params::operational_analysis_strategy::FILTER_ONLY) ||
                !canvas_lyt.is_empty()) &&
               "No logic dots found in the layout");

        initialize_sweep();
    }
    /**
     * Initializes the layout, parameters, and statistics for a physical-validity sweep.
     *
     * @param source_layout SiDB layout to be evaluated.
     * @param ps Parameters for the operational domain computation.
     * @param st Statistics of the process.
     */
    // The implementation stores a reference to the caller-owned layout.
    // NOLINTNEXTLINE(modernize-pass-by-value)
    operational_domain_impl(const layout& source_layout, const operational_domain_params& ps,
                            operational_domain_stats& st) :
            sidb_layout{source_layout},
            truth_table{std::vector<kitty::dynamic_truth_table>{}},
            params{checked_parameters(ps)},
            stats{st},
            num_dimensions{params.sweep_dimensions.size()},
            generator{params.seed ? *params.seed : std::random_device{}()}
    {

        initialize_sweep();
    }
    /**
     * Performs a grid search over the specified parameter ranges with the specified step sizes. The grid search
     * evaluates the product of the step counts of all sweep dimensions. The operational status is computed for each
     * parameter combination.
     *
     * @return The operational domain of the layout.
     */
    [[nodiscard]] OpDomain grid_search()
    {
        utils::check_deadline(params.operational_params.deadline);
        const mockturtle::stopwatch stop{stats.time_total};

        const auto all_index_combinations = fiction::utils::math::cartesian_combinations(indices);

        std::vector<step_point> all_step_points{};
        all_step_points.reserve(all_index_combinations.size());

        std::ranges::transform(all_index_combinations, std::back_inserter(all_step_points),
                               [](const auto& comb) { return step_point{comb}; });

        // shuffle the step points to simulate in random order. This helps with load-balancing since
        // operational/non-operational points are usually clustered. However, non-operational points can be simulated
        // faster on average because of the early termination condition. Thus, threads that mainly simulate
        // non-operational points will finish earlier and will be idle while other threads are still simulating the more
        // expensive operational points
        std::ranges::shuffle(all_step_points, generator);

        progress.set_total(all_step_points.size());

        simulate_operational_status_in_parallel(all_step_points);

        log_stats();

        return op_domain;
    }
    /**
     * Performs a random sampling of the specified number of samples within the specified parameter range. The
     * operational status is computed for each sample point.
     *
     * @param samples Number of random samples to be taken.
     * @return The (partial) operational domain of the layout.
     */
    [[nodiscard]] OpDomain random_sampling(const std::size_t samples)
    {
        const mockturtle::stopwatch stop{stats.time_total};

        const auto step_point_samples = generate_random_step_points(samples);

        progress.set_total(step_point_samples.size());

        simulate_operational_status_in_parallel(step_point_samples);

        log_stats();

        return op_domain;
    }
    /**
     * Samples up to `samples` distinct grid points, concentrating them around operational samples while keeping
     * them spread out. The first fifth of the budget is a Latin hypercube design over the whole grid. The rest is
     * drawn in rounds, each from a defensive mixture: with probability 0.1, a uniform grid point; otherwise, a
     * Gaussian step around an operational sample. The parent is chosen with probability inversely proportional to
     * the number of samples within one bandwidth of it, and the per-dimension bandwidth follows Scott's rule for
     * the operational samples, floored at one grid step. Each new point is the best of eight such candidates under
     * Mitchell's criterion, i.e., the one farthest from all samples taken so far. Distances use coordinates
     * normalized to `[0, 1]` per dimension. Every round is evaluated in parallel before the next one is drawn.
     *
     * @param samples Maximum number of distinct grid points to evaluate.
     * @return The (partial) operational domain of the layout.
     */
    [[nodiscard]] OpDomain adaptive_sampling(const std::size_t samples)
    {
        utils::check_deadline(params.operational_params.deadline);
        const mockturtle::stopwatch stop{stats.time_total};

        constexpr double      initial_fraction   = 0.2;
        constexpr double      defensive_fraction = 0.1;
        constexpr std::size_t num_candidates     = 8;
        constexpr std::size_t num_rounds         = 16;

        const auto budget = std::min(samples, num_parameter_points);
        progress.set_total(budget);

        // normalized coordinates and operational status of every evaluated point, in evaluation order
        std::vector<std::vector<double>> coordinates{};
        std::vector<bool>                operational{};
        phmap::btree_set<step_point>     known{};
        coordinates.reserve(budget);
        operational.reserve(budget);

        const auto normalize = [this](const step_point& sp)
        {
            std::vector<double> x(num_dimensions);
            for (auto d = 0u; d < num_dimensions; ++d)
            {
                const auto last = indices[d].size() - 1;
                x[d]            = last == 0 ? 0.0 : static_cast<double>(sp.step_values[d]) / static_cast<double>(last);
            }
            return x;
        };
        const auto squared_distance = [](const std::vector<double>& a, const std::vector<double>& b)
        {
            double sum{};
            for (std::size_t d = 0; d < a.size(); ++d)
            {
                sum += (a[d] - b[d]) * (a[d] - b[d]);
            }
            return sum;
        };
        const auto evaluate = [&](const std::vector<step_point>& batch)
        {
            simulate_operational_status_in_parallel(batch);
            for (const auto& sp : batch)
            {
                coordinates.push_back(normalize(sp));
                const auto status = op_domain.contains(to_parameter_point(sp));
                operational.push_back(status.has_value() && std::get<0>(*status) == operational_status::OPERATIONAL);
            }
        };

        // Latin hypercube design: each dimension is split into n strata, each hit exactly once
        const auto num_initial = std::min(
            budget, std::max(std::size_t{1}, static_cast<std::size_t>(initial_fraction * static_cast<double>(budget))));
        std::vector<std::vector<std::size_t>> strata(num_dimensions, std::vector<std::size_t>(num_initial));
        for (auto& perm : strata)
        {
            std::iota(perm.begin(), perm.end(), std::size_t{0});
            std::ranges::shuffle(perm, generator);
        }
        std::uniform_real_distribution<double> unit{0.0, 1.0};
        std::vector<step_point>                batch{};
        for (std::size_t i = 0; i < num_initial; ++i)
        {
            std::vector<std::size_t> steps(num_dimensions);
            for (auto d = 0u; d < num_dimensions; ++d)
            {
                const auto m = indices[d].size();
                steps[d]     = std::min(
                    m - 1, static_cast<std::size_t>((static_cast<double>(strata[d][i]) + unit(generator)) /
                                                    static_cast<double>(num_initial) * static_cast<double>(m)));
            }
            if (step_point sp{std::move(steps)}; known.insert(sp).second)
            {
                batch.push_back(std::move(sp));
            }
        }
        evaluate(batch);

        const auto uniform_point = [&]()
        {
            std::vector<std::size_t> steps(num_dimensions);
            for (auto d = 0u; d < num_dimensions; ++d)
            {
                steps[d] = std::uniform_int_distribution<std::size_t>{0, indices[d].size() - 1}(generator);
            }
            return step_point{std::move(steps)};
        };
        // If all candidates are known, scan cyclically from a random index to the first unknown point.
        const auto unknown_point = [&]()
        {
            auto linear = std::uniform_int_distribution<std::size_t>{0, num_parameter_points - 1}(generator);
            while (true)
            {
                std::vector<std::size_t> steps(num_dimensions);
                auto                     rest = linear;
                for (auto d = 0u; d < num_dimensions; ++d)
                {
                    steps[d] = rest % indices[d].size();
                    rest /= indices[d].size();
                }
                if (step_point sp{std::move(steps)}; !known.contains(sp))
                {
                    return sp;
                }
                linear = (linear + 1) % num_parameter_points;
            }
        };

        // Feedback depends on the number of distinct initial points, irrespective of how many workers evaluate them.
        const auto remaining  = budget - coordinates.size();
        const auto batch_size = (remaining / num_rounds) + (remaining % num_rounds != 0 ? 1u : 0u);

        while (coordinates.size() < budget)
        {
            utils::check_deadline(params.operational_params.deadline);

            std::vector<std::size_t> parents{};
            for (std::size_t i = 0; i < operational.size(); ++i)
            {
                if (operational[i])
                {
                    parents.push_back(i);
                }
            }

            // Scott's rule bandwidth of the operational samples, floored at one grid step
            std::vector<double> bandwidth(num_dimensions, 1.0);
            const auto          scott = std::pow(static_cast<double>(std::max(parents.size(), std::size_t{1})),
                                                 -1.0 / (static_cast<double>(num_dimensions) + 4.0));
            for (auto d = 0u; d < num_dimensions; ++d)
            {
                // standard deviation of a uniform distribution on [0, 1], used until two operational points exist
                double sigma = 1.0 / std::sqrt(12.0);
                if (parents.size() >= 2)
                {
                    double mean{};
                    double sq{};
                    for (const auto p : parents)
                    {
                        mean += coordinates[p][d];
                        sq += coordinates[p][d] * coordinates[p][d];
                    }
                    mean /= static_cast<double>(parents.size());
                    sigma = std::sqrt(std::max(0.0, (sq / static_cast<double>(parents.size())) - (mean * mean)));
                }
                const auto last = indices[d].size() - 1;
                bandwidth[d]    = std::max(sigma * scott, last == 0 ? 1.0 : 1.0 / static_cast<double>(last));
            }

            // inverse local sample density: crowded parents are picked less often
            // These scans and best-candidate selection take quadratic time in the budget. A spatial index
            // could reduce the overhead for large budgets or inexpensive simulations.
            std::vector<double> weights{};
            weights.reserve(parents.size());
            for (const auto p : parents)
            {
                std::size_t crowd{};
                for (const auto& x : coordinates)
                {
                    double scaled{};
                    for (auto d = 0u; d < num_dimensions; ++d)
                    {
                        const auto z = (x[d] - coordinates[p][d]) / bandwidth[d];
                        scaled += z * z;
                    }
                    crowd += scaled <= 1.0 ? 1 : 0;
                }
                weights.push_back(1.0 / static_cast<double>(crowd));
            }
            std::discrete_distribution<std::size_t> pick_parent{weights.cbegin(), weights.cend()};
            std::normal_distribution<double>        gaussian{0.0, 1.0};

            const auto propose = [&]()
            {
                if (parents.empty() || unit(generator) < defensive_fraction)
                {
                    return uniform_point();
                }
                const auto&              parent = coordinates[parents[pick_parent(generator)]];
                std::vector<std::size_t> steps(num_dimensions);
                for (auto d = 0u; d < num_dimensions; ++d)
                {
                    // reflect at the borders to keep the kernel mass inside the grid
                    auto x          = std::fabs(parent[d] + (bandwidth[d] * gaussian(generator)));
                    x               = 1.0 - std::fabs(1.0 - std::fmod(x, 2.0));
                    const auto last = indices[d].size() - 1;
                    steps[d]        = static_cast<std::size_t>(std::lround(x * static_cast<double>(last)));
                }
                return step_point{std::move(steps)};
            };

            batch.clear();
            std::vector<std::vector<double>> batch_coordinates{};
            const auto                       round_size = std::min(batch_size, budget - coordinates.size());
            while (batch.size() < round_size)
            {
                // Mitchell's best candidate: keep the candidate farthest from every point sampled so far
                std::optional<step_point> best{};
                double                    best_distance = -1.0;
                for (std::size_t c = 0; c < num_candidates; ++c)
                {
                    auto candidate = propose();
                    if (known.contains(candidate))
                    {
                        continue;
                    }
                    const auto x       = normalize(candidate);
                    auto       nearest = std::numeric_limits<double>::infinity();
                    for (const auto& y : coordinates)
                    {
                        nearest = std::min(nearest, squared_distance(x, y));
                    }
                    for (const auto& y : batch_coordinates)
                    {
                        nearest = std::min(nearest, squared_distance(x, y));
                    }
                    if (nearest > best_distance)
                    {
                        best_distance = nearest;
                        best          = std::move(candidate);
                    }
                }
                auto chosen = best.has_value() ? std::move(*best) : unknown_point();
                known.insert(chosen);
                batch_coordinates.push_back(normalize(chosen));
                batch.push_back(std::move(chosen));
            }
            evaluate(batch);
        }

        log_stats();

        return op_domain;
    }
    /**
     * Performs flood fill to determine the operational domain. The algorithm first performs a random sampling of the
     * specified number of samples. From each operational point found in this way, it starts the flood fill. The
     * operational domain will finally only contain up to `samples` random non-operational points as well as all
     * operational points that are reachable via flood fill from the found operational points plus a one pixel wide
     * border around the domain.
     *
     * Both phases are parallelized. The flood fill itself uses a pool of worker threads that share a single work
     * queue, since the points to explore are only discovered as the exploration proceeds. Each step point is scheduled
     * at most once, so no parameter point is simulated twice. The result does not depend on the order in which the
     * points are explored and is, therefore, independent of the thread scheduling.
     *
     * @param samples Maximum number of random samples to be taken before flood fill.
     * @param given_parameter_point Optional parameter point in the parameter space. If it lies within the
     * operational region, it is used as a starting point for flood fill.
     * @return The (partial) operational domain of the layout.
     * @throws std::invalid_argument if fewer than two dimensions are swept or the seed is outside the sweep grid.
     * @throws std::bad_alloc if sampling or a flood-fill worker cannot allocate storage.
     */
    [[nodiscard]] OpDomain flood_fill(const std::size_t                     samples,
                                      const std::optional<parameter_point>& given_parameter_point = std::nullopt)
    {
        if (num_dimensions < 2)
        {
            throw std::invalid_argument("Flood fill requires at least two sweep dimensions");
        }

        const mockturtle::stopwatch stop{stats.time_total};

        auto step_point_samples = generate_random_step_points(samples);

        if (given_parameter_point.has_value())
        {
            step_point_samples.push_back(to_step_point(given_parameter_point.value()));
        }

        // the samples are generated in lexicographic order, which distributes poorly over the slice-based thread
        // assignment; shuffle them for better load balancing. The order is irrelevant for the flood fill itself
        std::ranges::shuffle(step_point_samples, generator);

        simulate_operational_status_in_parallel(step_point_samples);

        // a queue of (x, y[, z]) dimension step points to be evaluated, and the set of step points that have already
        // been scheduled for evaluation. Both are guarded by `queue_mutex` together with `active_workers` below
        std::deque<step_point>       queue{};
        phmap::btree_set<step_point> scheduled{};

        // this termination logic is hand-rolled rather than built on `std::jthread` with
        // `std::stop_source`/`std::stop_token` and the C++20 `std::condition_variable_any::wait` stop-token overload.
        // Apple's libc++ ships the `<stop_token>` and `<__thread/jthread.h>` headers but keeps their contents behind
        // `-fexperimental-library`, so including them defines no `__cpp_lib_jthread` and declares neither
        // `std::jthread` nor `std::stop_token`. Verified on the macOS CI runner on 2026-08-17: Apple clang 17.0.0
        // (Xcode 16.4, macos-15) fails the probe with "use of undeclared identifier '__cpp_lib_jthread'". Upstream
        // libc++ un-gated the feature in LLVM 20, which Apple Clang has not picked up yet. A single portable
        // implementation was preferred over a feature-detected second copy. Revisit once Apple Clang un-gates it
        std::mutex              queue_mutex{};
        std::condition_variable queue_cv{};

        // the number of workers that popped a step point but have not yet reported back their discovered neighbors
        std::size_t active_workers = 0;

        // set once the flood fill is complete, which lets all waiting workers terminate
        bool finished = false;

        // a utility function that gathers the neighbors of `sp` that are not already known. This is the expensive part
        // of the discovery, so it is deliberately called without holding `queue_mutex`
        const auto unknown_neighborhood = [this](const step_point& sp)
        {
            std::vector<step_point> unknown{};

            const auto neighborhood = moore_neighborhood(sp);

            std::ranges::copy_if(neighborhood, std::back_inserter(unknown),
                                 [this](const auto& m) { return !op_domain.contains(to_parameter_point(m)); });

            return unknown;
        };

        // a utility function that adds the given step points to the queue for further evaluation. Each step point is
        // scheduled at most once, which ensures that no parameter point is simulated twice. Must be called under lock
        const auto schedule_points = [&queue, &scheduled](const std::vector<step_point>& step_points)
        {
            for (const auto& sp : step_points)
            {
                if (scheduled.insert(sp).second)
                {
                    queue.push_back(sp);
                }
            }
        };

        // seed the queue with the neighbors of each operational sample
        op_domain.for_each(
            [this, &schedule_points, &unknown_neighborhood](const auto& param_point, const auto& status)
            {
                if (std::get<0>(status) == operational_status::OPERATIONAL)
                {
                    schedule_points(unknown_neighborhood(to_step_point(param_point)));
                }
            });

        // if random sampling did not find a single operational point, there is nothing to flood fill
        if (!queue.empty())
        {
            const auto stop_workers = [&]()
            {
                const std::scoped_lock lock{queue_mutex};
                finished = true;
                queue_cv.notify_all();
            };

            const auto worker = [&](const std::size_t id)
            {
                const utils::worker_progress_scope worker_scope{worker_progress, id};
                std::size_t                        completed{};
                try
                {
                    while (true)
                    {
                        std::unique_lock lock{queue_mutex};

                        queue_cv.wait(lock, [&queue, &finished]() noexcept { return !queue.empty() || finished; });

                        // Stop every worker after completion or another worker fails.
                        if (finished)
                        {
                            return;
                        }

                        // fetch the step point and remove it from the queue
                        const auto sp = queue.front();
                        queue.pop_front();

                        ++active_workers;

                        lock.unlock();
                        worker_progress.update(id, "exploring parameter points", completed);

                        // determine the operational status and, if the point is operational, its yet unknown neighbors.
                        // No lock is held here, which is what enables the parallelism in the first place
                        const auto discovered = is_step_point_operational(sp) == operational_status::OPERATIONAL ?
                                                    unknown_neighborhood(sp) :
                                                    std::vector<step_point>{};

                        worker_progress.update(id, "exploring parameter points", ++completed);
                        lock.lock();

                        if (finished)
                        {
                            return;
                        }

                        schedule_points(discovered);

                        --active_workers;

                        // the flood fill is complete only once the queue has run dry and no worker is left that could
                        // still discover new points
                        finished = queue.empty() && active_workers == 0;

                        if (finished || !queue.empty())
                        {
                            queue_cv.notify_all();
                        }
                    }
                }
                catch (...)
                {
                    stop_workers();
                    throw;
                }
            };

            std::vector<std::future<void>> workers{};
            workers.reserve(number_of_threads);

            try
            {
                for (std::size_t i = 0; i < number_of_threads; ++i)
                {
                    workers.emplace_back(std::async(std::launch::async, worker, i));
                }

                for (auto& worker_result : workers)
                {
                    worker_result.get();
                }
            }
            catch (...)
            {
                // Wake blocked workers before the futures wait for their completion.
                stop_workers();
                throw;
            }
        }

        log_stats();

        return op_domain;
    }
    /**
     * Samples up to the specified number of random points, then traces the boundary of each sampled operational
     * island. The domain contains the sampled points, operational boundaries, and their non-operational neighbors.
     *
     * @param samples Maximum number of random samples to be taken before contour tracing.
     * @return The (partial) operational domain of the layout.
     */
    [[nodiscard]] OpDomain contour_tracing(const std::size_t samples)
    {
        assert(num_dimensions >= 2 && "Contour tracing is only supported for two or more dimensions");

        // Moore contour tracing walks a closed curve by repeatedly taking the next neighbor in clockwise order. That
        // ordering exists only in the plane, so three or more dimensions, where the boundary is a surface rather than
        // a curve, need the boundary-collecting variant instead
        return num_dimensions == 2 ? trace_contour_curve(samples) : trace_boundary_surface(samples);
    }
    /**
     * Traces the contour of the operational domain in two dimensions by Moore contour tracing.
     *
     * @param samples Maximum number of random samples to be taken before contour tracing.
     * @return The (partial) operational domain of the layout.
     */
    [[nodiscard]] OpDomain trace_contour_curve(const std::size_t samples)
    {
        assert(num_dimensions == 2 && "Moore contour tracing is only supported for two dimensions");

        const mockturtle::stopwatch stop{stats.time_total};

        const auto step_point_samples = generate_random_step_points(samples);

        simulate_operational_status_in_parallel(step_point_samples);

        const auto next_clockwise_point = [](std::vector<step_point>& neighborhood,
                                             const step_point&        backtrack) -> step_point
        {
            assert(std::ranges::find(neighborhood, backtrack) != neighborhood.cend() &&
                   "The backtrack point must be part of the neighborhood");

            while (neighborhood.back() != backtrack)
            {
                std::ranges::rotate(neighborhood, neighborhood.begin() + 1);
            }

            return neighborhood.front();
        };

        // for each sampled point
        for (const auto& starting_point : step_point_samples)
        {
            utils::check_deadline(params.operational_params.deadline);
            // if the current starting point is non-operational, skip to the next one
            const auto domain_value = op_domain.contains(to_parameter_point(starting_point));
            if (domain_value.has_value())
            {
                if (std::get<0>(domain_value.value()) == operational_status::NON_OPERATIONAL)
                {
                    continue;
                }
            }

            // if the current step point has been inferred as operational, skip to the next one
            if (is_step_point_inferred_operational(starting_point))
            {
                continue;
            }

            // find an operational point on the contour starting from the randomly determined starting point
            const auto contour_starting_point = find_operational_contour_step_point(starting_point);

            auto current_contour_point = contour_starting_point;

            // all step points visited by the contour trace; they form a closed 8-connected curve that encloses the
            // operational area `starting_point` is located in
            phmap::btree_set<step_point> contour{contour_starting_point};

            const auto x = current_contour_point.step_values.at(0);
            const auto y = current_contour_point.step_values.at(1);

            auto backtrack_point = x == 0 ? current_contour_point : step_point{{x - 1, y}};

            auto current_neighborhood = moore_neighborhood_2d(current_contour_point);

            auto next_point = contour_starting_point;
            /** @brief Counts consecutive non-operational neighbors. */
            std::size_t non_operational_neighbors{0};

            if (!current_neighborhood.empty())
            {
                next_point = current_contour_point == backtrack_point ?
                                 current_neighborhood.front() :
                                 next_clockwise_point(current_neighborhood, backtrack_point);
            }

            while (next_point != contour_starting_point)
            {
                const auto operational_status = is_step_point_operational(next_point);

                if (operational_status == operational_status::OPERATIONAL)
                {
                    backtrack_point       = current_contour_point;
                    current_contour_point = next_point;

                    contour.insert(current_contour_point);
                    non_operational_neighbors = 0;
                }
                else
                {
                    backtrack_point = next_point;
                    if (++non_operational_neighbors == current_neighborhood.size())
                    {
                        break;
                    }
                }

                current_neighborhood = moore_neighborhood_2d(current_contour_point);
                next_point           = next_clockwise_point(current_neighborhood, backtrack_point);
            }

            infer_operational_status_in_enclosing_contour(starting_point, contour);
        }

        log_stats();

        return op_domain;
    }
    /**
     * Traces the boundary surface of the operational domain in three or more dimensions.
     *
     * This serves the same purpose as the two-dimensional Moore contour trace — sample only the boundary of an
     * operational region and infer its interior — but collects the boundary instead of walking it. A closed curve can
     * be walked because its neighbors admit a cyclic order; a closed surface cannot, so the boundary is gathered by a
     * parallel breadth-first search over operational points with a non-operational Moore neighbor or a range edge.
     * Workers share the classification cache and schedule each point once; interior inference runs after they join. The
     * resulting set is closed under the Moore neighborhood, which is what the interior inference requires.
     *
     * @param samples Maximum number of random samples to be taken before tracing.
     * @param initial_points Additional seeds, rounded up to sweep grid points and deduplicated with the random samples.
     * @throws std::invalid_argument if an additional seed has the wrong dimensions or lies outside the sweep grid.
     * @return The (partial) operational domain of the layout.
     */
    [[nodiscard]] OpDomain trace_boundary_surface(const std::size_t                   samples,
                                                  const std::vector<parameter_point>& initial_points = {})
    {
        assert(num_dimensions >= 3 && "Boundary surface tracing is intended for three or more dimensions");

        const mockturtle::stopwatch stop{stats.time_total};

        auto step_point_samples = generate_random_step_points(samples);

        for (const auto& pp : initial_points)
        {
            step_point_samples.push_back(to_step_point(pp));
        }
        if (!initial_points.empty())
        {
            std::ranges::sort(step_point_samples);
            step_point_samples.erase(std::unique(step_point_samples.begin(), step_point_samples.end()),
                                     step_point_samples.end());
        }

        simulate_operational_status_in_parallel(step_point_samples);

        // Serialize only overlapping cache misses. Each point always uses the same stripe, so two workers cannot
        // simulate it twice; cache hits do not take a stripe lock. No worker holds more than one stripe at a time.
        std::array<std::mutex, 256> simulation_mutexes{};
        const auto                  classify = [this, &simulation_mutexes](const step_point& sp)
        {
            utils::check_deadline(params.operational_params.deadline);
            const auto pp = to_parameter_point(sp);
            if (const auto cached = op_domain.contains(pp); cached.has_value())
            {
                return std::get<0>(*cached);
            }
            const std::scoped_lock lock{
                simulation_mutexes.at(std::hash<parameter_point>{}(pp) % simulation_mutexes.size())};
            return is_step_point_operational(sp);
        };

        // a step point is on the boundary if it is operational and borders a non-operational point or the edge of the
        // parameter range. The latter is implied: `moore_neighborhood` does not gather points outside the range, so a
        // point at the edge has fewer than `3^n - 1` neighbors.
        //
        // the neighborhood is returned alongside the verdict so that the expansion below does not have to rebuild it.
        // It grows as `3^n - 1`, so recomputing it once per popped point gets expensive in higher dimensions
        const auto neighborhood_and_boundary_status = [this, &classify](const step_point& sp)
        {
            auto neighborhood = moore_neighborhood(sp);

            if (neighborhood.size() < static_cast<std::size_t>(std::pow(3, num_dimensions)) - 1)
            {
                return std::pair{std::move(neighborhood), true};
            }

            const auto on_boundary =
                std::ranges::any_of(neighborhood, [&classify](const auto& m)
                                    { return classify(m) == operational_status::NON_OPERATIONAL; });

            return std::pair{std::move(neighborhood), on_boundary};
        };

        // Retain completed surfaces so another seed on the same surface does not retrace it.
        std::vector<phmap::btree_set<step_point>> completed_contours{};
        for (const auto& starting_point : step_point_samples)
        {
            utils::check_deadline(params.operational_params.deadline);
            // if the current starting point is non-operational, skip to the next one
            const auto domain_value = op_domain.contains(to_parameter_point(starting_point));
            if (domain_value.has_value())
            {
                if (std::get<0>(domain_value.value()) == operational_status::NON_OPERATIONAL)
                {
                    continue;
                }
            }

            // if the current step point has been inferred as operational, skip to the next one
            if (is_step_point_inferred_operational(starting_point))
            {
                continue;
            }

            // find an operational point on the boundary starting from the randomly determined starting point
            const auto boundary_starting_point = find_operational_contour_step_point(starting_point);

            const auto completed =
                std::ranges::find_if(completed_contours, [&boundary_starting_point](const auto& contour)
                                     { return contour.contains(boundary_starting_point); });
            if (completed != completed_contours.end())
            {
                infer_operational_status_in_enclosing_contour(starting_point, *completed);
                continue;
            }

            // all step points visited by the boundary trace; they form a closed surface that encloses the operational
            // region `starting_point` is located in
            phmap::btree_set<step_point> contour{};

            std::deque<step_point>       queue{boundary_starting_point};
            phmap::btree_set<step_point> visited{boundary_starting_point};
            std::mutex                   queue_mutex{};
            std::condition_variable      queue_cv{};
            std::size_t                  active_workers = 0;
            bool                         finished       = false;

            const auto stop_workers = [&]()
            {
                const std::scoped_lock lock{queue_mutex};
                finished = true;
                queue_cv.notify_all();
            };

            const auto worker = [&]()
            {
                try
                {
                    while (true)
                    {
                        std::unique_lock lock{queue_mutex};
                        queue_cv.wait(lock, [&]() { return finished || !queue.empty(); });
                        if (finished)
                        {
                            return;
                        }
                        const auto sp = queue.front();
                        queue.pop_front();
                        ++active_workers;
                        lock.unlock();

                        std::vector<step_point> discovered{};
                        bool                    on_boundary = false;
                        if (classify(sp) == operational_status::OPERATIONAL)
                        {
                            auto neighborhood_status = neighborhood_and_boundary_status(sp);
                            on_boundary              = neighborhood_status.second;
                            if (on_boundary)
                            {
                                discovered = std::move(neighborhood_status.first);
                            }
                        }

                        lock.lock();
                        if (finished)
                        {
                            return;
                        }
                        if (on_boundary)
                        {
                            contour.insert(sp);
                        }
                        for (const auto& m : discovered)
                        {
                            if (visited.insert(m).second)
                            {
                                queue.push_back(m);
                            }
                        }
                        --active_workers;
                        finished = queue.empty() && active_workers == 0;
                        queue_cv.notify_all();
                    }
                }
                catch (...)
                {
                    stop_workers();
                    throw;
                }
            };

            std::vector<std::future<void>> workers{};
            workers.reserve(number_of_threads);
            try
            {
                if (number_of_threads == 1)
                {
                    worker();
                }
                else
                {
                    for (std::size_t i = 0; i < number_of_threads; ++i)
                    {
                        // A small surface can finish before the full worker team starts.
                        {
                            const std::scoped_lock lock{queue_mutex};
                            if (finished)
                            {
                                break;
                            }
                        }
                        workers.emplace_back(std::async(std::launch::async, worker));
                    }
                }
                for (auto& result : workers)
                {
                    result.get();
                }
            }
            catch (...)
            {
                // Wake blocked workers before future destruction waits for them.
                stop_workers();
                throw;
            }

            infer_operational_status_in_enclosing_contour(starting_point, contour);
            completed_contours.push_back(std::move(contour));
        }

        log_stats();

        return op_domain;
    }
    /**
     * Performs a grid search over the specified parameter ranges. For each physical parameter combination found for
     * which the given CDS is physically valid, it is determined whether the CDS is the ground state or the n-th excited
     * state.
     *
     * @param cd Charge distribution to evaluate.
     * @return All physically valid physical parameters and the excited state number.
     */
    [[nodiscard]] sidb::simulation::domain<parameter_point, uint64_t>
    grid_search_for_physically_valid_parameters(const charge_distribution& cd)
    {
        utils::check_deadline(params.operational_params.deadline);
        sidb::simulation::domain<parameter_point, uint64_t> suitable_params_domain{};

        const mockturtle::stopwatch stop{stats.time_total};

        // Cartesian product of all step point indices
        const auto all_index_combinations = fiction::utils::math::cartesian_combinations(indices);
        progress.set_total(all_index_combinations.size());

        // number of threads. Floored at `1` so that the slice arithmetic below stays well-defined when there is
        // nothing to distribute; the `start >= end` guard in the loop then keeps the worker from being launched
        const auto num_threads = std::max(std::min(number_of_threads, all_index_combinations.size()), std::size_t{1});

        // calculate the size of each slice
        const auto slice_size = (all_index_combinations.size() + num_threads - 1) / num_threads;

        // launch threads, each with its own slice of random step points
        std::vector<std::future<void>> threads{};
        threads.reserve(num_threads);

        for (auto i = 0ul; i < num_threads; ++i)
        {
            const auto start = i * slice_size;
            const auto end   = std::min(start + slice_size, all_index_combinations.size());

            if (start >= end)
            {
                break;  // no more work to distribute
            }

            threads.emplace_back(
                std::async(std::launch::async,
                           [this, &cd, i, start, end, &all_index_combinations]
                           {
                               const utils::worker_progress_scope worker_scope{worker_progress, i};
                               std::size_t                        completed{};
                               worker_progress.update(i, "parameter points", 0, end - start);
                               for (auto it = all_index_combinations.cbegin() + static_cast<int64_t>(start);
                                    it != all_index_combinations.cbegin() + static_cast<int64_t>(end); ++it)
                               {
                                   is_step_point_suitable(cd, step_point{*it});  // construct a step_point
                                   worker_progress.update(i, "parameter points", ++completed, end - start);
                               }
                           }));
        }

        // wait for all threads to complete
        for (auto& thread : threads)
        {
            if (thread.valid())
            {
                thread.get();
            }
        }

        sidb::model::simulation_parameters sim_params = params.operational_params.sim_params;

        op_domain.for_each(
            [&sim_params, &cd, this, &suitable_params_domain](const auto& param_point, const auto& status)
            {
                utils::check_deadline(params.operational_params.deadline);
                if constexpr (std::is_same_v<OpDomain, operational_domain>)
                {
                    if (std::get<0>(status) == operational_status::NON_OPERATIONAL)
                    {
                        return;
                    }

                    for (auto d = 0u; d < num_dimensions; ++d)
                    {
                        set_dimension_value(sim_params, param_point.get_parameters().at(d), d);
                    }

                    auto sim_results = result{};

                    if (params.operational_params.sim_engine == engine::QUICKEXACT)
                    {
                        // perform an exact ground state simulation
                        sim_results = sidb::simulation::engines::quickexact(
                            sidb_layout,
                            sidb::simulation::engines::quickexact_params{
                                .sim_params = sim_params,
                                .base_number_detection =
                                    sidb::simulation::engines::quickexact_params::automatic_base_number_detection::OFF,
                                .deadline = params.operational_params.deadline});
                    }
                    else if (params.operational_params.sim_engine == engine::EXGS)
                    {
                        // perform an exhaustive ground state simulation
                        sim_results = sidb::simulation::engines::exhaustive_ground_state_simulation(
                            sidb_layout, sim_params, {}, params.operational_params.deadline);
                    }
                    else if (params.operational_params.sim_engine == engine::QUICKSIM)
                    {
                        // perform a heuristic simulation
                        const sidb::simulation::engines::quicksim_params qs_params{
                            .sim_params      = sim_params,
                            .iteration_steps = 500,
                            .alpha           = 0.6,
                            .deadline        = params.operational_params.deadline};

                        if (const auto qs_result = sidb::simulation::engines::quicksim(sidb_layout, qs_params);
                            qs_result.has_value())
                        {
                            sim_results = qs_result.value();
                        }
                        else
                        {
                            return;
                        }
                    }
                    else
                    {
                        assert(false && "unsupported simulation engine");
                    }

                    const auto energy_dist =
                        sidb::simulation::analysis::calculate_energy_distribution(sim_results.charge_distributions);

                    const auto layout_energy = potential_landscape{sidb_layout, sim_params}.energy(cd);

                    // The excited-state number counts lower energy levels, not charge configurations.
                    uint64_t excited_state_number{};
                    bool     layout_energy_found{};
                    energy_dist.for_each(
                        [&](const double energy, const auto&)
                        {
                            if (std::abs(energy - layout_energy) < utils::math::ERROR_MARGIN)
                            {
                                layout_energy_found = true;
                            }
                            else if (energy < layout_energy)
                            {
                                ++excited_state_number;
                            }
                        });
                    if (layout_energy_found)
                    {
                        suitable_params_domain.add_value(param_point, std::make_tuple(excited_state_number));
                    }
                }
            });

        utils::check_deadline(params.operational_params.deadline);
        return suitable_params_domain;
    }
    /**
     * Returns the parameter points marked operational by contour interior inference, including sampled operational
     * points and reached contour points. Unsimulated points are absent from the returned operational domain; sampled
     * points can occur in both sets. These points enable inspection of the enclosure inference.
     *
     * @return The parameter points that have been inferred to be operational.
     */
    [[nodiscard]] std::vector<parameter_point> inferred_operational_parameter_points() const
    {
        std::vector<parameter_point> parameter_points{};
        parameter_points.reserve(inferred_op_domain.size());

        std::ranges::transform(inferred_op_domain, std::back_inserter(parameter_points),
                               [this](const auto& sp) { return to_parameter_point(sp); });

        return parameter_points;
    }

  private:
    /**
     * Builds the indices and values of each validated sweep dimension.
     *
     * @throws std::invalid_argument if a sweep range is invalid, the grid point count exceeds the storage range, or
     * coordinates occupy the same `parameter_point` identity cell.
     */
    void initialize_sweep()
    {
        indices.reserve(num_dimensions);
        values.reserve(num_dimensions);

        for (auto d = 0u; d < num_dimensions; ++d)
        {
            op_domain.add_dimension(params.sweep_dimensions.at(d).dimension);

            /** @brief Number of points retained in this sweep dimension. */
            auto num_points = num_sweep_steps(params.sweep_dimensions.at(d)) + 1;

            // Discard the final step when its coordinate exceeds the upper bound.
            if ((params.sweep_dimensions.at(d).min +
                 (static_cast<double>(num_points - 1) * params.sweep_dimensions.at(d).step)) -
                    params.sweep_dimensions.at(d).max >
                fiction::utils::math::ERROR_MARGIN)
            {
                --num_points;
            }

            // Colliding grids can request excessive storage, so validate before allocating their index grid.
            values.emplace_back();

            /** @brief Index of the coordinate generated for this dimension. */
            for (std::size_t i = 0; i < num_points; ++i)
            {
                /** @brief Coordinate generated for this sweep step. */
                const auto value =
                    params.sweep_dimensions.at(d).min + (static_cast<double>(i) * params.sweep_dimensions.at(d).step);
                if (!values.at(d).empty() &&
                    parameter_value_identity(values.at(d).back()) == parameter_value_identity(value))
                {
                    throw std::invalid_argument(
                        "Sweep coordinates must occupy distinct parameter-point identity cells");
                }
                values.at(d).push_back(value);
            }

            if (num_parameter_points > std::numeric_limits<std::size_t>::max() / values.at(d).size())
            {
                throw std::invalid_argument("Sweep grid point count exceeds the storage range");
            }
            num_parameter_points *= values.at(d).size();

            indices.emplace_back(num_points);
            std::iota(indices.at(d).begin(), indices.at(d).end(), std::size_t{0});
        }
    }
    /**
     * The SiDB layout to investigate.
     */
    const layout& sidb_layout;
    /**
     * The logical specification of the layout.
     */
    const std::vector<kitty::dynamic_truth_table> truth_table;
    /**
     * The parameters for the operational domain computation.
     */
    operational_domain_params params;
    /**
     * The statistics of the operational domain computation.
     */
    operational_domain_stats& stats;
    /**
     * The output BDL pairs of the layout.
     */
    const std::vector<bdl_pair> output_bdl_pairs;
    /**
     * The number of dimensions.
     */
    const std::size_t num_dimensions;
    /** @brief Number of parameter combinations in the validated sweep grid. */
    std::size_t num_parameter_points{1};
    /**
     * Dimension steps.
     */
    std::vector<std::vector<std::size_t>> indices;
    /**
     * All dimension values.
     */
    std::vector<std::vector<double>> values;
    /**
     * This layout consists of the canvas dots of the layout.
     */
    layout canvas_lyt{};
    /**
     * The operational domain of the layout.
     */
    OpDomain op_domain{};
    /**
     * Forward-declare step_point.
     */
    struct step_point;
    /**
     * Points marked operational by contour interior inference, including sampled operational points.
     */
    phmap::parallel_flat_hash_set_m<step_point> inferred_op_domain;
    /**
     * Number of simulator invocations.
     */
    std::atomic<std::size_t> num_simulator_invocations{0};
    /**
     * Number of evaluated parameter combinations.
     */
    std::atomic<std::size_t> num_evaluated_parameter_combinations{0};
    /**
     * Reports the evaluated parameter points.
     */
    utils::progress_reporter progress{params.on_progress, "parameter points"};
    /**
     * Number of worker threads to distribute the parameter points over, taken from the parameters and floored at `1`.
     */
    const std::size_t number_of_threads{std::max(params.number_of_threads, std::size_t{1})};
    /** @brief Reports each top-level parameter worker without exposing nested simulations. */
    utils::worker_progress_reporter worker_progress{params.on_worker_progress, number_of_threads};
    /**
     * Input BDL wires.
     */
    const std::vector<bdl_wire> input_bdl_wires;
    /**
     * Output BDL wires.
     */
    const std::vector<bdl_wire> output_bdl_wires;
    /**
     * The layout with each input pattern applied, indexed by input pattern. The input configuration does not depend on
     * the swept parameters, so these layouts are generated once and read by every sample point evaluation. Empty if
     * the layout-only constructor was used, which never evaluates operational status.
     */
    const std::vector<layout> input_pattern_layouts;
    /**
     * Random number generator for all sample selection, seeded from `operational_domain_params::seed`. Only the
     * calling thread draws from it.
     */
    std::mt19937_64 generator;
    /**
     * A step point holds one step value per sweep dimension, each from 0 to the maximum number of steps in that
     * dimension. A step point does not hold the actual parameter values, but the step values.
     *
     * See `operational_domain::parameter_point` for a point that holds the actual parameter values.
     */
    struct step_point
    {
        /**
         * Standard default constructor.
         */
        step_point() = default;
        /**
         * Standard constructor.
         *
         * @param steps All dimension step values.
         */
        explicit step_point(std::vector<std::size_t> steps) : step_values{std::move(steps)} {}
        /**
         * All dimension step values.
         */
        std::vector<std::size_t> step_values;
        /**
         * Three-way comparison operator. Compares the step values lexicographically, which also yields the equality,
         * inequality, and relational operators via C++20's rewritten candidates.
         *
         * @param other Other step point to compare with.
         * @return The lexicographical ordering of the two step points' step values.
         */
        [[nodiscard]] auto operator<=>(const step_point& other) const = default;
        /**
         * @brief Hashes the step indices for the inferred-point set.
         * @param sp Step point to hash.
         * @return Hash of the step indices.
         */
        [[nodiscard]] friend std::size_t hash_value(const step_point& sp) noexcept
        {
            std::size_t seed = 0;
            for (const auto step : sp.step_values)
            {
                fiction::utils::stl::hash_combine(seed, step);
            }
            return seed;
        }
    };
    /**
     * Converts a step point to a parameter point.
     *
     * @param sp Step point to convert.
     * @return The parameter point corresponding to the step point `sp`.
     */
    [[nodiscard]] parameter_point to_parameter_point(const step_point& sp) const
    {
        std::vector<double> parameter_values{};
        parameter_values.reserve(num_dimensions);

        for (auto d = 0u; d < num_dimensions; ++d)
        {
            parameter_values.push_back(values.at(d).at(sp.step_values.at(d)));
        }

        return parameter_point{std::move(parameter_values)};
    }
    /**
     * Converts a parameter point to a step point.
     *
     * @param pp Parameter point to convert.
     * @return The first grid point at or above each coordinate of `pp`.
     * @throws std::invalid_argument if the dimension count is wrong or a coordinate is non-finite or outside the grid.
     */
    [[nodiscard]] step_point to_step_point(const parameter_point& pp) const
    {
        if (pp.get_parameters().size() != num_dimensions)
        {
            throw std::invalid_argument("Parameter-point dimensions do not match the sweep");
        }
        std::vector<std::size_t> step_values{};
        step_values.reserve(num_dimensions);

        for (auto d = 0u; d < num_dimensions; ++d)
        {
            const auto value = pp.get_parameters()[d];
            if (!std::isfinite(value) || value < values[d].front() || value > values[d].back())
            {
                throw std::invalid_argument("Parameter-point coordinates must be finite and within the sweep grid");
            }

            const auto it = std::ranges::lower_bound(values.at(d), value);

            const auto dis = std::distance(values.at(d).cbegin(), it);

            step_values.push_back(static_cast<std::size_t>(dis));
        }

        return step_point{std::move(step_values)};
    }
    /**
     * Helper function that sets the value of a sweep dimension in the simulation parameters.
     *
     * @param sim_parameters Simulation parameter object to set the sweep dimension `dim` to value `val`.
     * @param val Value to set the dimension `dim` to.
     * @param dim Sweep dimension to set the value `val` to.
     */
    void set_dimension_value(sidb::model::simulation_parameters& sim_parameters, const double val,
                             const std::size_t dim) const
    {
        switch (params.sweep_dimensions.at(dim).dimension)
        {
            case sweep_parameter::EPSILON_R:
            {
                sim_parameters.epsilon_r = val;
                break;
            }
            case sweep_parameter::LAMBDA_TF:
            {
                sim_parameters.lambda_tf = val;
                break;
            }
            case sweep_parameter::MU_MINUS:
            {
                sim_parameters.mu_minus = val;
                break;
            }
            default:
            {
                assert(false && "Unknown sweep parameter");
            }
        }
    }
    /**
     * Logs and returns the operational status at the given point `sp = (d1, ..., dn)`. If the point has already been
     * sampled, it returns the cached value. Otherwise, a ground state simulation is performed for all input
     * combinations of the stored layout using the given simulation parameters. It terminates as soon as a
     * non-operational state is found. In the worst case, the function performs \f$2^i\f$ simulations, where \f$i\f$ is
     * the number of inputs of the layout. This function is used by all operational domain computation techniques.
     *
     * Any investigated point is added to the stored `op_domain`, regardless of its operational status.
     *
     * @param sp Step point to be investigated.
     * @return The operational status of the layout under the given simulation parameters.
     */
    operational_status is_step_point_operational(const step_point& sp)
    {
        utils::check_deadline(params.operational_params.deadline);
        /** @brief Parameter values used for cache lookup and simulation. */
        const auto param_point = to_parameter_point(sp);
        /** @brief Cached classification of the parameter point. */
        if (const auto op_value = op_domain.contains(param_point); op_value.has_value())
        {
            return std::get<0>(*op_value);
        }

        const auto operational = [this, &param_point](const std::optional<double>& ct_value = std::nullopt)
        {
            if constexpr (std::is_same_v<OpDomain, critical_temperature_domain>)
            {
                if (ct_value.has_value())
                {
                    op_domain.add_value(param_point, std::tuple{operational_status::OPERATIONAL, ct_value.value()});
                }
            }
            else
            {
                op_domain.add_value(param_point, std::make_tuple(operational_status::OPERATIONAL));
            }

            return operational_status::OPERATIONAL;
        };

        const auto non_operational = [this, &param_point]()
        {
            if constexpr (std::is_same_v<OpDomain, critical_temperature_domain>)
            {
                op_domain.add_value(param_point, std::tuple{operational_status::NON_OPERATIONAL, 0.0});
            }
            else
            {
                op_domain.add_value(param_point, std::make_tuple(operational_status::NON_OPERATIONAL));
            }

            return operational_status::NON_OPERATIONAL;
        };

        ++num_evaluated_parameter_combinations;
        progress.advance();

        sidb::model::simulation_parameters sim_params = params.operational_params.sim_params;

        for (auto d = 0u; d < num_dimensions; ++d)
        {
            set_dimension_value(sim_params, values.at(d).at(sp.step_values.at(d)), d);
        }

        auto op_params_set_dimension_values       = params.operational_params;
        op_params_set_dimension_values.sim_params = sim_params;

        const auto& [status, sim_calls] =
            is_operational(input_pattern_layouts, truth_table, op_params_set_dimension_values, input_bdl_wires,
                           output_bdl_wires, std::optional{canvas_lyt});

        num_simulator_invocations += sim_calls;

        if (status == operational_status::NON_OPERATIONAL)
        {
            return non_operational();
        }

        if constexpr (std::is_same_v<OpDomain, critical_temperature_domain>)
        {
            // the input pattern layouts and the BDL detection results do not depend on the swept parameters, so the
            // ones generated once in the constructor are handed to every sample point instead of being re-derived here
            const auto ct = sidb::simulation::analysis::critical_temperature_gate_based(
                input_pattern_layouts, truth_table,
                sidb::simulation::analysis::critical_temperature_params{.operational_params =
                                                                            op_params_set_dimension_values},
                output_bdl_pairs, input_bdl_wires, output_bdl_wires);

            return operational(ct);
        }
        else
        {
            return operational();
        }
    }
    /**
     * This function checks if the given charge distribution surface (CDS) is physically valid for the parameter point
     * represented by the step point `sp`.
     *
     * @param cd The charge distribution to check.
     * @param sp Step point to be investigated.
     * @return Whether `cd` is physically valid under the parameters of `sp`.
     */
    operational_status is_step_point_suitable(const charge_distribution& cd, const step_point& sp)
    {
        utils::check_deadline(params.operational_params.deadline);
        /** @brief Parameter values used for cache lookup and simulation. */
        const auto param_point = to_parameter_point(sp);
        /** @brief Cached classification of the parameter point. */
        if (const auto op_value = op_domain.contains(param_point); op_value.has_value())
        {
            return std::get<0>(*op_value);
        }

        const auto operational = [this, &param_point]()
        {
            op_domain.add_value(param_point, std::make_tuple(operational_status::OPERATIONAL));

            return operational_status::OPERATIONAL;
        };

        const auto non_operational = [this, &param_point]()
        {
            op_domain.add_value(param_point, std::make_tuple(operational_status::NON_OPERATIONAL));

            return operational_status::NON_OPERATIONAL;
        };

        // increment the number of evaluated parameter combinations
        ++num_evaluated_parameter_combinations;
        progress.advance();

        sidb::model::simulation_parameters sim_params = params.operational_params.sim_params;

        for (auto d = 0u; d < num_dimensions; ++d)
        {
            set_dimension_value(sim_params, param_point.get_parameters().at(d), d);
        }

        if (potential_landscape{sidb_layout, sim_params}.is_physically_valid(cd))
        {
            return operational();
        }

        // if we made it here, the layout is non-operational
        return non_operational();
    }
    /**
     * Checks whether the given step point is part of the inferred operational domain. If it is, the point is marked as
     * enclosed in the operational domain. No simulation is performed on `sp`. If `sp` is not contained in the inferred
     * operational domain, it does not mean that `sp` is definitely non-operational. It could still appear in the
     * regular operational domain with either status.
     *
     * This function is used by the contour tracing algorithm.
     *
     * @param sp Step point to check for inferred operational status.
     * @return `true` iff `sp` is contained in `inferred_op_domain`.
     */
    [[nodiscard]] bool is_step_point_inferred_operational(const step_point& sp) const
    {
        return inferred_op_domain.contains(sp);
    }
    /**
     * Generates unique random `step_points` in the stored parameter range. The number of generated points is at most
     * equal to `samples`. Sampling stops when every grid point has been collected. Each call owns its random generator.
     *
     * @param samples Maximum number of random `step_point`s to generate.
     * @return A vector of unique random `step_point`s in the stored parameter range of size at most equal to `samples`.
     */
    [[nodiscard]] std::vector<step_point> generate_random_step_points(const std::size_t samples)
    {
        utils::check_deadline(params.operational_params.deadline);

        // instantiate distributions
        std::vector<std::uniform_int_distribution<std::size_t>> distributions{};
        distributions.reserve(num_dimensions);

        for (auto d = 0u; d < num_dimensions; ++d)
        {
            distributions.emplace_back(0, indices.at(d).size() - 1);
        }

        // container for the random samples
        phmap::btree_set<step_point> step_point_samples{};

        /** @brief Index of the current random draw. */
        for (std::size_t i = 0; i < samples && step_point_samples.size() < num_parameter_points; ++i)
        {
            utils::check_deadline(params.operational_params.deadline);
            std::vector<std::size_t> dimension_samples{};
            dimension_samples.reserve(num_dimensions);

            // sample all dimensions
            for (auto d = 0u; d < num_dimensions; ++d)
            {
                dimension_samples.push_back(distributions.at(d)(generator));
            }

            step_point_samples.insert(step_point{std::move(dimension_samples)});
        }

        return std::vector<step_point>(step_point_samples.cbegin(), step_point_samples.cend());
    }
    /**
     * Simulates the operational status of the given points in parallel. It divides the work among multiple threads to
     * speed up the computation.
     *
     * @note The distribution of the work among threads is a simple slice-based approach. If your step points are
     * ordered, consider shuffling the vector first for better load balancing. Otherwise, some threads might finish
     * early if they got assigned a slice with mainly non-operational samples, which are faster to compute due to the
     * early termination condition.
     *
     * @param step_points A vector of step points for which the operational status is to be simulated.
     */
    void simulate_operational_status_in_parallel(const std::vector<step_point>& step_points)
    {
        utils::check_deadline(params.operational_params.deadline);
        // number of threads. Floored at `1` so that the slice arithmetic below stays well-defined when there is
        // nothing to distribute; the `start >= end` guard in the loop then keeps the worker from being launched
        const std::size_t num_threads = std::max(std::min(number_of_threads, step_points.size()), std::size_t{1});

        /** @brief Simulates one slice and reports its worker's activity on the calling thread. */
        const auto worker = [this, &step_points](const std::size_t id, const std::size_t start, const std::size_t end)
        {
            const utils::worker_progress_scope worker_scope{worker_progress, id};
            std::size_t                        completed{};
            worker_progress.update(id, "parameter points", 0, end - start);
            std::ranges::for_each(std::ranges::subrange{step_points.cbegin() + static_cast<int64_t>(start),
                                                        step_points.cbegin() + static_cast<int64_t>(end)},
                                  [this, id, start, end, &completed](const auto& sp)
                                  {
                                      is_step_point_operational(sp);
                                      worker_progress.update(id, "parameter points", ++completed, end - start);
                                  });
        };

        if (num_threads == 1)
        {
            worker(0, 0, step_points.size());
            return;
        }

        // calculate the size of each slice
        const auto slice_size = (step_points.size() + num_threads - 1) / num_threads;

        // launch threads, each with its own slice of random step points
        std::vector<std::future<void>> threads{};
        threads.reserve(num_threads);

        for (auto i = 0ul; i < num_threads; ++i)
        {
            const auto start = i * slice_size;
            const auto end   = std::min(start + slice_size, step_points.size());

            if (start >= end)
            {
                break;  // no more work to distribute
            }

            threads.emplace_back(std::async(std::launch::async, worker, i, start, end));
        }

        // wait for all threads to complete
        for (auto& thread : threads)
        {
            thread.get();
        }
    }
    /**
     * Finds a boundary starting point for the contour tracing algorithm. This function starts at the given starting
     * point and moves towards the left edge of the parameter range. It returns the last operational point it
     * encounters before it reaches the edge. If no non-operational point is found, the operational area extends outside
     * the parameter range and the function returns the last operational point that was investigated, i.e., a point at
     * the border of the parameter range.
     *
     * @param starting_point Starting step point for the boundary search.
     * @return An operational step point at the edge of the operational domain `starting_point` is located in.
     */
    [[nodiscard]] step_point find_operational_contour_step_point(const step_point& starting_point)
    {
        assert(starting_point.step_values.size() == num_dimensions &&
               "Given step point must match the number of dimensions");

        auto latest_operational_point = starting_point;

        // move towards the lower border of the first dimension, holding all other dimensions fixed. The walk starts
        // one step below `starting_point`, which is already known to be operational, and includes index `0`: stopping
        // at index `1` would return an interior point whose Moore neighborhood is complete and operational, which
        // `is_boundary_point` rejects, leaving the traced contour empty
        for (std::size_t x = starting_point.step_values.at(0); x-- > 0;)
        {
            auto left_step_values  = starting_point.step_values;
            left_step_values.at(0) = x;

            const auto left_step = step_point{left_step_values};

            const auto operational_status = is_step_point_operational(left_step);

            if (operational_status == operational_status::OPERATIONAL)
            {
                latest_operational_point = left_step;
            }
            else
            {
                return latest_operational_point;
            }
        }

        // if no boundary point was found, the operational area extends outside the parameter range;
        // return the latest operational point
        return latest_operational_point;
    }
    /**
     * Returns the 2D Moore neighborhood of the step point at `sp = (x, y)`. The 2D Moore neighborhood is the set of all
     * points that are adjacent to `(x, y)` in the plane including the diagonals. Thereby, the 2D Moore neighborhood
     * contains up to 8 points as points outside of the parameter range are not gathered. The points are returned in
     * clockwise order starting from the right neighbor.
     *
     * @param sp Step point to get the 2D Moore neighborhood of.
     * @return The 2D Moore neighborhood of the step point at `sp = (x, y)`.
     */
    [[nodiscard]] std::vector<step_point> moore_neighborhood_2d(const step_point& sp) const
    {
        assert(num_dimensions == 2 && "2D Moore neighborhood is only supported for 2 dimensions");
        assert(sp.step_values.size() == 2 && "Given step point must have 2 dimensions");

        std::vector<step_point> neighbors{};
        neighbors.reserve(8);

        const auto emplace = [&neighbors](const auto x, const auto y)
        { neighbors.emplace_back(std::vector<std::size_t>{x, y}); };

        const auto x = sp.step_values.at(0);
        const auto y = sp.step_values.at(1);

        const auto num_x_indices = indices.at(0).size();
        const auto num_y_indices = indices.at(1).size();

        const auto decr_x = (x > 0) ? x - 1 : x;
        const auto incr_x = (x + 1 < num_x_indices) ? x + 1 : x;
        const auto decr_y = (y > 0) ? y - 1 : y;
        const auto incr_y = (y + 1 < num_y_indices) ? y + 1 : y;

        // add neighbors in clockwise direction

        // right
        if (x != incr_x)
        {
            emplace(incr_x, y);
        }
        // lower-right
        if (x != incr_x && y != decr_y)
        {
            emplace(incr_x, decr_y);
        }
        // down
        if (y != decr_y)
        {
            emplace(x, decr_y);
        }
        // lower-left
        if (x != decr_x && y != decr_y)
        {
            emplace(decr_x, decr_y);
        }
        // left
        if (x != decr_x)
        {
            emplace(decr_x, y);
        }
        // upper-left
        if (x != decr_x && y != incr_y)
        {
            emplace(decr_x, incr_y);
        }
        // up
        if (y != incr_y)
        {
            emplace(x, incr_y);
        }
        // upper-right
        if (x != incr_x && y != incr_y)
        {
            emplace(incr_x, incr_y);
        }

        return neighbors;
    }
    /**
     * Returns the von Neumann neighborhood of the given step point. The von Neumann neighborhood is the set of all
     * points that differ from `sp` by one step in exactly one dimension, i.e., the axis-aligned neighbors excluding
     * the diagonals. It contains up to `2n` points for `n` sweep dimensions, as points outside of the parameter range
     * are not gathered. The points are returned in no particular order.
     *
     * @param sp Step point to get the von Neumann neighborhood of.
     * @return The von Neumann neighborhood of `sp`.
     */
    [[nodiscard]] std::vector<step_point> von_neumann_neighborhood(const step_point& sp) const
    {
        assert(sp.step_values.size() == num_dimensions && "Given step point must match the number of dimensions");

        std::vector<step_point> neighbors{};
        neighbors.reserve(2 * num_dimensions);

        for (auto d = 0u; d < num_dimensions; ++d)
        {
            const auto step = sp.step_values.at(d);

            if (step > 0)
            {
                auto decremented  = sp.step_values;
                decremented.at(d) = step - 1;
                neighbors.emplace_back(std::move(decremented));
            }
            if (step + 1 < indices.at(d).size())
            {
                auto incremented  = sp.step_values;
                incremented.at(d) = step + 1;
                neighbors.emplace_back(std::move(incremented));
            }
        }

        return neighbors;
    }
    /**
     * Returns the Moore neighborhood of the given step point. The Moore neighborhood is the set of all points that
     * differ from `sp` by at most one step in every dimension, i.e., the adjacent points including the diagonals. It
     * contains up to `3^n - 1` points for `n` sweep dimensions, as points outside of the parameter range are not
     * gathered. The points are returned in no particular order.
     *
     * `moore_neighborhood_2d` returns the same set for two dimensions, but in clockwise order, which the 2D contour
     * trace depends on. This function cannot replace it: there is no canonical cyclic ordering of the neighbors in
     * three or more dimensions.
     *
     * @param sp Step point to get the Moore neighborhood of.
     * @return The Moore neighborhood of `sp`.
     */
    [[nodiscard]] std::vector<step_point> moore_neighborhood(const step_point& sp) const
    {
        assert(sp.step_values.size() == num_dimensions && "Given step point must match the number of dimensions");

        // 3^n offsets, one of which is the center point itself
        const auto num_offsets = static_cast<std::size_t>(std::pow(3, num_dimensions));

        std::vector<step_point> neighbors{};
        neighbors.reserve(num_offsets - 1);

        // enumerate the offset vectors in {-1, 0, 1}^n as a mixed-radix counter over base 3
        for (std::size_t offset_index = 0; offset_index < num_offsets; ++offset_index)
        {
            utils::check_deadline(params.operational_params.deadline);
            auto neighbor    = sp.step_values;
            auto remainder   = offset_index;
            bool is_center   = true;
            bool is_in_range = true;

            for (auto d = 0u; d < num_dimensions; ++d)
            {
                const auto offset = static_cast<int64_t>(remainder % 3) - 1;
                remainder /= 3;

                if (offset != 0)
                {
                    is_center = false;
                }

                const auto step = static_cast<int64_t>(sp.step_values.at(d)) + offset;

                if (step < 0 || std::cmp_greater_equal(step, indices.at(d).size()))
                {
                    is_in_range = false;
                    break;
                }

                neighbor.at(d) = static_cast<std::size_t>(step);
            }

            if (!is_center && is_in_range)
            {
                neighbors.emplace_back(std::move(neighbor));
            }
        }

        return neighbors;
    }
    /**
     * Given a starting point, this function marks all points that are enclosed by the operational domain contour as
     * 'inferred operational'. This assumes that the operational domain does not have holes. To the best of the author's
     * knowledge, at the time of writing this code, there exists no proof that operational domains are always
     * continuous, i.e., hole-free. Marking points as 'inferred operational' can be useful to avoid recomputation in,
     * e.g., contour tracing if an operational domain with multiple islands is investigated.
     *
     * The function starts at the given starting point and performs flood fill to mark all points that are reachable
     * from the starting point until it encounters the traced contour.
     *
     * The flood fill expands over the von Neumann neighborhood, which connects `2n` points for `n` sweep dimensions,
     * while the given contour is closed under the Moore neighborhood, which connects `3^n - 1`. A `2n`-connected path
     * cannot cross a `(3^n - 1)`-connected closed boundary, so the inference is guaranteed to stay within the region
     * the contour encloses. In two dimensions this is the familiar pairing of a 4-connected path against an
     * 8-connected closed curve. Points on the contour itself are marked, but not expanded from.
     *
     * Small regions run inline. Larger regions distribute batches across `number_of_threads` workers, with internally
     * locked insertion into the inferred-point set. All workers finish before the next contour seed is processed.
     * No physical simulation is conducted by this function.
     *
     * @param starting_point Step point at which to start the inference. If `starting_point` is non-operational, this
     * function might invoke undefined behavior.
     * @param contour The step points visited by the contour trace that encloses `starting_point`.
     */
    void infer_operational_status_in_enclosing_contour(const step_point&                   starting_point,
                                                       const phmap::btree_set<step_point>& contour)
    {
        assert(is_step_point_operational(starting_point) == operational_status::OPERATIONAL &&
               "starting_point must be within the operational domain");

        if (!inferred_op_domain.insert(starting_point).second || contour.contains(starting_point))
        {
            return;
        }

        std::deque<step_point> queue{starting_point};
        const auto             expand = [this, &contour](const step_point& sp, std::vector<step_point>& discovered)
        {
            utils::check_deadline(params.operational_params.deadline);
            if (contour.contains(sp))
            {
                return;
            }
            for (auto& neighbor : von_neumann_neighborhood(sp))
            {
                if (is_step_point_inferred_operational(neighbor))
                {
                    continue;
                }
                const auto known = op_domain.contains(to_parameter_point(neighbor));
                if (known.has_value() && std::get<0>(*known) == operational_status::NON_OPERATIONAL)
                {
                    continue;
                }
                // The internally locked insertion claims each point once, even when workers share neighbors.
                if (inferred_op_domain.insert(neighbor).second)
                {
                    discovered.push_back(std::move(neighbor));
                }
            }
        };

        // Small regions finish inline. Larger regions seed enough work to amortize thread startup.
        std::vector<step_point> discovered{};
        for (std::size_t processed = 0; !queue.empty() && (number_of_threads == 1 || processed < 1024); ++processed)
        {
            auto sp = std::move(queue.front());
            queue.pop_front();
            discovered.clear();
            expand(sp, discovered);
            for (auto& neighbor : discovered)
            {
                queue.push_back(std::move(neighbor));
            }
        }
        if (queue.empty())
        {
            return;
        }

        std::mutex              queue_mutex{};
        std::condition_variable queue_cv{};
        std::size_t             active_workers = 0;
        bool                    finished       = false;
        const auto              stop_workers   = [&]()
        {
            const std::scoped_lock lock{queue_mutex};
            finished = true;
            queue_cv.notify_all();
        };
        const auto worker = [&]()
        {
            try
            {
                // Batch queue operations because inference performs no simulations to amortize locking.
                constexpr std::size_t   batch_size = 64;
                std::vector<step_point> batch{};
                std::vector<step_point> next{};
                batch.reserve(batch_size);
                next.reserve(batch_size * 2 * num_dimensions);
                while (true)
                {
                    std::unique_lock lock{queue_mutex};
                    queue_cv.wait(lock, [&]() { return finished || !queue.empty(); });
                    if (finished)
                    {
                        return;
                    }
                    batch.clear();
                    next.clear();
                    for (std::size_t i = 0; i < batch_size && !queue.empty(); ++i)
                    {
                        batch.push_back(std::move(queue.front()));
                        queue.pop_front();
                    }
                    ++active_workers;
                    lock.unlock();

                    for (const auto& sp : batch)
                    {
                        expand(sp, next);
                    }

                    lock.lock();
                    if (finished)
                    {
                        return;
                    }
                    for (auto& neighbor : next)
                    {
                        queue.push_back(std::move(neighbor));
                    }
                    --active_workers;
                    finished = queue.empty() && active_workers == 0;
                    queue_cv.notify_all();
                }
            }
            catch (...)
            {
                stop_workers();
                throw;
            }
        };

        std::vector<std::future<void>> workers{};
        workers.reserve(number_of_threads);
        try
        {
            for (std::size_t i = 0; i < number_of_threads; ++i)
            {
                workers.emplace_back(std::async(std::launch::async, worker));
            }
            for (auto& result : workers)
            {
                result.get();
            }
        }
        catch (...)
        {
            // Wake blocked workers before future destruction waits for them.
            stop_workers();
            throw;
        }
    }
    /**
     * Helper function that writes the statistics of the operational domain computation to the statistics object.
     * Due to data races that can occur during the computation, each value is temporarily held in an atomic variable and
     * written to the statistics object only after the computation has finished.
     */
    void log_stats() const
    {
        stats.num_simulator_invocations            = num_simulator_invocations.load();
        stats.num_evaluated_parameter_combinations = num_evaluated_parameter_combinations.load();

        op_domain.for_each(
            [this](const auto& param_point [[maybe_unused]], const auto& status)
            {
                if (std::get<0>(status) == operational_status::OPERATIONAL)
                {
                    ++stats.num_operational_parameter_combinations;
                }
                else
                {
                    ++stats.num_non_operational_parameter_combinations;
                }
            });

        stats.num_total_parameter_points = num_parameter_points;
    }
};

}  // namespace detail

/**
 * Computes the operational domain of the given SiDB layout. The operational domain is the set of all
 * parameter combinations for which the layout is logically operational. Logical operation is defined as the layout
 * implementing the given truth table. The input BDL pairs of the layout are assumed to be in the same order as the
 * inputs of the truth table.
 *
 * This algorithm uses a grid search to find the operational domain. The grid search is performed by exhaustively
 * sweeping all sweep dimensions. Since grid search is exhaustive, the algorithm is guaranteed
 * to find the operational domain, if it exists within the parameter range. However, the algorithm performs one
 * operational check per parameter combination, i.e., the product of the step counts of all sweep dimensions, where
 * each operational check consists of up to \f$2^n\f$ exact ground
 * state simulations, where \f$n\f$ is the number of inputs of the layout. Each exact ground state simulation has
 * exponential complexity in of itself. Therefore, the algorithm is only feasible for small layouts with few inputs.
 *
 * @param lyt Layout to compute the operational domain for.
 * @param spec Expected Boolean functions, one dynamic truth table per output.
 * @param params Parameters for the operational domain computation.
 * @param stats Statistics of the process.
 * @return The operational domain of the layout.
 * @throws std::invalid_argument if the given sweep parameters are invalid, or if the operational domain sketch
 * is requested without rejecting kinks or on a layout without `LOGIC` dots. At least one sweep
 * dimension is required.
 */
[[nodiscard]] inline operational_domain
operational_domain_grid_search(const layout& lyt, const std::vector<kitty::dynamic_truth_table>& spec,
                               const operational_domain_params& params = {}, operational_domain_stats* stats = nullptr)
{
    // this may throw an `std::invalid_argument` exception
    detail::validate_operational_domain_params(lyt, params);

    operational_domain_stats                                                              st{};
    fiction::sidb::simulation::logic::detail::operational_domain_impl<operational_domain> p{lyt, spec, params, st};

    const auto result = p.grid_search();

    if (stats != nullptr)
    {
        *stats = st;
    }

    return result;
}
/**
 * Computes the operational domain of the given SiDB layout. The operational domain is the set of all
 * parameter combinations for which the layout is logically operational. Logical operation is defined as the layout
 * implementing the given truth table. The input BDL pairs of the layout are assumed to be in the same order as the
 * inputs of the truth table.
 *
 * This algorithm uses random sampling to find a part of the operational domain that might not be complete. It performs
 * up to `samples` uniformly-distributed random samples, stopping when every grid point has been collected. For each
 * sample, the algorithm performs one operational check on the layout, where each operational check consists of up to
 * \f$2^n\f$ exact ground state simulations, where \f$n\f$ is the number of inputs of the layout. Each exact ground
 * state simulation has exponential complexity in of itself. Therefore, the algorithm is only feasible for small layouts
 * with few inputs.
 *
 * @param lyt Layout to compute the operational domain for.
 * @param spec Expected Boolean function of the layout given as a multi-output truth table.
 * @param samples Number of samples to perform.
 * @param params Operational domain computation parameters.
 * @param stats Operational domain computation statistics.
 * @return The operational domain of the layout.
 * @throws std::invalid_argument if the given sweep parameters are invalid, or if the operational domain sketch
 * is requested without rejecting kinks or on a layout without `LOGIC` dots. At least one sweep
 * dimension is required.
 */
[[nodiscard]] inline operational_domain
operational_domain_random_sampling(const layout& lyt, const std::vector<kitty::dynamic_truth_table>& spec,
                                   const std::size_t samples, const operational_domain_params& params = {},
                                   operational_domain_stats* stats = nullptr)
{
    // this may throw an `std::invalid_argument` exception
    detail::validate_operational_domain_params(lyt, params);

    operational_domain_stats                                                              st{};
    fiction::sidb::simulation::logic::detail::operational_domain_impl<operational_domain> p{lyt, spec, params, st};

    const auto result = p.random_sampling(samples);

    if (stats != nullptr)
    {
        *stats = st;
    }

    return result;
}
/**
 * Computes a partial operational domain of the given SiDB layout by adaptive random sampling. The operational domain
 * is the set of all parameter combinations for which the layout is logically operational. The input BDL pairs of the
 * layout are assumed to be in the same order as the inputs of the truth table.
 *
 * Like `operational_domain_random_sampling`, this algorithm evaluates up to `samples` distinct grid points, stopping
 * when every grid point has been evaluated. Unlike it, the samples are not uniformly distributed. The algorithm
 * spends the first fifth of the budget on a Latin hypercube design to cover the whole parameter range. It then draws
 * the remaining samples in rounds, each evaluated in parallel:
 *
 * - With probability 0.1, a candidate is a uniform grid point. This defensive mixture keeps exploring the whole range
 *   so that operational islands missed by the initial design can still be found.
 * - Otherwise, a candidate is a Gaussian step around an operational sample. The per-dimension bandwidth follows
 *   Scott's rule for the operational samples and is at least one grid step. The parent sample is chosen with
 *   probability inversely proportional to the number of samples within one bandwidth of it, so well-sampled parts
 *   of the operational domain receive fewer new samples.
 * - Of eight candidates, the one farthest from all previous samples is evaluated (Mitchell's best-candidate
 *   algorithm). This yields a blue-noise distribution that avoids clustering samples on top of each other and pushes
 *   new samples towards the less explored border of the operational domain.
 *
 * Distances are measured in coordinates normalized to `[0, 1]` per sweep dimension. The result is random and
 * contains both operational and non-operational samples. The samples are denser in and around the operational domain
 * than uniform random sampling with the same budget, which outlines its shape more sharply. Use
 * `operational_domain_grid_search` when every grid point is needed.
 *
 * For each sample, the algorithm performs one operational check on the layout, where each operational check consists
 * of up to \f$2^n\f$ exact ground state simulations, where \f$n\f$ is the number of inputs of the layout.
 *
 * @param lyt Layout to compute the operational domain for.
 * @param spec Expected Boolean function of the layout given as a multi-output truth table.
 * @param samples Maximum number of distinct grid points to evaluate.
 * @param params Operational domain computation parameters.
 * @param stats Operational domain computation statistics.
 * @return The (partial) operational domain of the layout.
 * @throws std::invalid_argument if the given sweep parameters are invalid, or if the operational domain sketch
 * is requested without rejecting kinks or on a layout without `LOGIC` dots. At least one sweep
 * dimension is required.
 */
[[nodiscard]] inline operational_domain
operational_domain_adaptive_sampling(const layout& lyt, const std::vector<kitty::dynamic_truth_table>& spec,
                                     const std::size_t samples, const operational_domain_params& params = {},
                                     operational_domain_stats* stats = nullptr)
{
    // this may throw an `std::invalid_argument` exception
    detail::validate_operational_domain_params(lyt, params);

    operational_domain_stats                                                              st{};
    fiction::sidb::simulation::logic::detail::operational_domain_impl<operational_domain> p{lyt, spec, params, st};

    const auto result = p.adaptive_sampling(samples);

    if (stats != nullptr)
    {
        *stats = st;
    }

    return result;
}
/**
 * Computes the operational domain of the given SiDB layout. The operational domain is the set of all
 * parameter combinations for which the layout is logically operational. Logical operation is defined as the layout
 * implementing the given truth table. The input BDL pairs of the layout are assumed to be in the same order as the
 * inputs of the truth table.
 *
 * This algorithm first uses random sampling to find several operational points within the parameter range. From there,
 * it employs the "flood fill" algorithm to explore the operational domain. The algorithm is guaranteed to determine all
 * operational "islands" in their entirety if the initial random sampling found at least one operational point within
 * them. Thereby, this algorithm works for disconnected operational domains.
 *
 * It performs up to `samples` uniformly-distributed random samples, stopping when every grid point has been collected.
 * From there, it performs another number of samples equal to the number of points within the operational domain plus
 * the first non-operational point in each direction. For each sample, the algorithm performs one operational check on
 * the layout, where each operational check consists of up to \f$2^n\f$ exact ground state simulations, where \f$n\f$ is
 * the number of inputs of the layout. Each exact ground state simulation has exponential complexity in of itself.
 * Therefore, the algorithm is only feasible for small layouts with few inputs.
 *
 * This flavor of operational domain computation was proposed in \"Reducing the Complexity of Operational Domain
 * Computation in Silicon Dangling Bond Logic\" by M. Walter, J. Drewniok, S. S. H. Ng, K. Walus, and R. Wille in
 * NANOARCH 2023.
 *
 * @param lyt Layout to compute the operational domain for.
 * @param spec Expected Boolean function of the layout given as a multi-output truth table.
 * @param samples Number of samples to perform.
 * @param params Operational domain computation parameters.
 * @param stats Operational domain computation statistics.
 * @return The operational domain of the layout.
 * @throws std::invalid_argument if the given sweep parameters are invalid, or if the operational domain sketch
 * is requested without rejecting kinks or on a layout without `LOGIC` dots. Flood fill and contour
 * tracing additionally require at least two sweep dimensions; grid search and random sampling require
 * at least one.
 */
[[nodiscard]] inline operational_domain
operational_domain_flood_fill(const layout& lyt, const std::vector<kitty::dynamic_truth_table>& spec,
                              const std::size_t samples, const operational_domain_params& params = {},
                              operational_domain_stats* stats = nullptr)
{
    // this may throw an `std::invalid_argument` exception
    detail::validate_operational_domain_params(lyt, params, 2, "Flood fill");

    operational_domain_stats                                                              st{};
    fiction::sidb::simulation::logic::detail::operational_domain_impl<operational_domain> p{lyt, spec, params, st};

    const auto result = p.flood_fill(samples);

    if (stats != nullptr)
    {
        *stats = st;
    }

    return result;
}
/**
 * Computes the operational domain of the given SiDB layout. The operational domain is the set of all
 * parameter combinations for which the layout is logically operational. Logical operation is defined as the layout
 * implementing the given truth table. The input BDL pairs of the layout are assumed to be in the same order as the
 * inputs of the truth table.
 *
 * This algorithm first uses random sampling to find a set of operational point within the parameter range. From there,
 * it traverses outwards to find the edge of the operational area and performs Moore neighborhood contour tracing to
 * explore the contour of the operational domain. This is repeated for all initially sampled points that do not lie
 * within a contour. The algorithm is guaranteed to determine the contours of all operational "islands" if the initial
 * random sampling found at least one operational point within them. Thereby, this algorithm works for disconnected
 * operational domains.
 *
 * It performs up to `samples` uniformly-distributed random samples, stopping when every grid point has been collected.
 * For each discovered operational island, it performs another number of samples equal to the distance to an edge of
 * each operational area. Finally, it performs up to 8 samples for each contour point (however, the actual number is
 * usually lower). For each sample, the algorithm performs one operational check on the layout, where each operational
 * check consists of up to \f$2^n\f$ exact ground state simulations, where \f$n\f$ is the number of inputs of the
 * layout. Each exact ground state simulation has exponential complexity in of itself. Therefore, the algorithm is only
 * feasible for small layouts with few inputs.
 *
 * @param lyt Layout to compute the operational domain for.
 * @param spec Expected Boolean function of the layout given as a multi-output truth table.
 * @param samples Number of samples to perform.
 * @param params Operational domain computation parameters.
 * @param stats Operational domain computation statistics.
 * @return The operational domain of the layout.
 * @throws std::invalid_argument if the given sweep parameters are invalid, or if the operational domain sketch
 * is requested without rejecting kinks or on a layout without `LOGIC` dots. Flood fill and contour
 * tracing additionally require at least two sweep dimensions; grid search and random sampling require
 * at least one.
 */
[[nodiscard]] inline operational_domain
operational_domain_contour_tracing(const layout& lyt, const std::vector<kitty::dynamic_truth_table>& spec,
                                   const std::size_t samples, const operational_domain_params& params = {},
                                   operational_domain_stats* stats = nullptr)
{
    // this may throw an `std::invalid_argument` exception
    detail::validate_operational_domain_params(lyt, params, 2, "Contour tracing");

    operational_domain_stats                                                              st{};
    fiction::sidb::simulation::logic::detail::operational_domain_impl<operational_domain> p{lyt, spec, params, st};
    const auto result = p.contour_tracing(samples);

    if (stats != nullptr)
    {
        *stats = st;
    }

    return result;
}
/**
 * Computes the critical temperature domain of the given SiDB layout. The critical temperature domain
 * consists of all parameter combinations for which the layout is logically operational, along with the critical
 * temperature for each specific parameter point.
 *
 * This algorithm uses a grid search to find the operational domain. The grid search is performed by exhaustively
 * sweeping all sweep dimensions. Since grid search is exhaustive, the algorithm is guaranteed
 * to find the operational domain, if it exists within the parameter range. However, the algorithm performs one
 * operational check per parameter combination, i.e., the product of the step counts of all sweep dimensions, where
 * each operational check consists of up to \f$2^n\f$ exact ground
 * state simulations, where \f$n\f$ is the number of inputs of the layout. Each exact ground state simulation has
 * exponential complexity in of itself. Therefore, the algorithm is only feasible for small layouts with few inputs.
 *
 * @param lyt Layout to compute the operational domain for.
 * @param spec Expected vector of truth tables of the layout. Each truth table represents an output of the Boolean
 * function.
 * @param params Operational domain computation parameters.
 * @param stats Operational domain computation statistics.
 * @return The critical temperature domain of the layout.
 * @throws std::invalid_argument if the given sweep parameters are invalid, or if the operational domain sketch
 * is requested without rejecting kinks or on a layout without `LOGIC` dots. At least one sweep
 * dimension is required.
 */
[[nodiscard]] inline critical_temperature_domain
critical_temperature_domain_grid_search(const layout& lyt, const std::vector<kitty::dynamic_truth_table>& spec,
                                        const operational_domain_params& params = {},
                                        operational_domain_stats*        stats  = nullptr)
{
    // this may throw an `std::invalid_argument` exception
    detail::validate_operational_domain_params(lyt, params);

    operational_domain_stats                                                                       st{};
    fiction::sidb::simulation::logic::detail::operational_domain_impl<critical_temperature_domain> p{lyt, spec, params,
                                                                                                     st};

    const auto result = p.grid_search();

    if (stats != nullptr)
    {
        *stats = st;
    }

    return result;
}
/**
 * Computes the critical temperature domain of the given SiDB layout. The critical temperature domain
 * consists of all parameter combinations for which the layout is logically operational, along with the critical
 * temperature for each specific parameter point.
 *
 * This algorithm uses random sampling to find a part of the operational domain that might not be complete. It performs
 * up to `samples` uniformly-distributed random samples, stopping when every grid point has been collected. For each
 * sample, the algorithm performs one operational check on the layout, where each operational check consists of up to
 * \f$2^n\f$ exact ground state simulations, where \f$n\f$ is the number of inputs of the layout. Each exact ground
 * state simulation has exponential complexity in of itself. Therefore, the algorithm is only feasible for small layouts
 * with few inputs.
 *
 * @param lyt Layout to compute the operational domain for.
 * @param spec Expected Boolean function of the layout given as a multi-output truth table.
 * @param samples Number of samples to perform.
 * @param params Operational domain computation parameters.
 * @param stats Operational domain computation statistics.
 * @return The critical temperature domain of the layout.
 * @throws std::invalid_argument if the given sweep parameters are invalid, or if the operational domain sketch
 * is requested without rejecting kinks or on a layout without `LOGIC` dots. At least one sweep
 * dimension is required.
 */
[[nodiscard]] inline critical_temperature_domain
critical_temperature_domain_random_sampling(const layout& lyt, const std::vector<kitty::dynamic_truth_table>& spec,
                                            const std::size_t samples, const operational_domain_params& params = {},
                                            operational_domain_stats* stats = nullptr)
{
    // this may throw an `std::invalid_argument` exception
    detail::validate_operational_domain_params(lyt, params);

    operational_domain_stats                                                                       st{};
    fiction::sidb::simulation::logic::detail::operational_domain_impl<critical_temperature_domain> p{lyt, spec, params,
                                                                                                     st};

    const auto result = p.random_sampling(samples);

    if (stats != nullptr)
    {
        *stats = st;
    }

    return result;
}
/**
 * Computes a partial critical temperature domain of the given SiDB layout by adaptive random sampling. The critical
 * temperature domain consists of all parameter combinations for which the layout is logically operational, along with
 * the critical temperature for each specific parameter point.
 *
 * The samples are chosen exactly as in `operational_domain_adaptive_sampling`: up to `samples` distinct grid points,
 * denser in and around the operational domain than uniform random sampling with the same budget. The critical
 * temperature is computed for each operational sample. For each sample, the algorithm performs one operational check
 * on the layout, where each operational check consists of up to $2^n$ exact ground state simulations, where
 * $n$ is the number of inputs of the layout.
 *
 * @param lyt Layout to compute the critical temperature domain for.
 * @param spec Expected Boolean function of the layout given as a multi-output truth table.
 * @param samples Maximum number of distinct grid points to evaluate.
 * @param params Operational domain computation parameters.
 * @param stats Operational domain computation statistics.
 * @return The (partial) critical temperature domain of the layout.
 * @throws std::invalid_argument if the given sweep parameters are invalid, or if the operational domain sketch
 * is requested without rejecting kinks or on a layout without `LOGIC` dots. At least one sweep
 * dimension is required.
 */
[[nodiscard]] inline critical_temperature_domain
critical_temperature_domain_adaptive_sampling(const layout& lyt, const std::vector<kitty::dynamic_truth_table>& spec,
                                              const std::size_t samples, const operational_domain_params& params = {},
                                              operational_domain_stats* stats = nullptr)
{
    // this may throw an `std::invalid_argument` exception
    detail::validate_operational_domain_params(lyt, params);

    operational_domain_stats                                                                       st{};
    fiction::sidb::simulation::logic::detail::operational_domain_impl<critical_temperature_domain> p{lyt, spec, params,
                                                                                                     st};

    const auto result = p.adaptive_sampling(samples);

    if (stats != nullptr)
    {
        *stats = st;
    }

    return result;
}
/**
 * Computes the critical temperature domain of the given SiDB layout. The critical temperature domain
 * consists of all parameter combinations for which the layout is logically operational, along with the critical
 * temperature for each specific parameter point.
 *
 * This algorithm first uses random sampling to find several operational points within the parameter range. From there,
 * it employs the "flood fill" algorithm to explore the operational domain. The algorithm is guaranteed to determine all
 * operational "islands" in their entirety if the initial random sampling found at least one operational point within
 * them. Thereby, this algorithm works for disconnected operational domains.
 *
 * It performs up to `samples` uniformly-distributed random samples, stopping when every grid point has been collected.
 * From there, it performs another number of samples equal to the number of points within the operational domain plus
 * the first non-operational point in each direction. For each sample, the algorithm performs one operational check on
 * the layout, where each operational check consists of up to \f$2^n\f$ exact ground state simulations, where \f$n\f$ is
 * the number of inputs of the layout. Each exact ground state simulation has exponential complexity in of itself.
 * Therefore, the algorithm is only feasible for small layouts with few inputs.
 *
 * @param lyt Layout to compute the operational domain for.
 * @param spec Expected Boolean function of the layout given as a multi-output truth table.
 * @param samples Number of samples to perform.
 * @param params Operational domain computation parameters.
 * @param stats Operational domain computation statistics.
 * @return The critical temperature domain of the layout.
 * @throws std::invalid_argument if the given sweep parameters are invalid, or if the operational domain sketch
 * is requested without rejecting kinks or on a layout without `LOGIC` dots. Flood fill and contour
 * tracing additionally require at least two sweep dimensions; grid search and random sampling require
 * at least one.
 */
[[nodiscard]] inline critical_temperature_domain
critical_temperature_domain_flood_fill(const layout& lyt, const std::vector<kitty::dynamic_truth_table>& spec,
                                       const std::size_t samples, const operational_domain_params& params = {},
                                       operational_domain_stats* stats = nullptr)
{
    // this may throw an `std::invalid_argument` exception
    detail::validate_operational_domain_params(lyt, params, 2, "Flood fill");

    operational_domain_stats                                                                       st{};
    fiction::sidb::simulation::logic::detail::operational_domain_impl<critical_temperature_domain> p{lyt, spec, params,
                                                                                                     st};

    const auto result = p.flood_fill(samples);

    if (stats != nullptr)
    {
        *stats = st;
    }

    return result;
}
/**
 * Computes the critical temperature domain of the given SiDB layout. The critical temperature domain
 * consists of all parameter combinations for which the layout is logically operational, along with the critical
 * temperature for each specific parameter point.
 *
 * This algorithm first uses random sampling to find a set of operational point within the parameter range. From there,
 * it traverses outwards to find the edge of the operational area and performs Moore neighborhood contour tracing to
 * explore the contour of the operational domain. This is repeated for all initially sampled points that do not lie
 * within a contour. The algorithm is guaranteed to determine the contours of all operational "islands" if the initial
 * random sampling found at least one operational point within them. Thereby, this algorithm works for disconnected
 * operational domains. The critical temperature is computed for each operational point.
 *
 * It performs up to `samples` uniformly-distributed random samples, stopping when every grid point has been collected.
 * For each discovered operational island, it performs another number of samples equal to the distance to an edge of
 * each operational area. Finally, it performs up to 8 samples for each contour point (however, the actual number is
 * usually lower). For each sample, the algorithm performs one operational check on the layout, where each operational
 * check consists of up to \f$2^n\f$ exact ground state simulations, where \f$n\f$ is the number of inputs of the
 * layout. Each exact ground state simulation has exponential complexity in of itself. Therefore, the algorithm is only
 * feasible for small layouts with few inputs.
 *
 * @param lyt Layout to compute the operational domain for.
 * @param spec Expected Boolean function of the layout given as a multi-output truth table.
 * @param samples Number of samples to perform.
 * @param params Operational domain computation parameters.
 * @param stats Operational domain computation statistics.
 * @return The critical temperature domain of the layout.
 * @throws std::invalid_argument if the given sweep parameters are invalid, or if the operational domain sketch
 * is requested without rejecting kinks or on a layout without `LOGIC` dots. Flood fill and contour
 * tracing additionally require at least two sweep dimensions; grid search and random sampling require
 * at least one.
 */
[[nodiscard]] inline critical_temperature_domain
critical_temperature_domain_contour_tracing(const layout& lyt, const std::vector<kitty::dynamic_truth_table>& spec,
                                            const std::size_t samples, const operational_domain_params& params = {},
                                            operational_domain_stats* stats = nullptr)
{
    // this may throw an `std::invalid_argument` exception
    detail::validate_operational_domain_params(lyt, params, 2, "Contour tracing");

    operational_domain_stats                                                                       st{};
    fiction::sidb::simulation::logic::detail::operational_domain_impl<critical_temperature_domain> p{lyt, spec, params,
                                                                                                     st};
    const auto result = p.contour_tracing(samples);

    if (stats != nullptr)
    {
        *stats = st;
    }

    return result;
}

}  // namespace fiction::sidb::simulation::logic

// Sphinx cannot parse designated initializers. Keep this directive outside the binding docstring.
/**
 * @var fiction::sidb::simulation::logic::operational_domain_params::sweep_dimensions
 * @hideinitializer
 */
