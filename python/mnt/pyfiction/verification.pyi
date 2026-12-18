# Copyright (c) 2018 - 2023 Marcel Walter
# Copyright (c) 2023 - present Chair for Design Automation, Technical University of Munich
# All rights reserved.
#
# SPDX-License-Identifier: MIT
#
# Licensed under the MIT License

"""
Check logic equivalence, count gates, and analyze layout timing and design rules.
"""

import datetime as dt
import enum
from collections.abc import Callable, Sequence
from typing import overload

import mnt.pyfiction.layouts
import mnt.pyfiction.networks

class count_gate_types_stats:
    """Gate and wire counts for a logic network or gate-level layout."""

    def __init__(self) -> None:
        """Initialize all gate and wire counts to zero."""

    def report(self, detailed: bool = False) -> str:
        """
        Return the gate-count report as a string.

        Args:
            detailed: Set to True to list every gate type separately. By default,
                the report groups less common types under "other".

        Returns:
            The formatted counts and their total.
        """

    @property
    def num_fanout(self) -> int:
        """Number of fanouts, including wires that drive multiple inputs."""

    @property
    def num_buf(self) -> int:
        """Number of buffers, including wires that drive at most one input."""

    @property
    def num_inv(self) -> int:
        """Number of inverters."""

    @property
    def num_and2(self) -> int:
        """Number of two-input AND gates."""

    @property
    def num_or2(self) -> int:
        """Number of two-input OR gates."""

    @property
    def num_nand2(self) -> int:
        """Number of two-input NAND gates."""

    @property
    def num_nor2(self) -> int:
        """Number of two-input NOR gates."""

    @property
    def num_xor2(self) -> int:
        """Number of two-input XOR gates."""

    @property
    def num_xnor2(self) -> int:
        """Number of two-input XNOR gates."""

    @property
    def num_lt2(self) -> int:
        """Number of less-than comparators."""

    @property
    def num_gt2(self) -> int:
        """Number of greater-than comparators."""

    @property
    def num_le2(self) -> int:
        """Number of less-than-or-equal comparators."""

    @property
    def num_ge2(self) -> int:
        """Number of greater-than-or-equal comparators."""

    @property
    def num_and3(self) -> int:
        """Number of three-input AND gates."""

    @property
    def num_xor_and(self) -> int:
        """Number of XOR-AND gates."""

    @property
    def num_or_and(self) -> int:
        """Number of OR-AND gates."""

    @property
    def num_onehot(self) -> int:
        """Number of one-hot gates."""

    @property
    def num_maj3(self) -> int:
        """Number of three-input majority gates."""

    @property
    def num_gamble(self) -> int:
        """Number of Gamble gates."""

    @property
    def num_dot(self) -> int:
        """Number of Dot gates."""

    @property
    def num_mux(self) -> int:
        """Number of multiplexers."""

    @property
    def num_and_xor(self) -> int:
        """Number of AND-XOR gates."""

    @property
    def num_other(self) -> int:
        """Number of gates outside the recognized categories."""

@overload
def count_gate_types(ntk_or_lyt: mnt.pyfiction.networks.technology_network) -> count_gate_types_stats: ...
@overload
def count_gate_types(ntk_or_lyt: mnt.pyfiction.networks.aig_network) -> count_gate_types_stats: ...
@overload
def count_gate_types(ntk_or_lyt: mnt.pyfiction.networks.xag_network) -> count_gate_types_stats: ...
@overload
def count_gate_types(ntk_or_lyt: mnt.pyfiction.networks.mig_network) -> count_gate_types_stats: ...
@overload
def count_gate_types(ntk_or_lyt: mnt.pyfiction.layouts.cartesian_gate_layout) -> count_gate_types_stats: ...
@overload
def count_gate_types(ntk_or_lyt: mnt.pyfiction.layouts.shifted_cartesian_gate_layout) -> count_gate_types_stats: ...
@overload
def count_gate_types(ntk_or_lyt: mnt.pyfiction.layouts.hexagonal_gate_layout) -> count_gate_types_stats:
    """
    Count gates and wires by type.

    Primary terminals and network constants are excluded. A placed wire
    driving multiple inputs counts as a fanout. Other wires count as buffers.

    Args:
        ntk_or_lyt: Logic network or gate-level layout to inspect.

    Returns:
        A count_gate_types_stats object with a separate count for each gate type.
    """

@overload
def critical_path_length_and_throughput(layout: mnt.pyfiction.layouts.cartesian_gate_layout) -> tuple[int, int]: ...
@overload
def critical_path_length_and_throughput(
    layout: mnt.pyfiction.layouts.shifted_cartesian_gate_layout,
) -> tuple[int, int]: ...
@overload
def critical_path_length_and_throughput(layout: mnt.pyfiction.layouts.hexagonal_gate_layout) -> tuple[int, int]:
    """
    Measure the longest output path and the clock cycles needed per result.

    The analysis follows declared input ports backward from primary outputs.
    It counts wires and terminals and treats zero-input functions as sources.
    It does not check physical adjacency or clocking legality.

    Each source starts at its clock phase. Every subsequent object adds
    one phase to its latest input arrival. If the largest difference between
    input arrivals at a gate is ``d`` phases and a cycle contains ``c`` phases,
    the throughput is one result every ``d // c + 1`` cycles.

    Args:
        layout: Gate-level layout to analyze.

    Returns:
        A tuple (critical_path_length, throughput_denominator). The first value
        counts placed objects on the longest path. The second gives the number
        of full clock cycles for which to hold the primary inputs constant.

    Raises:
        ValueError: If an output depends on a disconnected input or a cycle.
    """

class gate_level_drv_stats:
    """Design rule violations, warnings, and the full report for a layout."""

    def __init__(self) -> None:
        """Initialize both counts to zero."""

    @property
    def drvs(self) -> int:
        """Number of design rule violations, excluding warnings."""

    @property
    def warnings(self) -> int:
        """Number of warnings reported by the selected checks."""

    @property
    def report(self) -> str:
        """
        Full design rule report as a JSON string. Use json.loads() to inspect its fields.
        """

@overload
def gate_level_drvs(
    layout: mnt.pyfiction.layouts.cartesian_gate_layout,
    *,
    on_progress: Callable[[str, int, int], None] | None = None,
    outside_extent: bool = True,
    non_adjacent_connections: bool = True,
    missing_connections: bool = True,
    crossing_gates: bool = True,
    clocked_data_flow: bool = True,
    has_io: bool = True,
    border_io: bool = True,
    print_report: bool = False,
    statistics: gate_level_drv_stats | None = None,
) -> tuple[int, int]: ...
@overload
def gate_level_drvs(
    layout: mnt.pyfiction.layouts.shifted_cartesian_gate_layout,
    *,
    on_progress: Callable[[str, int, int], None] | None = None,
    outside_extent: bool = True,
    non_adjacent_connections: bool = True,
    missing_connections: bool = True,
    crossing_gates: bool = True,
    clocked_data_flow: bool = True,
    has_io: bool = True,
    border_io: bool = True,
    print_report: bool = False,
    statistics: gate_level_drv_stats | None = None,
) -> tuple[int, int]: ...
@overload
def gate_level_drvs(
    layout: mnt.pyfiction.layouts.hexagonal_gate_layout,
    *,
    on_progress: Callable[[str, int, int], None] | None = None,
    outside_extent: bool = True,
    non_adjacent_connections: bool = True,
    missing_connections: bool = True,
    crossing_gates: bool = True,
    clocked_data_flow: bool = True,
    has_io: bool = True,
    border_io: bool = True,
    print_report: bool = False,
    statistics: gate_level_drv_stats | None = None,
) -> tuple[int, int]:
    """
    Check the selected design rules on a gate-level layout.

    All checks run by default. Set an individual check to False to skip it.

    Args:
        layout: Gate-level layout to inspect.
        on_progress: Callback called with (task, completed, total), or None to skip progress reports.
        outside_extent: Check that all placed objects lie within the layout bounds.
        non_adjacent_connections: Check that connected objects are adjacent.
        missing_connections: Flag disconnected inputs and objects with no fanout
            unless they are primary outputs.
        crossing_gates: Require every crossing-layer object to be a wire above another wire.
        clocked_data_flow: Check that connections follow the clocking scheme.
        has_io: Require a primary input and a primary output in a nonempty layout.
        border_io: Warn about primary inputs or outputs away from the border.
        print_report: Print the report to Python's standard output.
        statistics: A gate_level_drv_stats object to fill in place, or None to discard the report.

    Returns:
        A tuple (warnings, drvs) with the warning count followed by the violation count.
    """

class eq_type(enum.Enum):
    """
    Logical and timing relationship between the specification and implementation.
    """

    NO = 0
    """Equivalence failed or could not be established."""

    WEAK = 1
    """The functions match but throughputs differ."""

    STRONG = 2
    """Both functions and throughputs match."""

class equivalence_checking_stats:
    """
    Equivalence result, throughput measurements, and verification diagnostics.
    """

    def __init__(self) -> None:
        """
        Initialize the result to eq_type.NO and both throughput denominators to one.
        """

    @property
    def eq(self) -> eq_type:
        """Equivalence classification returned by the check."""

    @property
    def tp_spec(self) -> int:
        """Specification clock cycles per result. Defaults to one."""

    @property
    def tp_impl(self) -> int:
        """Implementation clock cycles per result. Defaults to one."""

    @property
    def tp_diff(self) -> int:
        """Absolute difference in clock cycles per result. Defaults to zero."""

    @property
    def counter_example(self) -> list[bool]:
        """
        List of Boolean inputs exposing a mismatch, empty if no counterexample was recorded.
        """

    @property
    def runtime(self) -> dt.timedelta:
        """Elapsed verification time as a datetime.timedelta."""

    @property
    def spec_drv_stats(self) -> gate_level_drv_stats:
        """Design rule statistics for the specification layout."""

    @property
    def impl_drv_stats(self) -> gate_level_drv_stats:
        """Design rule statistics for the implementation layout."""

@overload
def equivalence_checking(
    specification: mnt.pyfiction.networks.technology_network,
    implementation: mnt.pyfiction.networks.technology_network,
    statistics: equivalence_checking_stats | None = None,
    *,
    input_mapping: Sequence[int] = [],
) -> eq_type: ...
@overload
def equivalence_checking(
    specification: mnt.pyfiction.networks.technology_network,
    implementation: mnt.pyfiction.layouts.cartesian_gate_layout,
    statistics: equivalence_checking_stats | None = None,
    *,
    input_mapping: Sequence[int] = [],
) -> eq_type: ...
@overload
def equivalence_checking(
    specification: mnt.pyfiction.networks.technology_network,
    implementation: mnt.pyfiction.layouts.shifted_cartesian_gate_layout,
    statistics: equivalence_checking_stats | None = None,
    *,
    input_mapping: Sequence[int] = [],
) -> eq_type: ...
@overload
def equivalence_checking(
    specification: mnt.pyfiction.networks.technology_network,
    implementation: mnt.pyfiction.layouts.hexagonal_gate_layout,
    statistics: equivalence_checking_stats | None = None,
    *,
    input_mapping: Sequence[int] = [],
) -> eq_type: ...
@overload
def equivalence_checking(
    specification: mnt.pyfiction.layouts.cartesian_gate_layout,
    implementation: mnt.pyfiction.networks.technology_network,
    statistics: equivalence_checking_stats | None = None,
    *,
    input_mapping: Sequence[int] = [],
) -> eq_type: ...
@overload
def equivalence_checking(
    specification: mnt.pyfiction.layouts.cartesian_gate_layout,
    implementation: mnt.pyfiction.layouts.cartesian_gate_layout,
    statistics: equivalence_checking_stats | None = None,
    *,
    input_mapping: Sequence[int] = [],
) -> eq_type: ...
@overload
def equivalence_checking(
    specification: mnt.pyfiction.layouts.cartesian_gate_layout,
    implementation: mnt.pyfiction.layouts.shifted_cartesian_gate_layout,
    statistics: equivalence_checking_stats | None = None,
    *,
    input_mapping: Sequence[int] = [],
) -> eq_type: ...
@overload
def equivalence_checking(
    specification: mnt.pyfiction.layouts.cartesian_gate_layout,
    implementation: mnt.pyfiction.layouts.hexagonal_gate_layout,
    statistics: equivalence_checking_stats | None = None,
    *,
    input_mapping: Sequence[int] = [],
) -> eq_type: ...
@overload
def equivalence_checking(
    specification: mnt.pyfiction.layouts.shifted_cartesian_gate_layout,
    implementation: mnt.pyfiction.networks.technology_network,
    statistics: equivalence_checking_stats | None = None,
    *,
    input_mapping: Sequence[int] = [],
) -> eq_type: ...
@overload
def equivalence_checking(
    specification: mnt.pyfiction.layouts.shifted_cartesian_gate_layout,
    implementation: mnt.pyfiction.layouts.cartesian_gate_layout,
    statistics: equivalence_checking_stats | None = None,
    *,
    input_mapping: Sequence[int] = [],
) -> eq_type: ...
@overload
def equivalence_checking(
    specification: mnt.pyfiction.layouts.shifted_cartesian_gate_layout,
    implementation: mnt.pyfiction.layouts.shifted_cartesian_gate_layout,
    statistics: equivalence_checking_stats | None = None,
    *,
    input_mapping: Sequence[int] = [],
) -> eq_type: ...
@overload
def equivalence_checking(
    specification: mnt.pyfiction.layouts.shifted_cartesian_gate_layout,
    implementation: mnt.pyfiction.layouts.hexagonal_gate_layout,
    statistics: equivalence_checking_stats | None = None,
    *,
    input_mapping: Sequence[int] = [],
) -> eq_type: ...
@overload
def equivalence_checking(
    specification: mnt.pyfiction.layouts.hexagonal_gate_layout,
    implementation: mnt.pyfiction.networks.technology_network,
    statistics: equivalence_checking_stats | None = None,
    *,
    input_mapping: Sequence[int] = [],
) -> eq_type: ...
@overload
def equivalence_checking(
    specification: mnt.pyfiction.layouts.hexagonal_gate_layout,
    implementation: mnt.pyfiction.layouts.cartesian_gate_layout,
    statistics: equivalence_checking_stats | None = None,
    *,
    input_mapping: Sequence[int] = [],
) -> eq_type: ...
@overload
def equivalence_checking(
    specification: mnt.pyfiction.layouts.hexagonal_gate_layout,
    implementation: mnt.pyfiction.layouts.shifted_cartesian_gate_layout,
    statistics: equivalence_checking_stats | None = None,
    *,
    input_mapping: Sequence[int] = [],
) -> eq_type: ...
@overload
def equivalence_checking(
    specification: mnt.pyfiction.layouts.hexagonal_gate_layout,
    implementation: mnt.pyfiction.layouts.hexagonal_gate_layout,
    statistics: equivalence_checking_stats | None = None,
    *,
    input_mapping: Sequence[int] = [],
) -> eq_type:
    """
    Check logical equivalence with a SAT solver and compare throughput.

    Inputs and outputs match first by names unique on both sides, then by
    remaining declaration order. An explicit mapping overrides input matching
    only. A technology network produces one result per clock cycle.

    The check follows "Verification for Field-coupled Nanocomputing Circuits"
    by Walter et al. (DAC 2020).

    Args:
        specification: Reference technology network or gate-level layout.
        implementation: Technology network or gate-level layout to verify.
        statistics: An equivalence_checking_stats object to fill in place, or None.
        input_mapping: Sequence of zero-based specification input indices in
            implementation input order. Repeated indices allow duplicated inputs.
            The default empty sequence uses automatic matching and requires equal
            input counts.

    Returns:
        eq_type.STRONG for matching functions and throughput, eq_type.WEAK for
        matching functions with different throughput, or eq_type.NO for a logic
        mismatch, incompatible interfaces, or a layout that fails verification.

    Raises:
        ValueError: If a nonempty input_mapping has the wrong length or refers
            to a specification input that does not exist.
    """
