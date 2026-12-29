# Copyright (c) 2018 - 2023 Marcel Walter
# Copyright (c) 2023 - present Chair for Design Automation, Technical University of Munich
# All rights reserved.
#
# SPDX-License-Identifier: MIT
#
# Licensed under the MIT License

"""Operational domain orchestration through the dedicated CLI and shell."""

from __future__ import annotations

import base64
import builtins
import csv
import io
import json
import math
import os
import shutil
import subprocess
import sys
import sysconfig
import zlib
from pathlib import Path
from typing import TYPE_CHECKING
from unittest.mock import patch

import pytest
from rich.console import Console
from rich.text import Text

from mnt.fiction.cli import opdom as opdom_command
from mnt.fiction.cli.opdom_graphics import bitmap_sequence, graphics_protocol
from mnt.fiction.cli.registry import REGISTRY
from mnt.fiction.cli.stores import CellEntry
from mnt.fiction.opdom import main
from mnt.pyfiction.sidb import lattice_site, sidb_dot_tag, sidb_layout
from mnt.pyfiction.sidb.io import write_sqd_layout
from mnt.pyfiction.sidb.model import sidb_defect, sidb_defect_type

if TYPE_CHECKING:
    from collections.abc import Callable
    from typing import Any, Literal

    from .conftest import Shell

SMALL_SWEEP = [
    "--x-min",
    "5.6",
    "--x-max",
    "5.7",
    "--x-step",
    "0.1",
    "--y-min",
    "5",
    "--y-max",
    "5.1",
    "--y-step",
    "0.1",
]
"""A four-point grid for bounded integration tests."""


@pytest.mark.parametrize("quiet", [False, True])
def test_opdom_entry_point_csv(
    resource: Callable[[str], str], tmp_path: Path, capsys: pytest.CaptureFixture[str], *, quiet: bool
) -> None:
    """The dedicated command writes the same four-point domain as the shell."""
    csv = tmp_path / "domain.csv"
    log = tmp_path / "run.json"
    assert (
        main([
            resource("hex_21_inputsdbp_xor_v1.sqd"),
            "--gate",
            "xor",
            "--csv",
            str(csv),
            "--log",
            str(log),
            *(["--quiet"] if quiet else []),
            *SMALL_SWEEP,
        ])
        == 0
    )
    assert len(csv.read_text(encoding="utf-8").splitlines()) == 5
    result = json.loads(log.read_text(encoding="utf-8"))[0]["result"]
    assert result["num_evaluated_parameter_combinations"] == 4
    assert result["num_simulator_invocations"] > 0
    output = capsys.readouterr().out
    assert "3/4 sampled points operational (75.0%)" in output
    assert output.index("5.1 | ####") < output.index("5 | ##..") < output.index("3/4 sampled")
    assert ("wrote" in output) is not quiet


def test_opdom_help_groups(shell: Shell, capsys: pytest.CaptureFixture[str]) -> None:
    """Both entry points present computation settings before preview and file output."""
    assert main(["--help"]) == 0
    dedicated = capsys.readouterr().out
    for help_text, destinations in ((dedicated, ("--csv", "--log")), (shell.ok("opdom --help"), ("  file ",))):
        assert "uv tool install 'mnt-pyfiction[plot]'" in help_text
        reconstruction = help_text.split("\nreconstruction:\n", 1)[1].split("\n\n", 1)[0]
        assert "-s, --sketch" in reconstruction
        simulation, terminal = help_text.split("\nsimulation:\n", 1)[1].split("\nterminal output:\n", 1)
        assert "--engine" in simulation
        assert "--mu-minus" in simulation
        assert "(default: -0.32)" in simulation
        preview, files = terminal.split("\nfile output:\n", 1)
        assert "--preview" in preview
        file_options = files.split("\n\n", 1)[0]
        for option in ("--operational-only", "--plot", *destinations):
            assert option in file_options


def test_siqad_or_input_distance_hint(resource: Callable[[str], str], capsys: pytest.CaptureFixture[str]) -> None:
    """The diagnostic reports the active threshold and detects wires only once."""
    args = [resource("siqad_or_gate.sqd"), "--gate", "or", *SMALL_SWEEP]
    with patch.object(opdom_command, "detect_bdl_wires", wraps=opdom_command.detect_bdl_wires) as detect:
        assert main(args) == 1
        detect.assert_called_once()
    error = " ".join(capsys.readouterr().err.split())
    assert "expected 2, detected 1" in error
    assert "--bdl-wire-distance 2 nm" in error
    assert "--bdl-pair-min" in error
    assert "--bdl-pair-max" in error
    assert "1.5" not in error
    assert main([*args, "--bdl-wire-distance", "1.5"]) == 0


def test_input_count_error_with_custom_distance(xor_gate: Shell) -> None:
    """An incompatible specification reports the configured wire distance."""
    error = " ".join(xor_gate.fails("opdom --gate maj --bdl-wire-distance 2.1 " + " ".join(SMALL_SWEEP)).split())
    assert "expected 3, detected 2" in error
    assert "--bdl-wire-distance 2.1 nm" in error
    assert "--bdl-pair-min" in error
    assert "--bdl-pair-max" in error


def test_output_count_error(xor_gate: Shell) -> None:
    """Extra truth tables need an output-count diagnostic."""
    error = xor_gate.fails("opdom --table 0110 --table 0110 " + " ".join(SMALL_SWEEP))
    assert "expected 1 truth table per detected output (1 total), received 2" in error
    assert "--bdl-wire-distance" not in error


def test_output_pairs_must_form_distinct_wires(shell: Shell, tmp_path: Path) -> None:
    """Two output pairs on a single wire cannot represent two truth tables."""
    layout = sidb_layout()
    for x in (0, 2):
        layout.assign_sidb(lattice_site(x, 0, 0), sidb_dot_tag.INPUT)
    for x in (20, 22, 26, 28):
        layout.assign_sidb(lattice_site(x, 0, 0), sidb_dot_tag.OUTPUT)
    shell.session.cell_layouts.add(CellEntry(layout))
    path = tmp_path / "outputs.csv"
    error = shell.fails(f'opdom "{path}" --expression a --expression a ' + " ".join(SMALL_SWEEP))
    assert "2 output pairs" in error
    assert "--bdl-wire-distance" in error
    assert not path.exists()


def test_opdom_explicit_specification_overrides_active_table(xor_gate: Shell, tmp_path: Path) -> None:
    """Explicit specifications work inside the fiction shell too."""
    xor_gate.ok("tt -t 1000")
    path = tmp_path / "domain.csv"
    xor_gate.ok(f'opdom "{path}" --table 0110 ' + " ".join(SMALL_SWEEP))
    assert len(path.read_text(encoding="utf-8").splitlines()) == 5


def test_preview_without_export(
    xor_gate: Shell,
    resource: Callable[[str], str],
    tmp_path: Path,
    monkeypatch: pytest.MonkeyPatch,
    capsys: pytest.CaptureFixture[str],
) -> None:
    """Both routes display the same domain without creating an export."""
    monkeypatch.chdir(tmp_path)
    before = set(tmp_path.iterdir())
    # Both previews stop at the last sampled coordinate below the upper bound.
    sweep = "--x-min 5.6 --x-max 5.76 --x-step 0.1 --y-min 5 --y-max 5.1 --y-step 0.1"
    assert main([resource("hex_21_inputsdbp_xor_v1.sqd"), "--gate", "xor", *sweep.split()]) == 0
    standalone = capsys.readouterr().out
    xor_gate.ok(f"opdom {sweep}")
    for output in (standalone, xor_gate.output):
        assert "5.1 | ####" in output
        assert "5 | ##.." in output
        assert "epsilon_r (5.6 to 5.7)" in output
        assert "3/4 sampled points operational (75.0%)" in output
    assert set(tmp_path.iterdir()) == before


@pytest.mark.parametrize("color_system", ["standard", None])
def test_terminal_preview_uses_block_cells(xor_gate: Shell, color_system: Literal["standard"] | None) -> None:
    """Terminals show a heatmap whose classifications remain legible without color."""
    xor_gate.session.console = Console(
        file=xor_gate.buffer, width=40, force_terminal=True, color_system=color_system, no_color=False
    )
    xor_gate.session.quiet = True
    xor_gate.ok("opdom " + " ".join(SMALL_SWEEP))
    rendered = Text.from_ansi(xor_gate.stdout)
    assert "5.1 ┤ ████" in rendered.plain
    assert "5 ┤ ██░░" in rendered.plain
    assert "└────" in rendered.plain
    assert "█ operational" in rendered.plain
    assert "░ non-operational" in rendered.plain
    assert "3/4 sampled points operational" in rendered.plain
    assert max(map(len, rendered.plain.splitlines())) <= 40
    positive_style = rendered.get_style_at_offset(xor_gate.session.console, rendered.plain.index("█"))
    assert (positive_style.color is not None) == (color_system is not None)


def test_bitmap_transports_preserve_pixel_positions() -> None:
    """Decode Kitty RGB and check SIXEL's bit planes across the six-row boundary."""
    palette = (bytes.fromhex("202124"), bytes.fromhex("bfbfbf"), bytes.fromhex("a78bfa"))
    rows = [bytes([2, 1])] * 6 + [bytes([0, 2])]
    kitty = bitmap_sequence(rows, palette, "kitty")
    header, encoded = kitty.removeprefix("\x1b_G").removesuffix("\x1b\\").split(";")
    assert "s=2,v=7" in header
    assert zlib.decompress(base64.b64decode(encoded)) == b"".join(palette[p] for row in rows for p in row)
    sixel = bitmap_sequence(rows, palette, "sixel")
    assert '"1;1;2;7' in sixel
    assert sixel.endswith("#1?~$#2~?$-#0@?$#2?@$\x1b\\")


@pytest.mark.parametrize(
    ("term", "expected"), [("xterm-kitty", "kitty"), ("xterm-ghostty", "kitty"), ("xterm-256color", "text")]
)
def test_bitmap_detection_honors_the_output_stream(
    xor_gate: Shell,
    monkeypatch: pytest.MonkeyPatch,
    term: str,
    expected: str,
) -> None:
    """Terminal identity alone cannot send bitmap escapes to a pipe or multiplexer."""
    for name in ("TERM_PROGRAM", "TMUX", "STY", "KONSOLE_VERSION"):
        monkeypatch.delenv(name, raising=False)
    monkeypatch.setenv("TERM", term)
    console = Console(file=xor_gate.buffer, force_terminal=True, no_color=False)
    assert graphics_protocol(console, "kitty") == "text"
    monkeypatch.setattr(xor_gate.buffer, "isatty", lambda: True)
    assert graphics_protocol(console, "auto") == expected
    monkeypatch.setenv("TMUX", "session")
    assert graphics_protocol(console, "auto") == "text"


def test_inline_bitmap_matches_rectangular_sweep(xor_gate: Shell, monkeypatch: pytest.MonkeyPatch) -> None:
    """Different axis steps and a wide terminal still produce square device pixels at the sweep aspect."""
    for name in ("STY", "TMUX"):
        monkeypatch.delenv(name, raising=False)
    monkeypatch.setenv("TERM", "xterm-kitty")
    monkeypatch.setattr(xor_gate.buffer, "isatty", lambda: True)
    xor_gate.session.console = Console(file=xor_gate.buffer, width=80, height=13, force_terminal=True, no_color=False)
    xor_gate.session.quiet = True
    # Both axes have two points, but the swept x interval is twice as wide as y.
    xor_gate.ok("opdom --x-min 5.6 --x-max 5.8 --x-step .2 --y-min 5 --y-max 5.1 --y-step .1")
    packet = xor_gate.stdout.split("\x1b_G", 1)[1].split("\x1b\\", 1)[0]
    header, encoded = packet.split(";")
    assert "s=128,v=64" in header
    pixels = zlib.decompress(base64.b64decode(encoded))
    positive = bytes.fromhex("a78bfa")
    negative = bytes.fromhex("bfbfbf")
    assert pixels == (positive * 64 + negative * 64) * 64


def test_sparse_sketch_preview(xor_gate: Shell) -> None:
    """Unsampled locations and filter-only positives have distinct labels."""
    xor_gate.ok("opdom --sketch -r 1 " + " ".join(SMALL_SWEEP))
    assert "Operational domain sketch" in xor_gate.stdout
    assert sum(line.split("| ")[1].count("??") for line in xor_gate.stdout.splitlines() if "| " in line) == 3
    assert "? unsampled" in xor_gate.stdout
    assert "sampled points potentially operational" in xor_gate.stdout
    assert "1/4 grid points sampled" in xor_gate.stdout


def test_three_dimensional_sweep_prints_summary(xor_gate: Shell) -> None:
    """A 3D sweep reports the full domain without drawing a 2D slice."""
    xor_gate.ok("opdom -z mu_minus --z-min -0.32 --z-max -0.31 --z-step 0.01 " + " ".join(SMALL_SWEEP))
    assert "Operational domain (3D)" in xor_gate.stdout
    assert "4/8 sampled points operational (50.0%)" in xor_gate.stdout
    assert "Computed in" in xor_gate.stdout
    assert "Use --plot FILE for a 3D view." in xor_gate.stdout
    assert " | " not in xor_gate.stdout


def test_preview_fits_square_sweep(xor_gate: Shell) -> None:
    """A short terminal scales both axes together even when their sample counts differ."""
    xor_gate.session.console.height = 15
    xor_gate.ok("opdom --x-min 5 --x-max 6 --x-step .05 --y-min 5 --y-max 6 --y-step .1")
    rows = [line.partition("| ")[2] for line in xor_gate.stdout.splitlines() if "| " in line]
    assert len(rows) < 11
    assert len(rows[0]) == 2 * len(rows)
    assert "+" not in xor_gate.stdout


def test_export_progress_follows_domain(xor_gate: Shell, tmp_path: Path, monkeypatch: pytest.MonkeyPatch) -> None:
    """Each export identifies its own work after computation and before its receipt."""
    pytest.importorskip("matplotlib")
    monkeypatch.setenv("TERM", "xterm-256color")
    xor_gate.session.console = Console(file=xor_gate.buffer, width=120, force_terminal=True, color_system=None)
    monkeypatch.chdir(tmp_path)
    csv, png = Path("domain.csv"), Path("domain.png")
    xor_gate.ok(f'opdom "{csv}" --plot "{png}" ' + " ".join(SMALL_SWEEP))
    output = xor_gate.stdout
    assert output.index("Computing domain") < output.index("sampled points operational")
    assert output.index("sampled points operational") < output.index("Writing CSV")
    assert output.index("Writing CSV") < output.index(f"wrote {csv}")
    assert output.index("Writing PNG") < output.index(f"wrote {png}")


def test_shared_workflow_preserves_options(shell: Shell, wire_with_canvas: sidb_layout, tmp_path: Path) -> None:
    """Computation keeps the caller's requested options intact while reporting effective settings."""

    args = REGISTRY["opdom"].parser.parse_args([
        str(tmp_path / "domain.csv"),
        "--gate",
        "id",
        "--algorithm",
        "random_sampling",
        "--samples",
        "4",
        "--strategy",
        "filter_only",
        *SMALL_SWEEP,
    ])
    requested = vars(args).copy()
    result = opdom_command.run_domain(wire_with_canvas, shell.session, args)
    assert vars(args) == requested
    assert result["sketch"] is True
    assert result["grid_search"] is False


@pytest.mark.parametrize(
    "options",
    [
        "--threads 0",
        "--timeout-ms -1",
        "--timeout-ms 18446744073709551616",
        "--x-min 0",
        "--expression c",
        "--show",
        "--azimuth 45",
        "--bdl-pair-min 2 --bdl-pair-max 1",
        "--sketch --condition tolerate_kinks",
        "--sketch --strategy simulation_only",
        "--engine quicksim --base 3",
        "--table 01",
        "--table 0110 --table 0110",
    ],
)
def test_opdom_preflight_rejects_invalid_configuration(xor_gate: Shell, tmp_path: Path, options: str) -> None:
    """Invalid domain parameters and port mismatches create no output."""
    path = tmp_path / "domain.csv"
    xor_gate.fails(f'opdom "{path}" ' + " ".join(SMALL_SWEEP) + f" {options}")
    assert not path.exists()


@pytest.mark.parametrize("timeout", [10000, 2**32, 2**64 - 1])
def test_opdom_reports_native_parameters(xor_gate: Shell, tmp_path: Path, timeout: int) -> None:
    """Advanced options reach native parameters and are recorded in the log."""
    xor_gate.ok(
        f'opdom "{tmp_path / "domain.csv"}" --threads 1 --timeout-ms {timeout} '
        "--condition reject_kinks --strategy filter_then_simulation --input-encoding absence "
        "--bdl-pair-min 0.7 --bdl-pair-max 1.6 --bdl-wire-distance 2.1 " + " ".join(SMALL_SWEEP)
    )
    result = xor_gate.session.log[-1]["result"]
    assert result["threads"] == 1
    operational = result["operational_parameters"]
    assert operational["timeout"] == timeout
    assert operational["op_condition"] == "REJECT_KINKS"
    assert operational["strategy_to_analyze_operational_status"] == "FILTER_THEN_SIMULATION"
    inputs = operational["input_bdl_iterator_params"]
    assert inputs["input_bdl_config"] == "PERTURBER_ABSENCE_ENCODED"
    assert inputs["bdl_wire_params"]["threshold_bdl_interdistance"] == 2.1
    assert inputs["bdl_wire_params"]["bdl_pairs_params"]["minimum_distance"] == 0.7
    assert "sampled points operational" in xor_gate.output


@pytest.mark.parametrize("case", ["sketch_canvas", "charged_defect", "missing_ports"])
def test_layout_prerequisites(xor_gate: Shell, tmp_path: Path, case: str) -> None:
    """Unsupported layout features fail before producing an output."""
    layout = xor_gate.session.cell_layouts.current().layout
    assert isinstance(layout, sidb_layout)
    if case == "sketch_canvas":
        for site in layout.dots_with_tag(sidb_dot_tag.LOGIC):
            layout.assign_sidb(site, sidb_dot_tag.NORMAL)
        flags, message = "--sketch", "LOGIC dots"
    elif case == "charged_defect":
        layout.assign_defect(lattice_site(100, 100, 0), sidb_defect(sidb_defect_type.SI_VACANCY, -1))
        flags, message = "--engine quicksim", "charged defects"
    else:
        layout = sidb_layout()
        layout.assign_sidb(lattice_site(0, 0, 0), sidb_dot_tag.NORMAL)
        xor_gate.session.cell_layouts.add(CellEntry(layout))
        flags, message = "", "BDL input and output ports"
    path = tmp_path / "domain.csv"
    assert message in xor_gate.fails(f'opdom "{path}" {flags} ' + " ".join(SMALL_SWEEP))
    assert not path.exists()


def test_too_many_bdl_inputs(shell: Shell, wire_with_canvas: sidb_layout, tmp_path: Path) -> None:
    """Input counts beyond the native mask width fail before allocating truth tables."""
    layout = sidb_layout()
    for offset in range(0, 6400, 100):
        for site in wire_with_canvas.sidbs():
            layout.assign_sidb(lattice_site(site.x + offset, site.y, site.z), wire_with_canvas.get_dot_tag(site))
    shell.session.cell_layouts.add(CellEntry(layout))
    path = tmp_path / "domain.csv"
    assert "at most 63" in shell.fails(f'opdom "{path}" --gate id')
    assert not path.exists()


@pytest.mark.parametrize(
    "blocked_modules",
    [
        pytest.param("matplotlib,numpy,plotly", id="without-plot-extra"),
        pytest.param("prompt_toolkit,mnt.fiction.cli.commands,mnt.fiction.cli.session", id="without-shell"),
    ],
)
def test_dedicated_command_isolated_imports(
    resource: Callable[[str], str], tmp_path: Path, blocked_modules: str
) -> None:
    """Dedicated help and CSV exports work without the plotting extra or shell."""

    script = """
import importlib.abc
import sys

blocked = sys.argv[1].split(",")

class BlockImports(importlib.abc.MetaPathFinder):
    def find_spec(self, fullname, path, target=None):
        if any(fullname == module or fullname.startswith(module + ".") for module in blocked):
            raise ModuleNotFoundError(fullname)

sys.meta_path.insert(0, BlockImports())
from mnt.fiction.cli import main
assert main(["--help"]) == 0
assert main(["opdom", "--help"]) == 0
assert main(["opdom", *sys.argv[2:]]) == 0
assert not set(blocked).intersection(sys.modules)
"""
    csv = tmp_path / "domain.csv"
    result = subprocess.run(  # ruff: ignore[subprocess-without-shell-equals-true] -- isolated import boundary
        [
            sys.executable,
            "-c",
            script,
            blocked_modules,
            resource("hex_21_inputsdbp_xor_v1.sqd"),
            "--gate",
            "xor",
            "--csv",
            str(csv),
            *SMALL_SWEEP,
        ],
        capture_output=True,
        text=True,
        check=False,
    )
    assert result.returncode == 0, result.stderr
    assert len(csv.read_text(encoding="utf-8").splitlines()) == 5


def run_wire_domain(
    shell: Shell, layout: sidb_layout, csv_path: Path, flags: list[str], entry_point: str
) -> dict[str, Any]:
    """Run a wire sweep through the selected entry point and return its logged result.

    Returns:
        The statistics and options recorded in the run log.
    """
    if entry_point == "shell":
        shell.session.cell_layouts.add(CellEntry(layout))
        shell.ok(f'opdom "{csv_path}" ' + " ".join(flags))
        return shell.session.log[-1]["result"]

    source, log = csv_path.with_suffix(".sqd"), csv_path.with_suffix(".json")
    write_sqd_layout(layout, str(source))
    assert main([str(source), "--csv", str(csv_path), "--log", str(log), *flags]) == 0
    return json.loads(log.read_text(encoding="utf-8"))[0]["result"]


@pytest.mark.parametrize(
    ("method", "dimensions", "entry_point"),
    [
        pytest.param("--grid-search", 2, "shell", id="legacy-grid-2d-shell"),
        pytest.param("--algorithm grid_search", 3, "standalone", id="named-grid-3d-standalone"),
        pytest.param("--random-sampling 4", 2, "standalone", id="legacy-random-2d-standalone"),
        pytest.param("--algorithm random_sampling --samples 4", 3, "shell", id="named-random-3d-shell"),
        pytest.param("--flood-fill 4", 3, "shell", id="legacy-flood-3d-shell"),
        pytest.param("--algorithm flood_fill --samples 4", 2, "standalone", id="named-flood-2d-standalone"),
        pytest.param("--contour-tracing 4", 3, "standalone", id="legacy-contour-3d-standalone"),
        pytest.param("--algorithm contour_tracing --samples 4", 2, "shell", id="named-contour-2d-shell"),
    ],
)
def test_methods_and_sketch(
    shell: Shell, wire_with_canvas: sidb_layout, tmp_path: Path, method: str, dimensions: int, entry_point: str
) -> None:
    """Cover both spellings and sweep dimensions for each Sketch reconstruction method."""

    path = tmp_path / "sketch.csv"
    z = "--z-sweep mu_minus --z-min -0.32 --z-max -0.32" if dimensions == 3 else ""
    flags = ["--gate", "id", "--sketch", *method.split(), *z.split(), *SMALL_SWEEP]
    result = run_wire_domain(shell, wire_with_canvas, path, flags, entry_point)
    assert result["num_evaluated_parameter_combinations"] > 0
    assert result["num_simulator_invocations"] == 0
    assert len(path.read_text(encoding="utf-8").splitlines()[0].split(",")) == dimensions + 1


def test_multi_output_expressions_with_unused_inputs(
    shell: Shell, wire_with_canvas: sidb_layout, tmp_path: Path
) -> None:
    """Expressions for separate outputs share the detected input width."""

    layout = sidb_layout()
    for offset in (0, 100):
        for site in wire_with_canvas.sidbs():
            layout.assign_sidb(lattice_site(site.x + offset, site.y, site.z), wire_with_canvas.get_dot_tag(site))
    shell.session.cell_layouts.add(CellEntry(layout))
    path = tmp_path / "multi.csv"
    shell.ok(f'opdom "{path}" --expression a --expression b --x-min 5.6 --x-max 5.6 --y-min 5 --y-max 5 --threads 1')
    assert len(path.read_text(encoding="utf-8").splitlines()) == 2
    assert shell.session.log[-1]["result"]["num_simulator_invocations"] > 0


@pytest.mark.parametrize("options", [["--timeout-ms", "0"], ["--engine", "clustercomplete", "--timeout-ms", "10"]])
def test_timeout_failures(resource: Callable[[str], str], tmp_path: Path, options: list[str]) -> None:
    """Expired or unsupported deadlines report failure without writing a partial domain."""
    csv = tmp_path / "domain.csv"
    assert (
        main([resource("hex_21_inputsdbp_xor_v1.sqd"), "--gate", "xor", "--csv", str(csv), *options, *SMALL_SWEEP]) != 0
    )
    assert not csv.exists()


@pytest.mark.parametrize("dependency", ["plotly", "numpy"])
def test_missing_plot_dependency_is_reported_before_computation(
    xor_gate: Shell, tmp_path: Path, monkeypatch: pytest.MonkeyPatch, dependency: str
) -> None:
    """Unavailable plotting packages do not leave an expensive computation's CSV behind."""

    original_import = builtins.__import__

    def without_dependency(name: str, *args: Any, **kwargs: Any) -> object:
        if name.startswith(dependency):
            raise ModuleNotFoundError(name, name=dependency)
        return original_import(name, *args, **kwargs)

    monkeypatch.setattr(builtins, "__import__", without_dependency)
    csv = tmp_path / "domain.csv"
    assert "uv tool install 'mnt-pyfiction[plot]'" in xor_gate.fails(
        f'opdom "{csv}" --plot "{tmp_path / "plot.html"}" ' + " ".join(SMALL_SWEEP)
    )
    assert not csv.exists()


@pytest.mark.parametrize("missing_module", [None, "numpy._core"])
def test_broken_plot_dependency_preserves_error(
    xor_gate: Shell, tmp_path: Path, monkeypatch: pytest.MonkeyPatch, missing_module: str | None
) -> None:
    """A broken backend retains its diagnostic rather than suggesting an absent extra."""
    original_import = builtins.__import__

    def broken_numpy(name: str, *args: Any, **kwargs: Any) -> object:
        if name == "numpy":
            msg = "broken NumPy installation"
            if missing_module is not None:
                raise ModuleNotFoundError(msg, name=missing_module)
            raise ImportError(msg)
        return original_import(name, *args, **kwargs)

    monkeypatch.setattr(builtins, "__import__", broken_numpy)
    csv = tmp_path / "domain.csv"
    error = xor_gate.fails(f'opdom "{csv}" --plot "{tmp_path / "plot.png"}" ' + " ".join(SMALL_SWEEP))
    assert "broken NumPy installation" in error
    assert "mnt-pyfiction[plot]" not in error
    assert not csv.exists()


def test_shell_quiet_keeps_domain_statistics(xor_gate: Shell, tmp_path: Path) -> None:
    """Quiet mode keeps the requested statistics and suppresses write notices."""
    xor_gate.session.quiet = True
    xor_gate.ok(f'opdom "{tmp_path / "domain.csv"}" ' + " ".join(SMALL_SWEEP))
    assert "sampled points operational" in xor_gate.output
    assert "wrote" not in xor_gate.output


def test_installed_console_command(resource: Callable[[str], str], tmp_path: Path) -> None:
    """The wheel's installed console command runs a real computation."""

    executable = shutil.which("fiction", path=sysconfig.get_path("scripts"))
    assert executable is not None
    for command in ([executable, "opdom"], [sys.executable, "-m", "mnt.fiction.opdom"]):
        help_result = subprocess.run(  # ruff: ignore[subprocess-without-shell-equals-true] -- test executables run without a shell
            [*command, "--help"], capture_output=True, text=True, check=False
        )
        assert help_result.returncode == 0, help_result.stderr
        assert "--plot" in help_result.stdout
    csv = tmp_path / "installed.csv"
    result = subprocess.run(  # ruff: ignore[subprocess-without-shell-equals-true] -- test executables run without a shell
        [
            executable,
            "opdom",
            resource("hex_21_inputsdbp_xor_v1.sqd"),
            "--gate",
            "xor",
            "--csv",
            str(csv),
            *SMALL_SWEEP,
        ],
        capture_output=True,
        text=True,
        check=False,
    )
    assert result.returncode == 0, result.stderr
    assert "3/4 sampled points operational" in result.stdout
    assert len(csv.read_text(encoding="utf-8").splitlines()) == 5


@pytest.mark.parametrize(
    ("output_flag", "alias_suffix"),
    [
        pytest.param("--csv", None, id="csv"),
        pytest.param("--plot", ".png", id="plot-hard-link"),
        pytest.param("--log", None, id="log"),
        pytest.param("--log", ".json", id="log-hard-link"),
    ],
)
def test_input_is_not_an_output(
    resource: Callable[[str], str],
    tmp_path: Path,
    capsys: pytest.CaptureFixture[str],
    output_flag: str,
    alias_suffix: str | None,
) -> None:
    """A colliding output or log path cannot overwrite the input SQD file."""
    path = tmp_path / "input.sqd"
    source = Path(resource("hex_21_inputsdbp_xor_v1.sqd")).read_bytes()
    path.write_bytes(source)
    target = path
    if alias_suffix is not None:
        target = tmp_path / f"alias{alias_suffix}"
        target.hardlink_to(path)
    csv = tmp_path / "domain.csv"
    outputs = ["--csv", str(csv)] if output_flag == "--log" else []

    assert main([str(path), "--gate", "xor", output_flag, str(target), *outputs, *SMALL_SWEEP]) != 0
    assert "would overwrite the input SQD file" in capsys.readouterr().err
    assert target.samefile(path)
    assert path.read_bytes() == source
    assert not csv.exists()


def test_shell_log_is_not_a_plot(xor_gate: Shell, tmp_path: Path) -> None:
    """The shell rejects plots that would be replaced by its statistics log."""
    plot = tmp_path / "domain.html"
    plot.write_text("existing plot")
    xor_gate.session.log_path = plot
    csv = tmp_path / "domain.csv"
    assert "distinct" in xor_gate.fails(f'opdom "{csv}" --plot "{plot}" ' + " ".join(SMALL_SWEEP))
    xor_gate.session.close()
    assert not csv.exists()
    assert plot.read_text() == "existing plot"


def test_expression_rejects_inputs_beyond_variable_names(
    shell: Shell, wire_with_canvas: sidb_layout, tmp_path: Path
) -> None:
    """An expression cannot name more than 16 inputs, so it fails before allocating a truth table."""
    layout = sidb_layout()
    for offset in range(0, 1700, 100):
        for site in wire_with_canvas.sidbs():
            layout.assign_sidb(lattice_site(site.x + offset, site.y, site.z), wire_with_canvas.get_dot_tag(site))
    shell.session.cell_layouts.add(CellEntry(layout))
    path = tmp_path / "domain.csv"
    assert "at most 16" in shell.fails(f'opdom "{path}" --expression "a"')
    assert not path.exists()


@pytest.mark.parametrize(
    "algorithm", ["grid_search", "random_sampling", "adaptive_sampling", "flood_fill", "contour_tracing"]
)
@pytest.mark.parametrize("entry_point", ["shell", "standalone"])
def test_named_algorithm(
    shell: Shell, wire_with_canvas: sidb_layout, tmp_path: Path, algorithm: str, entry_point: str
) -> None:
    """Named reconstruction algorithms compute domains through simulation."""
    csv = tmp_path / "domain.csv"
    flags = ["--gate", "id", "--algorithm", algorithm, *SMALL_SWEEP]
    if algorithm != "grid_search":
        flags += ["--samples", "2"]
    result = run_wire_domain(shell, wire_with_canvas, csv, flags, entry_point)
    if algorithm == "adaptive_sampling":
        assert result["num_evaluated_parameter_combinations"] == 2
    assert result["num_evaluated_parameter_combinations"] > 0
    assert result["num_simulator_invocations"] > 0
    assert result["grid_search"] == (algorithm == "grid_search")
    if algorithm != "grid_search":
        assert 0 <= result["seed"] < 2**64
    assert csv.exists()


@pytest.mark.parametrize("algorithm", ["random_sampling", "adaptive_sampling"])
def test_seed_reproduces_sampling(xor_gate: Shell, tmp_path: Path, algorithm: str) -> None:
    """Replay the logged seed to recover the same samples."""
    sweep = "--x-min 5.6 --x-max 5.7 --x-step 0.01 --y-min 5 --y-max 5.1 --y-step 0.01"
    runs = []
    seed = None
    for run in range(2):
        csv = tmp_path / f"domain_{run}.csv"
        option = "" if seed is None else f"--seed {seed}"
        xor_gate.ok(f'opdom "{csv}" --algorithm {algorithm} --samples 5 {option} {sweep}')
        seed = xor_gate.session.log[-1]["result"]["seed"]
        if run == 0:
            assert f"sampling seed {seed}" in xor_gate.output
        rows = csv.read_text(encoding="utf-8").splitlines()
        assert 1 <= len(rows) - 1 <= 5
        runs.append(sorted(rows))
    assert runs[0] == runs[1]


@pytest.mark.parametrize("seed", [0, 2**64 - 1])
def test_legacy_sampling_seed(xor_gate: Shell, seed: int) -> None:
    """The short random-sampling flag accepts both endpoints of the seed range."""
    xor_gate.ok(f"opdom -r 2 --seed {seed} " + " ".join(SMALL_SWEEP))
    assert xor_gate.session.log[-1]["result"]["seed"] == seed


@pytest.mark.parametrize(
    "options",
    [
        "--algorithm invalid",
        "--algorithm sketch",
        "--algorithm random_sampling",
        "--algorithm adaptive_sampling",
        "--algorithm flood_fill",
        "--algorithm contour_tracing",
        "--algorithm grid_search --samples 4",
        "--algorithm grid_search --seed 1",
        "--algorithm random_sampling --samples 4 --seed -1",
        f"-r 2 --seed {2**64}",
        "--samples 4",
        "--algorithm random_sampling --samples 0",
        "--algorithm grid_search --flood-fill 4",
        "--algorithm grid_search --sketch --strategy simulation_only",
        "--algorithm grid_search --sketch --condition tolerate_kinks",
    ],
)
@pytest.mark.parametrize("entry_point", ["shell", "standalone"])
def test_invalid_named_algorithm(
    xor_gate: Shell, resource: Callable[[str], str], tmp_path: Path, options: str, entry_point: str
) -> None:
    """Invalid algorithm selections fail before creating a domain file."""
    path = tmp_path / "domain.csv"
    if entry_point == "shell":
        xor_gate.fails(f'opdom "{path}" {options} ' + " ".join(SMALL_SWEEP))
    else:
        assert (
            main([
                resource("hex_21_inputsdbp_xor_v1.sqd"),
                "--gate",
                "xor",
                "--csv",
                str(path),
                *options.split(),
                *SMALL_SWEEP,
            ])
            != 0
        )
    assert not path.exists()


def test_log_accepts_null_device(xor_gate: Shell, resource: Callable[[str], str], tmp_path: Path) -> None:
    """Both entry points accept the platform's null device as a statistics log."""
    log = Path(os.devnull)
    xor_gate.session.log_path = log
    xor_gate.ok(f'opdom "{tmp_path / "shell.csv"}" ' + " ".join(SMALL_SWEEP))
    assert (
        main([
            resource("hex_21_inputsdbp_xor_v1.sqd"),
            "--gate",
            "xor",
            "--log",
            str(log),
            "--csv",
            str(tmp_path / "standalone.csv"),
            *SMALL_SWEEP,
        ])
        == 0
    )


@pytest.mark.parametrize(
    ("target", "status", "distance", "delta"),
    [
        (["5.6", "5"], "operational", 0.1, [0.1, 0.0]),
        (["5.7", "5"], "non-operational", 0.0, [0.0, 0.0]),
        (["5.65", "5"], "unsampled", 0.05, [0.05, 0.0]),
    ],
)
def test_target_distance(xor_gate: Shell, target: list[str], status: str, distance: float, delta: list[float]) -> None:
    """The CLI measures from the requested coordinates and reports whether the target was evaluated."""
    xor_gate.ok(" ".join(["opdom", *SMALL_SWEEP, "--target", *target]))
    metric = xor_gate.session.log[-1]["result"]["target"]
    assert metric["status"] == status
    assert metric["nearest_non_operational"] == pytest.approx([5.7, 5])
    assert metric["distance"] == pytest.approx(distance)
    assert metric["displacement"] == pytest.approx(delta)
    lines = [" ".join(line.split()) for line in xor_gate.stdout.splitlines()]
    dx = f"{delta[0]:+.6g}" if delta[0] else "±0"
    assert lines[-3:] == [
        f"Target ({target[0]}, {target[1]}) [{status}]",
        "Nearest non-op (5.7, 5)",
        f"Δ = ({dx}, ±0 nm) d = {distance:g}",
    ]


def test_target_no_sampled_failure(xor_gate: Shell) -> None:
    """A uniformly operational sampled domain has no measured distance to failure."""
    xor_gate.ok("opdom --x-min 5.6 --x-max 5.6 --y-min 5 --y-max 5 --target 5.6 5")
    metric = xor_gate.session.log[-1]["result"]["target"]
    assert metric["status"] == "operational"
    assert metric["distance"] is None
    assert metric["nearest_non_operational"] is None
    lines = [" ".join(line.split()) for line in xor_gate.stdout.splitlines()]
    assert lines[-2:] == ["Nearest non-op None sampled", "d unavailable"]


@pytest.mark.parametrize(("x", "offset"), [("5.6", 0.0), ("5.600000001", -1e-9)])
def test_target_decimal_grid_precision(xor_gate: Shell, x: str, offset: float) -> None:
    """Agree with decimal grid points and retain real offsets even at sub-grid distances."""
    xor_gate.ok(
        "opdom --x-min 5.4 --x-max 5.7 --x-step .1 --y-min 5 --y-max 5 "
        f"--z-min -0.32 --z-max -0.26 --z-step .02 --target {x} 5 -0.28"
    )
    metric = xor_gate.session.log[-1]["result"]["target"]
    assert metric["status"] == "non-operational"
    assert metric["nearest_non_operational"] == pytest.approx([5.6, 5, -0.28])
    if offset == 0:
        assert metric["displacement"] == [0, 0, 0]
        assert metric["distance"] == 0
        lines = [" ".join(line.split()) for line in xor_gate.stdout.splitlines()]
        assert lines[-1] == "Δ = (±0, ±0 nm, ±0 eV) d = 0"
    else:
        assert metric["displacement"] == pytest.approx([offset, 0, 0], abs=1e-14)
        assert metric["distance"] == pytest.approx(abs(offset), abs=1e-14)


def test_target_report_with_windows_output_encoding(
    resource: Callable[[str], str], monkeypatch: pytest.MonkeyPatch
) -> None:
    """The target report works when redirected output uses a Windows code page."""
    output = io.BytesIO()
    with io.TextIOWrapper(output, encoding="cp1252", write_through=True) as stream, monkeypatch.context() as context:
        context.setattr(sys, "stdout", stream)
        result = main([resource("hex_21_inputsdbp_xor_v1.sqd"), "--gate", "xor", *SMALL_SWEEP, "--target", "5.6", "5"])
        report = output.getvalue().decode("cp1252")
    assert result == 0
    lines = [" ".join(line.split()) for line in report.splitlines()]
    assert lines[-2:] == ["Nearest non-op (5.7, 5)", "delta = (+0.1, +/-0 nm) d = 0.1"]


@pytest.mark.parametrize("target", ["--target 5", "--target 5.6 5 0", "--target 5.8 5", "-z mu_minus --target 5.6 5"])
def test_invalid_target_precedes_sweep(xor_gate: Shell, tmp_path: Path, target: str) -> None:
    """Targets must fit the configured sweep and provide one coordinate for every active axis."""
    csv = tmp_path / "target.csv"
    assert "--target" in xor_gate.fails(f'opdom "{csv}" ' + " ".join(SMALL_SWEEP) + " " + target)
    assert not csv.exists()


def test_target_in_three_reordered_dimensions(xor_gate: Shell, tmp_path: Path) -> None:
    """The reported endpoint and vector agree with the exported samples in displayed axis order."""
    path = tmp_path / "three-dimensions.csv"
    xor_gate.ok(
        f'opdom "{path}" -x lambda_tf --x-min 5 --x-max 5.1 --x-step 0.1 '
        "-y mu_minus --y-min -0.32 --y-max -0.30 --y-step 0.02 "
        "-z epsilon_r --z-min 5.6 --z-max 5.7 --z-step 0.1 --target 5 -0.32 5.6"
    )
    target = (5.0, -0.32, 5.6)
    with path.open(encoding="utf-8", newline="") as stream:
        rows = csv.reader(stream)
        next(rows)
        failures = [tuple(map(float, row[:-1])) for row in rows if row[-1] == "0"]
    nearest = min(failures, key=lambda point: (math.dist(point, target), point))
    metric = xor_gate.session.log[-1]["result"]["target"]
    assert metric["nearest_non_operational"] == pytest.approx(nearest)
    assert metric["distance"] == pytest.approx(math.dist(nearest, target))
    assert metric["displacement"] == pytest.approx([v - t for v, t in zip(nearest, target, strict=True)])
