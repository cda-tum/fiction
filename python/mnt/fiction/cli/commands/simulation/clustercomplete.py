# Copyright (c) 2018 - 2023 Marcel Walter
# Copyright (c) 2023 - present Chair for Design Automation, Technical University of Munich
# All rights reserved.
#
# SPDX-License-Identifier: MIT
#
# Licensed under the MIT License

"""The clustercomplete command."""

from __future__ import annotations

from typing import TYPE_CHECKING, Any

from mnt.fiction.cli.commands.simulation._common import _active_sidb_layout, _store_result
from mnt.fiction.cli.parsing import integer
from mnt.fiction.cli.registry import Category, command
from mnt.fiction.cli.simulation import physical_arguments, physical_options
from mnt.pyfiction.sidb.simulation import engines

if TYPE_CHECKING:
    import argparse

    from mnt.fiction.cli.parsing import Parser
    from mnt.fiction.cli.registry import Result
    from mnt.fiction.cli.session import Session


def _clustercomplete_arguments(parser: Parser) -> None:
    # base 3 is what ClusterComplete is for, and what the C++ shell defaulted to
    """Add the command's arguments to the parser."""
    physical_arguments(parser, base=True, base_default=3, potential=True)
    parser.add_argument(
        "-w", "--witness-limit", type=integer, default=6, help="maximum cluster size for the joint witness check"
    )
    parser.add_argument(
        "-o",
        "--overlap-limit",
        type=integer,
        default=6,
        help="maximum number of SiDBs eligible for multiple required charges in the joint witness check",
    )
    parser.add_argument("-r", "--report-stats", action="store_true", help="report ground state space statistics")


@command(
    "clustercomplete",
    Category.SIMULATION,
    _clustercomplete_arguments,
    inputs="Active cell-level layout.",
    example="read layout.sqd; clustercomplete",
    progress=True,
)
def clustercomplete_command(session: Session, args: argparse.Namespace) -> Result:
    """Simulate the active SiDB layout exactly with ClusterComplete, which scales to multi-gate layouts in base 3.

    The witness limits tune the first pruning stage. Use -r to print its statistics.
    """
    layout = _active_sidb_layout(session)
    options: dict[str, Any] = {
        "on_progress": session.report_progress,
        "on_worker_progress": session.report_worker_progress,
    }
    parameters = physical_options(args)
    options.update(parameters)
    options["global_potential"] = args.global_potential
    options["validity_witness_partitioning_max_cluster_size_gss"] = args.witness_limit
    options["num_overlapping_witnesses_limit_gss"] = args.overlap_limit
    if args.report_stats:
        options["report_gss_stats"] = engines.ground_state_space_reporting.ON
    parameters.update(
        global_potential=args.global_potential,
        witness_partitioning_limit=args.witness_limit,
        overlapping_witnesses_limit=args.overlap_limit,
    )
    return _store_result(session, layout, engines.clustercomplete(layout, **options), parameters)
