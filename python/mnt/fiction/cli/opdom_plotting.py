# Copyright (c) 2018 - 2023 Marcel Walter
# Copyright (c) 2023 - present Chair for Design Automation, Technical University of Munich
# All rights reserved.
#
# SPDX-License-Identifier: MIT
#
# Licensed under the MIT License

"""Optional static and interactive plots of operational domain samples."""

from __future__ import annotations

from pathlib import Path
from statistics import geometric_mean
from typing import TYPE_CHECKING, cast

from mnt.fiction.cli.errors import CommandError
from mnt.fiction.cli.output import atomic_output
from mnt.fiction.cli.parsing import positive_float, positive_int
from mnt.fiction.cli.simulation import DEFAULT_SWEEP_STEPS
from mnt.pyfiction.sidb.simulation.logic import parameter_point, sweep_parameter

if TYPE_CHECKING:
    import argparse

    import numpy as np
    from matplotlib.figure import Figure
    from numpy.typing import NDArray
    from plotly.graph_objects import Figure as PlotlyFigure

    from mnt.fiction.cli.parsing import Parser
    from mnt.pyfiction.sidb.simulation.logic import nearest_non_operational_sample, operational_domain

LABELS = {
    sweep_parameter.EPSILON_R: (r"$\epsilon_r$", "epsilon_r", ""),
    sweep_parameter.LAMBDA_TF: (r"$\lambda_{\mathrm{TF}}$ [nm]", "lambda_tf [nm]", " nm"),
    sweep_parameter.MU_MINUS: (r"$\mu^{-}$ [eV]", "mu_minus [eV]", " eV"),
}
"""Matplotlib and plain-text axis labels, and the unit suffix for a displacement."""

DIMENSIONS_3D = 3
"""Number of axes for a three-dimensional plot."""


TARGET_COLOR = "#1D4ED8"
"""Color shared by the target cross and its connector in both backends."""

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
    plot.add_argument("--no-non-operational", action="store_true", help="hide non-operational samples in plots")
    plot.add_argument(
        "--operational-fraction",
        choices=("off", "percent", "permille"),
        default="off",
        help="show the operational fraction of sampled points (potentially operational for Sketch)",
    )
    title = plot.add_mutually_exclusive_group()
    title.add_argument("--no-title", action="store_true", help="hide plot titles")
    title.add_argument("--title", help="custom plot title")
    plot.add_argument("--operational-color", help="operational marker color; purple, or yellow for Sketch")
    plot.add_argument("--non-operational-color", default="#BFBFBF", help="non-operational marker color")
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
    plot.add_argument("--dpi", type=positive_int, default=300, help="static-image resolution")


def validate_outputs(args: argparse.Namespace, *, log_path: Path | None = None) -> None:
    """Validate destinations, dependencies, and colors before computation.

    Args:
        args: CSV and plot paths and appearance options.
        log_path: An optional statistics log destination.

    Raises:
        CommandError: An output or plotting option is invalid or a dependency is missing.
        ModuleNotFoundError: An installed plotting package lacks an internal dependency.
    """
    if args.show and not args.plot:
        msg = "--show requires a --plot output"
        raise CommandError(msg)
    seen: list[Path] = []
    paths = ([args.file] if args.file is not None else []) + args.plot + ([log_path] if log_path is not None else [])
    for path in paths:
        _validate_path(path, regular_file=path != log_path)
        if any(_same_destination(path, other) for other in seen):
            msg = "output paths must be distinct"
            raise CommandError(msg)
        if getattr(args, "input", None) is not None and _same_destination(path, args.input):
            msg = "an output path would overwrite the input SQD file"
            raise CommandError(msg)
        seen.append(path)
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


def _plot_samples(
    domain: operational_domain, args: argparse.Namespace
) -> tuple[list[tuple[str, str, float, NDArray[np.float64]]], str]:
    """Group returned samples by status without interpolating missing points.

    Args:
        domain: The computed domain.
        args: Status visibility and marker options.

    Returns:
        Visible series (label, color, diameter, coordinates) and an optional annotation for the full sample set.
    """
    colors = _colors(args)
    coordinates, operational = domain.to_numpy()
    label = "Potentially operational" if args.sketch else "Operational"
    positive_points = coordinates[operational]
    scale = _marker_scale(domain, args)
    result = [(label, colors[0], args.operational_size or 4 * scale, positive_points)]
    if not args.no_non_operational:
        result.append(("Non-operational", colors[1], args.non_operational_size or 2 * scale, coordinates[~operational]))
    annotation = ""
    if args.operational_fraction != "off":
        if len(operational):
            scale, unit = (100, "%") if args.operational_fraction == "percent" else (1000, "‰")
            share = scale * len(positive_points) / len(operational)
            annotation = f"η = {share:.1f}{unit}"
        else:
            annotation = "η undefined (no samples)"
    return result, annotation


def _plot_target(domain: operational_domain, args: argparse.Namespace) -> nearest_non_operational_sample | None:
    """Get the measurement for a target plot.

    Returns:
        The CLI's existing measurement or a native query result for a standalone figure.
    """
    if hasattr(args, "nearest_failure"):
        return cast("nearest_non_operational_sample | None", args.nearest_failure)
    return domain.nearest_non_operational(parameter_point(args.target))


def target_metric_text(
    domain: operational_domain, nearest: nearest_non_operational_sample | None, *, displacement_label: str = "Δ"
) -> str:
    """Format the signed displacement in sweep-axis order and its Euclidean norm.

    Args:
        domain: Supplies the sweep-axis order and units.
        nearest: The measured failure, if one was sampled.
        displacement_label: Label to print before the displacement vector.

    Returns:
        The measurement shared by the terminal and plot captions.
    """
    if nearest is None:
        return "d unavailable (no non-operational samples)"
    components = ", ".join(
        f"{value:+.6g}{LABELS[domain.get_dimension(i)][2]}" for i, value in enumerate(nearest.displacement)
    )
    return f"{displacement_label} = ({components})   d = {nearest.distance:.6g}"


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


def matplotlib_figure(domain: operational_domain, args: argparse.Namespace) -> Figure:
    """Build a static 2D or 3D sample plot without pyplot's global figure state.

    Args:
        domain: The computed samples and ordered axes.
        args: Plot appearance options.

    Returns:
        A figure ready for PNG, SVG, or PDF export.
    """
    from matplotlib import patheffects  # ruff: ignore[import-outside-top-level] -- optional backend
    from matplotlib.collections import PathCollection  # ruff: ignore[import-outside-top-level] -- optional backend
    from matplotlib.figure import Figure  # ruff: ignore[import-outside-top-level] -- optional backend
    from matplotlib.legend_handler import HandlerPathCollection  # ruff: ignore[import-outside-top-level] -- optional backend

    dimensions = domain.get_number_of_dimensions()
    figure = Figure(figsize=(args.width, args.height), dpi=args.dpi, layout="constrained")
    axis = (
        figure.add_subplot(projection="3d", computed_zorder=False)
        if dimensions == DIMENSIONS_3D
        else figure.add_subplot()
    )
    series, annotation = _plot_samples(domain, args)
    for rank, (label, color, size, points) in enumerate(series):
        axis.scatter(*points.T, color=color, s=size**2, linewidths=0, label=label, zorder=2 - rank)
    metric = ""
    if target := args.target:
        nearest = _plot_target(domain, args)
        metric = target_metric_text(domain, nearest)
        if nearest is not None:
            failure = nearest.point.get_parameters()
            axis.plot(
                *zip(target, failure, strict=True),
                color=TARGET_COLOR,
                linestyle="--",
                marker="o",
                markersize=4,
                markevery=[1],
                path_effects=[patheffects.withStroke(linewidth=3, foreground="white")],
                zorder=5,
            )
        axis.plot(
            *([value] for value in target),
            color=TARGET_COLOR,
            marker="+",
            markersize=12,
            markeredgewidth=2,
            linestyle="none",
            path_effects=[patheffects.withStroke(linewidth=4, foreground="white")],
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
    labels = [LABELS[domain.get_dimension(index)][1] for index in range(dimensions)]
    figure = go.Figure()
    series, annotation = _plot_samples(domain, args)
    axis_names = ("x", "y", "z")[:dimensions]
    trace = go.Scatter3d if dimensions == DIMENSIONS_3D else go.Scatter
    for rank in reversed(range(len(series))):
        label, color, size, points = series[rank]
        coordinates = dict(zip(axis_names, points.T, strict=True))
        hover = "<br>".join(f"{labels[index]}: %{{{name}}}" for index, name in enumerate(coordinates))
        figure.add_trace(
            trace(
                **coordinates,
                mode="markers",
                name=label,
                legendrank=rank,
                marker={"color": color, "size": size, "line": {"width": 0}},
                hovertemplate=hover + "<extra>" + label + "</extra>",
            )
        )
    metric = ""
    if target := args.target:
        nearest = _plot_target(domain, args)
        metric = target_metric_text(domain, nearest)
        if nearest is not None:
            failure = nearest.point.get_parameters()
            figure.add_trace(
                trace(
                    **dict(zip(axis_names, zip(target, failure, strict=True), strict=True)),
                    mode="lines+markers",
                    name="Nearest non-operational",
                    legendgroup="target",
                    showlegend=False,
                    line={"color": TARGET_COLOR, "width": 3, "dash": "dash"},
                    marker={"color": TARGET_COLOR, "size": [0, 5]},
                )
            )
        figure.add_trace(
            trace(
                **{name: [value] for name, value in zip(axis_names, target, strict=True)},
                mode="markers",
                name="Target",
                legendgroup="target",
                marker={"symbol": "cross", "color": TARGET_COLOR, "size": 8, "line": {"color": "white", "width": 1}},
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
        **({"scene": axes} if dimensions == DIMENSIONS_3D else axes),
    )
    return figure


def write_plot(domain: operational_domain, path: Path, args: argparse.Namespace) -> None:
    """Write a plot atomically.

    Args:
        domain: The computed domain.
        path: PNG, SVG, PDF, or HTML destination.
        args: Appearance options.
    """
    with atomic_output(path) as temporary:
        if path.suffix.lower() == ".html":
            plotly_figure(domain, args).write_html(
                str(temporary), include_plotlyjs=True, full_html=True, auto_open=False
            )
        else:
            figure = matplotlib_figure(domain, args)
            try:
                figure.savefig(temporary, format=path.suffix[1:].lower(), dpi=args.dpi)
            finally:
                figure.clear()
