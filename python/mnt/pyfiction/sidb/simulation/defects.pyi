# Copyright (c) 2018 - 2023 Marcel Walter
# Copyright (c) 2023 - present Chair for Design Automation, Technical University of Munich
# All rights reserved.
#
# SPDX-License-Identifier: MIT
#
# Licensed under the MIT License

"""Evaluate how surface defects affect SiDB operation."""

import datetime as dt
import enum
from collections.abc import Callable, Sequence
from collections.abc import Set as AbstractSet

import mnt.pyfiction.sidb
import mnt.pyfiction.sidb.simulation
import mnt.pyfiction.sidb.simulation.logic
import mnt.pyfiction.synthesis

class dimer_displacement_policy(enum.Enum):
    """Allowed movement of an SiDB relative to its original dimer."""

    STAY_ON_ORIGINAL_DIMER = 0
    """
    Restrict row shifts to the original pair of rows. Column shifts remain possible.
    """

    ALLOW_OTHER_DIMER = 1
    """Allow the SiDB to move to another dimer."""

class displacement_analysis_mode(enum.Enum):
    """How to select displaced layouts for analysis."""

    EXHAUSTIVE = 0
    """Analyze all displaced layouts."""

    RANDOM = 1
    """Analyze a random fraction of the displaced layouts."""

class displacement_robustness_domain_stats:
    """
    Runtime and counts by operational verdict for displaced layouts.

    When filtering applies, ``FILTER_ONLY`` skips simulation and can yield false
    positives. Kink rejection can classify a layout as non-operational even
    when its outputs match the specification.
    """

    def __init__(self) -> None:
        """Initialize the runtime and both counts to zero."""

    @property
    def time_total(self) -> dt.timedelta:
        """
        Total analysis time as a datetime.timedelta. Use total_seconds() for seconds.
        """

    @time_total.setter
    def time_total(self, arg: dt.timedelta, /) -> None: ...
    @property
    def num_operational_sidb_displacements(self) -> int:
        """Number of displaced layouts classified as operational."""

    @num_operational_sidb_displacements.setter
    def num_operational_sidb_displacements(self, arg: int, /) -> None: ...
    @property
    def num_non_operational_sidb_displacements(self) -> int:
        """Number of displaced layouts classified as non-operational."""

    @num_non_operational_sidb_displacements.setter
    def num_non_operational_sidb_displacements(self, arg: int, /) -> None: ...

class displacement_robustness_domain:
    """Operational status of each displaced SiDB layout examined."""

    def __init__(self) -> None:
        """Create a domain without any displaced layouts."""

    @property
    def influence_information(
        self,
    ) -> list[tuple[mnt.pyfiction.sidb.sidb_layout, mnt.pyfiction.sidb.simulation.logic.operational_status]]:
        """
        List of (layout, operational_status) pairs for the analyzed displacements.
        """

    @influence_information.setter
    def influence_information(
        self,
        arg: Sequence[tuple[mnt.pyfiction.sidb.sidb_layout, mnt.pyfiction.sidb.simulation.logic.operational_status]],
        /,
    ) -> None: ...

def determine_displacement_robustness_domain(
    layout: mnt.pyfiction.sidb.sidb_layout,
    spec: Sequence[mnt.pyfiction.synthesis.dynamic_truth_table],
    *,
    analysis_mode: displacement_analysis_mode = ...,
    displacement_variations: tuple[int, int] = (1, 0),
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
    fixed_sidbs: AbstractSet[mnt.pyfiction.sidb.lattice_site] | None = None,
    dimer_policy: dimer_displacement_policy = ...,
    number_of_threads: int | None = None,
    on_progress: Callable[[str, int, int], None] | None = None,
    stats: displacement_robustness_domain_stats | None = None,
    percentage_of_analyzed_displaced_layouts: float = 1.0,
) -> displacement_robustness_domain:
    """
    Determine which displacements preserve the gate function.

    Args:
        layout: Original SiDB gate layout.
        spec: One truth table per output, all with the same number of inputs.
        analysis_mode: Select exhaustive analysis or random sampling.
        displacement_variations: Maximum displacement in each direction as a pair
            (columns, rows). Each row is a single SiDB row, indexed by ``2 * y + z``.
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
        strategy_to_analyze_operational_status: How to combine filtering and simulation.
        fixed_sidbs: Set of sites to keep fixed, or None for no fixed sites.
        dimer_policy: Whether row shifts can cross dimer boundaries. This does
            not restrict column shifts.
        number_of_threads: Worker count. None uses the available hardware threads and zero selects one worker.
        on_progress: Optional callback receiving (task, completed, total).
            Counts analyzed displaced layouts. A zero total means the total is unknown.
        stats: A displacement_robustness_domain_stats object to fill in place, or None.
        percentage_of_analyzed_displaced_layouts: Sampling fraction from 0 to 1 inclusive
            for RANDOM mode. At least one combination is tried even for zero.
            Combinations with colliding SiDBs are discarded after sampling.

    Returns:
        A displacement robustness domain containing each analyzed layout and its status.

    Raises:
        ValueError: If the sampling fraction or physical parameters are invalid, distance
            bounds are NaN or reversed, spec is empty or inconsistent, or the simulation
            engine does not support the layout or time budget.
        IndexError: If a displacement exceeds the lattice range or a basis index is invalid.
        TimeoutError: If the total time budget expires.
    """
