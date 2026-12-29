# Copyright (c) 2018 - 2023 Marcel Walter
# Copyright (c) 2023 - present Chair for Design Automation, Technical University of Munich
# All rights reserved.
#
# SPDX-License-Identifier: MIT
#
# Licensed under the MIT License

"""Tests of the SiDB simulation commands."""

from __future__ import annotations

import csv
from typing import TYPE_CHECKING

import pytest

from mnt.fiction.cli.registry import REGISTRY
from mnt.fiction.cli.stores import CellEntry
from mnt.pyfiction.sidb import sidb_layout
from mnt.pyfiction.sidb.simulation import engines, sidb_simulation_engine, sweep_parameter
from mnt.pyfiction.sidb.simulation.logic import (
    operational_condition,
    operational_domain_grid_search,
    operational_domain_value_range,
    operational_status,
)

if TYPE_CHECKING:
    from collections.abc import Callable
    from pathlib import Path

    from .conftest import Shell


@pytest.fixture
def or_gate(shell: Shell, resource: Callable[[str], str]) -> Shell:
    """A shell holding SiQAD's OR gate and the OR truth table.

    Returns:
        The shell.
    """
    shell.ok(f'read "{resource("siqad_or_gate.sqd")}"; tt -t 1110')
    return shell


@pytest.mark.parametrize("engine", ["quickexact", "quicksim", "clustercomplete"])
def test_ground_state_engines(or_gate: Shell, engine: str) -> None:
    if engine == "clustercomplete" and not hasattr(engines, "clustercomplete"):
        pytest.skip("pyfiction was built without ALGLIB")
    or_gate.ok(f"{engine} -e 5.6 -l 5 -m -0.28")
    entry = or_gate.session.cell_layouts.current()
    assert entry.result is not None
    assert entry.engine not in (None, "")
    simulation = or_gate.session.log[-1]["result"]["cell_layout"]["simulation"]
    assert simulation["stable_states"] >= 1
    assert simulation["ground_state_energy_ev"] is not None
    assert "Ground state" in or_gate.ok("print -c")
    or_gate.ok(f"{engine} -m -0.28")
    assert len(or_gate.session.cell_layouts) == 3
    assert or_gate.session.cell_layouts.current() is not entry
    or_gate.ok("current -c 2")
    assert or_gate.session.cell_layouts.current() is entry


def test_simulation_needs_an_sidb_layout(mux21_shell: Shell) -> None:
    mux21_shell.ok("ortho; cell")
    assert "SiDB layout is needed" in mux21_shell.fails("quickexact")


@pytest.mark.parametrize(
    ("command", "message"),
    [
        pytest.param("quickexact -e 0", "must be positive", id="zero-permittivity"),
        pytest.param("quicksim -i 0", "at least 1", id="zero-iterations"),
        pytest.param("quickexact --base 4", "usage", id="unsupported-charge-base"),
        pytest.param("quickexact -l 0", "must be positive", id="zero-screening-length"),
        pytest.param("quicksim -a 0", "in (0, 1]", id="zero-alpha"),
        pytest.param("quicksim -a 2", "in (0, 1]", id="alpha-above-one"),
    ],
)
def test_simulation_rejects_invalid_physical_parameters(or_gate: Shell, command: str, message: str) -> None:
    count = len(or_gate.session.cell_layouts)
    original = or_gate.session.cell_layouts.current()
    assert message in or_gate.fails(command)
    assert len(or_gate.session.cell_layouts) == count
    assert or_gate.session.cell_layouts.current() is original
    assert original.result is None


def test_simulation_reports_an_empty_result(shell: Shell) -> None:
    shell.session.cell_layouts.add(CellEntry(sidb_layout()))
    assert "no physically valid charge distribution" in shell.ok("quickexact")
    simulation = shell.session.log[-1]["result"]["cell_layout"]["simulation"]
    assert simulation["stable_states"] == 0
    assert simulation["ground_state_energy_ev"] is None


def test_temp_rejects_missing_gate_ports_and_invalid_temperature(shell: Shell) -> None:
    shell.session.cell_layouts.add(CellEntry(sidb_layout()))
    assert "must be positive" in shell.fails("temp -t 0")
    assert "input and output dots" in shell.fails("temp -g")


@pytest.mark.parametrize("quiet", [False, True])
def test_temp(xor_gate: Shell, *, quiet: bool) -> None:
    """The temperature is a requested result even when the shell suppresses notices."""
    xor_gate.session.quiet = quiet
    xor_gate.ok("temp -g --engine quickexact")
    result = xor_gate.session.log[-1]["result"]
    assert 0 < result["critical_temperature_k"] <= 400
    assert result["gate_based"] is True
    assert "critical temperature" in xor_gate.stdout
    assert "meV" in xor_gate.stdout
    assert "critical temperature" in xor_gate.ok("current -c 1; temp -t 50")
    assert "in (0, 1]" in xor_gate.fails("temp -c 2")


def test_temp_quiet_reports_missing_ground_state(shell: Shell) -> None:
    """A missing ground state is also a result of the temperature search."""
    shell.session.cell_layouts.add(CellEntry(sidb_layout()))
    shell.session.quiet = True
    assert "could not be determined" in shell.ok("temp")


@pytest.mark.parametrize("algorithm", ["", "--grid-search", "--sketch"])
def test_opdom_grid_search(xor_gate: Shell, tmp_path: Path, algorithm: str) -> None:
    """Grid and sketch requests write one CSV row per sweep point."""
    path = tmp_path / "opdom.csv"
    xor_gate.ok(f'opdom "{path}" {algorithm} --x-min 5.6 --x-max 5.8 --x-step 0.1 --y-min 5 --y-max 5.2 --y-step 0.1')
    result = xor_gate.session.log[-1]["result"]
    assert isinstance(result, dict)
    assert result["grid_search"] is True
    assert result["sketch"] is (algorithm == "--sketch")
    assert result["num_evaluated_parameter_combinations"] == 9
    with path.open(encoding="utf-8", newline="") as stream:
        rows = list(csv.reader(stream))
    assert rows[0] == ["epsilon_r", "lambda_tf", "operational status"]
    points = sorted((float(row[0]), float(row[1])) for row in rows[1:])
    expected = [(x, y) for x in (5.6, 5.7, 5.8) for y in (5.0, 5.1, 5.2)]
    assert len(points) == len(expected)
    for point, target in zip(points, expected, strict=True):
        assert point == pytest.approx(target, rel=0, abs=1e-6)
    assert all(row[2] in {"0", "1"} for row in rows[1:])
    if algorithm == "--sketch":
        layout = xor_gate.session.cell_layouts.current().layout
        assert isinstance(layout, sidb_layout)
        full = operational_domain_grid_search(
            layout,
            [xor_gate.session.truth_tables.current()],
            base=2,
            sim_engine=sidb_simulation_engine.QUICKEXACT,
            op_condition=operational_condition.REJECT_KINKS,
            sweep_dimensions=[
                operational_domain_value_range(sweep_parameter.EPSILON_R, 5.6, 5.8, 0.1),
                operational_domain_value_range(sweep_parameter.LAMBDA_TF, 5.0, 5.2, 0.1),
            ],
        )
        operational = {
            tuple(point.get_parameters()) for point, status in full.items() if status == operational_status.OPERATIONAL
        }
        assert operational
        sketch_operational = [(float(row[0]), float(row[1])) for row in rows[1:] if row[2] == "1"]
        for point in operational:
            assert any(candidate == pytest.approx(point, rel=0, abs=1e-6) for candidate in sketch_operational)


def test_opdom_operational_only_filters_grid(xor_gate: Shell, tmp_path: Path) -> None:
    """The filtered export keeps exactly the operational points of a mixed grid."""
    full = tmp_path / "full.csv"
    filtered = tmp_path / "filtered.csv"
    sweep = "--x-min 7 --x-max 8 --x-step 1 --y-min 7 --y-max 8 --y-step 1"
    xor_gate.ok(f'opdom "{full}" {sweep}')
    xor_gate.ok(f'opdom "{filtered}" {sweep} --operational-only')
    with full.open(encoding="utf-8", newline="") as stream:
        full_rows = list(csv.reader(stream))
    with filtered.open(encoding="utf-8", newline="") as stream:
        filtered_rows = list(csv.reader(stream))
    assert full_rows[0] == filtered_rows[0] == ["epsilon_r", "lambda_tf", "operational status"]
    assert {row[2] for row in full_rows[1:]} == {"0", "1"}
    assert sorted(filtered_rows[1:]) == sorted(row for row in full_rows[1:] if row[2] == "1")


def test_opdom_sampling_and_errors(xor_gate: Shell, tmp_path: Path) -> None:
    """Check random sampling and reject invalid sweep options."""
    path = tmp_path / "opdom.csv"
    xor_gate.ok(f'opdom "{path}" -r 4 -o --x-min 5.6 --x-max 5.8 --x-step 0.1 --y-min 5 --y-max 5.2 --y-step 0.1')
    result = xor_gate.session.log[-1]["result"]
    assert isinstance(result, dict)
    assert result["grid_search"] is False
    assert "usage" in xor_gate.fails(f'opdom "{path}" -r 2 -f 2')
    assert "at least 1" in xor_gate.fails(f'opdom "{path}" -f 0')
    assert "positive step" in xor_gate.fails(f'opdom "{path}" --x-step 0')
    assert "usage" in xor_gate.fails(f'opdom "{path}" -x foo')


def test_clustercomplete_defaults_to_base_three() -> None:
    """Base-3 multi-gate simulation is what ClusterComplete is for, and what the C++ shell defaulted to."""
    parser = REGISTRY["clustercomplete"].parser
    assert parser.parse_args([]).base == 3
    assert "default: 3" in parser.format_help()


@pytest.mark.parametrize("command", ["quickexact", "quicksim"])
def test_two_state_engines_keep_base_two(command: str) -> None:
    """QuickExact detects the base; QuickSim uses two states without a base option."""
    assert not hasattr(REGISTRY[command].parser.parse_args([]), "base")


@pytest.mark.parametrize(("command", "arguments"), [("temp", []), ("opdom", ["domain.csv"])])
def test_gate_analysis_defaults_to_base_two(command: str, arguments: list[str]) -> None:
    assert REGISTRY[command].parser.parse_args(arguments).base == 2


def test_temp_runs_on_a_simulated_layout(shell: Shell, resource: Callable[[str], str]) -> None:
    """Analysis and another simulation can use the active simulated layout."""
    shell.ok(f'read "{resource("siqad_or_gate.sqd")}"; quickexact')
    original = shell.session.cell_layouts.current()
    shell.ok("temp")
    assert "critical temperature" in shell.output
    shell.ok("quicksim --mu-minus -0.28")
    result = shell.session.log[-1]["result"]
    assert isinstance(result, dict)
    assert result["parameters"]["mu_minus"] == -0.28
    assert len(shell.session.cell_layouts) == 3
    shell.ok("current -c 2")
    assert shell.session.cell_layouts.current() is original


def test_opdom_rejects_a_repeated_sweep(shell: Shell, resource: Callable[[str], str], tmp_path: Path) -> None:
    """Sweeping one parameter on two axes would produce a degenerate domain."""
    shell.ok(f'read "{resource("siqad_or_gate.sqd")}"; tt -t 1110')
    assert "more than one axis" in shell.fails(f'opdom "{tmp_path / "domain.csv"}" -x epsilon_r -y epsilon_r')


@pytest.mark.parametrize("sampling", ["-r 4", "-f 4", "-c 4"])
def test_opdom_sampling_methods_export_an_operational_point(xor_gate: Shell, tmp_path: Path, sampling: str) -> None:
    """Each sampler exports the operational point of a single-point grid."""
    path = tmp_path / "domain.csv"
    sweep = "--x-min 5.6 --x-max 5.6 --x-step 0.1 --y-min 5 --y-max 5 --y-step 0.1"
    grid_path = tmp_path / "grid.csv"
    xor_gate.ok(f'opdom "{grid_path}" {sweep}')
    with grid_path.open(encoding="utf-8", newline="") as stream:
        grid = list(csv.reader(stream))
    assert len(grid) == 2
    assert grid[1][2] == "1"
    xor_gate.ok(f'opdom "{path}" {sampling} --operational-only {sweep}')
    with path.open(encoding="utf-8", newline="") as stream:
        rows = list(csv.reader(stream))
    assert rows[0] == ["epsilon_r", "lambda_tf", "operational status"]
    assert len(rows) == 2
    assert (float(rows[1][0]), float(rows[1][1])) == pytest.approx((5.6, 5.0), rel=0, abs=1e-6)
    assert all(row[2] == "1" for row in rows[1:])
    result = xor_gate.session.log[-1]["result"]
    assert isinstance(result, dict)
    assert len(rows) - 1 == result["num_operational_parameter_combinations"]
    assert result["num_evaluated_parameter_combinations"] == 1


@pytest.mark.parametrize("sampling", ["-f 4", "-c 4"])
def test_opdom_sampling_methods_filter_nonoperational_points(xor_gate: Shell, tmp_path: Path, sampling: str) -> None:
    """Filtered multi-point samples contain only operational points."""
    path = tmp_path / "domain.csv"
    xor_gate.ok(
        f'opdom "{path}" {sampling} --operational-only --x-min 5.6 --x-max 5.7 --x-step 0.1'
        " --y-min 5 --y-max 5.1 --y-step 0.1"
    )
    with path.open(encoding="utf-8", newline="") as stream:
        rows = list(csv.reader(stream))
    assert rows[0] == ["epsilon_r", "lambda_tf", "operational status"]
    assert all(row[2] == "1" for row in rows[1:])
    result = xor_gate.session.log[-1]["result"]
    assert isinstance(result, dict)
    assert len(rows) - 1 == result["num_operational_parameter_combinations"]
    assert 0 < result["num_evaluated_parameter_combinations"] <= 4
