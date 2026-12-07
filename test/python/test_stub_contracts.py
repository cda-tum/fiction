# Copyright (c) 2018 - 2023 Marcel Walter
# Copyright (c) 2023 - present Chair for Design Automation, Technical University of Munich
# All rights reserved.
#
# SPDX-License-Identifier: MIT
#
# Licensed under the MIT License

"""Runtime and static contracts of the generated native signatures."""

from __future__ import annotations

from typing import TYPE_CHECKING

import pytest

from mnt.pyfiction.layouts import (
    cartesian_gate_layout,
    cartesian_layout,
    coordinate,
    layout_object_id,
)
from mnt.pyfiction.physical_design import place, post_layout_optimization
from mnt.pyfiction.sidb import sidb_layout
from mnt.pyfiction.sidb.simulation import sidb_simulation_result
from mnt.pyfiction.sidb.simulation.logic import (
    bdl_input_iterator,
    bdl_pair,
    bdl_wire,
    critical_temperature_domain,
    operational_domain,
    operational_status,
    parameter_point,
)

if TYPE_CHECKING:
    from typing import assert_type

    from mnt.pyfiction.networks import technology_network
    from mnt.pyfiction.sidb.model import SIDB_CHARGE_STATES_BASE_2, SIDB_CHARGE_STATES_BASE_3, sidb_charge_state

    assert_type(SIDB_CHARGE_STATES_BASE_2, list[sidb_charge_state])
    assert_type(SIDB_CHARGE_STATES_BASE_3, list[sidb_charge_state])


def test_coordinate_input_and_output_types() -> None:
    """Tuple inputs convert to coordinates, while outputs retain their class."""
    origin = coordinate(tuple_repr=(1, 2))
    assert coordinate(c=origin) == origin
    layout = cartesian_layout((2, 2))
    layout.resize((3, 3, 1))
    east = layout.east((0, 0))
    assert east == coordinate(1, 0)
    layout.resize((2, 2, 2))
    above = layout.above((0, 0, 0))
    assert above == coordinate(0, 0, 1)
    if TYPE_CHECKING:
        assert_type(east, coordinate | None)
        assert_type(above, coordinate | None)


@pytest.mark.parametrize("limit", [None, 7])
def test_optional_relocation_limit(limit: int | None) -> None:
    """Optimization accepts an integer relocation limit or no limit."""
    layout = cartesian_gate_layout((1, 1), "2DDWave")
    post_layout_optimization(layout, max_gate_relocations=limit)
    assert layout.is_empty()
    with pytest.raises(TypeError):
        post_layout_optimization(layout, max_gate_relocations="not a count")  # ty: ignore[invalid-argument-type]


def test_placed_input_mapping(mux21: technology_network) -> None:
    """Each primary input maps to a placed output port."""
    network = mux21
    layout = cartesian_gate_layout((network.num_pis(), 1))
    mapping = {source: place(layout, (index, 0), network, source) for index, source in enumerate(network.pis())}
    if TYPE_CHECKING:
        assert_type(mapping, dict[int, layout_object_id])
    assert set(mapping) == set(network.pis())
    assert len(set(mapping.values())) == network.num_pis()
    assert layout.num_pis() == network.num_pis()


def test_wire_port_direction() -> None:
    """Wire port direction and input/output flags round-trip through Python."""
    wire = bdl_wire()
    port = bdl_wire.port_direction(bdl_wire.port_direction.cardinal.SOUTH, pi=True)
    wire.direction = port
    actual = wire.direction
    if TYPE_CHECKING:
        assert_type(actual, bdl_wire.port_direction)
    assert actual.dir == bdl_wire.port_direction.cardinal.SOUTH.value
    assert actual.pi
    assert not actual.po


def test_domain_iterator_types() -> None:
    """Both domains iterate over parameter-point keys."""
    point = parameter_point([1.0, 2.0])
    domain = operational_domain()
    domain[point] = operational_status.OPERATIONAL
    actual = next(iter(domain))
    assert actual == point
    temperatures = critical_temperature_domain()
    temperatures[point] = (operational_status.OPERATIONAL, 10.0)
    temperature_point = next(iter(temperatures))
    assert temperature_point == point
    if TYPE_CHECKING:
        assert_type(actual, parameter_point)
        assert_type(temperature_point, parameter_point)


def test_additional_simulation_parameter_types() -> None:
    """Additional parameters expose string keys and supported scalar values."""
    result = sidb_simulation_result()
    assert result.additional_simulation_parameters == {}
    if TYPE_CHECKING:
        assert_type(result.additional_simulation_parameters, dict[str, int | float | bool | str])


@pytest.mark.parametrize("value", [bdl_pair(), bdl_wire(), bdl_input_iterator(sidb_layout())])
def test_unrelated_bdl_operand(value: object) -> None:
    """An unrelated operand falls back to Python identity comparison."""
    unrelated = object()
    assert (value == unrelated, value != unrelated) == (False, True)
