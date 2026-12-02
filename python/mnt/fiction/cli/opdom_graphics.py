# Copyright (c) 2018 - 2023 Marcel Walter
# Copyright (c) 2023 - present Chair for Design Automation, Technical University of Munich
# All rights reserved.
#
# SPDX-License-Identifier: MIT
#
# Licensed under the MIT License

"""Inline bitmap transport for terminals with Kitty or SIXEL graphics."""

from __future__ import annotations

import base64
import os
import re
import struct
import zlib
from contextlib import suppress
from typing import TYPE_CHECKING

if os.name == "posix":
    import fcntl
    import termios

if TYPE_CHECKING:
    from rich.console import Console


def graphics_protocol(console: Console, requested: str) -> str:
    """Choose graphics only for an actual terminal output stream.

    Returns:
        The chosen protocol, or text for pipes, multiplexers, and unknown terminals.
    """
    if not console.is_terminal or not console.file.isatty() or console.no_color or console.options.ascii_only:
        return "text"
    term = os.environ.get("TERM", "")
    if os.environ.get("TMUX", "") or os.environ.get("STY", "") or term.startswith(("screen", "tmux")):
        return "text"
    if requested != "auto":
        return requested
    if term in {"xterm-kitty", "xterm-ghostty"}:
        return "kitty"
    konsole = os.environ.get("KONSOLE_VERSION", "")
    if (re.fullmatch(r"[0-9]{6}", konsole) and konsole >= "220400") or os.environ.get("TERM_PROGRAM") in {
        "WezTerm",
        "iTerm.app",
    }:
        return "sixel"
    return "text"


def cell_pixels(console: Console) -> tuple[float, float]:
    """Read character-cell geometry without querying terminal input.

    Returns:
        Width and height in pixels, assuming 8 by 16 when the terminal supplies no dimensions.
    """
    if os.name == "posix":
        # Redirected streams and terminals without pixel geometry use the fallback below.
        with suppress(AttributeError, OSError, ValueError):
            geometry = fcntl.ioctl(console.file.fileno(), termios.TIOCGWINSZ, bytes(8))
            rows, columns, width, height = struct.unpack("HHHH", geometry)
            if rows and columns and width and height:
                return width / columns, height / rows
    return 8, 16


def bitmap_sequence(rows: list[bytes], palette: tuple[bytes, ...], protocol: str) -> str:
    """Encode a top-first indexed raster for direct display, without a plotting dependency.

    Returns:
        A terminal graphics sequence containing an RGB bitmap of the given dimensions.
    """
    if protocol == "kitty":
        return _kitty_bitmap(rows, palette)
    width, height = len(rows[0]), len(rows)
    parts = [f'\x1bP0;0;0q"1;1;{width};{height}']
    for index, rgb in enumerate(palette):
        percent = ";".join(str(round(value * 100 / 255)) for value in rgb)
        parts.append(f"#{index};2;{percent}")
    for start in range(0, height, 6):
        if start:
            parts.append("-")
        band = rows[start : start + 6]
        for index in range(len(palette)):
            masks = bytearray(width)
            for bit, row in enumerate(band):
                for x, pixel in enumerate(row):
                    if pixel == index:
                        masks[x] |= 1 << bit
            if any(masks):
                parts.extend((f"#{index}", "".join(chr(63 + mask) for mask in masks), "$"))
    parts.append("\x1b\\")
    return "".join(parts)


def _kitty_bitmap(rows: list[bytes], palette: tuple[bytes, ...]) -> str:
    """Transmit compressed RGB in the protocol's 4096-byte base64 chunks.

    Returns:
        One transmit-and-display command followed by any continuation chunks.
    """
    rgb = b"".join(palette[index] for row in rows for index in row)
    encoded = base64.b64encode(zlib.compress(rgb)).decode("ascii")
    header = f"a=T,q=2,f=24,o=z,s={len(rows[0])},v={len(rows)},"
    chunks = []
    for start in range(0, len(encoded), 4096):
        chunk = encoded[start : start + 4096]
        more = int(start + len(chunk) < len(encoded))
        chunks.append(f"\x1b_G{header}m={more};{chunk}\x1b\\")
        header = ""
    return "".join(chunks)
