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
        epsilon_r: Positive, finite relative permittivity.
        lambda_tf: Positive screening length in nm. Use math.inf to disable screening.
        base_number_detection: Set to automatic_base_number_detection.OFF to force the requested base.
        local_external_potential: Mapping from lattice sites to applied potentials in V, or None for no local bias.
        global_potential: Additional potential in V at every SiDB.
        on_progress: Callback called with (task, completed, total), or None to skip progress reports.

    Returns:
        A simulation result containing all valid distributions and their energies.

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

    Args:
        lyt: SiDB layout to simulate.
        base: Accepts 2 or 3. QuickSim searches only negative and neutral states in either case.
        mu_minus: Finite neutral-to-negative transition energy in eV.
        epsilon_r: Positive, finite relative permittivity.
        lambda_tf: Positive screening length in nm. Use math.inf to disable screening.
        iteration_steps: Number of search iterations.
        alpha: Minimum distance from negative SiDBs as a fraction of the largest candidate distance.
        number_threads: Number of workers, or None to use the available hardware threads.
        timeout: Time budget in milliseconds.
        on_progress: Callback called with (task, completed, total), or None to skip progress reports.
        on_worker_progress: Callback called with (worker, count, description, completed, total, active),
            or None to skip worker reports.

    Returns:
        A simulation result with the physically valid distributions found, or None
        if the layout is empty or has charged defects, iteration_steps is zero,
        the search times out, or no valid distribution is found.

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

    The search space grows exponentially with the number of SiDBs.

    Args:
        lyt: SiDB layout to simulate.
        base: Number of charge states. Use 2 for negative and neutral, or 3 to include positive charges.
        mu_minus: Finite neutral-to-negative transition energy in eV.
        epsilon_r: Positive, finite relative permittivity.
        lambda_tf: Positive screening length in nm. Use math.inf to disable screening.
        on_progress: Callback called with (task, completed, total), or None to skip progress reports.

    Returns:
        A simulation result containing all valid distributions and their energies.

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

    Args:
        lyt: SiDB layout to simulate.
        base: Number of charge states. Use 2 for negative and neutral, or 3 to include positive charges.
        mu_minus: Finite neutral-to-negative transition energy in eV.
        epsilon_r: Positive, finite relative permittivity.
        lambda_tf: Positive screening length in nm. Use math.inf to disable screening.
        local_external_potential: Mapping from lattice sites to applied potentials in V, or None for no local bias.
        global_potential: Additional potential in V at every SiDB.
        num_overlapping_witnesses_limit_gss: Maximum number of overlapping witnesses to consider
            when pruning the ground state space.
        available_threads: Number of workers for unfolding, or None to use available hardware threads.
        report_gss_stats: Set to ground_state_space_reporting.ON to print pruning statistics.
        on_progress: Callback called with (task, completed, total), or None to skip progress reports.
        on_worker_progress: Callback called with (worker, count, description, completed, total, active),
            or None to skip worker reports.
        validity_witness_partitioning_max_cluster_size_gss: Largest cluster for which to partition
            validity witnesses during ground state space construction.

    Returns:
        A simulation result containing the charge distributions found and their energies.

    Raises:
        ValueError: If base is not 2 or 3, mu_minus is nonfinite, epsilon_r is nonpositive
            or nonfinite, or lambda_tf is nonpositive or NaN.
        IndexError: If a site has an invalid lattice basis index.
    """
