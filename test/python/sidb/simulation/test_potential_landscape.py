# Copyright (c) 2018 - 2023 Marcel Walter
# Copyright (c) 2023 - present Chair for Design Automation, Technical University of Munich
# All rights reserved.
#
# SPDX-License-Identifier: MIT
#
# Licensed under the MIT License

"""Tests for ``potential_landscape``."""

from __future__ import annotations

import math
from typing import Any

import pytest

from mnt.pyfiction.sidb import charge_distribution, lattice_site, sidb_dot_tag, sidb_layout
from mnt.pyfiction.sidb.model import sidb_charge_state, sidb_defect, sidb_defect_type
from mnt.pyfiction.sidb.simulation import charge_transition_threshold_bounds, potential_landscape


def three_sidbs() -> sidb_layout:
    layout = sidb_layout()
    layout.assign_sidb(lattice_site(0, 0, 0), sidb_dot_tag.NORMAL)
    layout.assign_sidb(lattice_site(5, 0, 0), sidb_dot_tag.NORMAL)
    layout.assign_sidb(lattice_site(7, 0, 0), sidb_dot_tag.NORMAL)
    return layout


def test_geometry_and_potentials() -> None:
    layout = three_sidbs()
    landscape = potential_landscape(layout, base=2, mu_minus=-0.32, epsilon_r=5.6, lambda_tf=5.0)

    assert landscape.num_sidbs() == 3
    assert landscape.get_layout() == layout
    assert landscape.params().base == 2
    assert landscape.defects() == []

    assert landscape.nm_distance(0, 1) == pytest.approx(1.92, abs=1e-5)
    assert landscape.nm_distance(1, 2) == pytest.approx(0.768, abs=1e-5)
    assert landscape.nm_distance(1, 1) == 0.0
    assert landscape.chargeless_potential(1, 1) == 0.0
    assert landscape.chargeless_potential(0, 1) == landscape.chargeless_potential(1, 0)
    assert landscape.chargeless_potential(1, 2) > landscape.chargeless_potential(0, 1)
    assert landscape.chargeless_potential(1, 2) == pytest.approx(landscape.chargeless_potential_at_distance(0.768))
    assert landscape.local_external_potential(0) == 0.0
    assert landscape.local_potential_caused_by_defects(0) == 0.0

    thresholds = landscape.effective_charge_transition_thresholds(0)
    assert thresholds[charge_transition_threshold_bounds.NEGATIVE_UPPER_BOUND.value] == pytest.approx(0.32, abs=1e-5)
    assert thresholds[charge_transition_threshold_bounds.POSITIVE_LOWER_BOUND.value] == pytest.approx(0.91, abs=1e-5)


def test_energies_and_validity() -> None:
    layout = three_sidbs()
    landscape = potential_landscape(layout, base=2, mu_minus=-0.32, epsilon_r=5.6, lambda_tf=5.0)

    all_negative = landscape.evaluate(charge_distribution(layout))
    all_neutral = landscape.evaluate(charge_distribution(layout, sidb_charge_state.NEUTRAL))

    assert all_neutral.energy() == 0.0
    assert all_negative.energy() > 0.0
    assert landscape.energy(all_negative) == pytest.approx(all_negative.energy())
    assert not landscape.is_physically_valid(all_negative)  # the two close SiDBs cannot both be negative
    assert not landscape.is_physically_valid(all_neutral)  # the isolated SiDB has to be negative

    ground = charge_distribution(layout)
    ground.assign_charge_state(lattice_site(5, 0, 0), sidb_charge_state.NEUTRAL)
    ground = landscape.evaluate(ground)

    assert landscape.is_physically_valid(ground)
    assert 0.0 < ground.energy() < all_negative.energy()

    local_potentials = landscape.local_potentials(ground)
    assert len(local_potentials) == 3
    assert local_potentials[1] < 0.0  # the neutral SiDB sits between two negative ones

    internal = landscape.local_internal_potentials(ground)
    assert len(internal) == 3
    assert internal == pytest.approx(local_potentials)  # no external potential applied


def test_external_potentials() -> None:
    layout = three_sidbs()
    options: dict[str, Any] = {"base": 2, "mu_minus": -0.32, "epsilon_r": 5.6, "lambda_tf": 5.0}
    plain = potential_landscape(layout, **options)
    shifted = potential_landscape(
        layout, local_external_potential={lattice_site(0, 0, 0): 0.1}, global_external_potential=0.2, **options
    )

    assert shifted.local_external_potential(0) == pytest.approx(0.3)
    assert shifted.local_external_potential(1) == pytest.approx(0.2)

    all_negative = charge_distribution(layout)
    assert shifted.energy(all_negative) < plain.energy(all_negative)


def test_charged_defect_requires_permittivity() -> None:
    """Validate the defect when constructing the landscape, even with a valid surface permittivity."""
    layout = three_sidbs()
    site = lattice_site(1, 1, 0)
    layout.assign_defect(site, sidb_defect(sidb_defect_type.DB, -1))
    with pytest.raises(ValueError, match="permittivity"):
        potential_landscape(layout, epsilon_r=5.6)

    layout.assign_defect(site, sidb_defect(sidb_defect_type.DB))
    assert potential_landscape(layout).local_potential_caused_by_defects(0) == 0.0


def test_charged_defect() -> None:
    layout = sidb_layout()
    layout.assign_sidb(lattice_site(0, 0, 0), sidb_dot_tag.NORMAL)
    layout.assign_sidb(lattice_site(3, 0, 0), sidb_dot_tag.NORMAL)
    layout.assign_defect(lattice_site(1, 1, 0), sidb_defect(sidb_defect_type.SI_VACANCY, -1, 5.6, 5.0))
    layout.assign_defect(lattice_site(6, 1, 0), sidb_defect(sidb_defect_type.SILOXANE, 0))  # neutral, does not enter

    landscape = potential_landscape(layout, base=2, mu_minus=-0.32, epsilon_r=5.6, lambda_tf=5.0)

    assert len(landscape.defects()) == 1
    assert landscape.local_potential_caused_by_defects(0) < 0.0
    assert landscape.local_potential_caused_by_defects(0) < landscape.local_potential_caused_by_defects(1)

    neutral = charge_distribution(layout, sidb_charge_state.NEUTRAL)
    assert landscape.local_internal_potentials(neutral)[0] == pytest.approx(
        landscape.local_potential_caused_by_defects(0)
    )

    # a negative defect makes the neutral distribution more attractive than the negative one
    assert landscape.energy(charge_distribution(layout)) > landscape.energy(neutral)


def test_input_boundaries() -> None:
    """Landscape queries reject missing indices and distributions over different sites."""
    for landscape in (potential_landscape(sidb_layout()), potential_landscape(three_sidbs())):
        index = landscape.num_sidbs()
        with pytest.raises(IndexError):
            landscape.nm_distance(0, index)
        with pytest.raises(IndexError):
            landscape.nm_distance(index, 0)
        with pytest.raises(IndexError):
            landscape.chargeless_potential(0, index)
        with pytest.raises(IndexError):
            landscape.local_external_potential(index)
        with pytest.raises(IndexError):
            landscape.local_potential_caused_by_defects(index)
        with pytest.raises(IndexError):
            landscape.effective_charge_transition_thresholds(index)
    landscape = potential_landscape(three_sidbs())
    other = three_sidbs()
    other.assign_sidb(lattice_site(7, 0, 0), sidb_dot_tag.EMPTY)
    other.assign_sidb(lattice_site(8, 0, 0), sidb_dot_tag.NORMAL)
    for cd in (charge_distribution(), charge_distribution(other)):
        with pytest.raises(ValueError, match="SiDB sites"):
            landscape.local_internal_potentials(cd)
        with pytest.raises(ValueError, match="SiDB sites"):
            landscape.local_potentials(cd)
        with pytest.raises(ValueError, match="SiDB sites"):
            landscape.energy(cd)
        with pytest.raises(ValueError, match="SiDB sites"):
            landscape.is_physically_valid(cd)
        with pytest.raises(ValueError, match="SiDB sites"):
            landscape.evaluate(cd)


@pytest.mark.parametrize(
    ("charges", "external"),
    [((-1, -1), 0.0), ((-1, 1), 0.0), ((0, -1), 0.2)],
)
def test_screened_coulomb_energy(charges: tuple[int, int], external: float) -> None:
    """Energy and local potentials agree with independently evaluated screened Coulomb terms."""
    layout = sidb_layout()
    for x in (0, 5):
        layout.assign_sidb(lattice_site(x, 0))
    landscape = potential_landscape(layout, global_external_potential=external)
    distance = 5 * 0.384
    coupling = 8.987552e9 * 1.6021766e-19 / (5.6 * distance * 1e-9) * math.exp(-distance / 5.0)
    states = {-1: sidb_charge_state.NEGATIVE, 0: sidb_charge_state.NEUTRAL, 1: sidb_charge_state.POSITIVE}
    distribution = charge_distribution(layout)
    for index, charge in enumerate(charges):
        distribution.assign_charge_state_by_index(index, states[charge])
    assert landscape.chargeless_potential(0, 1) == pytest.approx(coupling, rel=1e-12)
    assert landscape.local_potentials(distribution) == pytest.approx(
        [charges[1] * coupling + external, charges[0] * coupling + external], rel=1e-12
    )
    expected_energy = charges[0] * charges[1] * coupling + sum(charges) * external
    assert landscape.energy(distribution) == pytest.approx(expected_energy, abs=1e-12)
    assert landscape.evaluate(distribution).energy() == pytest.approx(expected_energy, abs=1e-12)
