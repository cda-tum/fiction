# Copyright (c) 2018 - 2023 Marcel Walter
# Copyright (c) 2023 - present Chair for Design Automation, Technical University of Munich
# All rights reserved.
#
# SPDX-License-Identifier: MIT
#
# Licensed under the MIT License

"""Static and interactive operational domain plots."""

from __future__ import annotations

import base64
import gzip
import importlib
import json
import re
from io import BytesIO
from typing import TYPE_CHECKING
from unittest.mock import patch

import pytest

from mnt.fiction.cli.errors import CommandError
from mnt.fiction.cli.opdom import normalize_options
from mnt.fiction.cli.registry import REGISTRY
from mnt.pyfiction.sidb.simulation.logic import operational_domain, operational_status, parameter_point, sweep_parameter

if TYPE_CHECKING:
    import argparse
    from collections.abc import Callable
    from pathlib import Path

    from .conftest import Shell


np = pytest.importorskip("numpy")
PathCollection = pytest.importorskip("matplotlib.collections").PathCollection
Axes3D = pytest.importorskip("mpl_toolkits.mplot3d").Axes3D
pytest.importorskip("plotly")


@pytest.fixture(params=[2, 3])
def domain(request: pytest.FixtureRequest) -> operational_domain:
    """Two classified points in a domain whose axis order differs from the defaults.

    Returns:
        The sample domain.
    """
    dimensions = [sweep_parameter.LAMBDA_TF, sweep_parameter.EPSILON_R, sweep_parameter.MU_MINUS][: request.param]
    result = operational_domain(dimensions)
    result[parameter_point([5.0, 5.6, -0.32][: request.param])] = operational_status.OPERATIONAL
    result[parameter_point([5.1, 5.7, -0.3][: request.param])] = operational_status.NON_OPERATIONAL
    return result


def options(*flags: str) -> argparse.Namespace:
    """Parse plot options through the public shell command.

    Args:
        flags: Extra command arguments.

    Returns:
        Parsed options.
    """
    return normalize_options(REGISTRY["opdom"].parser.parse_args(["domain.csv", "--plot", "domain.png", *flags]))


def test_static_sample_coordinates_and_axes(domain: operational_domain) -> None:
    """Static plots preserve point coordinates and selected axis order."""
    plotting = importlib.import_module("mnt.fiction.cli.opdom_plotting")
    figure = plotting.matplotlib_figure(domain, options())
    axis = figure.axes[0]
    assert "lambda" in axis.get_xlabel().lower()
    assert "epsilon" in axis.get_ylabel().lower()
    assert not axis.texts
    legend = axis.get_legend()
    assert legend is not None
    labels = [text.get_text() for text in legend.get_texts()]
    if domain.get_number_of_dimensions() == 2:
        assert labels == ["Operational", "Non-operational"]
        assert len(axis.collections) == 2
        assert np.asarray(axis.collections[0].get_offsets()).tolist() == [[5.0, 5.6]]
        assert np.asarray(axis.collections[1].get_offsets()).tolist() == [[5.1, 5.7]]
    else:
        assert labels == ["Operational"]
        assert len(axis.collections) == 1
        assert isinstance(axis, Axes3D)
        assert "mu" in axis.get_zlabel().lower()


def test_sample_layer_order_and_step_sizes(domain: operational_domain) -> None:
    """Both renderers size markers from the sweep steps and layer positives above negatives in 2D."""
    plotting = importlib.import_module("mnt.fiction.cli.opdom_plotting")
    dimensions = domain.get_number_of_dimensions()
    args = options()
    expected_labels = ["Non-operational", "Operational"] if dimensions == 2 else ["Operational"]

    def sizes(samples: operational_domain) -> list[float]:
        """Return the HTML diameters after checking their static counterparts and draw order."""
        figure = plotting.matplotlib_figure(samples, args)
        axis = figure.axes[0]
        if dimensions == 3:
            assert isinstance(axis, Axes3D)
            assert not axis.computed_zorder
        layers = sorted(axis.collections, key=lambda layer: layer.get_zorder())
        legend = axis.get_legend()
        assert legend is not None
        assert len(legend.legend_handles) == len(expected_labels)
        for handle in legend.legend_handles:
            assert isinstance(handle, PathCollection)
            assert handle.get_sizes().tolist() == [6**2]
        interactive = plotting.plotly_figure(samples, args)
        assert interactive.layout.legend.itemsizing == "constant"
        traces = interactive.data
        assert [layer.get_label() for layer in layers] == expected_labels
        assert [trace.name for trace in traces] == expected_labels
        diameters: list[float] = []
        for layer, trace in zip(layers, traces, strict=True):
            diameter = trace.marker.size
            assert isinstance(diameter, (int, float))
            assert isinstance(layer, PathCollection)
            assert layer.get_sizes()[0] == pytest.approx(diameter**2)
            diameters.append(diameter)
        return diameters

    baseline = sizes(domain)
    assert baseline == pytest.approx([2, 4] if dimensions == 2 else [4])
    args.x_step /= 2
    fine = sizes(domain)
    assert all(f < b for f, b in zip(fine, baseline, strict=True))
    args.x_max *= 2
    domain[parameter_point([5.2, 5.8, -0.28][:dimensions])] = operational_status.OPERATIONAL
    assert sizes(domain) == fine
    args.z_step /= 2
    if dimensions == 3:
        assert all(new < old for new, old in zip(sizes(domain), fine, strict=True))
    else:
        assert sizes(domain) == fine
    args.operational_size, args.non_operational_size = 7, 3
    assert sizes(domain) == ([3, 7] if dimensions == 2 else [7])


def test_interactive_samples_and_visibility(domain: operational_domain) -> None:
    """HTML plots omit hidden samples, label Sketch positives, and hide legends on request."""
    plotting = importlib.import_module("mnt.fiction.cli.opdom_plotting")
    figure = plotting.plotly_figure(
        domain,
        options(
            "--sketch",
            "--no-legend",
            "--no-non-operational",
            "--title",
            "Domain",
            "--operational-color",
            "#123456",
            "--operational-size",
            "6",
        ),
    )
    assert not figure.layout.annotations
    assert len(figure.data) == 1
    assert list(figure.data[0].x) == [5.0]
    assert list(figure.data[0].y) == [5.6]
    assert figure.data[0].name == "Potentially operational"
    assert figure.data[0].marker.color == "#123456"
    assert figure.data[0].marker.size == 6
    assert figure.layout.showlegend is False
    assert figure.layout.title.text == "Domain"
    xaxis, yaxis = figure.layout.xaxis, figure.layout.yaxis
    if domain.get_number_of_dimensions() == 3:
        assert list(figure.data[0].z) == [-0.32]
        assert figure.data[0].type == "scatter3d"
        xaxis, yaxis = figure.layout.scene.xaxis, figure.layout.scene.yaxis
        assert figure.layout.scene.zaxis.title.text == "μ<sup>\N{MINUS SIGN}</sup> [eV]"
    assert xaxis.title.text == "λ<sub>TF</sub> [nm]"
    assert yaxis.title.text == "ε<sub>r</sub>"


def test_static_visibility_and_size(domain: operational_domain) -> None:
    """Static plots honor the same visibility and figure controls as HTML."""
    plotting = importlib.import_module("mnt.fiction.cli.opdom_plotting")
    figure = plotting.matplotlib_figure(
        domain,
        options("--no-legend", "--no-non-operational", "--no-title", "--width", "8", "--height", "4", "--dpi", "150"),
    )
    assert len(figure.axes[0].collections) == 1
    assert figure.axes[0].get_legend() is None
    assert not figure.axes[0].get_title()
    assert figure.get_size_inches().tolist() == [8, 4]
    assert figure.dpi == 150


def test_3d_coordinate_shading() -> None:
    """3D plots use the Explorer's purple and red blend at the same coordinates."""
    plotting = importlib.import_module("mnt.fiction.cli.opdom_plotting")
    colors = importlib.import_module("matplotlib.colors")
    domain = operational_domain([sweep_parameter.EPSILON_R, sweep_parameter.LAMBDA_TF, sweep_parameter.MU_MINUS])
    expected = {(4, -0.3): "#801a99", (5, -0.3): "#ff1a99", (4, -0.4): "#000000", (5, -0.4): "#ff0000"}
    for y, z in expected:
        domain[parameter_point([5.6, y, z])] = operational_status.OPERATIONAL

    static = plotting.matplotlib_figure(domain, options())
    static.savefig(BytesIO(), format="png")
    (markers,) = static.axes[0].collections
    rgb = np.asarray(markers.get_facecolor())[:, :3]
    np.testing.assert_allclose(sorted(rgb.tolist()), sorted(list(colors.to_rgb(color)) for color in expected.values()))

    interactive = plotting.plotly_figure(domain, options())
    (trace,) = interactive.data
    assert dict(zip(zip(trace.y, trace.z, strict=True), trace.marker.color, strict=True)) == expected


@pytest.mark.parametrize(("unit", "value"), [("percent", "50.0%"), ("permille", "500.0‰")])
def test_sample_fraction_annotation(domain: operational_domain, unit: str, value: str) -> None:
    """Both plots use all sampled points even when failures, title, and legend are hidden."""
    plotting = importlib.import_module("mnt.fiction.cli.opdom_plotting")
    args = options("--sketch", "--no-legend", "--no-title", "--no-non-operational", "--operational-fraction", unit)
    static = plotting.matplotlib_figure(domain, args).axes[0]
    interactive = plotting.plotly_figure(domain, args)
    for annotation in (static.texts[0].get_text(), interactive.layout.annotations[0].text):
        assert annotation == f"η = {value}"


def test_empty_domain_fraction(domain: operational_domain) -> None:
    """An empty sample set has an undefined fraction."""
    plotting = importlib.import_module("mnt.fiction.cli.opdom_plotting")
    empty = operational_domain([domain.get_dimension(i) for i in range(domain.get_number_of_dimensions())])
    args = options("--operational-fraction", "percent")
    text = plotting.plotly_figure(empty, args).layout.annotations[0].text
    assert "no samples" in text.lower()
    assert "%" not in text


@pytest.mark.parametrize("has_failure", [True, False])
def test_target_and_nearest_failure(domain: operational_domain, *, has_failure: bool) -> None:
    """The plus locates the target and the connector identifies even a hidden failure."""
    plotting = importlib.import_module("mnt.fiction.cli.opdom_plotting")
    dimensions = domain.get_number_of_dimensions()
    args = options("--no-non-operational", "--operational-fraction", "percent")
    args.target = (5.0, 5.6, -0.32)[:dimensions]
    endpoint = (5.1, 5.7, -0.3)[:dimensions]
    if not has_failure:
        domain = operational_domain([domain.get_dimension(i) for i in range(dimensions)])
        domain[parameter_point(args.target)] = operational_status.OPERATIONAL

    static = plotting.matplotlib_figure(domain, args)
    static.savefig(BytesIO(), format="svg")
    axis = static.axes[0]
    (target,) = (line for line in axis.lines if line.get_marker() == "+")
    coordinates = getattr(target, "get_data_3d", target.get_data)()
    assert np.asarray(coordinates).T.tolist() == [list(args.target)]
    assert target.get_color() == plotting.TARGET_COLOR
    assert target.get_markeredgewidth() < 2
    connectors = [line for line in axis.lines if line is not target]
    assert len(connectors) == int(has_failure)
    if has_failure:
        line = connectors[0]
        coordinates = getattr(line, "get_data_3d", line.get_data)()
        assert np.asarray(coordinates).T.tolist() == [list(args.target), list(endpoint)]
        assert line.get_marker() == "o"
        assert line.get_color() == target.get_color()

    figure = plotting.plotly_figure(domain, args)
    (target_trace,) = (trace for trace in figure.data if trace.marker.symbol == "cross")
    axes = ("x", "y", "z")[:dimensions]
    assert [getattr(target_trace, name)[0] for name in axes] == list(args.target)
    assert target_trace.marker.color == plotting.TARGET_COLOR
    assert target_trace.marker.line.color == "white"
    assert target_trace.hovertemplate.startswith("<b>Target</b>")
    assert target_trace.hovertemplate.endswith("<extra></extra>")
    lines = [trace for trace in figure.data if "lines" in trace.mode]
    assert len(lines) == 2 * int(has_failure)
    if has_failure:
        for line in lines:
            assert [list(getattr(line, name)) for name in axes] == [
                [start, end] for start, end in zip(args.target, endpoint, strict=True)
            ]
            assert line.hoverinfo == "skip"
            assert line.showlegend is False
        assert [line.line.color for line in lines] == ["white", plotting.TARGET_COLOR]
        (failure_trace,) = (trace for trace in figure.data if trace.name == "Nearest non-operational")
        assert [getattr(failure_trace, name)[0] for name in axes] == list(endpoint)
        assert failure_trace.marker.color == target_trace.marker.color
        assert failure_trace.marker.line.color == target_trace.marker.line.color
        assert failure_trace.hovertemplate.startswith("<b>Nearest non-operational</b>")
        assert failure_trace.hovertemplate.endswith("<extra></extra>")
    legend = axis.get_legend()
    assert legend is not None
    assert [label.get_text() for label in legend.get_texts()] == ["Operational", "Target"]
    metric = "d unavailable (no non-operational samples)"
    if has_failure:
        metric = (
            "Δ = (+0.1 nm, +0.1)   d = 0.141421" if dimensions == 2 else "Δ = (+0.1 nm, +0.1, +0.02 eV)   d = 0.142829"
        )
    eta, measurement = axis.texts
    assert eta.get_position() == (0.02, 0.98)
    assert measurement.get_text() == metric
    assert measurement.get_position() == (0.02, 0.02)
    assert measurement.get_verticalalignment() == "bottom"
    top, bottom = figure.layout.annotations
    assert (top.x, top.y, top.xanchor, top.yanchor) == (0.02, 0.98, "left", "top")
    assert (bottom.x, bottom.y, bottom.xanchor, bottom.yanchor) == (0.02, 0.02, "left", "bottom")
    assert bottom.text == metric


def test_target_caption_without_fraction_or_legend(domain: operational_domain) -> None:
    """An exact failure has a zero distance in both figures even with all other annotations off."""
    plotting = importlib.import_module("mnt.fiction.cli.opdom_plotting")
    args = options("--no-legend", "--no-title")
    args.target = (5.1, 5.7, -0.3)[: domain.get_number_of_dimensions()]
    static = plotting.matplotlib_figure(domain, args)
    interactive = plotting.plotly_figure(domain, args)
    assert static.axes[0].get_legend() is None
    assert not interactive.layout.showlegend
    assert len(interactive.layout.annotations) == 1
    assert static.axes[0].texts[0].get_text() == interactive.layout.annotations[0].text
    assert static.axes[0].texts[0].get_text().endswith("d = 0")


def test_opdom_plot_files(xor_gate: Shell, tmp_path: Path) -> None:
    """One shell sweep exports every supported plot format."""
    png, svg, pdf, html = (tmp_path / f"domain.{suffix}" for suffix in ("png", "svg", "pdf", "html"))
    plots = " ".join(f'--plot "{path}"' for path in (png, svg, pdf, html))
    xor_gate.ok(f'opdom "{tmp_path / "domain.csv"}" {plots} --x-min 5.6 --x-max 5.6 --y-min 5 --y-max 5')

    assert png.read_bytes().startswith(b"\x89PNG")
    assert b"<svg" in svg.read_bytes()
    assert pdf.read_bytes().startswith(b"%PDF")
    html_data = html.read_bytes()
    assert b"Plotly.newPlot" in html_data
    assert b"<script src=" not in html_data


def test_z_bounds_export_three_dimensions(resource: Callable[[str], str], tmp_path: Path) -> None:
    """Z bounds alone enable the third axis in the dedicated command and both renderers."""
    main = importlib.import_module("mnt.fiction.opdom").main
    csv, png, svg, html = (tmp_path / f"domain.{suffix}" for suffix in ("csv", "png", "svg", "html"))
    assert (
        main([
            resource("hex_21_inputsdbp_xor_v1.sqd"),
            "--gate",
            "xor",
            "--x-min",
            "5.6",
            "--x-max",
            "5.7",
            "--y-min",
            "5",
            "--y-max",
            "5",
            "--z-min",
            "-0.32",
            "--z-max",
            "-0.31",
            "--z-step",
            "0.01",
            "--csv",
            str(csv),
            "--plot",
            str(png),
            "--plot",
            str(svg),
            "--plot",
            str(html),
        ])
        == 0
    )

    header, *samples = csv.read_text(encoding="utf-8").splitlines()
    assert header == "epsilon_r,lambda_tf,mu_minus,operational status"
    assert {sample.rsplit(",", 1)[-1] for sample in samples} == {"0", "1"}
    assert png.read_bytes().startswith(b"\x89PNG")
    svg_data = svg.read_text(encoding="utf-8")
    assert "μ" in svg_data
    assert "<text" in svg_data
    assert "Non-operational" not in svg_data
    assert 'href="#DejaVuSans-' not in svg_data
    html_data = html.read_text(encoding="utf-8")
    payload = re.search(r'id="plot-data" type="application/octet-stream">([^<]+)', html_data)
    assert payload is not None
    figure = json.loads(gzip.decompress(base64.b64decode(payload[1])))
    assert [trace["name"] for trace in figure["data"]] == ["Operational"]
    assert all(trace["type"] == "scatter3d" and "z" in trace for trace in figure["data"])
    assert figure["layout"]["scene"]["dragmode"] == "orbit"
    assert figure["layout"]["scene"]["zaxis"]["title"]["text"] == "μ<sup>\N{MINUS SIGN}</sup> [eV]"
    plotly = importlib.import_module("plotly.offline")
    assert html.stat().st_size < len(plotly.get_plotlyjs()) / 2


def test_dense_svg_embeds_samples(tmp_path: Path, monkeypatch: pytest.MonkeyPatch) -> None:
    """Dense SVGs rasterize only the markers and keep axes and labels as vectors."""
    plotting = importlib.import_module("mnt.fiction.cli.opdom_plotting")
    monkeypatch.setattr(plotting, "SVG_VECTOR_SAMPLE_LIMIT", 4)
    domain = operational_domain([sweep_parameter.EPSILON_R, sweep_parameter.LAMBDA_TF])
    for index in range(5):
        domain[parameter_point([5 + index / 10, 5])] = operational_status.OPERATIONAL
    args = options("--dpi", "72")
    path = tmp_path / "dense.svg"
    plotting.write_plot(domain, path, args)
    svg = path.read_text(encoding="utf-8")
    assert "<image" in svg
    assert "<text" in svg
    assert 'href="#DejaVuSans-' not in svg


def test_entry_points_share_results_and_compute_once(
    xor_gate: Shell, resource: Callable[[str], str], tmp_path: Path
) -> None:
    """CSV and several plots share one computation and agree with the shell."""
    command = importlib.import_module("mnt.fiction.cli.opdom")
    main = importlib.import_module("mnt.fiction.opdom").main
    sweep = ["--x-min", "5.6", "--x-max", "5.7", "--x-step", "0.1", "--y-min", "5", "--y-max", "5"]
    shell_csv = tmp_path / "shell.csv"
    xor_gate.ok(f'opdom "{shell_csv}" ' + " ".join(sweep))
    csv, png, html = (tmp_path / name for name in ("dedicated.csv", "domain.png", "domain.html"))
    with patch.object(command, "compute_domain", wraps=command.compute_domain) as compute:
        assert (
            main([
                resource("hex_21_inputsdbp_xor_v1.sqd"),
                "--gate",
                "xor",
                "--csv",
                str(csv),
                "--plot",
                str(png),
                "--plot",
                str(html),
                *sweep,
            ])
            == 0
        )
        assert compute.call_count == 1
    assert sorted(csv.read_text(encoding="utf-8").splitlines()) == sorted(
        shell_csv.read_text(encoding="utf-8").splitlines()
    )
    assert png.read_bytes().startswith(b"\x89PNG")
    assert b"Plotly.newPlot" in html.read_bytes()


def test_log_only_keeps_existing_plot(
    resource: Callable[[str], str],
    tmp_path: Path,
    monkeypatch: pytest.MonkeyPatch,
    capsys: pytest.CaptureFixture[str],
) -> None:
    """A preview with an explicit JSON log leaves existing plots alone."""
    main = importlib.import_module("mnt.fiction.opdom").main
    monkeypatch.chdir(tmp_path)
    plot = tmp_path / "hex_21_inputsdbp_xor_v1_opdom.png"
    plot.write_bytes(b"existing plot")
    log = tmp_path / "run.json"
    assert (
        main([
            resource("hex_21_inputsdbp_xor_v1.sqd"),
            "--gate",
            "xor",
            "--log",
            str(log),
            "--x-min",
            "5.6",
            "--x-max",
            "5.6",
            "--y-min",
            "5",
            "--y-max",
            "5",
        ])
        == 0
    )
    assert "Operational domain" in capsys.readouterr().out
    assert plot.read_bytes() == b"existing plot"
    assert log.is_file()


@pytest.mark.parametrize("failure", [OSError, CommandError])
def test_viewer_failure_preserves_exports(
    xor_gate: Shell, tmp_path: Path, monkeypatch: pytest.MonkeyPatch, failure: type[Exception]
) -> None:
    """Viewer failures retain every export and the computation statistics."""
    csv, png, html = (tmp_path / name for name in ("domain.csv", "domain.png", "domain.html"))
    xor_gate.session.log_path = tmp_path / "statistics.json"
    shown: list[Path] = []

    def viewer(path: Path) -> None:
        shown.append(path)
        msg = "viewer unavailable"
        raise failure(msg)

    monkeypatch.setattr("mnt.fiction.cli.opdom.open_viewer", viewer)
    xor_gate.ok(f'opdom "{csv}" --plot "{png}" --plot "{html}" --show --x-min 5.6 --x-max 5.6 --y-min 5 --y-max 5')
    assert csv.exists()
    assert png.read_bytes().startswith(b"\x89PNG")
    assert b"Plotly.newPlot" in html.read_bytes()
    assert "sampled points operational" in xor_gate.stdout
    assert "viewer unavailable" in xor_gate.stderr
    assert shown == [png, html]
    assert xor_gate.session.log[-1]["result"]["num_evaluated_parameter_combinations"] == 1


@pytest.mark.parametrize(
    "flags",
    [
        "--plot bad.txt",
        "--plot out.png --width 0",
        "--plot out.html --dpi 0",
        "--plot out.png --operational-color invalid",
        "--plot out.html --non-operational-color invalid",
        '--plot out.png --operational-color ""',
        '--plot out.png --non-operational-color ""',
        '--plot out.html --operational-color ""',
        '--plot out.html --non-operational-color ""',
    ],
)
def test_plot_preflight_errors(xor_gate: Shell, tmp_path: Path, flags: str) -> None:
    """Invalid plot options fail before writing the CSV or starting computation."""
    path = tmp_path / "domain.csv"
    xor_gate.fails(f'opdom "{path}" {flags} --x-min 5.6 --x-max 5.6 --y-min 5 --y-max 5')
    assert not path.exists()


@pytest.mark.parametrize("kind", ["directory", "missing_parent", "dangling_link"])
def test_invalid_plot_destinations(xor_gate: Shell, tmp_path: Path, kind: str) -> None:
    """Invalid destinations leave the computation's CSV unwritten."""
    plot = tmp_path / "invalid.png"
    if kind == "directory":
        plot.mkdir()
    elif kind == "missing_parent":
        plot = tmp_path / "missing" / "invalid.png"
    else:
        try:
            plot.symlink_to(tmp_path / "absent.png")
        except OSError as error:
            pytest.skip(f"symbolic links are unavailable: {error}")
    csv = tmp_path / "domain.csv"
    xor_gate.fails(f'opdom "{csv}" --plot "{plot}" ')
    assert not csv.exists()


def test_existing_plot_permissions(domain: operational_domain, tmp_path: Path) -> None:
    """Replacing a plot preserves its mode."""
    plotting = importlib.import_module("mnt.fiction.cli.opdom_plotting")
    path = tmp_path / "domain.png"
    path.write_bytes(b"old plot")
    mode = path.stat().st_mode
    plotting.write_plot(domain, path, options())
    assert path.read_bytes().startswith(b"\x89PNG")
    assert path.stat().st_mode == mode


@pytest.mark.parametrize("suffix", [".png", ".html"])
@pytest.mark.parametrize("status", [operational_status.OPERATIONAL, operational_status.NON_OPERATIONAL])
def test_plot_with_an_empty_status_series(
    domain: operational_domain, tmp_path: Path, suffix: str, status: operational_status
) -> None:
    """A domain without points of one status still plots in 2D and 3D."""
    plotting = importlib.import_module("mnt.fiction.cli.opdom_plotting")
    uniform = operational_domain([domain.get_dimension(index) for index in range(domain.get_number_of_dimensions())])
    for point in domain:
        uniform[point] = status
    path = tmp_path / f"domain{suffix}"
    plotting.write_plot(uniform, path, options())
    assert path.stat().st_size > 0
