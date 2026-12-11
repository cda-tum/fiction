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

#include <kitty/dynamic_truth_table.hpp>

#include <cstddef>
#include <optional>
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

    cls.def(
           "__contains__",
           [](const Domain& self, const parameter_point& key) { return self.contains(key).has_value(); },
           "Checks whether the given parameter point is contained in the domain.")
        .def(
            "__len__", [](const Domain& self) { return self.size(); },
            "Returns the number of parameter points stored in the domain.")
        .def(
            "__iter__",
            [](const Domain& self)
            {
                std::vector<parameter_point> keys{};
                {
                    const nb::gil_scoped_release release{};
                    keys.reserve(self.size());
                    self.for_each([&keys](const auto& key, const auto&) { keys.push_back(key); });
                }

                // Keep the GIL: casting keys and creating the iterator call the Python API.
                const nb::object py_keys = nb::cast(keys);
                return nb::iter(py_keys);
            },
            nb::sig(
                "def __iter__(self) -> collections.abc.Iterator[mnt.pyfiction.sidb.simulation.logic.parameter_point]"),
            "Returns an iterator over the parameter points stored in the domain.")
        .def(
            "keys",
            [](const Domain& self)
            {
                std::vector<parameter_point> keys{};
                keys.reserve(self.size());
                self.for_each([&keys](const auto& key, const auto&) { keys.push_back(key); });
                return keys;
            },
            nb::call_guard<nb::gil_scoped_release>());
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
     * @param doc Docstring. nanobind keeps the pointer, so it must have static lifetime.
     */
    template <typename... Samples, typename Algorithm>
    static void register_algorithm(nb::module_& m, const char* name, const Algorithm algorithm, const char* doc)
    {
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
            nb::arg("stats") = nullptr, doc);
    }
};

}  // namespace detail

}  // namespace pyfiction

// The docstrings are composed from shared parts by string literal concatenation, which gives each one the static
// lifetime that nanobind requires. A function cannot concatenate literals at compile time, hence the macros.
// NOLINTBEGIN(cppcoreguidelines-macro-usage)

/**
 * @brief Docstring of a domain algorithm.
 *
 * @param intro Summary of the algorithm without a trailing newline.
 * @param notes Additional notes, each terminated by a newline, or `""`.
 * @param seed_doc Documentation of the `seed` argument, or `""` if the algorithm has none.
 */
#define PYFICTION_DOMAIN_DOC(intro, notes, seed_doc)                                                                  \
    intro "\n"                                                                                                        \
          "The keyword options define the sweep, physical values, BDL encoding, analysis, and progress "              \
          "callbacks.\n" notes "Raises ValueError for invalid sweep dimensions, bounds, or steps.\n"                  \
          "\n"                                                                                                        \
          "Args:\n"                                                                                                   \
          "    timeout: Execution budget in milliseconds.\n"                                                          \
          "    base: Number of charge states: 2 for negative and neutral, or 3 to include positive charges.\n"        \
          "    mu_minus: Negative-charge transition energy in eV.\n"                                                  \
          "    epsilon_r: Relative permittivity (dimensionless).\n"                                                   \
          "    lambda_tf: Thomas-Fermi screening distance in nm.\n"                                                   \
          "    threshold_bdl_interdistance: Maximum separation between BDL pairs in one wire in nm.\n"                \
          "    minimum_distance: Minimum SiDB separation for a BDL pair in nm.\n"                                     \
          "    maximum_distance: Maximum SiDB separation for a BDL pair in nm.\n"                                     \
          "    input_bdl_config: Input encoding: perturber absence or perturber distance.\n"                          \
          "    sweep_dimensions: Ordered parameter ranges; None sweeps relative permittivity and screening distance " \
          "with the native ranges.\n"                                                                                 \
          "    number_of_threads: Number of workers; None uses the native default.\n"                                 \
          "    on_progress: Callback receiving (task, completed, total); None disables progress reporting.\n"         \
          "    on_worker_progress: Callback receiving (worker, count, description, completed, total, active); None "  \
          "disables worker reports.\n" seed_doc                                                                       \
          "    stats: Statistics object filled by the algorithm; None discards statistics.\n"                         \
          "    sim_engine: SiDB simulation engine used for operational analysis.\n"                                   \
          "    op_condition: Require the selected operational condition for every input pattern.\n"                   \
          "    strategy_to_analyze_operational_status: Operational-status analysis strategy.\n"

/**
 * @brief Documentation of the `seed` argument of the sampling algorithms.
 */
#define PYFICTION_DOMAIN_SEED_DOC \
    "    seed: Seed of the random sample selection; None draws a random seed. A fixed seed reproduces the result.\n"

// NOLINTEND(cppcoreguidelines-macro-usage)
