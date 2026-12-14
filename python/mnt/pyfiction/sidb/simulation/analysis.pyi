# Copyright (c) 2018 - 2023 Marcel Walter
# Copyright (c) 2023 - present Chair for Design Automation, Technical University of Munich
# All rights reserved.
#
# SPDX-License-Identifier: MIT
#
# Licensed under the MIT License

"""Analyze physical properties of simulated SiDB layouts."""

import enum
from collections.abc import Callable, Mapping, Sequence
from typing import overload

import mnt.pyfiction.sidb
import mnt.pyfiction.sidb.simulation
import mnt.pyfiction.sidb.simulation.logic
import mnt.pyfiction.synthesis

class state_type(enum.Enum):
    """Classification of a charge configuration for a given input pattern."""

    ACCEPTED = 0
    """
    The configuration implements the specified outputs under the selected kink policy.
    """

    REJECTED = 1
    """
    An output is wrong or the configuration contains a forbidden wire kink.
    """

def calculate_energy_and_state_type_with_kinks_accepted(
    energy_distribution: energy_distribution,
    valid_charge_distributions: Sequence[mnt.pyfiction.sidb.charge_distribution],
    output_bdl_pairs: Sequence[mnt.pyfiction.sidb.simulation.logic.bdl_pair],
    spec: Sequence[mnt.pyfiction.synthesis.dynamic_truth_table],
    input_index: int,
) -> list[tuple[float, state_type]]:
    """
    Classify charge distributions by their outputs while tolerating wire kinks.

    Args:
        energy_distribution: Energy levels to consider.
        valid_charge_distributions: Physically valid configurations for the input pattern.
        output_bdl_pairs: Output pairs in the same order as the truth tables.
        spec: One truth table per output pair.
        input_index: Zero-based input pattern index, valid for every truth table.

    Returns:
        A list of (energy in eV, state_type) pairs in ascending energy order,
        one per matching distribution. An empty list means no energies matched.
    """

def calculate_energy_and_state_type_with_kinks_rejected(
    lyt: mnt.pyfiction.sidb.sidb_layout,
    energy_distribution: energy_distribution,
    valid_charge_distributions: Sequence[mnt.pyfiction.sidb.charge_distribution],
    spec: Sequence[mnt.pyfiction.synthesis.dynamic_truth_table],
    input_index: int,
    input_bdl_wires: Sequence[mnt.pyfiction.sidb.simulation.logic.bdl_wire],
    output_bdl_wires: Sequence[mnt.pyfiction.sidb.simulation.logic.bdl_wire],
) -> list[tuple[float, state_type]]:
    """
    Classify charge distributions and reject wire kinks even when the outputs match.

    Args:
        lyt: SiDB layout for the simulated input pattern.
        energy_distribution: Energy levels to consider.
        valid_charge_distributions: Physically valid configurations for the input pattern.
        spec: Expected output truth tables with the same number of inputs.
        input_index: Zero-based input pattern index.
        input_bdl_wires: Input wires of the layout.
        output_bdl_wires: Output wires in the same order as the truth tables.

    Returns:
        A list of (energy in eV, state_type) pairs in ascending energy order,
        one per matching distribution. An empty list means no energies matched.

    Raises:
        ValueError: If logic validation encounters an empty spec or inconsistent input counts.
        IndexError: If the input index or a lattice basis index is out of range during validation.
    """

def can_positive_charges_occur(
    lyt: mnt.pyfiction.sidb.sidb_layout,
    *,
    base: int = 3,
    mu_minus: float = -0.32,
    epsilon_r: float = 5.6,
    lambda_tf: float = 5.0,
) -> bool:
    """
    Check whether any SiDB can carry positive charge.

    Args:
        lyt: SiDB layout to inspect.
        base: Number of charge states. Use 2 for negative and neutral, or 3 to include positive charges.
        mu_minus: Finite neutral-to-negative transition energy in eV.
        epsilon_r: Positive, finite relative permittivity.
        lambda_tf: Positive screening length in nm. Use math.inf to disable screening.

    Returns:
        True if at least one SiDB can become positively charged, otherwise False.

    Raises:
        ValueError: If base is not 2 or 3, mu_minus is nonfinite, epsilon_r is nonpositive
            or nonfinite, or lambda_tf is nonpositive or NaN.
        IndexError: If a site has an invalid lattice basis index.
    """

class critical_temperature_stats:
    """Simulation statistics for a critical temperature calculation."""

    def __init__(self) -> None:
        """Create an empty set of critical temperature statistics."""

    @property
    def algorithm_name(self) -> str:
        """Name of the algorithm used to find valid charge distributions."""

    @property
    def num_valid_lyt(self) -> int:
        """Number of physically valid charge configurations."""

    @property
    def energy_between_ground_state_and_first_erroneous(self) -> float:
        """
        Energy gap in meV from the ground state to the first erroneous state, or math.inf if absent.
        """

@overload
def critical_temperature_gate_based(
    lyt: mnt.pyfiction.sidb.sidb_layout,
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
    confidence_level: float = 0.99,
    max_temperature: float = 400.0,
    on_progress: Callable[[str, int, int], None] | None = None,
    on_worker_progress: Callable[[int, int, str, int, int, bool], None] | None = None,
    stats: critical_temperature_stats | None = None,
) -> float:
    """
    Find the temperature at which gate operation falls below the requested confidence.

    Args:
        lyt: SiDB gate layout from which to detect input and output wires.
        spec: One truth table per output, all with the same number of inputs.
        timeout: Total time budget in milliseconds. The default is unlimited and zero expires immediately.
        base: Number of charge states. Use 2 for negative and neutral, or 3 to include positive charges.
        mu_minus: Finite neutral-to-negative transition energy in eV.
        epsilon_r: Positive, finite relative permittivity.
        lambda_tf: Positive screening length in nm. Use math.inf to disable screening.
        sim_engine: SiDB simulation engine. QuickSim requires a base of 2.
            ClusterComplete requires an unlimited budget.
        threshold_bdl_interdistance: Adjacent BDL pairs must be closer than this distance in nm.
        minimum_distance: Lower bound in nm on the SiDB separation within a BDL pair.
        maximum_distance: Upper bound in nm on the SiDB separation within a BDL pair.
        input_bdl_config: Encode input bits by perturber presence or distance.
        op_condition: Whether to tolerate or reject kinks along BDL wires.
        strategy_to_analyze_operational_status: How to combine filtering and simulation.
        confidence_level: Minimum probability of correct operation, strictly between 0 and 1.
        max_temperature: Upper limit in K for the search in 0.01 K steps.
        on_progress: Callback called with (task, completed, total), or None to skip progress reports.
        on_worker_progress: Callback called with (worker, count, description, completed, total, active),
            or None to skip worker reports.
        stats: A critical_temperature_stats object to fill in place, or None to discard the statistics.

    Returns:
        The lowest critical temperature across input patterns in K, capped at max_temperature.

    Raises:
        ValueError: If the physical parameters or confidence level are invalid, max_temperature
            is negative, nonfinite, or too large to count in centikelvins, the BDL bounds
            are reversed or NaN, spec is empty or inconsistent, or ClusterComplete has
            a finite time budget.
        IndexError: If a site has an invalid lattice basis index.
        TimeoutError: If the total time budget expires.
    """

@overload
def critical_temperature_gate_based(
    input_pattern_layouts: Sequence[mnt.pyfiction.sidb.sidb_layout],
    spec: Sequence[mnt.pyfiction.synthesis.dynamic_truth_table],
    output_bdl_pairs: Sequence[mnt.pyfiction.sidb.simulation.logic.bdl_pair],
    input_bdl_wires: Sequence[mnt.pyfiction.sidb.simulation.logic.bdl_wire],
    output_bdl_wires: Sequence[mnt.pyfiction.sidb.simulation.logic.bdl_wire],
    *,
    timeout: int = ...,
    base: int = 3,
    mu_minus: float = -0.32,
    epsilon_r: float = 5.6,
    lambda_tf: float = 5.0,
    sim_engine: mnt.pyfiction.sidb.simulation.sidb_simulation_engine = ...,
    minimum_distance: float = 0.75,
    maximum_distance: float = 1.5,
    input_bdl_config: mnt.pyfiction.sidb.simulation.logic.input_bdl_configuration = ...,
    op_condition: mnt.pyfiction.sidb.simulation.logic.operational_condition = ...,
    strategy_to_analyze_operational_status: mnt.pyfiction.sidb.simulation.logic.operational_analysis_strategy = ...,
    confidence_level: float = 0.99,
    max_temperature: float = 400.0,
    on_progress: Callable[[str, int, int], None] | None = None,
    on_worker_progress: Callable[[int, int, str, int, int, bool], None] | None = None,
    stats: critical_temperature_stats | None = None,
) -> float:
    """
    Find the critical temperature of a gate with precomputed input patterns and wires.

    Args:
        input_pattern_layouts: One SiDB layout per input pattern, indexed by pattern number.
        spec: One truth table per output, all with the same number of inputs.
        output_bdl_pairs: One output pair per truth table, in the same order.
        input_bdl_wires: Input wires in input bit order.
        output_bdl_wires: Output wires in truth table order.
        timeout: Total time budget in milliseconds. The default is unlimited and zero expires immediately.
        base: Number of charge states. Use 2 for negative and neutral, or 3 to include positive charges.
        mu_minus: Finite neutral-to-negative transition energy in eV.
        epsilon_r: Positive, finite relative permittivity.
        lambda_tf: Positive screening length in nm. Use math.inf to disable screening.
        sim_engine: SiDB simulation engine. QuickSim requires a base of 2.
            ClusterComplete requires an unlimited budget.
        minimum_distance: Lower bound in nm on the SiDB separation within a BDL pair.
        maximum_distance: Upper bound in nm on the SiDB separation within a BDL pair.
        input_bdl_config: Encode input bits by perturber presence or distance.
        op_condition: Whether to tolerate or reject kinks along BDL wires.
        strategy_to_analyze_operational_status: How to combine filtering and simulation.
        confidence_level: Minimum probability of correct operation, strictly between 0 and 1.
        max_temperature: Upper limit in K for the search in 0.01 K steps.
        on_progress: Callback called with (task, completed, total), or None to skip progress reports.
        on_worker_progress: Callback called with (worker, count, description, completed, total, active),
            or None to skip worker reports.
        stats: A critical_temperature_stats object to fill in place, or None to discard the statistics.

    Returns:
        The lowest critical temperature across input patterns in K, capped at max_temperature.

    Raises:
        ValueError: If the physical parameters or confidence level are invalid, max_temperature
            is negative, nonfinite, or too large to count in centikelvins, the BDL bounds
            are reversed or NaN, spec is empty or inconsistent, or ClusterComplete has
            a finite time budget.
            The input layout count must match the number of input patterns and the
            output pair count must match the number of truth tables.
        IndexError: If a site has an invalid lattice basis index.
        TimeoutError: If the total time budget expires.
    """

def critical_temperature_non_gate_based(
    lyt: mnt.pyfiction.sidb.sidb_layout,
    *,
    timeout: int = ...,
    base: int = 3,
    mu_minus: float = -0.32,
    epsilon_r: float = 5.6,
    lambda_tf: float = 5.0,
    sim_engine: mnt.pyfiction.sidb.simulation.sidb_simulation_engine = ...,
    confidence_level: float = 0.99,
    max_temperature: float = 400.0,
    on_progress: Callable[[str, int, int], None] | None = None,
    on_worker_progress: Callable[[int, int, str, int, int, bool], None] | None = None,
    stats: critical_temperature_stats | None = None,
) -> float:
    """
    Find the temperature at which ground-state occupation falls below the requested confidence.

    Args:
        lyt: SiDB layout to simulate.
        timeout: Total time budget in milliseconds. The default is unlimited and zero expires immediately.
        base: Number of charge states. Use 2 for negative and neutral, or 3 to include positive charges.
        mu_minus: Finite neutral-to-negative transition energy in eV.
        epsilon_r: Positive, finite relative permittivity.
        lambda_tf: Positive screening length in nm. Use math.inf to disable screening.
        sim_engine: Use QUICKEXACT, QUICKSIM, or CLUSTERCOMPLETE when available.
            QuickSim uses two charge states. ClusterComplete requires an unlimited budget.
        confidence_level: Minimum ground-state probability, strictly between 0 and 1.
        max_temperature: Upper limit in K for the search in 0.01 K steps.
        on_progress: Callback called with (task, completed, total), or None to skip progress reports.
        on_worker_progress: Callback called with (worker, count, description, completed, total, active),
            or None to skip worker reports.
        stats: A critical_temperature_stats object to fill in place, or None to discard the statistics.

    Returns:
        The critical temperature in K, capped at max_temperature.

    Raises:
        ValueError: If the physical parameters or confidence level are invalid, max_temperature
            is negative, nonfinite, or too large to count in centikelvins, or ClusterComplete
            has a finite time budget.
        IndexError: If a site has an invalid lattice basis index.
        TimeoutError: If the total time budget expires.
    """

class energy_state:
    """An electrostatic energy level and its degeneracy."""

    def __init__(self, electrostatic_potential_energy: float, degeneracy: int) -> None:
        """
        Create an energy level.

        Args:
            electrostatic_potential_energy: Energy in eV.
            degeneracy: Number of distinct configurations at this energy.
        """

    @property
    def electrostatic_potential_energy(self) -> float:
        """Electrostatic energy in eV."""

    @electrostatic_potential_energy.setter
    def electrostatic_potential_energy(self, arg: float, /) -> None: ...
    @property
    def degeneracy(self) -> int:
        """Number of distinct charge configurations at this energy."""

    @degeneracy.setter
    def degeneracy(self, arg: int, /) -> None: ...

class energy_distribution:
    """Energy levels ordered from lowest to highest, each with a degeneracy."""

    def __init__(self) -> None:
        """Create an empty energy distribution."""

    def get_nth_state(self, state_index: int) -> energy_state | None:
        """
        Look up an energy level by rank.

        Args:
            state_index: Zero-based rank in ascending energy order.

        Returns:
            The energy_state at this rank, or None if the rank is out of range.
        """

    def degeneracy(self, energy: float) -> int | None:
        """
        Count configurations at an energy level.

        Args:
            energy: Energy in eV to look up.

        Returns:
            The degeneracy of the first matching level within numerical tolerance,
            or None if there is no match.
        """

    def add_energy_state(self, state: energy_state) -> None:
        """
        Insert an energy level or replace the level at exactly the same energy.

        Args:
            state: Energy level and degeneracy to store.

        Raises:
            ValueError: If the energy is not finite.
        """

    def size(self) -> int:
        """Return the number of energy levels."""

    def empty(self) -> bool:
        """Return True if the distribution contains no energy levels."""

    def max_energy(self) -> float:
        """
        Return the highest energy in eV.

        Raises:
            ValueError: If the distribution is empty.
        """

    def min_energy(self) -> float:
        """
        Return the lowest energy in eV.

        Raises:
            ValueError: If the distribution is empty.
        """

def calculate_energy_distribution(
    charge_distributions: Sequence[mnt.pyfiction.sidb.charge_distribution],
) -> energy_distribution:
    """
    Group distinct charge configurations by energy.

    Args:
        charge_distributions: Sequence of charge distributions for one layout.

    Returns:
        An energy distribution counting each distinct configuration once at its
        lowest matching energy level.

    Raises:
        ValueError: If any energy is not finite.
    """

def minimum_energy(charge_distributions: Sequence[mnt.pyfiction.sidb.charge_distribution]) -> float:
    """
    Find the lowest energy in a simulation.

    Args:
        charge_distributions: Sequence of charge distributions to compare.

    Returns:
        The lowest energy in eV, or math.inf for an empty sequence.
    """

def occupation_probability_gate_based(
    energy_and_state_type: Sequence[tuple[float, state_type]], temperature: float
) -> float:
    """
    Compute the probability of a rejected gate configuration at thermal equilibrium.

    Args:
        energy_and_state_type: Sequence of (energy in eV, state_type) pairs.
        temperature: Positive absolute temperature in K.

    Returns:
        The combined Boltzmann probability of all rejected states, or 0.0 for an empty sequence.
    """

def occupation_probability_non_gate_based(
    calculate_energy_distribution: energy_distribution, temperature: float
) -> float:
    """
    Compute the probability of occupying an excited state at thermal equilibrium.

    Args:
        calculate_energy_distribution: Energy distribution containing the energy levels and degeneracies.
        temperature: Positive absolute temperature in K.

    Returns:
        The combined probability of levels at least 1e-6 eV above the ground
        state, weighted by degeneracy, or 0.0 for an empty distribution.
    """

class transition_type(enum.Enum):
    """Possible changes in the charge of a single SiDB."""

    NEUTRAL_TO_NEGATIVE = 0
    """A neutral SiDB gains an electron."""

    NEGATIVE_TO_NEUTRAL = 1
    """A negative SiDB loses an electron."""

    NEUTRAL_TO_POSITIVE = 2
    """A neutral SiDB loses an electron."""

    POSITIVE_TO_NEUTRAL = 3
    """A positive SiDB gains an electron."""

class population_stability_information:
    """
    Potential margins and transition distances for one charge distribution.
    """

    def __init__(self) -> None:
        """Create empty transition data with zero system energy."""

    @property
    def critical_dot(self) -> mnt.pyfiction.sidb.lattice_site:
        """Site closest to a charge transition threshold."""

    @critical_dot.setter
    def critical_dot(self, arg: mnt.pyfiction.sidb.lattice_site, /) -> None: ...
    @property
    def transition_potentials(self) -> dict[transition_type, tuple[mnt.pyfiction.sidb.lattice_site, float]]:
        """
        Dictionary mapping each transition type to (site, required potential change in V).
        """

    @transition_potentials.setter
    def transition_potentials(
        self, arg: Mapping[transition_type, tuple[mnt.pyfiction.sidb.lattice_site, float]], /
    ) -> None: ...
    @property
    def distance_corresponding_to_potential(self) -> dict[transition_type, float]:
        """
        Distance in nm from a unit charge needed to trigger each transition.

        The dictionary maps transition types to distances. Zero potential change and
        unavailable transitions both give math.inf.
        """

    @distance_corresponding_to_potential.setter
    def distance_corresponding_to_potential(self, arg: Mapping[transition_type, float], /) -> None: ...
    @property
    def system_energy(self) -> float:
        """Electrostatic energy of the charge distribution in eV."""

    @system_energy.setter
    def system_energy(self, arg: float, /) -> None: ...

def physical_population_stability(
    lyt: mnt.pyfiction.sidb.sidb_layout,
    *,
    timeout: int = ...,
    base: int = 3,
    mu_minus: float = -0.32,
    epsilon_r: float = 5.6,
    lambda_tf: float = 5.0,
    precision_for_distance_corresponding_to_potential: int = 2,
) -> list[population_stability_information]:
    """
    Find the SiDBs most susceptible to each type of charge transition.

    Args:
        lyt: SiDB layout to analyze.
        timeout: Total time budget in milliseconds. The default is unlimited and zero expires immediately.
        base: Requested number of charge states, 2 or 3. QuickExact automatically
            detects whether to include positive charges.
        mu_minus: Finite neutral-to-negative transition energy in eV.
        epsilon_r: Positive, finite relative permittivity.
        lambda_tf: Positive screening length in nm. Use math.inf to disable screening.
        precision_for_distance_corresponding_to_potential: Decimal places for distance
            conversion by bisection, from 0 to 15.

    Returns:
        A list of population_stability_information objects, one for each distinct
        physically valid configuration, in ascending order of energy.

    Raises:
        ValueError: If the physical parameters violate the stated bounds or precision exceeds 15.
        IndexError: If a site has an invalid lattice basis index.
        TimeoutError: If the total time budget expires.
    """

class physically_valid_parameters_domain:
    """
    Parameter points at which a distribution is valid, with its excitation number at each point.
    """

    def __init__(self) -> None:
        """Create an empty domain."""

    def get_excited_state_number_for_parameter(self, pp: mnt.pyfiction.sidb.simulation.logic.parameter_point) -> int:
        """
        Look up the excitation number at a sampled point.

        Args:
            pp: Parameter point in the domain.

        Returns:
            The number of distinct valid energy levels below the distribution's energy.

        Raises:
            ValueError: If the domain contains no result for pp.
        """

def physically_valid_parameters(
    lyt: mnt.pyfiction.sidb.sidb_layout,
    cd: mnt.pyfiction.sidb.charge_distribution,
    *,
    timeout: int = ...,
    base: int = 3,
    mu_minus: float = -0.32,
    epsilon_r: float = 5.6,
    lambda_tf: float = 5.0,
    sim_engine: mnt.pyfiction.sidb.simulation.sidb_simulation_engine = ...,
    sweep_dimensions: Sequence[mnt.pyfiction.sidb.simulation.logic.operational_domain_value_range] | None = None,
    number_of_threads: int | None = None,
    on_progress: Callable[[str, int, int], None] | None = None,
    on_worker_progress: Callable[[int, int, str, int, int, bool], None] | None = None,
) -> physically_valid_parameters_domain:
    """
    Find the parameter points at which a charge distribution is physically valid.

    Args:
        lyt: SiDB layout to simulate.
        cd: Charge distribution whose sites should match the layout in raster order.
        timeout: Total time budget in milliseconds. The default is unlimited and zero expires immediately.
        base: Number of charge states. Use 2 for negative and neutral, or 3 to include positive charges.
        mu_minus: Finite neutral-to-negative transition energy in eV.
        epsilon_r: Positive, finite relative permittivity.
        lambda_tf: Positive screening length in nm. Use math.inf to disable screening.
        sim_engine: Simulation engine for counting lower energy levels. Use QUICKEXACT, EXGS, or QUICKSIM.
        sweep_dimensions: Ordered sweep ranges. None varies relative permittivity and screening length.
        number_of_threads: Worker count, or None to use the available hardware threads.
        on_progress: Callback called with (task, completed, total), or None to skip progress reports.
        on_worker_progress: Callback called with (worker, count, description, completed, total, active),
            or None to skip worker reports.

    Returns:
        A domain mapping valid points to excitation numbers, or an empty domain if
        the sites in cd do not match the layout in raster order.

    Raises:
        ValueError: If physical parameters or the engine are invalid, a sweep range has
            nonfinite or reversed bounds or a nonpositive or nonfinite step, the grid
            is too large, or two points coincide after quantization.
        IndexError: If a site has an invalid lattice basis index.
        TimeoutError: If the total time budget expires.
    """

class time_to_solution_stats:
    """
    Accuracy and runtime of a heuristic simulation compared with an exact reference.
    """

    def __init__(self) -> None:
        """Create an empty set of timing statistics."""

    @property
    def time_to_solution(self) -> float:
        """
        Estimated seconds to reach the requested confidence, or math.inf if no attempt succeeded.
        """

    @property
    def acc(self) -> float:
        """
        Percentage of attempts that found the complete set of reference ground states.
        """

    @property
    def mean_single_runtime(self) -> float:
        """Mean heuristic runtime in seconds, including unsuccessful attempts."""

    @property
    def single_runtime_exact(self) -> float:
        """Runtime of the exact reference simulation in seconds."""

    @property
    def algorithm(self) -> str:
        """Name of the exact reference algorithm."""

def time_to_solution(
    lyt: mnt.pyfiction.sidb.sidb_layout,
    *,
    base: int = 3,
    mu_minus: float = -0.32,
    epsilon_r: float = 5.6,
    lambda_tf: float = 5.0,
    iteration_steps: int = 80,
    alpha: float = 0.7,
    number_threads: int | None = None,
    quicksim_timeout: int = ...,
    quicksim_on_progress: Callable[[str, int, int], None] | None = None,
    on_worker_progress: Callable[[int, int, str, int, int, bool], None] | None = None,
    timeout: int = ...,
    engine: mnt.pyfiction.sidb.simulation.exact_sidb_simulation_engine = ...,
    repetitions: int = 100,
    confidence_level: float = 0.997,
    on_progress: Callable[[str, int, int], None] | None = None,
    ps: time_to_solution_stats | None = None,
) -> None:
    """
    Estimate QuickSim time to solution using one exact run and repeated heuristic runs.

    Pass a statistics object as ps to read the result. Unsuccessful attempts count
    toward the mean runtime using elapsed wall time.

    Args:
        lyt: SiDB layout to benchmark.
        base: Charge states for the reference run, either 2 or 3. QuickSim always uses two states.
        mu_minus: Finite neutral-to-negative transition energy in eV.
        epsilon_r: Positive, finite relative permittivity.
        lambda_tf: Positive screening length in nm. Use math.inf to disable screening.
        iteration_steps: Number of search iterations per QuickSim run.
        alpha: Minimum distance from negative SiDBs as a fraction of the largest candidate distance.
        number_threads: Number of QuickSim workers, or None to use the available hardware threads.
        quicksim_timeout: Time budget per QuickSim run in milliseconds.
        quicksim_on_progress: Callback called with (task, completed, total) for QuickSim iterations,
            or None to skip these reports.
        on_worker_progress: Callback called with (worker, count, description, completed, total, active),
            or None to skip worker reports.
        timeout: Total time budget in milliseconds. The default is unlimited and zero expires immediately.
        engine: Exact simulation engine for the reference run.
        repetitions: Number of QuickSim attempts.
        confidence_level: Target probability of at least one success, strictly between 0 and 1.
        on_progress: Callback called with (task, completed, total), or None to skip progress reports.
        ps: A time_to_solution_stats object to fill in place, or None to discard the statistics.

    Raises:
        ValueError: If the physical parameters or confidence level violate the stated
            bounds, or ClusterComplete is selected with a finite total budget.
        IndexError: If a site has an invalid lattice basis index.
        TimeoutError: If the total time budget expires.
    """

def time_to_solution_for_given_simulation_results(
    results_exact: mnt.pyfiction.sidb.simulation.sidb_simulation_result,
    results_heuristic: Sequence[mnt.pyfiction.sidb.simulation.sidb_simulation_result],
    *,
    confidence_level: float = 0.997,
    ps: time_to_solution_stats | None = None,
) -> None:
    """
    Estimate time to solution from existing simulations.

    An attempt succeeds when it recovers the complete nonempty set of reference
    ground states. With no successful runs, the estimated time is math.inf.

    Args:
        results_exact: Exact reference result.
        results_heuristic: Sequence of heuristic results for the same layout.
        confidence_level: Target probability of at least one success.
        ps: A time_to_solution_stats object to fill in place, or None to discard the statistics.

    Raises:
        ValueError: If confidence_level is not strictly between 0 and 1.
    """
