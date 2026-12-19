# Copyright (c) 2018 - 2023 Marcel Walter
# Copyright (c) 2023 - present Chair for Design Automation, Technical University of Munich
# All rights reserved.
#
# SPDX-License-Identifier: MIT
#
# Licensed under the MIT License

"""Tests for sampled defect influence and its NumPy snapshot."""

from __future__ import annotations

from typing import TYPE_CHECKING

import pytest

from mnt.pyfiction.sidb import lattice_site, sidb_layout
from mnt.pyfiction.sidb.io import read_sqd_layout
from mnt.pyfiction.sidb.model import sidb_defect, sidb_defect_type
from mnt.pyfiction.sidb.simulation.defects import (
    defect_influence_domain,
    defect_influence_grid_search,
    defect_influence_status,
)
from mnt.pyfiction.synthesis import create_or_tt

if TYPE_CHECKING:
    from pathlib import Path


def test_defect_influence_to_numpy() -> None:
    """Preserve signed lattice coordinates, both basis sites and only the recorded flags."""
    np = pytest.importorskip("numpy")
    domain = defect_influence_domain()
    sites, influential = domain.to_numpy()
    assert sites.shape == (0, 3)
    assert influential.shape == (0,)

    domain[lattice_site(-2, -3, 0)] = defect_influence_status.INFLUENTIAL
    domain[lattice_site(-2, -3, 1)] = defect_influence_status.NON_INFLUENTIAL
    with pytest.raises(KeyError):
        domain[lattice_site(0, 0, 0)]
    sites, influential = domain.to_numpy()
    assert len(domain) == 2
    del domain
    assert sites.shape == (2, 3)
    assert sites.dtype == np.int32
    assert influential.shape == (2,)
    assert influential.dtype == np.bool_
    assert sorted(zip(sites.tolist(), influential.tolist(), strict=True)) == [
        ([-2, -3, 0], True),
        ([-2, -3, 1], False),
    ]
    del influential
    assert sorted(sites.tolist()) == [[-2, -3, 0], [-2, -3, 1]]


def test_defect_grid_numpy_matches_lookups(resources_dir: Path) -> None:
    """Compare native lookups with every exported sample in a sparse gate scan."""
    pytest.importorskip("numpy")
    layout = read_sqd_layout(str(resources_dir / "siqad_or_gate.sqd"))
    defect = sidb_defect(sidb_defect_type.DB, -1, 5.6, 5.0)
    domain = defect_influence_grid_search(
        layout, defect, spec=[create_or_tt()], additional_scanning_area=(1, 1), step_size=3
    )
    sites, flags = domain.to_numpy()
    assert len(domain) == len(sites) > 0
    assert len({tuple(site) for site in sites.tolist()}) == len(domain)
    for (x, y, z), flag in zip(sites.tolist(), flags.tolist(), strict=True):
        assert x % 3 == (2 * y + z) % 3 == 0
        assert flag == (domain[lattice_site(x, y, z)] == defect_influence_status.INFLUENTIAL)


def test_ground_state_scan_and_invalid_options() -> None:
    """An empty layout has no influential positions and invalid scans raise ValueError."""
    layout = sidb_layout()
    defect = sidb_defect(sidb_defect_type.DB, -1, 5.6, 5.0)
    domain = defect_influence_grid_search(layout, defect, additional_scanning_area=(0, 0))
    assert domain[lattice_site(0, 0, 0)] == defect_influence_status.NON_INFLUENTIAL
    with pytest.raises(ValueError, match="step_size"):
        defect_influence_grid_search(layout, defect, step_size=0)
    with pytest.raises(ValueError, match="spec"):
        defect_influence_grid_search(layout, defect, spec=[])
    with pytest.raises(ValueError, match="additional_scanning_area"):
        defect_influence_grid_search(layout, defect, additional_scanning_area=(-1, 0))
