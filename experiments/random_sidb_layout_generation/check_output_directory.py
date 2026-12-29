# Copyright (c) 2018 - 2023 Marcel Walter
# Copyright (c) 2023 - present Chair for Design Automation, Technical University of Munich
# All rights reserved.
#
# SPDX-License-Identifier: MIT
#
# Licensed under the MIT License

"""Run python check_output_directory.py <random_sidb_layout_generation executable>."""

from __future__ import annotations

import subprocess
import sys
from pathlib import Path
from tempfile import TemporaryDirectory

with TemporaryDirectory() as root:
    output = Path(root) / "my layouts"
    batch = output / "number_sidbs_1"
    command = [sys.argv[1], "--lower", "1", "--upper", "1", "--num_layouts", "1", "--folder_name"]
    for folder in (str(output), f"{output}/"):
        subprocess.run([*command, folder], check=True, timeout=10)  # ruff: ignore[subprocess-without-shell-equals-true] - locally built experiment
        assert (batch / "sqd" / "layout_0.sqd").is_file()
        assert (batch / "loc").is_dir()
        assert list(Path(root).iterdir()) == [output]
        (batch / "sqd" / "layout_0.sqd").unlink()
        (batch / "loc").rmdir()

    # A regular file in place of a directory must fail the run.
    (batch / "loc").touch()
    result = subprocess.run([*command, str(output)], check=False, timeout=10)  # ruff: ignore[subprocess-without-shell-equals-true] - locally built experiment
    assert result.returncode > 0

    # There is only one layout with zero SiDBs. It cannot support positive charges.
    for mode, generated in (("ALLOWED", 1), ("MAY_OCCUR", 0)):
        output = Path(root) / mode
        result = subprocess.run(  # ruff: ignore[subprocess-without-shell-equals-true] - locally built experiment
            [
                sys.argv[1],
                "--lower",
                "0",
                "--upper",
                "0",
                "--num_layouts",
                "2",
                "--positive_charges",
                mode,
                "--folder_name",
                str(output),
            ],
            check=False,
            capture_output=True,
            text=True,
            timeout=10,
        )
        assert result.returncode > 0
        assert f"{generated} of 2" in result.stderr
        assert len(list((output / "number_sidbs_0" / "sqd").glob("*.sqd"))) == generated
