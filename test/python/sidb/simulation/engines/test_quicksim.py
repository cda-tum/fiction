# Copyright (c) 2018 - 2023 Marcel Walter
# Copyright (c) 2023 - present Chair for Design Automation, Technical University of Munich
# All rights reserved.
#
# SPDX-License-Identifier: MIT
#
# Licensed under the MIT License

"""Tests for ``quicksim``."""

from __future__ import annotations

import threading
import time
from typing import Any

import pytest

from mnt.pyfiction.sidb import lattice, lattice_site, sidb_dot_tag, sidb_layout
from mnt.pyfiction.sidb.model import sidb_charge_state, sidb_defect, sidb_defect_type
from mnt.pyfiction.sidb.simulation.engines import quicksim


def test_perturber_and_sidb_pair() -> None:
    """QuickSim finds the H-Si(100)-2x1 ground state."""

    layout = sidb_layout()
    layout.assign_sidb(lattice_site(0, 0, 1), sidb_dot_tag.NORMAL)
    layout.assign_sidb(lattice_site(4, 0, 1), sidb_dot_tag.NORMAL)
    layout.assign_sidb(lattice_site(6, 0, 1), sidb_dot_tag.NORMAL)

    options: dict[str, Any] = {"base": 3, "mu_minus": -0.32, "epsilon_r": 5.6, "lambda_tf": 5.0}
    options["iteration_steps"] = 80
    options["alpha"] = 0.7

    result = quicksim(layout, **options)

    assert result is not None
    assert result.algorithm_name == "QuickSim"
    assert result.layout == layout
    assert len(result.charge_distributions) <= 80

    groundstate = result.groundstates()[0]

    assert groundstate.get_charge_state(lattice_site(0, 0, 1)) == sidb_charge_state.NEGATIVE
    assert groundstate.get_charge_state(lattice_site(4, 0, 1)) == sidb_charge_state.NEUTRAL
    assert groundstate.get_charge_state(lattice_site(6, 0, 1)) == sidb_charge_state.NEGATIVE


def test_perturber_and_sidb_pair_111() -> None:
    """QuickSim finds the H-Si(111)-1x1 ground state and honors its timeout."""

    layout = sidb_layout(lattice.si_111_1x1())
    layout.assign_sidb(lattice_site(0, 0, 0), sidb_dot_tag.NORMAL)
    layout.assign_sidb(lattice_site(1, 0, 0), sidb_dot_tag.NORMAL)
    layout.assign_sidb(lattice_site(2, 0, 0), sidb_dot_tag.NORMAL)
    layout.assign_sidb(lattice_site(3, 0, 0), sidb_dot_tag.NORMAL)

    options: dict[str, Any] = {"base": 3, "mu_minus": -0.32, "epsilon_r": 5.6, "lambda_tf": 5.0}
    options["mu_minus"] = -0.32
    options["iteration_steps"] = 80
    options["alpha"] = 0.7

    result = quicksim(layout, **options)

    assert result is not None
    assert result.algorithm_name == "QuickSim"

    groundstate = result.groundstates()

    assert len(groundstate) == 1

    assert groundstate[0].get_charge_state(lattice_site(0, 0, 0)) == sidb_charge_state.NEGATIVE
    assert groundstate[0].get_charge_state(lattice_site(1, 0, 0)) == sidb_charge_state.NEUTRAL
    assert groundstate[0].get_charge_state(lattice_site(2, 0, 0)) == sidb_charge_state.NEUTRAL
    assert groundstate[0].get_charge_state(lattice_site(3, 0, 0)) == sidb_charge_state.NEGATIVE

    # test timeout
    options["timeout"] = 1
    options["iteration_steps"] = 10000
    options["number_threads"] = 1

    # should return None since no solution can be found in 1 millisecond.
    assert quicksim(layout, **options) is None


def test_charged_defects_are_not_supported() -> None:
    """QuickSim rejects layouts with charged defects."""

    layout = sidb_layout()
    layout.assign_sidb(lattice_site(0, 0, 0), sidb_dot_tag.NORMAL)
    layout.assign_sidb(lattice_site(4, 0, 0), sidb_dot_tag.NORMAL)
    layout.assign_defect(lattice_site(2, 2, 0), sidb_defect(sidb_defect_type.SI_VACANCY, -1))

    assert quicksim(layout) is None


def test_quicksim_reports_progress_from_worker_threads() -> None:
    """The iterations are reported by the worker threads, which needs the GIL released during the call."""
    layout = sidb_layout()
    layout.assign_sidb(lattice_site(0, 0))
    layout.assign_sidb(lattice_site(1, 0))

    iteration_steps = 8
    reports: list[tuple[str, int, int]] = []
    threads: set[int] = set()
    workers = []

    def on_progress(task: str, done: int, total: int) -> None:
        threads.add(threading.get_ident())
        reports.append((task, done, total))

    def on_worker_progress(*report: Any) -> None:
        if not workers:
            # Let the 100 ms reporting interval elapse before the first iteration completes.
            time.sleep(0.11)
        workers.append(report)

    result = quicksim(
        layout,
        iteration_steps=iteration_steps,
        number_threads=2,
        on_progress=on_progress,
        on_worker_progress=on_worker_progress,
    )

    assert result is not None
    iterations = [(done, total) for task, done, total in reports if task == "iterations"]
    assert iterations[0] == (0, iteration_steps)
    assert iterations == sorted(iterations)
    assert iterations[-1] == (iteration_steps, iteration_steps)
    # a worker thread reported in between, so the calling thread cannot have held the GIL
    assert len(threads) > 1

    final = {worker: (done, total) for worker, count, description, done, total, active in workers if not active}
    assert set(final) == {0, 1}
    assert sum(done for done, total in final.values()) == iteration_steps
    assert all(done == total for done, total in final.values())
    assert all(count == 2 for worker, count, *rest in workers)


@pytest.mark.parametrize(("nonempty", "iterations"), [(False, 80), (False, 0), (True, 0)])
def test_quicksim_no_search_result(*, nonempty: bool, iterations: int) -> None:
    """Empty layouts and zero iterations return None without a fabricated charge distribution."""
    layout = sidb_layout()
    if nonempty:
        layout.assign_sidb(lattice_site())
    assert quicksim(layout, base=2, iteration_steps=iterations) is None


@pytest.mark.parametrize("threads", [1, 2, 4])
def test_single_sidb_thread_counts(threads: int) -> None:
    """Each worker count finds the isolated negative SiDB and one distinct ground state."""
    layout = sidb_layout()
    layout.assign_sidb(lattice_site(1, 3))
    result = quicksim(layout, base=2, number_threads=threads, iteration_steps=8)
    assert result is not None
    assert result.charge_distributions
    assert all(cd.charge_states() == [sidb_charge_state.NEGATIVE] for cd in result.charge_distributions)
    assert len(result.groundstates()) == 1
