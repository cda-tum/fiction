# Copyright (c) 2018 - 2023 Marcel Walter
# Copyright (c) 2023 - present Chair for Design Automation, Technical University of Munich
# All rights reserved.
#
# SPDX-License-Identifier: MIT
#
# Licensed under the MIT License

"""Argument parsing and quote-aware shell tokenization."""

from __future__ import annotations

import argparse
import math
import sys
import textwrap
from functools import partial
from typing import TYPE_CHECKING, NoReturn

from mnt.fiction.cli.errors import CommandError, HelpRequested

if sys.version_info >= (3, 12):
    from typing import override
else:
    from typing_extensions import override

if TYPE_CHECKING:
    from pathlib import Path

    from _typeshed import SupportsWrite


class DefaultsFormatter(argparse.RawDescriptionHelpFormatter):
    """A help formatter that states each option's default next to the option itself.

    ``argparse.ArgumentDefaultsHelpFormatter`` would also append ``(default: False)`` to every flag,
    which says nothing; only options that take a value and carry a real default get the suffix here.
    """

    # an override of argparse's method, which does not need the formatter either
    @override
    def _get_help_string(self, action: argparse.Action) -> str:
        """Return the option's help, with its default appended when it has a meaningful one.

        Args:
            action: The action being rendered.

        Returns:
            The help string shown for the option.
        """
        text = action.help or ""
        if (
            action.default is None
            or action.default is argparse.SUPPRESS
            or isinstance(action.default, bool)
            or "%(default)" in text
            or "(default:" in text
        ):
            return text
        return f"{text} (default: %(default)s)"


class Parser(argparse.ArgumentParser):
    """An argument parser that reports through exceptions instead of exiting the process.

    Attributes:
        actions: Arguments in declaration order, for help and completion.
    """

    def __init__(self, name: str, description: str, *, inputs: str, example: str, unavailable: str | None) -> None:
        """Create the parser of one command.

        Args:
            name: The command name, shown as the program name in usage lines.
            description: The command's docstring, shown by ``-h``.
            inputs: The command's input requirements.
            example: A shell invocation of the command.
            unavailable: The missing capability, or None when available.
        """
        summary, _, restrictions = description.partition("\n\n")
        self.restrictions = unavailable or restrictions or "No additional restrictions."
        self.example = example
        super().__init__(
            prog=name,
            description=f"{summary}\n\nInputs:\n  {inputs}",
            allow_abbrev=False,
            formatter_class=DefaultsFormatter,
        )

    @property
    def actions(self) -> list[argparse.Action]:
        """Argparse's actions, including grouped arguments, for completion.

        Returns:
            Arguments in declaration order.
        """
        return self._actions

    @override
    def error(self, message: str) -> NoReturn:
        """Turn a usage error into a :class:`CommandError` that carries the usage line.

        Args:
            message: The error message ``argparse`` produced.

        Raises:
            CommandError: Always.
        """
        msg = f"{message}\n{self.format_usage().rstrip()}"
        raise CommandError(msg)

    # an override of argparse's method, which does not need the parser either
    @override
    def exit(self, status: int = 0, message: str | None = None) -> NoReturn:
        """Never exit the process.

        Args:
            status: The exit status ``argparse`` intended.
            message: The message ``argparse`` intended to print.

        Raises:
            CommandError: When the status signals an error.
            HelpRequested: Otherwise.
        """
        if status:
            raise CommandError(message or "invalid arguments")
        raise HelpRequested(message or "")

    @override
    def format_help(self, formatter: argparse.HelpFormatter | None = None) -> str:
        """Render options with their defaults, the restrictions, and a shell example.

        Args:
            formatter: Optional argparse formatter on Python 3.15 and newer.

        Returns:
            Detailed plain-text command help.

        Raises:
            TypeError: If a formatter is supplied on Python older than 3.15.
        """
        if sys.version_info >= (3, 15):
            help_text = super().format_help(formatter)
        else:
            if formatter is not None:
                msg = "a custom help formatter requires Python 3.15 or newer"
                raise TypeError(msg)
            help_text = super().format_help()
        return (
            help_text
            + "\nRestrictions:\n"
            + textwrap.indent(self.restrictions, "  ")
            + f"\n\nExample:\n  {self.example}\n"
        )

    @override
    def print_help(self, file: SupportsWrite[str] | None = None) -> None:
        """Hand the help text to the session instead of writing it to a stream.

        Args:
            file: Ignored; kept for the ``argparse`` signature.

        Raises:
            HelpRequested: Always, carrying the formatted help.
        """
        del file
        raise HelpRequested(self.format_help())


def tokenize(line: str, *, incomplete: bool = False) -> list[list[str]]:
    """Split commands, preserving quoted separators and literal Windows backslashes.

    Args:
        line: Commands separated by unquoted semicolons; unquoted # starts a comment.
        incomplete: Permit an open quote and retain the last empty word for completion.

    Returns:
        Commands containing decoded words.

    Raises:
        ValueError: An execution line contains an unclosed quote.
    """
    commands: list[list[str]] = []
    words: list[str] = []
    word = ""
    quote = ""
    started = False
    for char in line:
        if quote:
            if char == quote:
                quote = ""
            else:
                word += char
        elif char in "\"'":
            quote = char
            started = True
        elif char == "#":
            break
        elif char == ";" or char.isspace():
            if started:
                words.append(word)
                word, started = "", False
            if char == ";":
                if words:
                    commands.append(words)
                words = []
        else:
            word += char
            started = True
    if quote and not incomplete:
        msg = "unclosed quote"
        raise ValueError(msg)
    if started or incomplete:
        words.append(word)
    if words:
        commands.append(words)
    return commands


def integer(value: str, *, minimum: int = 0, maximum: int = 2**32 - 1) -> int:
    """Parse an integer within the native parameter's bounds.

    Args:
        value: The user's argument.
        minimum: The smallest accepted integer.
        maximum: The largest accepted integer.

    Returns:
        The validated integer.

    Raises:
        argparse.ArgumentTypeError: The value falls outside the bounds.
    """
    result = int(value)
    if result < minimum:
        msg = f"must be at least {minimum}"
        raise argparse.ArgumentTypeError(msg)
    if result > maximum:
        msg = f"must be at most {maximum}"
        raise argparse.ArgumentTypeError(msg)
    return result


positive_int = partial(integer, minimum=1)
"""A positive native 32-bit integer."""

seed = partial(integer, maximum=2**64 - 1)
"""An unsigned native 64-bit random seed."""


def finite_float(value: str) -> float:
    """Parse a finite floating-point argument.

    Args:
        value: The user's argument.

    Returns:
        The finite number.

    Raises:
        argparse.ArgumentTypeError: The value is NaN or infinite.
    """
    result = float(value)
    if not math.isfinite(result):
        msg = "expected a finite number"
        raise argparse.ArgumentTypeError(msg)
    return result


def positive_float(value: str) -> float:
    """Parse a positive finite floating-point argument.

    Args:
        value: The user's argument.

    Returns:
        The positive number.

    Raises:
        argparse.ArgumentTypeError: The value is not positive and finite.
    """
    result = finite_float(value)
    if result <= 0:
        msg = "must be positive"
        raise argparse.ArgumentTypeError(msg)
    return result


def nonnegative_float(value: str) -> float:
    """Parse a nonnegative finite floating-point argument.

    Args:
        value: The user's argument.

    Returns:
        The nonnegative number.

    Raises:
        argparse.ArgumentTypeError: The value is negative or not finite.
    """
    result = finite_float(value)
    if result < 0:
        msg = "cannot be negative"
        raise argparse.ArgumentTypeError(msg)
    return result


def probability(value: str) -> float:
    """Parse a finite probability in (0, 1].

    Args:
        value: The user's argument.

    Returns:
        The probability.

    Raises:
        argparse.ArgumentTypeError: The value is outside (0, 1] or not finite.
    """
    result = finite_float(value)
    if not 0 < result <= 1:
        msg = "must be in (0, 1]"
        raise argparse.ArgumentTypeError(msg)
    return result


def existing_file(path: Path, suffixes: tuple[str, ...]) -> Path:
    """Check that a path is a readable file of an accepted format.

    Args:
        path: The path the user gave.
        suffixes: The suffixes the reader accepts.

    Returns:
        The path itself.

    Raises:
        CommandError: The path is missing, a directory, or of another format.
    """
    if path.is_dir():
        msg = f"'{path}' is a directory; give one file to read"
        raise CommandError(msg)
    if not path.is_file():
        msg = f"no such file: '{path}'"
        raise CommandError(msg)
    if suffixes and path.suffix.lower() not in suffixes:
        accepted = " or ".join(suffixes)
        msg = f"'{path.suffix}' is not {accepted}; use 'read' to choose the reader by suffix"
        raise CommandError(msg)
    return path
