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
 * @brief Python bindings for `fiction/synthesis/fanout_substitution.hpp`.
 * @author Marcel Walter (marcelwa)
 * @author Jan Drewniok (Drewniok)
 * @author Simon Hofmann (simon1hofmann)
 */

#include <fiction/synthesis/fanout_substitution.hpp>
#include <fiction/types.hpp>

#include <nanobind/nanobind.h>
#include <nanobind/stl/function.h>     // NOLINT(misc-include-cleaner): enables callback conversion
#include <nanobind/stl/optional.h>     // NOLINT(misc-include-cleaner)
#include <nanobind/stl/pair.h>         // NOLINT(misc-include-cleaner)
#include <nanobind/stl/string_view.h>  // NOLINT(misc-include-cleaner): converts callback task names
#include <nanobind/stl/vector.h>       // NOLINT(misc-include-cleaner)

/**
 * @brief Namespace alias for nanobind.
 */
namespace nb = nanobind;

namespace pyfiction
{

/**
 * @brief Binds fanout substitution helpers.
 * @param m Python module.
 */
void register_fanout_substitution(nb::module_& m)
{
    nb::enum_<fiction::synthesis::fanout_substitution_params::substitution_strategy>(
        m, "substitution_strategy", R"doc(How to distribute loads across a tree of buffers.)doc")
        .value("BREADTH", fiction::synthesis::fanout_substitution_params::substitution_strategy::BREADTH,
               R"doc(Fill each level before adding the next.)doc")
        .value("DEPTH", fiction::synthesis::fanout_substitution_params::substitution_strategy::DEPTH,
               R"doc(Build a chain of buffers.)doc")
        .value("RANDOM", fiction::synthesis::fanout_substitution_params::substitution_strategy::RANDOM,
               R"doc(Choose buffer positions randomly.)doc")

        ;

    m.def(
        "fanout_substitution",
        [](const fiction::networks::named_technology_network&                            network,
           const decltype(fiction::synthesis::fanout_substitution_params{}.on_progress)& on_progress,
           const decltype(fiction::synthesis::fanout_substitution_params{}.strategy)     strategy,
           const decltype(fiction::synthesis::fanout_substitution_params{}.degree)       degree,
           const decltype(fiction::synthesis::fanout_substitution_params{}.threshold)    threshold,
           const decltype(fiction::synthesis::fanout_substitution_params{}.seed)         seed)
        {
            const fiction::synthesis::fanout_substitution_params params{.strategy    = strategy,
                                                                        .degree      = degree,
                                                                        .threshold   = threshold,
                                                                        .seed        = seed,
                                                                        .on_progress = on_progress};
            const nb::gil_scoped_release                         release{};
            return fiction::synthesis::fanout_substitution<fiction::networks::named_technology_network,
                                                           fiction::networks::named_technology_network>(network,
                                                                                                        params);
        },
        nb::arg("network"), nb::kw_only(), nb::arg("on_progress").none() = nb::none(),
        nb::arg("strategy")  = fiction::synthesis::fanout_substitution_params{}.strategy,
        nb::arg("degree")    = fiction::synthesis::fanout_substitution_params{}.degree,
        nb::arg("threshold") = fiction::synthesis::fanout_substitution_params{}.threshold,
        nb::arg("seed")      = fiction::synthesis::fanout_substitution_params{}.seed,
        R"doc(Insert buffers to limit the number of loads driven by each node.

Args:
    network: Technology network to transform.
    on_progress: Optional callback receiving (task, completed, total).
    strategy: How to build each buffer tree. Defaults to breadth-first.
    degree: Maximum loads per fanout buffer. Must be at least two.
    threshold: Maximum loads before substitution. Must be at least one.
    seed: Seed for the random strategy. None selects a fresh seed.

Returns:
    A new, logically equivalent technology network.

Raises:
    ValueError: The degree is below two or the threshold is zero.)doc");

    m.def(
        "is_fanout_substituted",
        [](const fiction::networks::named_technology_network&                            network,
           const decltype(fiction::synthesis::fanout_substitution_params{}.on_progress)& on_progress,
           const decltype(fiction::synthesis::fanout_substitution_params{}.strategy)     strategy,
           const decltype(fiction::synthesis::fanout_substitution_params{}.degree)       degree,
           const decltype(fiction::synthesis::fanout_substitution_params{}.threshold)    threshold,
           const decltype(fiction::synthesis::fanout_substitution_params{}.seed)         seed)
        {
            const fiction::synthesis::fanout_substitution_params params{.strategy    = strategy,
                                                                        .degree      = degree,
                                                                        .threshold   = threshold,
                                                                        .seed        = seed,
                                                                        .on_progress = on_progress};
            const nb::gil_scoped_release                         release{};
            return fiction::synthesis::is_fanout_substituted<fiction::networks::named_technology_network>(network,
                                                                                                          params);
        },
        nb::arg("network"), nb::kw_only(), nb::arg("on_progress").none() = nb::none(),
        nb::arg("strategy")  = fiction::synthesis::fanout_substitution_params{}.strategy,
        nb::arg("degree")    = fiction::synthesis::fanout_substitution_params{}.degree,
        nb::arg("threshold") = fiction::synthesis::fanout_substitution_params{}.threshold,
        nb::arg("seed")      = fiction::synthesis::fanout_substitution_params{}.seed,
        R"doc(Check fanout limits on nonconstant nodes.

Args:
    network: Technology network to inspect.
    on_progress: Accepted for compatibility. No progress events are sent.
    strategy: Tree construction strategy, ignored by this check.
    degree: Maximum number of loads per fanout buffer.
    threshold: Maximum number of loads per other nonconstant node.
    seed: Random seed, ignored by this check.

Returns:
    True if all checked nodes stay within their limits.)doc");
}

}  // namespace pyfiction
