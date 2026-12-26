# Copyright (c) 2018 - 2023 Marcel Walter
# Copyright (c) 2023 - present Chair for Design Automation, Technical University of Munich
# All rights reserved.
#
# SPDX-License-Identifier: MIT
#
# Licensed under the MIT License

"""Boolean truth tables, network transformations, and technology mapping."""

import datetime as dt
import enum
from collections.abc import Callable
from typing import Literal, overload

import mnt.pyfiction.networks
from mnt.pyfiction._types import TechnologyMappingOptions as TechnologyMappingOptions

class dynamic_truth_table:
    """A mutable Boolean truth table with one bit per input assignment."""

    @overload
    def __init__(self) -> None:
        """Create the constant-zero table with no input variables."""

    @overload
    def __init__(self, num_vars: int) -> None:
        """
        Create a zero-filled truth table.

        Args:
            num_vars: Number of input variables, from 0 to 37. Each additional
                variable doubles the number of entries. A table with 37 variables
                needs 16 GiB just for its bits.

        Raises:
            ValueError: The table would have 38 or more variables.
        """

    def num_vars(self) -> int:
        """Return the number of input variables."""

    def num_blocks(self) -> int:
        """Return the number of 64-bit blocks used to store the table."""

    def num_bits(self) -> int:
        """Return the number of entries, equal to ``2 ** num_vars()``."""

    def create_from_binary_string(self, binary: str) -> None:
        """
        Replace the table contents with binary digits.

        Args:
            binary: Exactly ``num_bits()`` zeros and ones, most significant bit first.

        Raises:
            ValueError: The string has the wrong length or contains another character.
        """

    def create_from_hex_string(self, hex: str) -> None:
        """
        Replace the table contents with hexadecimal digits.

        Args:
            hex: Most significant digit first, without a prefix. Supply one digit
                for fewer than two variables and ``num_bits() // 4`` otherwise.

        Raises:
            ValueError: The length is wrong or a digit is not hexadecimal.
        """

    def create_from_expression(self, expression: str) -> None:
        """
        Evaluate a Boolean expression and replace the table contents.

        Args:
            expression: Use variables a through p, constants 0 and 1, and
                expressions such as ``!a`` (NOT), ``(ab)`` (AND), ``{ab}`` (OR),
                ``[ab]`` (XOR), and ``<abc>`` (majority). Variables are indexed from
                ``a`` at zero, so using ``c`` requires at least three variables.

        Raises:
            ValueError: The expression is invalid or references a variable
                outside this table. The original contents are preserved.
        """

    def create_random(self) -> None:
        """Randomize all bits in place."""

    def to_binary(self) -> str:
        """Return the binary digits as a string, most significant bit first."""

    def to_hex(self) -> str:
        """
        Return the hexadecimal digits as a string, most significant digit first.
        """

def create_id_tt() -> dynamic_truth_table:
    """
    Return the one-input identity truth table.

    Raises:
        MemoryError: The truth table data could not be allocated.
    """

def create_not_tt() -> dynamic_truth_table:
    """
    Return the one-input inverter truth table.

    Raises:
        MemoryError: The truth table data could not be allocated.
    """

def create_and_tt() -> dynamic_truth_table:
    """
    Return the two-input AND truth table.

    Raises:
        MemoryError: The truth table data could not be allocated.
    """

def create_or_tt() -> dynamic_truth_table:
    """
    Return the two-input OR truth table.

    Raises:
        MemoryError: The truth table data could not be allocated.
    """

def create_nand_tt() -> dynamic_truth_table:
    """
    Return the two-input NAND truth table.

    Raises:
        MemoryError: The truth table data could not be allocated.
    """

def create_nor_tt() -> dynamic_truth_table:
    """
    Return the two-input NOR truth table.

    Raises:
        MemoryError: The truth table data could not be allocated.
    """

def create_xor_tt() -> dynamic_truth_table:
    """
    Return the two-input XOR truth table.

    Raises:
        MemoryError: The truth table data could not be allocated.
    """

def create_xnor_tt() -> dynamic_truth_table:
    """
    Return the two-input equality (XNOR) truth table.

    Raises:
        MemoryError: The truth table data could not be allocated.
    """

def create_lt_tt() -> dynamic_truth_table:
    """
    Return the less-than table ``b < a`` (0010) for variables 0 (``a``) and 1 (``b``).

    Raises:
        MemoryError: The truth table data could not be allocated.
    """

def create_gt_tt() -> dynamic_truth_table:
    """
    Return the greater-than table ``b > a`` (0100) for variables 0 (``a``) and 1 (``b``).

    Raises:
        MemoryError: The truth table data could not be allocated.
    """

def create_le_tt() -> dynamic_truth_table:
    """
    Return the less-than-or-equal table ``b <= a`` (1011) for variables 0 (``a``) and 1 (``b``).

    Raises:
        MemoryError: The truth table data could not be allocated.
    """

def create_ge_tt() -> dynamic_truth_table:
    """
    Return the greater-than-or-equal table ``b >= a`` (1101) for variables 0 (``a``) and 1 (``b``).

    Raises:
        MemoryError: The truth table data could not be allocated.
    """

def create_and3_tt() -> dynamic_truth_table:
    """
    Return the three-input AND truth table.

    Raises:
        MemoryError: The truth table data could not be allocated.
    """

def create_xor_and_tt() -> dynamic_truth_table:
    """
    Return the XOR-AND table ``a & (b ^ c)`` (00101000) for variables ``a``, ``b``, ``c`` in that order.

    Raises:
        MemoryError: The truth table data could not be allocated.
    """

def create_or_and_tt() -> dynamic_truth_table:
    """
    Return the OR-AND table ``a & (b | c)`` (10101000) for variables ``a``, ``b``, ``c`` in that order.

    Raises:
        MemoryError: The truth table data could not be allocated.
    """

def create_onehot_tt() -> dynamic_truth_table:
    """
    Return the truth table that accepts exactly one of three inputs being high.

    Raises:
        MemoryError: The truth table data could not be allocated.
    """

def create_maj_tt() -> dynamic_truth_table:
    """
    Return the truth table for a majority vote among three inputs.

    Raises:
        MemoryError: The truth table data could not be allocated.
    """

def create_gamble_tt() -> dynamic_truth_table:
    """
    Return the GAMBLE truth table, true when all three inputs agree.

    Raises:
        MemoryError: The truth table data could not be allocated.
    """

def create_dot_tt() -> dynamic_truth_table:
    """
    Return the DOT table ``a ^ (c | (a & b))`` (01010010) for variables ``a``, ``b``, ``c`` in that order.

    Raises:
        MemoryError: The truth table data could not be allocated.
    """

def create_ite_tt() -> dynamic_truth_table:
    """
    Return the multiplexer table ``b if a else c`` for variables ``a``, ``b``, ``c`` in that order.

    Raises:
        MemoryError: The truth table data could not be allocated.
    """

def create_and_xor_tt() -> dynamic_truth_table:
    """
    Return the AND-XOR table ``a ^ (b & c)`` (01101010) for variables ``a``, ``b``, ``c`` in that order.

    Raises:
        MemoryError: The truth table data could not be allocated.
    """

def create_xor3_tt() -> dynamic_truth_table:
    """
    Return the odd-parity truth table for three inputs.

    Raises:
        MemoryError: The truth table data could not be allocated.
    """

def create_double_wire_tt() -> list[dynamic_truth_table]:
    """
    Return parallel wire tables for ports 0 and 1, passing input bits 1 (1100) and 0 (1010).

    Raises:
        MemoryError: The truth table data could not be allocated.
    """

def create_crossing_wire_tt() -> list[dynamic_truth_table]:
    """
    Return crossing wire tables for ports 0 and 1, passing input bits 0 (1010) and 1 (1100).

    Raises:
        MemoryError: The truth table data could not be allocated.
    """

def create_fan_out_tt() -> list[dynamic_truth_table]:
    """
    Return a list of two identical one-input truth tables for a fanout.

    Raises:
        MemoryError: The truth table data could not be allocated.
    """

def create_half_adder_tt() -> list[dynamic_truth_table]:
    """
    Return a list containing the sum (XOR) and carry (AND) truth tables, in that order.

    Raises:
        MemoryError: The truth table data could not be allocated.
    """

class substitution_strategy(enum.Enum):
    """How to distribute loads across a tree of buffers."""

    BREADTH = 0
    """Fill each level before adding the next."""

    DEPTH = 1
    """Build a chain of buffers."""

    RANDOM = 2
    """Choose buffer positions randomly."""

def fanout_substitution(
    network: mnt.pyfiction.networks.technology_network,
    *,
    on_progress: Callable[[str, int, int], None] | None = None,
    strategy: substitution_strategy = ...,
    degree: int = 2,
    threshold: int = 1,
    seed: int | None = None,
) -> mnt.pyfiction.networks.technology_network:
    """
    Insert buffers to limit the number of loads driven by each node.

    Args:
        network: Technology network to transform.
        on_progress: Optional callback receiving (task, completed, total).
        strategy: How to build each buffer tree. Defaults to breadth-first.
        degree: Maximum loads per fanout buffer. Must be at least two.
        threshold: Maximum loads before substitution. Must be at least one.
        seed: Seed for the random strategy. None selects a fresh seed.

    Returns:
        A new, logically equivalent technology network.

    Raises:
        ValueError: The degree is below two or the threshold is zero.
    """

def is_fanout_substituted(
    network: mnt.pyfiction.networks.technology_network,
    *,
    on_progress: Callable[[str, int, int], None] | None = None,
    strategy: substitution_strategy = ...,
    degree: int = 2,
    threshold: int = 1,
    seed: int | None = None,
) -> bool:
    """
    Check fanout limits on nonconstant nodes.

    Args:
        network: Technology network to inspect.
        on_progress: Accepted for compatibility. No progress events are sent.
        strategy: Tree construction strategy, ignored by this check.
        degree: Maximum number of loads per fanout buffer.
        threshold: Maximum number of loads per other nonconstant node.
        seed: Random seed, ignored by this check.

    Returns:
        True if all checked nodes stay within their limits.
    """

def network_balancing(
    network: mnt.pyfiction.networks.technology_network,
    *,
    on_progress: Callable[[str, int, int], None] | None = None,
    unify_outputs: bool = False,
    buffer_constant_outputs: bool = True,
) -> mnt.pyfiction.networks.technology_network:
    """
    Insert buffers to align the input paths at each gate.

    Args:
        network: Technology network to balance.
        on_progress: Optional callback receiving (task, completed, total).
        unify_outputs: Also bring primary outputs to the same depth.
            Defaults to False.
        buffer_constant_outputs: Add buffer chains to constant-driven outputs
            when unifying output depths. Set this to False for flows that
            ignore constant outputs, and use the same setting in ``is_balanced``.

    Returns:
        A new, logically equivalent technology network.
    """

def is_balanced(
    network: mnt.pyfiction.networks.technology_network,
    *,
    on_progress: Callable[[str, int, int], None] | None = None,
    unify_outputs: bool = False,
    buffer_constant_outputs: bool = True,
) -> bool:
    """
    Check path lengths at each gate.

    Args:
        network: Technology network to inspect.
        on_progress: Accepted for compatibility. No progress events are sent.
        unify_outputs: Also check that all selected outputs have equal depth.
        buffer_constant_outputs: Include constant-driven outputs in that check.

    Returns:
        True if all nonconstant inputs arrive at the correct level and
        the requested output depths agree.

    Raises:
        MemoryError: The depth or output data could not be allocated.
    """

class missing_required_gates_exception(RuntimeError):
    """The selected gate set lacks gates required for technology mapping."""

class mapper_stats:
    """Quality estimates, timing, and status of a mapping run."""

    @property
    def mapping_error(self) -> bool:
        """True if mapping failed."""

    @property
    def area(self) -> float:
        """Estimated area of the mapped network."""

    @property
    def delay(self) -> float:
        """Estimated delay of the critical path."""

    @property
    def power(self) -> float:
        """Estimated switching activity of the mapped network."""

    @property
    def inverters(self) -> int:
        """Number of inverters in the result."""

    @property
    def multioutput_gates(self) -> int:
        """Number of gates with multiple outputs."""

    @property
    def time_multioutput(self) -> dt.timedelta:
        """Time spent on multi-output mapping as a timedelta."""

    @property
    def time_total(self) -> dt.timedelta:
        """Total mapper runtime as a timedelta."""

    @property
    def round_stats(self) -> list[str]:
        """List of text reports for the mapping rounds."""

class technology_mapping_stats:
    """Statistics collected by technology mapping."""

    def __init__(self) -> None:
        """Create an empty mapping report."""

    def report(self) -> None:
        """Print the mapping report to standard output."""

    @property
    def mapper_stats(self) -> mnt.pyfiction.synthesis.mapper_stats:
        """Mapper results, including the mapping error flag."""

def and_or_not() -> TechnologyMappingOptions:
    """Return a dictionary of mapping options for AND, OR, and NOT gates."""

def and_or_not_maj() -> TechnologyMappingOptions:
    """
    Return a dictionary of mapping options for AND, OR, NOT, and MAJ gates.
    """

def all_standard_2_input_functions() -> TechnologyMappingOptions:
    """
    Return a dictionary of mapping options for standard two-input functions.
    """

def all_standard_3_input_functions() -> TechnologyMappingOptions:
    """
    Return a dictionary of mapping options for standard three-input functions.
    """

def all_supported_standard_functions() -> TechnologyMappingOptions:
    """
    Return a dictionary of mapping options for all supported standard functions.
    """

@overload
def technology_mapping(
    network: mnt.pyfiction.networks.technology_network,
    *,
    decay: bool = False,
    inv: bool = False,
    and2: bool = False,
    nand2: bool = False,
    or2: bool = False,
    nor2: bool = False,
    xor2: bool = False,
    xnor2: bool = False,
    lt2: bool = False,
    gt2: bool = False,
    le2: bool = False,
    ge2: bool = False,
    and3: bool = False,
    xor_and: bool = False,
    or_and: bool = False,
    onehot: bool = False,
    maj3: bool = False,
    gamble: bool = False,
    dot: bool = False,
    mux: bool = False,
    and_xor: bool = False,
    stats: technology_mapping_stats | None = None,
) -> mnt.pyfiction.networks.technology_network: ...
@overload
def technology_mapping(
    network: mnt.pyfiction.networks.aig_network,
    *,
    decay: bool = False,
    inv: bool = False,
    and2: bool = False,
    nand2: bool = False,
    or2: bool = False,
    nor2: bool = False,
    xor2: bool = False,
    xnor2: bool = False,
    lt2: bool = False,
    gt2: bool = False,
    le2: bool = False,
    ge2: bool = False,
    and3: bool = False,
    xor_and: bool = False,
    or_and: bool = False,
    onehot: bool = False,
    maj3: bool = False,
    gamble: bool = False,
    dot: bool = False,
    mux: bool = False,
    and_xor: bool = False,
    stats: technology_mapping_stats | None = None,
) -> mnt.pyfiction.networks.technology_network: ...
@overload
def technology_mapping(
    network: mnt.pyfiction.networks.xag_network,
    *,
    decay: bool = False,
    inv: bool = False,
    and2: bool = False,
    nand2: bool = False,
    or2: bool = False,
    nor2: bool = False,
    xor2: bool = False,
    xnor2: bool = False,
    lt2: bool = False,
    gt2: bool = False,
    le2: bool = False,
    ge2: bool = False,
    and3: bool = False,
    xor_and: bool = False,
    or_and: bool = False,
    onehot: bool = False,
    maj3: bool = False,
    gamble: bool = False,
    dot: bool = False,
    mux: bool = False,
    and_xor: bool = False,
    stats: technology_mapping_stats | None = None,
) -> mnt.pyfiction.networks.technology_network: ...
@overload
def technology_mapping(
    network: mnt.pyfiction.networks.mig_network,
    *,
    decay: bool = False,
    inv: bool = False,
    and2: bool = False,
    nand2: bool = False,
    or2: bool = False,
    nor2: bool = False,
    xor2: bool = False,
    xnor2: bool = False,
    lt2: bool = False,
    gt2: bool = False,
    le2: bool = False,
    ge2: bool = False,
    and3: bool = False,
    xor_and: bool = False,
    or_and: bool = False,
    onehot: bool = False,
    maj3: bool = False,
    gamble: bool = False,
    dot: bool = False,
    mux: bool = False,
    and_xor: bool = False,
    stats: technology_mapping_stats | None = None,
) -> mnt.pyfiction.networks.technology_network:
    """
    Map a combinational network to a set of gates.

    All gates start disabled. Pass a gate-set dictionary as keyword arguments,
    for example ``technology_mapping(network, **and_or_not())``. Each source
    gate must have a library match, even if the library can express the
    network's overall function. Enable at least one non-affine gate such as
    AND or majority. AIGs require AND and INV, XAGs require AND, XOR, and
    INV, and MIGs require majority and INV.

    Args:
        network: Logic network to map.
        decay: Require at least one constant input on three-input gates.
        inv: Enable inverters.
        and2: Enable two-input AND.
        nand2: Enable two-input NAND.
        or2: Enable two-input OR.
        nor2: Enable two-input NOR.
        xor2: Enable two-input XOR.
        xnor2: Enable two-input XNOR.
        lt2: Enable less-than comparison.
        gt2: Enable greater-than comparison.
        le2: Enable less-than-or-equal comparison.
        ge2: Enable greater-than-or-equal comparison.
        and3: Enable three-input AND.
        xor_and: Enable XOR-AND.
        or_and: Enable OR-AND.
        onehot: Enable three-input ONEHOT.
        maj3: Enable three-input majority.
        gamble: Enable three-input GAMBLE.
        dot: Enable three-input DOT.
        mux: Enable two-way multiplexers.
        and_xor: Enable AND-XOR.
        stats: Optional technology_mapping_stats object to populate in place.

    Returns:
        A technology network. Mapping failure produces an empty network and
        sets ``stats.mapper_stats.mapping_error`` when statistics are requested.

    Raises:
        missing_required_gates_exception: The gate set lacks a required gate.
    """

class network_target(enum.Enum):
    """Output representations for network conversion."""

    TEC = 0
    """A technology network."""

    AIG = 1
    """An AND-inverter graph."""

    XAG = 2
    """An XOR-AND-inverter graph."""

    MIG = 3
    """A majority-inverter graph."""

@overload
def convert_network(
    network: mnt.pyfiction.networks.technology_network
    | mnt.pyfiction.networks.aig_network
    | mnt.pyfiction.networks.xag_network
    | mnt.pyfiction.networks.mig_network,
    target: Literal[network_target.TEC] = ...,
) -> mnt.pyfiction.networks.technology_network: ...
@overload
def convert_network(
    network: mnt.pyfiction.networks.technology_network
    | mnt.pyfiction.networks.aig_network
    | mnt.pyfiction.networks.xag_network
    | mnt.pyfiction.networks.mig_network,
    target: Literal[network_target.AIG],
) -> mnt.pyfiction.networks.aig_network: ...
@overload
def convert_network(
    network: mnt.pyfiction.networks.technology_network
    | mnt.pyfiction.networks.aig_network
    | mnt.pyfiction.networks.xag_network
    | mnt.pyfiction.networks.mig_network,
    target: Literal[network_target.XAG],
) -> mnt.pyfiction.networks.xag_network: ...
@overload
def convert_network(
    network: mnt.pyfiction.networks.technology_network
    | mnt.pyfiction.networks.aig_network
    | mnt.pyfiction.networks.xag_network
    | mnt.pyfiction.networks.mig_network,
    target: Literal[network_target.MIG],
) -> mnt.pyfiction.networks.mig_network: ...
@overload
def convert_network(
    network: mnt.pyfiction.networks.technology_network
    | mnt.pyfiction.networks.aig_network
    | mnt.pyfiction.networks.xag_network
    | mnt.pyfiction.networks.mig_network,
    target: network_target,
) -> (
    mnt.pyfiction.networks.technology_network
    | mnt.pyfiction.networks.aig_network
    | mnt.pyfiction.networks.xag_network
    | mnt.pyfiction.networks.mig_network
):
    """
    Convert a logic network to a different representation.

    Args:
        network: Source network, which may contain fanout and balancing buffers.
        target: Member of ``network_target``. Defaults to ``network_target.TEC``.

    Returns:
        An equivalent network of the selected type. Selecting the original
        type makes a copy without dangling nodes.
    """

class planarization_strategy(enum.Enum):
    """How to remove crossings between adjacent levels."""

    DUPLICATION = 0
    """Resolve crossings by duplicating nodes."""

    HYBRID = 1
    """Choose between duplication and crossing gates at each level."""

class decision_criterion(enum.Enum):
    """How the hybrid strategy estimates duplication cost."""

    WEIGHTED_CONE = 0
    """Estimate cost from weighted nodes in the input cone."""

    LOOKAHEAD = 1
    """Try a bounded duplication before deciding."""

class output_order(enum.Enum):
    """Order of primary outputs used to start planarization."""

    KEEP_PO_ORDER = 0
    """Start with the original output order."""

    RANDOM_PO_ORDER = 1
    """Shuffle the outputs before planarization."""

class planarization_stats:
    """Timing and node counts recorded by planarization."""

    def __init__(self) -> None:
        """Create an empty planarization report."""

    @property
    def time_total(self) -> dt.timedelta:
        """Elapsed time for all stages as a timedelta."""

    @property
    def num_duplications(self) -> int:
        """Net increase in node count during duplication."""

    @property
    def num_crossing_levels(self) -> int:
        """Number of levels left for crossing gates by the hybrid strategy."""

    @property
    def num_crossings(self) -> int:
        """Number of crossings replaced by gates."""

    @property
    def num_nodes(self) -> int:
        """Number of nodes in the final network."""

def planarization(
    network: mnt.pyfiction.networks.technology_network,
    *,
    on_progress: Callable[[str, int, int], None] | None = None,
    strategy: planarization_strategy = ...,
    criterion: decision_criterion = ...,
    xor_gates: bool = True,
    max_swaps: int = 32,
    max_crossings_per_level: int = 1000,
    node_weight: float = 2.0,
    buffer_weight: float = 0.5,
    depth_growth: float = 1.02,
    lookahead_budget: int = 1000000,
    max_duplications: int = 2000000,
    po_order: output_order = ...,
    seed: int | None = None,
    fanout_degree: int = 2,
    statistics: planarization_stats | None = None,
) -> tuple[mnt.pyfiction.networks.technology_network, list[int]]:
    """
    Remove crossings and rebalance a technology network.

    Start with a balanced network whose nonconstant outputs have equal depth.
    Gates that cannot reach an output are discarded. Duplication can grow
    exponentially with network depth. After resolving crossings, the algorithm
    inserts fanout buffers and rebalances the network. It checks planarity
    and balance. Use ``is_fanout_substituted`` to check the fanout limit.

    Args:
        network: Technology network prepared with ``network_balancing`` using
            ``unify_outputs=True`` and ``buffer_constant_outputs=False``.
        on_progress: Optional callback receiving (task, completed, total).
        strategy: Duplicate nodes everywhere or choose per level.
        criterion: Cost estimate to use with the hybrid strategy.
        xor_gates: Use XOR gates for crossings instead of AND, OR, and NOT.
        max_swaps: Maximum adjacent swaps per level in the hybrid strategy.
        max_crossings_per_level: Crossing limit above which duplication is required.
        node_weight: Finite, nonnegative cost per duplicated gate.
        buffer_weight: Finite, nonnegative cost per buffer or inverter in a chain.
        depth_growth: Finite, positive growth factor per level.
        lookahead_budget: Positive node budget for trial duplication.
        max_duplications: Maximum nodes duplicated at once. Zero removes the limit.
        po_order: Initial order of primary outputs.
        seed: Seed for shuffled outputs. None selects a fresh seed.
        fanout_degree: Maximum loads per fanout, at least two.
        statistics: Optional planarization_stats object to populate in place.

    Returns:
        A tuple containing the planar network in rank order and a list mapping
        each new input to its original zero-based index. Duplicated inputs
        keep the original name. Drive them together in simulation or pass
        the list as ``input_mapping`` to ``equivalence_checking``.

    Raises:
        ValueError: The network lacks balance or unified outputs, a gate has
            only constant inputs, the fanout degree is too small, the budget
            is zero, a weight is negative, depth growth is not positive, or
            a cost parameter is not finite.
        RuntimeError: A duplication or crossing limit is exceeded, or the
            result still has crossings or unequal path lengths.
    """
