# Copyright (c) 2018 - 2023 Marcel Walter
# Copyright (c) 2023 - present Chair for Design Automation, Technical University of Munich
# All rights reserved.
#
# SPDX-License-Identifier: MIT
#
# Licensed under the MIT License

"""Simulate the charge configurations of SiDB layouts."""

import enum
from collections.abc import Callable, Mapping

import mnt.pyfiction.sidb
import mnt.pyfiction.sidb.simulation

class automatic_base_number_detection(enum.Enum):
    """How QuickExact selects the number of charge states."""

    ON = 0
    """Use three states if positive charges are possible and two otherwise."""

    OFF = 1
    """Use the requested base without checking for positive charges."""

def quickexact(
    lyt: mnt.pyfiction.sidb.sidb_layout,
    *,
    base: int = 3,
    mu_minus: float = -0.32,
    epsilon_r: float = 5.6,
    lambda_tf: float = 5.0,
    base_number_detection: automatic_base_number_detection = ...,
    local_external_potential: Mapping[mnt.pyfiction.sidb.lattice_site, float] | None = None,
    global_potential: float = 0.0,
    on_progress: Callable[[str, int, int], None] | None = None,
) -> mnt.pyfiction.sidb.simulation.sidb_simulation_result:
    """
    Find all physically valid charge distributions with QuickExact.

    Args:
        lyt: SiDB layout to simulate.
        base: Number of charge states. Use 2 for negative and neutral, or 3 to include positive charges.
        mu_minus: Finite neutral-to-negative transition energy in eV.
        epsilon_r: Positive, finite relative permittivity (dimensionless).
        lambda_tf: Positive Thomas-Fermi screening length in nm. Use math.inf to disable screening.
        base_number_detection: By default, use three charge states only when positive
            charges are possible. Set automatic_base_number_detection.OFF to force the requested base.
        local_external_potential: Map each biased SiDB or charged defect site to its
            applied potential in V, or pass None for no local bias.
        global_potential: Additional potential in V at every SiDB.
        on_progress: Optional callback receiving (task, completed, total).
            Counts enumerated charge configurations. A zero total means the total is unknown.

    Returns:
        A simulation result containing all valid distributions and their energies in eV.

    Raises:
        ValueError: If base is not 2 or 3, mu_minus is nonfinite, epsilon_r is nonpositive
            or nonfinite, or lambda_tf is nonpositive or NaN.
        IndexError: If a site has an invalid lattice basis index.
    """

def quicksim(
    lyt: mnt.pyfiction.sidb.sidb_layout,
    *,
    base: int = 3,
    mu_minus: float = -0.32,
    epsilon_r: float = 5.6,
    lambda_tf: float = 5.0,
    iteration_steps: int = 80,
    alpha: float = 0.7,
    number_threads: int | None = None,
    timeout: int = ...,
    on_progress: Callable[[str, int, int], None] | None = None,
    on_worker_progress: Callable[[int, int, str, int, int, bool], None] | None = None,
) -> mnt.pyfiction.sidb.simulation.sidb_simulation_result | None:
    """
    Search for low-energy charge distributions with the QuickSim heuristic.

    Starting from SiDBs that must be negative, QuickSim adds negative charges
    to randomly chosen neutral SiDBs far enough from existing negative charges.
    It keeps physically valid intermediate states and can miss ground states.

    Args:
        lyt: SiDB layout to simulate.
        base: Accepts 2 or 3. QuickSim searches only negative and neutral states in either case.
        mu_minus: Finite neutral-to-negative transition energy in eV.
        epsilon_r: Positive, finite relative permittivity (dimensionless).
        lambda_tf: Positive Thomas-Fermi screening length in nm. Use math.inf to disable screening.
        iteration_steps: Requested number of search iterations. For a positive request, each
            worker runs up to max(1, iteration_steps // worker_count) iterations.
        alpha: Minimum distance from negative SiDBs as a fraction of the largest candidate distance.
        number_threads: Worker count. None uses the available hardware threads and zero selects one worker.
        timeout: Time budget in milliseconds, unlimited by default.
        on_progress: Optional callback receiving (task, completed, total).
            Counts search iterations. A zero total means the total is unknown.
        on_worker_progress: Optional callback receiving (worker, count, description,
            completed, total, active). Worker IDs start at zero. A zero total means unknown work.

    Returns:
        A simulation result with the physically valid distributions found and
        their energies in eV. Returns None if the layout is empty or has charged
        defects, iteration_steps is zero, the search times out, or no valid
        distribution is found.

    Raises:
        ValueError: If base is not 2 or 3, mu_minus is nonfinite, epsilon_r is nonpositive
            or nonfinite, or lambda_tf is nonpositive or NaN.
        IndexError: If a site has an invalid lattice basis index.
    """

def exhaustive_ground_state_simulation(
    lyt: mnt.pyfiction.sidb.sidb_layout,
    *,
    base: int = 3,
    mu_minus: float = -0.32,
    epsilon_r: float = 5.6,
    lambda_tf: float = 5.0,
    on_progress: Callable[[str, int, int], None] | None = None,
) -> mnt.pyfiction.sidb.simulation.sidb_simulation_result:
    """
    Enumerate all charge configurations and keep the physically valid ones.

    The search includes charged surface defects and grows exponentially
    with the number of SiDBs.

    Args:
        lyt: SiDB layout to simulate.
        base: Number of charge states. Use 2 for negative and neutral, or 3 to include positive charges.
        mu_minus: Finite neutral-to-negative transition energy in eV.
        epsilon_r: Positive, finite relative permittivity (dimensionless).
        lambda_tf: Positive Thomas-Fermi screening length in nm. Use math.inf to disable screening.
        on_progress: Optional callback receiving (task, completed, total).
            Counts enumerated charge configurations. A zero total means the total is unknown.

    Returns:
        A simulation result containing all valid distributions and their energies in eV.

    Raises:
        ValueError: If base is not 2 or 3, mu_minus is nonfinite, epsilon_r is nonpositive
            or nonfinite, or lambda_tf is nonpositive or NaN.
        IndexError: If a site has an invalid lattice basis index.
    """

class ground_state_space_reporting(enum.Enum):
    """Control the output of ClusterComplete ground state space statistics."""

    ON = 0
    """Print statistics to standard output."""

    OFF = 1
    """Suppress statistics."""

def clustercomplete(
    lyt: mnt.pyfiction.sidb.sidb_layout,
    *,
    base: int = 3,
    mu_minus: float = -0.32,
    epsilon_r: float = 5.6,
    lambda_tf: float = 5.0,
    local_external_potential: Mapping[mnt.pyfiction.sidb.lattice_site, float] | None = None,
    global_potential: float = 0.0,
    num_overlapping_witnesses_limit_gss: int = 6,
    available_threads: int | None = None,
    report_gss_stats: ground_state_space_reporting = ...,
    on_progress: Callable[[str, int, int], None] | None = None,
    on_worker_progress: Callable[[int, int, str, int, int, bool], None] | None = None,
    validity_witness_partitioning_max_cluster_size_gss: int = 6,
) -> mnt.pyfiction.sidb.simulation.sidb_simulation_result:
    """
    Simulate an SiDB layout by partitioning it into clusters with ClusterComplete.

    This exact search prunes configurations that cannot satisfy population
    stability before unfolding the remaining clusters. Larger witness limits
    can reduce unfolding work at the cost of more expensive pruning.

    Args:
        lyt: SiDB layout to simulate.
        base: Number of charge states. Use 2 for negative and neutral, or 3 to include positive charges.
        mu_minus: Finite neutral-to-negative transition energy in eV.
        epsilon_r: Positive, finite relative permittivity (dimensionless).
        lambda_tf: Positive Thomas-Fermi screening length in nm. Use math.inf to disable screening.
        local_external_potential: Map each biased SiDB or charged defect site to its
            applied potential in V, or pass None for no local bias.
        global_potential: Additional potential in V at every SiDB.
        num_overlapping_witnesses_limit_gss: Maximum number of overlapping witnesses to consider
            when pruning the ground state space. Partitioning can take factorial time
            in the number of overlapping witnesses.
        available_threads: Worker count for unfolding. None uses the available hardware threads
            and zero selects a single worker.
        report_gss_stats: Set to ground_state_space_reporting.ON to print pruning statistics
            to standard output. Reporting is off by default.
        on_progress: Optional callback receiving (task, completed, total).
            Counts unfolded charge space compositions. A zero total means the total is unknown.
        on_worker_progress: Optional callback receiving (worker, count, description,
            completed, total, active). Worker IDs start at zero. A zero total means unknown work.
        validity_witness_partitioning_max_cluster_size_gss: Largest cluster for which to partition
            validity witnesses during ground state space construction.

    Returns:
        A simulation result containing all physically valid distributions and their energies in eV.

    Raises:
        ValueError: If base is not 2 or 3, mu_minus is nonfinite, epsilon_r is nonpositive
            or nonfinite, or lambda_tf is nonpositive or NaN.
        IndexError: If a site has an invalid lattice basis index.
    """
