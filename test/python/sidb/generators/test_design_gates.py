# Copyright (c) 2018 - 2023 Marcel Walter
# Copyright (c) 2023 - present Chair for Design Automation, Technical University of Munich
# All rights reserved.
#
# SPDX-License-Identifier: MIT
#
# Licensed under the MIT License

from __future__ import annotations

from typing import TYPE_CHECKING, Any

import pytest

from mnt.pyfiction.sidb import lattice, lattice_site, sidb_dot_tag, sidb_layout
from mnt.pyfiction.sidb.generators import (
    design_sidb_gates,
    design_sidb_gates_mode,
    design_sidb_gates_stats,
    gate_ordering_criterion,
    gate_ordering_metric,
    termination_condition,
)
from mnt.pyfiction.sidb.model import sidb_defect, sidb_defect_type
from mnt.pyfiction.sidb.simulation import sidb_simulation_engine, sidb_simulation_result
from mnt.pyfiction.sidb.simulation.logic import operational_condition
from mnt.pyfiction.synthesis import create_and_tt, create_nor_tt, create_xnor_tt

if TYPE_CHECKING:
    from collections.abc import Sequence


@pytest.fixture
def nor_gate_skeleton() -> sidb_layout:
    """The H-Si(111) 1x1 NOR gate skeleton that the canvas SiDBs are designed into.

    Returns:
        The skeleton as an SiDB layout over the H-Si(111) 1x1 lattice, with an empty canvas.
    """
    layout = sidb_layout(lattice.si_111_1x1())

    layout.assign_sidb(lattice_site(0, 0, 0), sidb_dot_tag.INPUT)
    layout.assign_sidb(lattice_site(1, 1, 1), sidb_dot_tag.INPUT)

    layout.assign_sidb(lattice_site(25, 0, 0), sidb_dot_tag.INPUT)
    layout.assign_sidb(lattice_site(23, 1, 1), sidb_dot_tag.INPUT)

    layout.assign_sidb(lattice_site(4, 4, 0), sidb_dot_tag.NORMAL)
    layout.assign_sidb(lattice_site(21, 4, 0), sidb_dot_tag.NORMAL)

    layout.assign_sidb(lattice_site(5, 5, 1), sidb_dot_tag.NORMAL)
    layout.assign_sidb(lattice_site(19, 5, 1), sidb_dot_tag.NORMAL)

    layout.assign_sidb(lattice_site(8, 8, 0), sidb_dot_tag.NORMAL)
    layout.assign_sidb(lattice_site(17, 8, 0), sidb_dot_tag.NORMAL)

    layout.assign_sidb(lattice_site(9, 9, 1), sidb_dot_tag.NORMAL)
    layout.assign_sidb(lattice_site(15, 9, 1), sidb_dot_tag.NORMAL)

    layout.assign_sidb(lattice_site(15, 21, 1), sidb_dot_tag.NORMAL)
    layout.assign_sidb(lattice_site(17, 23, 0), sidb_dot_tag.NORMAL)

    layout.assign_sidb(lattice_site(19, 25, 1), sidb_dot_tag.OUTPUT)
    layout.assign_sidb(lattice_site(21, 27, 0), sidb_dot_tag.OUTPUT)

    layout.assign_sidb(lattice_site(23, 29, 1), sidb_dot_tag.NORMAL)
    return layout


def test_siqad_and_gate_skeleton_100() -> None:
    layout = sidb_layout()

    layout.assign_sidb(lattice_site(0, 0, 1), sidb_dot_tag.INPUT)
    layout.assign_sidb(lattice_site(2, 1, 1), sidb_dot_tag.INPUT)

    layout.assign_sidb(lattice_site(20, 0, 1), sidb_dot_tag.INPUT)
    layout.assign_sidb(lattice_site(18, 1, 1), sidb_dot_tag.INPUT)

    layout.assign_sidb(lattice_site(4, 2, 1), sidb_dot_tag.NORMAL)
    layout.assign_sidb(lattice_site(6, 3, 1), sidb_dot_tag.NORMAL)

    layout.assign_sidb(lattice_site(14, 3, 1), sidb_dot_tag.NORMAL)
    layout.assign_sidb(lattice_site(16, 2, 1), sidb_dot_tag.NORMAL)

    layout.assign_sidb(lattice_site(10, 6, 0), sidb_dot_tag.OUTPUT)
    layout.assign_sidb(lattice_site(10, 7, 0), sidb_dot_tag.OUTPUT)

    layout.assign_sidb(lattice_site(10, 9, 1), sidb_dot_tag.NORMAL)

    options: dict[str, Any] = {
        "base": 2,
        "mu_minus": -0.28,
        "design_mode": design_sidb_gates_mode.AUTOMATIC_EXHAUSTIVE_GATE_DESIGNER,
        "termination_cond": termination_condition.ALL_COMBINATIONS_ENUMERATED,
        "canvas": (lattice_site(4, 4, 0), lattice_site(14, 5, 1)),
        "number_of_canvas_sidbs": 1,
        "sim_engine": sidb_simulation_engine.QUICKEXACT,
    }

    reports: list[tuple[str, int, int]] = []
    options["on_progress"] = lambda task, done, total: reports.append((task, done, total))

    stats = design_sidb_gates_stats()
    designed_gates = design_sidb_gates(layout, [create_and_tt()], stats=stats, **options)

    assert len(designed_gates) == 23
    assert "total time" in repr(stats)
    assert reports
    assert reports[-1][1] == reports[-1][2]


def test_nor_gate_111(nor_gate_skeleton: sidb_layout) -> None:
    layout = nor_gate_skeleton
    options: dict[str, Any] = {
        "base": 2,
        "mu_minus": -0.32,
        "design_mode": design_sidb_gates_mode.AUTOMATIC_EXHAUSTIVE_GATE_DESIGNER,
        "termination_cond": termination_condition.ALL_COMBINATIONS_ENUMERATED,
        "canvas": (lattice_site(10, 11, 0), lattice_site(14, 17, 0)),
        "number_of_canvas_sidbs": 3,
        "sim_engine": sidb_simulation_engine.QUICKEXACT,
        "op_condition": operational_condition.REJECT_KINKS,
    }

    designed_gates = design_sidb_gates(layout, [create_nor_tt()], **options)
    assert len(designed_gates) == 44

    options["design_mode"] = design_sidb_gates_mode.PRUNING_ONLY
    designed_gate_candidates = design_sidb_gates(layout, [create_nor_tt()], **options)
    assert len(designed_gate_candidates) == 44

    # tolerate kink states
    options["design_mode"] = design_sidb_gates_mode.AUTOMATIC_EXHAUSTIVE_GATE_DESIGNER
    options["op_condition"] = operational_condition.TOLERATE_KINKS
    designed_gates = design_sidb_gates(layout, [create_nor_tt()], **options)
    assert len(designed_gates) == 175


def test_nor_gate_111_small_canvas(nor_gate_skeleton: sidb_layout) -> None:
    layout = nor_gate_skeleton
    options: dict[str, Any] = {
        "base": 2,
        "mu_minus": -0.32,
        "design_mode": design_sidb_gates_mode.AUTOMATIC_EXHAUSTIVE_GATE_DESIGNER,
        "termination_cond": termination_condition.ALL_COMBINATIONS_ENUMERATED,
    }

    options["canvas"] = (lattice_site(10, 13, 0), lattice_site(14, 17, 0))
    options["number_of_canvas_sidbs"] = 3
    options["sim_engine"] = sidb_simulation_engine.QUICKEXACT

    designed_gates = design_sidb_gates(layout, [create_nor_tt()], **options)
    assert len(designed_gates) == 14


@pytest.mark.parametrize(
    "mode",
    [
        design_sidb_gates_mode.QUICKCELL,
        design_sidb_gates_mode.AUTOMATIC_EXHAUSTIVE_GATE_DESIGNER,
        design_sidb_gates_mode.RANDOM,
        design_sidb_gates_mode.PRUNING_ONLY,
    ],
)
def test_gate_design_timeout(nor_gate_skeleton: sidb_layout, mode: design_sidb_gates_mode) -> None:
    """Every search mode raises TimeoutError without changing its inputs or publishing partial statistics."""
    stats = design_sidb_gates_stats()
    initial_stats = repr(stats)
    initial_dots = nor_gate_skeleton.sidbs()

    with pytest.raises(TimeoutError):
        design_sidb_gates(
            nor_gate_skeleton,
            [create_nor_tt()],
            stats=stats,
            timeout=0,
            design_mode=mode,
            number_of_canvas_sidbs=3,
            termination_cond=termination_condition.ALL_COMBINATIONS_ENUMERATED,
        )

    assert nor_gate_skeleton.sidbs() == initial_dots

    assert repr(stats) == initial_stats


@pytest.fixture
def xnor_skeleton() -> sidb_layout:
    """Return the SiQAD XNOR skeleton with four candidate canvas sites."""
    layout = sidb_layout()
    for x, y in [(0, 0), (2, 1), (20, 0), (18, 1)]:
        layout.assign_sidb(lattice_site(x, y), sidb_dot_tag.INPUT)
    for x, y, z in [(6, 3, 0), (14, 3, 0), (4, 2, 0), (16, 2, 0), (10, 6, 0), (10, 7, 0), (10, 12, 1)]:
        layout.assign_sidb(lattice_site(x, y, z))
    layout.assign_sidb(lattice_site(10, 9), sidb_dot_tag.OUTPUT)
    layout.assign_sidb(lattice_site(10, 10), sidb_dot_tag.OUTPUT)
    return layout


@pytest.mark.parametrize("scenario", ["single", "four", "occupied", "defects", "first"])
def test_gate_design_available_canvas(xnor_skeleton: sidb_layout, scenario: str) -> None:
    """Gate search enumerates available sites, preserves defects, and can stop after its first solution."""
    layout = xnor_skeleton
    if scenario == "occupied":
        layout.assign_sidb(lattice_site(10, 4), sidb_dot_tag.LOGIC)
    if scenario == "defects":
        for x in (11, 12, 13):
            layout.assign_defect(lattice_site(x, 4), sidb_defect(sidb_defect_type.DB))
    options: dict[str, Any] = {
        "base": 2,
        "mu_minus": -0.32,
        "number_of_canvas_sidbs": 1,
        "canvas": (lattice_site(10, 4), lattice_site(10 if scenario in ("single", "first") else 13, 4)),
        "design_mode": design_sidb_gates_mode.RANDOM
        if scenario == "defects"
        else design_sidb_gates_mode.AUTOMATIC_EXHAUSTIVE_GATE_DESIGNER,
        "termination_cond": termination_condition.AFTER_FIRST_SOLUTION
        if scenario == "first"
        else termination_condition.ALL_COMBINATIONS_ENUMERATED,
        "maximal_random_design_attempts": 1,
    }
    stats = design_sidb_gates_stats()
    results = design_sidb_gates(layout, [create_xnor_tt()], stats=stats, **options)
    assert results
    assert len(results) == len(set(results))
    for result in results:
        assert result.num_dots() == layout.num_dots() + 1
        assert result.defects() == layout.defects()
    if scenario == "occupied":
        added_sites = [set(result.sidbs()) - set(layout.sidbs()) for result in results]
        assert all(sites <= {lattice_site(x, 4) for x in (11, 12, 13)} for sites in added_sites)
    else:
        expected = []
        for x in (10, 11, 12, 13) if scenario == "four" else (10,):
            candidate = sidb_layout(layout.get_lattice())
            for site in layout.sidbs():
                candidate.assign_sidb(site, layout.get_dot_tag(site))
            for site, defect in layout.defects():
                candidate.assign_defect(site, defect)
            candidate.assign_sidb(lattice_site(x, 4), sidb_dot_tag.LOGIC)
            expected.append(candidate)
        assert set(results) == set(expected)


def test_gate_design_rejects_empty_specification() -> None:
    """An empty specification fails before the search starts."""
    with pytest.raises(ValueError, match="empty"):
        design_sidb_gates(sidb_layout(), [])


def test_ranked_and_limited_gate_design(xnor_skeleton: sidb_layout) -> None:
    """Rank the four XNOR candidates and stop a separate search after exactly two solutions."""
    assert design_sidb_gates_mode["EXHAUSTIVE"] is design_sidb_gates_mode.AUTOMATIC_EXHAUSTIVE_GATE_DESIGNER
    spec = [create_xnor_tt()]
    options: dict[str, Any] = {
        "base": 2,
        "mu_minus": -0.32,
        "design_mode": design_sidb_gates_mode.EXHAUSTIVE,
        "canvas": (lattice_site(10, 4), lattice_site(13, 4)),
        "available_threads": 2,
    }
    stats = design_sidb_gates_stats()
    criterion = gate_ordering_criterion(gate_ordering_metric.MINIMUM_GROUND_STATE_ISOLATION)
    ranked = design_sidb_gates(
        xnor_skeleton,
        spec,
        stats=stats,
        termination_cond=termination_condition.ALL_COMBINATIONS_ENUMERATED,
        post_design_process=[criterion],
        **options,
    )
    assert len(set(ranked)) == stats.number_of_layouts == 4
    assert stats.pruning_total <= stats.time_total
    assert stats.sim_engine == sidb_simulation_engine.QUICKEXACT

    limited = design_sidb_gates(
        xnor_skeleton,
        spec,
        termination_cond=termination_condition.OBTAINED_N_SOLUTIONS,
        maximum_number_of_solutions=2,
        **options,
    )
    assert len(limited) == len(set(limited)) == 2
    assert set(limited) <= set(ranked)

    marker = lattice_site(100, 100)
    retained: list[tuple[sidb_layout, sidb_simulation_result]] = []

    def canvas_position(gate: sidb_layout, results: Sequence[sidb_simulation_result]) -> float:
        """Score the added canvas site.

        Returns:
            The site's x-coordinate.
        """
        assert len(results) == 4
        (site,) = set(gate.sidbs()) - set(xnor_skeleton.sidbs())
        gate.assign_sidb(marker)
        results[0].charge_distributions = []
        results[0].algorithm_name = "retained"
        retained.append((gate, results[0]))
        return float(site.x)

    custom = gate_ordering_criterion(gate_ordering_metric.CUSTOM, custom_score=canvas_position)
    ordered = design_sidb_gates(
        xnor_skeleton,
        spec,
        termination_cond=termination_condition.ALL_COMBINATIONS_ENUMERATED,
        post_design_process=[custom, criterion],
        **options,
    )
    assert [set(gate.sidbs()) - set(xnor_skeleton.sidbs()) for gate in ordered] == [
        {lattice_site(x, 4)} for x in (13, 12, 11, 10)
    ]
    assert len(retained) == len(ordered)
    assert all(marker in gate.sidbs() and result.algorithm_name == "retained" for gate, result in retained)


@pytest.mark.parametrize("raise_error", [False, True])
def test_custom_gate_score_propagates_errors(xnor_skeleton: sidb_layout, *, raise_error: bool) -> None:
    """Worker failures propagate to the caller without publishing partial design statistics."""

    def score(_gate: sidb_layout, _results: Sequence[sidb_simulation_result]) -> float:
        """Return an invalid score or raise an exception in the worker.

        Returns:
            A NaN score.

        Raises:
            RuntimeError: When testing propagation of Python exceptions.
        """
        if raise_error:
            msg = "score callback failed"
            raise RuntimeError(msg)
        return float("nan")

    stats = design_sidb_gates_stats()
    with pytest.raises(
        RuntimeError if raise_error else ValueError, match="score callback failed" if raise_error else "NaN"
    ):
        design_sidb_gates(
            xnor_skeleton,
            [create_xnor_tt()],
            base=2,
            mu_minus=-0.32,
            canvas=(lattice_site(10, 4), lattice_site(13, 4)),
            available_threads=2,
            termination_cond=termination_condition.ALL_COMBINATIONS_ENUMERATED,
            post_design_process=[gate_ordering_criterion(gate_ordering_metric.CUSTOM, custom_score=score)],
            stats=stats,
        )
    assert stats.number_of_layouts == 0


@pytest.mark.parametrize("first_solution", [False, True])
def test_quickcell_nor_design(nor_gate_skeleton: sidb_layout, *, first_solution: bool) -> None:
    """QuickCell enumerates the NOR canvas or stops after finding one valid gate."""
    results = design_sidb_gates(
        nor_gate_skeleton,
        [create_nor_tt()],
        base=2,
        mu_minus=-0.32,
        design_mode=design_sidb_gates_mode.QUICKCELL,
        canvas=(lattice_site(10, 13), lattice_site(15, 17)),
        number_of_canvas_sidbs=3,
        termination_cond=termination_condition.AFTER_FIRST_SOLUTION
        if first_solution
        else termination_condition.ALL_COMBINATIONS_ENUMERATED,
    )
    if first_solution:
        assert 0 < len(results) <= 3
    else:
        assert len(results) == 3
    assert len(set(results)) == len(results)
    assert all(result.num_dots() == nor_gate_skeleton.num_dots() + 3 for result in results)
