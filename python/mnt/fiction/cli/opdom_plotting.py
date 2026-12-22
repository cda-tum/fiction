# Copyright (c) 2018 - 2023 Marcel Walter
# Copyright (c) 2023 - present Chair for Design Automation, Technical University of Munich
# All rights reserved.
#
# SPDX-License-Identifier: MIT
#
# Licensed under the MIT License

"""Optional static and interactive plots of operational domain samples."""

from __future__ import annotations

import base64
import gzip
from functools import cache
from math import cos, radians, sin, sqrt
from pathlib import Path
from statistics import geometric_mean
from typing import TYPE_CHECKING, cast

from mnt.fiction.cli.errors import CommandError
from mnt.fiction.cli.output import atomic_output
from mnt.fiction.cli.parsing import finite_float, positive_float, positive_int
from mnt.fiction.cli.simulation import DEFAULT_SWEEP_STEPS
from mnt.pyfiction.sidb.simulation.logic import parameter_point, sweep_parameter

if TYPE_CHECKING:
    import argparse

    import numpy as np
    from matplotlib.figure import Figure
    from numpy.typing import NDArray
    from plotly.graph_objects import Figure as PlotlyFigure

    from mnt.fiction.cli.output import CommandOutput
    from mnt.fiction.cli.parsing import Parser
    from mnt.pyfiction.sidb.simulation.logic import nearest_non_operational_sample, operational_domain

LABELS = {
    sweep_parameter.EPSILON_R: (r"$\epsilon_r$", "epsilon_r", ""),
    sweep_parameter.LAMBDA_TF: (r"$\lambda_{\mathrm{TF}}$ [nm]", "lambda_tf [nm]", " nm"),
    sweep_parameter.MU_MINUS: (r"$\mu^{-}$ [eV]", "mu_minus [eV]", " eV"),
}
"""Matplotlib and plain-text axis labels, and the unit suffix for a displacement."""

HTML_LABELS = {
    sweep_parameter.EPSILON_R: "ε<sub>r</sub>",
    sweep_parameter.LAMBDA_TF: "λ<sub>TF</sub> [nm]",
    sweep_parameter.MU_MINUS: "μ<sup>\N{MINUS SIGN}</sup> [eV]",
}
"""Interactive axis labels that render without a math typesetting library."""

DIMENSIONS_3D = 3
"""Number of axes for a three-dimensional plot."""

SVG_VECTOR_SAMPLE_LIMIT = 1000
"""Above this many visible markers, SVG embeds the sample layer as a bitmap."""

DEFAULT_SVG_DPI = 144
DEFAULT_STATIC_DPI = 300

TARGET_COLOR = "#171717"
TARGET_OUTLINE = "white"
"""The dark target, connector, and endpoint share a white outline."""

PLOT_INSTALL_HINT = "Install plotting support with uv tool install 'mnt-pyfiction[plot]'."


def plot_arguments(parser: Parser, files: argparse._ArgumentGroup) -> None:
    """Add options shared by both operational domain entry points.

    Args:
        parser: The command parser.
        files: The group for output destinations.
    """
    plot = parser.add_argument_group("plotting", PLOT_INSTALL_HINT)
    files.add_argument(
        "--plot",
        type=Path,
        action="append",
        default=[],
        metavar="FILE",
        help="save a PNG, SVG, PDF, or HTML plot; repeat for several files (default: no plots)",
    )
    plot.add_argument("--show", action="store_true", help="open saved plots in the platform viewer")
    plot.add_argument("--no-legend", action="store_true", help="hide plot legends")
    plot.add_argument("--no-non-operational", action="store_true", help="hide non-operational samples in 2D plots")
    plot.add_argument(
        "--operational-fraction",
        choices=("off", "percent", "permille"),
        default="off",
        help="show the operational fraction of sampled points (potentially operational for Sketch)",
    )
    title = plot.add_mutually_exclusive_group()
    title.add_argument("--no-title", action="store_true", help="hide plot titles")
    title.add_argument("--title", help="custom plot title")
    plot.add_argument("--operational-color", help="use a solid color for operational markers")
    plot.add_argument("--non-operational-color", default="#BFBFBF", help="non-operational marker color")
    plot.add_argument("--azimuth", type=finite_float, metavar="DEGREES", help="initial 3D view angle from +x toward +y")
    plot.add_argument(
        "--operational-size",
        type=positive_float,
        help="fixed operational marker diameter (default: scale with sweep steps)",
    )
    plot.add_argument(
        "--non-operational-size",
        type=positive_float,
        help="fixed non-operational marker diameter (default: scale with sweep steps)",
    )
    plot.add_argument(
        "--width", type=positive_float, default=7.0, help="figure width in inches (96 pixels/inch for HTML)"
    )
    plot.add_argument(
        "--height", type=positive_float, default=6.0, help="figure height in inches (96 pixels/inch for HTML)"
    )
    plot.add_argument(
        "--dpi", type=positive_int, help="static-image resolution (default: 144 for dense SVG, 300 otherwise)"
    )


def validate_outputs(args: argparse.Namespace, output: CommandOutput) -> None:
    """Validate destinations, dependencies, and colors before computation.

    Args:
        args: CSV and plot paths and appearance options.
        output: Shell or standalone output. A conflicting log is disabled before shutdown.

    Raises:
        CommandError: An output or plotting option is invalid or a dependency is missing.
        ModuleNotFoundError: An installed plotting package lacks an internal dependency.
    """
    paths = ([args.file] if args.file is not None else []) + args.plot
    log_path = getattr(args, "log", output.log_path)
    if log_path is not None:
        if any(_same_destination(log_path, path) for path in paths):
            output.log_path = None
            msg = "output paths must be distinct. The log will not be written"
            raise CommandError(msg)
        paths.append(log_path)
    if args.show and not args.plot:
        msg = "--show requires a --plot output"
        raise CommandError(msg)
    for index, path in enumerate(paths):
        _validate_path(path, regular_file=path != log_path)
        if path != log_path and any(_same_destination(path, other) for other in paths[:index]):
            msg = "output paths must be distinct"
            raise CommandError(msg)
        if getattr(args, "input", None) is not None and _same_destination(path, args.input):
            msg = "an output path would overwrite the input SQD file"
            raise CommandError(msg)
    for path in args.plot:
        if path.suffix.lower() not in {".png", ".svg", ".pdf", ".html"}:
            msg = "plot outputs require .png, .svg, .pdf, or .html"
            raise CommandError(msg)
        try:
            __import__("numpy")
            _validate_colors(args, html=path.suffix.lower() == ".html")
        except ModuleNotFoundError as error:
            if error.name not in {"numpy", "matplotlib", "plotly"}:
                raise
            raise CommandError(PLOT_INSTALL_HINT) from error
        except ValueError as error:
            msg = f"invalid plot color: {error}"
            raise CommandError(msg) from error


def _same_destination(left: Path, right: Path) -> bool:
    """Compare paths, including symbolic links and existing hard links.

    Args:
        left: The first path.
        right: The second path.

    Returns:
        Whether the paths name the same destination.
    """
    return left.resolve() == right.resolve() or (left.exists() and right.exists() and left.samefile(right))


def _validate_path(path: Path, *, regular_file: bool = True) -> None:
    """Reject unsupported destinations without opening them.

    Args:
        path: A requested output path.
        regular_file: Require a regular file for atomic CSV and plot replacement.

    Raises:
        CommandError: The path is dangling, non-regular, or has no parent directory.
    """
    if path.is_symlink() and not path.exists():
        msg = f"'{path}' is a dangling output link"
        raise CommandError(msg)
    if path.is_dir() or (regular_file and path.exists() and not path.is_file()):
        msg = f"'{path}' is not a regular output file"
        raise CommandError(msg)
    if not path.parent.is_dir():
        msg = f"output directory does not exist: '{path.parent}'"
        raise CommandError(msg)


def _validate_colors(args: argparse.Namespace, *, html: bool) -> None:
    """Validate the requested marker colors using the backend's parser.

    The built-in defaults are valid for both backends, so only explicit colors are checked.

    Args:
        args: Marker colors.
        html: Use Plotly's color parser.

    Raises:
        ValueError: A color is invalid for the backend.
    """
    if html:
        from plotly.graph_objects import Scatter  # ruff: ignore[import-outside-top-level] -- optional backend

        for color in _requested_colors(args):
            Scatter(marker={"color": color})
    else:
        from matplotlib.colors import is_color_like  # ruff: ignore[import-outside-top-level] -- optional backend

        if not all(is_color_like(color) for color in _requested_colors(args)):
            msg = "invalid marker color"
            raise ValueError(msg)


def _requested_colors(args: argparse.Namespace) -> list[str]:
    """Return the colors the user set explicitly.

    Args:
        args: Color overrides.

    Returns:
        The explicit operational and non-operational colors.
    """
    return [color for color in (args.operational_color, args.non_operational_color) if color is not None]


def _colors(args: argparse.Namespace) -> tuple[str, str]:
    """Return the selected colors, including the Sketch default.

    Args:
        args: Color overrides and Sketch selection.

    Returns:
        Operational and non-operational colors.
    """
    default = "#FBBF24" if args.sketch else "#801A99"
    return cast("str", args.operational_color or default), cast("str", args.non_operational_color)


def _marker_scale(domain: operational_domain, args: argparse.Namespace) -> float:
    """Scale diameters by the relative step on each displayed axis.

    Returns:
        The geometric mean of the per-axis factors. Each equals one at the reference step
        and approaches two for very coarse sweeps.
    """
    factors = []
    for index, axis in enumerate(("x", "y", "z")[: domain.get_number_of_dimensions()]):
        step = getattr(args, f"{axis}_step")
        reference = DEFAULT_SWEEP_STEPS[domain.get_dimension(index).name.lower()]
        factors.append(2 * (step / (reference + step)))
    return geometric_mean(factors)


def plot_samples(
    domain: operational_domain, args: argparse.Namespace
) -> tuple[list[tuple[str, str, float, NDArray[np.float64]]], str]:
    """Group returned samples by status without interpolating missing points.

    Args:
        domain: The computed domain.
        args: Status visibility and marker options.

    Returns:
        Visible series (label, color, diameter, coordinates) and an optional annotation for the full sample set.
    """
    import numpy as np  # ruff: ignore[import-outside-top-level] -- optional plotting dependency

    def ordered(points: NDArray[np.float64]) -> NDArray[np.float64]:
        """Keep marker overlap independent of worker scheduling.

        Returns:
            Samples sorted by the sweep axes, with the first axis as the primary key.
        """
        return points[np.lexsort(points.T[::-1])]

    colors = _colors(args)
    coordinates, operational = domain.to_numpy()
    label = "Potentially operational" if args.sketch else "Operational"
    positive_points = ordered(coordinates[operational])
    scale = _marker_scale(domain, args)
    result = [(label, colors[0], args.operational_size or 4 * scale, positive_points)]
    if domain.get_number_of_dimensions() != DIMENSIONS_3D and not args.no_non_operational:
        result.append((
            "Non-operational",
            colors[1],
            args.non_operational_size or 2 * scale,
            ordered(coordinates[~operational]),
        ))
    annotation = ""
    if args.operational_fraction != "off":
        if len(operational):
            scale, unit = (100, "%") if args.operational_fraction == "percent" else (1000, "‰")
            share = scale * len(positive_points) / len(operational)
            annotation = f"η = {share:.1f}{unit}"
        else:
            annotation = "η undefined (no samples)"
    return result, annotation


def _coordinate_colors(points: NDArray[np.float64]) -> NDArray[np.float64]:
    """Reproduce the Operational Domain Explorer's color scheme for 3D samples.

    Args:
        points: Nonempty array of XYZ sample coordinates.

    Returns:
        RGB colors, with purple shaded by the magnitude of z and red weighted by the magnitude of y.
    """
    import numpy as np  # ruff: ignore[import-outside-top-level] -- optional plotting dependency

    magnitudes = np.abs(points[:, 1:])
    offsets = magnitudes - magnitudes.min(axis=0)
    span = offsets.max(axis=0)
    y, z = np.divide(offsets, span, out=np.zeros_like(offsets), where=span != 0).T
    purple = np.array([128, 26, 153]) / 255
    colors = (1 - z[:, None]) * purple
    colors[:, 0] += y
    return np.clip(colors, 0, 1)


def _plot_target(domain: operational_domain, args: argparse.Namespace) -> nearest_non_operational_sample | None:
    """Get the measurement for a target plot.

    Returns:
        The CLI's existing measurement or a native query result for a standalone figure.
    """
    if hasattr(args, "nearest_failure"):
        return cast("nearest_non_operational_sample | None", args.nearest_failure)
    return domain.nearest_non_operational(parameter_point(args.target))


def target_displacement_text(
    domain: operational_domain, nearest: nearest_non_operational_sample, *, zero: str = "±0"
) -> str:
    """Format the signed displacement in sweep-axis order.

    Args:
        domain: Supplies the sweep-axis order and units.
        nearest: The measured failure.
        zero: Sign notation for an exactly zero component.

    Returns:
        The vector with per-axis units.
    """
    components = ", ".join(
        f"{format(value, '+.6g') if value else zero}{LABELS[domain.get_dimension(i)][2]}"
        for i, value in enumerate(nearest.displacement)
    )
    return f"({components})"


def _target_metric_text(domain: operational_domain, nearest: nearest_non_operational_sample | None) -> str:
    """Format the plot caption.

    Returns:
        The signed displacement and its Euclidean norm, or an unavailable message.
    """
    if nearest is None:
        return "d unavailable (no non-operational samples)"
    return f"Δ = {target_displacement_text(domain, nearest)}   d = {nearest.distance:.6g}"


def _title(args: argparse.Namespace) -> str:
    """Choose the plot title.

    Args:
        args: Title options and analysis mode.

    Returns:
        The title, or an empty string when hidden.
    """
    if args.no_title:
        return ""
    default = "Operational domain sketch" if args.sketch else "Operational domain"
    return cast("str", args.title or default)


def matplotlib_figure(domain: operational_domain, args: argparse.Namespace, *, svg: bool = False) -> Figure:
    """Build a static 2D or 3D sample plot without pyplot's global figure state.

    Args:
        domain: The computed samples and ordered axes.
        args: Plot appearance options.
        svg: Rasterize the sample layers of dense SVG plots for faster viewing.

    Returns:
        A figure ready for PNG, SVG, or PDF export.
    """
    from matplotlib import patheffects  # ruff: ignore[import-outside-top-level] -- optional backend
    from matplotlib.collections import PathCollection  # ruff: ignore[import-outside-top-level] -- optional backend
    from matplotlib.figure import Figure  # ruff: ignore[import-outside-top-level] -- optional backend
    from matplotlib.legend_handler import HandlerPathCollection  # ruff: ignore[import-outside-top-level] -- optional backend

    dimensions = domain.get_number_of_dimensions()
    dpi = args.dpi or (DEFAULT_SVG_DPI if svg else DEFAULT_STATIC_DPI)
    figure = Figure(figsize=(args.width, args.height), dpi=dpi, layout="constrained")
    if dimensions == DIMENSIONS_3D:
        axis = figure.add_subplot(projection="3d", computed_zorder=False)
        if args.azimuth is not None:
            axis.view_init(azim=args.azimuth % 360)
    else:
        axis = figure.add_subplot()
    series, annotation = getattr(args, "plot_samples", None) or plot_samples(domain, args)
    rasterize = svg and sum(len(points) for _, _, _, points in series) > SVG_VECTOR_SAMPLE_LIMIT
    for rank, (label, color, size, points) in enumerate(series):
        shades = (
            _coordinate_colors(points)
            if dimensions == DIMENSIONS_3D and args.operational_color is None and len(points)
            else color
        )
        axis.scatter(
            *points.T, color=shades, s=size**2, linewidths=0, label=label, zorder=2 - rank, rasterized=rasterize
        )
    metric = ""
    if target := args.target:
        nearest = _plot_target(domain, args)
        metric = _target_metric_text(domain, nearest)
        if nearest is not None:
            failure = nearest.point.get_parameters()
            axis.plot(
                *zip(target, failure, strict=True),
                color=TARGET_COLOR,
                linewidth=1.1,
                marker="o",
                markersize=3.5,
                markevery=[1],
                path_effects=[patheffects.withStroke(linewidth=2.8, foreground=TARGET_OUTLINE)],
                zorder=5,
            )
        axis.plot(
            *([value] for value in target),
            color=TARGET_COLOR,
            marker="+",
            markersize=9,
            markeredgewidth=1.2,
            linestyle="none",
            path_effects=[patheffects.withStroke(linewidth=3, foreground=TARGET_OUTLINE)],
            label="Target",
            zorder=6,
        )
    for text, y, anchor in ((annotation, 0.98, "top"), (metric, 0.02, "bottom")):
        if text:
            axis.annotate(
                text,
                (0.02, y),
                xycoords="axes fraction",
                ha="left",
                va=anchor,
                zorder=7,
                bbox={"facecolor": "white", "edgecolor": "none", "alpha": 0.85},
            )
    for index, name in enumerate(("x", "y", "z")[:dimensions]):
        getattr(axis, f"set_{name}label")(LABELS[domain.get_dimension(index)][0])
        low, high, step = (getattr(args, f"{name}_{key}") for key in ("min", "max", "step"))
        getattr(axis, f"set_{name}lim")(low - step / 2, high + step / 2)
    axis.set_title(_title(args))
    axis.grid(visible=True, color="#E2E8F0", linestyle="--", alpha=0.7)
    if not args.no_legend:
        axis.legend(loc="upper right", handler_map={PathCollection: HandlerPathCollection(sizes=[6**2])})
    return figure


def plotly_figure(domain: operational_domain, args: argparse.Namespace) -> PlotlyFigure:
    """Build an interactive 2D or 3D sample plot.

    Args:
        domain: The computed samples and ordered axes.
        args: Plot appearance options.

    Returns:
        A figure with parameter and status hover information and standard Plotly controls.
    """
    import plotly.graph_objects as go  # ruff: ignore[import-outside-top-level] -- optional backend

    dimensions = domain.get_number_of_dimensions()
    labels = [HTML_LABELS[domain.get_dimension(index)] for index in range(dimensions)]
    figure = go.Figure()
    series, annotation = getattr(args, "plot_samples", None) or plot_samples(domain, args)
    axis_names = ("x", "y", "z")[:dimensions]
    hover = "<br>".join(f"{label}: %{{{name}:.6g}}" for name, label in zip(axis_names, labels, strict=True))
    trace = go.Scatter3d if dimensions == DIMENSIONS_3D else go.Scatter
    for rank in reversed(range(len(series))):
        label, color, size, points = series[rank]
        coordinates = dict(zip(axis_names, points.T, strict=True))
        shades = (
            [
                f"#{red:02x}{green:02x}{blue:02x}"
                for red, green, blue in (_coordinate_colors(points) * 255).round().astype(int)
            ]
            if dimensions == DIMENSIONS_3D and args.operational_color is None and len(points)
            else color
        )
        figure.add_trace(
            trace(
                **coordinates,
                mode="markers",
                name=label,
                legendrank=rank,
                marker={"color": shades, "size": size, "line": {"width": 0}},
                hovertemplate=hover + "<extra>" + label + "</extra>",
            )
        )
    metric = ""
    if target := args.target:
        nearest = _plot_target(domain, args)
        metric = _target_metric_text(domain, nearest)
        if nearest is not None:
            failure = nearest.point.get_parameters()
            segment = dict(zip(axis_names, zip(target, failure, strict=True), strict=True))
            for color, width in ((TARGET_OUTLINE, 3.5), (TARGET_COLOR, 1.4)):
                figure.add_trace(
                    trace(
                        **segment,
                        mode="lines",
                        legendgroup="target",
                        showlegend=False,
                        hoverinfo="skip",
                        line={"color": color, "width": width},
                    )
                )
            figure.add_trace(
                trace(
                    **{name: [value] for name, value in zip(axis_names, failure, strict=True)},
                    mode="markers",
                    name="Nearest non-operational",
                    legendgroup="target",
                    showlegend=False,
                    marker={"color": TARGET_COLOR, "size": 6, "line": {"color": TARGET_OUTLINE, "width": 1.5}},
                    hovertemplate=f"<b>Nearest non-operational</b><br>{hover}<extra></extra>",
                )
            )
        figure.add_trace(
            trace(
                **{name: [value] for name, value in zip(axis_names, target, strict=True)},
                mode="markers",
                name="Target",
                legendgroup="target",
                marker={
                    "symbol": "cross",
                    "color": TARGET_COLOR,
                    "size": 9,
                    "line": {"color": TARGET_OUTLINE, "width": 1.5},
                },
                hovertemplate=f"<b>Target</b><br>{hover}<extra></extra>",
            )
        )
    for text, y, anchor in ((annotation, 0.98, "top"), (metric, 0.02, "bottom")):
        if text:
            figure.add_annotation(
                text=text,
                x=0.02,
                y=y,
                xref="paper",
                yref="paper",
                xanchor="left",
                yanchor=anchor,
                showarrow=False,
                bgcolor="rgba(255,255,255,0.85)",
            )
    axes = {
        f"{name}axis": {
            "title": labels[index],
            "range": [
                getattr(args, f"{name}_min") - getattr(args, f"{name}_step") / 2,
                getattr(args, f"{name}_max") + getattr(args, f"{name}_step") / 2,
            ],
        }
        for index, name in enumerate(axis_names)
    }
    figure.update_layout(
        title=_title(args),
        showlegend=not args.no_legend,
        legend={"itemsizing": "constant"},
        template="none",
        paper_bgcolor="white",
        plot_bgcolor="white",
        width=max(10, round(args.width * 96)),
        height=max(10, round(args.height * 96)),
        **({"scene": {**axes, "dragmode": "orbit"}} if dimensions == DIMENSIONS_3D else axes),
    )
    if dimensions == DIMENSIONS_3D and args.azimuth is not None:
        angle = radians(args.azimuth % 360)
        radius = 1.25 * sqrt(2)
        figure.update_scenes(camera_eye={"x": radius * cos(angle), "y": radius * sin(angle)})
    return figure


def _compressed_payload(text: str) -> str:
    """Compress text for embedding in an HTML file.

    Returns:
        The gzip-compressed UTF-8 bytes encoded as base64.
    """
    return base64.b64encode(gzip.compress(text.encode("utf-8"), compresslevel=6, mtime=0)).decode("ascii")


@cache
def _compressed_plotly() -> str:
    """Compress Plotly once, even when exporting several plots.

    Returns:
        The compressed, base64-encoded JavaScript bundle.
    """
    from plotly.offline import get_plotlyjs  # ruff: ignore[import-outside-top-level] -- optional backend

    return _compressed_payload(get_plotlyjs())


def _write_html(figure: PlotlyFigure, path: Path) -> None:
    """Write a self-contained HTML plot with compressed JavaScript and figure data."""
    # Keep data in inert script elements. Only the installed Plotly bundle is executed.
    path.write_text(
        f"""<!doctype html>
<html lang="en">
<head><meta charset="utf-8"><title>Operational domain</title></head>
<body>
<div id="domain">Loading operational domain…</div>
<script id="plotly-bundle" type="application/octet-stream">{_compressed_plotly()}</script>
<script id="plot-data" type="application/octet-stream">{_compressed_payload(figure.to_json())}</script>
<script>
const domain = document.getElementById("domain");
async function unpack(id) {{
    const bytes = Uint8Array.from(atob(document.getElementById(id).textContent), char => char.charCodeAt(0));
    const stream = new Blob([bytes]).stream().pipeThrough(new DecompressionStream("gzip"));
    return new Response(stream).text();
}}
async function draw() {{
    const [bundle, json] = await Promise.all([unpack("plotly-bundle"), unpack("plot-data")]);
    const script = document.createElement("script");
    script.textContent = bundle;
    document.head.appendChild(script);
    const {{data, layout}} = JSON.parse(json);
    domain.textContent = "";
    await Plotly.newPlot(domain, data, layout, {{responsive: true}});
}}
draw().catch(() => {{
    domain.textContent = "Could not render the operational domain. Try a current browser.";
}});
</script>
<noscript>Enable JavaScript to view the operational domain.</noscript>
</body>
</html>
""",
        encoding="utf-8",
    )


def write_plot(domain: operational_domain, path: Path, args: argparse.Namespace) -> None:
    """Write a plot atomically.

    Args:
        domain: The computed domain.
        path: PNG, SVG, PDF, or HTML destination.
        args: Appearance options.
    """
    suffix = path.suffix[1:].lower()
    with atomic_output(path) as temporary:
        if suffix == "html":
            _write_html(plotly_figure(domain, args), temporary)
            return

        from matplotlib import rc_context  # ruff: ignore[import-outside-top-level] -- optional backend

        # SVG text avoids the font glyph path references that some Qt viewers truncate.
        with rc_context({"svg.fonttype": "none"} if suffix == "svg" else None):
            figure = matplotlib_figure(domain, args, svg=suffix == "svg")
            try:
                figure.savefig(temporary, format=suffix, dpi=figure.dpi)
            finally:
                figure.clear()
