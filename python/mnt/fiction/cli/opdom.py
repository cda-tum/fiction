# Copyright (c) 2018 - 2023 Marcel Walter
# Copyright (c) 2023 - present Chair for Design Automation, Technical University of Munich
# All rights reserved.
#
# SPDX-License-Identifier: MIT
#
# Licensed under the MIT License

"""The opdom command."""

from __future__ import annotations

import argparse
from concurrent.futures import ThreadPoolExecutor
from fractions import Fraction
from functools import partial
from pathlib import Path
from typing import TYPE_CHECKING, Any

from rich.progress import BarColumn, Progress, TextColumn, TimeElapsedColumn
from rich.table import Table
from rich.text import Text

from mnt.fiction.cli.errors import CommandError
from mnt.fiction.cli.opdom_plotting import plot_arguments, plot_samples, target_displacement_text, write_plot
from mnt.fiction.cli.opdom_preview import print_domain_preview
from mnt.fiction.cli.output import CommandOutput, open_viewer
from mnt.fiction.cli.parsing import finite_float, integer, positive_float, positive_int, seed
from mnt.fiction.cli.simulation import (
    DEFAULT_SWEEP_STEPS,
    ENGINES,
    engine_argument,
    physical_arguments,
    physical_options,
)
from mnt.fiction.cli.statistics import stats_to_dict
from mnt.fiction.cli.truth_tables import table_from_string
from mnt.pyfiction import synthesis
from mnt.pyfiction.sidb import sidb_dot_tag
from mnt.pyfiction.sidb.simulation.io import (
    sample_writing_mode,
    write_operational_domain,
)
from mnt.pyfiction.sidb.simulation.logic import (
    bdl_wire_selection,
    detect_bdl_pairs,
    detect_bdl_wires,
    input_bdl_configuration,
    operational_analysis_strategy,
    operational_condition,
    operational_domain,
    operational_domain_adaptive_sampling,
    operational_domain_contour_tracing,
    operational_domain_flood_fill,
    operational_domain_grid_search,
    operational_domain_random_sampling,
    operational_domain_stats,
    operational_domain_value_range,
    operational_status,
    parameter_point,
    sweep_parameter,
)

if TYPE_CHECKING:
    from mnt.fiction.cli.parsing import Parser
    from mnt.pyfiction.sidb import sidb_layout
    from mnt.pyfiction.synthesis import dynamic_truth_table

SWEEPS = {
    "epsilon_r": sweep_parameter.EPSILON_R,
    "lambda_tf": sweep_parameter.LAMBDA_TF,
    "mu_minus": sweep_parameter.MU_MINUS,
}
"""The ``--x-sweep`` names and the parameters they sweep."""


DEFAULT_SWEEPS = {
    "x": ("epsilon_r", 1.0, 10.0),
    "y": ("lambda_tf", 1.0, 10.0),
    "z": ("mu_minus", -0.5, -0.1),
}
"""The default sweep of each axis of ``opdom``."""


GATES = {
    "id": synthesis.create_id_tt,
    "not": synthesis.create_not_tt,
    "and": synthesis.create_and_tt,
    "nand": synthesis.create_nand_tt,
    "or": synthesis.create_or_tt,
    "nor": synthesis.create_nor_tt,
    "xor": synthesis.create_xor_tt,
    "xnor": synthesis.create_xnor_tt,
    "maj": synthesis.create_maj_tt,
}
"""Named single-output gate specifications."""

DEFAULT_BDL_WIRE_DISTANCE = 2.0
"""Maximum distance in nm for grouping neighboring BDL pairs into wires."""

TWO_CHARGE_STATES = 2
"""Charge-state count supported by QuickSim."""

MAX_BDL_INPUTS = 63
"""Maximum input count representable by the native pattern iterator."""

MAX_EXPRESSION_INPUTS = 16
"""Maximum input count of an expression: variables run from ``a`` to ``p``."""


def domain_arguments(parser: Parser, *, standalone: bool = False) -> None:
    """Add shared operational domain computation options.

    Args:
        parser: The command parser.
        standalone: Require a specification and offer dedicated CSV, log, and quiet options.
    """
    parser.usage = (
        "%(prog)s INPUT.sqd (--gate NAME | --table BITS | --expression EXPR) [OPTIONS]"
        if standalone
        else "%(prog)s [OUTPUT.csv] [OPTIONS]"
    )
    logic = parser.add_argument_group("logic specification").add_mutually_exclusive_group(required=standalone)
    logic.add_argument("--gate", choices=list(GATES), help="expected gate function")
    logic.add_argument(
        "--table", action="append", metavar="BITS", help="binary or 0x-prefixed hex table; repeat per output"
    )
    logic.add_argument("--expression", action="append", metavar="EXPR", help="Boolean expression; repeat per output")
    reconstruction = parser.add_argument_group("reconstruction")
    algorithm = reconstruction.add_mutually_exclusive_group()
    algorithm.add_argument(
        "--algorithm",
        choices=["grid_search", "random_sampling", "adaptive_sampling", "flood_fill", "contour_tracing"],
        help="reconstruction method; grid_search by default; add --sketch for filters only",
    )
    reconstruction.add_argument(
        "--samples",
        type=positive_int,
        metavar="N",
        help="distinct points for adaptive sampling, random draws for other sampling methods",
    )
    reconstruction.add_argument("--seed", type=seed, help="seed for sample selection (random when omitted)")
    algorithm.add_argument("-g", "--grid-search", action="store_true", help=argparse.SUPPRESS)
    algorithm.add_argument("-r", "--random-sampling", type=positive_int, metavar="N", help=argparse.SUPPRESS)
    algorithm.add_argument("-f", "--flood-fill", type=positive_int, metavar="N", help=argparse.SUPPRESS)
    algorithm.add_argument("-c", "--contour-tracing", type=positive_int, metavar="N", help=argparse.SUPPRESS)
    reconstruction.add_argument(
        "-s",
        "--sketch",
        action="store_true",
        help="judge points by filtering alone, without simulation; implies kink rejection",
    )
    for axis in ("x", "y", "z"):
        sweep = parser.add_argument_group(f"{axis} axis")
        default = DEFAULT_SWEEPS[axis]
        sweep.add_argument(
            f"-{axis}",
            f"--{axis}-sweep",
            choices=list(SWEEPS),
            default=default[0] if axis != "z" else None,
            help="the parameter"
            if axis != "z"
            else "the parameter (defaults to the remaining parameter with z bounds)",
        )
        for bound, value, help_text in (
            ("min", default[1], "lower bound of the sweep"),
            ("max", default[2], "upper bound of the sweep"),
            ("step", DEFAULT_SWEEP_STEPS[default[0]], "step between samples"),
        ):
            sweep.add_argument(
                f"--{axis}-{bound}",
                type=finite_float,
                default=value if axis != "z" else None,
                help=help_text if axis != "z" else f"{help_text} (default: {value:g})",
            )
    simulation = parser.add_argument_group("simulation")
    engine_argument(simulation)
    simulation.add_argument("--threads", type=positive_int, help="worker threads; native default when omitted")
    simulation.add_argument(
        "--timeout-ms",
        type=partial(integer, maximum=2**64 - 1),
        help="complete computation budget in milliseconds; unlimited by default",
    )
    physical_arguments(parser, base=True)
    advanced = parser.add_argument_group("operational analysis (advanced)")
    advanced.add_argument(
        "--condition", choices=["tolerate_kinks", "reject_kinks"], help="kink handling; Sketch requires rejection"
    )
    advanced.add_argument(
        "--strategy",
        choices=["simulation_only", "filter_only", "filter_then_simulation"],
        help="analysis strategy; simulation_only by default",
    )
    advanced.add_argument(
        "--input-encoding", choices=["distance", "absence"], default="distance", help="BDL input encoding"
    )
    advanced.add_argument(
        "--bdl-pair-min",
        type=finite_float,
        default=0.75,
        help="minimum BDL pair distance in nm",
    )
    advanced.add_argument(
        "--bdl-pair-max",
        type=finite_float,
        default=1.5,
        help="maximum BDL pair distance in nm",
    )
    advanced.add_argument(
        "--bdl-wire-distance",
        type=positive_float,
        default=DEFAULT_BDL_WIRE_DISTANCE,
        help="maximum distance between neighboring BDL pairs in a wire (nm, default %(default)s)",
    )
    target = parser.add_argument_group("target measurement")
    target.add_argument(
        "--target",
        type=finite_float,
        nargs="+",
        metavar="VALUE",
        help="X Y [Z] in sweep axis order for measuring distance to the nearest sampled non-operational point",
    )
    terminal = parser.add_argument_group("terminal output")
    terminal.add_argument(
        "--preview",
        choices=("auto", "text", "kitty", "sixel"),
        default="auto",
        help="2D terminal preview format (default: detect inline graphics, otherwise text)",
    )
    if standalone:
        terminal.add_argument(
            "--quiet", action="store_true", help="suppress progress and notices; retain results and errors"
        )
    files = parser.add_argument_group("file output")
    if standalone:
        files.add_argument("--csv", dest="file", type=Path, metavar="FILE", help="write the domain as CSV")
        files.add_argument("--log", type=Path, metavar="FILE", help="write JSON statistics")
    else:
        files.add_argument("file", nargs="?", type=Path, help="optionally save the domain as CSV")
    files.add_argument("-o", "--operational-only", action="store_true", help="write only operational points to CSV")
    plot_arguments(parser, files)


def normalize_options(args: argparse.Namespace) -> argparse.Namespace:
    """Resolve algorithm, Sketch, and z sweep defaults into a copy of the requested options.

    Args:
        args: Parsed options owned by the caller.

    Returns:
        Options with one effective algorithm, sample count, and Sketch selection.

    Raises:
        CommandError: The algorithm and sample count do not agree.
    """
    normalized = argparse.Namespace(**vars(args))
    sampling_methods = ("random_sampling", "adaptive_sampling", "flood_fill", "contour_tracing")
    if args.samples is not None and args.algorithm not in sampling_methods:
        msg = "--samples requires --algorithm random_sampling, adaptive_sampling, flood_fill, or contour_tracing"
        raise CommandError(msg)
    legacy = next((name for name in sampling_methods if getattr(args, name, None) is not None), None)
    normalized.algorithm = args.algorithm or legacy or "grid_search"
    normalized.samples = getattr(args, legacy) if legacy else args.samples
    if normalized.algorithm in sampling_methods and normalized.samples is None:
        msg = f"--algorithm {normalized.algorithm} requires --samples N"
        raise CommandError(msg)
    if args.seed is not None and normalized.algorithm not in sampling_methods:
        msg = "--seed requires a sampling method; grid_search evaluates every point"
        raise CommandError(msg)
    normalized.sketch = args.sketch or args.strategy == "filter_only"
    if args.z_sweep is None and any(value is not None for value in (args.z_min, args.z_max, args.z_step)):
        normalized.z_sweep = next(name for name in SWEEPS if name not in {args.x_sweep, args.y_sweep})
    default_parameter, default_min, default_max = DEFAULT_SWEEPS["z"]
    normalized.z_min = default_min if args.z_min is None else args.z_min
    normalized.z_max = default_max if args.z_max is None else args.z_max
    normalized.z_step = DEFAULT_SWEEP_STEPS[default_parameter] if args.z_step is None else args.z_step
    return normalized


def run_domain(
    layout: sidb_layout,
    output: CommandOutput,
    args: argparse.Namespace,
    fallback_spec: list[dynamic_truth_table] | None = None,
) -> dict[str, object]:
    """Compute the supplied gate's domain and write the requested outputs.

    Callers validate the outputs first, because validation must precede any log write.

    Args:
        layout: The SiDB layout to analyze.
        output: Progress and console output.
        fallback_spec: Shell specification used when no explicit override is given.
        args: Parsed domain, output, and plot options.

    Returns:
        Statistics and output paths for the log.
    """
    args = normalize_options(args)

    with output.progress("Computing domain"):
        params, parameters = domain_parameters(output, args)
        spec = gate_specification(layout, args, params, fallback_spec)
        domain, stats = compute_domain(layout, spec, args, params)
    print_domain_preview(output, domain, stats, args)
    measurement = _report_target(output, domain, args) if args.target is not None else None
    _export_domain(output, domain, args)
    if args.show:
        for path in args.plot:
            try:
                open_viewer(path)
            except (CommandError, OSError) as error:
                output.error(f"cannot open plot '{path}': {error}")
    return {
        **stats_to_dict(stats),
        **({"target": measurement} if measurement is not None else {}),
        "engine": args.engine,
        "grid_search": args.algorithm == "grid_search",
        "sketch": args.sketch,
        "sweeps": [
            {"parameter": getattr(args, f"{axis}_sweep")} for axis in ("x", "y", "z") if getattr(args, f"{axis}_sweep")
        ],
        "file": str(args.file) if args.file is not None else None,
        "plots": [str(path) for path in args.plot],
        "parameters": parameters,
        "threads": args.threads,
        "operational_parameters": {
            "simulation_parameters": parameters,
            "sim_engine": params["sim_engine"],
            "timeout": params["timeout"],
            "op_condition": params["op_condition"],
            "strategy_to_analyze_operational_status": params["strategy_to_analyze_operational_status"],
            "input_bdl_iterator_params": {
                "input_bdl_config": params["input_bdl_config"],
                "bdl_wire_params": {
                    "threshold_bdl_interdistance": args.bdl_wire_distance,
                    "bdl_pairs_params": {"minimum_distance": args.bdl_pair_min, "maximum_distance": args.bdl_pair_max},
                },
            },
        },
    }


def _report_target(output: CommandOutput, domain: operational_domain, args: argparse.Namespace) -> dict[str, object]:
    """Report the native nearest-sample measurement and share it with plot exporters.

    Returns:
        Target status, failure coordinates, signed displacement, and distance for the statistics log.
    """
    coordinates = []
    for axis, value in zip("xyz", args.target, strict=False):
        low, step = getattr(args, f"{axis}_min"), getattr(args, f"{axis}_step")
        # Match the generated coordinate when the requested decimal lies on the sweep grid.
        index = (Fraction(str(value)) - Fraction(str(low))) / Fraction(str(step))
        coordinates.append(low + index.numerator * step if index.denominator == 1 else value)
    target = parameter_point(coordinates)
    status = "unsampled"
    if target in domain:
        status = "non-operational"
        if domain[target] == operational_status.OPERATIONAL:
            status = "potentially operational" if args.sketch else "operational"
    nearest = domain.nearest_non_operational(target)
    args.nearest_failure = nearest
    target_text = ", ".join(f"{value:g}" for value in args.target)
    endpoint = None
    details = Table.grid(padding=(0, 2))
    details.add_column(style="bold")
    details.add_column()
    details.add_row("Target", Text.assemble(f"({target_text})  ", (f"[{status}]", "dim")))
    if nearest is None:
        details.add_row("Nearest non-op", "None sampled")
        metric = "d unavailable"
    else:
        endpoint = nearest.point.get_parameters()
        endpoint_text = ", ".join(f"{value:g}" for value in endpoint)
        unicode = not output.console.options.ascii_only
        details.add_row("Nearest non-op", f"({endpoint_text})")
        delta = "Δ" if unicode else "delta"
        displacement = target_displacement_text(domain, nearest, zero="±0" if unicode else "+/-0")
        metric = f"{delta} = {displacement}\td = {nearest.distance:.6g}"
    output.console.print()
    output.console.print(details, highlight=False)
    output.console.print(Text(metric))
    return {
        "point": list(args.target),
        "status": status,
        "nearest_non_operational": endpoint,
        "displacement": nearest.displacement if nearest is not None else None,
        "distance": nearest.distance if nearest is not None else None,
    }


def domain_parameters(output: CommandOutput, args: argparse.Namespace) -> tuple[dict[str, Any], dict[str, Any]]:
    """Build native keyword options and describe the fixed physical values.

    Args:
        output: Supplies progress callbacks.
        args: Parsed domain options.

    Returns:
        Native parameters and physical values for the log.

    Raises:
        CommandError: Simulation or sweep options are invalid.
    """
    parameters = physical_options(args)
    params: dict[str, Any] = {
        **parameters,
        "on_progress": output.report_progress,
        "sim_engine": ENGINES[args.engine],
    }
    if args.sketch and args.strategy not in {None, "filter_only"}:
        msg = "--sketch requires --strategy filter_only"
        raise CommandError(msg)
    if args.sketch and args.condition == "tolerate_kinks":
        msg = "Filter-only analysis requires --condition reject_kinks"
        raise CommandError(msg)
    params["strategy_to_analyze_operational_status"] = operational_analysis_strategy[
        (args.strategy or ("filter_only" if args.sketch else "simulation_only")).upper()
    ]
    params["op_condition"] = operational_condition[
        (args.condition or ("reject_kinks" if args.sketch else "tolerate_kinks")).upper()
    ]
    if args.engine == "quicksim" and args.base != TWO_CHARGE_STATES:
        msg = "QuickSim requires --base 2"
        raise CommandError(msg)
    if args.timeout_ms is not None and args.engine == "clustercomplete" and args.timeout_ms != 2**64 - 1:
        msg = "ClusterComplete does not support a finite timeout"
        raise CommandError(msg)
    params["timeout"] = args.timeout_ms if args.timeout_ms is not None else 2**64 - 1
    params["number_of_threads"] = args.threads
    params["input_bdl_config"] = (
        input_bdl_configuration.PERTURBER_DISTANCE_ENCODED
        if args.input_encoding == "distance"
        else input_bdl_configuration.PERTURBER_ABSENCE_ENCODED
    )
    if not 0 <= args.bdl_pair_min <= args.bdl_pair_max:
        msg = "BDL pair distances require 0 <= min <= max"
        raise CommandError(msg)
    params["minimum_distance"] = args.bdl_pair_min
    params["maximum_distance"] = args.bdl_pair_max
    params["threshold_bdl_interdistance"] = args.bdl_wire_distance
    params["sweep_dimensions"] = _sweep_dimensions(args)

    return params, parameters


def compute_domain(
    layout: sidb_layout,
    spec: list[dynamic_truth_table],
    args: argparse.Namespace,
    params: dict[str, Any],
) -> tuple[operational_domain, operational_domain_stats]:
    """Run the selected reconstruction method once.

    Args:
        layout: The gate layout.
        spec: Expected functions, one per output.
        args: Selects the algorithm and sample count.
        params: Native domain parameters.

    Returns:
        The domain and native statistics.
    """
    stats = operational_domain_stats()
    sampling = {**params, "seed": args.seed}
    if args.algorithm == "random_sampling":
        domain = operational_domain_random_sampling(layout, spec, args.samples, stats=stats, **sampling)
    elif args.algorithm == "adaptive_sampling":
        domain = operational_domain_adaptive_sampling(layout, spec, args.samples, stats=stats, **sampling)
    elif args.algorithm == "flood_fill":
        domain = operational_domain_flood_fill(layout, spec, args.samples, stats=stats, **sampling)
    elif args.algorithm == "contour_tracing":
        domain = operational_domain_contour_tracing(layout, spec, args.samples, stats=stats, **sampling)
    else:
        domain = operational_domain_grid_search(layout, spec, stats=stats, **params)

    return domain, stats


def _export_domain(output: CommandOutput, domain: operational_domain, args: argparse.Namespace) -> None:
    """Write independent formats concurrently, serializing exports that share a plotting backend."""
    groups = [
        [args.file] if args.file is not None else [],
        [path for path in args.plot if path.suffix.lower() == ".html"],
        [path for path in args.plot if path.suffix.lower() != ".html"],
    ]
    groups = [paths for paths in groups if paths]
    if not groups:
        return

    if len(args.plot) > 1:
        # Share the same read-only series across renderers for this invocation.
        args.plot_samples = plot_samples(domain, args)

    display = Progress(
        TextColumn("{task.description}", markup=False),
        BarColumn(),
        TimeElapsedColumn(),
        console=output.console,
        transient=True,
        disable=output.quiet or not output.console.is_terminal,
    )

    def write_files(paths: list[Path]) -> None:
        """Show each destination while its backend converts and writes the domain."""
        for path in paths:
            kind = "CSV" if path == args.file else path.suffix[1:].upper()
            task = display.add_task(f"Writing {kind} · {path.name}", total=None)
            try:
                if path == args.file:
                    write_csv(domain, args)
                else:
                    write_plot(domain, path, args)
            finally:
                display.remove_task(task)
            output.info(f"wrote {path}")

    with display:
        if len(groups) == 1:
            write_files(groups[0])
        else:
            with ThreadPoolExecutor(max_workers=len(groups)) as pool:
                list(pool.map(write_files, groups))


def write_csv(domain: operational_domain, args: argparse.Namespace) -> None:
    """Write the domain with the requested sample visibility.

    Args:
        domain: The computed samples.
        args: The output path and writing options.
    """
    if args.file is None:
        return
    writing_mode = sample_writing_mode.OPERATIONAL_ONLY if args.operational_only else sample_writing_mode.ALL_SAMPLES
    write_operational_domain(domain, str(args.file), writing_mode=writing_mode)


def gate_specification(
    layout: sidb_layout,
    args: argparse.Namespace,
    params: dict[str, Any],
    fallback_spec: list[dynamic_truth_table] | None = None,
) -> list[dynamic_truth_table]:
    """Resolve expected functions and validate the gate's detected BDL ports.

    Args:
        fallback_spec: Expected functions used when no override is given.
        layout: The gate layout.
        args: Named gate, tables, or expressions.
        params: Supplies the BDL detection settings and analysis strategy.

    Returns:
        One truth table per output with the detected input width.

    Raises:
        CommandError: Ports or specifications do not match, or Sketch lacks a canvas.
    """
    pair_options = {key: params[key] for key in ("minimum_distance", "maximum_distance")}
    distance = params["threshold_bdl_interdistance"]
    inputs = detect_bdl_wires(
        layout, wire_selection=bdl_wire_selection.INPUT, threshold_bdl_interdistance=distance, **pair_options
    )
    outputs = detect_bdl_pairs(layout, sidb_dot_tag.OUTPUT, **pair_options)
    if not inputs or not outputs:
        msg = (
            f"the layout needs detected BDL input and output ports (input wires {len(inputs)}, output pairs "
            f"{len(outputs)}). Check the port tags and the --bdl-pair-min and --bdl-pair-max settings."
        )
        if not inputs:
            msg += f" For input wires, check --bdl-wire-distance (currently {distance:g} nm)."
        raise CommandError(msg)
    if len(inputs) > MAX_BDL_INPUTS:
        msg = "the layout supports at most 63 BDL inputs"
        raise CommandError(msg)
    _validate_layout(layout, args)
    spec = _resolve_specification(args, len(inputs), fallback_spec)
    if len(spec) != len(outputs):
        msg = f"expected 1 truth table per detected output ({len(outputs)} total), received {len(spec)}"
        raise CommandError(msg)
    widths = {table.num_vars() for table in spec}
    if len(widths) > 1:
        msg = f"all output truth tables must use the same inputs. Detected {len(inputs)} BDL input wires."
        raise CommandError(msg)
    expected = widths.pop()
    if expected != len(inputs):
        msg = (
            f"BDL input wire count mismatch (expected {expected}, detected {len(inputs)} with "
            f"--bdl-wire-distance {distance:g} nm). Check the specification and input tags, or adjust the "
            "wire distance and the pair detection thresholds (--bdl-pair-min and --bdl-pair-max)."
        )
        raise CommandError(msg)
    output_wires = detect_bdl_wires(
        layout, wire_selection=bdl_wire_selection.OUTPUT, threshold_bdl_interdistance=distance, **pair_options
    )
    if len(output_wires) != len(outputs):
        msg = (
            f"detected {len(outputs)} output pairs but {len(output_wires)} output wires. "
            f"Each output needs its own wire. Check --bdl-wire-distance (currently {distance:g} nm)."
        )
        raise CommandError(msg)
    return spec


def _resolve_specification(
    args: argparse.Namespace, input_count: int, fallback_spec: list[dynamic_truth_table] | None
) -> list[dynamic_truth_table]:
    """Build the requested output functions, using the active shell specification by default.

    Args:
        args: Named gate, tables, or expressions.
        input_count: Number of input variables available to expressions.
        fallback_spec: Active truth tables from the shell.

    Returns:
        The truth table for each specified output.

    Raises:
        CommandError: No specification is available or an expression requires too many inputs.
    """
    if args.gate:
        return [GATES[args.gate]()]
    if args.table:
        return [table_from_string(text) for text in args.table]
    if args.expression:
        if input_count > MAX_EXPRESSION_INPUTS:
            msg = f"--expression supports at most {MAX_EXPRESSION_INPUTS} BDL inputs"
            raise CommandError(msg)
        spec = []
        for expression in args.expression:
            table = synthesis.dynamic_truth_table(input_count)
            table.create_from_expression(expression)
            spec.append(table)
        return spec
    if fallback_spec is None:
        msg = "provide --gate, --table, or --expression"
        raise CommandError(msg)
    return fallback_spec


def _validate_layout(layout: sidb_layout, args: argparse.Namespace) -> None:
    """Reject layout features unsupported by the requested analysis.

    Args:
        layout: The gate layout.
        args: Engine and Sketch options.

    Raises:
        CommandError: QuickSim encounters charged defects or Sketch has no canvas.
    """
    if args.engine == "quicksim" and layout.num_positively_charged_defects() + layout.num_negatively_charged_defects():
        msg = "QuickSim does not support charged defects"
        raise CommandError(msg)
    if args.sketch and not layout.dots_with_tag(sidb_dot_tag.LOGIC):
        msg = "Sketch requires LOGIC dots for its canvas"
        raise CommandError(msg)


def _sweep_dimensions(args: argparse.Namespace) -> list[operational_domain_value_range]:
    """Validate and construct the physical parameter sweeps.

    Args:
        args: Operational-domain options.

    Returns:
        Distinct, bounded sweeps with positive steps.

    Raises:
        CommandError: An axis is repeated or has invalid bounds.
    """
    axes = ("x", "y", "z") if args.z_sweep else ("x", "y")
    if args.azimuth is not None and not args.z_sweep:
        msg = "--azimuth requires a 3D sweep"
        raise CommandError(msg)
    if args.target is not None and len(args.target) != len(axes):
        msg = f"--target requires {len(axes)} coordinates in sweep axis order ({', '.join(axes)})"
        raise CommandError(msg)
    sweeps = []
    swept: set[str] = set()
    for index, axis in enumerate(axes):
        name = getattr(args, f"{axis}_sweep")
        if name in swept:
            msg = f"'{name}' is swept on more than one axis; every axis needs its own parameter"
            raise CommandError(msg)
        swept.add(name)
        low, high, step = (getattr(args, f"{axis}_{key}") for key in ("min", "max", "step"))
        if name in {"epsilon_r", "lambda_tf"} and low <= 0:
            msg = f"the {axis} axis needs positive {name} values"
            raise CommandError(msg)
        if step <= 0 or low > high:
            msg = f"the {axis} axis needs min <= max and a positive step"
            raise CommandError(msg)
        if args.target is not None and not low <= args.target[index] <= high:
            msg = f"--target {axis} coordinate must be within the {name} sweep [{low:g}, {high:g}]"
            raise CommandError(msg)
        sweeps.append(operational_domain_value_range(SWEEPS[name], low, high, step))
    return sweeps
