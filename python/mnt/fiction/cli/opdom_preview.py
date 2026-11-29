# Copyright (c) 2018 - 2023 Marcel Walter
# Copyright (c) 2023 - present Chair for Design Automation, Technical University of Munich
# All rights reserved.
#
# SPDX-License-Identifier: MIT
#
# Licensed under the MIT License

"""Plain-text preview of the samples in an operational domain."""

from __future__ import annotations

from math import floor
from typing import TYPE_CHECKING

from mnt.pyfiction.sidb.simulation.logic import operational_status

from .opdom_plotting import LABELS

if TYPE_CHECKING:
    import argparse

    from mnt.pyfiction.sidb.simulation.logic import operational_domain, operational_domain_stats

    from .output import CommandOutput


SWEEP_TOLERANCE = 1e-6
"""Endpoint tolerance used by the native sweep (fiction::utils::math::ERROR_MARGIN)."""


def _axis_extent(low: float, high: float, step: float) -> tuple[int, float]:
    """Return the native sweep's point count and final grid coordinate.

    Returns:
        The rounded step count plus the initial point, and the retained endpoint.
    """
    steps = floor((high - low) / step + 0.5)
    if low + steps * step - high > SWEEP_TOLERANCE:
        steps -= 1
    return steps + 1, low + steps * step


def _bin(value: float, low: float, high: float, bins: int) -> int:
    """Locate a sample in equal-width bins.

    Returns:
        The zero-based bin index, with the upper endpoint included in the last bin.
    """
    if bins == 1:
        return 0
    return min(bins - 1, max(0, int((value - low) / (high - low) * bins)))


def print_domain_preview(
    output: CommandOutput, domain: operational_domain, stats: operational_domain_stats, args: argparse.Namespace
) -> None:
    """Draw the sampled x-y plane and summarize the full domain.

    Args:
        output: Destination console and its available size.
        domain: Classified points in sweep order.
        stats: Statistics from the same computation.
        args: Requested physical bounds, steps, and effective Sketch mode.
    """
    positive = "potentially operational" if args.sketch else "operational"
    title = "Operational domain sketch" if args.sketch else "Operational domain"
    labels = [LABELS[domain.get_dimension(i)][1] for i in range(domain.get_number_of_dimensions())]
    if args.z_sweep:
        _, z_max = _axis_extent(args.z_min, args.z_max, args.z_step)
        title += f" (XY projection over {labels[2]}, {args.z_min:g} to {z_max:g})"

    x_points, x_max = _axis_extent(args.x_min, args.x_max, args.x_step)
    y_points, y_max = _axis_extent(args.y_min, args.y_max, args.y_step)
    rows = max(1, min(12, output.console.height - 9, y_points))
    ticks = [""] * rows
    ticks[0], ticks[-1] = f"{args.y_min:g}", f"{y_max:g}"
    if rows == 1 and args.y_min < y_max:
        ticks[0] = f"{args.y_min:g}..{y_max:g}"
    margin = max(map(len, ticks))
    columns = max(1, min(48, output.console.width - margin - 3, x_points))
    cells = [bytearray(columns) for _ in range(rows)]
    for point, status in domain.items():
        x, y, *_ = point.get_parameters()
        col = _bin(x, args.x_min, x_max, columns)
        row = _bin(y, args.y_min, y_max, rows)
        cells[row][col] |= 2 if status == operational_status.OPERATIONAL else 1

    lines = [title, labels[1]]
    for tick, scanline in zip(reversed(ticks), reversed(cells), strict=True):
        symbols = "".join("?.#+"[cell] for cell in scanline)
        lines.append(f"{tick:>{margin}} | {symbols}")
    lines.append(f"{' ' * margin}   {labels[0]} ({args.x_min:g} to {x_max:g})")
    used = {cell for row in cells for cell in row}
    legend = [(2, f"# {positive}"), (1, ". non-operational"), (3, "+ mixed"), (0, "? unsampled")]
    lines.append("   ".join(label for cell, label in legend if cell in used))

    sampled = len(domain)
    count = stats.num_operational_parameter_combinations
    share = f" ({count / sampled:.1%})" if sampled else ""
    lines.extend(["", f"{count:,}/{sampled:,} sampled points {positive}{share}"])
    if sampled < stats.num_total_parameter_points:
        lines.append(f"{sampled:,}/{stats.num_total_parameter_points:,} grid points sampled")
    lines.append(f"Computed in {stats.time_total.total_seconds():.3g} s")
    output.output("\n".join(lines))
