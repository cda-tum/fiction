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
 * @brief Python bindings for SiDB circuit design from hexagonal gate-level layouts.
 * @author Simon Hofmann (simon1hofmann)
 */

#include "pyfiction/operational_parameters.hpp"

#include <fiction/layouts/gate_layout.hpp>
#include <fiction/layouts/layout_base.hpp>
#include <fiction/technology/fcn/cell_ports.hpp>
#include <fiction/technology/fcn/gate_library.hpp>
#include <fiction/technology/sidb/generators/on_the_fly_circuit_design.hpp>
#include <fiction/technology/sidb/on_the_fly_gate_library.hpp>

#include <fmt/format.h>

#include <stdexcept>

#include <nanobind/nanobind.h>
#include <nanobind/stl/function.h>     // NOLINT(misc-include-cleaner): converts progress callbacks
#include <nanobind/stl/optional.h>     // NOLINT(misc-include-cleaner): enables keyword options
#include <nanobind/stl/pair.h>         // NOLINT(misc-include-cleaner): converts gate-design canvas endpoints
#include <nanobind/stl/string_view.h>  // NOLINT(misc-include-cleaner): converts callback task names

/**
 * @brief Namespace alias for nanobind.
 */
namespace nb = nanobind;

namespace pyfiction
{

/** @brief Native options constructed for each Python call. */
using on_the_fly_circuit_design_options = fiction::sidb::generators::on_the_fly_circuit_design_params;

/**
 * @brief Registers SiDB circuit design and its gate-library parameters.
 *
 * @param m Python module.
 */
void register_on_the_fly_circuit_design(nb::module_& m)
{
    /**
     * Parameters for the individual SiDB gate designs.
     */
    using library_params = fiction::sidb::on_the_fly_gate_library_params;
    /**
     * Choice between predefined and synthesized complex gates.
     */
    using complex_policy = library_params::complex_gate_design_policy;
    nb::enum_<complex_policy>(m, "sidb_complex_gate_design_policy",
                              R"doc(How to implement wire crossings and double wires.)doc")
        .value("USING_PREDEFINED", complex_policy::USING_PREDEFINED,
               R"doc(Reuse predefined layouts for complex gates when possible.)doc")
        .value("DESIGN_ON_THE_FLY", complex_policy::DESIGN_ON_THE_FLY,
               R"doc(Synthesize complex gates while mapping the circuit.)doc");

    m.def(
        "on_the_fly_sidb_circuit_design",
        [](const fiction::layouts::hexagonal_gate_layout&              layout,
           const decltype(on_the_fly_circuit_design_options{}.timeout) timeout,
           const decltype(operational_options{}.timeout)               design_gate_timeout,
           const decltype(operational_options{}.sim_params.base)       base,
           const decltype(operational_options{}.sim_params.mu_minus)   mu_minus,
           const decltype(operational_options{}.sim_params.epsilon_r)  epsilon_r,
           const decltype(operational_options{}.sim_params.lambda_tf)  lambda_tf,
           const decltype(operational_options{}.sim_engine)            sim_engine,
           const decltype(operational_options{}.input_bdl_iterator_params.bdl_wire_params.threshold_bdl_interdistance)
                                                                                            threshold_bdl_interdistance,
           const decltype(operational_options{}
                              .input_bdl_iterator_params.bdl_wire_params.bdl_pairs_params
                              .minimum_distance)                                            minimum_distance,
           const decltype(operational_options{}
                              .input_bdl_iterator_params.bdl_wire_params.bdl_pairs_params
                              .maximum_distance)                                            maximum_distance,
           const decltype(operational_options{}.input_bdl_iterator_params.input_bdl_config) input_bdl_config,
           const decltype(operational_options{}.op_condition)                               op_condition,
           const decltype(operational_options{}
                              .strategy_to_analyze_operational_status) strategy_to_analyze_operational_status,
           const decltype(on_the_fly_circuit_design_options{}
                              .sidb_on_the_fly_gate_library_parameters.design_gate_params.design_mode) design_mode,
           const decltype(on_the_fly_circuit_design_options{}
                              .sidb_on_the_fly_gate_library_parameters.design_gate_params.canvas)      canvas,
           const decltype(on_the_fly_circuit_design_options{}
                              .sidb_on_the_fly_gate_library_parameters.design_gate_params
                              .number_of_canvas_sidbs)         number_of_canvas_sidbs,
           const decltype(on_the_fly_circuit_design_options{}
                              .sidb_on_the_fly_gate_library_parameters.design_gate_params
                              .maximal_random_design_attempts) maximal_random_design_attempts,
           const decltype(on_the_fly_circuit_design_options{}
                              .sidb_on_the_fly_gate_library_parameters.design_gate_params
                              .termination_cond)               termination_cond,
           const decltype(on_the_fly_circuit_design_options{}
                              .sidb_on_the_fly_gate_library_parameters.design_gate_params.on_progress)& on_progress,
           const decltype(on_the_fly_circuit_design_options{}
                              .sidb_on_the_fly_gate_library_parameters
                              .canvas_sidb_complex_gates) canvas_sidb_complex_gates,
           const decltype(on_the_fly_circuit_design_options{}
                              .sidb_on_the_fly_gate_library_parameters
                              .using_predefined_crossing_and_double_wire_if_possible)
                                                                 using_predefined_crossing_and_double_wire_if_possible,
           const decltype(on_the_fly_circuit_design_options{}
                              .sidb_on_the_fly_gate_library_parameters
                              .influence_radius_charged_defects) influence_radius_charged_defects)
        {
            const on_the_fly_circuit_design_options params{
                .sidb_on_the_fly_gate_library_parameters =
                    {.design_gate_params = {.operational_params = make_operational_parameters(
                                                design_gate_timeout, base, mu_minus, epsilon_r, lambda_tf, sim_engine,
                                                threshold_bdl_interdistance, minimum_distance, maximum_distance,
                                                input_bdl_config, op_condition, strategy_to_analyze_operational_status),
                                            .design_mode                    = design_mode,
                                            .canvas                         = canvas,
                                            .number_of_canvas_sidbs         = number_of_canvas_sidbs,
                                            .maximal_random_design_attempts = maximal_random_design_attempts,
                                            .termination_cond               = termination_cond,
                                            .on_progress                    = on_progress},
                     .canvas_sidb_complex_gates = canvas_sidb_complex_gates,
                     .using_predefined_crossing_and_double_wire_if_possible =
                         using_predefined_crossing_and_double_wire_if_possible,
                     .influence_radius_charged_defects = influence_radius_charged_defects},
                .timeout = timeout};

            // Own the layout before releasing the GIL so Python edits cannot race the design.
            const auto                   snapshot = layout.clone();
            const nb::gil_scoped_release release{};

            try
            {
                return fiction::sidb::generators::on_the_fly_circuit_design(snapshot, params);
            }
            catch (
                const fiction::fcn::unsupported_gate_type_exception<fiction::layouts::layout_base::coordinate>& error)
            {
                throw std::invalid_argument{fmt::format("Unsupported gate type at tile {}", error.where())};
            }
            catch (const fiction::fcn::unsupported_gate_orientation_exception<fiction::layouts::layout_base::coordinate,
                                                                              fiction::fcn::port_direction>& error)
            {
                throw std::invalid_argument{fmt::format("Unsupported gate orientation at tile {}", error.where())};
            }
        },
        nb::arg("layout"), nb::kw_only(), nb::arg("timeout") = on_the_fly_circuit_design_options{}.timeout,
        nb::arg("design_gate_timeout") =
            on_the_fly_circuit_design_options{}
                .sidb_on_the_fly_gate_library_parameters.design_gate_params.operational_params.timeout,
        nb::arg("base") =
            on_the_fly_circuit_design_options{}
                .sidb_on_the_fly_gate_library_parameters.design_gate_params.operational_params.sim_params.base,
        nb::arg("mu_minus") =
            on_the_fly_circuit_design_options{}
                .sidb_on_the_fly_gate_library_parameters.design_gate_params.operational_params.sim_params.mu_minus,
        nb::arg("epsilon_r") =
            on_the_fly_circuit_design_options{}
                .sidb_on_the_fly_gate_library_parameters.design_gate_params.operational_params.sim_params.epsilon_r,
        nb::arg("lambda_tf") =
            on_the_fly_circuit_design_options{}
                .sidb_on_the_fly_gate_library_parameters.design_gate_params.operational_params.sim_params.lambda_tf,
        nb::arg("sim_engine") =
            on_the_fly_circuit_design_options{}
                .sidb_on_the_fly_gate_library_parameters.design_gate_params.operational_params.sim_engine,
        nb::arg("threshold_bdl_interdistance") =
            on_the_fly_circuit_design_options{}
                .sidb_on_the_fly_gate_library_parameters.design_gate_params.operational_params.input_bdl_iterator_params
                .bdl_wire_params.threshold_bdl_interdistance,
        nb::arg("minimum_distance") = on_the_fly_circuit_design_options{}
                                          .sidb_on_the_fly_gate_library_parameters.design_gate_params.operational_params
                                          .input_bdl_iterator_params.bdl_wire_params.bdl_pairs_params.minimum_distance,
        nb::arg("maximum_distance") = on_the_fly_circuit_design_options{}
                                          .sidb_on_the_fly_gate_library_parameters.design_gate_params.operational_params
                                          .input_bdl_iterator_params.bdl_wire_params.bdl_pairs_params.maximum_distance,
        nb::arg("input_bdl_config") = on_the_fly_circuit_design_options{}
                                          .sidb_on_the_fly_gate_library_parameters.design_gate_params.operational_params
                                          .input_bdl_iterator_params.input_bdl_config,
        nb::arg("op_condition") =
            on_the_fly_circuit_design_options{}
                .sidb_on_the_fly_gate_library_parameters.design_gate_params.operational_params.op_condition,
        nb::arg("strategy_to_analyze_operational_status") =
            on_the_fly_circuit_design_options{}
                .sidb_on_the_fly_gate_library_parameters.design_gate_params.operational_params
                .strategy_to_analyze_operational_status,
        nb::arg("design_mode") =
            on_the_fly_circuit_design_options{}.sidb_on_the_fly_gate_library_parameters.design_gate_params.design_mode,
        nb::arg("canvas") =
            on_the_fly_circuit_design_options{}.sidb_on_the_fly_gate_library_parameters.design_gate_params.canvas,
        nb::arg("number_of_canvas_sidbs") =
            on_the_fly_circuit_design_options{}
                .sidb_on_the_fly_gate_library_parameters.design_gate_params.number_of_canvas_sidbs,
        nb::arg("maximal_random_design_attempts") =
            on_the_fly_circuit_design_options{}
                .sidb_on_the_fly_gate_library_parameters.design_gate_params.maximal_random_design_attempts,
        nb::arg("termination_cond") = on_the_fly_circuit_design_options{}
                                          .sidb_on_the_fly_gate_library_parameters.design_gate_params.termination_cond,
        nb::arg("on_progress").none() = nb::none(),
        nb::arg("canvas_sidb_complex_gates") =
            on_the_fly_circuit_design_options{}.sidb_on_the_fly_gate_library_parameters.canvas_sidb_complex_gates,
        nb::arg("using_predefined_crossing_and_double_wire_if_possible") =
            on_the_fly_circuit_design_options{}
                .sidb_on_the_fly_gate_library_parameters.using_predefined_crossing_and_double_wire_if_possible,
        nb::arg("influence_radius_charged_defects") =
            on_the_fly_circuit_design_options{}
                .sidb_on_the_fly_gate_library_parameters.influence_radius_charged_defects,
        R"doc(Map a placed and routed pointy-top hexagonal circuit to an SiDB layout.

The function checks all gate types on a copy of the input layout, then
uses the first design found for each gate on a defect-free surface.
Deadlines are cooperative. Allocation and cell placement can exceed
the budget. Use a separate process if you need a hard cutoff.

Args:
    layout: Hexagonal gate layout with a row arrangement and supported
        Bestagon gate orientations. Supported functions are buffers, inverters,
        AND, OR, NAND, NOR, XOR, XNOR, and binary comparisons.
    timeout: Budget in milliseconds for all gates and layout conversion.
        Zero expires immediately. The default ``2**64 - 1`` means unlimited.
    design_gate_timeout: Budget for each gate in milliseconds, subject to
        the remaining circuit budget. Zero expires immediately. The default
        ``2**64 - 1`` adds no per-gate limit.
    base: Use 2 for negative and neutral states or 3 to include positive states.
    mu_minus: Finite neutral-to-negative transition energy in eV.
    epsilon_r: Positive, finite relative permittivity (dimensionless).
    lambda_tf: Positive Thomas-Fermi screening length in nm. Use ``math.inf``
        to disable screening.
    sim_engine: Operational simulation engine, defaulting to QuickExact.
        QuickSim requires base 2. ClusterComplete requires both deadlines
        to be unlimited.
    threshold_bdl_interdistance: Adjacent binary-dot logic (BDL) pairs must be
        closer than this distance in nm to form a wire.
    minimum_distance: Inclusive lower bound on SiDB separation in a BDL pair, in nm.
    maximum_distance: Inclusive upper bound in nm, at least ``minimum_distance``.
    input_bdl_config: Encode inputs by perturber distance (default) or presence.
    op_condition: Whether to tolerate (default) or reject kinks on I/O wires.
    strategy_to_analyze_operational_status: Use simulation alone (default),
        filtering alone, or filtering followed by simulation. Filtering
        alone can accept false positives and requires kink rejection
        and logic dots. Otherwise the check falls back to simulation.
    design_mode: Gate search algorithm. Defaults to exhaustive simulation.
    canvas: Opposite corners of the inclusive gate design area. Defaults
        to ``site_at_row(24, 17)`` and ``site_at_row(34, 28)``.
    number_of_canvas_sidbs: Number of SiDBs to place in the canvas.
    maximal_random_design_attempts: Limit on random candidates across all
        search threads.
    termination_cond: Stop at the first solution (default) or enumerate all
        placements in exhaustive and QuickCell searches. Random search stops
        on success and pruning alone returns all survivors.
    on_progress: Optional callable receiving ``(task, completed, total)``
        during gate design. A total of zero means the work count is unknown.
    canvas_sidb_complex_gates: Number of canvas SiDBs for synthesized
        crossings and double wires.
    using_predefined_crossing_and_double_wire_if_possible: Whether to
        reuse predefined crossings and double wires (default) or design
        them anew.
    influence_radius_charged_defects: Radius in nm around each gate center.
        It has no effect here because this function accepts no defect surface.

Returns:
    The complete SiDB circuit layout on the H-Si(100)-2x1 lattice.

Raises:
    ValueError: If the layout uses a column arrangement, a gate type or
        orientation is unsupported, the gate parameters are invalid, or
        the engine does not support the requested base or deadline.
    OverflowError: If a mapped cell exceeds the signed 32-bit coordinate range.
    RuntimeError: If a gate cannot be designed.
    TimeoutError: If the circuit or a gate exceeds its budget. No partial
        circuit is returned.)doc");
}

}  // namespace pyfiction
