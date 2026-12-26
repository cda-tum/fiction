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
 * @brief Python bindings for `fiction/technology/sidb/generators/random_layout_generator.hpp`.
 * @author Marcel Walter (marcelwa)
 * @author Jan Drewniok (Drewniok)
 */

#include "pyfiction/simulation_parameters.hpp"

#include <fiction/technology/sidb/generators/random_layout_generator.hpp>
#include <fiction/technology/sidb/layout.hpp>

#include <optional>

#include <nanobind/nanobind.h>
#include <nanobind/stl/function.h>     // NOLINT(misc-include-cleaner)
#include <nanobind/stl/optional.h>     // NOLINT(misc-include-cleaner)
#include <nanobind/stl/pair.h>         // NOLINT(misc-include-cleaner)
#include <nanobind/stl/string_view.h>  // NOLINT(misc-include-cleaner)
#include <nanobind/stl/vector.h>       // NOLINT(misc-include-cleaner)

/**
 * @brief Namespace alias for nanobind.
 */
namespace nb = nanobind;

namespace pyfiction
{

/** @brief Native options constructed for each Python call. */
using generate_random_layout_options = fiction::sidb::generators::generate_random_layout_params;

/**
 * @brief Binds random layout generator helpers.
 * @param m Python module.
 */
void register_random_layout_generator(nb::module_& m)
{
    using fiction::sidb::layout;

    nb::enum_<generate_random_layout_options::positive_charges>(
        m, "positive_charges", R"doc(How random placement handles the possibility of positive charges.)doc")
        .value("ALLOWED", generate_random_layout_options::positive_charges::ALLOWED,
               R"doc(Place SiDBs without checking for positive charges.)doc")
        .value("FORBIDDEN", generate_random_layout_options::positive_charges::FORBIDDEN,
               R"doc(Reject each placement that would allow positive charges.)doc")
        .value("MAY_OCCUR", generate_random_layout_options::positive_charges::MAY_OCCUR,
               R"doc(Keep only layouts in which positive charges are possible.)doc");
    m.def(
        "generate_random_sidb_layout",
        [](const std::optional<layout>&                                          skeleton,
           const decltype(generate_random_layout_options{}.coordinate_pair)      coordinate_pair,
           const decltype(generate_random_layout_options{}.number_of_sidbs)      number_of_sidbs,
           const decltype(generate_random_layout_options{}.positive_sidbs)       positive_sidbs,
           const decltype(generate_random_layout_options{}.sim_params.base)      base,
           const decltype(generate_random_layout_options{}.sim_params.mu_minus)  mu_minus,
           const decltype(generate_random_layout_options{}.sim_params.epsilon_r) epsilon_r,
           const decltype(generate_random_layout_options{}.sim_params.lambda_tf) lambda_tf,
           const decltype(generate_random_layout_options{}.maximal_attempts)     maximal_attempts,
           const decltype(generate_random_layout_options{}.on_progress)&         on_progress)
        {
            const generate_random_layout_options params{
                .coordinate_pair  = coordinate_pair,
                .number_of_sidbs  = number_of_sidbs,
                .positive_sidbs   = positive_sidbs,
                .sim_params       = make_simulation_parameters(base, mu_minus, epsilon_r, lambda_tf),
                .maximal_attempts = maximal_attempts,
                .on_progress      = on_progress};
            const nb::gil_scoped_release release{};
            return fiction::sidb::generators::generate_random_layout(params, skeleton);
        },
        nb::arg("lyt_skeleton")       = std::nullopt, nb::kw_only(),
        nb::arg("coordinate_pair")    = generate_random_layout_options{}.coordinate_pair,
        nb::arg("number_of_sidbs")    = generate_random_layout_options{}.number_of_sidbs,
        nb::arg("positive_sidbs")     = generate_random_layout_options{}.positive_sidbs,
        nb::arg("base")               = generate_random_layout_options{}.sim_params.base,
        nb::arg("mu_minus")           = generate_random_layout_options{}.sim_params.mu_minus,
        nb::arg("epsilon_r")          = generate_random_layout_options{}.sim_params.epsilon_r,
        nb::arg("lambda_tf")          = generate_random_layout_options{}.sim_params.lambda_tf,
        nb::arg("maximal_attempts")   = generate_random_layout_options{}.maximal_attempts,
        nb::arg("on_progress").none() = nb::none(),
        R"doc(Place SiDBs at random on unoccupied sites within a rectangle.

If the requested number of new dots exceeds the site count or the
per-layout attempt limit, return None without progress reports.

Args:
    lyt_skeleton: Starting layout to copy, or None for an empty H-Si(100)-2x1
        surface. New dots are tagged as logic on a skeleton and normal otherwise.
        Placement skips existing SiDBs, defects, and sites affected by
        neutral defects.
    coordinate_pair: Opposite corners of the inclusive placement rectangle.
        Both default to the origin.
    number_of_sidbs: Number of new SiDBs to place.
    positive_sidbs: Whether positive charges are allowed, forbidden, or required
        to be possible. Defaults to ``positive_charges.ALLOWED``.
    base: Use 2 for negative and neutral states or 3 to include positive states.
    mu_minus: Finite neutral-to-negative transition energy in eV.
    epsilon_r: Positive, finite relative permittivity (dimensionless).
    lambda_tf: Positive Thomas-Fermi screening length in nm. Use ``math.inf``
        to disable screening.
    maximal_attempts: Limit on sampled sites, including rejected sites
        and retries when positive charges are required to be possible.
    on_progress: Optional callable receiving ``(task, completed, total)`` for
        dot placement.

Returns:
    The completed layout, or None if the attempt budget is exhausted
    without satisfying the placement and charge requirements.

Raises:
    ValueError: If a physical parameter is outside its allowed range.)doc");

    m.def(
        "generate_multiple_random_sidb_layouts",
        [](const std::optional<layout>&                                          skeleton,
           const decltype(generate_random_layout_options{}.coordinate_pair)      coordinate_pair,
           const decltype(generate_random_layout_options{}.number_of_sidbs)      number_of_sidbs,
           const decltype(generate_random_layout_options{}.positive_sidbs)       positive_sidbs,
           const decltype(generate_random_layout_options{}.sim_params.base)      base,
           const decltype(generate_random_layout_options{}.sim_params.mu_minus)  mu_minus,
           const decltype(generate_random_layout_options{}.sim_params.epsilon_r) epsilon_r,
           const decltype(generate_random_layout_options{}.sim_params.lambda_tf) lambda_tf,
           const decltype(generate_random_layout_options{}.maximal_attempts)     maximal_attempts,
           const decltype(generate_random_layout_options{}
                              .number_of_unique_generated_layouts)               number_of_unique_generated_layouts,
           const decltype(generate_random_layout_options{}
                              .maximal_attempts_for_multiple_layouts)            maximal_attempts_for_multiple_layouts,
           const decltype(generate_random_layout_options{}.on_progress)&         on_progress)
        {
            const generate_random_layout_options params{
                .coordinate_pair                    = coordinate_pair,
                .number_of_sidbs                    = number_of_sidbs,
                .positive_sidbs                     = positive_sidbs,
                .sim_params                         = make_simulation_parameters(base, mu_minus, epsilon_r, lambda_tf),
                .maximal_attempts                   = maximal_attempts,
                .number_of_unique_generated_layouts = number_of_unique_generated_layouts,
                .maximal_attempts_for_multiple_layouts = maximal_attempts_for_multiple_layouts,
                .on_progress                           = on_progress};
            const nb::gil_scoped_release release{};
            return fiction::sidb::generators::generate_multiple_random_layouts(params, skeleton);
        },
        nb::arg("lyt_skeleton")     = std::nullopt, nb::kw_only(),
        nb::arg("coordinate_pair")  = generate_random_layout_options{}.coordinate_pair,
        nb::arg("number_of_sidbs")  = generate_random_layout_options{}.number_of_sidbs,
        nb::arg("positive_sidbs")   = generate_random_layout_options{}.positive_sidbs,
        nb::arg("base")             = generate_random_layout_options{}.sim_params.base,
        nb::arg("mu_minus")         = generate_random_layout_options{}.sim_params.mu_minus,
        nb::arg("epsilon_r")        = generate_random_layout_options{}.sim_params.epsilon_r,
        nb::arg("lambda_tf")        = generate_random_layout_options{}.sim_params.lambda_tf,
        nb::arg("maximal_attempts") = generate_random_layout_options{}.maximal_attempts,
        nb::arg("number_of_unique_generated_layouts") =
            generate_random_layout_options{}.number_of_unique_generated_layouts,
        nb::arg("maximal_attempts_for_multiple_layouts") =
            generate_random_layout_options{}.maximal_attempts_for_multiple_layouts,
        nb::arg("on_progress").none() = nb::none(),
        R"doc(Generate distinct layouts by repeatedly sampling random SiDB positions.

If the requested number of new dots exceeds the site count or the
per-layout attempt limit, return None without progress reports.

Args:
    lyt_skeleton: Starting layout to copy, or None for an empty H-Si(100)-2x1
        surface. New dots are tagged as logic on a skeleton and normal otherwise.
        Placement skips existing SiDBs, defects, and sites affected by
        neutral defects.
    coordinate_pair: Opposite corners of the inclusive placement rectangle.
        Both default to the origin.
    number_of_sidbs: Number of new SiDBs to place.
    positive_sidbs: Whether positive charges are allowed, forbidden, or required
        to be possible. Defaults to ``positive_charges.ALLOWED``.
    base: Use 2 for negative and neutral states or 3 to include positive states.
    mu_minus: Finite neutral-to-negative transition energy in eV.
    epsilon_r: Positive, finite relative permittivity (dimensionless).
    lambda_tf: Positive Thomas-Fermi screening length in nm. Use ``math.inf``
        to disable screening.
    maximal_attempts: Limit on sampled sites per layout, including rejected sites.
    number_of_unique_generated_layouts: Desired number of distinct layouts.
    maximal_attempts_for_multiple_layouts: Total limit on failed attempts,
        including duplicate layouts.
    on_progress: Optional callable receiving ``(task, completed, total)``
        for dot placement and layout generation.

Returns:
    A list of distinct layouts, or None if none were generated. The list
    can be shorter than requested when the attempt limit is reached.

Raises:
    ValueError: If a physical parameter is outside its allowed range.)doc");
}

}  // namespace pyfiction
