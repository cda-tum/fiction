# Copyright (c) 2018 - 2023 Marcel Walter
# Copyright (c) 2023 - present Chair for Design Automation, Technical University of Munich
# All rights reserved.
#
# SPDX-License-Identifier: MIT
#
# Licensed under the MIT License

"""Terminal heatmaps and summaries of operational domains."""

from __future__ import annotations

from math import floor
from typing import TYPE_CHECKING

from rich.text import Text

from mnt.fiction.cli.opdom_graphics import bitmap_sequence, cell_pixels, graphics_protocol
from mnt.fiction.cli.opdom_plotting import DIMENSIONS_3D, LABELS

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
    return domain.sample_status_grid(xs, ys[::-1])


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


def _draw_domain_map(
    console: Console, domain: operational_domain, args: argparse.Namespace, positive: str, *, heatmap: bool
) -> Text:
    """Draw the 2D heatmap or write an inline bitmap.

    Returns:
        The text map or its axis labels, followed by the legend.
    """
    x_label, y_label = (LABELS[domain.get_dimension(index)][1] for index in range(2))
    nx, x_max = _axis_extent(args.x_min, args.x_max, args.x_step)
    ny, y_max = _axis_extent(args.y_min, args.y_max, args.y_step)
    top, bottom = f"{y_max:g}", f"{args.y_min:g}"
    margin = max(len(top), len(bottom))
    protocol = graphics_protocol(console, args.preview)
    x_span = x_max - args.x_min if nx > 1 else args.x_step
    y_span = y_max - args.y_min if ny > 1 else args.y_step
    width, height = _preview_size(console, protocol, margin, nx, ny, x_span / y_span)
    raster = _sample_raster(domain, args, width, height, nx, ny)
    symbols = "·░█" if heatmap else "?.#"
    positive_color = "#fbbf24" if args.sketch else "#a78bfa"
    styles = ("dim", "dim", positive_color) if heatmap else ("", "", "")
    if protocol == "text":
        if height == 1:
            y_label = f"{y_label} ({bottom} to {top})"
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
        console.print(Text(f"{y_label}  {top} (top) to {bottom} (bottom)"))
        console.file.write(bitmap_sequence(raster, palette, protocol) + "\n")
        console.file.flush()
        chart = Text()
        symbols = "███"
        styles = tuple("#" + rgb.hex() for rgb in palette)
    chart.append(f"{x_label} ({args.x_min:g} to {x_max:g})\n")
    used = {pixel for row in raster for pixel in row}
    legend = [(2, positive), (1, "non-operational"), (0, "unsampled")]
    entries = [Text.assemble((symbols[i], styles[i]), f" {label}") for i, label in legend if i in used]
    chart.append(Text("   ").join(entries))
    return chart


def print_domain_preview(
    output: CommandOutput, domain: operational_domain, stats: operational_domain_stats, args: argparse.Namespace
) -> None:
    """Draw the map for a 2D sweep and summarize the full domain."""
    console = output.console
    heatmap = console.is_terminal and not console.options.ascii_only
    positive = "potentially operational" if args.sketch else "operational"
    title = "Operational domain sketch" if args.sketch else "Operational domain"
    three_dimensional = domain.get_number_of_dimensions() == DIMENSIONS_3D
    console.print(Text(f"{title} (3D)" if three_dimensional else title, style="bold" if heatmap else ""))

    chart = Text()
    if not three_dimensional:
        chart = _draw_domain_map(console, domain, args, positive, heatmap=heatmap)
        chart.append("\n\n")
    sampled = len(domain)
    count = stats.num_operational_parameter_combinations
    share = f" ({count / sampled:.1%})" if sampled else ""
    chart.append(f"{count:,}/{sampled:,} sampled points {positive}{share}", style="bold" if heatmap else "")
    if sampled < stats.num_total_parameter_points:
        chart.append(f"\n{sampled:,}/{stats.num_total_parameter_points:,} grid points sampled")
    chart.append(f"\nComputed in {stats.time_total.total_seconds():.3g} s")
    if three_dimensional:
        note = "\nTerminal images are available for 2D sweeps."
        if not args.plot:
            note += " Use --plot FILE for a 3D view."
        chart.append(note, style="dim")
    console.print(chart)
