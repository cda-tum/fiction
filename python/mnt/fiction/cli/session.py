# Copyright (c) 2018 - 2023 Marcel Walter
# Copyright (c) 2023 - present Chair for Design Automation, Technical University of Munich
# All rights reserved.
#
# SPDX-License-Identifier: MIT
#
# Licensed under the MIT License

"""The session of the ``fiction`` shell: the stores, the command dispatcher, and the statistics log."""

from __future__ import annotations

import contextlib
import datetime as dt
import json
import os
import shutil
import sys
import tempfile
import threading
import time
from collections.abc import Callable, Generator
from pathlib import Path
from typing import TYPE_CHECKING, Any, cast

from rich.cells import cell_len
from rich.console import Console, RenderableType
from rich.markup import escape
from rich.progress import (
    BarColumn,
    Progress,
    ProgressColumn,
    SpinnerColumn,
    Task,
    TextColumn,
    TimeElapsedColumn,
    TimeRemainingColumn,
)
from rich.table import Column
from rich.text import Text

from mnt.fiction.cli.errors import CommandError, HelpRequested
from mnt.fiction.cli.parsing import tokenize
from mnt.fiction.cli.registry import REGISTRY
from mnt.fiction.cli.statistics import json_value
from mnt.fiction.cli.stores import CellEntry, GateLayout, Network, Store, describe, element_name, one_line
from mnt.pyfiction.networks import technology_network
from mnt.pyfiction.synthesis import convert_network

if sys.version_info >= (3, 12):
    from typing import override
else:
    from typing_extensions import override

if TYPE_CHECKING:
    from mnt.fiction.cli.registry import Result
    from mnt.pyfiction.synthesis import dynamic_truth_table

STYLES = {
    "result": "dim cyan",
    "note": "dim",
}
"""The colors the shell sets command output apart from the prompt with; muted, so a long run of
command output does not read as a wall of color."""

ProgressCallback = Callable[[str, int, int], None]
"""What an algorithm's ``on_progress`` parameter accepts: the task name, the completed count, and the total."""

WorkerProgressCallback = Callable[[int, int, str, int, int, bool], None]
"""A worker ID, worker count, description, completed work, total, and active state."""


def ignore_worker_progress(worker: int, workers: int, description: str, done: int, total: int, active: bool) -> None:  # ruff: ignore[boolean-annotated-positional-parameter] -- native callbacks pass positional arguments
    """Discard worker activity when the session has no progress display."""


def ignore_progress(task: str, done: int, total: int) -> None:
    """Discard a progress report; the callback in effect while no command runs.

    Args:
        task: The name of the task the algorithm works on.
        done: The number of completed work items.
        total: The number of work items, or ``0`` if unknown.
    """


class TaskBarColumn(BarColumn):
    """Render the bar of a task, and nothing for a spinner."""

    @override
    def __call__(self, task: Task) -> RenderableType:
        """Render the bar of a task.

        Args:
            task: The task to render.

        Returns:
            The bar, or an empty text for the spinner.
        """
        if task.fields.get("spinner"):
            return Text("")
        return super().__call__(task)


class CountColumn(ProgressColumn):
    """Render ``done/total`` of a task, only ``done`` while the total is unknown, and nothing for a spinner."""

    @override
    def render(self, task: Task) -> Text:
        """Render the count of a task.

        Args:
            task: The task to render.

        Returns:
            The count, right-aligned.
        """
        if task.fields.get("spinner"):
            return Text("")
        completed = int(task.completed)
        if task.total is None:
            return Text(f"{completed}", style="progress.download")
        return Text(f"{completed}/{int(task.total)}", style="progress.download")


class RemainingColumn(TimeRemainingColumn):
    """Render the time remaining of a task, and nothing while its total is unknown."""

    @override
    def render(self, task: Task) -> Text:
        """Render the time remaining of a task.

        Args:
            task: The task to render.

        Returns:
            The estimate, or an empty text without a total.
        """
        if task.total is None:
            return Text("")
        return super().render(task)


class CommandProgress:
    """Render aggregate counts and candidate status on one command row."""

    def __init__(self, display: Progress, label: str) -> None:
        """Start the command with an indeterminate spinner."""
        self.display = display
        self.label = label
        self.bar = display.add_task(label, total=None, spinner=True)
        self.phase = ""
        self.completed = 0
        self.total = 0
        self.candidates: dict[int, str] = {}
        self.best_solution = ""
        self.best_cost = float("inf")
        self.lock = threading.Lock()

    def description(self) -> str:
        """Return the current phase and the latest active candidate or best accepted solution."""
        if self.label == "exact":
            candidate = next(reversed(self.candidates.values()), "")
            return f"exact: {candidate}" if candidate else "exact"
        if self.label == "gold":
            return "gold: expansions" + self.best_solution
        return self.phase or self.label

    def report(self, phase: str, done: int, total: int) -> None:
        """Replace phase counts with aggregate algorithm reports, never worker-local counts."""
        with self.lock:
            if phase != self.phase or done < self.completed or (total == 0 and self.total != 0):
                # Rich preserves the old total when reset receives None; replace the single row instead.
                self.display.remove_task(self.bar)
                self.bar = self.display.add_task(self.label, total=total or None)
            self.phase = phase if done or total else ""
            self.completed, self.total = done, total
            self.display.update(
                self.bar,
                description=escape(self.description()),
                completed=done,
                total=total or None,
                spinner=not (done or total),
                refresh=True,
            )

    def report_worker(
        self,
        worker: int,
        _workers: int,
        description: str,
        _done: int,
        _total: int,
        active: bool,  # ruff: ignore[boolean-annotated-positional-parameter] -- native callback arguments are positional
    ) -> None:
        """Use worker reports only for search status; counts come from the aggregate callback."""
        with self.lock:
            if self.label == "exact":
                self.candidates.pop(worker, None)
                if active:
                    self.candidates[worker] = description.partition(": ")[2]
            elif self.label == "gold":
                _, _, best = description.partition("; best ")
                if best:
                    cost = int(best.rsplit(", cost ", 1)[1])
                    if cost < self.best_cost:
                        self.best_cost = cost
                        self.best_solution = "; best " + best
            else:
                return
            self.display.update(self.bar, description=escape(self.description()), spinner=False, refresh=True)


class Session:
    """The state of one shell session.

    Attributes:
        console: Where informational output goes.
        errors: Where error messages go.
        quiet: Set by ``--quiet``; :meth:`info` stays silent while it holds.
        truth_tables: The truth table store.
        networks: The logic network store.
        gate_layouts: The gate-level layout store.
        cell_layouts: The cell-level layout store.
        report_progress: The callback that displays algorithm progress while a command runs.
        report_worker_progress: The callback that updates search candidate status.
        running: Cleared by ``quit``; the interactive loop stops when it is ``False``.
    """

    def __init__(
        self,
        console: Console | None = None,
        log_path: Path | None = None,
        errors: Console | None = None,
    ) -> None:
        """Create an empty session.

        Args:
            console: The console informational output goes to; defaults to standard output.
            log_path: Where :meth:`close` writes the JSON statistics log; ``None`` disables the log.
            errors: The console error messages go to; defaults to standard error, so that
                ``fiction -c '...' > out`` still shows what went wrong.
        """
        self.console = console if console is not None else Console(highlight=False)
        self.errors = errors if errors is not None else Console(highlight=False, stderr=True)
        self.quiet = False
        self.truth_tables: Store[dynamic_truth_table] = Store("truth table")
        self.networks: Store[Network] = Store("network")
        self.gate_layouts: Store[GateLayout] = Store("gate-level layout")
        self.cell_layouts: Store[CellEntry] = Store("cell-level layout")
        self.running = True
        self.report_progress: ProgressCallback = ignore_progress
        self.report_worker_progress: WorkerProgressCallback = ignore_worker_progress
        self.log_path = log_path
        self.log: list[dict[str, Any]] = []
        self._source: tuple[str, int] | None = None
        self.close_failed = False
        self._temp_dir: Path | None = None
        self._temp_index = 0
        self._to_delete: list[Path] = []

    @property
    def stores(self) -> dict[str, Store[Any]]:
        """The stores keyed by their command-line flag names."""
        return {
            "truth_table": self.truth_tables,
            "network": self.networks,
            "gate_layout": self.gate_layouts,
            "cell_layout": self.cell_layouts,
        }

    def execute(self, line: str) -> bool:
        """Run every command on a line, stopping at the first failure or at ``quit``.

        Args:
            line: The input line.

        Returns:
            ``True`` when every command succeeded.
        """
        try:
            commands = tokenize(line)
        except ValueError as error:
            self.error(str(error))
            if self.log_path is not None:
                self.log.append({"command": line, "status": "error", "error": str(error), "source": self._source})
            return False
        for argv in commands:
            if not self.running:  # 'quit' earlier on the line ends it
                return True
            if not self.run_command(argv):
                return False
        return True

    def run_command(self, argv: list[str]) -> bool:
        """Run one command and record it in the log.

        Args:
            argv: The command name followed by its arguments.

        Returns:
            ``True`` when the command succeeded or only printed its help.
        """
        name, *arguments = argv
        started = dt.datetime.now(tz=dt.UTC)
        clock = time.perf_counter()
        entry: dict[str, object] = {
            "command": name,
            "argv": arguments,
            "args": {},
            "started": started.isoformat(),
            "source": self._source,
        }
        if self.log_path is not None:
            self.log.append(entry)
        stores = self.stores
        before = {name: (len(store), store.active) for name, store in stores.items()}
        try:
            result = self._invoke(argv, entry)
        except HelpRequested as help_request:
            self.console.print(help_request.text, markup=False, highlight=False)
            entry["status"] = "help"
            return True
        except (Exception, KeyboardInterrupt) as error:  # ruff: ignore[catch-exception-or-base-exception] -- native binding errors must not end the shell
            interrupted = isinstance(error, KeyboardInterrupt)
            message = "interrupted" if interrupted else str(error)
            self.error(f"{name}: {message}")
            entry.update(status="interrupted" if interrupted else "error", error=message)
            if statistics := getattr(error, "stats", None):
                entry["stats"] = json_value(statistics)
            return False
        finally:
            entry["runtime_s"] = time.perf_counter() - clock
        entry["status"] = "ok"
        if result is not None and self.log_path is not None:
            entry["result"] = json_value(result)
        for name, store in stores.items():
            previous = before[name]
            if store.active is not None and (len(store), store.active) != previous:
                description = result.get(name) if result is not None and len(store) >= previous[0] else None
                summary = (
                    cast("dict[str, object]", description)
                    if isinstance(description, dict)
                    else describe(store.current())
                )
                self.info(f"{store.kind} {store.position}: {one_line(summary)}", style="result")
        return True

    def _invoke(self, argv: list[str], entry: dict[str, object]) -> Result:
        """Validate and invoke one registered command.

        Args:
            argv: Command name and arguments.
            entry: Log entry that receives parsed options.

        Returns:
            The command result.

        Raises:
            CommandError: The command or its arguments are invalid.
        """
        name, *arguments = argv
        cmd = REGISTRY.get(name)
        if cmd is None:
            msg = f"unknown command '{name}'; type 'help' for the list of commands"
            raise CommandError(msg)
        args = cmd.parser.parse_args(arguments)
        entry["args"] = {key: json_value(value) for key, value in vars(args).items()}
        if cmd.unavailable is not None:
            raise CommandError(cmd.unavailable)
        if cmd.progress:
            with self.progress(name):
                return cmd.run(self, args)
        return cmd.run(self, args)

    def run_script(self, path: Path) -> bool:
        """Run the commands in a file, one line at a time, stopping at the first failure or at ``quit``.

        Args:
            path: The script file.

        Returns:
            ``True`` when every command succeeded.

        Raises:
            CommandError: When the file cannot be read.
        """
        try:
            lines = path.read_text(encoding="utf-8").splitlines()
        except (OSError, UnicodeError) as error:
            if isinstance(error, UnicodeDecodeError):
                prefix = error.object[: error.start + 1].decode("utf-8", errors="replace")
                message = f"{path}:{len(prefix.splitlines())}: script must be UTF-8"
            else:
                message = f"cannot read script '{path}': {error}"
            raise CommandError(message) from error
        previous_source = self._source
        try:
            for number, line in enumerate(lines, 1):
                self._source = (str(path), number)
                if not self.running:  # 'quit' in the script ends it
                    return True
                if not self.execute(line):
                    return False
            return True
        finally:
            self._source = previous_source

    def close(self) -> None:
        """Write the statistics log and remove the session's temporary files."""
        try:
            if self.log_path is not None:
                with self.log_path.open("w", encoding="utf-8") as file:
                    json.dump(json_value(self.log), file, indent=2, allow_nan=False)
                    file.write("\n")
        except OSError as error:
            self.close_failed = True
            self.error(f"cannot write log '{self.log_path}': {error}")
        finally:
            for path in self._to_delete:
                self._remove_viewer_file(path)
            self._to_delete.clear()
            if self._temp_dir is not None:
                shutil.rmtree(self._temp_dir, ignore_errors=True)
                self._temp_dir = None

    def _remove_viewer_file(self, path: Path) -> None:
        """Attempt one cleanup without preventing cleanup of other files.

        Args:
            path: A viewer file explicitly marked for deletion.
        """
        try:
            path.unlink(missing_ok=True)
        except OSError as error:
            self.error(f"cannot remove temporary file '{path}': {error}")

    def temp_file(self, suffix: str) -> Path:
        """Return a fresh path in the session's temporary directory.

        Args:
            suffix: The file suffix, including the dot.

        Returns:
            A path that does not exist yet and is removed by :meth:`close`.
        """
        if self._temp_dir is None:
            self._temp_dir = Path(tempfile.mkdtemp(prefix="fiction-"))
        self._temp_index += 1
        return self._temp_dir / f"{self._temp_index}{suffix}"

    def viewer_file(self, suffix: str, *, delete: bool) -> Path:
        """Return a fresh path for a file that is handed to an external viewer.

        Viewers return immediately and read the file afterwards, so the file must outlive the
        command that wrote it. It remains on disk unless ``delete`` requests removal when the session closes.

        Args:
            suffix: The file suffix, including the dot.
            delete: Remove the file when the session ends, as ``show --delete`` asks.

        Returns:
            An empty file that exists.
        """
        handle, name = tempfile.mkstemp(prefix="fiction-", suffix=suffix)
        os.close(handle)
        path = Path(name)
        if delete:
            self._to_delete.append(path)
        return path

    @contextlib.contextmanager
    def progress(self, label: str) -> Generator[ProgressCallback, None, None]:
        """Show one row for the command, with aggregate counts and search candidate status.

        The display is transient. Quiet mode and nonterminal output disable the display and
        discard the reports. While the context is open,
        :attr:`report_progress` is the callback that feeds the row, so commands hand it to the
        algorithms they run.

        Args:
            label: The name of the command, shown next to the spinner.

        Yields:
            The callback to hand to an ``on_progress`` parameter.
        """
        if self.quiet or not self.console.is_terminal:
            # older rich versions print a newline when a disabled display stops, so start none at all
            previous = self.report_progress
            previous_worker = self.report_worker_progress
            self.report_progress = ignore_progress
            self.report_worker_progress = ignore_worker_progress
            try:
                yield ignore_progress
            finally:
                self.report_progress = previous
                self.report_worker_progress = previous_worker
            return
        display = Progress(
            SpinnerColumn(),
            TextColumn(
                "[progress.description]{task.description}", table_column=Column(no_wrap=True, overflow="ellipsis")
            ),
            TaskBarColumn(),
            CountColumn(),
            TimeElapsedColumn(),
            RemainingColumn(),
            console=self.console,
            transient=True,
        )
        previous = self.report_progress
        previous_worker = self.report_worker_progress
        try:
            with display:
                reporter = CommandProgress(display, label)
                self.report_progress = reporter.report
                self.report_worker_progress = reporter.report_worker
                yield self.report_progress
        finally:
            self.report_progress = previous
            self.report_worker_progress = previous_worker

    def error(self, message: str) -> None:
        """Print an error message.

        Args:
            message: The message; printed verbatim.
        """
        context = f"{self._source[0]}:{self._source[1]}: " if self._source else ""
        self.errors.print(f"[red]error:[/] {escape(context + message)}", highlight=False)

    def info(self, message: str, style: str | None = None) -> None:
        """Print an informational message, unless the session is quiet.

        Args:
            message: The message; printed verbatim.
            style: A key of :data:`STYLES`, to set the message apart from the prompt.
        """
        if not self.quiet:
            self.output(message, style=style)

    def output(self, message: str, style: str | None = None) -> None:
        """Print an explicitly requested result, including in quiet mode.

        A drawing that carries its own ANSI colors keeps them; ``style`` applies to plain text only,
        so that a colored layout picture is never repainted in one color.

        Args:
            message: Plain text or a native ANSI drawing.
            style: A key of :data:`STYLES`, or ``None`` for the terminal's default.
        """
        text = Text.from_ansi(message)
        if style is not None and "\x1b" not in message:
            self.console.print(text, highlight=False, style=STYLES[style])
        else:
            self.console.print(text, highlight=False)

    def status_line(self) -> str:
        """Return the store counts, the active element, and its name, within the terminal width.

        Positions count from 1, the way ``store`` lists them and ``current`` accepts them, so the
        position never looks like it disagrees with the count.

        Returns:
            One line naming each store that holds something, with names as space permits.
        """
        stores = tuple(self.stores.values())
        labels = ("truth tables", "networks", "gate layouts", "cell layouts")
        parts = [
            f"{label} {store.position} of {len(store)}"
            for label, store in zip(labels, stores, strict=False)
            if len(store)
        ]
        shown = [index for index, store in enumerate(stores) if len(store)]
        width = self.console.width
        remaining = width - cell_len("   ".join(parts))
        for slot, index in enumerate(shown):
            store = stores[index]
            if store.active is not None and remaining > len(" · "):
                name = Text(" ".join(element_name(store.current()).split()))
                name.truncate(min(20, remaining - 3), overflow="ellipsis")
                if name.plain:
                    parts[slot] += " · " + name.plain
                    remaining -= name.cell_len + 3
        text = Text("   ".join(parts) if parts else "no elements in store")
        text.truncate(width, overflow="ellipsis")
        return text.plain

    @staticmethod
    def as_technology_network(network: Network) -> technology_network:
        """Return a network as a technology network, converting any other type.

        Args:
            network: Any network of the network store.

        Returns:
            The network itself when it is a technology network, otherwise an equivalent one.
        """
        if isinstance(network, technology_network):
            return network
        return convert_network(network)
