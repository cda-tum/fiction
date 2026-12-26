# Copyright (c) 2018 - 2023 Marcel Walter
# Copyright (c) 2023 - present Chair for Design Automation, Technical University of Munich
# All rights reserved.
#
# SPDX-License-Identifier: MIT
#
# Licensed under the MIT License

from __future__ import annotations

import math

import pytest

from mnt.pyfiction.sidb.model import (
    defect_extent,
    is_charged_defect_type,
    is_negatively_charged_defect,
    is_neutral_defect_type,
    is_neutrally_charged_defect,
    is_positively_charged_defect,
    sidb_defect,
    sidb_defect_type,
)


def test_default_arguments() -> None:
    defect = sidb_defect(sidb_defect_type.DB)

    assert defect.type == sidb_defect_type.DB
    assert defect.charge == 0
    assert defect.epsilon_r == 0.0
    assert defect.lambda_tf == 0.0


@pytest.mark.parametrize("value", [-1.0, -math.inf, math.nan])
def test_defect_rejects_invalid_permittivity(value: float) -> None:
    """Relative permittivity must be nonnegative."""
    with pytest.raises(ValueError, match="relative_permittivity"):
        sidb_defect(relative_permittivity=value)


@pytest.mark.parametrize("value", [-1.0, -math.inf, math.nan])
def test_defect_rejects_invalid_screening_distance(value: float) -> None:
    """The screening distance must be nonnegative."""
    with pytest.raises(ValueError, match="screening_distance"):
        sidb_defect(screening_distance=value)


@pytest.mark.parametrize("value", [-0.0, 0.0, math.inf])
def test_defect_accepts_nonnegative_parameters(value: float) -> None:
    """Zero and positive infinity are valid at the model boundary."""
    defect = sidb_defect(relative_permittivity=value, screening_distance=value)
    assert defect.epsilon_r == value
    assert defect.lambda_tf == value


@pytest.mark.parametrize("kind", list(sidb_defect_type))
def test_defect_type_classification(kind: sidb_defect_type) -> None:
    """Every bound defect type selects its documented default extent."""
    defect = sidb_defect(kind)
    charged = kind in (sidb_defect_type.DB, sidb_defect_type.SI_VACANCY)
    neutral = not charged and kind != sidb_defect_type.NONE
    assert is_charged_defect_type(defect) is charged
    assert is_neutral_defect_type(defect) is neutral
    assert defect_extent(defect, None, None) == ((26, 13) if charged else (1, 0) if neutral else (0, 0))


@pytest.mark.parametrize("charge", [-2, 0, 2])
def test_explicit_defect_charge(charge: int) -> None:
    """Electric charge overrides a neutral defect type and selects the matching extent."""
    defect = sidb_defect(sidb_defect_type.UNKNOWN, charge, 5.0, 4.0)
    assert (defect.charge, defect.epsilon_r, defect.lambda_tf) == (charge, 5.0, 4.0)
    assert is_negatively_charged_defect(defect) is (charge < 0)
    assert is_positively_charged_defect(defect) is (charge > 0)
    assert is_neutrally_charged_defect(defect) is (charge == 0)
    assert defect_extent(defect, (1, 1), (1, 0)) == ((1, 1) if charge else (1, 0))


@pytest.mark.parametrize(
    "arguments",
    [
        (sidb_defect_type.DB, -1, 2.0, 4.0),
        (sidb_defect_type.UNKNOWN, -5, 2.0, 4.0),
        (sidb_defect_type.UNKNOWN, -1, 5.0, 4.0),
        (sidb_defect_type.UNKNOWN, -1, 2.0, 5.0),
        (sidb_defect_type.UNKNOWN, -1, 2.0, 4.0),
    ],
)
def test_defect_equality(arguments: tuple[sidb_defect_type, int, float, float]) -> None:
    """Equality compares type, charge, permittivity, and screening distance."""
    defect = sidb_defect(sidb_defect_type.UNKNOWN, -1, 2.0, 4.0)
    other = sidb_defect(*arguments)
    expected = arguments == (sidb_defect_type.UNKNOWN, -1, 2.0, 4.0)
    assert (defect == other) is expected
    assert (defect != other) is not expected


def test_equal_defects_share_a_hash() -> None:
    """Equal defects hash alike, so sets and dictionaries treat them as one key."""
    defect = sidb_defect(sidb_defect_type.DB, -1, 5.6, 5.0)
    equal = sidb_defect(sidb_defect_type.DB, -1, 5.6, 5.0)
    assert hash(defect) == hash(equal)
    assert len({defect, equal}) == 1
    assert {defect: "found"}[equal] == "found"
    assert hash(sidb_defect(relative_permittivity=-0.0)) == hash(sidb_defect(relative_permittivity=0.0))
