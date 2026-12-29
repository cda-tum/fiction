# Copyright (c) 2018 - 2023 Marcel Walter
# Copyright (c) 2023 - present Chair for Design Automation, Technical University of Munich
# All rights reserved.
#
# SPDX-License-Identifier: MIT
#
# Licensed under the MIT License

"""Place, route, and optimize gate layouts and map them to cell layouts."""

import datetime as dt
import enum
from collections.abc import Callable, Sequence
from typing import overload

import mnt.pyfiction.inml
import mnt.pyfiction.layouts
import mnt.pyfiction.mol_qca
import mnt.pyfiction.networks
import mnt.pyfiction.qca
import mnt.pyfiction.sidb
from mnt.pyfiction.physical_design import path_finding as path_finding

class technology_constraints(enum.Enum):
    """Technology-specific placement and routing constraints for ``exact``."""

    NONE = 0
    """Apply no additional technology constraints."""

    TOPOLINANO = 1
    """Enforce the ToPoliNano gate library constraints."""

class exact_stats:
    """Solver and layout statistics from ``exact``."""

    def __init__(self) -> None:
        """Create an empty statistics object to pass as ``statistics``."""

    @property
    def time_total(self) -> dt.timedelta:
        """Elapsed time as a ``datetime.timedelta``."""

    @property
    def x_size(self) -> int:
        """Width of the resulting layout in tiles."""

    @property
    def y_size(self) -> int:
        """Height of the resulting layout in tiles."""

    @property
    def num_gates(self) -> int:
        """Number of logic gates, excluding primary inputs and outputs."""

    @property
    def num_wires(self) -> int:
        """Number of wire segments, excluding primary inputs and outputs."""

    @property
    def num_crossings(self) -> int:
        """Number of wires crossing occupied ground-layer tiles."""

    @property
    def num_aspect_ratios(self) -> int:
        """Number of candidate aspect ratios examined by the solver."""

@overload
def exact(
    network: mnt.pyfiction.networks.technology_network,
    *,
    layout_type: type[mnt.pyfiction.layouts.cartesian_gate_layout] = ...,
    statistics: exact_stats | None = None,
    scheme: str = ...,
    layout_arrangement: mnt.pyfiction.layouts.arrangement | None = ...,
    upper_bound_area: int = ...,
    upper_bound_x: int = ...,
    upper_bound_y: int = ...,
    fixed_size: bool = ...,
    num_threads: int = ...,
    synchronization_elements: bool = ...,
    crossings: bool = ...,
    border_io: bool = ...,
    straight_inverters: bool = ...,
    desynchronize: bool = ...,
    minimize_wires: bool = ...,
    minimize_crossings: bool = ...,
    timeout: int = ...,
    technology_specifics: technology_constraints = ...,
    on_progress: Callable[[str, int, int], None] | None = ...,
    on_worker_progress: Callable[[int, int, str, int, int, bool], None] | None = ...,
) -> mnt.pyfiction.layouts.cartesian_gate_layout | None: ...
@overload
def exact(
    network: mnt.pyfiction.networks.technology_network,
    *,
    layout_type: type[mnt.pyfiction.layouts.shifted_cartesian_gate_layout],
    statistics: exact_stats | None = None,
    scheme: str = ...,
    layout_arrangement: mnt.pyfiction.layouts.arrangement | None = ...,
    upper_bound_area: int = ...,
    upper_bound_x: int = ...,
    upper_bound_y: int = ...,
    fixed_size: bool = ...,
    num_threads: int = ...,
    synchronization_elements: bool = ...,
    crossings: bool = ...,
    border_io: bool = ...,
    straight_inverters: bool = ...,
    desynchronize: bool = ...,
    minimize_wires: bool = ...,
    minimize_crossings: bool = ...,
    timeout: int = ...,
    technology_specifics: technology_constraints = ...,
    on_progress: Callable[[str, int, int], None] | None = ...,
    on_worker_progress: Callable[[int, int, str, int, int, bool], None] | None = ...,
) -> mnt.pyfiction.layouts.shifted_cartesian_gate_layout | None: ...
@overload
def exact(
    network: mnt.pyfiction.networks.technology_network,
    *,
    layout_type: type[mnt.pyfiction.layouts.hexagonal_gate_layout],
    statistics: exact_stats | None = None,
    scheme: str = ...,
    layout_arrangement: mnt.pyfiction.layouts.arrangement | None = ...,
    upper_bound_area: int = ...,
    upper_bound_x: int = ...,
    upper_bound_y: int = ...,
    fixed_size: bool = ...,
    num_threads: int = ...,
    synchronization_elements: bool = ...,
    crossings: bool = ...,
    border_io: bool = ...,
    straight_inverters: bool = ...,
    desynchronize: bool = ...,
    minimize_wires: bool = ...,
    minimize_crossings: bool = ...,
    timeout: int = ...,
    technology_specifics: technology_constraints = ...,
    on_progress: Callable[[str, int, int], None] | None = ...,
    on_worker_progress: Callable[[int, int, str, int, int, bool], None] | None = ...,
) -> mnt.pyfiction.layouts.hexagonal_gate_layout | None: ...
@overload
def exact(
    network: mnt.pyfiction.networks.technology_network,
    *,
    layout_type: type[
        mnt.pyfiction.layouts.cartesian_gate_layout
        | mnt.pyfiction.layouts.shifted_cartesian_gate_layout
        | mnt.pyfiction.layouts.hexagonal_gate_layout
    ],
    statistics: exact_stats | None = None,
    scheme: str = ...,
    layout_arrangement: mnt.pyfiction.layouts.arrangement | None = ...,
    upper_bound_area: int = ...,
    upper_bound_x: int = ...,
    upper_bound_y: int = ...,
    fixed_size: bool = ...,
    num_threads: int = ...,
    synchronization_elements: bool = ...,
    crossings: bool = ...,
    border_io: bool = ...,
    straight_inverters: bool = ...,
    desynchronize: bool = ...,
    minimize_wires: bool = ...,
    minimize_crossings: bool = ...,
    timeout: int = ...,
    technology_specifics: technology_constraints = ...,
    on_progress: Callable[[str, int, int], None] | None = ...,
    on_worker_progress: Callable[[int, int, str, int, int, bool], None] | None = ...,
) -> (
    mnt.pyfiction.layouts.cartesian_gate_layout
    | mnt.pyfiction.layouts.shifted_cartesian_gate_layout
    | mnt.pyfiction.layouts.hexagonal_gate_layout
    | None
):
    """
    Place and route a network with the Z3 solver.

    This function is available in builds with Z3 support. The area and both
    axis bounds apply together. Constraint generation and layout extraction
    can run past the time limit.

    Args:
        network: Technology network to implement.
        layout_type: Cartesian (default), shifted Cartesian, or hexagonal
            gate layout class.
        statistics: Optional ``exact_stats`` object to update.
        scheme: Clocking scheme name. Defaults to ``"2DDWave"``.
        layout_arrangement: Row or column arrangement required for shifted
            Cartesian and hexagonal layouts. Cartesian layouts ignore it.
        upper_bound_area: Maximum number of tiles in the layout.
        upper_bound_x: Maximum width in tiles.
        upper_bound_y: Maximum height in tiles.
        fixed_size: Only search layouts of area
            ``min(upper_bound_area, upper_bound_x * upper_bound_y)``.
        num_threads: Number of workers exploring aspect ratios. Using more
            than one worker is experimental.
        synchronization_elements: Allow extra clock delays to balance paths.
        crossings: Allow wires to cross on separate layers.
        border_io: Place primary inputs and outputs on the boundary.
        straight_inverters: Require wires to run straight through inverters.
        desynchronize: Allow unequal path lengths at gate inputs.
        minimize_wires: Minimize the number of wire tiles.
        minimize_crossings: Minimize the number of crossing tiles.
        timeout: Budget in milliseconds shared by search, feasibility checks,
            and optimization. Defaults to 4,294,967 milliseconds.
            Zero expires immediately.
        technology_specifics: Additional technology constraints, disabled by default.
        on_progress: Optional callable receiving ``(task, completed, total)``
            for aspect ratios examined.
        on_worker_progress: Optional callable receiving
            ``(worker, count, description, completed, total, active)``.
            Worker IDs start at zero. A total of zero means the amount
            of work is unknown. The callback must not raise exceptions.

    Returns:
        A gate layout of the selected type, or None if the search finds no
        solution within the bounds or the solver is inconclusive.

    Raises:
        TypeError: If ``layout_type`` is not a supported gate layout class.
        ValueError: If a required ``layout_arrangement`` is missing.
        RuntimeError: If the clocking scheme is unsupported.
        networks.high_degree_fanin_exception: If a node has more nonconstant inputs than the
            topology or clocking scheme supports.
    """

class num_clks(enum.Enum):
    """Number of phases in a clock cycle."""

    THREE = 0
    """Use three clock phases."""

    FOUR = 1
    """Use four clock phases."""

class orthogonal_stats:
    """Placement and routing statistics from ``orthogonal``."""

    def __init__(self) -> None:
        """Create an empty statistics object to pass as ``statistics``."""

    @property
    def time_total(self) -> dt.timedelta:
        """Elapsed time as a ``datetime.timedelta``."""

    @property
    def x_size(self) -> int:
        """Width of the resulting layout in tiles."""

    @property
    def y_size(self) -> int:
        """Height of the resulting layout in tiles."""

    @property
    def num_gates(self) -> int:
        """Number of logic gates, excluding primary inputs and outputs."""

    @property
    def num_wires(self) -> int:
        """Number of wire segments, excluding primary inputs and outputs."""

    @property
    def num_crossings(self) -> int:
        """Number of wires crossing occupied ground-layer tiles."""

@overload
def orthogonal(
    network: mnt.pyfiction.networks.technology_network,
    *,
    layout_type: type[mnt.pyfiction.layouts.cartesian_gate_layout] = ...,
    statistics: orthogonal_stats | None = None,
    number_of_clock_phases: num_clks = ...,
    layout_arrangement: mnt.pyfiction.layouts.arrangement | None = ...,
    on_progress: Callable[[str, int, int], None] | None = ...,
) -> mnt.pyfiction.layouts.cartesian_gate_layout: ...
@overload
def orthogonal(
    network: mnt.pyfiction.networks.technology_network,
    *,
    layout_type: type[mnt.pyfiction.layouts.hexagonal_gate_layout],
    statistics: orthogonal_stats | None = None,
    number_of_clock_phases: num_clks = ...,
    layout_arrangement: mnt.pyfiction.layouts.arrangement | None = ...,
    on_progress: Callable[[str, int, int], None] | None = ...,
) -> mnt.pyfiction.layouts.hexagonal_gate_layout: ...
@overload
def orthogonal(
    network: mnt.pyfiction.networks.technology_network,
    *,
    layout_type: type[mnt.pyfiction.layouts.cartesian_gate_layout | mnt.pyfiction.layouts.hexagonal_gate_layout],
    statistics: orthogonal_stats | None = None,
    number_of_clock_phases: num_clks = ...,
    layout_arrangement: mnt.pyfiction.layouts.arrangement | None = ...,
    on_progress: Callable[[str, int, int], None] | None = ...,
) -> mnt.pyfiction.layouts.cartesian_gate_layout | mnt.pyfiction.layouts.hexagonal_gate_layout:
    """
    Place and route a technology network using orthogonal graph drawing.

    Args:
        network: Technology network with at most two nonconstant inputs per node.
        layout_type: Output class, either ``cartesian_gate_layout`` (default)
            or ``hexagonal_gate_layout``.
        statistics: Optional ``orthogonal_stats`` object to update.
        number_of_clock_phases: Use ``num_clks.THREE`` or ``num_clks.FOUR`` (default).
        layout_arrangement: Row or column arrangement for hexagonal layouts.
            Cartesian layouts ignore this option.
        on_progress: Optional callable receiving ``(task, completed, total)``.

    Returns:
        A new gate layout of the selected type.

    Raises:
        TypeError: If ``layout_type`` is not a supported gate layout class.
        ValueError: If a hexagonal layout has no ``layout_arrangement``.
        networks.high_degree_fanin_exception: If a node has more than two nonconstant inputs.
    """

class plane_stats:
    """Placement and routing statistics from ``plane``."""

    def __init__(self) -> None:
        """Create an empty statistics object to pass as ``statistics``."""

    @property
    def time_total(self) -> dt.timedelta:
        """Elapsed time as a ``datetime.timedelta``."""

    @property
    def x_size(self) -> int:
        """Width of the resulting layout in tiles."""

    @property
    def y_size(self) -> int:
        """Height of the resulting layout in tiles."""

    @property
    def num_gates(self) -> int:
        """Number of logic gates, excluding primary inputs and outputs."""

    @property
    def num_wires(self) -> int:
        """Number of wire segments, excluding primary inputs and outputs."""

    @property
    def num_crossings(self) -> int:
        """
        Number of crossings. PLANE always returns a crossing-free layout, so this is zero.
        """

def plane(
    network: mnt.pyfiction.networks.technology_network,
    *,
    statistics: plane_stats | None = None,
    number_of_clock_phases: num_clks = ...,
    on_progress: Callable[[str, int, int], None] | None = ...,
) -> mnt.pyfiction.layouts.cartesian_gate_layout:
    """
    Place and route a planar network with PLANE.

    Pass the first item returned by ``planarization``. PLANE preserves its rank
    order and places each level on one anti-diagonal of a 2DDWave layout.

    Args:
        network: Balanced, fanout-substituted technology network in planar order.
        statistics: Optional ``plane_stats`` object to update.
        number_of_clock_phases: Use ``num_clks.THREE`` or ``num_clks.FOUR`` (default).
        on_progress: Optional callable receiving ``(task, completed, total)``.

    Returns:
        A crossing-free Cartesian gate layout.

    Raises:
        ValueError: If the network lacks primary inputs, has a fanout above two,
            contains a gate reaching no output, has repeated nonconstant inputs
            or unsupported constants, is unbalanced, drives an output from
            before the final level, or has crossings in rank order.
        networks.high_degree_fanin_exception: If a node has more than two nonconstant inputs.
        RuntimeError: If placement or routing fails to preserve planarity.
    """

class gold_effort_mode(enum.Enum):
    """How many alternative search graphs GOLD explores."""

    HIGH_EFFICIENCY = 0
    """Explore two search graphs to favor short runtimes."""

    HIGH_EFFORT = 1
    """
    Explore twelve graphs with different fanout strategies and input placements.
    """

    HIGHEST_EFFORT = 2
    """Explore 48 graphs across cost objectives, or 60 with a custom cost."""

    MAXIMUM_EFFORT = 3
    """
    Include randomized fanout and node orders for 96 graphs, or 120 with a custom cost.
    """

class gold_cost_objective(enum.Enum):
    """Metric that GOLD minimizes when selecting layouts."""

    AREA = 0
    """Minimize the area in tiles."""

    WIRES = 1
    """Minimize the number of wire segments."""

    CROSSINGS = 2
    """Minimize the number of wire crossings."""

    ACP = 3
    """Minimize ``area * (crossings + 1)``."""

    CUSTOM = 4
    """Minimize the value returned by ``custom_cost_objective``."""

class graph_oriented_layout_design_stats:
    """
    Search time and layout statistics from ``graph_oriented_layout_design``.
    """

    def __init__(self) -> None:
        """Create an empty statistics object to pass as ``statistics``."""

    @property
    def time_total(self) -> dt.timedelta:
        """Elapsed time as a ``datetime.timedelta``."""

    @property
    def x_size(self) -> int:
        """Width of the resulting layout in tiles."""

    @property
    def y_size(self) -> int:
        """Height of the resulting layout in tiles."""

    @property
    def num_gates(self) -> int:
        """Number of logic gates, excluding primary inputs and outputs."""

    @property
    def num_wires(self) -> int:
        """Number of wire segments, excluding primary inputs and outputs."""

    @property
    def num_crossings(self) -> int:
        """Number of wires crossing occupied ground-layer tiles."""

def graph_oriented_layout_design(
    network: mnt.pyfiction.networks.technology_network,
    *,
    timeout: int = ...,
    num_vertex_expansions: int = 4,
    verbose: bool = False,
    mode: gold_effort_mode = ...,
    cost: gold_cost_objective = ...,
    return_first: bool = False,
    planar: bool = False,
    enable_multithreading: bool = False,
    seed: int | None = None,
    straight_inverters: bool = False,
    tiles_to_skip_between_pis: int = 0,
    randomize_tiles_to_skip_between_pis: bool = False,
    on_progress: Callable[[str, int, int], None] | None = None,
    on_worker_progress: Callable[[int, int, str, int, int, bool], None] | None = None,
    statistics: graph_oriented_layout_design_stats | None = None,
    custom_cost_objective: Callable[[mnt.pyfiction.layouts.cartesian_gate_layout], int] | None = None,
) -> mnt.pyfiction.layouts.cartesian_gate_layout | None:
    """
    Search partial placements and routes with graph-oriented layout design (GOLD).

    For reproducible results in the same build, use a fixed seed, sequential
    execution, and a deterministic cost function. A timeout or parallel worker
    scheduling can affect which candidates are evaluated.

    Args:
        network: Technology network to implement.
        timeout: Wall-clock budget in milliseconds. Without an explicit limit,
            ``HIGH_EFFICIENCY`` stops after ten seconds once a solution exists.
        num_vertex_expansions: Number of candidate positions to try per gate.
        verbose: Print search details.
        mode: Search effort. Defaults to ``gold_effort_mode.HIGH_EFFORT``.
        cost: Objective to minimize. Defaults to ``gold_cost_objective.AREA``.
        return_first: Stop after finding the first valid layout.
        planar: Require crossing-free wiring.
        enable_multithreading: Explore search graphs in parallel.
        seed: Random seed for input spacing, fanout substitution, and node
            ordering. None selects a fresh seed.
        straight_inverters: Require wires to run straight through inverters.
        tiles_to_skip_between_pis: Empty tiles to reserve between primary
            inputs, from 0 through ``2**20``.
        randomize_tiles_to_skip_between_pis: Choose the requested spacing
            or one tile less for each input, with a minimum of zero.
        on_progress: Optional callable receiving ``(task, completed, total)``
            for search graph expansions.
        on_worker_progress: Optional callable receiving
            ``(worker, count, description, completed, total, active)``.
            Worker IDs start at zero. A total of zero means the amount
            of work is unknown. The callback must not raise exceptions.
        statistics: Optional ``graph_oriented_layout_design_stats`` object to update.
        custom_cost_objective: Callable taking a Cartesian gate layout and
            returning a nonnegative integer cost. Required for ``CUSTOM`` and
            must be thread-safe when running in parallel.

    Returns:
        A Cartesian gate layout, or None if the search finds no solution.
        Parallel search may return a layout that costs more than another
        layout found by a worker.

    Raises:
        ValueError: If ``CUSTOM`` has no cost function, input spacing is out
            of range, or a zero-input node is neither a primary input nor a constant output.
        networks.high_degree_fanin_exception: If a node has more than two nonconstant inputs.
    """

def apply_qca_one_library(
    layout: mnt.pyfiction.layouts.cartesian_gate_layout, on_progress: Callable[[str, int, int], None] | None = None
) -> mnt.pyfiction.qca.qca_layout:
    """
    Map a Cartesian gate layout to QCA cells with the QCA ONE library.

    Args:
        layout: Cartesian gate layout to map.
        on_progress: Optional callable receiving ``(task, completed, total)``
            as objects are mapped.

    Returns:
        A QCA grid spanning the gate layout, with named input and output
        cells. Each clock zone inherits its tile's clocking and synchronization
        delay, including for cells added later. Crossing wires share a zone
        with the wire below and use the larger delay.

    Raises:
        ValueError: If a gate type or orientation is unsupported. The message
            identifies the affected tile.
        OverflowError: If the cell grid exceeds the coordinate range.
    """

def apply_sim7_mol_library(
    layout: mnt.pyfiction.layouts.cartesian_gate_layout, on_progress: Callable[[str, int, int], None] | None = None
) -> mnt.pyfiction.mol_qca.mol_qca_layout:
    """
    Map a Cartesian gate layout to molecular QCA cells with the SIM(7) library.

    Args:
        layout: Cartesian gate layout to map.
        on_progress: Optional callable receiving ``(task, completed, total)``
            as objects are mapped.

    Returns:
        A molecular QCA grid spanning the gate layout, with named input and
        output cells. Cell types encode the library's clock phases.

    Raises:
        ValueError: If a gate type or orientation is unsupported. The message
            identifies the affected tile.
        OverflowError: If the cell grid exceeds the coordinate range.
    """

def apply_topolinano_library(
    layout: mnt.pyfiction.layouts.shifted_cartesian_gate_layout,
    on_progress: Callable[[str, int, int], None] | None = None,
) -> mnt.pyfiction.inml.inml_layout:
    """
    Map a shifted Cartesian gate layout to iNML cells with ToPoliNano.

    Args:
        layout: Shifted Cartesian gate layout with staggered columns.
        on_progress: Optional callable receiving ``(task, completed, total)``
            as objects are mapped.

    Returns:
        An iNML grid spanning the gate layout, with named input and output
        cells. Its clock zones follow the gate layout's clocking scheme.

    Raises:
        ValueError: If the layout shifts rows or a gate type or orientation
            is unsupported.
        OverflowError: If the cell grid exceeds the coordinate range.
    """

def apply_bestagon_library(
    layout: mnt.pyfiction.layouts.hexagonal_gate_layout, on_progress: Callable[[str, int, int], None] | None = None
) -> mnt.pyfiction.sidb.sidb_layout:
    """
    Map a pointy-top hexagonal gate layout to SiDBs with Bestagon.

    Args:
        layout: Hexagonal gate layout with staggered rows.
        on_progress: Optional callable receiving ``(task, completed, total)``
            as objects are mapped.

    Returns:
        An SiDB layout on the H-Si(100)-2x1 surface.

    Raises:
        ValueError: If the layout shifts columns or a gate type or orientation
            is unsupported.
        OverflowError: If a mapped cell exceeds the coordinate range.
    """

class graph_coloring_engine(enum.Enum):
    """Algorithms for coloring the graph of intersecting candidate routes."""

    MCS = 0
    """Use maximum cardinality search, optimal for chordal graphs."""

    DSATUR = 1
    """Choose vertices by saturation degree, optimal for bipartite graphs."""

    LMXRLF = 2
    """Use the randomized LMXRLF coloring heuristic."""

    TABUCOL = 3
    """
    Use bounded tabu search. This engine is unavailable in ``color_routing``.
    """

    SAT = 4
    """Use a SAT solver to find an optimal coloring."""

@overload
def color_routing(
    layout: mnt.pyfiction.layouts.cartesian_gate_layout,
    objectives: Sequence[
        tuple[
            mnt.pyfiction.layouts.coordinate | tuple[int, int] | tuple[int, int, int],
            mnt.pyfiction.layouts.coordinate | tuple[int, int] | tuple[int, int, int],
            int,
        ]
    ],
    *,
    conduct_partial_routing: bool = False,
    crossings: bool = False,
    path_limit: int | None = None,
    engine: graph_coloring_engine = ...,
    partial_sat: bool = False,
) -> bool: ...
@overload
def color_routing(
    layout: mnt.pyfiction.layouts.shifted_cartesian_gate_layout,
    objectives: Sequence[
        tuple[
            mnt.pyfiction.layouts.coordinate | tuple[int, int] | tuple[int, int, int],
            mnt.pyfiction.layouts.coordinate | tuple[int, int] | tuple[int, int, int],
            int,
        ]
    ],
    *,
    conduct_partial_routing: bool = False,
    crossings: bool = False,
    path_limit: int | None = None,
    engine: graph_coloring_engine = ...,
    partial_sat: bool = False,
) -> bool: ...
@overload
def color_routing(
    layout: mnt.pyfiction.layouts.hexagonal_gate_layout,
    objectives: Sequence[
        tuple[
            mnt.pyfiction.layouts.coordinate | tuple[int, int] | tuple[int, int, int],
            mnt.pyfiction.layouts.coordinate | tuple[int, int] | tuple[int, int, int],
            int,
        ]
    ],
    *,
    conduct_partial_routing: bool = False,
    crossings: bool = False,
    path_limit: int | None = None,
    engine: graph_coloring_engine = ...,
    partial_sat: bool = False,
) -> bool:
    """
    Route connections in place by coloring the graph of intersecting paths.

    Args:
        layout: Gate layout to update.
        objectives: Sequence of ``(source, target, input_index)`` tuples, as
            returned by ``extract_routing_objectives``. Each tuple requires a
            distinct destination input. Partial routing can satisfy at most
            one request per input, even for identical tuples.
        conduct_partial_routing: Keep partial routes when a full routing
            cannot be found. Defaults to False.
        crossings: Permit crossings on free, unobstructed layers. Defaults to False.
        path_limit: Maximum number of shortest paths per objective. None
            considers every path. Zero skips path generation and endpoint checks.
        engine: Graph coloring algorithm. Defaults to ``graph_coloring_engine.SAT``.
        partial_sat: Let the SAT solver consider incomplete solutions.

    Returns:
        True if all connections were routed or partial routing was enabled,
        otherwise False. A False result leaves the layout unchanged. Partial
        routing skips paths whose wire positions cannot be reserved. The router
        does not retry other crossing orders. A route application error rolls
        back earlier paths in the batch.

    Raises:
        ValueError: A checked endpoint lies outside the layout, a selected route
            lacks a source or has coinciding endpoints, or the engine is
            ``TABUCOL``, which requires a color bound.
        IndexError: A selected route names an invalid target input.
        RuntimeError: A selected route ends at an empty tile.
    """

class hexagonalization_io_pin_routing_error(RuntimeError):
    """An input or output pin could not be routed to the border."""

class hexagonalization_io_pin_extension_mode(enum.Enum):
    """How to route primary inputs and outputs during hexagonalization."""

    NONE = 0
    """Keep terminal positions after geometry conversion."""

    EXTEND = 1
    """Route terminals to the top or bottom row."""

    EXTEND_PLANAR = 2
    """Route terminals to the top or bottom row without wire crossings."""

class hexagonalization_stats:
    """Conversion time and output geometry from ``hexagonalization``."""

    def __init__(self) -> None:
        """Create an empty statistics object to pass as ``statistics``."""

    @property
    def time_total(self) -> dt.timedelta:
        """Elapsed time as a ``datetime.timedelta``."""

    @property
    def x_size(self) -> int:
        """Width of the resulting layout in tiles."""

    @property
    def y_size(self) -> int:
        """Height of the resulting layout in tiles."""

    @property
    def num_gates(self) -> int:
        """Number of logic gates, excluding primary inputs and outputs."""

    @property
    def num_wires(self) -> int:
        """Number of wire segments, excluding primary inputs and outputs."""

    @property
    def num_crossings(self) -> int:
        """Number of wires crossing occupied ground-layer tiles."""

def hexagonalization(
    layout: mnt.pyfiction.layouts.cartesian_gate_layout,
    *,
    input_pin_extension: hexagonalization_io_pin_extension_mode = ...,
    output_pin_extension: hexagonalization_io_pin_extension_mode = ...,
    on_progress: Callable[[str, int, int], None] | None = None,
    statistics: hexagonalization_stats | None = None,
) -> mnt.pyfiction.layouts.hexagonal_gate_layout:
    """
    Convert a 2DDWave Cartesian layout to an even-row hexagonal layout.

    Args:
        layout: Cartesian gate layout to convert.
        input_pin_extension: How to extend inputs to the top row. Disabled by default.
        output_pin_extension: How to extend outputs to the bottom row. Disabled by default.
        on_progress: Optional callable receiving ``(task, completed, total)``
            during mapping and pin extension.
        statistics: Optional ``hexagonalization_stats`` object to update.

    Returns:
        A new hexagonal gate layout with the requested pin extensions.

    Raises:
        ValueError: If clocking differs from 2DDWave or an object lies outside
            the layout.
        OverflowError: If the transformed layout exceeds the coordinate range.
        hexagonalization_io_pin_routing_error: If an extended pin cannot be routed.
    """

class post_layout_optimization_stats:
    """Changes in layout size and wiring from ``post_layout_optimization``."""

    def __init__(self) -> None:
        """Create an empty statistics object to pass as ``statistics``."""

    @property
    def time_total(self) -> dt.timedelta:
        """Elapsed time as a ``datetime.timedelta``."""

    @property
    def x_size_before(self) -> int:
        """Original width in tiles."""

    @property
    def y_size_before(self) -> int:
        """Original height in tiles."""

    @property
    def x_size_after(self) -> int:
        """Width in tiles after optimization."""

    @property
    def y_size_after(self) -> int:
        """Height in tiles after optimization."""

    @property
    def area_improvement(self) -> float:
        """
        Area reduction in percent, rounded to two decimals. Zero if the original area was zero.
        """

    @property
    def num_wires_before(self) -> int:
        """Original number of wire segments."""

    @property
    def num_wires_after(self) -> int:
        """Number of wire segments after optimization."""

    @property
    def num_crossings_before(self) -> int:
        """Original number of wire crossings."""

    @property
    def num_crossings_after(self) -> int:
        """Number of wire crossings after optimization."""

def post_layout_optimization(
    layout: mnt.pyfiction.layouts.cartesian_gate_layout,
    *,
    max_gate_relocations: int | None = None,
    optimize_pos_only: bool = False,
    planar_optimization: bool = False,
    timeout: int = ...,
    on_progress: Callable[[str, int, int], None] | None = None,
    statistics: post_layout_optimization_stats | None = None,
) -> None:
    """
    Relocate gates and reroute wires to shrink a layout in place.

    Args:
        layout: Cartesian gate layout with 2DDWave clocking.
        max_gate_relocations: Attempt budget per non-output gate, checked after
            each diagonal. None uses the layout area. Zero skips the gate search
            but still allows wire reduction and final output placement, which
            can move outputs and insert wires.
        optimize_pos_only: Restrict relocation to primary outputs.
        planar_optimization: Only move gates when rewiring requires no crossings.
        timeout: Budget in milliseconds. Finishing an optimization step
            can take the runtime past this limit.
        on_progress: Optional callable receiving ``(task, completed, total)``
            for relocations and wire reduction.
        statistics: Optional ``post_layout_optimization_stats`` object to update.

    Raises:
        ValueError: If the layout lacks 2DDWave clocking, an object lies outside
            its bounds, a routing chain is disconnected or cyclic, or a wiring
            cut selects an object that must be retained.
        OverflowError: If the layout leaves no room for routing coordinates.
    """

class wiring_reduction_stats:
    """Changes in area and wire count from ``wiring_reduction``."""

    def __init__(self) -> None:
        """Create an empty statistics object to pass as ``statistics``."""

    @property
    def time_total(self) -> dt.timedelta:
        """Elapsed time as a ``datetime.timedelta``."""

    @property
    def x_size_before(self) -> int:
        """Original width in tiles."""

    @property
    def y_size_before(self) -> int:
        """Original height in tiles."""

    @property
    def x_size_after(self) -> int:
        """Width in tiles after optimization."""

    @property
    def y_size_after(self) -> int:
        """Height in tiles after optimization."""

    @property
    def num_wires_before(self) -> int:
        """Original number of wire segments."""

    @property
    def num_wires_after(self) -> int:
        """Number of wire segments after optimization."""

    @property
    def wiring_improvement(self) -> float:
        """
        Wire reduction in percent, rounded to two decimals. Zero if there were no wires.
        """

    @property
    def area_improvement(self) -> float:
        """
        Area reduction in percent, rounded to two decimals. Zero if the original area was zero.
        """

def wiring_reduction(
    layout: mnt.pyfiction.layouts.cartesian_gate_layout,
    *,
    timeout: int = ...,
    on_progress: Callable[[str, int, int], None] | None = None,
    statistics: wiring_reduction_stats | None = None,
) -> None:
    """
    Shorten wires in place by rerouting paths with A*.

    Args:
        layout: Cartesian gate layout with 2DDWave clocking.
        timeout: Budget in milliseconds. Completing a routing step can take
            the runtime past this limit.
        on_progress: Optional callable receiving ``(task, completed, total)``
            for the paths processed. The total is zero because the number of
            paths is unknown.
        statistics: Optional ``wiring_reduction_stats`` object to update.

    Raises:
        ValueError: If the layout lacks 2DDWave clocking, has objects outside
            its bounds, or a proposed cut encounters a cyclic wire chain or
            an object that must be retained.
        OverflowError: If the layout leaves no room for routing coordinates.
    """

@overload
def is_crossable_wire(
    lyt: mnt.pyfiction.layouts.cartesian_gate_layout,
    src: mnt.pyfiction.layouts.coordinate | tuple[int, int] | tuple[int, int, int],
    successor: mnt.pyfiction.layouts.coordinate | tuple[int, int] | tuple[int, int, int],
) -> bool: ...
@overload
def is_crossable_wire(
    lyt: mnt.pyfiction.layouts.shifted_cartesian_gate_layout,
    src: mnt.pyfiction.layouts.coordinate | tuple[int, int] | tuple[int, int, int],
    successor: mnt.pyfiction.layouts.coordinate | tuple[int, int] | tuple[int, int, int],
) -> bool: ...
@overload
def is_crossable_wire(
    lyt: mnt.pyfiction.layouts.hexagonal_gate_layout,
    src: mnt.pyfiction.layouts.coordinate | tuple[int, int] | tuple[int, int, int],
    successor: mnt.pyfiction.layouts.coordinate | tuple[int, int] | tuple[int, int, int],
) -> bool:
    """
    Check whether a route can cross an adjacent wire.

    Args:
        lyt: Gate layout containing the candidate wire.
        src: Current route coordinate.
        successor: Adjacent coordinate to check for a crossing.

    Returns:
        True if the wire has incoming and outgoing signals and can be crossed
        from ``src``. When already on the crossing layer, the route cannot
        follow the wire from the tile beneath ``src``.
    """

@overload
def route_path(
    layout: mnt.pyfiction.layouts.cartesian_gate_layout,
    path: Sequence[mnt.pyfiction.layouts.coordinate | tuple[int, int] | tuple[int, int, int]],
    destination: mnt.pyfiction.layouts.layout_input_port,
) -> None: ...
@overload
def route_path(
    layout: mnt.pyfiction.layouts.shifted_cartesian_gate_layout,
    path: Sequence[mnt.pyfiction.layouts.coordinate | tuple[int, int] | tuple[int, int, int]],
    destination: mnt.pyfiction.layouts.layout_input_port,
) -> None: ...
@overload
def route_path(
    layout: mnt.pyfiction.layouts.hexagonal_gate_layout,
    path: Sequence[mnt.pyfiction.layouts.coordinate | tuple[int, int] | tuple[int, int, int]],
    destination: mnt.pyfiction.layouts.layout_input_port,
) -> None:
    """
    Connect one destination input by placing wires along a path.

    Other destination inputs keep their connections. An occupied intermediate
    tile uses the crossing layer above it when available. The route checks
    all placements before changing the layout. If allocation fails, it
    removes any wires it just added.

    Args:
        layout: Gate layout to modify.
        path: Sequence of coordinates from the source object to the destination
            object, including both endpoints.
        destination: Input port of the object at the last coordinate.

    Raises:
        ValueError: If an endpoint is missing or mismatched, the path has
            fewer than two coordinates, or a wire position is unavailable
            or repeated.
        IndexError: If the destination input index is outside the object's arity.
    """

@overload
def extract_routing_objectives(
    layout: mnt.pyfiction.layouts.cartesian_gate_layout,
) -> list[tuple[mnt.pyfiction.layouts.coordinate, mnt.pyfiction.layouts.coordinate, int]]: ...
@overload
def extract_routing_objectives(
    layout: mnt.pyfiction.layouts.shifted_cartesian_gate_layout,
) -> list[tuple[mnt.pyfiction.layouts.coordinate, mnt.pyfiction.layouts.coordinate, int]]: ...
@overload
def extract_routing_objectives(
    layout: mnt.pyfiction.layouts.hexagonal_gate_layout,
) -> list[tuple[mnt.pyfiction.layouts.coordinate, mnt.pyfiction.layouts.coordinate, int]]:
    """
    Recover the connections needed to reroute a layout.

    The traversal follows single-sink wires between gates, fanouts, and
    terminals. Disconnected inputs are skipped without renumbering later inputs.

    Args:
        layout: Gate layout to inspect.

    Returns:
        A list of ``(source, target, input_index)`` tuples with endpoint
        coordinates and the zero-based input index at the target.

    Raises:
        ValueError: If an intermediate wire chain contains a cycle.
    """

@overload
def clear_routing(lyt: mnt.pyfiction.layouts.cartesian_gate_layout) -> None: ...
@overload
def clear_routing(lyt: mnt.pyfiction.layouts.shifted_cartesian_gate_layout) -> None: ...
@overload
def clear_routing(lyt: mnt.pyfiction.layouts.hexagonal_gate_layout) -> None:
    """
    Remove intermediate wires and disconnect all remaining inputs in place.

    Gates, fanouts, and terminals keep their IDs, positions, and input numbering.
    Call ``extract_routing_objectives`` first to save the connections.

    Args:
        lyt: Gate layout to clear.
    """

@overload
def place(
    lyt: mnt.pyfiction.layouts.cartesian_gate_layout,
    t: mnt.pyfiction.layouts.coordinate | tuple[int, int] | tuple[int, int, int],
    ntk: mnt.pyfiction.networks.technology_network,
    n: int,
) -> mnt.pyfiction.layouts.layout_object_id: ...
@overload
def place(
    lyt: mnt.pyfiction.layouts.cartesian_gate_layout,
    t: mnt.pyfiction.layouts.coordinate | tuple[int, int] | tuple[int, int, int],
    ntk: mnt.pyfiction.networks.technology_network,
    n: int,
    a: mnt.pyfiction.layouts.layout_object_id,
) -> mnt.pyfiction.layouts.layout_object_id: ...
@overload
def place(
    lyt: mnt.pyfiction.layouts.cartesian_gate_layout,
    t: mnt.pyfiction.layouts.coordinate | tuple[int, int] | tuple[int, int, int],
    ntk: mnt.pyfiction.networks.technology_network,
    n: int,
    a: mnt.pyfiction.layouts.layout_object_id,
    b: mnt.pyfiction.layouts.layout_object_id,
    c: bool | None,
) -> mnt.pyfiction.layouts.layout_object_id: ...
@overload
def place(
    lyt: mnt.pyfiction.layouts.cartesian_gate_layout,
    t: mnt.pyfiction.layouts.coordinate | tuple[int, int] | tuple[int, int, int],
    ntk: mnt.pyfiction.networks.technology_network,
    n: int,
    a: mnt.pyfiction.layouts.layout_object_id,
    b: mnt.pyfiction.layouts.layout_object_id,
    c: mnt.pyfiction.layouts.layout_object_id,
) -> mnt.pyfiction.layouts.layout_object_id: ...
@overload
def place(
    lyt: mnt.pyfiction.layouts.shifted_cartesian_gate_layout,
    t: mnt.pyfiction.layouts.coordinate | tuple[int, int] | tuple[int, int, int],
    ntk: mnt.pyfiction.networks.technology_network,
    n: int,
) -> mnt.pyfiction.layouts.layout_object_id: ...
@overload
def place(
    lyt: mnt.pyfiction.layouts.shifted_cartesian_gate_layout,
    t: mnt.pyfiction.layouts.coordinate | tuple[int, int] | tuple[int, int, int],
    ntk: mnt.pyfiction.networks.technology_network,
    n: int,
    a: mnt.pyfiction.layouts.layout_object_id,
) -> mnt.pyfiction.layouts.layout_object_id: ...
@overload
def place(
    lyt: mnt.pyfiction.layouts.shifted_cartesian_gate_layout,
    t: mnt.pyfiction.layouts.coordinate | tuple[int, int] | tuple[int, int, int],
    ntk: mnt.pyfiction.networks.technology_network,
    n: int,
    a: mnt.pyfiction.layouts.layout_object_id,
    b: mnt.pyfiction.layouts.layout_object_id,
    c: bool | None,
) -> mnt.pyfiction.layouts.layout_object_id: ...
@overload
def place(
    lyt: mnt.pyfiction.layouts.shifted_cartesian_gate_layout,
    t: mnt.pyfiction.layouts.coordinate | tuple[int, int] | tuple[int, int, int],
    ntk: mnt.pyfiction.networks.technology_network,
    n: int,
    a: mnt.pyfiction.layouts.layout_object_id,
    b: mnt.pyfiction.layouts.layout_object_id,
    c: mnt.pyfiction.layouts.layout_object_id,
) -> mnt.pyfiction.layouts.layout_object_id: ...
@overload
def place(
    lyt: mnt.pyfiction.layouts.hexagonal_gate_layout,
    t: mnt.pyfiction.layouts.coordinate | tuple[int, int] | tuple[int, int, int],
    ntk: mnt.pyfiction.networks.technology_network,
    n: int,
) -> mnt.pyfiction.layouts.layout_object_id:
    """
    Place a network input on a gate layout, preserving its name.

    Args:
        lyt: Gate layout to modify.
        t: Unoccupied destination tile.
        ntk: Technology network containing the input.
        n: Primary input node in the network.

    Returns:
        The new input's layout object ID.

    Raises:
        ValueError: If the tile is occupied or the node is not a primary input.
    """

@overload
def place(
    lyt: mnt.pyfiction.layouts.hexagonal_gate_layout,
    t: mnt.pyfiction.layouts.coordinate | tuple[int, int] | tuple[int, int, int],
    ntk: mnt.pyfiction.networks.technology_network,
    n: int,
    a: mnt.pyfiction.layouts.layout_object_id,
) -> mnt.pyfiction.layouts.layout_object_id:
    """
    Place a buffer or inverter with one connected input.

    Args:
        lyt: Gate layout to modify.
        t: Unoccupied destination tile.
        ntk: Technology network defining the gate.
        n: Buffer or inverter node in the network.
        a: Layout object ID supplying the input.

    Returns:
        The new gate's layout object ID.

    Raises:
        ValueError: If the tile is occupied, the source is invalid, or the
            node is neither a buffer nor an inverter.
    """

@overload
def place(
    lyt: mnt.pyfiction.layouts.hexagonal_gate_layout,
    t: mnt.pyfiction.layouts.coordinate | tuple[int, int] | tuple[int, int, int],
    ntk: mnt.pyfiction.networks.technology_network,
    n: int,
    a: mnt.pyfiction.layouts.layout_object_id,
    b: mnt.pyfiction.layouts.layout_object_id,
    c: bool | None,
) -> mnt.pyfiction.layouts.layout_object_id:
    """
    Place a gate with two source objects and a constant or None.

    Args:
        lyt: Gate layout to modify.
        t: Unoccupied destination tile.
        ntk: Technology network defining the gate.
        n: Node to implement.
        a: Layout object ID supplying the first input.
        b: Layout object ID supplying the second input.
        c: Pass None for a two-input function. For a three-input function,
            pass a Boolean to replace the last constant input, or the third
            input if none is constant. A majority becomes AND for False and
            OR for True.

    Returns:
        The new gate's layout object ID.

    Raises:
        ValueError: If the tile is occupied, a source is invalid, the function
            is unsupported, or the constant is incompatible with the function.
    """

@overload
def place(
    lyt: mnt.pyfiction.layouts.hexagonal_gate_layout,
    t: mnt.pyfiction.layouts.coordinate | tuple[int, int] | tuple[int, int, int],
    ntk: mnt.pyfiction.networks.technology_network,
    n: int,
    a: mnt.pyfiction.layouts.layout_object_id,
    b: mnt.pyfiction.layouts.layout_object_id,
    c: mnt.pyfiction.layouts.layout_object_id,
) -> mnt.pyfiction.layouts.layout_object_id:
    """
    Place a majority gate or truth-table gate with three connected inputs.

    Args:
        lyt: Gate layout to modify.
        t: Unoccupied destination tile.
        ntk: Technology network defining the gate.
        n: Node to implement.
        a: Layout object ID supplying the first input.
        b: Layout object ID supplying the second input.
        c: Layout object ID supplying the third input.

    Returns:
        The new gate's layout object ID.

    Raises:
        ValueError: If the tile is occupied, a source is invalid, or the
            function cannot be placed with three inputs.
    """
