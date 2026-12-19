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
 * @brief Binding helpers shared by the parameter domains, i.e., the operational and critical temperature domains.
 * @author Marcel Walter (marcelwa)
 * @author Jan Drewniok (Drewniok)
 * @author Willem Lambooy (wlambooy)
 */

#pragma once

#include "pyfiction/operational_parameters.hpp"

#include <fiction/technology/sidb/layout.hpp>
#include <fiction/technology/sidb/simulation/domain.hpp>
#include <fiction/technology/sidb/simulation/logic/operational_domain.hpp>

#include <fmt/format.h>
#include <kitty/dynamic_truth_table.hpp>

#include <optional>
#include <utility>
#include <vector>

#include <nanobind/nanobind.h>
#include <nanobind/stl/function.h>     // NOLINT(misc-include-cleaner)
#include <nanobind/stl/optional.h>     // NOLINT(misc-include-cleaner)
#include <nanobind/stl/string_view.h>  // NOLINT(misc-include-cleaner)
#include <nanobind/stl/vector.h>       // NOLINT(misc-include-cleaner)

namespace pyfiction
{

namespace nb = nanobind;

/** @brief Native options constructed for each Python call. */
using operational_domain_options = fiction::sidb::simulation::logic::operational_domain_params;

namespace detail
{

/**
 * @brief Registers the key lookups that the operational domain and the critical temperature domain share.
 *
 * @tparam Domain Domain type.
 * @param cls The class binding of the domain.
 */
template <typename Domain>
void register_domain_keys(nb::class_<Domain>& cls)
{
    using fiction::sidb::simulation::parameter_point;

    const auto keys = [](const Domain& self)
    {
        std::vector<parameter_point> keys{};
        keys.reserve(self.size());
        self.for_each([&keys](const auto& key, const auto&) { keys.push_back(key); });
        return keys;
    };

    cls.def(
           "__contains__",
           [](const Domain& self, const parameter_point& key) { return self.contains(key).has_value(); },
           R"doc(Test membership in the domain.

Args:
    arg: Parameter point to look up.

Returns:
    True if a result is stored for this point, otherwise False.)doc")
        .def(
            "__len__", [](const Domain& self) { return self.size(); },
            R"doc(Return the number of stored parameter points.)doc")
        .def(
            "__iter__",
            [keys](const Domain& self)
            {
                auto snapshot = [&]
                {
                    const nb::gil_scoped_release release{};
                    return keys(self);
                }();
                return nb::iter(nb::cast(std::move(snapshot)));
            },
            nb::sig("def __iter__(self) -> collections.abc.Iterator[mnt.pyfiction.sidb.simulation.parameter_point]"),
            R"doc(Return an iterator over a snapshot of the stored parameter points.)doc")
        .def("keys", keys, nb::call_guard<nb::gil_scoped_release>(),
             R"doc(Return a list of the stored parameter points.)doc");
}

/**
 * @brief Seed parameter of a domain algorithm. Expanding it over the `Samples` pack of
 * `domain_algorithm_registrar::register_algorithm` yields one seed parameter for the sampling algorithms and none for
 * grid search.
 */
template <typename>
using seed_parameter = decltype(operational_domain_options{}.seed);

/**
 * @brief Returns the positional `samples` argument of a sampling algorithm.
 * @return The argument annotation.
 */
template <typename>
nb::arg samples_arg()
{
    return nb::arg("samples");
}

/**
 * @brief Returns the `seed` keyword argument of a sampling algorithm.
 * @return The argument annotation with its default.
 */
template <typename>
auto seed_arg()
{
    return nb::arg("seed") = nb::none();
}

/**
 * @brief Returns the `confidence_level` keyword argument of a critical temperature domain algorithm.
 * @return The argument annotation with its default.
 */
template <typename>
auto confidence_level_arg()
{
    return nb::arg("confidence_level") = operational_domain_options{}.confidence_level;
}

/**
 * @brief Returns the `max_temperature` keyword argument of a critical temperature domain algorithm.
 * @return The argument annotation with its default.
 */
template <typename>
auto max_temperature_arg()
{
    return nb::arg("max_temperature") = operational_domain_options{}.max_temperature;
}

/**
 * @brief Registers operational domain or critical temperature domain algorithms with the shared keyword options.
 *
 * @tparam Temperatures Empty for the operational domain. `double` for the critical temperature domain, whose
 * algorithms take the `confidence_level` and `max_temperature` keywords.
 */
template <typename... Temperatures>
struct domain_algorithm_registrar
{
    /**
     * @brief Registers one algorithm.
     *
     * @tparam Samples Empty for grid search, which takes neither `samples` nor `seed`. `std::size_t` for the sampling
     * algorithms, which take a positional `samples` argument and a `seed` keyword.
     * @tparam Algorithm Pointer to the native algorithm.
     * @param m The module.
     * @param name Python name of the algorithm.
     * @param algorithm Native algorithm to call.
     * @param summary What the algorithm evaluates.
     * @param samples_doc Description of the sample count, empty for grid search.
     */
    template <typename... Samples, typename Algorithm>
    static void register_algorithm(nb::module_& m, const char* name, const Algorithm algorithm, const char* summary,
                                   const char* samples_doc = "")
    {
        constexpr bool temperature = sizeof...(Temperatures) != 0;
        const auto     doc         = fmt::format(
            R"doc({}

Args:
    lyt: SiDB gate layout to check.
    spec: One truth table per output, all with the same number of inputs.
{}    timeout: Total time budget in milliseconds. The default is unlimited and zero expires immediately.
    base: Number of charge states. Use 2 for negative and neutral, or 3 to include positive charges.
    mu_minus: Finite neutral-to-negative transition energy in eV.
    epsilon_r: Positive, finite relative permittivity (dimensionless).
    lambda_tf: Positive Thomas-Fermi screening length in nm. Use math.inf to disable screening.
    sim_engine: SiDB simulation engine. ClusterComplete requires an unlimited budget.
    threshold_bdl_interdistance: Adjacent BDL pairs must be closer than this distance in nm.
    minimum_distance: Lower bound in nm on the SiDB separation within a BDL pair.
    maximum_distance: Upper bound in nm on the SiDB separation within a BDL pair.
    input_bdl_config: Encode input bits by perturber presence or distance.
    op_condition: Whether to tolerate or reject kinks along BDL wires.
    strategy_to_analyze_operational_status: How to combine filtering and simulation.
    sweep_dimensions: Ordered ranges overriding the corresponding physical parameters.
        None sweeps dimensionless epsilon_r and lambda_tf in nm, each from 1.0 to 10.0
        in steps of 0.1.
    number_of_threads: Worker count. None uses the available hardware threads and zero selects one worker.
    on_progress: Optional callback receiving (task, completed, total).
        A total of zero means the amount of work is unknown.
    on_worker_progress: Optional callback receiving (worker, count, description,
        completed, total, active). Worker IDs start at zero. A zero total means unknown work.
{}{}    stats: An operational_domain_stats object to fill in place, or None to discard the statistics.

Returns:
{}

Raises:
    ValueError: If the specification, physical parameters, BDL bounds, or sweep dimensions
        are invalid, the grid is too large, or sweep coordinates coincide after rounding.
        QuickSim requires base 2 for simulation and rejects charged defects. ClusterComplete
        requires an unlimited budget.
        {}
    IndexError: If a site has an invalid lattice basis index.
    MemoryError: If the search runs out of memory.
    TimeoutError: If the total time budget expires.)doc",
            summary, samples_doc,
            sizeof...(Samples) == 0 ?
                "" :
                "    seed: Seed for sample selection within one build. None draws a random seed.\n",
            temperature ? "    confidence_level: Required probability of correct output, strictly between 0 and 1.\n"
                          "    max_temperature: Nonnegative upper limit in K for the temperature search.\n" :
                          "",
            temperature ? "    A domain mapping each evaluated point to (operational status, critical temperature\n"
                          "    in K). Non-operational points have temperature 0.0." :
                          "    An operational domain mapping each evaluated point to its operational status.",
            temperature ? "FILTER_ONLY cannot compute temperatures. Invalid confidence levels or temperature limits "
                          "also raise ValueError." :
                          "FILTER_ONLY requires REJECT_KINKS and at least one LOGIC site.");
        m.def(
            name,
            [algorithm](
                const fiction::sidb::layout& lyt, const std::vector<kitty::dynamic_truth_table>& spec,
                const Samples... samples, const decltype(operational_options{}.timeout)          timeout,
                const decltype(operational_options{}.sim_params.base)      base,
                const decltype(operational_options{}.sim_params.mu_minus)  mu_minus,
                const decltype(operational_options{}.sim_params.epsilon_r) epsilon_r,
                const decltype(operational_options{}.sim_params.lambda_tf) lambda_tf,
                const decltype(operational_options{}.sim_engine)           sim_engine,
                const decltype(operational_options{}
                                   .input_bdl_iterator_params.bdl_wire_params
                                   .threshold_bdl_interdistance)           threshold_bdl_interdistance,
                const decltype(operational_options{}
                                   .input_bdl_iterator_params.bdl_wire_params.bdl_pairs_params
                                   .minimum_distance)                      minimum_distance,
                const decltype(operational_options{}
                                   .input_bdl_iterator_params.bdl_wire_params.bdl_pairs_params
                                   .maximum_distance)                      maximum_distance,
                const decltype(operational_options{}.input_bdl_iterator_params.input_bdl_config) input_bdl_config,
                const decltype(operational_options{}.op_condition)                               op_condition,
                const decltype(operational_options{}
                                   .strategy_to_analyze_operational_status) strategy_to_analyze_operational_status,
                const std::optional<decltype(operational_domain_options{}.sweep_dimensions)>& sweep_dimensions,
                const std::optional<decltype(operational_domain_options{}.number_of_threads)> number_of_threads,
                const decltype(operational_domain_options{}.on_progress)&                     on_progress,
                const decltype(operational_domain_options{}.on_worker_progress)&              on_worker_progress,
                const seed_parameter<Samples>... seed, const Temperatures... confidence_level,
                const Temperatures... max_temperature,
                fiction::sidb::simulation::logic::operational_domain_stats* stats)
            {
                operational_domain_options params{.operational_params = make_operational_parameters(
                                                      timeout, base, mu_minus, epsilon_r, lambda_tf, sim_engine,
                                                      threshold_bdl_interdistance, minimum_distance, maximum_distance,
                                                      input_bdl_config, op_condition,
                                                      strategy_to_analyze_operational_status),
                                                  .on_progress        = on_progress,
                                                  .on_worker_progress = on_worker_progress};
                ((params.seed = seed), ...);
                ((params.confidence_level = confidence_level), ...);
                ((params.max_temperature = max_temperature), ...);
                if (sweep_dimensions)
                {
                    params.sweep_dimensions = *sweep_dimensions;
                }
                if (number_of_threads)
                {
                    params.number_of_threads = *number_of_threads;
                }
                // `params` owns Python callables, so it must be destroyed after the GIL is reacquired
                const nb::gil_scoped_release release{};

                return algorithm(lyt, spec, samples..., params, stats);
            },
            nb::arg("lyt"), nb::arg("spec"), samples_arg<Samples>()..., nb::kw_only(),
            nb::arg("timeout")    = operational_domain_options{}.operational_params.timeout,
            nb::arg("base")       = operational_domain_options{}.operational_params.sim_params.base,
            nb::arg("mu_minus")   = operational_domain_options{}.operational_params.sim_params.mu_minus,
            nb::arg("epsilon_r")  = operational_domain_options{}.operational_params.sim_params.epsilon_r,
            nb::arg("lambda_tf")  = operational_domain_options{}.operational_params.sim_params.lambda_tf,
            nb::arg("sim_engine") = operational_domain_options{}.operational_params.sim_engine,
            nb::arg("threshold_bdl_interdistance") =
                operational_domain_options{}
                    .operational_params.input_bdl_iterator_params.bdl_wire_params.threshold_bdl_interdistance,
            nb::arg("minimum_distance") =
                operational_domain_options{}
                    .operational_params.input_bdl_iterator_params.bdl_wire_params.bdl_pairs_params.minimum_distance,
            nb::arg("maximum_distance") =
                operational_domain_options{}
                    .operational_params.input_bdl_iterator_params.bdl_wire_params.bdl_pairs_params.maximum_distance,
            nb::arg("input_bdl_config") =
                operational_domain_options{}.operational_params.input_bdl_iterator_params.input_bdl_config,
            nb::arg("op_condition") = operational_domain_options{}.operational_params.op_condition,
            nb::arg("strategy_to_analyze_operational_status") =
                operational_domain_options{}.operational_params.strategy_to_analyze_operational_status,
            nb::arg("sweep_dimensions") = nb::none(), nb::arg("number_of_threads") = nb::none(),
            nb::arg("on_progress").none() = nb::none(), nb::arg("on_worker_progress").none() = nb::none(),
            seed_arg<Samples>()..., confidence_level_arg<Temperatures>()..., max_temperature_arg<Temperatures>()...,
            nb::arg("stats") = nullptr, doc.c_str());
    }
};

}  // namespace detail

}  // namespace pyfiction
