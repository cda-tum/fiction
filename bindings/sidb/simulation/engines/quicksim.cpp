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
 * @brief Python bindings for `fiction/technology/sidb/simulation/engines/quicksim.hpp`.
 * @author Marcel Walter (marcelwa)
 * @author Jan Drewniok (Drewniok)
 */

#include "pyfiction/simulation_parameters.hpp"

#include <fiction/technology/sidb/layout.hpp>
#include <fiction/technology/sidb/simulation/engines/quicksim.hpp>

#include <optional>

#include <nanobind/nanobind.h>
#include <nanobind/stl/function.h>       // NOLINT(misc-include-cleaner)
#include <nanobind/stl/optional.h>       // NOLINT(misc-include-cleaner)
#include <nanobind/stl/string_view.h>    // NOLINT(misc-include-cleaner)
#include <nanobind/stl/unordered_map.h>  // NOLINT(misc-include-cleaner)
#include <nanobind/stl/vector.h>         // NOLINT(misc-include-cleaner)

/**
 * @brief Namespace alias for nanobind.
 */
namespace nb = nanobind;

namespace pyfiction
{

/** @brief Native options constructed for each Python call. */
using quicksim_options = fiction::sidb::simulation::engines::quicksim_params;

/**
 * @brief Binds quicksim helpers.
 * @param m Python module.
 */
void register_quicksim(nb::module_& m)
{
    m.def(
        "quicksim",
        [](const fiction::sidb::layout& lyt, const decltype(quicksim_options{}.sim_params.base) base,
           const decltype(quicksim_options{}.sim_params.mu_minus)           mu_minus,
           const decltype(quicksim_options{}.sim_params.epsilon_r)          epsilon_r,
           const decltype(quicksim_options{}.sim_params.lambda_tf)          lambda_tf,
           const decltype(quicksim_options{}.iteration_steps)               iteration_steps,
           const decltype(quicksim_options{}.alpha)                         alpha,
           const std::optional<decltype(quicksim_options{}.number_threads)> number_threads,
           const decltype(quicksim_options{}.timeout)                       timeout,
           const decltype(quicksim_options{}.on_progress)&                  on_progress,
           const decltype(quicksim_options{}.on_worker_progress)&           on_worker_progress)
        {
            // MSVC 19.44 crashes when the fallback constructs QuickSim options inside the initializer.
            const quicksim_options defaults{};
            const quicksim_options params{.sim_params =
                                              make_simulation_parameters(base, mu_minus, epsilon_r, lambda_tf),
                                          .iteration_steps = iteration_steps,
                                          .alpha           = alpha,
                                          .number_threads  = number_threads ? *number_threads : defaults.number_threads,
                                          .timeout         = timeout,
                                          .on_progress     = on_progress,
                                          .on_worker_progress = on_worker_progress};
            const nb::gil_scoped_release release{};
            return fiction::sidb::simulation::engines::quicksim(lyt, params);
        },
        nb::arg("lyt"), nb::kw_only(), nb::arg("base") = quicksim_options{}.sim_params.base,
        nb::arg("mu_minus")        = quicksim_options{}.sim_params.mu_minus,
        nb::arg("epsilon_r")       = quicksim_options{}.sim_params.epsilon_r,
        nb::arg("lambda_tf")       = quicksim_options{}.sim_params.lambda_tf,
        nb::arg("iteration_steps") = quicksim_options{}.iteration_steps, nb::arg("alpha") = quicksim_options{}.alpha,
        nb::arg("number_threads") = nb::none(), nb::arg("timeout") = quicksim_options{}.timeout,
        nb::arg("on_progress").none() = nb::none(), nb::arg("on_worker_progress").none() = nb::none(),
        R"doc(Search for low-energy charge distributions with the QuickSim heuristic.

Starting from SiDBs that must be negative, QuickSim adds negative charges
to randomly chosen neutral SiDBs far enough from existing negative charges.
It keeps physically valid intermediate states and can miss ground states.

Args:
    lyt: SiDB layout to simulate.
    base: Accepts 2 or 3. QuickSim searches only negative and neutral states in either case.
    mu_minus: Finite neutral-to-negative transition energy in eV.
    epsilon_r: Positive, finite relative permittivity (dimensionless).
    lambda_tf: Positive Thomas-Fermi screening length in nm. Use math.inf to disable screening.
    iteration_steps: Requested number of search iterations. For a positive request, each
        worker runs up to max(1, iteration_steps // worker_count) iterations.
    alpha: Minimum distance from negative SiDBs as a fraction of the largest candidate distance.
    number_threads: Worker count. None uses the available hardware threads and zero selects one worker.
    timeout: Time budget in milliseconds, unlimited by default.
    on_progress: Optional callback receiving (task, completed, total).
        Counts search iterations. A zero total means the total is unknown.
    on_worker_progress: Optional callback receiving (worker, count, description,
        completed, total, active). Worker IDs start at zero. A zero total means unknown work.

Returns:
    A simulation result with the physically valid distributions found and
    their energies in eV. Returns None if the layout is empty or has charged
    defects, iteration_steps is zero, the search times out, or no valid
    distribution is found.

Raises:
    ValueError: If base is not 2 or 3, mu_minus is nonfinite, epsilon_r is nonpositive
        or nonfinite, or lambda_tf is nonpositive or NaN.
    IndexError: If a site has an invalid lattice basis index.)doc");
}

}  // namespace pyfiction
