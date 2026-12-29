# Copyright (c) 2018 - 2023 Marcel Walter
# Copyright (c) 2023 - present Chair for Design Automation, Technical University of Munich
# All rights reserved.
#
# SPDX-License-Identifier: MIT
#
# Licensed under the MIT License

"""Tests for the critical temperature domain bindings."""

from __future__ import annotations

from collections import Counter
from typing import TYPE_CHECKING, Any

import pytest

from mnt.pyfiction.sidb import sidb_layout
from mnt.pyfiction.sidb.io import read_sqd_layout
from mnt.pyfiction.sidb.simulation import parameter_point, sidb_simulation_engine, sweep_parameter
from mnt.pyfiction.sidb.simulation.logic import (
    critical_temperature_domain,
    critical_temperature_domain_adaptive_sampling,
    critical_temperature_domain_contour_tracing,
    critical_temperature_domain_flood_fill,
    critical_temperature_domain_grid_search,
    critical_temperature_domain_random_sampling,
    operational_analysis_strategy,
    operational_condition,
    operational_domain_grid_search,
    operational_domain_stats,
    operational_domain_value_range,
    operational_status,
)
from mnt.pyfiction.synthesis import create_id_tt, create_or_tt, create_xor_tt

if TYPE_CHECKING:
    from collections.abc import Callable
    from pathlib import Path


def test_temperature_domain_to_numpy() -> None:
    """Coordinates, flags and stored kelvin values stay aligned and independent of the domain."""
    np = pytest.importorskip("numpy")
    domain = critical_temperature_domain([sweep_parameter.LAMBDA_TF, sweep_parameter.EPSILON_R])
    coordinates, operational, kelvin = domain.to_numpy()
    assert coordinates.shape == (0, 2)
    assert operational.shape == kelvin.shape == (0,)

    domain[parameter_point([5.0, 5.6])] = (operational_status.OPERATIONAL, 0.0)
    domain[parameter_point([5.2, 5.7])] = (operational_status.NON_OPERATIONAL, 3.25)
    domain[parameter_point([5.1, 5.8])] = (operational_status.OPERATIONAL, 42.125)
    coordinates, operational, kelvin = domain.to_numpy()
    del domain

    assert coordinates.shape == (3, 2)
    assert operational.shape == kelvin.shape == (3,)
    assert coordinates.dtype == kelvin.dtype == np.float64
    assert operational.dtype == np.bool_
    assert sorted(
        (row.tolist(), bool(flag), float(value))
        for row, flag, value in zip(coordinates, operational, kelvin, strict=True)
    ) == [([5.0, 5.6], True, 0.0), ([5.1, 5.8], True, 42.125), ([5.2, 5.7], False, 3.25)]
    del coordinates, operational
    assert sorted(kelvin.tolist()) == [0.0, 3.25, 42.125]


def test_temperature_domain_to_numpy_rejects_mismatched_point() -> None:
    """A stored point with a missing dimension cannot form a rectangular coordinate array."""
    pytest.importorskip("numpy")
    domain = critical_temperature_domain([sweep_parameter.LAMBDA_TF, sweep_parameter.EPSILON_R])
    domain[parameter_point([5.0])] = (operational_status.OPERATIONAL, 1.0)
    with pytest.raises(ValueError, match="point dimensions must match"):
        domain.to_numpy()


def test_domain_dimension_metadata() -> None:
    """Default domains have no axes; constructed domains retain their declared axis order."""
    domain = critical_temperature_domain()
    assert len(domain) == 0
    assert domain.get_number_of_dimensions() == 0
    for index in (0, 1):
        with pytest.raises(IndexError):
            domain.get_dimension(index)
    for dimensions in (
        [sweep_parameter.LAMBDA_TF, sweep_parameter.MU_MINUS],
        [sweep_parameter.LAMBDA_TF, sweep_parameter.EPSILON_R, sweep_parameter.MU_MINUS],
    ):
        domain = critical_temperature_domain(dimensions)
        assert domain.get_number_of_dimensions() == len(dimensions)
        assert [domain.get_dimension(index) for index in range(len(dimensions))] == dimensions
        with pytest.raises(IndexError):
            domain.get_dimension(len(dimensions))


@pytest.mark.parametrize(
    "search",
    [
        critical_temperature_domain_random_sampling,
        critical_temperature_domain_adaptive_sampling,
        critical_temperature_domain_flood_fill,
        critical_temperature_domain_contour_tracing,
    ],
)
def test_seed_reproduces_domain(search: Callable[..., critical_temperature_domain], resources_dir: Path) -> None:
    """One and four workers produce the same samples for a fixed seed."""
    lyt = read_sqd_layout(str(resources_dir / "siqad_or_gate.sqd"))
    options: dict[str, Any] = {
        "sim_engine": sidb_simulation_engine.QUICKEXACT,
        "base": 2,
        "mu_minus": -0.28,
        "threshold_bdl_interdistance": 1.5,
        "sweep_dimensions": [
            operational_domain_value_range(sweep_parameter.EPSILON_R, 5.70, 5.80, 0.01),
            operational_domain_value_range(sweep_parameter.LAMBDA_TF, 3.00, 3.10, 0.01),
        ],
    }
    runs = []
    for threads in (1, 4):
        stats = operational_domain_stats()
        domain = search(lyt, [create_or_tt()], 20, seed=7, number_of_threads=threads, stats=stats, **options)
        runs.append((dict(domain.items()), stats.num_evaluated_parameter_combinations))
    assert runs[0] == runs[1]


def test_critical_temperature_domain_parameters(resources_dir: Path) -> None:
    """The critical temperature keywords reach the computation, and its simulations are counted."""
    lyt = read_sqd_layout(str(resources_dir / "hex_21_inputsdbp_xor_v1.sqd"))
    options: dict[str, Any] = {
        "sim_engine": sidb_simulation_engine.QUICKEXACT,
        "base": 2,
        "sweep_dimensions": [
            operational_domain_value_range(sweep_parameter.EPSILON_R, 5.60, 5.60, 0.01),
            operational_domain_value_range(sweep_parameter.LAMBDA_TF, 5.00, 5.00, 0.01),
        ],
    }
    point = parameter_point([5.6, 5.0])

    stats = operational_domain_stats()
    default = critical_temperature_domain_grid_search(lyt, [create_xor_tt()], stats=stats, **options)
    assert default[point][0] == operational_status.OPERATIONAL
    # four operational checks and four critical temperature simulations, one per input pattern
    assert stats.num_simulator_invocations == 8

    capped = critical_temperature_domain_grid_search(lyt, [create_xor_tt()], max_temperature=20, **options)
    assert capped[point][1] == pytest.approx(20)

    relaxed = critical_temperature_domain_grid_search(lyt, [create_xor_tt()], confidence_level=0.5, **options)
    assert relaxed[point][1] > default[point][1]

    invalid_values: list[dict[str, Any]] = [
        {"confidence_level": 1.0},
        {"confidence_level": 0.0},
        {"max_temperature": -1.0},
    ]
    for invalid in invalid_values:
        with pytest.raises(ValueError, match=r"confidence_level|max_temperature"):
            critical_temperature_domain_grid_search(lyt, [create_xor_tt()], **invalid, **options)


def test_critical_temperature_domain_rejects_sketch(wire_with_canvas: sidb_layout) -> None:
    """The critical temperature domain functions reject the operational domain sketch."""
    options: dict[str, Any] = {
        "sim_engine": sidb_simulation_engine.QUICKEXACT,
        "base": 2,
        "op_condition": operational_condition.REJECT_KINKS,
        "strategy_to_analyze_operational_status": operational_analysis_strategy.FILTER_ONLY,
        "sweep_dimensions": [
            operational_domain_value_range(sweep_parameter.EPSILON_R, 5.5, 5.6, 0.1),
            operational_domain_value_range(sweep_parameter.LAMBDA_TF, 5.0, 5.1, 0.1),
        ],
    }
    # the sketch's preconditions hold, so only the critical temperature domain functions reject it
    operational_domain_grid_search(wire_with_canvas, [create_id_tt()], **options)

    with pytest.raises(ValueError, match="FILTER_ONLY"):
        critical_temperature_domain_grid_search(wire_with_canvas, [create_id_tt()], **options)
    for search in (
        critical_temperature_domain_random_sampling,
        critical_temperature_domain_adaptive_sampling,
        critical_temperature_domain_flood_fill,
        critical_temperature_domain_contour_tracing,
    ):
        with pytest.raises(ValueError, match="FILTER_ONLY"):
            search(wire_with_canvas, [create_id_tt()], 5, **options)


def test_critical_temperature_domain_xor_gate_100_lattice(resources_dir: Path) -> None:
    """Critical-temperature searches agree on every evaluated XOR parameter point."""
    lyt = read_sqd_layout(str(resources_dir / "hex_21_inputsdbp_xor_v1.sqd"))

    options: dict[str, Any] = {
        "sim_engine": sidb_simulation_engine.QUICKEXACT,
        "base": 2,
    }

    options["sweep_dimensions"] = [
        operational_domain_value_range(sweep_parameter.EPSILON_R, 5.55, 5.65, 0.01),
        operational_domain_value_range(sweep_parameter.LAMBDA_TF, 4.95, 5.05, 0.01),
    ]

    stats_grid = operational_domain_stats()
    ct_domain_grid = critical_temperature_domain_grid_search(lyt, [create_xor_tt()], stats=stats_grid, **options)
    assert ct_domain_grid[parameter_point([5.6, 5.0])][0] == operational_status.OPERATIONAL
    assert ct_domain_grid[parameter_point([5.6, 5.0])][1] > 30
    assert stats_grid.num_operational_parameter_combinations > 0
    assert ct_domain_grid.minimum_ct() > 23
    assert ct_domain_grid.maximum_ct() < 38

    stats_flood_fill = operational_domain_stats()
    ct_domain_flood = critical_temperature_domain_flood_fill(
        lyt, [create_xor_tt()], 100, stats=stats_flood_fill, **options
    )
    assert ct_domain_flood[parameter_point([5.6, 5.0])][0] == operational_status.OPERATIONAL
    assert ct_domain_flood[parameter_point([5.6, 5.0])][1] > 30
    assert stats_flood_fill.num_operational_parameter_combinations > 0

    stats_contour_tracing = operational_domain_stats()
    ct_domain_contour = critical_temperature_domain_contour_tracing(
        lyt, [create_xor_tt()], 1000, stats=stats_contour_tracing, **options
    )
    assert len(ct_domain_contour) > 0
    for point, (status, temperature) in ct_domain_contour.items():
        expected_status, expected_temperature = ct_domain_grid[point]
        assert status == expected_status
        assert temperature == pytest.approx(expected_temperature)
    assert stats_contour_tracing.num_operational_parameter_combinations > 0

    adaptive = critical_temperature_domain_adaptive_sampling(lyt, [create_xor_tt()], 5, seed=7, **options)
    assert len(adaptive) == 5 < len(ct_domain_grid)
    for point, (status, temperature) in adaptive.items():
        expected_status, expected_temperature = ct_domain_grid[point]
        assert status == expected_status
        assert temperature == pytest.approx(expected_temperature)

    options["sweep_dimensions"] = [
        operational_domain_value_range(sweep_parameter.EPSILON_R, 5.60, 5.60, 0.01),
        operational_domain_value_range(sweep_parameter.LAMBDA_TF, 5.00, 5.00, 0.01),
    ]

    stats_random_sampling = operational_domain_stats()
    ct_domain_random = critical_temperature_domain_random_sampling(
        lyt, [create_xor_tt()], 1000, stats=stats_random_sampling, **options
    )
    assert ct_domain_random[parameter_point([5.6, 5.0])][0] == operational_status.OPERATIONAL
    assert ct_domain_random[parameter_point([5.6, 5.0])][1] > 30
    assert stats_random_sampling.num_operational_parameter_combinations > 0

    ct_domain_adaptive = critical_temperature_domain_adaptive_sampling(lyt, [create_xor_tt()], 1000, **options)
    assert ct_domain_adaptive[parameter_point([5.6, 5.0])][0] == operational_status.OPERATIONAL
    assert ct_domain_adaptive[parameter_point([5.6, 5.0])][1] > 30


def test_domain_mapping_protocol() -> None:
    """The domain class exposes complete mapping views and missing-key errors."""
    domain = critical_temperature_domain([sweep_parameter.EPSILON_R, sweep_parameter.LAMBDA_TF])
    key, new_key, missing_key = (parameter_point(list(point)) for point in ((1.0, 2.0), (3.3, 4.4), (4.0, 5.0)))
    values = ((operational_status.OPERATIONAL, 0.1), (operational_status.NON_OPERATIONAL, 0.0))
    value, new_value = values
    domain[key] = value
    assert domain[key] == value
    with pytest.raises(KeyError):
        _ = domain[missing_key]
    domain[new_key] = new_value
    assert domain[new_key] == new_value
    assert key in domain
    assert new_key in domain
    assert missing_key not in domain
    assert len(domain) == 2
    expected_keys = Counter([key, new_key])
    assert Counter(iter(domain)) == expected_keys
    assert Counter(domain.keys()) == expected_keys
    assert Counter(domain.values()) == Counter(values)
    assert Counter(domain.items()) == Counter([(key, value), (new_key, new_value)])


@pytest.mark.parametrize(
    "search",
    [
        critical_temperature_domain_random_sampling,
        critical_temperature_domain_adaptive_sampling,
        critical_temperature_domain_flood_fill,
        critical_temperature_domain_contour_tracing,
    ],
)
def test_colliding_sweeps_rejected_before_zero_samples(search: Callable[..., critical_temperature_domain]) -> None:
    """Zero sampling still validates the grid for every sampling strategy."""
    with pytest.raises(ValueError):  # ruff: ignore[pytest-raises-too-broad] -- error type is the public contract
        search(
            sidb_layout(),
            [create_id_tt()],
            0,
            sweep_dimensions=[
                operational_domain_value_range(sweep_parameter.EPSILON_R, 5.6, 5.6000002, 1e-7),
                operational_domain_value_range(sweep_parameter.LAMBDA_TF, 5.0, 5.0, 0.1),
            ],
        )


def test_zero_samples_produce_empty_domain(resources_dir: Path) -> None:
    """Zero samples produce no classifications or simulator invocations."""
    layout = read_sqd_layout(str(resources_dir / "siqad_or_gate.sqd"))
    stats = operational_domain_stats()
    domain = critical_temperature_domain_random_sampling(
        layout,
        [create_or_tt()],
        0,
        stats=stats,
        sweep_dimensions=[
            operational_domain_value_range(sweep_parameter.EPSILON_R, 5.6, 5.7, 0.1),
            operational_domain_value_range(sweep_parameter.LAMBDA_TF, 5.0, 5.1, 0.1),
        ],
    )
    assert len(domain) == 0
    assert stats.num_evaluated_parameter_combinations == 0
    assert stats.num_simulator_invocations == 0
