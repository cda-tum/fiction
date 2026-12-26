# Copyright (c) 2018 - 2023 Marcel Walter
# Copyright (c) 2023 - present Chair for Design Automation, Technical University of Munich
# All rights reserved.
#
# SPDX-License-Identifier: MIT
#
# Licensed under the MIT License

"""Tests of the ``fiction`` entry point: one-shot commands, scripts, exit codes, and the console script."""

from __future__ import annotations

import json
import os
import subprocess
import sys
from pathlib import Path
from typing import TYPE_CHECKING
from unittest.mock import Mock

import pytest
from prompt_toolkit import PromptSession
from prompt_toolkit.application import create_app_session
from prompt_toolkit.completion import CompleteEvent
from prompt_toolkit.document import Document
from prompt_toolkit.history import FileHistory
from prompt_toolkit.input import DummyInput
from prompt_toolkit.output import DummyOutput

from mnt.fiction.cli import Session, main
from mnt.fiction.cli import repl as cli_app
from mnt.fiction.cli.repl import CommandCompleter
from mnt.pyfiction.sidb.simulation import engines
from mnt.pyfiction.utils import __version__

if TYPE_CHECKING:
    from collections.abc import Iterator


@pytest.fixture
def interactive_prompt(tmp_path: Path, monkeypatch: pytest.MonkeyPatch) -> Iterator[Mock]:
    """Run an interactive prompt without terminal input or user history.

    Yields:
        The prompt mock whose side effects supply commands and interruptions.
    """
    monkeypatch.setattr(cli_app, "HISTORY_FILE", tmp_path / "history")
    monkeypatch.setattr(sys.stdin, "isatty", lambda: True)
    prompt = Mock()
    monkeypatch.setattr(PromptSession, "prompt", prompt)
    with create_app_session(input=DummyInput(), output=DummyOutput()):
        yield prompt


@pytest.mark.parametrize("prefix", [[], ["repl"]])
@pytest.mark.parametrize(
    ("commands", "status"),
    [
        pytest.param("version; version", 0, id="success"),
        pytest.param("version; frobnicate", 1, id="failure"),
        pytest.param("version; quit; frobnicate", 0, id="quit-skips-remaining-commands"),
    ],
)
def test_command_exit_status(commands: str, status: int, prefix: list[str]) -> None:
    assert main([*prefix, "-c", commands]) == status


@pytest.mark.parametrize("prefix", [[], ["repl"]])
def test_script_file(tmp_path: Path, prefix: list[str]) -> None:
    script = tmp_path / "run.fs"
    script.write_text("version\n# a comment\n\nversion\n", encoding="utf-8")
    assert main([*prefix, "-f", str(script)]) == 0


@pytest.mark.parametrize("options", [["--help"], ["--help", "-q"], ["-h", "-q"]])
def test_entry_point_help(capsys: pytest.CaptureFixture[str], options: list[str]) -> None:
    """Top-level help introduces the dedicated workflow and explicit shell route."""
    assert main(options) == 0
    help_text = capsys.readouterr().out
    assert "opdom" in help_text
    assert "repl" in help_text


@pytest.mark.parametrize("prefix", [[], ["repl"]])
def test_entry_point_piped_input(prefix: list[str]) -> None:
    """Both shell spellings execute piped commands without an interactive prompt."""
    result = subprocess.run(  # ruff: ignore[subprocess-without-shell-equals-true] -- fixed executable and argument list
        [sys.executable, "-m", "mnt.fiction.cli", *prefix, "--quiet"],
        input="version\nquit\n",
        capture_output=True,
        text=True,
        check=False,
    )
    assert result.returncode == 0, result.stderr
    assert __version__ in result.stdout


@pytest.mark.parametrize("kind", ["missing", "directory"])
def test_unreadable_script_returns_two(tmp_path: Path, capsys: pytest.CaptureFixture[str], kind: str) -> None:
    """Missing files and directories report the script-read failure and exit with 2."""
    path = tmp_path / "missing.fs" if kind == "missing" else tmp_path
    assert main(["-f", str(path)]) == 2
    assert "cannot read script" in capsys.readouterr().err


def test_log_is_written_on_failure(tmp_path: Path) -> None:
    log = tmp_path / "log.json"
    assert main(["-l", str(log), "-c", "version; ortho"]) == 1
    entries = json.loads(log.read_text(encoding="utf-8"))
    assert [entry["status"] for entry in entries] == ["ok", "error"]


def test_version_flag(capsys: pytest.CaptureFixture[str]) -> None:
    with pytest.raises(SystemExit) as exit_info:
        main(["--version"])
    assert exit_info.value.code == 0
    assert __version__ in capsys.readouterr().out


def test_module_runs_as_a_process() -> None:
    result = subprocess.run(
        [sys.executable, "-m", "mnt.fiction.cli", "-c", "version"], check=False, capture_output=True, text=True
    )
    assert result.returncode == 0, result.stderr
    assert __version__ in result.stdout


@pytest.mark.parametrize("prefix", [[], ["repl"]])
def test_interactive_interrupt_continues_and_eof_closes_log(
    tmp_path: Path, interactive_prompt: Mock, prefix: list[str]
) -> None:
    interactive_prompt.side_effect = [KeyboardInterrupt, "version", EOFError]
    log = tmp_path / "interactive.json"
    assert main([*prefix, "--log", str(log)]) == 0
    entries = json.loads(log.read_text(encoding="utf-8"))
    assert len(entries) == 1
    assert entries[0]["status"] == "ok"
    assert entries[0]["result"]["version"] == __version__


@pytest.mark.parametrize(
    ("text", "expected"),
    [
        pytest.param("", "read", id="command"),
        pytest.param("version; rea", "read", id="command-after-semicolon"),
        pytest.param("read --ty", "--type", id="option"),
        pytest.param("help;he", "help", id="adjacent-command"),
        pytest.param("help rea", "read", id="help-command"),
        pytest.param("read --type ", "tec", id="network-choice"),
        pytest.param("read --topology hex", "hexagonal", id="topology-choice"),
        pytest.param("gold -e ", "high_effort", id="effort-choice"),
        pytest.param("cell --library bes", "bestagon", id="library-choice"),
        pytest.param("ortho --topology odd_row", "odd_row_hex", id="arrangement-choice"),
    ],
)
def test_command_option_and_choice_completion(text: str, expected: str) -> None:
    completions = cli_app.CommandCompleter().get_completions(Document(text), CompleteEvent(completion_requested=True))
    assert expected in {completion.text for completion in completions}


def test_file_completion(tmp_path: Path) -> None:
    (tmp_path / "circuit.v").write_text("", encoding="utf-8")
    text = f'read "{tmp_path.as_posix()}/circ'
    completions = cli_app.CommandCompleter().get_completions(Document(text), CompleteEvent(completion_requested=True))
    assert "uit.v" in {completion.text for completion in completions}


def test_quit_stops_the_rest_of_a_script(tmp_path: Path) -> None:
    """`quit` in a script ends it, and the lines below it are not attempted."""
    script = tmp_path / "script.fs"
    script.write_text("version\nquit\nfrobnicate\n", encoding="utf-8")
    assert main(["-f", str(script)]) == 0


@pytest.mark.parametrize("prefix", [[], ["repl"]])
def test_interactive_continues_after_commands(tmp_path: Path, interactive_prompt: Mock, prefix: list[str]) -> None:
    """-i runs the shell once -c is done, as the C++ shell did."""
    interactive_prompt.side_effect = ["version", EOFError]
    log = tmp_path / "interactive.json"
    assert main([*prefix, "-i", "--log", str(log), "-c", "version"]) == 0
    entries = json.loads(log.read_text(encoding="utf-8"))
    assert [entry["command"] for entry in entries] == ["version", "version"]


def test_interactive_is_not_entered_after_quit(interactive_prompt: Mock) -> None:
    """`quit` behind -c means it, even with -i."""
    interactive_prompt.side_effect = [EOFError]
    assert main(["-i", "-c", "version; quit"]) == 0
    interactive_prompt.assert_not_called()


def test_quiet_keeps_errors_but_drops_informational_output(capsys: pytest.CaptureFixture[str]) -> None:
    """--quiet is for scripted runs: requested results and errors remain visible."""
    assert main(["-q", "-c", "version"]) == 0
    assert "compiled" in capsys.readouterr().out
    assert main(["-q", "-c", "frobnicate"]) == 1
    assert "unknown command" in capsys.readouterr().err


def test_history_write_failure_is_reported_once_and_swallowed(tmp_path: Path, monkeypatch: pytest.MonkeyPatch) -> None:
    """`prompt_toolkit` appends to the history file inside `prompt`, so a failing append would end
    the shell on the first command a user types. It costs the history alone instead."""

    def refuse(_self: object, _string: str) -> None:
        msg = "no space left on device"
        raise OSError(28, msg)

    monkeypatch.setattr(FileHistory, "store_string", refuse)
    reported: list[str] = []
    history = cli_app.ForgivingFileHistory(str(tmp_path / "history"), reported.append)
    history.store_string("version")
    history.store_string("ortho")
    assert len(reported) == 1
    assert "cannot write the command history" in reported[0]


def test_an_unusable_history_file_still_starts_the_shell(
    tmp_path: Path, monkeypatch: pytest.MonkeyPatch, interactive_prompt: Mock
) -> None:
    """A home the history cannot even be opened in leaves the shell without one, not without a prompt."""
    monkeypatch.setattr(cli_app, "ForgivingFileHistory", Mock(side_effect=OSError(13, "permission denied")))
    interactive_prompt.side_effect = ["version", EOFError]
    session = Session(log_path=tmp_path / "log.json")
    cli_app.repl(session)
    session.close()
    assert [entry["command"] for entry in session.log] == ["version"]


def test_prompt_dims_once_the_line_is_accepted(monkeypatch: pytest.MonkeyPatch) -> None:
    """The prompt is bright while typing and gray on the last paint, which leaves it gray above."""
    monkeypatch.setattr(cli_app, "get_app", lambda: Mock(is_done=False))
    active_style, text = cli_app.prompt_message()[0][:2]
    assert text == "fiction> "
    assert cli_app.PROMPT_STYLE.get_attrs_for_style_str(active_style).bold is True
    monkeypatch.setattr(cli_app, "get_app", lambda: Mock(is_done=True))
    done_style, text = cli_app.prompt_message()[0][:2]
    assert text == "fiction> "
    assert cli_app.PROMPT_STYLE.get_attrs_for_style_str(done_style).color == "808080"


def test_piped_entry_point() -> None:
    result = subprocess.run(
        [sys.executable, "-m", "mnt.fiction.cli", "--quiet"],
        input="version\nquit\n",
        capture_output=True,
        text=True,
        timeout=20,
        check=False,
    )
    assert result.returncode == 0, result.stderr
    assert "compiled" in result.stdout
    assert "fiction>" not in result.stdout


def test_installed_console_script() -> None:
    binary = Path(sys.executable).parent / ("fiction.exe" if os.name == "nt" else "fiction")
    assert binary.is_file(), "install the wheel before running the console-script contract"
    result = subprocess.run(  # ruff: ignore[subprocess-without-shell-equals-true] -- installed console script
        [str(binary), "--quiet", "-c", "version"], capture_output=True, text=True, timeout=20, check=False
    )
    assert result.returncode == 0, result.stderr
    assert "compiled" in result.stdout


def test_completion_respects_path_context(tmp_path: Path) -> None:
    directory = tmp_path / "with spaces"
    directory.mkdir()
    (directory / "circuit.v").write_text("", encoding="utf-8")
    event = CompleteEvent(completion_requested=True)
    candidates = list(CommandCompleter().get_completions(Document(f'read "{directory}/circ'), event))
    assert any("uit.v" in candidate.text for candidate in candidates)
    assert not list(CommandCompleter().get_completions(Document(f"tt {directory}/circ"), event))


@pytest.mark.skipif(not hasattr(engines, "clustercomplete"), reason="pyfiction was built without ALGLIB")
def test_clustercomplete_reports_ground_state_space(resources_dir: Path, tmp_path: Path) -> None:
    """The reporting flag emits native Ground State Space statistics and logs a simulation result."""
    log = tmp_path / "simulation.json"
    result = subprocess.run(  # ruff: ignore[subprocess-without-shell-equals-true] -- fixed interpreter and trusted test resource
        [
            sys.executable,
            "-m",
            "mnt.fiction.cli",
            "--log",
            str(log),
            "-c",
            f'read "{resources_dir / "siqad_or_gate.sqd"}"; clustercomplete -r',
        ],
        check=True,
        capture_output=True,
        text=True,
        timeout=20,
        shell=False,
    )
    assert "Ground State Space took" in result.stdout
    entries = json.loads(log.read_text(encoding="utf-8"))
    assert entries[-1]["result"]["cell_layout"]["simulation"]["stable_states"] >= 1


@pytest.mark.parametrize("source", ["script", "network", "hardlink"])
def test_log_cannot_replace_input(tmp_path: Path, capsys: pytest.CaptureFixture[str], source: str) -> None:
    """A conflicting statistics log must leave scripts and imported files intact."""
    path = tmp_path / ("run.fs" if source == "script" else "and.pla")
    original = b"version\n" if source == "script" else b".i 2\n.o 1\n11 1\n.e\n"
    path.write_bytes(original)
    log = path
    if source == "hardlink":
        log = tmp_path / "log.json"
        log.hardlink_to(path)
    args = ["-f", str(path)] if source == "script" else ["-c", f'read "{path}"']

    assert main(["--log", str(log), *args]) == (2 if source == "script" else 1)
    assert "log" in capsys.readouterr().err
    assert path.read_bytes() == original
    assert log.samefile(path)


@pytest.mark.parametrize("command", ["write_dot -n", "show -n --silent -o"])
def test_log_cannot_replace_output(tmp_path: Path, capsys: pytest.CaptureFixture[str], command: str) -> None:
    """Reject conflicting outputs before either writer touches the destination."""
    path = tmp_path / "circuit.dot"
    path.write_bytes(b"existing")
    assert main(["--log", str(path), "-c", f'generate mux -b 1; {command} "{path}"']) == 1
    assert "statistics log" in capsys.readouterr().err
    assert path.read_bytes() == b"existing"
