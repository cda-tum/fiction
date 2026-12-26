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
 * @brief Python bindings for `fiction/technology/sidb/simulation/analysis/physically_valid_parameters.hpp`.
 * @author Jan Drewniok (Drewniok)
 * @author Marcel Walter (marcelwa)
 */

#include "pyfiction/simulation_parameters.hpp"

#include <fiction/technology/sidb/charge_distribution.hpp>
#include <fiction/technology/sidb/layout.hpp>
#include <fiction/technology/sidb/simulation/analysis/physically_valid_parameters.hpp>
#include <fiction/technology/sidb/simulation/domain.hpp>
#include <fiction/technology/sidb/simulation/logic/operational_domain.hpp>

#include <cstdint>
#include <optional>

#include <nanobind/nanobind.h>
#include <nanobind/stl/function.h>     // NOLINT(misc-include-cleaner): converts progress callbacks
#include <nanobind/stl/optional.h>     // NOLINT(misc-include-cleaner)
#include <nanobind/stl/string_view.h>  // NOLINT(misc-include-cleaner): converts callback task names
#include <nanobind/stl/vector.h>       // NOLINT(misc-include-cleaner)

/**
 * @brief Namespace alias for nanobind.
 */
namespace nb = nanobind;

namespace pyfiction
{

/** @brief Native options constructed for each Python call. */
using operational_domain_options = fiction::sidb::simulation::logic::operational_domain_params;

/**
 * @brief Binds physically valid parameters helpers.
 * @param m Python module.
 */
void register_physically_valid_parameters(nb::module_& m)
{
    // Keep the GIL for domain lookups and Python exception handling; the native sweep releases it.
    nb::class_<fiction::sidb::simulation::domain<fiction::sidb::simulation::parameter_point, uint64_t>>(
        m, "physically_valid_parameters_domain",
        R"doc(Parameter points at which a distribution is valid, with its excitation number at each point.)doc")
        .def(nb::init<>(), R"doc(Create an empty domain.)doc")
        .def(
            "get_excited_state_number_for_parameter",
            [](const fiction::sidb::simulation::domain<fiction::sidb::simulation::parameter_point, uint64_t>& domain,
               const fiction::sidb::simulation::parameter_point&                                              pp)
            {
                if (const auto result = domain.contains(pp); result.has_value())
                {
                    return std::get<0>(result.value());
                }
                // If no value is present, raise a Python ValueError
                throw nb::value_error(
                    "Invalid parameter point: no excited state number available for the provided parameter.");
            },
            nb::arg("pp"), R"doc(Look up the excitation number at a sampled point.

Args:
    pp: Parameter point in the domain.

Returns:
    The number of distinct levels below the distribution's energy, excluding
    matches within 1e-6 eV. A ground state has excitation number zero.

Raises:
    ValueError: If the domain contains no result for pp.)doc");

    // NOTE be careful with the order of the following calls! Python will resolve the first matching overload!
    m.def(
        "physically_valid_parameters",
        [](const fiction::sidb::layout& lyt, const fiction::sidb::charge_distribution& cd,
           const decltype(operational_domain_options{}.operational_params.timeout)              timeout,
           const decltype(operational_domain_options{}.operational_params.sim_params.base)      base,
           const decltype(operational_domain_options{}.operational_params.sim_params.mu_minus)  mu_minus,
           const decltype(operational_domain_options{}.operational_params.sim_params.epsilon_r) epsilon_r,
           const decltype(operational_domain_options{}.operational_params.sim_params.lambda_tf) lambda_tf,
           const decltype(operational_domain_options{}.operational_params.sim_engine)           sim_engine,
           const std::optional<decltype(operational_domain_options{}.sweep_dimensions)>&        sweep_dimensions,
           const std::optional<decltype(operational_domain_options{}.number_of_threads)>        number_of_threads,
           const decltype(operational_domain_options{}.on_progress)&                            on_progress,
           const decltype(operational_domain_options{}.on_worker_progress)&                     on_worker_progress)
        {
            operational_domain_options params{
                .operational_params = {.sim_params = make_simulation_parameters(base, mu_minus, epsilon_r, lambda_tf),
                                       .sim_engine = sim_engine,
                                       .timeout    = timeout},
                .on_progress        = on_progress,
                .on_worker_progress = on_worker_progress};
            if (sweep_dimensions)
            {
                params.sweep_dimensions = *sweep_dimensions;
            }
            if (number_of_threads)
            {
                params.number_of_threads = *number_of_threads;
            }
            const nb::gil_scoped_release release{};
            return fiction::sidb::simulation::analysis::physically_valid_parameters(lyt, cd, params);
        },
        nb::arg("lyt"), nb::arg("cd"), nb::kw_only(),
        nb::arg("timeout")          = operational_domain_options{}.operational_params.timeout,
        nb::arg("base")             = operational_domain_options{}.operational_params.sim_params.base,
        nb::arg("mu_minus")         = operational_domain_options{}.operational_params.sim_params.mu_minus,
        nb::arg("epsilon_r")        = operational_domain_options{}.operational_params.sim_params.epsilon_r,
        nb::arg("lambda_tf")        = operational_domain_options{}.operational_params.sim_params.lambda_tf,
        nb::arg("sim_engine")       = operational_domain_options{}.operational_params.sim_engine,
        nb::arg("sweep_dimensions") = nb::none(), nb::arg("number_of_threads") = nb::none(),
        nb::arg("on_progress").none() = nb::none(), nb::arg("on_worker_progress").none() = nb::none(),
        R"doc(Find the parameter points at which a charge distribution is physically valid.

A point is recorded only if a simulated energy level differs from the
distribution's energy by less than 1e-6 eV. QuickSim searches two charge
states and can miss valid points or lower energy levels. Use QUICKEXACT
or EXGS for layouts with charged defects.

Args:
    lyt: SiDB layout to simulate.
    cd: Charge distribution whose sites should match the layout in raster order.
    timeout: Total time budget in milliseconds. The default is unlimited and zero expires immediately.
    base: Number of charge states. Use 2 for negative and neutral, or 3 to include positive charges.
    mu_minus: Finite neutral-to-negative transition energy in eV.
    epsilon_r: Positive, finite relative permittivity (dimensionless).
    lambda_tf: Positive Thomas-Fermi screening length in nm. Use math.inf to disable screening.
    sim_engine: Simulation engine for counting lower energy levels. Use QUICKEXACT, EXGS, or QUICKSIM.
    sweep_dimensions: Ordered ranges overriding the corresponding physical parameters.
        None sweeps dimensionless epsilon_r and lambda_tf in nm, each from 1.0 to 10.0
        in steps of 0.1.
    number_of_threads: Worker count. None uses the available hardware threads and zero selects one worker.
    on_progress: Optional callback receiving (task, completed, total).
        A total of zero means the amount of work is unknown.
    on_worker_progress: Optional callback receiving (worker, count, description,
        completed, total, active). Worker IDs start at zero. A zero total means unknown work.

Returns:
    A domain mapping valid points to excitation numbers, or an empty domain if
    the sites in cd do not match the layout in raster order.

Raises:
    ValueError: If physical parameters or the engine are invalid, a sweep range has
        nonfinite or reversed bounds or a nonpositive or nonfinite step, the grid
        is too large, or two points coincide after quantization. For matching
        sites, QUICKSIM also rejects layouts with nonzero num_charged_defects().
    IndexError: If a site has an invalid lattice basis index.
    TimeoutError: If the total time budget expires.)doc");
}

}  // namespace pyfiction
