# Copyright (c) 2018 - 2023 Marcel Walter
# Copyright (c) 2023 - present Chair for Design Automation, Technical University of Munich
# All rights reserved.
#
# SPDX-License-Identifier: MIT
#
# Licensed under the MIT License

"""Analyze the logical behavior of SiDB gates and circuits."""

import datetime as dt
import enum
import sys
from collections.abc import Callable, Iterator, Sequence
from typing import Annotated, Self, overload

import numpy as np
from numpy.typing import NDArray

import mnt.pyfiction.sidb
import mnt.pyfiction.sidb.simulation
import mnt.pyfiction.synthesis

if sys.version_info >= (3, 12):
    from typing import override
else:
    from typing_extensions import override

class input_bdl_configuration(enum.Enum):
    """How perturbers represent input bits on BDL wires."""

    PERTURBER_ABSENCE_ENCODED = 1
    """Use a perturber for 1 and no perturber for 0."""

    PERTURBER_DISTANCE_ENCODED = 0
    """Use the nearer perturber for 1 and the farther one for 0."""

class bdl_input_iterator:
    """
    Iterate over layouts with successive binary input patterns applied.

    The first input pair in layout order encodes the most significant bit.
    For a 1, keep the SiDB nearer the wire end. For a 0, keep the farther
    one with distance encoding (the default) or neither with absence encoding.
    Each call to next() returns a layout and advances the current pattern.
    """

    @overload
    def __init__(
        self,
        lyt: mnt.pyfiction.sidb.sidb_layout,
        *,
        threshold_bdl_interdistance: float = 2.0,
        minimum_distance: float = 0.75,
        maximum_distance: float = 1.5,
        input_bdl_config: input_bdl_configuration = ...,
    ) -> None:
        """
        Start at input pattern zero and detect wires from the layout.

        Args:
            lyt: SiDB layout whose input pairs encode the bits.
            threshold_bdl_interdistance: Adjacent BDL pairs must be closer than this distance in nm.
            minimum_distance: Lower bound in nm on the SiDB separation within a BDL pair.
            maximum_distance: Upper bound in nm on the SiDB separation within a BDL pair.
            input_bdl_config: Encode input bits by perturber presence or distance.

        Raises:
            ValueError: If the layout has more than 63 input pairs, a distance bound
                is NaN, or minimum_distance exceeds maximum_distance.
            IndexError: If a site has an invalid lattice basis index.
        """

    @overload
    def __init__(
        self,
        lyt: mnt.pyfiction.sidb.sidb_layout,
        input_wires: Sequence[bdl_wire],
        *,
        minimum_distance: float = 0.75,
        maximum_distance: float = 1.5,
        input_bdl_config: input_bdl_configuration = ...,
    ) -> None:
        """
        Start at input pattern zero using known input wires.

        Args:
            lyt: SiDB layout whose input pairs encode the bits.
            input_wires: Precomputed wires corresponding to the input pairs.
            minimum_distance: Lower bound in nm on the SiDB separation within a BDL pair.
            maximum_distance: Upper bound in nm on the SiDB separation within a BDL pair.
            input_bdl_config: Encode input bits by perturber presence or distance.

        Raises:
            ValueError: If the layout has more than 63 input pairs, a distance bound
                is NaN, or minimum_distance exceeds maximum_distance.
            IndexError: If a site has an invalid lattice basis index.
        """

    def __iter__(self) -> bdl_input_iterator:
        """Return this iterator at its current position."""

    def __next__(self) -> mnt.pyfiction.sidb.sidb_layout:
        """
        Advance by one input pattern.

        Returns:
            The layout for the pattern before advancement.

        Raises:
            StopIteration: If all input patterns have been visited.
        """

    @override
    def __eq__(self, m: object) -> bool:
        """
        Check whether the current pattern equals an index.

        Args:
            m: Pattern index to compare.

        Returns:
            True if the current index equals m.
        """

    @override
    def __ne__(self, m: object) -> bool:
        """
        Check whether the current pattern differs from an index.

        Args:
            m: Pattern index to compare.

        Returns:
            True if the current index differs from m.
        """

    def __lt__(self, m: int) -> bool:
        """
        Check whether the current pattern precedes an index.

        Args:
            m: Pattern index to compare.

        Returns:
            True if the current index is less than m.
        """

    def __le__(self, m: int) -> bool:
        """
        Check whether the current pattern is at or before an index.

        Args:
            m: Pattern index to compare.

        Returns:
            True if the current index is at most m.
        """

    def __gt__(self, m: int) -> bool:
        """
        Check whether the current pattern follows an index.

        Args:
            m: Pattern index to compare.

        Returns:
            True if the current index exceeds m.
        """

    def __ge__(self, m: int) -> bool:
        """
        Check whether the current pattern is at or after an index.

        Args:
            m: Pattern index to compare.

        Returns:
            True if the current index is at least m.
        """

    def __add__(self, m: int) -> bdl_input_iterator:
        """
        Advance a copy of this iterator.

        Args:
            m: Number of input patterns to advance.

        Returns:
            A new iterator at the current index plus m.
        """

    def __iadd__(self, m: int) -> Self:
        """
        Advance this iterator in place.

        Args:
            m: Number of input patterns to advance.

        Returns:
            This iterator after updating its index.
        """

    def __sub__(self, m: int) -> bdl_input_iterator:
        """
        Move a copy of this iterator backward.

        Args:
            m: Number of input patterns to move back.

        Returns:
            A new iterator at the current index minus m.
        """

    def __isub__(self, m: int) -> Self:
        """
        Move this iterator backward in place.

        Args:
            m: Number of input patterns to move back.

        Returns:
            This iterator after updating its index.
        """

    def __getitem__(self, m: int) -> bdl_input_iterator:
        """
        Look up an iterator by relative offset.

        Args:
            m: Offset from the current input pattern.

        Returns:
            A new iterator at the current index plus m. Call get_layout() on it
            to retrieve the corresponding layout.
        """

    def num_input_pairs(self) -> int:
        """Return the number of input BDL pairs, one per input bit."""

    def get_current_input_index(self) -> int:
        """Return the zero-based index of the current input pattern."""

    def get_layout(self) -> mnt.pyfiction.sidb.sidb_layout:
        """
        Return the layout for the current pattern without advancing the iterator.
        """

    __hash__: None = None

@overload
def generate_bdl_input_pattern_layouts(
    lyt: mnt.pyfiction.sidb.sidb_layout,
    *,
    threshold_bdl_interdistance: float = 2.0,
    minimum_distance: float = 0.75,
    maximum_distance: float = 1.5,
    input_bdl_config: input_bdl_configuration = ...,
) -> list[mnt.pyfiction.sidb.sidb_layout]:
    """
    Generate a layout for every input pattern using automatically detected wires.

    Args:
        lyt: SiDB layout whose input pairs encode the bits.
        threshold_bdl_interdistance: Adjacent BDL pairs must be closer than this distance in nm.
        minimum_distance: Lower bound in nm on the SiDB separation within a BDL pair.
        maximum_distance: Upper bound in nm on the SiDB separation within a BDL pair.
        input_bdl_config: Encode input bits by perturber presence or distance.

    Returns:
        A list of layouts in increasing pattern order, starting at zero. The list
        is empty if the input pairs and wire endpoints cannot be matched.

    Raises:
        ValueError: If the layout has more than 63 input pairs, a distance bound
            is NaN, or minimum_distance exceeds maximum_distance.
        IndexError: If a site has an invalid lattice basis index.
    """

@overload
def generate_bdl_input_pattern_layouts(
    lyt: mnt.pyfiction.sidb.sidb_layout,
    input_wires: Sequence[bdl_wire],
    *,
    minimum_distance: float = 0.75,
    maximum_distance: float = 1.5,
    input_bdl_config: input_bdl_configuration = ...,
) -> list[mnt.pyfiction.sidb.sidb_layout]:
    """
    Generate a layout for every input pattern using known input wires.

    Args:
        lyt: SiDB layout whose input pairs encode the bits.
        input_wires: Precomputed wires corresponding to the input pairs.
        minimum_distance: Lower bound in nm on the SiDB separation within a BDL pair.
        maximum_distance: Upper bound in nm on the SiDB separation within a BDL pair.
        input_bdl_config: Encode input bits by perturber presence or distance.

    Returns:
        A list of layouts in increasing pattern order, starting at zero. The list
        is empty if the input pairs and wire endpoints cannot be matched.

    Raises:
        ValueError: If the layout has more than 63 input pairs, a distance bound
            is NaN, or minimum_distance exceeds maximum_distance.
        IndexError: If a site has an invalid lattice basis index.
    """

class bdl_pair:
    """
    Two SiDBs with the same tag that can share a charge in binary-dot logic (BDL).
    """

    @overload
    def __init__(self) -> None:
        """Create a pair with default sites and tag."""

    @overload
    def __init__(
        self, t: mnt.pyfiction.sidb.sidb_dot_tag, u: mnt.pyfiction.sidb.lattice_site, l: mnt.pyfiction.sidb.lattice_site
    ) -> None:
        """
        Group two SiDB sites into a BDL pair.

        Args:
            t: Tag shared by the two SiDBs.
            u: Upper lattice site.
            l: Lower lattice site.
        """

    @property
    def type(self) -> mnt.pyfiction.sidb.sidb_dot_tag:
        """Tag shared by the two SiDBs."""

    @property
    def upper(self) -> mnt.pyfiction.sidb.lattice_site:
        """Upper site of the pair in lattice order."""

    @property
    def lower(self) -> mnt.pyfiction.sidb.lattice_site:
        """Lower site of the pair in lattice order."""

    @override
    def __eq__(self, arg: object, /) -> bool:
        """
        Compare a pair for equality.

        Args:
            arg: Object to compare with this pair.

        Returns:
            True if the tag and both sites match.
        """

    @override
    def __ne__(self, arg: object, /) -> bool:
        """
        Compare a pair for inequality.

        Args:
            arg: Object to compare with this pair.

        Returns:
            True if the tag or either site differs.
        """

    def __lt__(self, arg: bdl_pair, /) -> bool:
        """
        Compare pairs by upper site and then by lower site.

        Args:
            arg: Another BDL pair.

        Returns:
            True if this pair precedes arg in lattice order, ignoring the tags.
        """

    @override
    def __hash__(self) -> int:
        """Return a hash based on the upper and lower lattice sites."""

def detect_bdl_pairs(
    lyt: mnt.pyfiction.sidb.sidb_layout,
    type: mnt.pyfiction.sidb.sidb_dot_tag | None = None,
    *,
    minimum_distance: float = 0.75,
    maximum_distance: float = 1.5,
) -> list[bdl_pair]:
    """
    Find disjoint BDL pairs by considering the shortest eligible distances first.

    Distances follow the layout's lattice. The lower bound excludes closely
    spaced dots such as those in atomic wires.

    Args:
        lyt: SiDB layout to inspect.
        type: Dot tag to match, or None to search input, output, and normal SiDBs separately.
        minimum_distance: Lower bound in nm on the SiDB separation within a BDL pair.
        maximum_distance: Upper bound in nm on the SiDB separation within a BDL pair.

    Returns:
        Pairs within the inclusive distance bounds, sorted in lattice order
        within each tag. With type=None, input pairs come first, followed by
        output pairs and then normal pairs.

    Raises:
        ValueError: If either distance bound is NaN or minimum_distance exceeds maximum_distance.
        IndexError: If a site has an invalid lattice basis index.
    """

class bdl_wire_selection(enum.Enum):
    """Which kinds of BDL wires to detect."""

    ALL = 0
    """Find all wires."""

    INPUT = 1
    """Find wires with an input pair."""

    OUTPUT = 2
    """Find wires with an output pair."""

ALL: bdl_wire_selection = ...

INPUT: bdl_wire_selection = ...

OUTPUT: bdl_wire_selection = ...

class bdl_wire:
    """
    A chain of BDL pairs with a port and optional endpoints.

    Input and output pairs form the endpoints when present. For a wire with
    only one port, the opposite end is the farthest pair by Euclidean distance
    in lattice indices x and y, ignoring the basis index. Wires with fewer
    than two pairs or only normal pairs have no port. Direction updates leave
    their endpoints unchanged, so adding only normal pairs to an empty wire
    leaves both endpoints unset.
    """

    @overload
    def __init__(self) -> None:
        """Create an empty wire without endpoints."""

    @overload
    def __init__(self, p: Sequence[bdl_pair]) -> None:
        """
        Create a wire and determine its direction.

        Args:
            p: Sequence of BDL pairs. The first and last pairs initialize the endpoints.
        """

    class port_direction:
        """Orientation and primary input and output flags for a wire port."""

        def __init__(
            self, direction: bdl_wire.port_direction.cardinal = ..., pi: bool = False, po: bool = False
        ) -> None:
            """
            Create a wire port.

            Args:
                direction: Compass direction of the port.
                pi: True for a primary input.
                po: True for a primary output.
            """

        class cardinal(enum.Enum):
            """Compass directions available for a wire port."""

            NORTH = 0
            """Point north."""

            NORTH_EAST = 1
            """Point northeast."""

            EAST = 2
            """Point east."""

            SOUTH_EAST = 3
            """Point southeast."""

            SOUTH = 4
            """Point south."""

            SOUTH_WEST = 5
            """Point southwest."""

            WEST = 6
            """Point west."""

            NORTH_WEST = 7
            """Point northwest."""

            NONE = 8
            """Leave the port unoriented."""

        @property
        def dir(self) -> int:
            """Integer code of the compass direction."""

        @dir.setter
        def dir(self, arg: int, /) -> None: ...
        @property
        def pi(self) -> bool:
            """True if the port is a primary input."""

        @pi.setter
        def pi(self, arg: bool, /) -> None: ...
        @property
        def po(self) -> bool:
            """True if the port is a primary output."""

        @po.setter
        def po(self, arg: bool, /) -> None: ...

    @property
    def pairs(self) -> list[bdl_pair]:
        """List of BDL pairs in the wire, initially empty."""

    @pairs.setter
    def pairs(self, arg: Sequence[bdl_pair], /) -> None: ...
    @property
    def direction(self) -> bdl_wire.port_direction:
        """Port orientation (initially NONE) and input and output flags."""

    @direction.setter
    def direction(self, arg: bdl_wire.port_direction, /) -> None: ...
    @property
    def first_bdl_pair(self) -> bdl_pair | None:
        """First pair in signal order, or None if unset."""

    @first_bdl_pair.setter
    def first_bdl_pair(self, arg: bdl_pair | None, /) -> None: ...
    @property
    def last_bdl_pair(self) -> bdl_pair | None:
        """Last pair in signal order, or None if unset."""

    @last_bdl_pair.setter
    def last_bdl_pair(self, arg: bdl_pair | None, /) -> None: ...
    def add_bdl_pair(self, pair: bdl_pair) -> None:
        """
        Add a pair, sort the pairs, and update the wire direction.

        Args:
            pair: BDL pair to add.
        """

    def erase_bdl_pair(self, pair: bdl_pair) -> None:
        """
        Remove all matching pairs and update the direction if the wire changed.

        Args:
            pair: BDL pair to remove.
        """

    def find_bdl_pair_by_type(self, t: mnt.pyfiction.sidb.sidb_dot_tag) -> bdl_pair | None:
        """
        Find the first pair with a given tag.

        Args:
            t: SiDB tag to search for.

        Returns:
            The first matching BDL pair, or None if there is no match.
        """

    @override
    def __eq__(self, arg: object, /) -> bool:
        """
        Compare wires for equality.

        Args:
            arg: Object to compare with this wire.

        Returns:
            True if the pairs, port, and endpoints match.
        """

    @override
    def __ne__(self, arg: object, /) -> bool:
        """
        Compare wires for inequality.

        Args:
            arg: Object to compare with this wire.

        Returns:
            True if the pairs, port, or endpoints differ.
        """

    __hash__: None = None

def detect_bdl_wires(
    lyt: mnt.pyfiction.sidb.sidb_layout,
    *,
    threshold_bdl_interdistance: float = 2.0,
    minimum_distance: float = 0.75,
    maximum_distance: float = 1.5,
    wire_selection: bdl_wire_selection = ...,
) -> list[bdl_wire]:
    """
    Connect neighboring BDL pairs into wires.

    Args:
        lyt: SiDB layout to inspect.
        threshold_bdl_interdistance: Adjacent BDL pairs must be closer than this distance in nm.
        minimum_distance: Lower bound in nm on the SiDB separation within a BDL pair.
        maximum_distance: Upper bound in nm on the SiDB separation within a BDL pair.
        wire_selection: Select all wires or restrict the search to input or output wires.

    Returns:
        A list of BDL wires matching the selection.

    Raises:
        ValueError: If either distance bound is NaN or minimum_distance exceeds maximum_distance.
        IndexError: If a site has an invalid lattice basis index.
    """

class operational_status(enum.Enum):
    """Outcome of an operational check."""

    OPERATIONAL = 0
    """The gate passes the selected check for every input."""

    NON_OPERATIONAL = 1
    """The gate fails the selected check."""

class operational_condition(enum.Enum):
    """How wire kinks affect the operational check."""

    TOLERATE_KINKS = 0
    """Accept correct outputs even if a wire contains a kink."""

    REJECT_KINKS = 1
    """Reject a configuration with a kink even if its outputs are correct."""

class operational_analysis_strategy(enum.Enum):
    """How to decide whether an SiDB gate is operational."""

    SIMULATION_ONLY = 0
    """Check the gate by physical simulation without preliminary filtering."""

    FILTER_ONLY = 1
    """
    Approximate operation by accepting any layout that passes the filters.

    Filtering requires kink rejection and logic sites. Otherwise, is_operational
    falls back to simulation. A domain sweep using only filters is called an
    operational domain sketch. It can classify a non-operational gate as operational.
    """

    FILTER_THEN_SIMULATION = 2
    """
    Filter out failing layouts when possible and simulate the remaining candidates.

    Filtering only saves work when the check rejects kinks and the layout
    has logic sites to filter.
    """

class operational_condition_positive_charges(enum.Enum):
    """Policy for possible positive charges."""

    DEFAULT = 0
    """
    Reject possible positive charges in base 2 and simulate them in base 3.
    """

    REJECT_POSITIVE_CHARGES = 1
    """Reject possible positive charges."""

    TOLERATE_POSITIVE_CHARGES = 2
    """
    Skip the positive-charge precheck. A base-2 verdict covers negative and neutral charges only. Use base 3 with a compatible engine to include positive charge states.
    """

@overload
def is_operational(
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
    input_bdl_config: input_bdl_configuration = ...,
    op_condition: operational_condition = ...,
    op_condition_positive_charges: operational_condition_positive_charges = ...,
    strategy_to_analyze_operational_status: operational_analysis_strategy = ...,
) -> tuple[operational_status, int]:
    """
    Check the gate against its truth tables for every input pattern.

    The layout supplies the BDL wires and logic sites for filtering.

    Args:
        lyt: SiDB gate layout to check.
        spec: One truth table per output, all with the same number of inputs.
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
        op_condition_positive_charges: Select whether to reject possible positive charges.
        strategy_to_analyze_operational_status: How to combine filtering and simulation.

    Returns:
        A tuple of the operational status and the number of simulator invocations.
        With kink rejection and a nonempty canvas, ``FILTER_ONLY`` can report
        false positives because it skips simulation. When simulation runs,
        every ground state must satisfy the outputs and kink policy. It stops
        at the first failing input. By default, possible positive charges in base 2 also
        rule out operation.

    Raises:
        ValueError: If spec is empty or has inconsistent input counts, physical parameters
            are invalid, distance bounds are NaN or reversed, or ClusterComplete has
            a finite budget. QuickSim rejects charged defects and requires base 2
            for operational simulation. Filtering supports at most 63 output wires
            and 64 canvas SiDBs.
        IndexError: If a site has an invalid lattice basis index.
        TimeoutError: If the total time budget expires.
    """

@overload
def is_operational(
    lyt: mnt.pyfiction.sidb.sidb_layout,
    spec: Sequence[mnt.pyfiction.synthesis.dynamic_truth_table],
    input_bdl_wire: Sequence[bdl_wire],
    output_bdl_wire: Sequence[bdl_wire],
    *,
    timeout: int = ...,
    base: int = 3,
    mu_minus: float = -0.32,
    epsilon_r: float = 5.6,
    lambda_tf: float = 5.0,
    sim_engine: mnt.pyfiction.sidb.simulation.sidb_simulation_engine = ...,
    minimum_distance: float = 0.75,
    maximum_distance: float = 1.5,
    input_bdl_config: input_bdl_configuration = ...,
    op_condition: operational_condition = ...,
    op_condition_positive_charges: operational_condition_positive_charges = ...,
    strategy_to_analyze_operational_status: operational_analysis_strategy = ...,
    canvas_lyt: mnt.pyfiction.sidb.sidb_layout | None = None,
) -> tuple[operational_status, int]:
    """
    Check gate operation for all inputs using precomputed BDL wires.

    Args:
        lyt: SiDB gate layout to check.
        spec: One truth table per output, all with the same number of inputs.
        input_bdl_wire: Sequence of input wires in input bit order.
        output_bdl_wire: Sequence of output wires in truth table order.
        timeout: Total time budget in milliseconds. The default is unlimited and zero expires immediately.
        base: Number of charge states. Use 2 for negative and neutral, or 3 to include positive charges.
        mu_minus: Finite neutral-to-negative transition energy in eV.
        epsilon_r: Positive, finite relative permittivity (dimensionless).
        lambda_tf: Positive Thomas-Fermi screening length in nm. Use math.inf to disable screening.
        sim_engine: SiDB simulation engine. ClusterComplete requires an unlimited budget.
        minimum_distance: Lower bound in nm on the SiDB separation within a BDL pair.
        maximum_distance: Upper bound in nm on the SiDB separation within a BDL pair.
        input_bdl_config: Encode input bits by perturber presence or distance.
        op_condition: Whether to tolerate or reject kinks along BDL wires.
        op_condition_positive_charges: Select whether to reject possible positive charges.
        strategy_to_analyze_operational_status: How to combine filtering and simulation.
        canvas_lyt: Optional layout of the logic sites to use for filtering.
            None selects the logic sites in lyt.

    Returns:
        A tuple of the operational status and the number of simulator invocations.
        With kink rejection and a nonempty canvas, ``FILTER_ONLY`` can report
        false positives because it skips simulation. When simulation runs,
        every ground state must satisfy the outputs and kink policy. It stops
        at the first failing input. By default, possible positive charges in base 2 also
        rule out operation.

    Raises:
        ValueError: If spec is empty or has inconsistent input counts, physical parameters
            are invalid, distance bounds are NaN or reversed, or ClusterComplete has
            a finite budget. QuickSim rejects charged defects and requires base 2
            for operational simulation. Filtering supports at most 63 output wires
            and 64 canvas SiDBs.
            Filtering with kink rejection also fails if a canvas site is absent from the layout.
        IndexError: If a site has an invalid lattice basis index.
        TimeoutError: If the total time budget expires.
    """

@overload
def is_operational(
    input_pattern_layouts: Sequence[mnt.pyfiction.sidb.sidb_layout],
    spec: Sequence[mnt.pyfiction.synthesis.dynamic_truth_table],
    input_bdl_wire: Sequence[bdl_wire],
    output_bdl_wire: Sequence[bdl_wire],
    *,
    timeout: int = ...,
    base: int = 3,
    mu_minus: float = -0.32,
    epsilon_r: float = 5.6,
    lambda_tf: float = 5.0,
    sim_engine: mnt.pyfiction.sidb.simulation.sidb_simulation_engine = ...,
    minimum_distance: float = 0.75,
    maximum_distance: float = 1.5,
    input_bdl_config: input_bdl_configuration = ...,
    op_condition: operational_condition = ...,
    op_condition_positive_charges: operational_condition_positive_charges = ...,
    strategy_to_analyze_operational_status: operational_analysis_strategy = ...,
    canvas_lyt: mnt.pyfiction.sidb.sidb_layout | None = None,
) -> tuple[operational_status, int]:
    """
    Check gate operation using a layout for each input pattern.

    Args:
        input_pattern_layouts: Layouts ordered by the input pattern index.
        spec: One truth table per output, all with the same number of inputs.
        input_bdl_wire: Sequence of input wires in input bit order.
        output_bdl_wire: Sequence of output wires in truth table order.
        timeout: Total time budget in milliseconds. The default is unlimited and zero expires immediately.
        base: Number of charge states. Use 2 for negative and neutral, or 3 to include positive charges.
        mu_minus: Finite neutral-to-negative transition energy in eV.
        epsilon_r: Positive, finite relative permittivity (dimensionless).
        lambda_tf: Positive Thomas-Fermi screening length in nm. Use math.inf to disable screening.
        sim_engine: SiDB simulation engine. ClusterComplete requires an unlimited budget.
        minimum_distance: Lower bound in nm on the SiDB separation within a BDL pair.
        maximum_distance: Upper bound in nm on the SiDB separation within a BDL pair.
        input_bdl_config: Ignored because the supplied layouts already encode the inputs.
        op_condition: Whether to tolerate or reject kinks along BDL wires.
        op_condition_positive_charges: Select whether to reject possible positive charges.
        strategy_to_analyze_operational_status: How to combine filtering and simulation.
        canvas_lyt: Optional layout of the logic sites to use for filtering.
            None selects the logic sites in the first layout.

    Returns:
        A tuple of the operational status and the number of simulator invocations.
        With kink rejection and a nonempty canvas, ``FILTER_ONLY`` can report
        false positives because it skips simulation. When simulation runs,
        every ground state must satisfy the outputs and kink policy. It stops
        at the first failing input. By default, possible positive charges in base 2 also
        rule out operation.

    Raises:
        ValueError: If spec is empty or has inconsistent input counts, physical parameters
            are invalid, distance bounds are NaN or reversed, or ClusterComplete has
            a finite budget. QuickSim rejects charged defects and requires base 2
            for operational simulation. Filtering supports at most 63 output wires
            and 64 canvas SiDBs.
            Filtering with kink rejection also fails if a canvas site is absent from the layout.
            The layout count must equal the number of input patterns.
        IndexError: If a site has an invalid lattice basis index.
        TimeoutError: If the total time budget expires.
    """

@overload
def operational_input_patterns(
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
    input_bdl_config: input_bdl_configuration = ...,
    op_condition: operational_condition = ...,
    op_condition_positive_charges: operational_condition_positive_charges = ...,
    strategy_to_analyze_operational_status: operational_analysis_strategy = ...,
) -> set[int]:
    """
    Find the input patterns that produce the specified outputs.

    Args:
        lyt: SiDB gate layout to check.
        spec: One truth table per output, all with the same number of inputs.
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
        op_condition_positive_charges: Select whether to reject possible positive charges.
        strategy_to_analyze_operational_status: Ignored when listing individual input
            patterns. This check always uses simulation.

    Returns:
        A set of zero-based pattern indices for which the gate operates correctly.

    Raises:
        ValueError: If spec is empty or has inconsistent input counts, physical parameters
            are invalid, distance bounds are NaN or reversed, or ClusterComplete has
            a finite budget. QuickSim rejects charged defects and requires base 2
            for operational simulation.
        IndexError: If a site has an invalid lattice basis index.
        TimeoutError: If the total time budget expires.
    """

@overload
def operational_input_patterns(
    lyt: mnt.pyfiction.sidb.sidb_layout,
    spec: Sequence[mnt.pyfiction.synthesis.dynamic_truth_table],
    input_bdl_wire: Sequence[bdl_wire],
    output_bdl_wire: Sequence[bdl_wire],
    *,
    timeout: int = ...,
    base: int = 3,
    mu_minus: float = -0.32,
    epsilon_r: float = 5.6,
    lambda_tf: float = 5.0,
    sim_engine: mnt.pyfiction.sidb.simulation.sidb_simulation_engine = ...,
    minimum_distance: float = 0.75,
    maximum_distance: float = 1.5,
    input_bdl_config: input_bdl_configuration = ...,
    op_condition: operational_condition = ...,
    op_condition_positive_charges: operational_condition_positive_charges = ...,
    strategy_to_analyze_operational_status: operational_analysis_strategy = ...,
    canvas_lyt: mnt.pyfiction.sidb.sidb_layout | None = None,
) -> set[int]:
    """
    Find the operational input patterns using precomputed BDL wires.

    Args:
        lyt: SiDB gate layout to check.
        spec: One truth table per output, all with the same number of inputs.
        input_bdl_wire: Sequence of input wires in input bit order.
        output_bdl_wire: Sequence of output wires in truth table order.
        timeout: Total time budget in milliseconds. The default is unlimited and zero expires immediately.
        base: Number of charge states. Use 2 for negative and neutral, or 3 to include positive charges.
        mu_minus: Finite neutral-to-negative transition energy in eV.
        epsilon_r: Positive, finite relative permittivity (dimensionless).
        lambda_tf: Positive Thomas-Fermi screening length in nm. Use math.inf to disable screening.
        sim_engine: SiDB simulation engine. ClusterComplete requires an unlimited budget.
        minimum_distance: Lower bound in nm on the SiDB separation within a BDL pair.
        maximum_distance: Upper bound in nm on the SiDB separation within a BDL pair.
        input_bdl_config: Encode input bits by perturber presence or distance.
        op_condition: Whether to tolerate or reject kinks along BDL wires.
        op_condition_positive_charges: Select whether to reject possible positive charges.
        strategy_to_analyze_operational_status: Ignored when listing individual input
            patterns. This check always uses simulation.
        canvas_lyt: Optional filtering canvas. This check does not apply filters.

    Returns:
        A set of zero-based pattern indices for which the gate operates correctly.

    Raises:
        ValueError: If spec is empty or has inconsistent input counts, physical parameters
            are invalid, distance bounds are NaN or reversed, or ClusterComplete has
            a finite budget. QuickSim rejects charged defects and requires base 2
            for operational simulation.
        IndexError: If a site has an invalid lattice basis index.
        TimeoutError: If the total time budget expires.
    """

@overload
def kink_induced_non_operational_input_patterns(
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
    input_bdl_config: input_bdl_configuration = ...,
    op_condition: operational_condition = ...,
    op_condition_positive_charges: operational_condition_positive_charges = ...,
    strategy_to_analyze_operational_status: operational_analysis_strategy = ...,
) -> set[int]:
    """
    Identify input patterns that fail because of wire kinks.

    Args:
        lyt: SiDB gate layout to check.
        spec: One truth table per output, all with the same number of inputs.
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
        op_condition: Ignored for this check, which always rejects kinks.
        op_condition_positive_charges: Select whether to reject possible positive charges.
        strategy_to_analyze_operational_status: Ignored when listing individual input
            patterns. This check always uses simulation.

    Returns:
        A set of zero-based input indices for which a wire kink causes failure.

    Raises:
        ValueError: If spec is empty or has inconsistent input counts, physical parameters
            are invalid, distance bounds are NaN or reversed, or ClusterComplete has
            a finite budget. QuickSim rejects charged defects and requires base 2
            for operational simulation.
        IndexError: If a site has an invalid lattice basis index.
        TimeoutError: If the total time budget expires.
    """

@overload
def kink_induced_non_operational_input_patterns(
    lyt: mnt.pyfiction.sidb.sidb_layout,
    spec: Sequence[mnt.pyfiction.synthesis.dynamic_truth_table],
    input_bdl_wire: Sequence[bdl_wire],
    output_bdl_wire: Sequence[bdl_wire],
    *,
    timeout: int = ...,
    base: int = 3,
    mu_minus: float = -0.32,
    epsilon_r: float = 5.6,
    lambda_tf: float = 5.0,
    sim_engine: mnt.pyfiction.sidb.simulation.sidb_simulation_engine = ...,
    minimum_distance: float = 0.75,
    maximum_distance: float = 1.5,
    input_bdl_config: input_bdl_configuration = ...,
    op_condition: operational_condition = ...,
    op_condition_positive_charges: operational_condition_positive_charges = ...,
    strategy_to_analyze_operational_status: operational_analysis_strategy = ...,
    canvas_lyt: mnt.pyfiction.sidb.sidb_layout | None = None,
) -> set[int]:
    """
    Identify input patterns that fail because of kinks on the supplied wires.

    Args:
        lyt: SiDB gate layout to check.
        spec: One truth table per output, all with the same number of inputs.
        input_bdl_wire: Sequence of input wires in input bit order.
        output_bdl_wire: Sequence of output wires in truth table order.
        timeout: Total time budget in milliseconds. The default is unlimited and zero expires immediately.
        base: Number of charge states. Use 2 for negative and neutral, or 3 to include positive charges.
        mu_minus: Finite neutral-to-negative transition energy in eV.
        epsilon_r: Positive, finite relative permittivity (dimensionless).
        lambda_tf: Positive Thomas-Fermi screening length in nm. Use math.inf to disable screening.
        sim_engine: SiDB simulation engine. ClusterComplete requires an unlimited budget.
        minimum_distance: Lower bound in nm on the SiDB separation within a BDL pair.
        maximum_distance: Upper bound in nm on the SiDB separation within a BDL pair.
        input_bdl_config: Encode input bits by perturber presence or distance.
        op_condition: Ignored for this check, which always rejects kinks.
        op_condition_positive_charges: Select whether to reject possible positive charges.
        strategy_to_analyze_operational_status: Ignored when listing individual input
            patterns. This check always uses simulation.
        canvas_lyt: Optional filtering canvas. This check does not apply filters.

    Returns:
        A set of zero-based input indices for which a wire kink causes failure.

    Raises:
        ValueError: If spec is empty or has inconsistent input counts, physical parameters
            are invalid, distance bounds are NaN or reversed, or ClusterComplete has
            a finite budget. QuickSim rejects charged defects and requires base 2
            for operational simulation.
        IndexError: If a site has an invalid lattice basis index.
        TimeoutError: If the total time budget expires.
    """

@overload
def is_kink_induced_non_operational(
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
    input_bdl_config: input_bdl_configuration = ...,
    op_condition: operational_condition = ...,
    op_condition_positive_charges: operational_condition_positive_charges = ...,
    strategy_to_analyze_operational_status: operational_analysis_strategy = ...,
) -> bool:
    """
    Check whether a wire kink causes the gate to fail.

    Args:
        lyt: SiDB gate layout to check.
        spec: One truth table per output, all with the same number of inputs.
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
        op_condition: Ignored for this check, which always rejects kinks.
        op_condition_positive_charges: Select whether to reject possible positive charges.
        strategy_to_analyze_operational_status: How to combine filtering and simulation.

    Returns:
        True if the operational check reports a kink as the reason for failure, otherwise False.

    Raises:
        ValueError: If spec is empty or has inconsistent input counts, physical parameters
            are invalid, distance bounds are NaN or reversed, or ClusterComplete has
            a finite budget. QuickSim rejects charged defects and requires base 2
            for operational simulation.
        IndexError: If a site has an invalid lattice basis index.
        TimeoutError: If the total time budget expires.
    """

@overload
def is_kink_induced_non_operational(
    lyt: mnt.pyfiction.sidb.sidb_layout,
    spec: Sequence[mnt.pyfiction.synthesis.dynamic_truth_table],
    input_bdl_wire: Sequence[bdl_wire],
    output_bdl_wire: Sequence[bdl_wire],
    *,
    timeout: int = ...,
    base: int = 3,
    mu_minus: float = -0.32,
    epsilon_r: float = 5.6,
    lambda_tf: float = 5.0,
    sim_engine: mnt.pyfiction.sidb.simulation.sidb_simulation_engine = ...,
    minimum_distance: float = 0.75,
    maximum_distance: float = 1.5,
    input_bdl_config: input_bdl_configuration = ...,
    op_condition: operational_condition = ...,
    op_condition_positive_charges: operational_condition_positive_charges = ...,
    strategy_to_analyze_operational_status: operational_analysis_strategy = ...,
    canvas_lyt: mnt.pyfiction.sidb.sidb_layout | None = None,
) -> bool:
    """
    Check whether a kink on the supplied wires causes the gate to fail.

    Args:
        lyt: SiDB gate layout to check.
        spec: One truth table per output, all with the same number of inputs.
        input_bdl_wire: Sequence of input wires in input bit order.
        output_bdl_wire: Sequence of output wires in truth table order.
        timeout: Total time budget in milliseconds. The default is unlimited and zero expires immediately.
        base: Number of charge states. Use 2 for negative and neutral, or 3 to include positive charges.
        mu_minus: Finite neutral-to-negative transition energy in eV.
        epsilon_r: Positive, finite relative permittivity (dimensionless).
        lambda_tf: Positive Thomas-Fermi screening length in nm. Use math.inf to disable screening.
        sim_engine: SiDB simulation engine. ClusterComplete requires an unlimited budget.
        minimum_distance: Lower bound in nm on the SiDB separation within a BDL pair.
        maximum_distance: Upper bound in nm on the SiDB separation within a BDL pair.
        input_bdl_config: Encode input bits by perturber presence or distance.
        op_condition: Ignored for this check, which always rejects kinks.
        op_condition_positive_charges: Select whether to reject possible positive charges.
        strategy_to_analyze_operational_status: How to combine filtering and simulation.
        canvas_lyt: Optional layout of the logic sites to use for filtering.

    Returns:
        True if the operational check reports a kink as the reason for failure, otherwise False.

    Raises:
        ValueError: If spec is empty or has inconsistent input counts, physical parameters
            are invalid, distance bounds are NaN or reversed, or ClusterComplete has
            a finite budget. QuickSim rejects charged defects and requires base 2
            for operational simulation.
            Filtering with kink rejection also fails if a canvas site is absent from the layout.
        IndexError: If a site has an invalid lattice basis index.
        TimeoutError: If the total time budget expires.
    """

class is_operational_params_termination_condition(enum.Enum):
    """When to stop evaluating input patterns."""

    ON_FIRST_NON_OPERATIONAL = 0

    ALL_INPUT_COMBINATIONS_ASSESSED = 1

class simulation_results_mode(enum.Enum):
    """Whether to keep results from physical simulations."""

    KEEP_SIMULATION_RESULTS = 1

    DISCARD_SIMULATION_RESULTS = 0

class operational_assessment_for_input:
    """Operational assessment for one input pattern."""

    def __init__(self, op_status: operational_status) -> None:
        """
        Create an assessment for an input pattern.

        Args:
            op_status: Initial operational status.
        """

    @property
    def status(self) -> operational_status:
        """Operational status of this input."""

    @property
    def simulation_results(self) -> mnt.pyfiction.sidb.simulation.sidb_simulation_result | None:
        """Retained simulation result, if available."""

class operational_assessment:
    """Operational assessment of a SiDB gate."""

    def __init__(self, op_status: operational_status) -> None:
        """
        Create an assessment for a gate.

        Args:
            op_status: Initial operational status.
        """

    @property
    def status(self) -> operational_status:
        """Overall operational status."""

    @property
    def simulator_invocations(self) -> int:
        """Number of simulator invocations."""

    @property
    def assessment_per_input(self) -> list[operational_assessment_for_input] | None:
        """Requested per-input assessments, in binary input order."""

@overload
def assess_operationality(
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
    input_bdl_config: input_bdl_configuration = ...,
    op_condition: operational_condition = ...,
    op_condition_positive_charges: operational_condition_positive_charges = ...,
    strategy_to_analyze_operational_status: operational_analysis_strategy = ...,
    termination_cond: is_operational_params_termination_condition = ...,
    simulation_results_retention: simulation_results_mode = ...,
) -> operational_assessment:
    """
    Assess the operational status of a gate with the physical and BDL options of is_operational.

    The default assessment stops on the first failure and returns the status and invocation count.
    ALL_INPUT_COMBINATIONS_ASSESSED records each input's status in binary input order.
    KEEP_SIMULATION_RESULTS retains available simulation results for the evaluated inputs.
    A filtered input can have a status without a simulation result.
    TOLERATE_POSITIVE_CHARGES skips the charge precheck. Use base 3 with a compatible engine to simulate positive charges.

    Args:
        lyt: SiDB gate layout to check.
        spec: One truth table per output, all with the same number of inputs.
        timeout: Time budget in milliseconds. The default is unlimited.
        base: Use 2 for negative and neutral charges or 3 to include positive charges.
        mu_minus: Neutral-to-negative transition energy in eV.
        epsilon_r: Relative permittivity.
        lambda_tf: Screening length in nm. Use math.inf to disable screening.
        sim_engine: Simulation engine for the input patterns.
        threshold_bdl_interdistance: Maximum separation in nm for adjacent BDL
            pairs during wire detection. Supplying wires skips detection.
        minimum_distance: Lower bound in nm on the SiDB separation within a BDL pair.
        maximum_distance: Upper bound in nm on the SiDB separation within a BDL pair.
        input_bdl_config: Encoding of input bits. Per-pattern layouts already
            encode the inputs and ignore this setting.
        op_condition: Whether to tolerate or reject kinks on BDL wires.
        op_condition_positive_charges: Policy for possible positive charges.
        strategy_to_analyze_operational_status: How to combine filtering and simulation.
        termination_cond: Stop at the first failure or assess every input.
        simulation_results_retention: Whether to retain simulation results.

    Returns:
        The overall status, simulator invocation count, and any requested per-input assessments.

    Raises:
        ValueError: If spec is empty, the truth tables have different variable counts, or the number of supplied
            input-pattern layouts differs from the number of input patterns. Invalid physical parameters, invalid BDL
            distance bounds, and a canvas site missing from the layout during kink-rejecting filtering also raise
            ValueError. QuickSim rejects charged defects and base-3 simulation. ClusterComplete rejects finite deadlines.
        TimeoutError: If the millisecond budget expires. A timeout of zero expires immediately.
            No partial assessment or per-input rows are returned.
    """

@overload
def assess_operationality(
    lyt: mnt.pyfiction.sidb.sidb_layout,
    spec: Sequence[mnt.pyfiction.synthesis.dynamic_truth_table],
    input_bdl_wire: Sequence[bdl_wire],
    output_bdl_wire: Sequence[bdl_wire],
    *,
    canvas_lyt: mnt.pyfiction.sidb.sidb_layout | None = None,
    timeout: int = ...,
    base: int = 3,
    mu_minus: float = -0.32,
    epsilon_r: float = 5.6,
    lambda_tf: float = 5.0,
    sim_engine: mnt.pyfiction.sidb.simulation.sidb_simulation_engine = ...,
    threshold_bdl_interdistance: float = 2.0,
    minimum_distance: float = 0.75,
    maximum_distance: float = 1.5,
    input_bdl_config: input_bdl_configuration = ...,
    op_condition: operational_condition = ...,
    op_condition_positive_charges: operational_condition_positive_charges = ...,
    strategy_to_analyze_operational_status: operational_analysis_strategy = ...,
    termination_cond: is_operational_params_termination_condition = ...,
    simulation_results_retention: simulation_results_mode = ...,
) -> operational_assessment:
    """
    Assess the operational status of a gate with the physical and BDL options of is_operational.

    The default assessment stops on the first failure and returns the status and invocation count.
    ALL_INPUT_COMBINATIONS_ASSESSED records each input's status in binary input order.
    KEEP_SIMULATION_RESULTS retains available simulation results for the evaluated inputs.
    A filtered input can have a status without a simulation result.
    TOLERATE_POSITIVE_CHARGES skips the charge precheck. Use base 3 with a compatible engine to simulate positive charges.

    Args:
        lyt: SiDB gate layout to check.
        spec: One truth table per output, all with the same number of inputs.
        input_bdl_wire: Input wires in truth-table variable order.
        output_bdl_wire: Output wires in specification order.
        canvas_lyt: Optional filtering canvas. Defaults to the logic dots of the
            first supplied layout.
        timeout: Time budget in milliseconds. The default is unlimited.
        base: Use 2 for negative and neutral charges or 3 to include positive charges.
        mu_minus: Neutral-to-negative transition energy in eV.
        epsilon_r: Relative permittivity.
        lambda_tf: Screening length in nm. Use math.inf to disable screening.
        sim_engine: Simulation engine for the input patterns.
        threshold_bdl_interdistance: Maximum separation in nm for adjacent BDL
            pairs during wire detection. Supplying wires skips detection.
        minimum_distance: Lower bound in nm on the SiDB separation within a BDL pair.
        maximum_distance: Upper bound in nm on the SiDB separation within a BDL pair.
        input_bdl_config: Encoding of input bits. Per-pattern layouts already
            encode the inputs and ignore this setting.
        op_condition: Whether to tolerate or reject kinks on BDL wires.
        op_condition_positive_charges: Policy for possible positive charges.
        strategy_to_analyze_operational_status: How to combine filtering and simulation.
        termination_cond: Stop at the first failure or assess every input.
        simulation_results_retention: Whether to retain simulation results.

    Returns:
        The overall status, simulator invocation count, and any requested per-input assessments.

    Raises:
        ValueError: If spec is empty, the truth tables have different variable counts, or the number of supplied
            input-pattern layouts differs from the number of input patterns. Invalid physical parameters, invalid BDL
            distance bounds, and a canvas site missing from the layout during kink-rejecting filtering also raise
            ValueError. QuickSim rejects charged defects and base-3 simulation. ClusterComplete rejects finite deadlines.
        TimeoutError: If the millisecond budget expires. A timeout of zero expires immediately.
            No partial assessment or per-input rows are returned.
    """

@overload
def assess_operationality(
    input_pattern_layouts: Sequence[mnt.pyfiction.sidb.sidb_layout],
    spec: Sequence[mnt.pyfiction.synthesis.dynamic_truth_table],
    input_bdl_wire: Sequence[bdl_wire],
    output_bdl_wire: Sequence[bdl_wire],
    *,
    canvas_lyt: mnt.pyfiction.sidb.sidb_layout | None = None,
    timeout: int = ...,
    base: int = 3,
    mu_minus: float = -0.32,
    epsilon_r: float = 5.6,
    lambda_tf: float = 5.0,
    sim_engine: mnt.pyfiction.sidb.simulation.sidb_simulation_engine = ...,
    threshold_bdl_interdistance: float = 2.0,
    minimum_distance: float = 0.75,
    maximum_distance: float = 1.5,
    input_bdl_config: input_bdl_configuration = ...,
    op_condition: operational_condition = ...,
    op_condition_positive_charges: operational_condition_positive_charges = ...,
    strategy_to_analyze_operational_status: operational_analysis_strategy = ...,
    termination_cond: is_operational_params_termination_condition = ...,
    simulation_results_retention: simulation_results_mode = ...,
) -> operational_assessment:
    """
    Assess the operational status of a gate with the physical and BDL options of is_operational.

    The default assessment stops on the first failure and returns the status and invocation count.
    ALL_INPUT_COMBINATIONS_ASSESSED records each input's status in binary input order.
    KEEP_SIMULATION_RESULTS retains available simulation results for the evaluated inputs.
    A filtered input can have a status without a simulation result.
    TOLERATE_POSITIVE_CHARGES skips the charge precheck. Use base 3 with a compatible engine to simulate positive charges.

    Args:
        input_pattern_layouts: One layout per input pattern in binary order.
        spec: One truth table per output, all with the same number of inputs.
        input_bdl_wire: Input wires in truth-table variable order.
        output_bdl_wire: Output wires in specification order.
        canvas_lyt: Optional filtering canvas. Defaults to the logic dots of the
            first supplied layout.
        timeout: Time budget in milliseconds. The default is unlimited.
        base: Use 2 for negative and neutral charges or 3 to include positive charges.
        mu_minus: Neutral-to-negative transition energy in eV.
        epsilon_r: Relative permittivity.
        lambda_tf: Screening length in nm. Use math.inf to disable screening.
        sim_engine: Simulation engine for the input patterns.
        threshold_bdl_interdistance: Maximum separation in nm for adjacent BDL
            pairs during wire detection. Supplying wires skips detection.
        minimum_distance: Lower bound in nm on the SiDB separation within a BDL pair.
        maximum_distance: Upper bound in nm on the SiDB separation within a BDL pair.
        input_bdl_config: Encoding of input bits. Per-pattern layouts already
            encode the inputs and ignore this setting.
        op_condition: Whether to tolerate or reject kinks on BDL wires.
        op_condition_positive_charges: Policy for possible positive charges.
        strategy_to_analyze_operational_status: How to combine filtering and simulation.
        termination_cond: Stop at the first failure or assess every input.
        simulation_results_retention: Whether to retain simulation results.

    Returns:
        The overall status, simulator invocation count, and any requested per-input assessments.

    Raises:
        ValueError: If spec is empty, the truth tables have different variable counts, or the number of supplied
            input-pattern layouts differs from the number of input patterns. Invalid physical parameters, invalid BDL
            distance bounds, and a canvas site missing from the layout during kink-rejecting filtering also raise
            ValueError. QuickSim rejects charged defects and base-3 simulation. ClusterComplete rejects finite deadlines.
        TimeoutError: If the millisecond budget expires. A timeout of zero expires immediately.
            No partial assessment or per-input rows are returned.
    """

class nearest_non_operational_sample:
    """A sampled non-operational point and its offset from the target."""

    @property
    def point(self) -> mnt.pyfiction.sidb.simulation.parameter_point:
        """Sample coordinates in sweep order."""

    @property
    def displacement(self) -> list[float]:
        """Sample minus target on each axis in sweep order."""

    @property
    def distance(self) -> float:
        """Euclidean distance in the original numeric coordinates."""

class operational_domain:
    """
    Mapping from sampled parameter points to their operational status.

    A gate must implement the specified outputs for all input patterns. With
    n inputs, a point can require up to ``2**n`` ground-state simulations. The
    FILTER_ONLY strategy estimates operation and can give false positives.
    """

    @overload
    def __init__(self) -> None:
        """Create an empty operational domain without dimensions."""

    @overload
    def __init__(self, dims: Sequence[mnt.pyfiction.sidb.simulation.sweep_parameter]) -> None:
        """
        Create an empty operational domain with specified axes.

        Args:
            dims: Sweep parameters in coordinate order.
        """

    def add_dimension(self, dim: mnt.pyfiction.sidb.simulation.sweep_parameter) -> None:
        """
        Append a sweep dimension in coordinate order, starting with x, then y.

        Args:
            dim: Sweep parameter for the new axis.
        """

    def get_dimension(self, index: int) -> mnt.pyfiction.sidb.simulation.sweep_parameter:
        """
        Look up a sweep dimension by position.

        Args:
            index: Zero-based position in sweep order.

        Returns:
            The sweep parameter at this position.

        Raises:
            IndexError: If index is at least the number of dimensions.
        """

    def get_number_of_dimensions(self) -> int:
        """Return the number of sweep dimensions."""

    def sample_status_grid(
        self, x: Sequence[float], y: Sequence[float], fixed_coordinates: Sequence[float] = []
    ) -> list[bytes]:
        """
        Look up a rectangular slice of the sampled domain.

        Args:
            x: Coordinates on the first axis.
            y: Coordinates on the second axis.
            fixed_coordinates: One coordinate per remaining axis in sweep order.

        Returns:
            One row of bytes per y coordinate, with columns in x order. Values are
            0 for unsampled, 1 for non-operational and 2 for operational.

        Raises:
            ValueError: The axes do not match the domain dimensions.
        """

    def nearest_non_operational(
        self, target: mnt.pyfiction.sidb.simulation.parameter_point
    ) -> nearest_non_operational_sample | None:
        """
        Find the sampled failure nearest to a target by Euclidean distance.

        Args:
            target: Finite coordinates in sweep order, possibly off the sampled grid.

        Returns:
            The nearest non-operational sample or None if none exists. Ties select
            the lexicographically smallest point in sweep order.

        Raises:
            ValueError: A target or sample lacks one finite coordinate per dimension.
            OverflowError: The nearest distance exceeds the range of a double.
        """

    def __getitem__(self, arg: mnt.pyfiction.sidb.simulation.parameter_point, /) -> operational_status:
        """
        Look up the operational status of a sample.

        Args:
            arg: Parameter point to look up.

        Returns:
            The operational status stored for this point.

        Raises:
            KeyError: If the point has no stored sample.
        """

    def __setitem__(self, arg0: mnt.pyfiction.sidb.simulation.parameter_point, arg1: operational_status, /) -> None:
        """
        Insert an operational status, preserving any existing value at the same point.

        Args:
            arg0: Parameter point to record.
            arg1: Operational status to store.
        """

    def __contains__(self, arg: mnt.pyfiction.sidb.simulation.parameter_point, /) -> bool:
        """
        Test membership in the domain.

        Args:
            arg: Parameter point to look up.

        Returns:
            True if a result is stored for this point, otherwise False.
        """

    def __len__(self) -> int:
        """Return the number of stored parameter points."""

    def __iter__(self) -> Iterator[mnt.pyfiction.sidb.simulation.parameter_point]:
        """Return an iterator over a snapshot of the stored parameter points."""

    def keys(self) -> list[mnt.pyfiction.sidb.simulation.parameter_point]:
        """Return a list of the stored parameter points."""

    def values(self) -> list[operational_status]:
        """Return a list of the stored operational statuses."""

    def items(self) -> list[tuple[mnt.pyfiction.sidb.simulation.parameter_point, operational_status]]:
        """Return a list of (parameter point, operational status) pairs."""

    def to_numpy(
        self,
    ) -> tuple[
        Annotated[NDArray[np.float64], {"shape": (None, None)}], Annotated[NDArray[np.bool_], {"shape": (None,)}]
    ]:
        """
        Return a NumPy snapshot of the sampled domain.

        Returns:
            A float64 array of shape (points, dimensions) in sweep order and a
            boolean array of length points that is True for operational samples.
            Row order is unspecified.

        Raises:
            ImportError: NumPy cannot be imported. Install mnt-pyfiction[plot].
            ValueError: A point does not match the domain dimension count.
        """

class operational_domain_value_range:
    """
    Bounds and spacing for one sweep dimension.

    The bounds and step are dimensionless for EPSILON_R, in nm for LAMBDA_TF,
    and in eV for MU_MINUS. Domain searches raise ValueError if two generated
    coordinates occupy the same parameter_point cell of width 1e-6.
    """

    @overload
    def __init__(self, dimension: mnt.pyfiction.sidb.simulation.sweep_parameter) -> None:
        """
        Create a range from 1.0 to 10.0 in steps of 0.1.

        Args:
            dimension: Physical parameter to vary.
        """

    @overload
    def __init__(
        self, dimension: mnt.pyfiction.sidb.simulation.sweep_parameter, min: float, max: float, step: float
    ) -> None:
        """
        Configure an evenly spaced sweep range.

        The sweep checks the bounds and step when it builds the grid.

        Args:
            dimension: Physical parameter to vary.
            min: Finite lower bound.
            max: Finite upper bound at least as large as min.
            step: Positive, finite spacing between consecutive samples.
        """

    @property
    def dimension(self) -> mnt.pyfiction.sidb.simulation.sweep_parameter:
        """Physical parameter varied along this axis."""

    @dimension.setter
    def dimension(self, arg: mnt.pyfiction.sidb.simulation.sweep_parameter, /) -> None: ...
    @property
    def min(self) -> float:
        """First value in the sweep, 1.0 by default."""

    @min.setter
    def min(self, arg: float, /) -> None: ...
    @property
    def max(self) -> float:
        """
        Upper bound for the sweep, 10.0 by default. The last sample may fall below it.
        """

    @max.setter
    def max(self, arg: float, /) -> None: ...
    @property
    def step(self) -> float:
        """Spacing between consecutive samples, 0.1 by default."""

    @step.setter
    def step(self, arg: float, /) -> None: ...

class operational_domain_stats:
    """Runtime, simulation counts, and grid coverage from a domain search."""

    def __init__(self) -> None:
        """Initialize the runtime and all counters to zero."""

    @property
    def time_total(self) -> dt.timedelta:
        """
        Total search time as a datetime.timedelta. Use total_seconds() for seconds.
        """

    @property
    def num_simulator_invocations(self) -> int:
        """
        Number of simulator calls for operational checks and critical temperatures.
        """

    @property
    def num_evaluated_parameter_combinations(self) -> int:
        """Number of parameter combinations evaluated."""

    @property
    def num_operational_parameter_combinations(self) -> int:
        """Number of evaluated points at which the gate is operational."""

    @property
    def num_non_operational_parameter_combinations(self) -> int:
        """Number of evaluated points at which the gate is non-operational."""

    @property
    def num_total_parameter_points(self) -> int:
        """Number of points in the full grid, including unevaluated points."""

def operational_domain_grid_search(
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
    input_bdl_config: input_bdl_configuration = ...,
    op_condition: operational_condition = ...,
    strategy_to_analyze_operational_status: operational_analysis_strategy = ...,
    sweep_dimensions: Sequence[operational_domain_value_range] | None = None,
    number_of_threads: int | None = None,
    on_progress: Callable[[str, int, int], None] | None = None,
    on_worker_progress: Callable[[int, int, str, int, int, bool], None] | None = None,
    stats: operational_domain_stats | None = None,
) -> operational_domain:
    """
    Check the gate at every point of the parameter grid.

    Provide at least one sweep dimension. The number of operational checks
    is the product of the sample counts along all dimensions.

    Args:
        lyt: SiDB gate layout to check.
        spec: One truth table per output, all with the same number of inputs.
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
        sweep_dimensions: One or more ordered ranges overriding the corresponding physical parameters.
            None sweeps dimensionless epsilon_r and lambda_tf in nm, each from 1.0 to 10.0
            in steps of 0.1.
        number_of_threads: Worker count. None uses the available hardware threads and zero selects one worker.
        on_progress: Optional callback receiving (task, completed, total).
            A total of zero means the amount of work is unknown.
        on_worker_progress: Optional callback receiving (worker, count, description,
            completed, total, active). Worker IDs start at zero. A zero total means unknown work.
        stats: An operational_domain_stats object to fill on success, or None to discard the statistics.

    Returns:
        An operational domain mapping each evaluated point to its operational status.

    Raises:
        ValueError: If the specification, physical parameters, BDL bounds, or sweep dimensions
            are invalid, the grid is too large, or sweep coordinates coincide after rounding.
            QuickSim requires base 2 for simulation and rejects charged defects. ClusterComplete
            requires an unlimited budget.
            FILTER_ONLY requires REJECT_KINKS and at least one LOGIC site.
        IndexError: If a site has an invalid lattice basis index.
        MemoryError: If the search runs out of memory.
        TimeoutError: If the time budget expires. The search discards partial results.
    """

def operational_domain_random_sampling(
    lyt: mnt.pyfiction.sidb.sidb_layout,
    spec: Sequence[mnt.pyfiction.synthesis.dynamic_truth_table],
    samples: int,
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
    input_bdl_config: input_bdl_configuration = ...,
    op_condition: operational_condition = ...,
    strategy_to_analyze_operational_status: operational_analysis_strategy = ...,
    sweep_dimensions: Sequence[operational_domain_value_range] | None = None,
    number_of_threads: int | None = None,
    on_progress: Callable[[str, int, int], None] | None = None,
    on_worker_progress: Callable[[int, int, str, int, int, bool], None] | None = None,
    seed: int | None = None,
    stats: operational_domain_stats | None = None,
) -> operational_domain:
    """
    Estimate the operational domain by sampling the grid at random.

    Provide at least one sweep dimension. The number of distinct points
    returned can be smaller than samples.

    Args:
        lyt: SiDB gate layout to check.
        spec: One truth table per output, all with the same number of inputs.
        samples: Maximum number of uniform random draws. Repeated points are
            evaluated once. Sampling stops when all points have been drawn.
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
        sweep_dimensions: One or more ordered ranges overriding the corresponding physical parameters.
            None sweeps dimensionless epsilon_r and lambda_tf in nm, each from 1.0 to 10.0
            in steps of 0.1.
        number_of_threads: Worker count. None uses the available hardware threads and zero selects one worker.
        on_progress: Optional callback receiving (task, completed, total).
            A total of zero means the amount of work is unknown.
        on_worker_progress: Optional callback receiving (worker, count, description,
            completed, total, active). Worker IDs start at zero. A zero total means unknown work.
        seed: Seed for sample selection within one build. None draws a random seed.
        stats: An operational_domain_stats object to fill on success, or None to discard the statistics.

    Returns:
        An operational domain mapping each evaluated point to its operational status.

    Raises:
        ValueError: If the specification, physical parameters, BDL bounds, or sweep dimensions
            are invalid, the grid is too large, or sweep coordinates coincide after rounding.
            QuickSim requires base 2 for simulation and rejects charged defects. ClusterComplete
            requires an unlimited budget.
            FILTER_ONLY requires REJECT_KINKS and at least one LOGIC site.
        IndexError: If a site has an invalid lattice basis index.
        MemoryError: If the search runs out of memory.
        TimeoutError: If the time budget expires. The search discards partial results.
    """

def operational_domain_adaptive_sampling(
    lyt: mnt.pyfiction.sidb.sidb_layout,
    spec: Sequence[mnt.pyfiction.synthesis.dynamic_truth_table],
    samples: int,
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
    input_bdl_config: input_bdl_configuration = ...,
    op_condition: operational_condition = ...,
    strategy_to_analyze_operational_status: operational_analysis_strategy = ...,
    sweep_dimensions: Sequence[operational_domain_value_range] | None = None,
    number_of_threads: int | None = None,
    on_progress: Callable[[str, int, int], None] | None = None,
    on_worker_progress: Callable[[int, int, str, int, int, bool], None] | None = None,
    seed: int | None = None,
    stats: operational_domain_stats | None = None,
) -> operational_domain:
    """
    Estimate the operational domain by adaptive sampling.

    A budget covering the grid runs grid search directly. Otherwise, start with a
    Latin hypercube design. In each round, favor points near operational samples
    and keep the proposal farthest from its nearest sampled neighbor. Small
    disconnected regions can be missed. Distance comparisons can grow quadratically
    with the sample budget.

    Args:
        lyt: SiDB gate layout to check.
        spec: One truth table per output, all with the same number of inputs.
        samples: Maximum number of distinct grid points to evaluate.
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
        sweep_dimensions: One or more ordered ranges overriding the corresponding physical parameters.
            None sweeps dimensionless epsilon_r and lambda_tf in nm, each from 1.0 to 10.0
            in steps of 0.1.
        number_of_threads: Worker count. None uses the available hardware threads and zero selects one worker.
        on_progress: Optional callback receiving (task, completed, total).
            A total of zero means the amount of work is unknown.
        on_worker_progress: Optional callback receiving (worker, count, description,
            completed, total, active). Worker IDs start at zero. A zero total means unknown work.
        seed: Seed for sample selection within one build. None draws a random seed.
        stats: An operational_domain_stats object to fill on success, or None to discard the statistics.

    Returns:
        An operational domain mapping each evaluated point to its operational status.

    Raises:
        ValueError: If the specification, physical parameters, BDL bounds, or sweep dimensions
            are invalid, the grid is too large, or sweep coordinates coincide after rounding.
            QuickSim requires base 2 for simulation and rejects charged defects. ClusterComplete
            requires an unlimited budget.
            FILTER_ONLY requires REJECT_KINKS and at least one LOGIC site.
        IndexError: If a site has an invalid lattice basis index.
        MemoryError: If the search runs out of memory.
        TimeoutError: If the time budget expires. The search discards partial results.
    """

def operational_domain_flood_fill(
    lyt: mnt.pyfiction.sidb.sidb_layout,
    spec: Sequence[mnt.pyfiction.synthesis.dynamic_truth_table],
    samples: int,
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
    input_bdl_config: input_bdl_configuration = ...,
    op_condition: operational_condition = ...,
    strategy_to_analyze_operational_status: operational_analysis_strategy = ...,
    sweep_dimensions: Sequence[operational_domain_value_range] | None = None,
    number_of_threads: int | None = None,
    on_progress: Callable[[str, int, int], None] | None = None,
    on_worker_progress: Callable[[int, int, str, int, int, bool], None] | None = None,
    seed: int | None = None,
    stats: operational_domain_stats | None = None,
) -> operational_domain:
    """
    Explore operational regions by flood fill from random seed points.

    This search needs at least two dimensions. It includes every point in
    each seeded operational region, its one-step non-operational border, and
    the initial samples. Diagonal neighbors count. Unseeded regions can be missed.

    Args:
        lyt: SiDB gate layout to check.
        spec: One truth table per output, all with the same number of inputs.
        samples: Maximum number of uniform random draws for seed points.
            Duplicate draws are discarded. Sampling stops once the grid is covered.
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
        sweep_dimensions: One or more ordered ranges overriding the corresponding physical parameters.
            None sweeps dimensionless epsilon_r and lambda_tf in nm, each from 1.0 to 10.0
            in steps of 0.1.
        number_of_threads: Worker count. None uses the available hardware threads and zero selects one worker.
        on_progress: Optional callback receiving (task, completed, total).
            A total of zero means the amount of work is unknown.
        on_worker_progress: Optional callback receiving (worker, count, description,
            completed, total, active). Worker IDs start at zero. A zero total means unknown work.
        seed: Seed for sample selection within one build. None draws a random seed.
        stats: An operational_domain_stats object to fill on success, or None to discard the statistics.

    Returns:
        An operational domain mapping each evaluated point to its operational status.

    Raises:
        ValueError: If the specification, physical parameters, BDL bounds, or sweep dimensions
            are invalid, the grid is too large, or sweep coordinates coincide after rounding.
            QuickSim requires base 2 for simulation and rejects charged defects. ClusterComplete
            requires an unlimited budget.
            FILTER_ONLY requires REJECT_KINKS and at least one LOGIC site.
        IndexError: If a site has an invalid lattice basis index.
        MemoryError: If the search runs out of memory.
        TimeoutError: If the time budget expires. The search discards partial results.
    """

def operational_domain_contour_tracing(
    lyt: mnt.pyfiction.sidb.sidb_layout,
    spec: Sequence[mnt.pyfiction.synthesis.dynamic_truth_table],
    samples: int,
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
    input_bdl_config: input_bdl_configuration = ...,
    op_condition: operational_condition = ...,
    strategy_to_analyze_operational_status: operational_analysis_strategy = ...,
    sweep_dimensions: Sequence[operational_domain_value_range] | None = None,
    number_of_threads: int | None = None,
    on_progress: Callable[[str, int, int], None] | None = None,
    on_worker_progress: Callable[[int, int, str, int, int, bool], None] | None = None,
    seed: int | None = None,
    stats: operational_domain_stats | None = None,
) -> operational_domain:
    """
    Trace boundaries of operational regions found by random sampling.

    This search needs at least two dimensions. It follows contours in two
    dimensions and boundary surfaces in higher dimensions. Regions without
    a seed can be missed. The search assumes regions have no holes. Inferred
    interior points are omitted unless explicitly evaluated.

    Args:
        lyt: SiDB gate layout to check.
        spec: One truth table per output, all with the same number of inputs.
        samples: Maximum number of uniform random draws for seed points.
            Duplicate draws are discarded. Sampling stops once the grid is covered.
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
        sweep_dimensions: One or more ordered ranges overriding the corresponding physical parameters.
            None sweeps dimensionless epsilon_r and lambda_tf in nm, each from 1.0 to 10.0
            in steps of 0.1.
        number_of_threads: Worker count. None uses the available hardware threads and zero selects one worker.
        on_progress: Optional callback receiving (task, completed, total).
            A total of zero means the amount of work is unknown.
        on_worker_progress: Optional callback receiving (worker, count, description,
            completed, total, active). Worker IDs start at zero. A zero total means unknown work.
        seed: Seed for sample selection within one build. None draws a random seed.
        stats: An operational_domain_stats object to fill on success, or None to discard the statistics.

    Returns:
        An operational domain mapping each evaluated point to its operational status.

    Raises:
        ValueError: If the specification, physical parameters, BDL bounds, or sweep dimensions
            are invalid, the grid is too large, or sweep coordinates coincide after rounding.
            QuickSim requires base 2 for simulation and rejects charged defects. ClusterComplete
            requires an unlimited budget.
            FILTER_ONLY requires REJECT_KINKS and at least one LOGIC site.
        IndexError: If a site has an invalid lattice basis index.
        MemoryError: If the search runs out of memory.
        TimeoutError: If the time budget expires. The search discards partial results.
    """

class critical_temperature_domain:
    """
    Map parameter points to (operational status, critical temperature in K) tuples.

    Use the map to compare how changes in the physical parameters affect
    the layout's critical temperature, as described in "The Operational Domain
    Explorer" by Walter, Drewniok, and Wille (IEEE-NANO 2025).
    """

    @overload
    def __init__(self) -> None:
        """Create an empty critical temperature domain without dimensions."""

    @overload
    def __init__(self, dims: Sequence[mnt.pyfiction.sidb.simulation.sweep_parameter]) -> None:
        """
        Create an empty critical temperature domain with specified axes.

        Args:
            dims: Sweep parameters in coordinate order.
        """

    def get_dimension(self, index: int) -> mnt.pyfiction.sidb.simulation.sweep_parameter:
        """
        Look up a sweep dimension by position.

        Args:
            index: Zero-based position in sweep order.

        Returns:
            The sweep parameter at this position.

        Raises:
            IndexError: If index is at least the number of dimensions.
        """

    def get_number_of_dimensions(self) -> int:
        """Return the number of sweep dimensions."""

    def minimum_ct(self) -> float:
        """
        Return the lowest temperature in K among operational points, or math.inf if there are none.
        """

    def maximum_ct(self) -> float:
        """
        Return the highest temperature in K among operational points, or 0.0 if there are none.
        """

    def __getitem__(self, arg: mnt.pyfiction.sidb.simulation.parameter_point, /) -> tuple[operational_status, float]:
        """
        Look up a temperature sample.

        Args:
            arg: Parameter point to look up.

        Returns:
            A tuple of operational status and critical temperature in K.

        Raises:
            KeyError: If the point has no stored sample.
        """

    def __setitem__(
        self, arg0: mnt.pyfiction.sidb.simulation.parameter_point, arg1: tuple[operational_status, float], /
    ) -> None:
        """
        Insert a temperature sample, preserving any existing value at the same point.

        Args:
            arg0: Parameter point to record.
            arg1: Tuple of operational status and critical temperature in K.
        """

    def __contains__(self, arg: mnt.pyfiction.sidb.simulation.parameter_point, /) -> bool:
        """
        Test membership in the domain.

        Args:
            arg: Parameter point to look up.

        Returns:
            True if a result is stored for this point, otherwise False.
        """

    def __len__(self) -> int:
        """Return the number of stored parameter points."""

    def __iter__(self) -> Iterator[mnt.pyfiction.sidb.simulation.parameter_point]:
        """Return an iterator over a snapshot of the stored parameter points."""

    def keys(self) -> list[mnt.pyfiction.sidb.simulation.parameter_point]:
        """Return a list of the stored parameter points."""

    def values(self) -> list[tuple[operational_status, float]]:
        """
        Return a list of (operational status, critical temperature in K) tuples.
        """

    def items(self) -> list[tuple[mnt.pyfiction.sidb.simulation.parameter_point, tuple[operational_status, float]]]:
        """
        Return a list of (point, (operational status, critical temperature in K)) pairs.
        """

    def to_numpy(
        self,
    ) -> tuple[
        Annotated[NDArray[np.float64], {"shape": (None, None)}],
        Annotated[NDArray[np.bool_], {"shape": (None,)}],
        Annotated[NDArray[np.float64], {"shape": (None,)}],
    ]:
        """
        Return a NumPy snapshot of the sampled domain.

        Returns:
            A float64 array of shape (points, dimensions) in sweep order, a Boolean
            array of operational flags and a float64 array of temperatures in K.
            The last two arrays have shape (points,). All three arrays use the same
            unspecified point order and outlive the domain.

        Raises:
            ImportError: NumPy cannot be imported. Install mnt-pyfiction[plot].
            ValueError: A point does not match the domain dimension count.
        """

def critical_temperature_domain_grid_search(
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
    input_bdl_config: input_bdl_configuration = ...,
    op_condition: operational_condition = ...,
    strategy_to_analyze_operational_status: operational_analysis_strategy = ...,
    sweep_dimensions: Sequence[operational_domain_value_range] | None = None,
    number_of_threads: int | None = None,
    on_progress: Callable[[str, int, int], None] | None = None,
    on_worker_progress: Callable[[int, int, str, int, int, bool], None] | None = None,
    confidence_level: float = 0.99,
    max_temperature: float = 400.0,
    stats: operational_domain_stats | None = None,
) -> critical_temperature_domain:
    """
    Compute critical temperatures across the entire parameter grid.

    Provide at least one sweep dimension.

    Args:
        lyt: SiDB gate layout to check.
        spec: One truth table per output, all with the same number of inputs.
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
        sweep_dimensions: One or more ordered ranges overriding the corresponding physical parameters.
            None sweeps dimensionless epsilon_r and lambda_tf in nm, each from 1.0 to 10.0
            in steps of 0.1.
        number_of_threads: Worker count. None uses the available hardware threads and zero selects one worker.
        on_progress: Optional callback receiving (task, completed, total).
            A total of zero means the amount of work is unknown.
        on_worker_progress: Optional callback receiving (worker, count, description,
            completed, total, active). Worker IDs start at zero. A zero total means unknown work.
        confidence_level: Required probability of correct output, strictly between 0 and 1.
        max_temperature: Nonnegative upper limit in K for the temperature search.
        stats: An operational_domain_stats object to fill on success, or None to discard the statistics.

    Returns:
        A domain mapping each evaluated point to (operational status, critical temperature
        in K). Non-operational points have temperature 0.0.

    Raises:
        ValueError: If the specification, physical parameters, BDL bounds, or sweep dimensions
            are invalid, the grid is too large, or sweep coordinates coincide after rounding.
            QuickSim requires base 2 for simulation and rejects charged defects. ClusterComplete
            requires an unlimited budget.
            FILTER_ONLY cannot compute temperatures. Invalid confidence levels or temperature limits also raise ValueError.
        IndexError: If a site has an invalid lattice basis index.
        MemoryError: If the search runs out of memory.
        TimeoutError: If the time budget expires. The search discards partial results.
    """

def critical_temperature_domain_random_sampling(
    lyt: mnt.pyfiction.sidb.sidb_layout,
    spec: Sequence[mnt.pyfiction.synthesis.dynamic_truth_table],
    samples: int,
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
    input_bdl_config: input_bdl_configuration = ...,
    op_condition: operational_condition = ...,
    strategy_to_analyze_operational_status: operational_analysis_strategy = ...,
    sweep_dimensions: Sequence[operational_domain_value_range] | None = None,
    number_of_threads: int | None = None,
    on_progress: Callable[[str, int, int], None] | None = None,
    on_worker_progress: Callable[[int, int, str, int, int, bool], None] | None = None,
    seed: int | None = None,
    confidence_level: float = 0.99,
    max_temperature: float = 400.0,
    stats: operational_domain_stats | None = None,
) -> critical_temperature_domain:
    """
    Compute critical temperatures at randomly sampled grid points.

    Provide at least one sweep dimension.

    Args:
        lyt: SiDB gate layout to check.
        spec: One truth table per output, all with the same number of inputs.
        samples: Maximum number of uniform random draws. Repeated points are
            evaluated once. Sampling stops when all points have been drawn.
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
        sweep_dimensions: One or more ordered ranges overriding the corresponding physical parameters.
            None sweeps dimensionless epsilon_r and lambda_tf in nm, each from 1.0 to 10.0
            in steps of 0.1.
        number_of_threads: Worker count. None uses the available hardware threads and zero selects one worker.
        on_progress: Optional callback receiving (task, completed, total).
            A total of zero means the amount of work is unknown.
        on_worker_progress: Optional callback receiving (worker, count, description,
            completed, total, active). Worker IDs start at zero. A zero total means unknown work.
        seed: Seed for sample selection within one build. None draws a random seed.
        confidence_level: Required probability of correct output, strictly between 0 and 1.
        max_temperature: Nonnegative upper limit in K for the temperature search.
        stats: An operational_domain_stats object to fill on success, or None to discard the statistics.

    Returns:
        A domain mapping each evaluated point to (operational status, critical temperature
        in K). Non-operational points have temperature 0.0.

    Raises:
        ValueError: If the specification, physical parameters, BDL bounds, or sweep dimensions
            are invalid, the grid is too large, or sweep coordinates coincide after rounding.
            QuickSim requires base 2 for simulation and rejects charged defects. ClusterComplete
            requires an unlimited budget.
            FILTER_ONLY cannot compute temperatures. Invalid confidence levels or temperature limits also raise ValueError.
        IndexError: If a site has an invalid lattice basis index.
        MemoryError: If the search runs out of memory.
        TimeoutError: If the time budget expires. The search discards partial results.
    """

def critical_temperature_domain_adaptive_sampling(
    lyt: mnt.pyfiction.sidb.sidb_layout,
    spec: Sequence[mnt.pyfiction.synthesis.dynamic_truth_table],
    samples: int,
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
    input_bdl_config: input_bdl_configuration = ...,
    op_condition: operational_condition = ...,
    strategy_to_analyze_operational_status: operational_analysis_strategy = ...,
    sweep_dimensions: Sequence[operational_domain_value_range] | None = None,
    number_of_threads: int | None = None,
    on_progress: Callable[[str, int, int], None] | None = None,
    on_worker_progress: Callable[[int, int, str, int, int, bool], None] | None = None,
    seed: int | None = None,
    confidence_level: float = 0.99,
    max_temperature: float = 400.0,
    stats: operational_domain_stats | None = None,
) -> critical_temperature_domain:
    """
    Compute critical temperatures at adaptively sampled points.

    A budget covering the grid runs grid search directly. Otherwise, start with a
    Latin hypercube design. In each round, favor points near operational samples
    and keep the proposal farthest from its nearest sampled neighbor. Small
    disconnected regions can be missed. Distance comparisons can grow quadratically
    with the sample budget.

    Args:
        lyt: SiDB gate layout to check.
        spec: One truth table per output, all with the same number of inputs.
        samples: Maximum number of distinct grid points to evaluate.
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
        sweep_dimensions: One or more ordered ranges overriding the corresponding physical parameters.
            None sweeps dimensionless epsilon_r and lambda_tf in nm, each from 1.0 to 10.0
            in steps of 0.1.
        number_of_threads: Worker count. None uses the available hardware threads and zero selects one worker.
        on_progress: Optional callback receiving (task, completed, total).
            A total of zero means the amount of work is unknown.
        on_worker_progress: Optional callback receiving (worker, count, description,
            completed, total, active). Worker IDs start at zero. A zero total means unknown work.
        seed: Seed for sample selection within one build. None draws a random seed.
        confidence_level: Required probability of correct output, strictly between 0 and 1.
        max_temperature: Nonnegative upper limit in K for the temperature search.
        stats: An operational_domain_stats object to fill on success, or None to discard the statistics.

    Returns:
        A domain mapping each evaluated point to (operational status, critical temperature
        in K). Non-operational points have temperature 0.0.

    Raises:
        ValueError: If the specification, physical parameters, BDL bounds, or sweep dimensions
            are invalid, the grid is too large, or sweep coordinates coincide after rounding.
            QuickSim requires base 2 for simulation and rejects charged defects. ClusterComplete
            requires an unlimited budget.
            FILTER_ONLY cannot compute temperatures. Invalid confidence levels or temperature limits also raise ValueError.
        IndexError: If a site has an invalid lattice basis index.
        MemoryError: If the search runs out of memory.
        TimeoutError: If the time budget expires. The search discards partial results.
    """

def critical_temperature_domain_flood_fill(
    lyt: mnt.pyfiction.sidb.sidb_layout,
    spec: Sequence[mnt.pyfiction.synthesis.dynamic_truth_table],
    samples: int,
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
    input_bdl_config: input_bdl_configuration = ...,
    op_condition: operational_condition = ...,
    strategy_to_analyze_operational_status: operational_analysis_strategy = ...,
    sweep_dimensions: Sequence[operational_domain_value_range] | None = None,
    number_of_threads: int | None = None,
    on_progress: Callable[[str, int, int], None] | None = None,
    on_worker_progress: Callable[[int, int, str, int, int, bool], None] | None = None,
    seed: int | None = None,
    confidence_level: float = 0.99,
    max_temperature: float = 400.0,
    stats: operational_domain_stats | None = None,
) -> critical_temperature_domain:
    """
    Compute critical temperatures while flooding connected operational regions.

    Flood fill needs at least two dimensions and explores all neighbors,
    including diagonals, of each operational point. It includes a one-step
    border and can miss regions without an operational seed.

    Args:
        lyt: SiDB gate layout to check.
        spec: One truth table per output, all with the same number of inputs.
        samples: Maximum number of uniform random draws for seed points.
            Duplicate draws are discarded. Sampling stops once the grid is covered.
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
        sweep_dimensions: One or more ordered ranges overriding the corresponding physical parameters.
            None sweeps dimensionless epsilon_r and lambda_tf in nm, each from 1.0 to 10.0
            in steps of 0.1.
        number_of_threads: Worker count. None uses the available hardware threads and zero selects one worker.
        on_progress: Optional callback receiving (task, completed, total).
            A total of zero means the amount of work is unknown.
        on_worker_progress: Optional callback receiving (worker, count, description,
            completed, total, active). Worker IDs start at zero. A zero total means unknown work.
        seed: Seed for sample selection within one build. None draws a random seed.
        confidence_level: Required probability of correct output, strictly between 0 and 1.
        max_temperature: Nonnegative upper limit in K for the temperature search.
        stats: An operational_domain_stats object to fill on success, or None to discard the statistics.

    Returns:
        A domain mapping each evaluated point to (operational status, critical temperature
        in K). Non-operational points have temperature 0.0.

    Raises:
        ValueError: If the specification, physical parameters, BDL bounds, or sweep dimensions
            are invalid, the grid is too large, or sweep coordinates coincide after rounding.
            QuickSim requires base 2 for simulation and rejects charged defects. ClusterComplete
            requires an unlimited budget.
            FILTER_ONLY cannot compute temperatures. Invalid confidence levels or temperature limits also raise ValueError.
        IndexError: If a site has an invalid lattice basis index.
        MemoryError: If the search runs out of memory.
        TimeoutError: If the time budget expires. The search discards partial results.
    """

def critical_temperature_domain_contour_tracing(
    lyt: mnt.pyfiction.sidb.sidb_layout,
    spec: Sequence[mnt.pyfiction.synthesis.dynamic_truth_table],
    samples: int,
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
    input_bdl_config: input_bdl_configuration = ...,
    op_condition: operational_condition = ...,
    strategy_to_analyze_operational_status: operational_analysis_strategy = ...,
    sweep_dimensions: Sequence[operational_domain_value_range] | None = None,
    number_of_threads: int | None = None,
    on_progress: Callable[[str, int, int], None] | None = None,
    on_worker_progress: Callable[[int, int, str, int, int, bool], None] | None = None,
    seed: int | None = None,
    confidence_level: float = 0.99,
    max_temperature: float = 400.0,
    stats: operational_domain_stats | None = None,
) -> critical_temperature_domain:
    """
    Compute critical temperatures while tracing operational boundaries.

    At least two dimensions are required. The search follows contours in two
    dimensions and boundary surfaces in higher dimensions. It can miss unseeded
    regions and assumes regions have no holes. Only evaluated points are returned.

    Args:
        lyt: SiDB gate layout to check.
        spec: One truth table per output, all with the same number of inputs.
        samples: Maximum number of uniform random draws for seed points.
            Duplicate draws are discarded. Sampling stops once the grid is covered.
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
        sweep_dimensions: One or more ordered ranges overriding the corresponding physical parameters.
            None sweeps dimensionless epsilon_r and lambda_tf in nm, each from 1.0 to 10.0
            in steps of 0.1.
        number_of_threads: Worker count. None uses the available hardware threads and zero selects one worker.
        on_progress: Optional callback receiving (task, completed, total).
            A total of zero means the amount of work is unknown.
        on_worker_progress: Optional callback receiving (worker, count, description,
            completed, total, active). Worker IDs start at zero. A zero total means unknown work.
        seed: Seed for sample selection within one build. None draws a random seed.
        confidence_level: Required probability of correct output, strictly between 0 and 1.
        max_temperature: Nonnegative upper limit in K for the temperature search.
        stats: An operational_domain_stats object to fill on success, or None to discard the statistics.

    Returns:
        A domain mapping each evaluated point to (operational status, critical temperature
        in K). Non-operational points have temperature 0.0.

    Raises:
        ValueError: If the specification, physical parameters, BDL bounds, or sweep dimensions
            are invalid, the grid is too large, or sweep coordinates coincide after rounding.
            QuickSim requires base 2 for simulation and rejects charged defects. ClusterComplete
            requires an unlimited budget.
            FILTER_ONLY cannot compute temperatures. Invalid confidence levels or temperature limits also raise ValueError.
        IndexError: If a site has an invalid lattice basis index.
        MemoryError: If the search runs out of memory.
        TimeoutError: If the time budget expires. The search discards partial results.
    """

def operational_domain_ratio(
    lyt: mnt.pyfiction.sidb.sidb_layout,
    spec: Sequence[mnt.pyfiction.synthesis.dynamic_truth_table],
    pp: mnt.pyfiction.sidb.simulation.parameter_point,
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
    input_bdl_config: input_bdl_configuration = ...,
    op_condition: operational_condition = ...,
    strategy_to_analyze_operational_status: operational_analysis_strategy = ...,
    sweep_dimensions: Sequence[operational_domain_value_range] | None = None,
    number_of_threads: int | None = None,
    on_progress: Callable[[str, int, int], None] | None = None,
    on_worker_progress: Callable[[int, int, str, int, int, bool], None] | None = None,
) -> float:
    """
    Measure the fraction of the grid reached by flooding an operational region.

    Args:
        lyt: SiDB gate layout to check.
        spec: One truth table per output, all with the same number of inputs.
        pp: Seed point with one coordinate per sweep dimension, in sweep order.
            Each coordinate must lie within the sampled grid. Values between
            samples round up to the next grid coordinate.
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
        sweep_dimensions: Ordered ranges overriding the corresponding physical parameters.
            None sweeps dimensionless epsilon_r and lambda_tf in nm, each from 1.0 to 10.0
            in steps of 0.1.
        number_of_threads: Worker count. None uses the available hardware threads and zero selects one worker.
        on_progress: Optional callback receiving (task, completed, total).
            A total of zero means the amount of work is unknown.
        on_worker_progress: Optional callback receiving (worker, count, description,
            completed, total, active). Worker IDs start at zero. A zero total means unknown work.

    Returns:
        The number of operational points found by flood fill from pp divided by
        the total number of grid points, including unevaluated points. A
        non-operational seed gives 0.0. A ratio near 1 indicates that the
        gate tolerates a wide range of parameter values.

    Raises:
        ValueError: If the specification, physical parameters, BDL bounds, or sweep dimensions
            are invalid, the grid is too large, or sweep coordinates coincide after rounding.
            QuickSim requires base 2 for simulation and rejects charged defects. ClusterComplete
            requires an unlimited budget.
            Flood fill needs at least two dimensions and a finite seed inside the
            grid with the correct number of coordinates.
        IndexError: If a site has an invalid lattice basis index.
        TimeoutError: If the total time budget expires.
    """
