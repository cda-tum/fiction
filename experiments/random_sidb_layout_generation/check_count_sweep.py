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
    command = [sys.argv[1], "--lower", "1", "--upper", "5", "--num_layouts", "1"]
    for step, counts in (("2", {1, 3, 5}), ("18446744073709551615", {1})):
        output = Path(root) / step
        subprocess.run(  # ruff: ignore[subprocess-without-shell-equals-true] - locally built experiment
            [*command, "--step", step, "--folder_name", f"{output}/"],
            check=True,
            timeout=10,
        )
        assert {path.name for path in output.iterdir()} == {f"number_sidbs_{count}" for count in counts}

    for option, value in (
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
