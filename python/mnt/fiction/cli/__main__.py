# Copyright (c) 2018 - 2023 Marcel Walter
# Copyright (c) 2023 - present Chair for Design Automation, Technical University of Munich
# All rights reserved.
#
# SPDX-License-Identifier: MIT
#
# Licensed under the MIT License

"""Runs the ``fiction`` shell as ``python -m mnt.fiction.cli``."""

from __future__ import annotations

import sys

from mnt.fiction.cli.app import main

if __name__ == "__main__":
    sys.exit(main())
