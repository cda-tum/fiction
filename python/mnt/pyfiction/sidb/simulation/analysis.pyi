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
        energy_distribution: Energy levels in eV to consider.
        valid_charge_distributions: Physically valid configurations for the input pattern.
        output_bdl_pairs: Nonempty sequence of output pairs in truth table order.
        spec: One truth table per output pair.
        input_index: Zero-based input pattern index, valid for every truth table.

    Returns:
        A list of (energy in eV, state_type) pairs in ascending energy order,
        one per distribution at each level that differs from its energy by less
        than 1e-6 eV. Equal-energy distributions retain separate entries for
        thermal weighting. An empty list means no energies matched.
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
        energy_distribution: Energy levels in eV to consider.
        valid_charge_distributions: Physically valid configurations for the input pattern.
        spec: Expected output truth tables with the same number of inputs.
        input_index: Zero-based input pattern index.
        input_bdl_wires: Input wires of the layout.
        output_bdl_wires: Output wires in the same order as the truth tables.

    Returns:
        A list of (energy in eV, state_type) pairs in ascending energy order,
        one per distribution at each level that differs from its energy by less
        than 1e-6 eV. Equal-energy distributions retain separate entries for
        thermal weighting. An empty list means no energies matched.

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

    The fully negative configuration maximizes band bending. If no SiDB crosses
    its positive transition threshold in this case, none can do so in any other
    configuration. This check also works when base is 2.

    Args:
        lyt: SiDB layout to inspect.
        base: Number of charge states. Use 2 for negative and neutral, or 3 to include positive charges.
        mu_minus: Finite neutral-to-negative transition energy in eV.
        epsilon_r: Positive, finite relative permittivity (dimensionless).
        lambda_tf: Positive Thomas-Fermi screening length in nm. Use math.inf to disable screening.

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
        """Number of valid charge configurations in the last nonempty simulation."""

    @property
    def energy_between_ground_state_and_first_erroneous(self) -> float:
        """
        Smallest gap in meV from the ground state to an erroneous excited state.

        For a non-gate simulation, this is the gap to the first excited state.
        The value is math.inf if no such gap was found.
        """

    @property
    def num_simulator_invocations(self) -> int:
        """Number of simulator calls during the critical temperature calculation."""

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

    Each distinct charge configuration contributes once to the thermal weights.
    The search checks when the total probability of incorrect configurations
    exceeds 1 - confidence_level.

    Args:
        lyt: SiDB gate layout from which to detect input and output wires.
        spec: One truth table per output, all with the same number of inputs.
        timeout: Total time budget in milliseconds. The default is unlimited and zero expires immediately.
        base: Number of charge states. Use 2 for negative and neutral, or 3 to include positive charges.
        mu_minus: Finite neutral-to-negative transition energy in eV.
        epsilon_r: Positive, finite relative permittivity (dimensionless).
        lambda_tf: Positive Thomas-Fermi screening length in nm. Use math.inf to disable screening.
        sim_engine: SiDB simulation engine. QuickSim requires a base of 2.
            ClusterComplete requires an unlimited budget.
        threshold_bdl_interdistance: Adjacent BDL pairs must be closer than this distance in nm.
        minimum_distance: Lower bound in nm on the SiDB separation within a BDL pair.
        maximum_distance: Upper bound in nm on the SiDB separation within a BDL pair.
        input_bdl_config: Encode input bits by perturber presence or distance.
        op_condition: Whether to tolerate or reject kinks along BDL wires.
        strategy_to_analyze_operational_status: Accepted for consistency with
            operational checks. The temperature calculation always uses simulation.
        confidence_level: Minimum probability of correct operation, strictly between 0 and 1.
        max_temperature: Upper limit in K for the search in 0.01 K steps.
        on_progress: Optional callback receiving (task, completed, total).
            Reports the number of input patterns simulated.
        on_worker_progress: Optional callback receiving (worker, count, description,
            completed, total, active). Worker IDs start at zero. A zero total means unknown work.
        stats: A critical_temperature_stats object to fill in place, or None to discard the statistics.

    Returns:
        The lowest critical temperature across input patterns in K, capped at
        max_temperature. The result is 0.0 K for an empty layout or if any input
        permits positive charges, yields no valid distributions, or has no
        correct ground state.

    Raises:
        ValueError: If the engine, specification, physical parameters or confidence level are invalid, max_temperature
            is negative, nonfinite, or too large to count in centikelvins, the BDL bounds
            are reversed or NaN, or ClusterComplete has a finite time budget.
            A nonempty layout requires one input BDL wire per truth table variable and
            one output BDL pair per truth table. REJECT_KINKS also requires one wire per output.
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

    Reuse these layouts and wires when varying physical parameters. Each distinct
    configuration contributes once to the probability of incorrect operation.
    The search checks when this probability exceeds 1 - confidence_level.

    Args:
        input_pattern_layouts: One SiDB layout per input pattern, indexed by pattern number.
        spec: One truth table per output, all with the same number of inputs.
        output_bdl_pairs: One output pair per truth table, in the same order.
        input_bdl_wires: Input wires in input bit order.
        output_bdl_wires: Output wires in truth table order.
        timeout: Total time budget in milliseconds. The default is unlimited and zero expires immediately.
        base: Number of charge states. Use 2 for negative and neutral, or 3 to include positive charges.
        mu_minus: Finite neutral-to-negative transition energy in eV.
        epsilon_r: Positive, finite relative permittivity (dimensionless).
        lambda_tf: Positive Thomas-Fermi screening length in nm. Use math.inf to disable screening.
        sim_engine: SiDB simulation engine. QuickSim requires a base of 2.
            ClusterComplete requires an unlimited budget.
        minimum_distance: Lower BDL pair bound in nm. Checked for consistency with
            maximum_distance, but the supplied pairs are used directly.
        maximum_distance: Corresponding upper bound in nm.
        input_bdl_config: Ignored because the supplied layouts already encode the inputs.
        op_condition: Whether to tolerate or reject kinks along BDL wires.
        strategy_to_analyze_operational_status: Accepted for consistency with
            operational checks. The temperature calculation always uses simulation.
        confidence_level: Minimum probability of correct operation, strictly between 0 and 1.
        max_temperature: Upper limit in K for the search in 0.01 K steps.
        on_progress: Optional callback receiving (task, completed, total).
            Reports the number of input patterns simulated.
        on_worker_progress: Optional callback receiving (worker, count, description,
            completed, total, active). Worker IDs start at zero. A zero total means unknown work.
        stats: A critical_temperature_stats object to fill in place, or None to discard the statistics.

    Returns:
        The lowest critical temperature across input patterns in K, capped at
        max_temperature. The result is 0.0 K for an empty layout or if any input
        permits positive charges, yields no valid distributions, or has no
        correct ground state.

    Raises:
        ValueError: If the engine, specification, physical parameters or confidence level are invalid, max_temperature
            is negative, nonfinite, or too large to count in centikelvins, the BDL bounds
            are reversed or NaN, REJECT_KINKS lacks one wire per input and output, or
            ClusterComplete has a finite time budget.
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
        epsilon_r: Positive, finite relative permittivity (dimensionless).
        lambda_tf: Positive Thomas-Fermi screening length in nm. Use math.inf to disable screening.
        sim_engine: Use QUICKEXACT, QUICKSIM, or CLUSTERCOMPLETE when available.
            QuickSim uses two charge states. ClusterComplete requires an unlimited budget.
        confidence_level: Minimum ground-state probability, strictly between 0 and 1.
        max_temperature: Upper limit in K for the search in 0.01 K steps.
        on_progress: Optional callback receiving (task, completed, total).
            A total of zero means the amount of work is unknown.
        on_worker_progress: Optional callback receiving (worker, count, description,
            completed, total, active). Worker IDs start at zero. A zero total means unknown work.
        stats: A critical_temperature_stats object to fill in place, or None to discard the statistics.

    Returns:
        The critical temperature in K, capped at max_temperature. The result
        stays at max_temperature when no excited state is populated above the
        threshold or the engine finds no valid configuration.

    Raises:
        ValueError: If the engine, physical parameters or confidence level are invalid, max_temperature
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
            The degeneracy of the lowest level differing from energy by less than
            1e-6 eV, or None if there is no match.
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

    Only the first occurrence of each configuration counts. An energy starts
    a new level if it differs from all existing levels by at least 1e-6 eV.
    Once the levels are known, each configuration counts toward the lowest
    level less than 1e-6 eV from its energy.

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
            Supply a separate entry for each configuration, even at equal energies.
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
        calculate_energy_distribution: Distribution of energy levels in eV and their degeneracies.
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
        """Site closest to a charge transition threshold, initially (0, 0, 0)."""

    @critical_dot.setter
    def critical_dot(self, arg: mnt.pyfiction.sidb.lattice_site, /) -> None: ...
    @property
    def transition_potentials(self) -> dict[transition_type, tuple[mnt.pyfiction.sidb.lattice_site, float]]:
        """
        Dictionary mapping each transition type to (site, required potential change in V).

        Each site is the SiDB closest to that transition. Unavailable transitions
        have a potential change of math.inf. The dictionary is initially empty.
        """

    @transition_potentials.setter
    def transition_potentials(
        self, arg: Mapping[transition_type, tuple[mnt.pyfiction.sidb.lattice_site, float]], /
    ) -> None: ...
    @property
    def distance_corresponding_to_potential(self) -> dict[transition_type, float]:
        """
        Distance in nm from a unit charge needed to trigger each transition.

        The initially empty dictionary maps each transition type to the distance
        at which one elementary charge induces the required potential change, with
        all other charges fixed. A zero change or an unavailable transition gives
        math.inf.
        """

    @distance_corresponding_to_potential.setter
    def distance_corresponding_to_potential(self, arg: Mapping[transition_type, float], /) -> None: ...
    @property
    def system_energy(self) -> float:
        """Electrostatic energy of the charge distribution in eV, initially 0.0."""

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
        epsilon_r: Positive, finite relative permittivity (dimensionless).
        lambda_tf: Positive Thomas-Fermi screening length in nm. Use math.inf to disable screening.
        precision_for_distance_corresponding_to_potential: Decimal places for distance
            conversion in nm, from 0 to 15. Distances round upward after bisection
            to floating-point resolution.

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

    def get_excited_state_number_for_parameter(self, pp: mnt.pyfiction.sidb.simulation.parameter_point) -> int:
        """
        Look up the excitation number at a sampled point.

        Args:
            pp: Parameter point in the domain.

        Returns:
            The number of distinct levels below the distribution's energy, excluding
            matches within 1e-6 eV. A ground state has excitation number zero.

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

    A point is recorded only if a simulated energy level differs from the
    distribution's energy by less than 1e-6 eV. QuickSim searches two charge
    states and can miss valid points or lower energy levels. Use QUICKEXACT
    or EXGS for layouts with charged defects.

    Args:
        lyt: SiDB layout to simulate.
        cd: Charge distribution whose sites should match the layout in raster order.
        timeout: Total time budget in milliseconds. The default is unlimited and zero expires immediately.
        base: Number of charge states. Use 2 for negative and neutral, or 3 to include positive charges.
        mu_minus: Finite neutral-to-negative transition energy in eV.
        epsilon_r: Positive, finite relative permittivity (dimensionless).
        lambda_tf: Positive Thomas-Fermi screening length in nm. Use math.inf to disable screening.
        sim_engine: Simulation engine for counting lower energy levels. Use QUICKEXACT, EXGS, or QUICKSIM.
        sweep_dimensions: Ordered ranges overriding the corresponding physical parameters.
            None sweeps dimensionless epsilon_r and lambda_tf in nm, each from 1.0 to 10.0
            in steps of 0.1.
        number_of_threads: Worker count. None uses the available hardware threads and zero selects one worker.
        on_progress: Optional callback receiving (task, completed, total).
            A total of zero means the amount of work is unknown.
        on_worker_progress: Optional callback receiving (worker, count, description,
            completed, total, active). Worker IDs start at zero. A zero total means unknown work.

    Returns:
        A domain mapping valid points to excitation numbers, or an empty domain if
        the sites in cd do not match the layout in raster order.

    Raises:
        ValueError: If physical parameters or the engine are invalid, a sweep range has
            nonfinite or reversed bounds or a nonpositive or nonfinite step, the grid
            is too large, or two points coincide after quantization. For matching
            sites, QUICKSIM also rejects layouts with nonzero num_charged_defects().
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
        """
        Name of the reference algorithm set by ``time_to_solution``, initially empty.
        """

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

    Pass a statistics object as ps to read the result. Runs that return no
    distribution contribute their elapsed wall time to the mean. Other runs
    contribute the runtime recorded by QuickSim. For an empty layout or zero
    repetitions, accuracy and mean runtime are zero and time to solution is math.inf.

    Args:
        lyt: SiDB layout to benchmark.
        base: Charge states for the reference run, either 2 or 3. QuickSim always uses two states.
        mu_minus: Finite neutral-to-negative transition energy in eV.
        epsilon_r: Positive, finite relative permittivity (dimensionless).
        lambda_tf: Positive Thomas-Fermi screening length in nm. Use math.inf to disable screening.
        iteration_steps: Number of search iterations per QuickSim run.
        alpha: Minimum distance from negative SiDBs as a fraction of the largest candidate distance.
        number_threads: QuickSim worker count. None uses the available hardware threads
            and zero selects one worker.
        quicksim_timeout: Time budget per QuickSim run in milliseconds, unlimited by default.
        quicksim_on_progress: Callback called with (task, completed, total) for QuickSim iterations,
            or None to skip these reports.
        on_worker_progress: Optional callback receiving (worker, count, description,
            completed, total, active). Worker IDs start at zero. A zero total means unknown work.
        timeout: Total budget in milliseconds, including the final progress report.
            The default is unlimited and zero expires immediately.
        engine: Exact simulation engine for the reference run.
        repetitions: Number of QuickSim attempts. With the default 100 attempts,
            each success adds one percentage point to the reported accuracy.
        confidence_level: Target probability of at least one success, strictly
            between 0 and 1. The default 0.997 corresponds to 99.7% confidence.
        on_progress: Optional callback receiving (task, completed, total).
            Reports the number of completed QuickSim repetitions.
        ps: A time_to_solution_stats object to fill in place, or None to discard the statistics.

    Raises:
        ValueError: If the physical parameters or confidence level violate the stated
            bounds, or ClusterComplete is selected with a finite total budget.
        IndexError: If a site has an invalid lattice basis index.
        TimeoutError: If the total time budget expires. No statistics are published.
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

    An attempt succeeds when its ground states exactly match the nonempty
    reference set. For success fraction p and confidence c, the estimate in
    seconds is the mean heuristic runtime times ``log(1 - c) / log(1 - p)``.
    If every run succeeds, the estimate is the mean runtime. If no run succeeds,
    it is math.inf. An empty sample gives zero accuracy and zero mean runtime.

    Args:
        results_exact: Exact reference result.
        results_heuristic: Sequence of heuristic results for the same layout.
        confidence_level: Target probability of at least one success, strictly between 0 and 1.
        ps: Statistics to fill in place, or None to discard them. This function
            leaves ``ps.algorithm`` unchanged.

    Raises:
        ValueError: If confidence_level is not strictly between 0 and 1.
    """
