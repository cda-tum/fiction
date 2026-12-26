# Copyright (c) 2018 - 2023 Marcel Walter
# Copyright (c) 2023 - present Chair for Design Automation, Technical University of Munich
# All rights reserved.
#
# SPDX-License-Identifier: MIT
#
# Licensed under the MIT License

from __future__ import annotations

from typing import TYPE_CHECKING

import pytest

from mnt.pyfiction.inml import inml_layout
from mnt.pyfiction.layouts import (
    arrangement,
    cartesian_gate_layout,
    hexagonal_gate_layout,
    layout_input_port,
    shifted_cartesian_gate_layout,
)
from mnt.pyfiction.mol_qca import mol_qca_layout
from mnt.pyfiction.networks.io import read_network
from mnt.pyfiction.physical_design import orthogonal
from mnt.pyfiction.qca import qca_cell_type, qca_layout

if TYPE_CHECKING:
    from collections.abc import Callable
    from pathlib import Path

    from .conftest import GateFactory


@pytest.mark.parametrize(
    "make_layout",
    [
        pytest.param(lambda: cartesian_gate_layout((3, 3, 1), "2DDWave", "Layout"), id="cartesian_gate_layout"),
        pytest.param(
            lambda: shifted_cartesian_gate_layout(arrangement.ODD_COLUMN, (3, 3, 1), "2DDWave", "Layout"),
            id="shifted_cartesian_gate_layout",
        ),
        pytest.param(
            lambda: hexagonal_gate_layout(arrangement.EVEN_ROW, (3, 3, 1), "2DDWave", "Layout"),
            id="hexagonal_gate_layout",
        ),
        pytest.param(lambda: qca_layout((3, 3, 1), "2DDWave", "Layout"), id="qca_layout"),
        pytest.param(lambda: inml_layout((3, 3, 1), "2DDWave", "Layout"), id="inml_layout"),
        pytest.param(lambda: mol_qca_layout((3, 3, 1), "Layout"), id="mol_qca_layout"),
    ],
)
def test_empty_layout_has_no_occupied_bounds(
    make_layout: Callable[
        [],
        cartesian_gate_layout
        | shifted_cartesian_gate_layout
        | hexagonal_gate_layout
        | qca_layout
        | inml_layout
        | mol_qca_layout,
    ],
) -> None:
    """A nonzero extent alone does not contribute occupied positions."""
    assert make_layout().bounding_box() == (None, None)


@pytest.mark.parametrize("verilog", ["mux21.v", "xnor2.v", "xor2.v", "FA.v"])
def test_initialize_gate_level_with_ortho_bounding_box(resources_dir: Path, verilog: str) -> None:
    """Orthogonal placement fills the layout's declared extent."""
    network = read_network(str(resources_dir / verilog))
    layout = orthogonal(network)
    min_coord, max_coord = layout.bounding_box()

    assert min_coord == layout.coord(0, 0)
    assert max_coord == layout.coord(layout.width() - 1, layout.height() - 1)


def test_update_gate_level_bounding_box() -> None:
    """Clearing and moving occupied boundary tiles updates both bounding-box axes."""
    layout = cartesian_gate_layout((9, 9), "2DDWave")
    source = layout.create_pi("a", (0, 0))
    wire = layout.create_buf(source, (4, 6))
    edge = layout.create_buf(wire, (4, 7))
    output = layout.create_po(edge, "out", (5, 7))
    min_coord, max_coord = layout.bounding_box()
    assert min_coord == layout.coord(0, 0)
    assert max_coord == layout.coord(5, 7)

    layout.clear_tile((4, 7))
    layout.move_object(output, (5, 6))
    layout.connect(wire, layout_input_port(output, 0))
    min_coord, max_coord = layout.bounding_box()
    assert min_coord == layout.coord(0, 0)
    assert max_coord == layout.coord(5, 6)

    layout.move_object(output, (4, 7))
    min_coord, max_coord = layout.bounding_box()
    assert min_coord == layout.coord(0, 0)
    assert max_coord == layout.coord(4, 7)


def test_occupied_bounds_include_objects_outside_frame(gate_factory: GateFactory) -> None:
    layout = gate_factory((10**9, 10**9))
    a = layout.create_pi("a", (-5, 12))
    assert layout.bounding_box() == (layout.coord(-5, 12), layout.coord(-5, 12))
    b = layout.create_pi("b", (9, -3, 7))
    assert layout.bounding_box() == (layout.coord(-5, -3), layout.coord(9, 12))
    layout.remove(a)
    layout.remove(b)
    assert layout.bounding_box() == (None, None)


def test_occupied_cell_bounds_span_signed_axes_and_ignore_elevation() -> None:
    layout = qca_layout()
    layout.assign_cell_type((-(2**31), 3, 1), qca_cell_type.INPUT)
    layout.assign_cell_type((2**31 - 1, -7), qca_cell_type.OUTPUT)
    assert layout.bounding_box() == (layout.coord(-(2**31), -7), layout.coord(2**31 - 1, 3))
