# Copyright (c) 2018 - 2023 Marcel Walter
# Copyright (c) 2023 - present Chair for Design Automation, Technical University of Munich
# All rights reserved.
#
# SPDX-License-Identifier: MIT
#
# Licensed under the MIT License

"""Tests for the parameter space shared by the parameter domains."""

from __future__ import annotations

from mnt.pyfiction.sidb.simulation import parameter_point, sweep_parameter


def test_parameter_point_extreme_values() -> None:
    nan = float("nan")
    points = {parameter_point([value]) for value in (1e300, 2e300, -1e300, float("inf"), -float("inf"), nan)}
    assert len(points) == 6
    assert parameter_point([nan]) in points


def test_sweep_parameter_lives_in_simulation_module() -> None:
    assert sweep_parameter.__module__ == "mnt.pyfiction.sidb.simulation"
    assert parameter_point.__module__ == "mnt.pyfiction.sidb.simulation"
