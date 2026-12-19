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
 * @brief Python bindings for `fiction/synthesis/network_balancing.hpp`.
 * @author Marcel Walter (marcelwa)
 * @author Benjamin Hien (hibenj)
 */

#include <fiction/synthesis/network_balancing.hpp>
#include <fiction/types.hpp>

#include <nanobind/nanobind.h>
#include <nanobind/stl/function.h>     // NOLINT(misc-include-cleaner): enables callback conversion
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
 * @brief Binds network balancing helpers.
 * @param m Python module.
 */
void register_network_balancing(nb::module_& m)
{
    m.def(
        "network_balancing",
        [](const fiction::networks::named_technology_network&                           network,
           const decltype(fiction::synthesis::network_balancing_params{}.on_progress)&  on_progress,
           const decltype(fiction::synthesis::network_balancing_params{}.unify_outputs) unify_outputs,
           const decltype(fiction::synthesis::network_balancing_params{}
                              .buffer_constant_outputs)                                 buffer_constant_outputs)
        {
            const fiction::synthesis::network_balancing_params params{.unify_outputs = unify_outputs,
                                                                      .buffer_constant_outputs =
                                                                          buffer_constant_outputs,
                                                                      .on_progress = on_progress};
            const nb::gil_scoped_release                       release{};
            return fiction::synthesis::network_balancing<fiction::networks::named_technology_network,
                                                         fiction::networks::named_technology_network>(network, params);
        },
        nb::arg("network"), nb::kw_only(), nb::arg("on_progress").none() = nb::none(),
        nb::arg("unify_outputs")           = fiction::synthesis::network_balancing_params{}.unify_outputs,
        nb::arg("buffer_constant_outputs") = fiction::synthesis::network_balancing_params{}.buffer_constant_outputs,
        R"doc(Insert buffers to align the input paths at each gate.

Args:
    network: Technology network to balance.
    on_progress: Optional callback receiving (task, completed, total).
    unify_outputs: Also bring primary outputs to the same depth.
        Defaults to False.
    buffer_constant_outputs: Add buffer chains to constant-driven outputs
        when unifying output depths. Set this to False for flows that
        ignore constant outputs, and use the same setting in ``is_balanced``.

Returns:
    A new, logically equivalent technology network.)doc");

    m.def(
        "is_balanced",
        [](const fiction::networks::named_technology_network&                           network,
           const decltype(fiction::synthesis::network_balancing_params{}.on_progress)&  on_progress,
           const decltype(fiction::synthesis::network_balancing_params{}.unify_outputs) unify_outputs,
           const decltype(fiction::synthesis::network_balancing_params{}
                              .buffer_constant_outputs)                                 buffer_constant_outputs)
        {
            const fiction::synthesis::network_balancing_params params{.unify_outputs = unify_outputs,
                                                                      .buffer_constant_outputs =
                                                                          buffer_constant_outputs,
                                                                      .on_progress = on_progress};
            const nb::gil_scoped_release                       release{};
            return fiction::synthesis::is_balanced<fiction::networks::named_technology_network>(network, params);
        },
        nb::arg("network"), nb::kw_only(), nb::arg("on_progress").none() = nb::none(),
        nb::arg("unify_outputs")           = fiction::synthesis::network_balancing_params{}.unify_outputs,
        nb::arg("buffer_constant_outputs") = fiction::synthesis::network_balancing_params{}.buffer_constant_outputs,
        R"doc(Check path lengths at each gate.

Args:
    network: Technology network to inspect.
    on_progress: Accepted for compatibility. No progress events are sent.
    unify_outputs: Also check that all selected outputs have equal depth.
    buffer_constant_outputs: Include constant-driven outputs in that check.

Returns:
    True if all nonconstant inputs arrive at the correct level and
    the requested output depths agree.

Raises:
    MemoryError: The depth or output data could not be allocated.)doc");
}

}  // namespace pyfiction
