# Copyright (c) 2018 - 2023 Marcel Walter
# Copyright (c) 2023 - present Chair for Design Automation, Technical University of Munich
# All rights reserved.
#
# SPDX-License-Identifier: MIT
#
# Licensed under the MIT License

"""Generate SiDB layouts, gates, and circuits."""

import datetime as dt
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
        ValueError: If a physical parameter is outside its allowed range.
    """

class gate_ordering_metric(enum.Enum):
    """Score used to rank operational gates."""

    MINIMUM_GROUND_STATE_ISOLATION = 0

    AVERAGE_GROUND_STATE_ISOLATION = 1

    CUSTOM = 2

class gate_ordering_criterion:
    """One criterion of a gate ordering recipe."""

    def __init__(
        self,
        metric: gate_ordering_metric = ...,
        sensitivity: float = 0.0,
        custom_score: Callable[
            [mnt.pyfiction.sidb.sidb_layout, Sequence[mnt.pyfiction.sidb.simulation.sidb_simulation_result]], float
        ]
        | None = None,
    ) -> None:
        """
        Rank gates by descending score.

        Args:
            metric: Built-in measure or CUSTOM for a user-defined score.
            sensitivity: Finite, nonnegative score resolution. Zero compares exact
                scores. The last criterion always compares exact scores.
            custom_score: Required for CUSTOM. The callback receives independent
                copies of the layout and its simulation results in input order.
                It may retain or modify these copies. Callback exceptions propagate
                to the caller. A NaN score raises ValueError during ranking.
        """

    @property
    def metric(self) -> gate_ordering_metric:
        """Metric used to score each gate."""

    @property
    def sensitivity(self) -> float:
        """Score resolution, or zero for exact comparisons."""

class design_sidb_gates_stats:
    """
    Search statistics collected by ``design_sidb_gates``.

    The report shows total search time in seconds, including any pruning.
    Random search leaves this time at zero.
    """

    def __init__(self) -> None:
        """Create an empty gate design report."""

    @property
    def time_total(self) -> dt.timedelta:
        """Total search time including pruning."""

    @property
    def pruning_total(self) -> dt.timedelta:
        """Time spent on enumeration and pruning."""

    @property
    def sim_engine(self) -> mnt.pyfiction.sidb.simulation.sidb_simulation_engine:
        """Simulation engine used for the search."""

    @property
    def number_of_layouts(self) -> int:
        """Number of canvas layouts."""

    @property
    def number_of_layouts_after_first_pruning(self) -> int:
        """Layouts that pass the first filter."""

    @property
    def number_of_layouts_after_second_pruning(self) -> int:
        """Layouts that pass the second filter."""

    @property
    def number_of_layouts_after_third_pruning(self) -> int:
        """Layouts that pass the third filter."""

class design_sidb_gates_mode(enum.Enum):
    """Strategy for finding SiDB placements on the gate canvas."""

    QUICKCELL = 0
    """Prune candidates with QuickCell and simulate the survivors."""

    AUTOMATIC_EXHAUSTIVE_GATE_DESIGNER = 1
    """
    Enumerate placements and check each with the selected operational strategy.
    """

    RANDOM = 2
    """Sample placements until the solution or attempt limit is reached."""

    PRUNING_ONLY = 3
    """Return candidates that survive pruning without simulating them."""

    EXHAUSTIVE = AUTOMATIC_EXHAUSTIVE_GATE_DESIGNER

class termination_condition(enum.Enum):
    """When to stop enumerating gate placements."""

    AFTER_FIRST_SOLUTION = 0
    """Stop searching once a solution is found."""

    OBTAINED_N_SOLUTIONS = 2
    """Stop once the requested number of solutions is found."""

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
    op_condition_positive_charges: mnt.pyfiction.sidb.simulation.logic.operational_condition_positive_charges = ...,
    strategy_to_analyze_operational_status: mnt.pyfiction.sidb.simulation.logic.operational_analysis_strategy = ...,
    design_mode: design_sidb_gates_mode = ...,
    canvas: tuple[mnt.pyfiction.sidb.lattice_site, mnt.pyfiction.sidb.lattice_site] = ...,
    number_of_canvas_sidbs: int = 1,
    maximal_random_design_attempts: int = 1000000,
    termination_cond: termination_condition = ...,
    maximum_number_of_solutions: int = 1,
    available_threads: int = 0,
    post_design_process: Sequence[gate_ordering_criterion] = [],
    on_progress: Callable[[str, int, int], None] | None = None,
    stats: design_sidb_gates_stats | None = None,
) -> list[mnt.pyfiction.sidb.sidb_layout]:
    """
    Add logic SiDBs to a gate skeleton to implement the requested truth tables.

    The search places logic dots on empty, defect-free sites of a copy of the
    skeleton. Random search also skips sites affected by neutral defects.
    It samples placements directly. Other modes enumerate the combinations
    before checking them, which can require substantial memory.

    Deadline checks are cooperative. Setup and cleanup can exceed the budget.
    Worker exceptions propagate after all workers finish.

    Args:
        skeleton: SiDB layout containing the input and output wires.
        spec: Nonempty sequence of truth tables, one per output wire. Each
            table must have one variable per input wire.
        timeout: Budget for setup and search in milliseconds. Zero expires
            immediately. The default ``2**64 - 1`` means unlimited.
        base: Use 2 for negative and neutral states or 3 to include positive states.
        mu_minus: Finite neutral-to-negative transition energy in eV.
        epsilon_r: Positive, finite relative permittivity (dimensionless).
        lambda_tf: Positive Thomas-Fermi screening length in nm. Use ``math.inf``
            to disable screening.
        sim_engine: Operational simulation engine, defaulting to QuickExact.
            QuickSim requires base 2 and does not support charged defects.
            ClusterComplete requires an unlimited deadline.
        threshold_bdl_interdistance: Adjacent binary-dot logic (BDL) pairs must be
            closer than this distance in nm to form a wire.
        minimum_distance: Inclusive lower bound on SiDB separation in a BDL pair, in nm.
        maximum_distance: Inclusive upper bound in nm, at least ``minimum_distance``.
        input_bdl_config: Encode inputs by perturber distance (default) or presence.
        op_condition: Whether to tolerate (default) or reject kinks on I/O wires.
        op_condition_positive_charges: Select whether to reject possible positive charges.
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
        termination_cond: Search termination condition. Random search always uses maximum_number_of_solutions.
        maximum_number_of_solutions: Maximum number of distinct solutions for random search or OBTAINED_N_SOLUTIONS.
            Zero returns an empty list in these modes.
        available_threads: Maximum number of search workers. Zero selects hardware concurrency.
        post_design_process: Scoring criteria in order of precedence. Ranking needs physical simulation.
            Ground-state isolation requires an exact engine. The default search returns at most one gate.
            Use ALL_COMBINATIONS_ENUMERATED to rank every exhaustive or QuickCell solution. An empty sequence skips ranking.
        on_progress: Optional callable receiving ``(task, completed, total)``
            during gate design. A total of zero means the work count is unknown.
        stats: Optional ``design_sidb_gates_stats`` object to update on completion.

    Returns:
        A list of gate layouts. With zero canvas SiDBs, the search checks
        the unmodified skeleton. In ``PRUNING_ONLY`` mode,
        candidates pass the filters without a final simulation.

    Raises:
        ValueError: If ``spec`` is empty, the truth tables disagree on the input count,
            the input count differs from the skeleton, the physical or BDL parameters
            are invalid, or the engine does not support the base, defects, or deadline.
            Invalid ordering criteria, incompatible search modes or engines, and
            NaN scores also raise this error.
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
            circuit is returned.
    """
