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
 * @brief Simulated Annealing with linear and geometric temperature schedules.
 * @author Marcel Walter (marcelwa)
 * @author Jan Drewniok (Drewniok)
 */

#pragma once

#include <algorithm>
#include <cmath>
#include <concepts>
#include <cstddef>
#include <functional>
#include <future>
#include <random>
#include <stdexcept>
#include <type_traits>
#include <utility>
#include <vector>

namespace fiction::utils::optimization
{

/**
 * A linearly decreasing temperature schedule. The temperature is altered in decrements of `10`.
 *
 * @param t The current temperature.
 * @return The next temperature, i.e. \f$\texttt{t} - 10\f$.
 */
constexpr auto linear_temperature_schedule(const double t) noexcept
{
    return t - 10.0;
}
/**
 * A geometrically decreasing temperature schedule. The temperature is altered by multiplying it with `0.99`.
 *
 * @param t The current temperature.
 * @return The next temperature, i.e. \f$\texttt{t} \cdot 0.99\f$.
 */
constexpr auto geometric_temperature_schedule(const double t) noexcept
{
    return t * 0.99;
}

/**
 * Simulated Annealing (SA) is a probabilistic optimization algorithm that is used to find a local minimum of a given
 * function. SA was first proposed in \"Optimization by simulated annealing\" by S. Kirkpatrick, C. D. Gelatt Jr, and M.
 * P. Vecchi in Science 1983. It is a metaheuristic that is inspired by the annealing process in metallurgy. The
 * algorithm starts with a random state and iteratively improves the state by randomly selecting a neighboring state. If
 * the neighboring state is better than the current state, it is accepted. If the neighboring state is worse than the
 * current state, it is accepted with a probability that decreases over time. The algorithm stops when the temperature
 * reaches a certain threshold.
 *
 * Some pre-defined temperature schedules are provided in this header file.
 *
 * This implementation is based on:
 * https://codereview.stackexchange.com/questions/70310/simple-simulated-annealing-template-in-c11
 *
 * Exceptions from random initialization, state operations, and callables propagate to the caller.
 *
 * @tparam State Copyable state type.
 * @tparam CostFunc Cost function with a signed result for State, also invocable on const and mutable state lvalues.
 * Costs are compared and stored in the common type of the two lvalue results. The returned cost uses the result
 * type for a State rvalue.
 * @tparam TempFunc Temperature schedule returning double and accepting a mutable temperature lvalue.
 * @tparam NextFunc Next-state function returning State and accepting a mutable state lvalue.
 * @param init_state The initial state to optimize.
 * @param init_temp The initial temperature.
 * @param final_temp The final temperature.
 * @param cycles The number of cycles for each temperature value.
 * @param cost The cost function to minimize.
 * @param schedule Temperature schedule that eventually reaches `final_temp`.
 * @param next The next state function that determines an adjacent state given a current one.
 * @return A pair of the optimized state and its cost value.
 * @throws std::invalid_argument If either temperature bound is not finite.
 */
// NOLINTBEGIN(cppcoreguidelines-missing-std-forward): the callables are invoked once per annealing
// cycle, so forwarding them would move from them on the first call
template <typename State, typename CostFunc, typename TempFunc, typename NextFunc>
    requires std::copyable<State> && std::invocable<CostFunc, State> && std::invocable<TempFunc, double> &&
             std::invocable<NextFunc, State> && std::is_signed_v<std::invoke_result_t<CostFunc, State>> &&
             std::same_as<std::invoke_result_t<TempFunc, double>, double> &&
             std::same_as<std::invoke_result_t<NextFunc, State>, State> && std::invocable<CostFunc&, const State&> &&
             std::invocable<CostFunc&, State&> && std::invocable<TempFunc&, double&> &&
             std::invocable<NextFunc&, State&> &&
             std::is_signed_v<std::remove_cvref_t<std::invoke_result_t<CostFunc&, const State&>>> &&
             std::is_signed_v<std::remove_cvref_t<std::invoke_result_t<CostFunc&, State&>>> &&
             requires(TempFunc& schedule, double& temperature, const double& bound) {
                 std::clamp(std::invoke(schedule, temperature), bound, bound);
             } && std::convertible_to<std::invoke_result_t<NextFunc&, State&>, State>
std::pair<State, std::invoke_result_t<CostFunc, State>>
simulated_annealing(const State& init_state, const double init_temp, const double final_temp, const std::size_t cycles,
                    CostFunc&& cost, TempFunc&& schedule, NextFunc&& next)
// NOLINTEND(cppcoreguidelines-missing-std-forward)
{
    if (!std::isfinite(init_temp) || !std::isfinite(final_temp))
    {
        throw std::invalid_argument("Temperature bounds must be finite");
    }

    /** @brief Random engine for this thread's acceptance decisions. */
    static thread_local std::mt19937_64 generator{std::random_device{}()};

    /** @brief Acceptance draw distribution local to this thread. */
    static thread_local std::uniform_real_distribution<double> random_functor{0.0, 1.0};

    /** @brief Store accepted neighbors without narrowing them to the initial cost type. */
    using cost_t =
        std::common_type_t<std::invoke_result_t<CostFunc&, const State&>, std::invoke_result_t<CostFunc&, State&>>;
    auto current_cost  = static_cast<cost_t>(std::invoke(cost, init_state));
    auto current_state = init_state;

    State best_state = current_state;
    auto  best_cost  = current_cost;

    auto temp = init_temp;

    while (temp > final_temp)
    {
        for (std::size_t c = 0; c < cycles; ++c)
        {
            State new_state = std::invoke(next, current_state);
            auto  new_cost  = static_cast<cost_t>(std::invoke(cost, new_state));

            if (new_cost < best_cost)
            {
                best_state    = new_state;
                best_cost     = new_cost;
                current_state = std::move(new_state);
                current_cost  = std::move(new_cost);

                continue;
            }

            // Same-sign subtraction preserves small integer deltas; opposite signs can overflow before conversion.
            const auto cost_delta = (new_cost < 0) == (current_cost < 0) ?
                                        static_cast<double>(new_cost - current_cost) :
                                        static_cast<double>(new_cost) - static_cast<double>(current_cost);

            // shortcut to skip the expensive std::exp call
            if (cost_delta > 10.0 * temp)
            {
                continue;  // as std::exp(-10.0) is a very small number
            }

            // if the new state is worse, accept it with a probability of exp(-energy_delta/temp)
            if (cost_delta <= 0.0 || std::exp(-cost_delta / temp) > random_functor(generator))
            {
                current_state = std::move(new_state);
                current_cost  = std::move(new_cost);
            }
        }

        // update temperature
        temp = std::clamp(std::invoke(schedule, temp), final_temp, init_temp);
    }

    return {std::move(best_state), best_cost};
}
/**
 * This variation of Simulated Annealing (SA) does not start from just one provided initial state, but generates a
 * number of random initial states using a provided random state generator. SA as specified above is then run on all
 * these random initial states where the best result of all generated states is finally returned.
 *
 * Each initial state runs as an asynchronous task. All callables, including the random-state generator, must support
 * concurrent invocation.
 * The function waits for all started workers before propagating a worker or launch exception.
 *
 * @note The State type must be default constructible.
 *
 * @tparam RandStateFunc Lvalue-invocable generator returning a default-constructible state.
 * @tparam CostFunc Cost callable accepted by single-state annealing.
 * @tparam TempFunc Temperature schedule returning double and accepting a mutable temperature lvalue.
 * @tparam NextFunc Next-state function returning State and accepting a mutable state lvalue.
 * @param init_temp The initial temperature.
 * @param final_temp The final temperature.
 * @param cycles The number of cycles for each temperature value.
 * @param instances Positive number of random initial states to generate.
 * @param rand_state The random state generator function.
 * @param cost The cost function to minimize.
 * @param schedule Temperature schedule that eventually reaches `final_temp`.
 * @param next The next state function that determines an adjacent state given a current one.
 * @return A pair of the overall best optimized state and its cost value.
 * @throws std::invalid_argument If instances is zero or either temperature bound is not finite.
 * @throws std::system_error If a worker thread cannot be started.
 */
// NOLINTBEGIN(cppcoreguidelines-missing-std-forward): the callables are shared by every annealing
// instance, so forwarding them would move from them on the first one
template <typename RandStateFunc, typename CostFunc, typename TempFunc, typename NextFunc>
    requires std::invocable<RandStateFunc> && std::invocable<CostFunc, std::invoke_result_t<RandStateFunc>> &&
             std::is_default_constructible_v<std::invoke_result_t<RandStateFunc>> &&
             std::copyable<std::invoke_result_t<RandStateFunc>> && std::invocable<RandStateFunc&> &&
             requires(RandStateFunc& rand_state, CostFunc& cost, TempFunc& schedule, NextFunc& next) {
                 {
                     simulated_annealing(std::invoke(rand_state), 0.0, 0.0, std::size_t{}, cost, schedule, next)
                 }
                 -> std::convertible_to<std::pair<std::invoke_result_t<RandStateFunc>,
                                                  std::invoke_result_t<CostFunc, std::invoke_result_t<RandStateFunc>>>>;
             }
std::pair<std::invoke_result_t<RandStateFunc>, std::invoke_result_t<CostFunc, std::invoke_result_t<RandStateFunc>>>
multi_simulated_annealing(const double init_temp, const double final_temp, const std::size_t cycles,
                          const std::size_t instances, RandStateFunc&& rand_state, CostFunc&& cost, TempFunc&& schedule,
                          NextFunc&& next)
// NOLINTEND(cppcoreguidelines-missing-std-forward)
{
    if (instances == 0)
    {
        throw std::invalid_argument("instances must be greater than zero.");
    }

    using state_t = std::invoke_result_t<RandStateFunc>;
    using cost_t  = std::invoke_result_t<CostFunc, state_t>;

    if (!std::isfinite(init_temp) || !std::isfinite(final_temp))
    {
        throw std::invalid_argument("Temperature bounds must be finite");
    }

    /** @brief Result for each worker. */
    std::vector<std::pair<state_t, cost_t>> results(instances);
    /** @brief Async workers that finish during stack unwinding. */
    std::vector<std::future<void>> threads{};
    threads.reserve(instances);

    // Function to perform simulated annealing and store the result in the results vector
    const auto perform_simulated_annealing =
        [&results, &init_temp, &final_temp, &cycles, &rand_state, &cost, &schedule, &next](const std::size_t index)
    {
        results[index] =
            simulated_annealing(std::invoke(rand_state), init_temp, final_temp, cycles, cost, schedule, next);
    };

    // Start threads
    for (std::size_t i = 0; i < instances; i++)
    {
        threads.emplace_back(std::async(std::launch::async, perform_simulated_annealing, i));
    }

    // Join threads (wait for all threads to finish)
    for (auto& thread : threads)
    {
        thread.get();
    }

    // Find the minimum result
    return std::move(*std::min_element(results.begin(), results.end(),
                                       [](const auto& lhs, const auto& rhs) { return lhs.second < rhs.second; }));
}

}  // namespace fiction::utils::optimization
