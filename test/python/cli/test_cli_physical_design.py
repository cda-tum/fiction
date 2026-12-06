# Copyright (c) 2018 - 2023 Marcel Walter
# Copyright (c) 2023 - present Chair for Design Automation, Technical University of Munich
# All rights reserved.
#
# SPDX-License-Identifier: MIT
#
# Licensed under the MIT License

"""Tests of the physical design commands."""

from __future__ import annotations

import os
from typing import TYPE_CHECKING, cast

import pytest

from mnt.fiction.cli.topologies import FGL_READERS
from mnt.pyfiction import physical_design
from mnt.pyfiction.layouts import cartesian_gate_layout, hexagonal_gate_layout, shifted_cartesian_gate_layout
from mnt.pyfiction.networks import simulate_outputs

if TYPE_CHECKING:
    from collections.abc import Callable
    from pathlib import Path

    from .conftest import Shell


def test_ortho(mux21_shell: Shell) -> None:
    mux21_shell.ok("ortho -v")
    layout = mux21_shell.session.gate_layouts.current()
    assert isinstance(layout, cartesian_gate_layout)
    assert layout.get_clocking_scheme_name() == "2DDWAVE"
    assert "Num gates" in mux21_shell.output


@pytest.mark.parametrize("phases", [3, 4], ids=["three-phases", "four-phases"])
def test_ortho_clock_phases(mux21_shell: Shell, phases: int) -> None:
    """The requested clock phases preserve the network's function."""
    mux21_shell.ok(f"ortho -n {phases}")
    layout = mux21_shell.session.gate_layouts.current()
    assert layout.num_clocks() == phases
    assert simulate_outputs(layout) == [("out", [True, True, False, False, True, False, True, False])]


def test_ortho_converts_other_network_types(shell: Shell, resource: Callable[[str], str]) -> None:
    shell.ok(f'read "{resource("mux21.v")}" --type aig; ortho')
    assert isinstance(shell.session.gate_layouts.current(), cartesian_gate_layout)


def test_plane(mux21_shell: Shell) -> None:
    mux21_shell.ok("plane -v")
    layout = mux21_shell.session.gate_layouts.current()
    assert isinstance(layout, cartesian_gate_layout)
    assert layout.get_clocking_scheme_name() == "2DDWAVE"
    assert layout.num_crossings() == 0
    assert "Num gates" in mux21_shell.output


def test_plane_options(mux21_shell: Shell) -> None:
    mux21_shell.ok("plane -n 3 -x")
    layout = mux21_shell.session.gate_layouts.current()
    assert layout.num_clocks() == 3
    assert layout.num_crossings() == 0


def test_plane_maps_duplicated_inputs(shell: Shell, resource: Callable[[str], str]) -> None:
    """Planarizing the full adder duplicates inputs; every layout input names and maps to its network input."""
    shell.ok(f'read "{resource("FA.v")}"; plane')
    network = shell.session.networks.current()
    layout = shell.session.gate_layouts.current()
    raw_mapping = shell.session.log[-1]["result"]["input_mapping"]
    assert isinstance(raw_mapping, list)
    assert all(isinstance(index, int) for index in raw_mapping)
    mapping = cast("list[int]", raw_mapping)
    assert layout.num_pis() > network.num_pis()
    assert len(mapping) == layout.num_pis()
    assert set(mapping) == set(range(network.num_pis()))
    input_names = [network.get_name(n) for n in network.pis()]
    assert [layout.get_input_name(i) for i in range(layout.num_pis())] == [input_names[j] for j in mapping]
    assert shell.session.gate_layouts.attached("input_mapping") == mapping


def test_gold(mux21_shell: Shell) -> None:
    """Timed GOLD creates a layout that implements the active network."""
    mux21_shell.ok("gold -r -e high_efficiency -c wires --seed 1 -t 60")
    assert isinstance(mux21_shell.session.gate_layouts.current(), cartesian_gate_layout)
    assert simulate_outputs(mux21_shell.session.gate_layouts.current()) == [
        ("out", [True, True, False, False, True, False, True, False])
    ]
    assert "at least 1" in mux21_shell.fails("gold -n 0")


def test_hex(mux21_shell: Shell) -> None:
    mux21_shell.ok("ortho; hex -i -o -p")
    assert isinstance(mux21_shell.session.gate_layouts.current(), hexagonal_gate_layout)
    assert "Cartesian layout is needed" in mux21_shell.fails("hex")


def test_optimize(mux21_shell: Shell) -> None:
    """Timed, relocation-limited optimization preserves the original and circuit function."""
    mux21_shell.ok("ortho")
    original = mux21_shell.session.gate_layouts.current()
    area_before = original.area()
    mux21_shell.ok("optimize -v -m 1 -t 10; optimize -w -t 10")
    assert len(mux21_shell.session.gate_layouts) == 3
    assert original.area() == area_before
    expected = [("out", [True, True, False, False, True, False, True, False])]
    assert all(simulate_outputs(layout) == expected for layout in mux21_shell.session.gate_layouts.items)
    assert mux21_shell.session.gate_layouts.items[1].area() <= area_before
    assert "must be positive" in mux21_shell.fails("optimize -t 0")


def test_optimize_needs_2ddwave(mux21_shell: Shell) -> None:
    mux21_shell.ok("ortho; hex")
    assert "Cartesian layout is needed" in mux21_shell.fails("optimize")


@pytest.mark.skipif(not hasattr(physical_design, "exact"), reason="pyfiction was built without Z3")
def test_exact(shell: Shell, resource: Callable[[str], str], monkeypatch: pytest.MonkeyPatch) -> None:
    """All-core exact synthesis preserves the input truth table with a finite budget."""
    monkeypatch.setattr(os, "cpu_count", lambda: 2)
    shell.ok(f'read "{resource("xor2.v")}"; exact --async-max -x -b -s 2ddwave -t 60')
    layout = shell.session.gate_layouts.current()
    assert isinstance(layout, cartesian_gate_layout)
    assert layout.get_clocking_scheme_name() == "2DDWAVE"
    assert simulate_outputs(layout) == [("out", [False, True, True, False])]
    assert "not a clocking scheme" in shell.fails("exact -s nope")


@pytest.mark.skipif(not hasattr(physical_design, "exact"), reason="pyfiction was built without Z3")
@pytest.mark.parametrize("topology", ["cartesian", "shifted_cartesian", "hexagonal"])
def test_exact_unknown_clocking_scheme(mux21_shell: Shell, topology: str) -> None:
    """Unknown schemes produce the CLI's clocking diagnostic for every geometry."""
    message = mux21_shell.fails(f"exact --topology {topology} -s nope")
    assert "'nope' is not a clocking scheme" in message
    assert len(mux21_shell.session.gate_layouts) == 0


@pytest.mark.skipif(not hasattr(physical_design, "exact"), reason="pyfiction was built without Z3")
def test_exact_topolinano(shell: Shell, resource: Callable[[str], str]) -> None:
    shell.ok(f'read "{resource("xor2.v")}"; exact -x -b -s columnar --topolinano -t 60')
    assert isinstance(shell.session.gate_layouts.current(), shifted_cartesian_gate_layout)
    assert shell.session.log[-1]["result"]["gate_layout"]["topology"] == "odd_column_cartesian"


@pytest.mark.parametrize("topology", ["odd_row_hex", "even_row_hex", "odd_column_hex", "even_column_hex"])
@pytest.mark.parametrize("phases", [3, 4])
def test_direct_hexagonal_ortho_variants(
    shell: Shell, resource: Callable[[str], str], tmp_path: Path, topology: str, phases: int
) -> None:
    shell.ok(f'read "{resource("mux21.v")}"; ortho --topology {topology} --clock-phases {phases}')
    layout = shell.session.gate_layouts.current()
    assert layout.num_clocks() == phases
    expected = [("out", [True, True, False, False, True, False, True, False])]
    assert simulate_outputs(layout) == expected
    path = tmp_path / "hex.fgl"
    shell.ok(f'write_fgl "{path}"; read --topology {topology} "{path}"')
    restored = shell.session.gate_layouts.current()
    assert restored.num_clocks() == phases
    assert simulate_outputs(restored) == expected


@pytest.mark.skipif(not hasattr(physical_design, "exact"), reason="pyfiction was built without Z3")
def test_failed_search_preserves_store_and_statistics(mux21_shell: Shell) -> None:
    before = len(mux21_shell.session.gate_layouts)
    output = mux21_shell.fails("exact --fixed-size 1 --timeout 0.0001")
    assert "bounds or timeout" in output
    assert "impossible" not in output
    assert len(mux21_shell.session.gate_layouts) == before
    assert isinstance(mux21_shell.session.log[-1]["stats"], dict)


@pytest.mark.parametrize("topology", [name for name in FGL_READERS if name not in {"shifted_cartesian", "hexagonal"}])
@pytest.mark.skipif(not hasattr(physical_design, "exact"), reason="pyfiction was built without Z3")
def test_exact_topologies_preserve_function(shell: Shell, tmp_path: Path, topology: str) -> None:
    source = tmp_path / "wire.v"
    source.write_text("module top(a,f);\ninput a;\noutput f;\nassign f = a;\nendmodule\n", encoding="utf-8")
    shell.ok(f'read "{source}"; exact --topology {topology} --timeout 5')
    assert simulate_outputs(shell.session.gate_layouts.current()) == [("f", [True, False])]
