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
 * @brief Python bindings for `fiction/technology/sidb/simulation/logic/is_operational.hpp`.
 * @author Marcel Walter (marcelwa)
 * @author Jan Drewniok (Drewniok)
 */

#include "pyfiction/operational_parameters.hpp"

#include <fiction/technology/sidb/layout.hpp>
#include <fiction/technology/sidb/simulation/logic/detect_bdl_wires.hpp>
#include <fiction/technology/sidb/simulation/logic/is_operational.hpp>

#include <kitty/dynamic_truth_table.hpp>

#include <optional>
#include <vector>

#include <nanobind/nanobind.h>
#include <nanobind/stl/optional.h>  // NOLINT(misc-include-cleaner)
#include <nanobind/stl/pair.h>      // NOLINT(misc-include-cleaner)
#include <nanobind/stl/set.h>       // NOLINT(misc-include-cleaner)
#include <nanobind/stl/vector.h>    // NOLINT(misc-include-cleaner)

/**
 * @brief Namespace alias for nanobind.
 */
namespace nb = nanobind;

namespace pyfiction
{

/** @brief Native options constructed for each Python call. */
using is_operational_options = fiction::sidb::simulation::logic::is_operational_params;

namespace detail
{

/**
 * @brief Registers the operational checks on `sidb_layout`.
 *
 * @param m The module.
 */
inline void register_is_operational_functions(nb::module_& m)
{
    using fiction::sidb::layout;
    using fiction::sidb::simulation::logic::bdl_wire;

    using wires = std::vector<bdl_wire>;

    m.def(
        "is_operational",
        [](const layout& lyt, const std::vector<kitty::dynamic_truth_table>& spec,
           const decltype(is_operational_options{}.timeout)              timeout,
           const decltype(is_operational_options{}.sim_params.base)      base,
           const decltype(is_operational_options{}.sim_params.mu_minus)  mu_minus,
           const decltype(is_operational_options{}.sim_params.epsilon_r) epsilon_r,
           const decltype(is_operational_options{}.sim_params.lambda_tf) lambda_tf,
           const decltype(is_operational_options{}.sim_engine)           sim_engine,
           const decltype(is_operational_options{}
                              .input_bdl_iterator_params.bdl_wire_params
                              .threshold_bdl_interdistance)              threshold_bdl_interdistance,
           const decltype(is_operational_options{}
                              .input_bdl_iterator_params.bdl_wire_params.bdl_pairs_params
                              .minimum_distance)                         minimum_distance,
           const decltype(is_operational_options{}
                              .input_bdl_iterator_params.bdl_wire_params.bdl_pairs_params
                              .maximum_distance)                         maximum_distance,
           const decltype(is_operational_options{}.input_bdl_iterator_params.input_bdl_config) input_bdl_config,
           const decltype(is_operational_options{}.op_condition)                               op_condition,
           const decltype(is_operational_options{}.op_condition_positive_charges) op_condition_positive_charges,
           const decltype(is_operational_options{}
                              .strategy_to_analyze_operational_status) strategy_to_analyze_operational_status)
        {
            const auto params = make_operational_parameters(
                timeout, base, mu_minus, epsilon_r, lambda_tf, sim_engine, threshold_bdl_interdistance,
                minimum_distance, maximum_distance, input_bdl_config, op_condition,
                strategy_to_analyze_operational_status, op_condition_positive_charges);

            const nb::gil_scoped_release release{};
            return fiction::sidb::simulation::logic::is_operational(lyt, spec, params);
        },
        nb::arg("lyt"), nb::arg("spec"), nb::kw_only(), nb::arg("timeout") = is_operational_options{}.timeout,
        nb::arg("base")       = is_operational_options{}.sim_params.base,
        nb::arg("mu_minus")   = is_operational_options{}.sim_params.mu_minus,
        nb::arg("epsilon_r")  = is_operational_options{}.sim_params.epsilon_r,
        nb::arg("lambda_tf")  = is_operational_options{}.sim_params.lambda_tf,
        nb::arg("sim_engine") = is_operational_options{}.sim_engine,
        nb::arg("threshold_bdl_interdistance") =
            is_operational_options{}.input_bdl_iterator_params.bdl_wire_params.threshold_bdl_interdistance,
        nb::arg("minimum_distance") =
            is_operational_options{}.input_bdl_iterator_params.bdl_wire_params.bdl_pairs_params.minimum_distance,
        nb::arg("maximum_distance") =
            is_operational_options{}.input_bdl_iterator_params.bdl_wire_params.bdl_pairs_params.maximum_distance,
        nb::arg("input_bdl_config")              = is_operational_options{}.input_bdl_iterator_params.input_bdl_config,
        nb::arg("op_condition")                  = is_operational_options{}.op_condition,
        nb::arg("op_condition_positive_charges") = is_operational_options{}.op_condition_positive_charges,
        nb::arg("strategy_to_analyze_operational_status") =
            is_operational_options{}.strategy_to_analyze_operational_status,
        R"doc(Check the gate against its truth tables for every input pattern.

The layout supplies the BDL wires and logic sites for filtering.

Args:
    lyt: SiDB gate layout to check.
    spec: One truth table per output, all with the same number of inputs.
    timeout: Total time budget in milliseconds. The default is unlimited and zero expires immediately.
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
    op_condition_positive_charges: Select whether to reject possible positive charges.
    strategy_to_analyze_operational_status: How to combine filtering and simulation.

Returns:
    A tuple of the operational status and the number of simulator invocations.
    With kink rejection and a nonempty canvas, ``FILTER_ONLY`` can report
    false positives because it skips simulation. When simulation runs,
    every ground state must satisfy the outputs and kink policy. It stops
    at the first failing input. By default, possible positive charges in base 2 also
    rule out operation.

Raises:
    ValueError: If spec is empty or has inconsistent input counts, physical parameters
        are invalid, distance bounds are NaN or reversed, or ClusterComplete has
        a finite budget. QuickSim rejects charged defects and requires base 2
        for operational simulation. Filtering supports at most 63 output wires
        and 64 canvas SiDBs.
    IndexError: If a site has an invalid lattice basis index.
    TimeoutError: If the total time budget expires.)doc");
    m.def(
        "is_operational",
        [](const layout& lyt, const std::vector<kitty::dynamic_truth_table>& spec, const wires& in, const wires& out,
           const decltype(is_operational_options{}.timeout)                                    timeout,
           const decltype(is_operational_options{}.sim_params.base)                            base,
           const decltype(is_operational_options{}.sim_params.mu_minus)                        mu_minus,
           const decltype(is_operational_options{}.sim_params.epsilon_r)                       epsilon_r,
           const decltype(is_operational_options{}.sim_params.lambda_tf)                       lambda_tf,
           const decltype(is_operational_options{}.sim_engine)                                 sim_engine,
           const decltype(is_operational_options{}
                              .input_bdl_iterator_params.bdl_wire_params.bdl_pairs_params
                              .minimum_distance)                                               minimum_distance,
           const decltype(is_operational_options{}
                              .input_bdl_iterator_params.bdl_wire_params.bdl_pairs_params
                              .maximum_distance)                                               maximum_distance,
           const decltype(is_operational_options{}.input_bdl_iterator_params.input_bdl_config) input_bdl_config,
           const decltype(is_operational_options{}.op_condition)                               op_condition,
           const decltype(is_operational_options{}.op_condition_positive_charges) op_condition_positive_charges,
           const decltype(is_operational_options{}
                              .strategy_to_analyze_operational_status) strategy_to_analyze_operational_status,
           const std::optional<layout>&                                canvas_lyt)
        {
            const auto params = make_operational_parameters(
                timeout, base, mu_minus, epsilon_r, lambda_tf, sim_engine,
                is_operational_options{}.input_bdl_iterator_params.bdl_wire_params.threshold_bdl_interdistance,
                minimum_distance, maximum_distance, input_bdl_config, op_condition,
                strategy_to_analyze_operational_status, op_condition_positive_charges);

            const nb::gil_scoped_release release{};
            return fiction::sidb::simulation::logic::is_operational(lyt, spec, params, in, out, canvas_lyt);
        },
        nb::arg("lyt"), nb::arg("spec"), nb::arg("input_bdl_wire"), nb::arg("output_bdl_wire"), nb::kw_only(),
        nb::arg("timeout")    = is_operational_options{}.timeout,
        nb::arg("base")       = is_operational_options{}.sim_params.base,
        nb::arg("mu_minus")   = is_operational_options{}.sim_params.mu_minus,
        nb::arg("epsilon_r")  = is_operational_options{}.sim_params.epsilon_r,
        nb::arg("lambda_tf")  = is_operational_options{}.sim_params.lambda_tf,
        nb::arg("sim_engine") = is_operational_options{}.sim_engine,
        nb::arg("minimum_distance") =
            is_operational_options{}.input_bdl_iterator_params.bdl_wire_params.bdl_pairs_params.minimum_distance,
        nb::arg("maximum_distance") =
            is_operational_options{}.input_bdl_iterator_params.bdl_wire_params.bdl_pairs_params.maximum_distance,
        nb::arg("input_bdl_config")              = is_operational_options{}.input_bdl_iterator_params.input_bdl_config,
        nb::arg("op_condition")                  = is_operational_options{}.op_condition,
        nb::arg("op_condition_positive_charges") = is_operational_options{}.op_condition_positive_charges,
        nb::arg("strategy_to_analyze_operational_status") =
            is_operational_options{}.strategy_to_analyze_operational_status,
        nb::arg("canvas_lyt") = std::nullopt,
        R"doc(Check gate operation for all inputs using precomputed BDL wires.

Args:
    lyt: SiDB gate layout to check.
    spec: One truth table per output, all with the same number of inputs.
    input_bdl_wire: Sequence of input wires in input bit order.
    output_bdl_wire: Sequence of output wires in truth table order.
    timeout: Total time budget in milliseconds. The default is unlimited and zero expires immediately.
    base: Number of charge states. Use 2 for negative and neutral, or 3 to include positive charges.
    mu_minus: Finite neutral-to-negative transition energy in eV.
    epsilon_r: Positive, finite relative permittivity (dimensionless).
    lambda_tf: Positive Thomas-Fermi screening length in nm. Use math.inf to disable screening.
    sim_engine: SiDB simulation engine. ClusterComplete requires an unlimited budget.
    minimum_distance: Lower bound in nm on the SiDB separation within a BDL pair.
    maximum_distance: Upper bound in nm on the SiDB separation within a BDL pair.
    input_bdl_config: Encode input bits by perturber presence or distance.
    op_condition: Whether to tolerate or reject kinks along BDL wires.
    op_condition_positive_charges: Select whether to reject possible positive charges.
    strategy_to_analyze_operational_status: How to combine filtering and simulation.
    canvas_lyt: Optional layout of the logic sites to use for filtering.
        None selects the logic sites in lyt.

Returns:
    A tuple of the operational status and the number of simulator invocations.
    With kink rejection and a nonempty canvas, ``FILTER_ONLY`` can report
    false positives because it skips simulation. When simulation runs,
    every ground state must satisfy the outputs and kink policy. It stops
    at the first failing input. By default, possible positive charges in base 2 also
    rule out operation.

Raises:
    ValueError: If spec is empty or has inconsistent input counts, physical parameters
        are invalid, distance bounds are NaN or reversed, or ClusterComplete has
        a finite budget. QuickSim rejects charged defects and requires base 2
        for operational simulation. Filtering supports at most 63 output wires
        and 64 canvas SiDBs.
        Filtering with kink rejection also fails if a canvas site is absent from the layout.
    IndexError: If a site has an invalid lattice basis index.
    TimeoutError: If the total time budget expires.)doc");
    m.def(
        "is_operational",
        [](const std::vector<layout>& input_pattern_layouts, const std::vector<kitty::dynamic_truth_table>& spec,
           const wires& in, const wires& out, const decltype(is_operational_options{}.timeout) timeout,
           const decltype(is_operational_options{}.sim_params.base)                            base,
           const decltype(is_operational_options{}.sim_params.mu_minus)                        mu_minus,
           const decltype(is_operational_options{}.sim_params.epsilon_r)                       epsilon_r,
           const decltype(is_operational_options{}.sim_params.lambda_tf)                       lambda_tf,
           const decltype(is_operational_options{}.sim_engine)                                 sim_engine,
           const decltype(is_operational_options{}
                              .input_bdl_iterator_params.bdl_wire_params.bdl_pairs_params
                              .minimum_distance)                                               minimum_distance,
           const decltype(is_operational_options{}
                              .input_bdl_iterator_params.bdl_wire_params.bdl_pairs_params
                              .maximum_distance)                                               maximum_distance,
           const decltype(is_operational_options{}.input_bdl_iterator_params.input_bdl_config) input_bdl_config,
           const decltype(is_operational_options{}.op_condition)                               op_condition,
           const decltype(is_operational_options{}.op_condition_positive_charges) op_condition_positive_charges,
           const decltype(is_operational_options{}
                              .strategy_to_analyze_operational_status) strategy_to_analyze_operational_status,
           const std::optional<layout>&                                canvas_lyt)
        {
            const auto params = make_operational_parameters(
                timeout, base, mu_minus, epsilon_r, lambda_tf, sim_engine,
                is_operational_options{}.input_bdl_iterator_params.bdl_wire_params.threshold_bdl_interdistance,
                minimum_distance, maximum_distance, input_bdl_config, op_condition,
                strategy_to_analyze_operational_status, op_condition_positive_charges);

            const nb::gil_scoped_release release{};
            return fiction::sidb::simulation::logic::is_operational(input_pattern_layouts, spec, params, in, out,
                                                                    canvas_lyt);
        },
        nb::arg("input_pattern_layouts"), nb::arg("spec"), nb::arg("input_bdl_wire"), nb::arg("output_bdl_wire"),
        nb::kw_only(), nb::arg("timeout") = is_operational_options{}.timeout,
        nb::arg("base")       = is_operational_options{}.sim_params.base,
        nb::arg("mu_minus")   = is_operational_options{}.sim_params.mu_minus,
        nb::arg("epsilon_r")  = is_operational_options{}.sim_params.epsilon_r,
        nb::arg("lambda_tf")  = is_operational_options{}.sim_params.lambda_tf,
        nb::arg("sim_engine") = is_operational_options{}.sim_engine,
        nb::arg("minimum_distance") =
            is_operational_options{}.input_bdl_iterator_params.bdl_wire_params.bdl_pairs_params.minimum_distance,
        nb::arg("maximum_distance") =
            is_operational_options{}.input_bdl_iterator_params.bdl_wire_params.bdl_pairs_params.maximum_distance,
        nb::arg("input_bdl_config")              = is_operational_options{}.input_bdl_iterator_params.input_bdl_config,
        nb::arg("op_condition")                  = is_operational_options{}.op_condition,
        nb::arg("op_condition_positive_charges") = is_operational_options{}.op_condition_positive_charges,
        nb::arg("strategy_to_analyze_operational_status") =
            is_operational_options{}.strategy_to_analyze_operational_status,
        nb::arg("canvas_lyt") = std::nullopt,
        R"doc(Check gate operation using a layout for each input pattern.

Args:
    input_pattern_layouts: Layouts ordered by the input pattern index.
    spec: One truth table per output, all with the same number of inputs.
    input_bdl_wire: Sequence of input wires in input bit order.
    output_bdl_wire: Sequence of output wires in truth table order.
    timeout: Total time budget in milliseconds. The default is unlimited and zero expires immediately.
    base: Number of charge states. Use 2 for negative and neutral, or 3 to include positive charges.
    mu_minus: Finite neutral-to-negative transition energy in eV.
    epsilon_r: Positive, finite relative permittivity (dimensionless).
    lambda_tf: Positive Thomas-Fermi screening length in nm. Use math.inf to disable screening.
    sim_engine: SiDB simulation engine. ClusterComplete requires an unlimited budget.
    minimum_distance: Lower bound in nm on the SiDB separation within a BDL pair.
    maximum_distance: Upper bound in nm on the SiDB separation within a BDL pair.
    input_bdl_config: Ignored because the supplied layouts already encode the inputs.
    op_condition: Whether to tolerate or reject kinks along BDL wires.
    op_condition_positive_charges: Select whether to reject possible positive charges.
    strategy_to_analyze_operational_status: How to combine filtering and simulation.
    canvas_lyt: Optional layout of the logic sites to use for filtering.
        None selects the logic sites in the first layout.

Returns:
    A tuple of the operational status and the number of simulator invocations.
    With kink rejection and a nonempty canvas, ``FILTER_ONLY`` can report
    false positives because it skips simulation. When simulation runs,
    every ground state must satisfy the outputs and kink policy. It stops
    at the first failing input. By default, possible positive charges in base 2 also
    rule out operation.

Raises:
    ValueError: If spec is empty or has inconsistent input counts, physical parameters
        are invalid, distance bounds are NaN or reversed, or ClusterComplete has
        a finite budget. QuickSim rejects charged defects and requires base 2
        for operational simulation. Filtering supports at most 63 output wires
        and 64 canvas SiDBs.
        Filtering with kink rejection also fails if a canvas site is absent from the layout.
        The layout count must equal the number of input patterns.
    IndexError: If a site has an invalid lattice basis index.
    TimeoutError: If the total time budget expires.)doc");
    m.def(
        "operational_input_patterns",
        [](const layout& lyt, const std::vector<kitty::dynamic_truth_table>& spec,
           const decltype(is_operational_options{}.timeout)              timeout,
           const decltype(is_operational_options{}.sim_params.base)      base,
           const decltype(is_operational_options{}.sim_params.mu_minus)  mu_minus,
           const decltype(is_operational_options{}.sim_params.epsilon_r) epsilon_r,
           const decltype(is_operational_options{}.sim_params.lambda_tf) lambda_tf,
           const decltype(is_operational_options{}.sim_engine)           sim_engine,
           const decltype(is_operational_options{}
                              .input_bdl_iterator_params.bdl_wire_params
                              .threshold_bdl_interdistance)              threshold_bdl_interdistance,
           const decltype(is_operational_options{}
                              .input_bdl_iterator_params.bdl_wire_params.bdl_pairs_params
                              .minimum_distance)                         minimum_distance,
           const decltype(is_operational_options{}
                              .input_bdl_iterator_params.bdl_wire_params.bdl_pairs_params
                              .maximum_distance)                         maximum_distance,
           const decltype(is_operational_options{}.input_bdl_iterator_params.input_bdl_config) input_bdl_config,
           const decltype(is_operational_options{}.op_condition)                               op_condition,
           const decltype(is_operational_options{}.op_condition_positive_charges) op_condition_positive_charges,
           const decltype(is_operational_options{}
                              .strategy_to_analyze_operational_status) strategy_to_analyze_operational_status)
        {
            const auto params = make_operational_parameters(
                timeout, base, mu_minus, epsilon_r, lambda_tf, sim_engine, threshold_bdl_interdistance,
                minimum_distance, maximum_distance, input_bdl_config, op_condition,
                strategy_to_analyze_operational_status, op_condition_positive_charges);

            const nb::gil_scoped_release release{};
            return fiction::sidb::simulation::logic::operational_input_patterns(lyt, spec, params);
        },
        nb::arg("lyt"), nb::arg("spec"), nb::kw_only(), nb::arg("timeout") = is_operational_options{}.timeout,
        nb::arg("base")       = is_operational_options{}.sim_params.base,
        nb::arg("mu_minus")   = is_operational_options{}.sim_params.mu_minus,
        nb::arg("epsilon_r")  = is_operational_options{}.sim_params.epsilon_r,
        nb::arg("lambda_tf")  = is_operational_options{}.sim_params.lambda_tf,
        nb::arg("sim_engine") = is_operational_options{}.sim_engine,
        nb::arg("threshold_bdl_interdistance") =
            is_operational_options{}.input_bdl_iterator_params.bdl_wire_params.threshold_bdl_interdistance,
        nb::arg("minimum_distance") =
            is_operational_options{}.input_bdl_iterator_params.bdl_wire_params.bdl_pairs_params.minimum_distance,
        nb::arg("maximum_distance") =
            is_operational_options{}.input_bdl_iterator_params.bdl_wire_params.bdl_pairs_params.maximum_distance,
        nb::arg("input_bdl_config")              = is_operational_options{}.input_bdl_iterator_params.input_bdl_config,
        nb::arg("op_condition")                  = is_operational_options{}.op_condition,
        nb::arg("op_condition_positive_charges") = is_operational_options{}.op_condition_positive_charges,
        nb::arg("strategy_to_analyze_operational_status") =
            is_operational_options{}.strategy_to_analyze_operational_status,
        R"doc(Find the input patterns that produce the specified outputs.

Args:
    lyt: SiDB gate layout to check.
    spec: One truth table per output, all with the same number of inputs.
    timeout: Total time budget in milliseconds. The default is unlimited and zero expires immediately.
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
    op_condition_positive_charges: Select whether to reject possible positive charges.
    strategy_to_analyze_operational_status: Ignored when listing individual input
        patterns. This check always uses simulation.

Returns:
    A set of zero-based pattern indices for which the gate operates correctly.

Raises:
    ValueError: If spec is empty or has inconsistent input counts, physical parameters
        are invalid, distance bounds are NaN or reversed, or ClusterComplete has
        a finite budget. QuickSim rejects charged defects and requires base 2
        for operational simulation.
    IndexError: If a site has an invalid lattice basis index.
    TimeoutError: If the total time budget expires.)doc");
    m.def(
        "operational_input_patterns",
        [](const layout& lyt, const std::vector<kitty::dynamic_truth_table>& spec, const wires& in, const wires& out,
           const decltype(is_operational_options{}.timeout)                                    timeout,
           const decltype(is_operational_options{}.sim_params.base)                            base,
           const decltype(is_operational_options{}.sim_params.mu_minus)                        mu_minus,
           const decltype(is_operational_options{}.sim_params.epsilon_r)                       epsilon_r,
           const decltype(is_operational_options{}.sim_params.lambda_tf)                       lambda_tf,
           const decltype(is_operational_options{}.sim_engine)                                 sim_engine,
           const decltype(is_operational_options{}
                              .input_bdl_iterator_params.bdl_wire_params.bdl_pairs_params
                              .minimum_distance)                                               minimum_distance,
           const decltype(is_operational_options{}
                              .input_bdl_iterator_params.bdl_wire_params.bdl_pairs_params
                              .maximum_distance)                                               maximum_distance,
           const decltype(is_operational_options{}.input_bdl_iterator_params.input_bdl_config) input_bdl_config,
           const decltype(is_operational_options{}.op_condition)                               op_condition,
           const decltype(is_operational_options{}.op_condition_positive_charges) op_condition_positive_charges,
           const decltype(is_operational_options{}
                              .strategy_to_analyze_operational_status) strategy_to_analyze_operational_status,
           const std::optional<layout>&                                canvas_lyt)
        {
            const auto params = make_operational_parameters(
                timeout, base, mu_minus, epsilon_r, lambda_tf, sim_engine,
                is_operational_options{}.input_bdl_iterator_params.bdl_wire_params.threshold_bdl_interdistance,
                minimum_distance, maximum_distance, input_bdl_config, op_condition,
                strategy_to_analyze_operational_status, op_condition_positive_charges);

            const nb::gil_scoped_release release{};
            return fiction::sidb::simulation::logic::operational_input_patterns(lyt, spec, params, in, out, canvas_lyt);
        },
        nb::arg("lyt"), nb::arg("spec"), nb::arg("input_bdl_wire"), nb::arg("output_bdl_wire"), nb::kw_only(),
        nb::arg("timeout")    = is_operational_options{}.timeout,
        nb::arg("base")       = is_operational_options{}.sim_params.base,
        nb::arg("mu_minus")   = is_operational_options{}.sim_params.mu_minus,
        nb::arg("epsilon_r")  = is_operational_options{}.sim_params.epsilon_r,
        nb::arg("lambda_tf")  = is_operational_options{}.sim_params.lambda_tf,
        nb::arg("sim_engine") = is_operational_options{}.sim_engine,
        nb::arg("minimum_distance") =
            is_operational_options{}.input_bdl_iterator_params.bdl_wire_params.bdl_pairs_params.minimum_distance,
        nb::arg("maximum_distance") =
            is_operational_options{}.input_bdl_iterator_params.bdl_wire_params.bdl_pairs_params.maximum_distance,
        nb::arg("input_bdl_config")              = is_operational_options{}.input_bdl_iterator_params.input_bdl_config,
        nb::arg("op_condition")                  = is_operational_options{}.op_condition,
        nb::arg("op_condition_positive_charges") = is_operational_options{}.op_condition_positive_charges,
        nb::arg("strategy_to_analyze_operational_status") =
            is_operational_options{}.strategy_to_analyze_operational_status,
        nb::arg("canvas_lyt") = std::nullopt,
        R"doc(Find the operational input patterns using precomputed BDL wires.

Args:
    lyt: SiDB gate layout to check.
    spec: One truth table per output, all with the same number of inputs.
    input_bdl_wire: Sequence of input wires in input bit order.
    output_bdl_wire: Sequence of output wires in truth table order.
    timeout: Total time budget in milliseconds. The default is unlimited and zero expires immediately.
    base: Number of charge states. Use 2 for negative and neutral, or 3 to include positive charges.
    mu_minus: Finite neutral-to-negative transition energy in eV.
    epsilon_r: Positive, finite relative permittivity (dimensionless).
    lambda_tf: Positive Thomas-Fermi screening length in nm. Use math.inf to disable screening.
    sim_engine: SiDB simulation engine. ClusterComplete requires an unlimited budget.
    minimum_distance: Lower bound in nm on the SiDB separation within a BDL pair.
    maximum_distance: Upper bound in nm on the SiDB separation within a BDL pair.
    input_bdl_config: Encode input bits by perturber presence or distance.
    op_condition: Whether to tolerate or reject kinks along BDL wires.
    op_condition_positive_charges: Select whether to reject possible positive charges.
    strategy_to_analyze_operational_status: Ignored when listing individual input
        patterns. This check always uses simulation.
    canvas_lyt: Optional filtering canvas. This check does not apply filters.

Returns:
    A set of zero-based pattern indices for which the gate operates correctly.

Raises:
    ValueError: If spec is empty or has inconsistent input counts, physical parameters
        are invalid, distance bounds are NaN or reversed, or ClusterComplete has
        a finite budget. QuickSim rejects charged defects and requires base 2
        for operational simulation.
    IndexError: If a site has an invalid lattice basis index.
    TimeoutError: If the total time budget expires.)doc");
    m.def(
        "kink_induced_non_operational_input_patterns",
        [](const layout& lyt, const std::vector<kitty::dynamic_truth_table>& spec,
           const decltype(is_operational_options{}.timeout)              timeout,
           const decltype(is_operational_options{}.sim_params.base)      base,
           const decltype(is_operational_options{}.sim_params.mu_minus)  mu_minus,
           const decltype(is_operational_options{}.sim_params.epsilon_r) epsilon_r,
           const decltype(is_operational_options{}.sim_params.lambda_tf) lambda_tf,
           const decltype(is_operational_options{}.sim_engine)           sim_engine,
           const decltype(is_operational_options{}
                              .input_bdl_iterator_params.bdl_wire_params
                              .threshold_bdl_interdistance)              threshold_bdl_interdistance,
           const decltype(is_operational_options{}
                              .input_bdl_iterator_params.bdl_wire_params.bdl_pairs_params
                              .minimum_distance)                         minimum_distance,
           const decltype(is_operational_options{}
                              .input_bdl_iterator_params.bdl_wire_params.bdl_pairs_params
                              .maximum_distance)                         maximum_distance,
           const decltype(is_operational_options{}.input_bdl_iterator_params.input_bdl_config) input_bdl_config,
           const decltype(is_operational_options{}.op_condition)                               op_condition,
           const decltype(is_operational_options{}.op_condition_positive_charges) op_condition_positive_charges,
           const decltype(is_operational_options{}
                              .strategy_to_analyze_operational_status) strategy_to_analyze_operational_status)
        {
            const auto params = make_operational_parameters(
                timeout, base, mu_minus, epsilon_r, lambda_tf, sim_engine, threshold_bdl_interdistance,
                minimum_distance, maximum_distance, input_bdl_config, op_condition,
                strategy_to_analyze_operational_status, op_condition_positive_charges);

            const nb::gil_scoped_release release{};
            return fiction::sidb::simulation::logic::kink_induced_non_operational_input_patterns(lyt, spec, params);
        },
        nb::arg("lyt"), nb::arg("spec"), nb::kw_only(), nb::arg("timeout") = is_operational_options{}.timeout,
        nb::arg("base")       = is_operational_options{}.sim_params.base,
        nb::arg("mu_minus")   = is_operational_options{}.sim_params.mu_minus,
        nb::arg("epsilon_r")  = is_operational_options{}.sim_params.epsilon_r,
        nb::arg("lambda_tf")  = is_operational_options{}.sim_params.lambda_tf,
        nb::arg("sim_engine") = is_operational_options{}.sim_engine,
        nb::arg("threshold_bdl_interdistance") =
            is_operational_options{}.input_bdl_iterator_params.bdl_wire_params.threshold_bdl_interdistance,
        nb::arg("minimum_distance") =
            is_operational_options{}.input_bdl_iterator_params.bdl_wire_params.bdl_pairs_params.minimum_distance,
        nb::arg("maximum_distance") =
            is_operational_options{}.input_bdl_iterator_params.bdl_wire_params.bdl_pairs_params.maximum_distance,
        nb::arg("input_bdl_config")              = is_operational_options{}.input_bdl_iterator_params.input_bdl_config,
        nb::arg("op_condition")                  = is_operational_options{}.op_condition,
        nb::arg("op_condition_positive_charges") = is_operational_options{}.op_condition_positive_charges,
        nb::arg("strategy_to_analyze_operational_status") =
            is_operational_options{}.strategy_to_analyze_operational_status,
        R"doc(Identify input patterns that fail because of wire kinks.

Args:
    lyt: SiDB gate layout to check.
    spec: One truth table per output, all with the same number of inputs.
    timeout: Total time budget in milliseconds. The default is unlimited and zero expires immediately.
    base: Number of charge states. Use 2 for negative and neutral, or 3 to include positive charges.
    mu_minus: Finite neutral-to-negative transition energy in eV.
    epsilon_r: Positive, finite relative permittivity (dimensionless).
    lambda_tf: Positive Thomas-Fermi screening length in nm. Use math.inf to disable screening.
    sim_engine: SiDB simulation engine. ClusterComplete requires an unlimited budget.
    threshold_bdl_interdistance: Adjacent BDL pairs must be closer than this distance in nm.
    minimum_distance: Lower bound in nm on the SiDB separation within a BDL pair.
    maximum_distance: Upper bound in nm on the SiDB separation within a BDL pair.
    input_bdl_config: Encode input bits by perturber presence or distance.
    op_condition: Ignored for this check, which always rejects kinks.
    op_condition_positive_charges: Select whether to reject possible positive charges.
    strategy_to_analyze_operational_status: Ignored when listing individual input
        patterns. This check always uses simulation.

Returns:
    A set of zero-based input indices for which a wire kink causes failure.

Raises:
    ValueError: If spec is empty or has inconsistent input counts, physical parameters
        are invalid, distance bounds are NaN or reversed, or ClusterComplete has
        a finite budget. QuickSim rejects charged defects and requires base 2
        for operational simulation.
    IndexError: If a site has an invalid lattice basis index.
    TimeoutError: If the total time budget expires.)doc");
    m.def(
        "kink_induced_non_operational_input_patterns",
        [](const layout& lyt, const std::vector<kitty::dynamic_truth_table>& spec, const wires& in, const wires& out,
           const decltype(is_operational_options{}.timeout)                                    timeout,
           const decltype(is_operational_options{}.sim_params.base)                            base,
           const decltype(is_operational_options{}.sim_params.mu_minus)                        mu_minus,
           const decltype(is_operational_options{}.sim_params.epsilon_r)                       epsilon_r,
           const decltype(is_operational_options{}.sim_params.lambda_tf)                       lambda_tf,
           const decltype(is_operational_options{}.sim_engine)                                 sim_engine,
           const decltype(is_operational_options{}
                              .input_bdl_iterator_params.bdl_wire_params.bdl_pairs_params
                              .minimum_distance)                                               minimum_distance,
           const decltype(is_operational_options{}
                              .input_bdl_iterator_params.bdl_wire_params.bdl_pairs_params
                              .maximum_distance)                                               maximum_distance,
           const decltype(is_operational_options{}.input_bdl_iterator_params.input_bdl_config) input_bdl_config,
           const decltype(is_operational_options{}.op_condition)                               op_condition,
           const decltype(is_operational_options{}.op_condition_positive_charges) op_condition_positive_charges,
           const decltype(is_operational_options{}
                              .strategy_to_analyze_operational_status) strategy_to_analyze_operational_status,
           const std::optional<layout>&                                canvas_lyt)
        {
            const auto params = make_operational_parameters(
                timeout, base, mu_minus, epsilon_r, lambda_tf, sim_engine,
                is_operational_options{}.input_bdl_iterator_params.bdl_wire_params.threshold_bdl_interdistance,
                minimum_distance, maximum_distance, input_bdl_config, op_condition,
                strategy_to_analyze_operational_status, op_condition_positive_charges);

            const nb::gil_scoped_release release{};
            return fiction::sidb::simulation::logic::kink_induced_non_operational_input_patterns(lyt, spec, params, in,
                                                                                                 out, canvas_lyt);
        },
        nb::arg("lyt"), nb::arg("spec"), nb::arg("input_bdl_wire"), nb::arg("output_bdl_wire"), nb::kw_only(),
        nb::arg("timeout")    = is_operational_options{}.timeout,
        nb::arg("base")       = is_operational_options{}.sim_params.base,
        nb::arg("mu_minus")   = is_operational_options{}.sim_params.mu_minus,
        nb::arg("epsilon_r")  = is_operational_options{}.sim_params.epsilon_r,
        nb::arg("lambda_tf")  = is_operational_options{}.sim_params.lambda_tf,
        nb::arg("sim_engine") = is_operational_options{}.sim_engine,
        nb::arg("minimum_distance") =
            is_operational_options{}.input_bdl_iterator_params.bdl_wire_params.bdl_pairs_params.minimum_distance,
        nb::arg("maximum_distance") =
            is_operational_options{}.input_bdl_iterator_params.bdl_wire_params.bdl_pairs_params.maximum_distance,
        nb::arg("input_bdl_config")              = is_operational_options{}.input_bdl_iterator_params.input_bdl_config,
        nb::arg("op_condition")                  = is_operational_options{}.op_condition,
        nb::arg("op_condition_positive_charges") = is_operational_options{}.op_condition_positive_charges,
        nb::arg("strategy_to_analyze_operational_status") =
            is_operational_options{}.strategy_to_analyze_operational_status,
        nb::arg("canvas_lyt") = std::nullopt,
        R"doc(Identify input patterns that fail because of kinks on the supplied wires.

Args:
    lyt: SiDB gate layout to check.
    spec: One truth table per output, all with the same number of inputs.
    input_bdl_wire: Sequence of input wires in input bit order.
    output_bdl_wire: Sequence of output wires in truth table order.
    timeout: Total time budget in milliseconds. The default is unlimited and zero expires immediately.
    base: Number of charge states. Use 2 for negative and neutral, or 3 to include positive charges.
    mu_minus: Finite neutral-to-negative transition energy in eV.
    epsilon_r: Positive, finite relative permittivity (dimensionless).
    lambda_tf: Positive Thomas-Fermi screening length in nm. Use math.inf to disable screening.
    sim_engine: SiDB simulation engine. ClusterComplete requires an unlimited budget.
    minimum_distance: Lower bound in nm on the SiDB separation within a BDL pair.
    maximum_distance: Upper bound in nm on the SiDB separation within a BDL pair.
    input_bdl_config: Encode input bits by perturber presence or distance.
    op_condition: Ignored for this check, which always rejects kinks.
    op_condition_positive_charges: Select whether to reject possible positive charges.
    strategy_to_analyze_operational_status: Ignored when listing individual input
        patterns. This check always uses simulation.
    canvas_lyt: Optional filtering canvas. This check does not apply filters.

Returns:
    A set of zero-based input indices for which a wire kink causes failure.

Raises:
    ValueError: If spec is empty or has inconsistent input counts, physical parameters
        are invalid, distance bounds are NaN or reversed, or ClusterComplete has
        a finite budget. QuickSim rejects charged defects and requires base 2
        for operational simulation.
    IndexError: If a site has an invalid lattice basis index.
    TimeoutError: If the total time budget expires.)doc");
    m.def(
        "is_kink_induced_non_operational",
        [](const layout& lyt, const std::vector<kitty::dynamic_truth_table>& spec,
           const decltype(is_operational_options{}.timeout)              timeout,
           const decltype(is_operational_options{}.sim_params.base)      base,
           const decltype(is_operational_options{}.sim_params.mu_minus)  mu_minus,
           const decltype(is_operational_options{}.sim_params.epsilon_r) epsilon_r,
           const decltype(is_operational_options{}.sim_params.lambda_tf) lambda_tf,
           const decltype(is_operational_options{}.sim_engine)           sim_engine,
           const decltype(is_operational_options{}
                              .input_bdl_iterator_params.bdl_wire_params
                              .threshold_bdl_interdistance)              threshold_bdl_interdistance,
           const decltype(is_operational_options{}
                              .input_bdl_iterator_params.bdl_wire_params.bdl_pairs_params
                              .minimum_distance)                         minimum_distance,
           const decltype(is_operational_options{}
                              .input_bdl_iterator_params.bdl_wire_params.bdl_pairs_params
                              .maximum_distance)                         maximum_distance,
           const decltype(is_operational_options{}.input_bdl_iterator_params.input_bdl_config) input_bdl_config,
           const decltype(is_operational_options{}.op_condition)                               op_condition,
           const decltype(is_operational_options{}.op_condition_positive_charges) op_condition_positive_charges,
           const decltype(is_operational_options{}
                              .strategy_to_analyze_operational_status) strategy_to_analyze_operational_status)
        {
            const auto params = make_operational_parameters(
                timeout, base, mu_minus, epsilon_r, lambda_tf, sim_engine, threshold_bdl_interdistance,
                minimum_distance, maximum_distance, input_bdl_config, op_condition,
                strategy_to_analyze_operational_status, op_condition_positive_charges);

            const nb::gil_scoped_release release{};
            return fiction::sidb::simulation::logic::is_kink_induced_non_operational(lyt, spec, params);
        },
        nb::arg("lyt"), nb::arg("spec"), nb::kw_only(), nb::arg("timeout") = is_operational_options{}.timeout,
        nb::arg("base")       = is_operational_options{}.sim_params.base,
        nb::arg("mu_minus")   = is_operational_options{}.sim_params.mu_minus,
        nb::arg("epsilon_r")  = is_operational_options{}.sim_params.epsilon_r,
        nb::arg("lambda_tf")  = is_operational_options{}.sim_params.lambda_tf,
        nb::arg("sim_engine") = is_operational_options{}.sim_engine,
        nb::arg("threshold_bdl_interdistance") =
            is_operational_options{}.input_bdl_iterator_params.bdl_wire_params.threshold_bdl_interdistance,
        nb::arg("minimum_distance") =
            is_operational_options{}.input_bdl_iterator_params.bdl_wire_params.bdl_pairs_params.minimum_distance,
        nb::arg("maximum_distance") =
            is_operational_options{}.input_bdl_iterator_params.bdl_wire_params.bdl_pairs_params.maximum_distance,
        nb::arg("input_bdl_config")              = is_operational_options{}.input_bdl_iterator_params.input_bdl_config,
        nb::arg("op_condition")                  = is_operational_options{}.op_condition,
        nb::arg("op_condition_positive_charges") = is_operational_options{}.op_condition_positive_charges,
        nb::arg("strategy_to_analyze_operational_status") =
            is_operational_options{}.strategy_to_analyze_operational_status,
        R"doc(Check whether a wire kink causes the gate to fail.

Args:
    lyt: SiDB gate layout to check.
    spec: One truth table per output, all with the same number of inputs.
    timeout: Total time budget in milliseconds. The default is unlimited and zero expires immediately.
    base: Number of charge states. Use 2 for negative and neutral, or 3 to include positive charges.
    mu_minus: Finite neutral-to-negative transition energy in eV.
    epsilon_r: Positive, finite relative permittivity (dimensionless).
    lambda_tf: Positive Thomas-Fermi screening length in nm. Use math.inf to disable screening.
    sim_engine: SiDB simulation engine. ClusterComplete requires an unlimited budget.
    threshold_bdl_interdistance: Adjacent BDL pairs must be closer than this distance in nm.
    minimum_distance: Lower bound in nm on the SiDB separation within a BDL pair.
    maximum_distance: Upper bound in nm on the SiDB separation within a BDL pair.
    input_bdl_config: Encode input bits by perturber presence or distance.
    op_condition: Ignored for this check, which always rejects kinks.
    op_condition_positive_charges: Select whether to reject possible positive charges.
    strategy_to_analyze_operational_status: How to combine filtering and simulation.

Returns:
    True if the operational check reports a kink as the reason for failure, otherwise False.

Raises:
    ValueError: If spec is empty or has inconsistent input counts, physical parameters
        are invalid, distance bounds are NaN or reversed, or ClusterComplete has
        a finite budget. QuickSim rejects charged defects and requires base 2
        for operational simulation.
    IndexError: If a site has an invalid lattice basis index.
    TimeoutError: If the total time budget expires.)doc");
    m.def(
        "is_kink_induced_non_operational",
        [](const layout& lyt, const std::vector<kitty::dynamic_truth_table>& spec, const wires& in, const wires& out,
           const decltype(is_operational_options{}.timeout)                                    timeout,
           const decltype(is_operational_options{}.sim_params.base)                            base,
           const decltype(is_operational_options{}.sim_params.mu_minus)                        mu_minus,
           const decltype(is_operational_options{}.sim_params.epsilon_r)                       epsilon_r,
           const decltype(is_operational_options{}.sim_params.lambda_tf)                       lambda_tf,
           const decltype(is_operational_options{}.sim_engine)                                 sim_engine,
           const decltype(is_operational_options{}
                              .input_bdl_iterator_params.bdl_wire_params.bdl_pairs_params
                              .minimum_distance)                                               minimum_distance,
           const decltype(is_operational_options{}
                              .input_bdl_iterator_params.bdl_wire_params.bdl_pairs_params
                              .maximum_distance)                                               maximum_distance,
           const decltype(is_operational_options{}.input_bdl_iterator_params.input_bdl_config) input_bdl_config,
           const decltype(is_operational_options{}.op_condition)                               op_condition,
           const decltype(is_operational_options{}.op_condition_positive_charges) op_condition_positive_charges,
           const decltype(is_operational_options{}
                              .strategy_to_analyze_operational_status) strategy_to_analyze_operational_status,
           const std::optional<layout>&                                canvas_lyt)
        {
            const auto params = make_operational_parameters(
                timeout, base, mu_minus, epsilon_r, lambda_tf, sim_engine,
                is_operational_options{}.input_bdl_iterator_params.bdl_wire_params.threshold_bdl_interdistance,
                minimum_distance, maximum_distance, input_bdl_config, op_condition,
                strategy_to_analyze_operational_status, op_condition_positive_charges);

            const nb::gil_scoped_release release{};
            return fiction::sidb::simulation::logic::is_kink_induced_non_operational(lyt, spec, params, in, out,
                                                                                     canvas_lyt);
        },
        nb::arg("lyt"), nb::arg("spec"), nb::arg("input_bdl_wire"), nb::arg("output_bdl_wire"), nb::kw_only(),
        nb::arg("timeout")    = is_operational_options{}.timeout,
        nb::arg("base")       = is_operational_options{}.sim_params.base,
        nb::arg("mu_minus")   = is_operational_options{}.sim_params.mu_minus,
        nb::arg("epsilon_r")  = is_operational_options{}.sim_params.epsilon_r,
        nb::arg("lambda_tf")  = is_operational_options{}.sim_params.lambda_tf,
        nb::arg("sim_engine") = is_operational_options{}.sim_engine,
        nb::arg("minimum_distance") =
            is_operational_options{}.input_bdl_iterator_params.bdl_wire_params.bdl_pairs_params.minimum_distance,
        nb::arg("maximum_distance") =
            is_operational_options{}.input_bdl_iterator_params.bdl_wire_params.bdl_pairs_params.maximum_distance,
        nb::arg("input_bdl_config")              = is_operational_options{}.input_bdl_iterator_params.input_bdl_config,
        nb::arg("op_condition")                  = is_operational_options{}.op_condition,
        nb::arg("op_condition_positive_charges") = is_operational_options{}.op_condition_positive_charges,
        nb::arg("strategy_to_analyze_operational_status") =
            is_operational_options{}.strategy_to_analyze_operational_status,
        nb::arg("canvas_lyt") = std::nullopt, R"doc(Check whether a kink on the supplied wires causes the gate to fail.

Args:
    lyt: SiDB gate layout to check.
    spec: One truth table per output, all with the same number of inputs.
    input_bdl_wire: Sequence of input wires in input bit order.
    output_bdl_wire: Sequence of output wires in truth table order.
    timeout: Total time budget in milliseconds. The default is unlimited and zero expires immediately.
    base: Number of charge states. Use 2 for negative and neutral, or 3 to include positive charges.
    mu_minus: Finite neutral-to-negative transition energy in eV.
    epsilon_r: Positive, finite relative permittivity (dimensionless).
    lambda_tf: Positive Thomas-Fermi screening length in nm. Use math.inf to disable screening.
    sim_engine: SiDB simulation engine. ClusterComplete requires an unlimited budget.
    minimum_distance: Lower bound in nm on the SiDB separation within a BDL pair.
    maximum_distance: Upper bound in nm on the SiDB separation within a BDL pair.
    input_bdl_config: Encode input bits by perturber presence or distance.
    op_condition: Ignored for this check, which always rejects kinks.
    op_condition_positive_charges: Select whether to reject possible positive charges.
    strategy_to_analyze_operational_status: How to combine filtering and simulation.
    canvas_lyt: Optional layout of the logic sites to use for filtering.

Returns:
    True if the operational check reports a kink as the reason for failure, otherwise False.

Raises:
    ValueError: If spec is empty or has inconsistent input counts, physical parameters
        are invalid, distance bounds are NaN or reversed, or ClusterComplete has
        a finite budget. QuickSim rejects charged defects and requires base 2
        for operational simulation.
        Filtering with kink rejection also fails if a canvas site is absent from the layout.
    IndexError: If a site has an invalid lattice basis index.
    TimeoutError: If the total time budget expires.)doc");
}

}  // namespace detail

/**
 * @brief Binds is operational helpers.
 * @param m Python module.
 */
void register_is_operational(nb::module_& m)
{
    nb::enum_<fiction::sidb::simulation::logic::operational_status>(m, "operational_status",
                                                                    R"doc(Outcome of an operational check.)doc")
        .value("OPERATIONAL", fiction::sidb::simulation::logic::operational_status::OPERATIONAL,
               R"doc(The gate passes the selected check for every input.)doc")
        .value("NON_OPERATIONAL", fiction::sidb::simulation::logic::operational_status::NON_OPERATIONAL,
               R"doc(The gate fails the selected check.)doc");

    nb::enum_<is_operational_options::operational_condition>(m, "operational_condition",
                                                             R"doc(How wire kinks affect the operational check.)doc")
        .value("TOLERATE_KINKS", is_operational_options::operational_condition::TOLERATE_KINKS,
               R"doc(Accept correct outputs even if a wire contains a kink.)doc")
        .value("REJECT_KINKS", is_operational_options::operational_condition::REJECT_KINKS,
               R"doc(Reject a configuration with a kink even if its outputs are correct.)doc");

    nb::enum_<is_operational_options::operational_analysis_strategy>(
        m, "operational_analysis_strategy", R"doc(How to decide whether an SiDB gate is operational.)doc")
        .value("SIMULATION_ONLY", is_operational_options::operational_analysis_strategy::SIMULATION_ONLY,
               R"doc(Check the gate by physical simulation without preliminary filtering.)doc")
        .value("FILTER_ONLY", is_operational_options::operational_analysis_strategy::FILTER_ONLY,
               R"doc(Approximate operation by accepting any layout that passes the filters.

Filtering requires kink rejection and logic sites. Otherwise, is_operational
falls back to simulation. A domain sweep using only filters is called an
operational domain sketch. It can classify a non-operational gate as operational.)doc")
        .value("FILTER_THEN_SIMULATION", is_operational_options::operational_analysis_strategy::FILTER_THEN_SIMULATION,
               R"doc(Filter out failing layouts when possible and simulate the remaining candidates.

Filtering only saves work when the check rejects kinks and the layout
has logic sites to filter.)doc");

    using positive_charges = is_operational_options::operational_condition_positive_charges;
    nb::enum_<positive_charges>(m, "operational_condition_positive_charges", "Policy for possible positive charges.")
        .value("DEFAULT", positive_charges::DEFAULT,
               "Reject possible positive charges in base 2 and simulate them in base 3.")
        .value("REJECT_POSITIVE_CHARGES", positive_charges::REJECT_POSITIVE_CHARGES,
               "Reject possible positive charges.")
        .value("TOLERATE_POSITIVE_CHARGES", positive_charges::TOLERATE_POSITIVE_CHARGES,
               "Skip the positive-charge precheck. A base-2 verdict covers negative and neutral charges only. "
               "Use base 3 with a compatible engine to include positive charge states.");

    detail::register_is_operational_functions(m);
}

}  // namespace pyfiction
