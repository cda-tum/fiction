# Copyright (c) 2018 - 2023 Marcel Walter
# Copyright (c) 2023 - present Chair for Design Automation, Technical University of Munich
# All rights reserved.
#
# SPDX-License-Identifier: MIT
#
# Licensed under the MIT License

"""Terminal heatmap of the samples in an operational domain."""

from __future__ import annotations

from math import floor
from typing import TYPE_CHECKING

from rich.text import Text

from mnt.fiction.cli.opdom_graphics import bitmap_sequence, cell_pixels, graphics_protocol
from mnt.fiction.cli.opdom_plotting import LABELS
from mnt.pyfiction.sidb.simulation.logic import operational_status, parameter_point

if TYPE_CHECKING:
    import argparse

    from rich.console import Console

    from mnt.fiction.cli.output import CommandOutput
    from mnt.pyfiction.sidb.simulation.logic import operational_domain, operational_domain_stats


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


def _sample_raster(
    domain: operational_domain,
    args: argparse.Namespace,
    width: int,
    height: int,
    nx: int,
    ny: int,
    z: list[float],
) -> list[bytes]:
    """Look up the nearest sweep point at each display pixel, leaving unvisited points empty.

    Returns:
        Top-first rows of palette indices for unsampled, non-operational and operational points.
    """

    def coordinates(size: int, count: int, low: float, step: float) -> list[float]:
        """Return coordinates of the nearest grid points, including both endpoints."""
        if size == 1:
            return [low + ((count - 1) // 2) * step]
        return [low + round(i * (count - 1) / (size - 1)) * step for i in range(size)]

    xs = coordinates(width, nx, args.x_min, args.x_step)
    ys = coordinates(height, ny, args.y_min, args.y_step)
    unique_xs = dict.fromkeys(xs)
    rows = {}
    for y in dict.fromkeys(ys):
        values = {}
        for x in unique_xs:
            point = parameter_point([x, y, *z])
            values[x] = 1 + int(domain[point] == operational_status.OPERATIONAL) if point in domain else 0
        rows[y] = bytes(values[x] for x in xs)
    return [rows[y] for y in reversed(ys)]


def _preview_size(console: Console, protocol: str, margin: int, nx: int, ny: int, aspect: float) -> tuple[int, int]:
    """Fit the sweep aspect ratio into the available pixel or character rectangle.

    Returns:
        The width and height in bitmap pixels or pairs of text glyphs.
    """
    cw, ch = cell_pixels(console)
    if protocol == "text":
        # Two glyphs approximate a square. Correct for the actual cell geometry when available.
        aspect *= ch / (2 * cw)
        max_width = max(1, (console.width - margin - 3) // 2)
        max_height = max(1, min(32, console.height - 10))
        if nx <= ny * aspect:
            max_height = min(max_height, ny)
        else:
            max_width = min(max_width, nx)
    else:
        max_width = max(1, min(640, int((console.width - 1) * cw)))
        max_height = max(1, min(384, int((console.height - 9) * ch)))
    if aspect * max_height >= max_width:
        return max_width, max(1, round(max_width / aspect))
    return max(1, round(max_height * aspect)), max_height


def print_domain_preview(
    output: CommandOutput, domain: operational_domain, stats: operational_domain_stats, args: argparse.Namespace
) -> None:
    """Draw a nearest-neighbor view of the physical sweep and summarize all computed samples."""
    console = output.console
    positive = "potentially operational" if args.sketch else "operational"
    title = "Operational domain sketch" if args.sketch else "Operational domain"
    labels = [LABELS[domain.get_dimension(i)][1] for i in range(domain.get_number_of_dimensions())]
    z = []
    if args.z_sweep:
        nz, _ = _axis_extent(args.z_min, args.z_max, args.z_step)
        z.append(args.z_min + ((nz - 1) // 2) * args.z_step)
        title += f" (slice at {labels[2]} = {z[0]:g})"

    nx, x_max = _axis_extent(args.x_min, args.x_max, args.x_step)
    ny, y_max = _axis_extent(args.y_min, args.y_max, args.y_step)
    top, bottom = f"{y_max:g}", f"{args.y_min:g}"
    margin = max(len(top), len(bottom))
    protocol = graphics_protocol(console, args.preview)
    x_span = x_max - args.x_min if nx > 1 else args.x_step
    y_span = y_max - args.y_min if ny > 1 else args.y_step
    width, height = _preview_size(console, protocol, margin, nx, ny, x_span / y_span)
    raster = _sample_raster(domain, args, width, height, nx, ny, z)
    heatmap = console.is_terminal and not console.options.ascii_only
    symbols = "·░█" if heatmap else "?.#"
    positive_color = "#fbbf24" if args.sketch else "#a78bfa"
    styles = ("dim", "dim", positive_color) if heatmap else ("", "", "")
    console.print(Text(title, style="bold" if heatmap else ""))
    if protocol == "text":
        y_label = f"{labels[1]} ({bottom} to {top})" if height == 1 else labels[1]
        chart = Text(y_label + "\n")
        for index, row in enumerate(raster):
            tick = top if index == 0 else bottom if index == height - 1 else ""
            axis = ("┤" if tick else "│") if heatmap else "|"
            chart.append(f"{tick:>{margin}} {axis} ")
            for cell in row:
                chart.append(symbols[cell] * 2, style=styles[cell])
            chart.append("\n")
        if heatmap:
            chart.append(" " * (margin + 1) + "└" + "─" * (width * 2 + 1) + "\n", style="dim")
        chart.append(" " * (margin + 3))
    else:
        palette = (bytes.fromhex("202124"), bytes.fromhex("bfbfbf"), bytes.fromhex(positive_color[1:]))
        console.print(Text(f"{labels[1]}  {top} (top) to {bottom} (bottom)"))
        console.file.write(bitmap_sequence(raster, palette, protocol) + "\n")
        console.file.flush()
        chart = Text()
        symbols = "███"
        styles = tuple("#" + rgb.hex() for rgb in palette)
    chart.append(f"{labels[0]} ({args.x_min:g} to {x_max:g})\n")
    used = {pixel for row in raster for pixel in row}
    legend = [(2, positive), (1, "non-operational"), (0, "unsampled")]
    entries = [Text.assemble((symbols[i], styles[i]), f" {label}") for i, label in legend if i in used]
    chart.append(Text("   ").join(entries))

    sampled = len(domain)
    count = stats.num_operational_parameter_combinations
    share = f" ({count / sampled:.1%})" if sampled else ""
    chart.append(f"\n\n{count:,}/{sampled:,} sampled points {positive}{share}", style="bold" if heatmap else "")
    if z:
        chart.append(" across all slices")
    if sampled < stats.num_total_parameter_points:
        chart.append(f"\n{sampled:,}/{stats.num_total_parameter_points:,} grid points sampled")
    chart.append(f"\nComputed in {stats.time_total.total_seconds():.3g} s")
    console.print(chart)
