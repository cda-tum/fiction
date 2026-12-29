# Copyright (c) 2018 - 2023 Marcel Walter
# Copyright (c) 2023 - present Chair for Design Automation, Technical University of Munich
# All rights reserved.
#
# SPDX-License-Identifier: MIT
#
# Licensed under the MIT License

"""The quicksim command."""

from __future__ import annotations

from typing import TYPE_CHECKING

from mnt.fiction.cli.commands.simulation._common import _active_sidb_layout, _store_result
from mnt.fiction.cli.parsing import positive_int, probability
from mnt.fiction.cli.registry import Category, command
from mnt.fiction.cli.simulation import physical_arguments, physical_options
from mnt.pyfiction.sidb.simulation.engines import quicksim

if TYPE_CHECKING:
    import argparse

    from mnt.fiction.cli.parsing import Parser
    from mnt.fiction.cli.registry import Result
    from mnt.fiction.cli.session import Session


def _quicksim_arguments(parser: Parser) -> None:
    """Add the command's arguments to the parser."""
    physical_arguments(parser, base=False)
    parser.add_argument("-i", "--iterations", type=positive_int, default=80, help="iteration steps")
    parser.add_argument("-a", "--alpha", type=probability, default=0.7, help="alpha parameter")


@command(
    "quicksim",
    Category.SIMULATION,
    _quicksim_arguments,
    inputs="Active cell-level layout.",
    example="read layout.sqd; quicksim",
    progress=True,
)
def quicksim_command(session: Session, args: argparse.Namespace) -> Result:
    """Simulate the active SiDB layout heuristically with QuickSim, approximating the ground state."""
    layout = _active_sidb_layout(session)
    parameters = physical_options(args)
    result = quicksim(
        layout,
        on_progress=session.report_progress,
        on_worker_progress=session.report_worker_progress,
        iteration_steps=args.iterations,
        alpha=args.alpha,
        **parameters,
    )
    parameters.update(iterations=args.iterations, alpha=args.alpha)
    return _store_result(session, layout, result, parameters)
