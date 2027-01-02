# Copyright (c) 2018 - 2023 Marcel Walter
# Copyright (c) 2023 - present Chair for Design Automation, Technical University of Munich
# All rights reserved.
#
# SPDX-License-Identifier: MIT
#
# Licensed under the MIT License

"""Run python check_count_sweep.py <random_sidb_layout_generation executable>."""

from __future__ import annotations

import subprocess
import sys
from pathlib import Path
from tempfile import TemporaryDirectory

with TemporaryDirectory() as root:
    generator = [sys.argv[1], "--num_layouts", "1"]
    command = [*generator, "--lower", "1", "--upper", "5"]
    for step, counts in (("2", {1, 3, 5}), ("18446744073709551615", {1})):
        output = Path(root) / step
        subprocess.run(  # ruff: ignore[subprocess-without-shell-equals-true] - locally built experiment
            [*command, "--SE_x", "+20", "--step", step, "--folder_name", f"{output}/"],
            check=True,
            timeout=10,
        )
        assert {path.name for path in output.iterdir()} == {f"number_sidbs_{count}" for count in counts}

    for mode, count in (("ALLOWED", "1"), ("FORBIDDEN", "1"), ("MAY_OCCUR", "2")):
        output = Path(root) / mode
        # The two SiDBs on a single dimer allow positive charges.
        corners = ["--NW_x", "-3", "--NW_y", "-2", "--SE_x", "-3", "--SE_y", "-1"]
        batch = [*generator, *corners, "--lower", count, "--upper", count]
        subprocess.run(  # ruff: ignore[subprocess-without-shell-equals-true] - locally built experiment
            [*batch, "--positive_charges", mode, "--folder_name", f"{output}/"],
            check=True,
            timeout=10,
        )
        assert (output / f"number_sidbs_{count}" / "sqd" / "layout_0.sqd").is_file()

    for option, value in (
        ("--positve_charges", "ALLOWED"),
        ("--folder_name", "--upper"),
        ("--positive_charges", "ALLOWD"),
        ("--NW_x", "0tail"),
        ("--NW_y", "-1.2"),
        ("--SE_x", "2147483648"),
        ("--SE_y", "2x"),
        ("--step", "0"),
        ("--step", "-1"),
        ("--lower", "6"),
        ("--upper", "2x"),
        ("--num_layouts", "0"),
        ("--step", "18446744073709551616"),
    ):
        output = Path(root) / "invalid"
        result = subprocess.run(  # ruff: ignore[subprocess-without-shell-equals-true] - locally built experiment
            [*command, option, value, "--folder_name", f"{output}/"],
            check=False,
            timeout=5,
            stdout=subprocess.DEVNULL,
        )
        assert result.returncode > 0
        assert not output.exists()
