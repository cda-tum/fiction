# Copyright (c) 2018 - 2023 Marcel Walter
# Copyright (c) 2023 - present Chair for Design Automation, Technical University of Munich
# All rights reserved.
#
# SPDX-License-Identifier: MIT
#
# Licensed under the MIT License

"""Generate SiDB layouts, gates, and circuits."""

import enum
from collections.abc import Callable, Sequence

import mnt.pyfiction.layouts
import mnt.pyfiction.sidb
import mnt.pyfiction.sidb.simulation
import mnt.pyfiction.sidb.simulation.logic
import mnt.pyfiction.synthesis

class positive_charges(enum.Enum):
    """How random placement handles the possibility of positive charges."""

    ALLOWED = 0
    """Place SiDBs without checking for positive charges."""

    FORBIDDEN = 1
    """Reject each placement that would allow positive charges."""

    MAY_OCCUR = 2
    """Keep only layouts in which positive charges are possible."""

def generate_random_sidb_layout(
    lyt_skeleton: mnt.pyfiction.sidb.sidb_layout | None = None,
    *,
    coordinate_pair: tuple[mnt.pyfiction.sidb.lattice_site, mnt.pyfiction.sidb.lattice_site] = ...,
    number_of_sidbs: int = 0,
    positive_sidbs: positive_charges = ...,
    base: int = 3,
    mu_minus: float = -0.32,
    epsilon_r: float = 5.6,
    lambda_tf: float = 5.0,
    maximal_attempts: int = 10000000,
    on_progress: Callable[[str, int, int], None] | None = None,
) -> mnt.pyfiction.sidb.sidb_layout | None:
    """
    Place SiDBs at random on unoccupied sites within a rectangle.

    Args:
        lyt_skeleton: Starting layout to copy, or None for an empty H-Si(100)-2x1
            surface. New dots are tagged as logic on a skeleton and normal otherwise.
        coordinate_pair: Opposite corners of the inclusive placement rectangle.
        number_of_sidbs: Number of new SiDBs to place.
        positive_sidbs: Whether positive charges are allowed, forbidden, or required
            to be possible. Defaults to ``positive_charges.ALLOWED``.
        base: Use 2 for negative and neutral states or 3 to include positive states.
        mu_minus: Finite neutral-to-negative transition energy in eV.
        epsilon_r: Positive, finite relative permittivity.
        lambda_tf: Positive screening distance in nm, or ``math.inf`` for no screening.
        maximal_attempts: Limit on the number of sampled sites.
        on_progress: Optional callable receiving ``(task, completed, total)`` for
            dot placement.

    Returns:
        The completed layout, or None if the attempt budget is exhausted
        without satisfying the placement and charge requirements.

    Raises:
        ValueError: If a physical parameter is outside its allowed range.
    """

def generate_multiple_random_sidb_layouts(
    lyt_skeleton: mnt.pyfiction.sidb.sidb_layout | None = None,
    *,
    coordinate_pair: tuple[mnt.pyfiction.sidb.lattice_site, mnt.pyfiction.sidb.lattice_site] = ...,
    number_of_sidbs: int = 0,
    positive_sidbs: positive_charges = ...,
    base: int = 3,
    mu_minus: float = -0.32,
    epsilon_r: float = 5.6,
    lambda_tf: float = 5.0,
    maximal_attempts: int = 10000000,
    number_of_unique_generated_layouts: int = 1,
    maximal_attempts_for_multiple_layouts: int = 1000000,
    on_progress: Callable[[str, int, int], None] | None = None,
) -> list[mnt.pyfiction.sidb.sidb_layout] | None:
    """
    Generate distinct layouts by repeatedly sampling random SiDB positions.

    Args:
        lyt_skeleton: Starting layout to copy, or None for an empty H-Si(100)-2x1
            surface. New dots are tagged as logic on a skeleton and normal otherwise.
        coordinate_pair: Opposite corners of the inclusive placement rectangle.
        number_of_sidbs: Number of new SiDBs to place.
        positive_sidbs: Whether positive charges are allowed, forbidden, or required
            to be possible. Defaults to ``positive_charges.ALLOWED``.
        base: Use 2 for negative and neutral states or 3 to include positive states.
        mu_minus: Finite neutral-to-negative transition energy in eV.
        epsilon_r: Positive, finite relative permittivity.
        lambda_tf: Positive screening distance in nm, or ``math.inf`` for no screening.
        maximal_attempts: Limit on sites sampled per layout.
        number_of_unique_generated_layouts: Desired number of distinct layouts.
        maximal_attempts_for_multiple_layouts: Total limit on failed attempts,
            including duplicate layouts.
        on_progress: Optional callable receiving ``(task, completed, total)``
            for dot placement and layout generation.

    Returns:
        A list of distinct layouts, or None if none were generated. The list
        can be shorter than requested when the attempt limit is reached.

    Raises:
        ValueError: If a physical parameter is outside its allowed range.
    """

class design_sidb_gates_stats:
    """Search statistics collected by ``design_sidb_gates``."""

    def __init__(self) -> None:
        """Create an empty gate design report."""

class design_sidb_gates_mode(enum.Enum):
    """Strategy for finding SiDB placements on the gate canvas."""

    QUICKCELL = 0
    """Prune candidates with QuickCell and simulate the survivors."""

    AUTOMATIC_EXHAUSTIVE_GATE_DESIGNER = 1
    """Simulate candidate placements without pruning."""

    RANDOM = 2
    """
    Sample placements until a gate is found or the attempt limit is reached.
    """

    PRUNING_ONLY = 3
    """Return candidates that survive pruning without simulating them."""

class termination_condition(enum.Enum):
    """When to stop enumerating gate placements."""

    AFTER_FIRST_SOLUTION = 0
    """Stop searching once a solution is found."""

    ALL_COMBINATIONS_ENUMERATED = 1
    """Search every combination of SiDB placements on the canvas."""

def design_sidb_gates(
    skeleton: mnt.pyfiction.sidb.sidb_layout,
    spec: Sequence[mnt.pyfiction.synthesis.dynamic_truth_table],
    *,
    timeout: int = ...,
    base: int = 3,
    mu_minus: float = -0.32,
    epsilon_r: float = 5.6,
    lambda_tf: float = 5.0,
    sim_engine: mnt.pyfiction.sidb.simulation.sidb_simulation_engine = ...,
    threshold_bdl_interdistance: float = 2.0,
    minimum_distance: float = 0.75,
    maximum_distance: float = 1.5,
    input_bdl_config: mnt.pyfiction.sidb.simulation.logic.input_bdl_configuration = ...,
    op_condition: mnt.pyfiction.sidb.simulation.logic.operational_condition = ...,
    strategy_to_analyze_operational_status: mnt.pyfiction.sidb.simulation.logic.operational_analysis_strategy = ...,
    design_mode: design_sidb_gates_mode = ...,
    canvas: tuple[mnt.pyfiction.sidb.lattice_site, mnt.pyfiction.sidb.lattice_site] = ...,
    number_of_canvas_sidbs: int = 1,
    maximal_random_design_attempts: int = 1000000,
    termination_cond: termination_condition = ...,
    on_progress: Callable[[str, int, int], None] | None = None,
    stats: design_sidb_gates_stats | None = None,
) -> list[mnt.pyfiction.sidb.sidb_layout]:
    """
    Add logic SiDBs to a gate skeleton to implement the requested truth tables.

    The search works on a copy of the skeleton. Deadline checks are cooperative,
    so setup and cleanup can extend the elapsed time beyond the budget.

    Args:
        skeleton: SiDB layout containing the input and output wires.
        spec: Nonempty sequence of truth tables, one per output.
        timeout: Budget for setup and search in milliseconds. Unlimited by default.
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
        stats: Optional ``design_sidb_gates_stats`` object to update on completion.

    Returns:
        A list of gate layouts, empty if the search finds none. In
        ``PRUNING_ONLY`` mode the list contains candidates that passed the
        filters without a final simulation.

    Raises:
        ValueError: If ``spec`` is empty, the input count disagrees with the
            skeleton, the physical or BDL parameters are invalid, or the
            engine does not support a finite deadline.
        TimeoutError: If the budget expires. Partial results are discarded.
    """

class sidb_complex_gate_design_policy(enum.Enum):
    """How to implement wire crossings and double wires."""

    USING_PREDEFINED = 0
    """Reuse predefined layouts for complex gates when possible."""

    DESIGN_ON_THE_FLY = 1
    """Synthesize complex gates while mapping the circuit."""

def on_the_fly_sidb_circuit_design(
    layout: mnt.pyfiction.layouts.hexagonal_gate_layout,
    *,
    timeout: int = ...,
    design_gate_timeout: int = ...,
    base: int = 3,
    mu_minus: float = -0.32,
    epsilon_r: float = 5.6,
    lambda_tf: float = 5.0,
    sim_engine: mnt.pyfiction.sidb.simulation.sidb_simulation_engine = ...,
    threshold_bdl_interdistance: float = 2.0,
    minimum_distance: float = 0.75,
    maximum_distance: float = 1.5,
    input_bdl_config: mnt.pyfiction.sidb.simulation.logic.input_bdl_configuration = ...,
    op_condition: mnt.pyfiction.sidb.simulation.logic.operational_condition = ...,
    strategy_to_analyze_operational_status: mnt.pyfiction.sidb.simulation.logic.operational_analysis_strategy = ...,
    design_mode: design_sidb_gates_mode = ...,
    canvas: tuple[mnt.pyfiction.sidb.lattice_site, mnt.pyfiction.sidb.lattice_site] = ...,
    number_of_canvas_sidbs: int = 1,
    maximal_random_design_attempts: int = 1000000,
    termination_cond: termination_condition = ...,
    on_progress: Callable[[str, int, int], None] | None = None,
    canvas_sidb_complex_gates: int = 3,
    using_predefined_crossing_and_double_wire_if_possible: sidb_complex_gate_design_policy = ...,
    influence_radius_charged_defects: float = 15.0,
) -> mnt.pyfiction.sidb.sidb_layout:
    """
    Map a placed and routed pointy-top hexagonal circuit to an SiDB layout.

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
            circuit is returned.
    """
