# Copyright (c) 2018 - 2023 Marcel Walter
# Copyright (c) 2023 - present Chair for Design Automation, Technical University of Munich
# All rights reserved.
#
# SPDX-License-Identifier: MIT
#
# Licensed under the MIT License

"""
Charge states, defect types, and physical parameters for SiDB simulation.
"""

import enum
import sys
from collections.abc import Sequence

if sys.version_info >= (3, 12):
    from typing import override
else:
    from typing_extensions import override

class sidb_defect_type(enum.Enum):
    """Defect types on H-Si(100)-2x1 as classified by Croshaw et al. (2020)."""

    NONE = 0
    """A defect-free site."""

    DB = 1
    """A stray dangling bond."""

    SI_VACANCY = 2
    """A missing silicon atom."""

    SINGLE_DIHYDRIDE = 3
    """A silicon atom passivated by two hydrogen atoms."""

    DIHYDRIDE_PAIR = 4
    """Two dihydrides at a missing bond."""

    ONE_BY_ONE = 5
    """A group of dihydride pairs in a 1x1 reconstruction."""

    THREE_BY_ONE = 6
    """A group of 1x1 regions in a 3x1 reconstruction."""

    SILOXANE = 7
    """An oxidized silicon dimer."""

    RAISED_SI = 8
    """A silicon dimer raised above the surface."""

    MISSING_DIMER = 9
    """A missing silicon dimer."""

    ETCH_PIT = 10
    """A cluster of missing dimers."""

    STEP_EDGE = 11
    """A step interrupting the surface reconstruction."""

    GUNK = 12
    """Residual material on the surface."""

    UNKNOWN = 14
    """A defect of unknown type."""

class sidb_defect:
    """
    A defect on H-Si(100)-2x1 with a fixed type, charge, and screening parameters.

    The charge, relative permittivity, and screening length follow the
    SiQAD model described by Ng et al. in IEEE Transactions on Nanotechnology.
    """

    def __init__(
        self,
        defect_type: sidb_defect_type = ...,
        electric_charge: int = 0,
        relative_permittivity: float = 0.0,
        screening_distance: float = 0.0,
    ) -> None:
        """
        Describe a defect independently of its location on the surface.

        Args:
            defect_type: Kind of defect, defaulting to ``sidb_defect_type.UNKNOWN``.
            electric_charge: Signed number of elementary charges. Defaults to zero.
            relative_permittivity: Nonnegative relative permittivity (dimensionless).
                Defaults to zero.
            screening_distance: Nonnegative Thomas-Fermi screening length in nm.
                Defaults to zero.

        Raises:
            ValueError: The relative permittivity or screening distance is negative or NaN.
        """

    @property
    def type(self) -> sidb_defect_type:
        """Kind of surface defect."""

    @property
    def charge(self) -> int:
        """Signed charge in units of the elementary charge."""

    @property
    def epsilon_r(self) -> float:
        """Relative permittivity of the defect (dimensionless)."""

    @property
    def lambda_tf(self) -> float:
        """Thomas-Fermi screening distance in nm."""

    @override
    def __eq__(self, rhs: object) -> bool:
        """
        Compare the properties of two defects.

        Args:
            rhs: Defect to compare.

        Returns:
            True if the type, charge, permittivity, and screening distance match.
        """

    @override
    def __ne__(self, rhs: object) -> bool:
        """
        Check whether two defects differ.

        Args:
            rhs: Defect to compare.

        Returns:
            True if the type, charge, permittivity, or screening distance differs.
        """

    @override
    def __hash__(self) -> int:
        """Return a hash of the defect properties."""

def is_charged_defect_type(defect: sidb_defect) -> bool:
    """
    Check whether a defect requires the spacing for charged defects.

    Args:
        defect: Surface defect to classify.

    Returns:
        True for any nonzero charge. Among the Python defect types, ``DB``
        and ``SI_VACANCY`` also count at zero charge.
    """

def is_neutral_defect_type(defect: sidb_defect) -> bool:
    """
    Check whether a defect uses the spacing for neutral defects.

    Args:
        defect: Surface defect to classify.

    Returns:
        True if the defect is present and ``is_charged_defect_type`` is False.
    """

def is_positively_charged_defect(defect: sidb_defect) -> bool:
    """
    Check the charge independently of the defect type.

    Args:
        defect: Surface defect to inspect.

    Returns:
        True if ``defect.charge`` is positive.
    """

def is_negatively_charged_defect(defect: sidb_defect) -> bool:
    """
    Check the charge independently of the defect type.

    Args:
        defect: Surface defect to inspect.

    Returns:
        True if ``defect.charge`` is negative.
    """

def is_neutrally_charged_defect(defect: sidb_defect) -> bool:
    """
    Check the charge independently of the defect type.

    Args:
        defect: Surface defect to inspect.

    Returns:
        True if ``defect.charge`` is zero, even for a charged defect type.
    """

def defect_extent(
    defect: sidb_defect,
    charged_defect_spacing_overwrite: tuple[int, int] | None,
    neutral_defect_spacing_overwrite: tuple[int, int] | None,
) -> tuple[int, int]:
    """
    Determine how far a defect affects neighboring lattice sites.

    The extents count unit cells in both directions along each lattice
    vector, keeping the basis index fixed. Each extent must be an integer
    from 0 to 65535. Pass None for each override you want to leave at its default.

    Args:
        defect: Surface defect to classify.
        charged_defect_spacing_overwrite: Pair of extents for charged defects,
            or None to use ``(26, 13)``.
        neutral_defect_spacing_overwrite: Pair of extents for neutral defects,
            or None to use ``(1, 0)``.

    Returns:
        The horizontal and vertical extents in unit cells as a tuple.
        A defect-free site with zero charge gives ``(0, 0)``.

    Raises:
        TypeError: If an extent is outside the allowed range.
    """

class sidb_charge_state(enum.Enum):
    """Charge of an SiDB, with a separate value for an empty site."""

    NEGATIVE = -1
    """An SiDB with one excess electron."""

    NEUTRAL = 0
    """An electrically neutral SiDB."""

    POSITIVE = 1
    """An SiDB missing one electron."""

    NONE = 127
    """No SiDB is present at this site."""

SIDB_CHARGE_STATES_BASE_2: list[sidb_charge_state] = ...

SIDB_CHARGE_STATES_BASE_3: list[sidb_charge_state] = ...

def sidb_charge_states_for_base_number(base: int) -> list[sidb_charge_state]:
    """
    List the charge states considered by a simulation.

    Args:
        base: Number of states to consider, normally 2 or 3.

    Returns:
        A list containing the negative and neutral states for base 2.
        Every other base also includes the positive state.

    Raises:
        TypeError: If ``base`` is outside the range 0 to 255.
    """

def charge_state_to_sign(cs: sidb_charge_state) -> int:
    """
    Convert a charge state to a signed integer.

    Args:
        cs: Charge state to convert.

    Returns:
        -1 for a negative state, 1 for a positive state, and 0 for a
        neutral state or an empty site.
    """

def sign_to_charge_state(sg: int) -> sidb_charge_state:
    """
    Convert a signed integer to a charge state.

    Args:
        sg: Charge in units of the elementary charge.

    Returns:
        The negative, neutral, or positive state for -1, 0, or 1, respectively.
        Other values map to ``sidb_charge_state.NONE``.

    Raises:
        TypeError: If ``sg`` is outside the range -128 to 127.
    """

def charge_configuration_to_string(cc: Sequence[sidb_charge_state]) -> str:
    """
    Format an ordered sequence of charge states.

    Args:
        cc: Charge states in the desired display order.

    Returns:
        A string with ``-``, ``0``, and ``+`` for negative, neutral, and positive
        charges. Empty sites are omitted.
    """

class sidb_simulation_parameters:
    """Physical parameters for the screened Coulomb model of an SiDB system."""

    def __init__(
        self,
        *,
        base_number: int = 3,
        mu_minus: float = -0.32,
        relative_permittivity: float = 5.6,
        screening_distance: float = 5.0,
    ) -> None:
        """
        Set the physical model using keyword arguments.

        Args:
            base_number: Use 2 for negative and neutral states or 3 (the default)
                to include positive states.
            mu_minus: Finite neutral-to-negative transition energy in eV.
                Defaults to -0.32 eV.
            relative_permittivity: Positive, finite relative permittivity (dimensionless).
                Defaults to 5.6.
            screening_distance: Positive Thomas-Fermi screening distance in nm.
                Defaults to 5.0 nm. Use ``math.inf`` to disable screening.

        Raises:
            TypeError: If ``base_number`` is outside the range 0 to 255.
            ValueError: If a physical parameter is invalid or ``base_number`` is
                representable but neither 2 nor 3.
        """

    @property
    def epsilon_r(self) -> float:
        """
        Relative permittivity of the silicon surface (dimensionless).

        Raises:
            ValueError: If assigned a nonpositive or nonfinite value.
        """

    @epsilon_r.setter
    def epsilon_r(self, arg: float, /) -> None: ...
    @property
    def lambda_tf(self) -> float:
        """
        Thomas-Fermi screening distance in nm, or ``math.inf`` for no screening.

        Raises:
            ValueError: If assigned a nonpositive value or NaN.
        """

    @lambda_tf.setter
    def lambda_tf(self, arg: float, /) -> None: ...
    @property
    def mu_minus(self) -> float:
        """
        Neutral-to-negative charge transition energy in eV.

        Raises:
            ValueError: If assigned a nonfinite value.
        """

    @mu_minus.setter
    def mu_minus(self, arg: float, /) -> None: ...
    @property
    def base(self) -> int:
        """
        Number of charge states per SiDB. Use 2 for negative and neutral
        states or 3 to include positive states.

        Raises:
            TypeError: If the value is outside the range 0 to 255.
            ValueError: If the value is in that range but is neither 2 nor 3.
        """

    @base.setter
    def base(self, arg: int, /) -> None: ...
    def k(self) -> float:
        """Return the Coulomb constant divided by ``epsilon_r``, in N m²/C²."""

    def mu_plus(self) -> float:
        """
        Return the positive-to-neutral transition energy, ``mu_minus - 0.59``, in eV.
        """

def potential_to_distance_conversion(
    potential: float,
    precision: int,
    *,
    base: int = 3,
    mu_minus: float = -0.32,
    epsilon_r: float = 5.6,
    lambda_tf: float = 5.0,
) -> float:
    """
    Find the distance at which one elementary charge produces a given potential.

    The search bisects an interval of distances until it locates the inverse
    of the screened Coulomb potential. The result rounds upward to the requested
    precision. Floating-point resolution can limit the accuracy.

    Args:
        potential: Nonnegative potential magnitude in volts.
        precision: Number of decimal places in the distance, from 0 to 15.
        base: Number of charge states, either 2 or 3.
        mu_minus: Finite neutral-to-negative charge transition energy in eV.
        epsilon_r: Positive, finite relative permittivity (dimensionless).
        lambda_tf: Positive Thomas-Fermi screening length in nm. Use ``math.inf``
            to disable screening.

    Returns:
        The distance in nm, with a minimum of ``10 ** -precision`` for very large
        or infinite potentials. Zero potential or a distance too large to
        represent gives ``math.inf``.

    Raises:
        TypeError: If ``precision`` is negative.
        ValueError: If ``potential`` is negative or NaN, ``precision`` exceeds 15,
            or a physical parameter is outside its allowed range.
    """
