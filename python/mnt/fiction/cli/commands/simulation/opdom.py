# Copyright (c) 2018 - 2023 Marcel Walter
# Copyright (c) 2023 - present Chair for Design Automation, Technical University of Munich
# All rights reserved.
#
# SPDX-License-Identifier: MIT
#
# Licensed under the MIT License

"""Operational domains of the shell's active SiDB layout."""

from __future__ import annotations

from typing import TYPE_CHECKING

from mnt.fiction.cli.commands.simulation._common import _active_sidb_layout
from mnt.fiction.cli.opdom import domain_arguments, run_domain
from mnt.fiction.cli.opdom_plotting import validate_outputs
from mnt.fiction.cli.registry import Category, command

if TYPE_CHECKING:
    import argparse

    from mnt.fiction.cli.registry import Result
    from mnt.fiction.cli.session import Session


@command(
    "opdom",
    Category.SIMULATION,
    domain_arguments,
    inputs="Active SiDB layout; gate checks also use the active truth table.",
    example='read and.sqd; tt -e "(ab)"; opdom domain.csv',
)
def opdom(session: Session, args: argparse.Namespace) -> Result:
    """Preview the operational domain of the active SiDB gate and optionally save CSV or plots.

    The domain is the set of parameter points where the gate implements the expected functions.
    Grid search is the default. Adaptive sampling uses up to N distinct points. Random sampling,
    flood fill and contour tracing start from N random draws. The x and y axes sweep epsilon_r
    and lambda_tf by default. Use -z for a third axis.
    """
    validate_outputs(args, session)
    layout = _active_sidb_layout(session)
    fallback = None if args.gate or args.table or args.expression else [session.truth_tables.current()]
    return run_domain(layout, session, args, fallback)
