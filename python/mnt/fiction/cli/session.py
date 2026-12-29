# Copyright (c) 2018 - 2023 Marcel Walter
# Copyright (c) 2023 - present Chair for Design Automation, Technical University of Munich
# All rights reserved.
#
# SPDX-License-Identifier: MIT
#
# Licensed under the MIT License

"""The session of the ``fiction`` shell: the stores, the command dispatcher, and the statistics log."""

from __future__ import annotations

import datetime as dt
import importlib
import os
import shutil
import sys
import tempfile
import time
from pathlib import Path
from typing import TYPE_CHECKING, Any, cast

from rich.cells import cell_len
from rich.text import Text

from mnt.fiction.cli.errors import CommandError, HelpRequested
from mnt.fiction.cli.output import CommandOutput, same_destination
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
    from rich.console import Console

    from mnt.fiction.cli.registry import Result
    from mnt.pyfiction.synthesis import dynamic_truth_table


class Session(CommandOutput):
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
        super().__init__(console, log_path, errors)
        # Register shell commands only when a shell session is requested.
        importlib.import_module("mnt.fiction.cli.commands")
        self.truth_tables: Store[dynamic_truth_table] = Store("truth table")
        self.networks: Store[Network] = Store("network")
        self.gate_layouts: Store[GateLayout] = Store("gate-level layout")
        self.cell_layouts: Store[CellEntry] = Store("cell-level layout")
        self.running = True
        self._source: tuple[str, int] | None = None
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

    def check_log_path(self, path: Path) -> None:
        """Disable logging and reject a file that would be replaced on close.

        Args:
            path: File used by the command.

        Raises:
            CommandError: The file and the statistics log have the same destination.
        """
        if self.log_path is not None and same_destination(self.log_path, path):
            self.log_path = None
            msg = f"File conflicts with the statistics log. Logging disabled for this session: '{path}'"
            raise CommandError(msg)

    def run_script(self, path: Path) -> bool:
        """Run the commands in a file, one line at a time, stopping at the first failure or at ``quit``.

        Args:
            path: The script file.

        Returns:
            ``True`` when every command succeeded.

        Raises:
            CommandError: When the file cannot be read or conflicts with the log.
        """
        try:
            self.check_log_path(path)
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

    @override
    def close(self) -> None:
        """Write the log and remove this session's temporary files."""
        super().close()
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

    @override
    def error(self, message: str) -> None:
        """Print an error with the current script location, when present."""
        context = f"{self._source[0]}:{self._source[1]}: " if self._source else ""
        super().error(context + message)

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
