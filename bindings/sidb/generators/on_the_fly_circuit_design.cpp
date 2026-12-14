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

The input layout stays unchanged. This function designs gates for the
existing placement and routing on a defect-free surface. Deadlines are
cooperative and can be exceeded during cell placement.

Args:
    layout: Hexagonal gate layout with a row arrangement and supported
        Bestagon gate orientations.
    timeout: Budget for the whole circuit in milliseconds. Unlimited by default.
    design_gate_timeout: Budget for each gate in milliseconds, subject to
        the remaining circuit budget.
    base: Use 2 for negative and neutral states or 3 to include positive states.
    mu_minus: Finite neutral-to-negative transition energy in eV.
    epsilon_r: Positive, finite relative permittivity.
    lambda_tf: Positive screening distance in nm, or ``math.inf`` for no screening.
    sim_engine: Simulation engine for operational checks. ClusterComplete
        requires an unlimited deadline.
    threshold_bdl_interdistance: Adjacent binary-dot logic (BDL) pairs must be
        closer than this distance in nm to form a wire.
    minimum_distance: Minimum SiDB separation within a BDL pair in nm.
    maximum_distance: Maximum SiDB separation within a BDL pair in nm.
    input_bdl_config: Encode inputs by perturber presence or distance.
    op_condition: Condition a gate must satisfy for each input pattern.
    strategy_to_analyze_operational_status: Strategy for evaluating the
        operational condition.
    design_mode: Gate search algorithm. Defaults to exhaustive simulation.
    canvas: Opposite lattice-site corners of the gate design area.
    number_of_canvas_sidbs: Number of SiDBs to place in the canvas.
    maximal_random_design_attempts: Limit on random candidates across all
        search threads.
    termination_cond: Stop at the first solution or enumerate combinations
        when the search mode supports it.
    on_progress: Optional callable receiving ``(task, completed, total)``
        during gate design.
    canvas_sidb_complex_gates: Number of canvas SiDBs for complex gates.
    using_predefined_crossing_and_double_wire_if_possible: Whether to
        reuse predefined crossings and double wires or design them anew.
    influence_radius_charged_defects: Radius in nm for nearby charged
        defects. This entry point accepts no defect surface.

Returns:
    The complete SiDB circuit layout.

Raises:
    ValueError: If the layout uses a column arrangement, a gate type or
        orientation is unsupported, the gate parameters are invalid, or
        the engine does not support the requested deadline.
    RuntimeError: If a gate cannot be designed.
    TimeoutError: If the circuit or a gate exceeds its budget. No partial
        circuit is returned.)doc");
}

}  // namespace pyfiction
