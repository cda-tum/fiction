# Copyright (c) 2018 - 2023 Marcel Walter
# Copyright (c) 2023 - present Chair for Design Automation, Technical University of Munich
# All rights reserved.
#
# SPDX-License-Identifier: MIT
#
# Licensed under the MIT License

"""Simulation engines, results, and analysis tools for SiDB layouts."""

import datetime as dt
import enum
import sys
from collections.abc import Mapping, Sequence
from typing import overload

import mnt.pyfiction.sidb
import mnt.pyfiction.sidb.model
from mnt.pyfiction.sidb.simulation import analysis as analysis
from mnt.pyfiction.sidb.simulation import defects as defects
from mnt.pyfiction.sidb.simulation import engines as engines
from mnt.pyfiction.sidb.simulation import io as io
from mnt.pyfiction.sidb.simulation import logic as logic

if sys.version_info >= (3, 12):
    from typing import override
else:
    from typing_extensions import override

class sidb_simulation_engine(enum.Enum):
    """Available SiDB simulation algorithms."""

    EXGS = 0
    """
    Search all charge configurations exactly. Runtime grows exponentially with the number of SiDBs.
    """

    QUICKSIM = 1
    """Estimate ground states in polynomial time with the QuickSim heuristic."""

    QUICKEXACT = 2
    """
    Find all physically valid distributions with QuickExact.

    Pruning reduces the search space compared with EXGS, but the worst-case
    runtime remains exponential.
    """

    CLUSTERCOMPLETE = 3
    """
    Find all physically valid distributions with ClusterComplete.

    Hierarchical pruning reduces the search space for both two and three
    charge states. Worst-case runtime remains exponential.
    """

class exact_sidb_simulation_engine(enum.Enum):
    """SiDB simulation algorithms that perform an exact search."""

    EXGS = 0
    """
    Search all charge configurations exactly. Runtime grows exponentially with the number of SiDBs.
    """

    QUICKEXACT = 1
    """
    Find all physically valid distributions with QuickExact.

    Pruning reduces the search space compared with EXGS, but the worst-case
    runtime remains exponential.
    """

    CLUSTERCOMPLETE = 2
    """
    Find all physically valid distributions with ClusterComplete.

    Hierarchical pruning reduces the search space for both two and three
    charge states. Worst-case runtime remains exponential.
    """

class heuristic_sidb_simulation_engine(enum.Enum):
    """SiDB simulation algorithms that use a heuristic search."""

    QUICKSIM = 0
    """Estimate ground states in polynomial time with the QuickSim heuristic."""

@overload
def sidb_simulation_engine_name(engine: sidb_simulation_engine) -> str: ...
@overload
def sidb_simulation_engine_name(engine: exact_sidb_simulation_engine) -> str: ...
@overload
def sidb_simulation_engine_name(engine: heuristic_sidb_simulation_engine) -> str:
    """
    Look up the display name of a simulation engine.

    Args:
        engine: A member of any SiDB simulation engine enum.

    Returns:
        The engine name as a string.
    """

class charge_transition_threshold_bounds(enum.Enum):
    """Indices of the voltage thresholds used to check population stability."""

    NEGATIVE_UPPER_BOUND = 0
    """Upper bound from mu_minus for a negative SiDB."""

    POSITIVE_LOWER_BOUND = 1
    """Lower bound from mu_plus for a positive SiDB."""

    NEUTRAL_LOWER_BOUND = 2
    """Lower bound from mu_minus for a neutral SiDB."""

    NEUTRAL_UPPER_BOUND = 3
    """Upper bound from mu_plus for a neutral SiDB."""

class potential_landscape:
    """
    Static electrostatics shared by the charge distributions of one SiDB layout.

    The screened Coulomb potentials, defect contributions, and external biases
    are independent of charge states. You can reuse the same landscape across
    worker threads for read-only calculations. Distances are in nm, potentials
    in V, and energies in eV. Indices follow the zero-based raster order of sites().
    """

    def __init__(
        self,
        layout: mnt.pyfiction.sidb.sidb_layout,
        *,
        base: int = 3,
        mu_minus: float = -0.32,
        epsilon_r: float = 5.6,
        lambda_tf: float = 5.0,
        local_external_potential: Mapping[mnt.pyfiction.sidb.lattice_site, float] | None = None,
        global_external_potential: float = 0.0,
    ) -> None:
        """
        Precompute pairwise potentials, defect contributions, and transition thresholds.

        Args:
            layout: SiDB layout including any surface defects.
            base: Number of charge states. Use 2 for negative and neutral, or 3 to include positive charges.
            mu_minus: Finite neutral-to-negative transition energy in eV.
            epsilon_r: Positive, finite relative permittivity (dimensionless).
            lambda_tf: Positive Thomas-Fermi screening length in nm. Use math.inf to disable screening.
            local_external_potential: Map each biased SiDB or charged defect site to its
                applied potential in V, or pass None for no local bias.
            global_external_potential: Additional potential in V at every SiDB.

        Raises:
            ValueError: If base is not 2 or 3, mu_minus is nonfinite, epsilon_r is nonpositive
                or nonfinite, or lambda_tf is nonpositive or NaN. A defect with nonzero
                charge on a site without an SiDB also requires its own positive relative
                permittivity. Zero-charge defects need no material parameters.
            IndexError: If an SiDB or defect has an invalid lattice basis index.
        """

    def get_layout(self) -> mnt.pyfiction.sidb.sidb_layout:
        """Return the SiDB layout used to build the landscape."""

    def params(self) -> mnt.pyfiction.sidb.model.sidb_simulation_parameters:
        """
        Return the physical simulation parameters used to compute the potentials.
        """

    def num_sidbs(self) -> int:
        """Return the number of SiDBs in the landscape."""

    def sites(self) -> list[mnt.pyfiction.sidb.lattice_site]:
        """Return a copy of the list of SiDB sites in raster order."""

    def defects(self) -> list[tuple[mnt.pyfiction.sidb.lattice_site, mnt.pyfiction.sidb.model.sidb_defect]]:
        """
        Return (site, defect) pairs for charged defects at sites without an SiDB.
        """

    def nm_distance(self, i: int, j: int) -> float:
        """
        Measure the separation between two SiDBs.

        Args:
            i: Index of the first SiDB.
            j: Index of the second SiDB.

        Returns:
            The distance in nm.

        Raises:
            IndexError: If either index is at least the number of SiDBs.
        """

    def chargeless_potential(self, i: int, j: int) -> float:
        """
        Look up the screened potential between two SiDBs for a unit charge.

        Args:
            i: Index of the SiDB where the potential is measured.
            j: Index of the SiDB carrying the unit charge.

        Returns:
            The potential in V, or 0.0 if the indices are equal.

        Raises:
            IndexError: If either index is at least the number of SiDBs.
        """

    def local_external_potential(self, i: int) -> float:
        """
        Look up the applied potential at one SiDB.

        Args:
            i: SiDB index.

        Returns:
            The sum of the local and global external potentials in V.

        Raises:
            IndexError: If i is at least the number of SiDBs.
        """

    def local_potential_caused_by_defects(self, i: int) -> float:
        """
        Look up the contribution from charged surface defects.

        Args:
            i: SiDB index.

        Returns:
            The potential in V induced at this SiDB by all charged defects.

        Raises:
            IndexError: If i is at least the number of SiDBs.
        """

    def effective_charge_transition_thresholds(self, i: int) -> list[float]:
        """
        Look up the stability bounds for one SiDB.

        Args:
            i: SiDB index.

        Returns:
            A list of four thresholds in V, in charge_transition_threshold_bounds order.

        Raises:
            IndexError: If i is at least the number of SiDBs.
        """

    def chargeless_potential_at_distance(self, distance: float) -> float:
        """
        Compute the screened potential of a unit charge at a given distance.

        Args:
            distance: Separation in nm.

        Returns:
            The potential in V, or 0.0 at zero distance.
        """

    def local_internal_potentials(self, cd: mnt.pyfiction.sidb.charge_distribution) -> list[float]:
        """
        Compute the potentials due to SiDB charges and charged defects.

        This takes O(N²) time for N SiDBs.

        Args:
            cd: Charge distribution over the SiDBs in this landscape.

        Returns:
            A list of internal potentials in V in raster order.

        Raises:
            ValueError: If the sites of cd differ from the landscape's sites.
        """

    def local_potentials(self, cd: mnt.pyfiction.sidb.charge_distribution) -> list[float]:
        """
        Compute the total potential at each SiDB, including external sources.

        This takes O(N²) time for N SiDBs.

        Args:
            cd: Charge distribution over the SiDBs in this landscape.

        Returns:
            A list of total potentials in V in raster order.

        Raises:
            ValueError: If the sites of cd differ from the landscape's sites.
        """

    def energy(self, cd: mnt.pyfiction.sidb.charge_distribution) -> float:
        """
        Compute the electrostatic energy including defects and external sources.

        This takes O(N² + D·N + D²) time for N SiDBs and D charged defects.

        Args:
            cd: Charge distribution over the SiDBs in this landscape.

        Returns:
            The energy in eV.

        Raises:
            ValueError: If the sites of cd differ from the landscape's sites.
        """

    def is_physically_valid(self, cd: mnt.pyfiction.sidb.charge_distribution) -> bool:
        """
        Check population and configuration stability.

        This takes O(N²) time for N SiDBs.

        Args:
            cd: Charge distribution over the SiDBs in this landscape.

        Returns:
            True if the distribution satisfies both stability conditions, otherwise False.

        Raises:
            ValueError: If the sites of cd differ from the landscape's sites.
        """

    def evaluate(self, cd: mnt.pyfiction.sidb.charge_distribution) -> mnt.pyfiction.sidb.charge_distribution:
        """
        Evaluate a charge distribution without modifying it.

        This takes O(N² + D·N + D²) time for N SiDBs and D charged defects.

        Args:
            cd: Charge distribution over the SiDBs in this landscape.

        Returns:
            A copy of cd with its energy set to the computed value in eV.

        Raises:
            ValueError: If the sites of cd differ from the landscape's sites.
        """

class sidb_simulation_result:
    """
    Charge distributions, physical parameters, and timing for one SiDB simulation.

    Each distribution holds one charge state per SiDB in the layout's raster
    order and the electrostatic energy in eV.
    """

    def __init__(self) -> None:
        """Create an empty result with default physical parameters."""

    @property
    def algorithm_name(self) -> str:
        """Name of the simulation algorithm, initially an empty string."""

    @algorithm_name.setter
    def algorithm_name(self, arg: str, /) -> None: ...
    @property
    def simulation_runtime(self) -> dt.timedelta:
        """
        Elapsed simulation time as a datetime.timedelta, initially zero seconds.

        Call simulation_runtime.total_seconds() to read the duration in seconds.
        """

    @simulation_runtime.setter
    def simulation_runtime(self, arg: dt.timedelta, /) -> None: ...
    @property
    def layout(self) -> mnt.pyfiction.sidb.sidb_layout:
        """Shared layout, initially an empty Si(100)-2x1 layout."""

    @layout.setter
    def layout(self, arg: mnt.pyfiction.sidb.sidb_layout, /) -> None: ...
    @property
    def charge_distributions(self) -> list[mnt.pyfiction.sidb.charge_distribution]:
        """
        List of physically valid charge distributions found by the simulation, initially empty.
        """

    @charge_distributions.setter
    def charge_distributions(self, arg: Sequence[mnt.pyfiction.sidb.charge_distribution], /) -> None: ...
    @property
    def simulation_parameters(self) -> mnt.pyfiction.sidb.model.sidb_simulation_parameters:
        """
        Physical parameters for the layout, initialized with the simulation defaults.
        """

    @simulation_parameters.setter
    def simulation_parameters(self, arg: mnt.pyfiction.sidb.model.sidb_simulation_parameters, /) -> None: ...
    @property
    def additional_simulation_parameters(self) -> dict[str, int | float | bool | str]:
        """
        Dictionary of algorithm-specific settings keyed by parameter name.

        Each access returns a new dictionary with int, float, bool, or str values.

        Raises:
            RuntimeError: If a setting cannot be converted to a supported Python type.
        """

    def charge_state(
        self, distribution: int, site: mnt.pyfiction.sidb.lattice_site
    ) -> mnt.pyfiction.sidb.model.sidb_charge_state:
        """
        Look up the charge state at a lattice site.

        Args:
            distribution: Zero-based index in charge_distributions.
            site: Lattice site to inspect.

        Returns:
            The site's charge state, or sidb_charge_state.NONE if it holds no SiDB.

        Raises:
            IndexError: If distribution is at least the number of charge distributions.
        """

    def groundstates(self) -> list[mnt.pyfiction.sidb.charge_distribution]:
        """
        Collect the distinct lowest-energy charge distributions.

        Include all configurations less than 1e-6 eV above the minimum energy.
        Different configurations at the same energy count as separate ground states.

        Returns:
            A list containing each ground state once, or an empty list for an empty result.
        """

def is_ground_state(heuristic_results: sidb_simulation_result, exhaustive_results: sidb_simulation_result) -> bool:
    """
    Check whether a heuristic simulation recovered all the exact ground states.

    Args:
        heuristic_results: Result of the heuristic simulation.
        exhaustive_results: Exact reference result for the same layout.

    Returns:
        True if the two sets of ground states are equal and nonempty, otherwise False.
    """

def check_simulation_results_for_equivalence(result1: sidb_simulation_result, result2: sidb_simulation_result) -> bool:
    """
    Compare two simulations independent of the order of their charge distributions.

    Args:
        result1: First simulation result.
        result2: Second result for the same layout.

    Returns:
        True if the sites and charge states agree and energies differ by at most
        1e-6 eV. A repeated charge configuration in either result gives False.
    """

class parameter_point:
    """
    Hashable parameter values in sweep order.

    Use dimensionless values for EPSILON_R, nm for LAMBDA_TF, and eV for MU_MINUS.

    Equality and hashing group coordinates into cells of width 1e-6.
    Coordinates outside the quantization grid compare exactly. All NaNs
    are treated as equal.
    """

    @overload
    def __init__(self) -> None:
        """Create a point with no coordinates."""

    @overload
    def __init__(self, values: Sequence[float]) -> None:
        """
        Create a point from ordered parameter values.

        Args:
            values: One numeric value for each sweep dimension.
        """

    def get_parameters(self) -> list[float]:
        """Return a copy of the coordinates as a list in sweep order."""

    @override
    def __eq__(self, other: object) -> bool:
        """
        Compare two parameter points using the same rounding as hashing.

        Args:
            other: Point to compare with this one.

        Returns:
            True if the points have the same dimensions and all coordinates match.
        """

    @override
    def __ne__(self, other: object) -> bool:
        """
        Check whether two parameter points differ.

        Args:
            other: Point to compare with this one.

        Returns:
            True if the dimensions or any coordinate differ after rounding.
        """

    @override
    def __hash__(self) -> int:
        """
        Return a hash of the coordinate identities used in equality comparisons.
        """

    def __getitem__(self, arg: int, /) -> float:
        """
        Read one coordinate.

        Args:
            arg: Zero-based coordinate index.

        Returns:
            The parameter value at that position.

        Raises:
            IndexError: If arg is at least the number of coordinates.
        """

class sweep_parameter(enum.Enum):
    """Physical parameters available as sweep dimensions."""

    EPSILON_R = 0
    """Relative permittivity of the dielectric material (dimensionless)."""

    LAMBDA_TF = 1
    """Thomas-Fermi screening length in nm."""

    MU_MINUS = 2
    """Neutral-to-negative transition energy in eV."""
