# Copyright (c) 2018 - 2023 Marcel Walter
# Copyright (c) 2023 - present Chair for Design Automation, Technical University of Munich
# All rights reserved.
#
# SPDX-License-Identifier: MIT
#
# Licensed under the MIT License

"""The four stores of the shell and the one description of each element type.

The dictionaries the ``describe_*`` functions return feed ``store``, ``ps``, and the JSON log alike,
so the three never disagree.
"""

from __future__ import annotations

from dataclasses import dataclass
from typing import TYPE_CHECKING, Generic, TypeAlias, TypeVar, cast

from mnt.fiction.cli.errors import CommandError
from mnt.fiction.cli.topologies import DISPLAY_NAMES, topology_name
from mnt.pyfiction.fcn import area
from mnt.pyfiction.inml import inml_layout
from mnt.pyfiction.layouts import cartesian_gate_layout, hexagonal_gate_layout, shifted_cartesian_gate_layout
from mnt.pyfiction.mol_qca import mol_qca_layout
from mnt.pyfiction.networks import aig_network, get_name, mig_network, technology_network, xag_network
from mnt.pyfiction.qca import qca_layout
from mnt.pyfiction.sidb import charge_distribution, row_of, sidb_layout
from mnt.pyfiction.synthesis import dynamic_truth_table
from mnt.pyfiction.verification import critical_path_length_and_throughput

if TYPE_CHECKING:
    from collections.abc import Iterator

    from mnt.pyfiction.sidb.simulation import sidb_simulation_result

Network: TypeAlias = aig_network | xag_network | mig_network | technology_network
"""Logic network types held by the shell."""
GateLayout: TypeAlias = cartesian_gate_layout | shifted_cartesian_gate_layout | hexagonal_gate_layout
"""The supported gate-level layout families; each holds one of four arrangements unless Cartesian."""
CellLayout: TypeAlias = qca_layout | inml_layout | mol_qca_layout | sidb_layout
"""Cell-level layout types held by the shell."""

NETWORK_TYPES: dict[type[Network], str] = {
    aig_network: "AIG",
    xag_network: "XAG",
    mig_network: "MIG",
    technology_network: "TEC",
}
"""The network classes and the type names ``read --type`` accepts, lowercased."""


TECHNOLOGIES: dict[type[CellLayout], str] = {
    qca_layout: "QCA",
    inml_layout: "iNML",
    mol_qca_layout: "molQCA",
    sidb_layout: "SiDB",
}
"""The cell-level layout classes and their technology names."""

MAX_PRINTED_TRUTH_TABLE_VARS = 8
"""Larger truth tables are described by their variable count alone."""

T = TypeVar("T")


@dataclass
class CellEntry:
    """An element of the cell-level layout store: a layout and, once simulated, its simulation result.

    Attributes:
        layout: The cell-level layout.
        result: The physical simulation result of an SiDB layout; ``None`` until an engine ran.
        engine: The name of the engine that produced ``result``.
    """

    layout: CellLayout
    result: sidb_simulation_result | None = None
    engine: str | None = None


class Store(Generic[T]):
    """A list of elements with one active element, the one commands work on.

    Attributes:
        kind: What the store holds, for messages.
        items: The elements in insertion order.
        active: The index of the active element; ``None`` while the store is empty.
    """

    def __init__(self, kind: str) -> None:
        """Create an empty store.

        Args:
            kind: What the store holds, for messages.
        """
        self.kind = kind
        self.items: list[T] = []
        self.active: int | None = None
        self._attachments: list[dict[str, object]] = []

    def __len__(self) -> int:
        """Return the number of elements.

        Returns:
            The element count.
        """
        return len(self.items)

    def __iter__(self) -> Iterator[T]:
        """Iterate over the elements in insertion order.

        Returns:
            An iterator over the elements.
        """
        return iter(self.items)

    def add(self, item: T, **attachments: object) -> None:
        """Append an element and make it the active one.

        Args:
            item: The element.
            **attachments: Data that belongs to the element but not to its type, such as the input mapping of a
                layout whose inputs were duplicated; :meth:`attached` returns it while the element is active.
        """
        self.items.append(item)
        self._attachments.append(attachments)
        self.active = len(self.items) - 1

    def attached(self, key: str) -> object | None:
        """Return data attached to the active element.

        Args:
            key: The keyword the data was attached under.

        Returns:
            The data, or ``None`` when the store is empty or nothing is attached under ``key``.
        """
        if self.active is None:
            return None
        return self._attachments[self.active].get(key)

    def current(self) -> T:
        """Return the active element.

        Returns:
            The active element.

        Raises:
            CommandError: When the store is empty.
        """
        if self.active is None:
            msg = f"no {self.kind} in store"
            raise CommandError(msg)
        return self.items[self.active]

    def select(self, position: int) -> None:
        """Make an element the active one.

        Args:
            position: The element's position as the shell numbers it, counting from 1.

        Raises:
            CommandError: When the position is out of range.
        """
        if not 1 <= position <= len(self.items):
            held = f"the store holds {len(self.items)}" if self.items else "the store is empty"
            msg = f"{self.kind} {position} is out of range; {held}"
            raise CommandError(msg)
        self.active = position - 1

    @property
    def position(self) -> int | None:
        """The active element's position as the shell shows it, counting from 1.

        Returns:
            The position, or ``None`` while the store is empty.
        """
        return None if self.active is None else self.active + 1

    def pop(self) -> T:
        """Remove the active element and select its predecessor, or the first remaining element.

        Returns:
            The removed element.

        Raises:
            CommandError: When the store is empty.
        """
        if self.active is None:
            msg = f"no {self.kind} in store"
            raise CommandError(msg)
        item = self.items.pop(self.active)
        del self._attachments[self.active]
        self.active = max(self.active - 1, 0) if self.items else None
        return item

    def clear(self) -> None:
        """Remove every element."""
        self.items.clear()
        self._attachments.clear()
        self.active = None


def element_name(element: object) -> str:
    """Return the name of a store element, or an empty string for elements without one.

    This is where every ``name`` in a description comes from, so the status line, ``store``, and the
    log never disagree. It stays cheap, because the status line asks for it on every keystroke.

    Args:
        element: A truth table, network, layout, or cell entry.

    Returns:
        The name.
    """
    if isinstance(element, CellEntry):
        element = element.layout
    if isinstance(element, Network):
        return str(get_name(element))
    if isinstance(element, GateLayout | CellLayout):
        return str(element.get_layout_name())
    return ""


def describe_truth_table(tt: dynamic_truth_table) -> dict[str, object]:
    """Describe a truth table.

    Args:
        tt: The truth table.

    Returns:
        ``vars``, plus ``hex`` and ``binary`` for up to :data:`MAX_PRINTED_TRUTH_TABLE_VARS` variables.
    """
    description: dict[str, object] = {"vars": tt.num_vars()}
    if tt.num_vars() <= MAX_PRINTED_TRUTH_TABLE_VARS:
        description["hex"] = tt.to_hex()
        description["binary"] = tt.to_binary()
    return description


def describe_network(network: Network) -> dict[str, object]:
    """Describe a logic network.

    Args:
        network: The network.

    Returns:
        ``name``, ``type``, ``inputs``, ``outputs``, ``gates``, and ``depth``.
    """
    return {
        "name": element_name(network),
        "type": NETWORK_TYPES[type(network)],
        "inputs": network.num_pis(),
        "outputs": network.num_pos(),
        "gates": network.num_gates(),
        "depth": network.depth(),
    }


def describe_gate_layout(layout: GateLayout, *, timing: bool = False) -> dict[str, object]:
    """Describe a gate-level layout.

    Args:
        layout: The layout.
        timing: Traverse the layout to compute critical path and throughput.

    Returns:
        Name, topology, clocking scheme, size, I/O and gate counts, and optional timing statistics.
        ``throughput`` is the denominator ``x`` of the throughput ``1/x``.
    """
    description: dict[str, object] = {
        "name": element_name(layout),
        "topology": topology_name(layout),
        "clocking": layout.get_clocking_scheme_name(),
        "size": {"x": layout.width(), "y": layout.height(), "area": layout.area()},
        "inputs": layout.num_pis(),
        "outputs": layout.num_pos(),
        "gates": layout.num_gates(),
        "wires": layout.num_wires(),
        "crossings": layout.num_crossings(),
        "synchronization_elements": layout.num_se(),
    }
    if timing:
        critical_path, throughput = critical_path_length_and_throughput(layout)
        description.update(critical_path=critical_path, throughput=throughput)
    return description


def describe_cell_layout(entry: CellEntry) -> dict[str, object]:
    """Describe a cell-level layout and, when present, its simulation result.

    Args:
        entry: The store element.

    Returns:
        Name, technology, size in cells, I/O and dot or cell counts; for SiDB layouts the lattice and defect count;
        for QCA and iNML layouts the ``tile`` size, i.e., the cells per clock zone; and a ``simulation`` section once
        simulated.
    """
    layout = entry.layout
    description: dict[str, object] = {
        "name": element_name(entry),
        "technology": TECHNOLOGIES[type(layout)],
        "area_nm2": area(layout),
    }
    if isinstance(layout, sidb_layout):
        description["lattice"] = layout.get_lattice().name
        if layout.is_empty():
            description["size"] = {"x": 0, "y": 0}
        else:
            north_west, south_east = layout.bounding_box()
            description["size"] = {
                "x": south_east.x - north_west.x + 1,
                "y": row_of(south_east) - row_of(north_west) + 1,
            }
    else:
        description["size"] = {"x": layout.width(), "y": layout.height(), "z": layout.layers(), "area": layout.area()}
        if not isinstance(layout, mol_qca_layout):
            description["tile"] = {"x": layout.get_tile_size_x(), "y": layout.get_tile_size_y()}
    description["inputs"] = layout.num_pis()
    description["outputs"] = layout.num_pos()
    if isinstance(layout, sidb_layout):
        description["dots"] = layout.num_dots()
        description["defects"] = layout.num_defects()
    else:
        description["cells"] = layout.num_cells()
    if entry.result is not None:
        description["simulation"] = describe_simulation(entry)
    return description


def describe_simulation(entry: CellEntry) -> dict[str, object]:
    """Describe the simulation result attached to a cell entry.

    Args:
        entry: A store element with a result.

    Returns:
        The engine, the number of physically valid charge distributions, the ground state energy in
        eV, and the runtime in seconds.
    """
    result = entry.result
    if result is None:
        return {}
    ground_states = result.groundstates()
    return {
        "engine": entry.engine,
        "stable_states": len(result.charge_distributions),
        "ground_state_energy_ev": ground_states[0].energy() if ground_states else None,
        "runtime_s": result.simulation_runtime.total_seconds(),
    }


def ground_state(entry: CellEntry) -> charge_distribution | None:
    """Return the ground state of a simulated cell entry.

    Args:
        entry: The store element.

    Returns:
        The lowest-energy charge distribution, or ``None`` when the entry is not simulated or the
        simulation found no physically valid state.
    """
    if entry.result is None:
        return None
    states = entry.result.groundstates()
    return states[0] if states else None


def describe(element: object, *, timing: bool = False) -> dict[str, object]:
    """Describe any store element.

    Args:
        element: A truth table, network, gate-level layout, or cell entry.
        timing: Include gate-level timing statistics, which require a layout traversal.

    Returns:
        The element's description.

    Raises:
        TypeError: When the element is of no store type.
    """
    if isinstance(element, dynamic_truth_table):
        return describe_truth_table(element)
    if isinstance(element, Network):
        return describe_network(element)
    if isinstance(element, GateLayout):
        return describe_gate_layout(element, timing=timing)
    if isinstance(element, CellEntry):
        return describe_cell_layout(element)
    msg = f"cannot describe {type(element).__name__}"
    raise TypeError(msg)


def size_and_depth(before: Network | None, after: Network) -> str:
    """Render the size and the depth an optimization left behind.

    Both numbers belong in the line because the passes do not optimize the same metric: cut
    rewriting, resubstitution, and refactoring reduce the gate count, while balancing reduces the
    depth and pays for it in gates.

    Args:
        before: The network the pass consumed, or ``None`` when the pass provided its own input.
        after: The network the pass produced.

    Returns:
        The line, e.g. ``17 -> 18 gates, depth 6 -> 5``.
    """
    if before is None:
        return f"{after.num_gates()} gates, depth {after.depth()}"
    return f"{before.num_gates()} -> {after.num_gates()} gates, depth {before.depth()} -> {after.depth()}"


def one_line(description: dict[str, object]) -> str:
    """Render a compact confirmation for a created or selected element.

    Args:
        description: A dictionary from :func:`describe`.

    Returns:
        The line, e.g. ``mux21 (TEC) - I/O: 3/1, gates: 3``.
    """
    parts: list[str] = []
    name = description.get("name")
    kind = description.get("type") or description.get("technology") or description.get("topology")
    kind = DISPLAY_NAMES.get(str(kind), kind)
    head = f"{name} ({kind})" if name else str(kind or "")
    size = description.get("size")
    if isinstance(size, dict):
        size = cast("dict[str, object]", size)
        dims = [str(size[axis]) for axis in ("x", "y", "z") if axis in size and (axis != "z" or size[axis] != 1)]
        parts.append(" x ".join(dims))
    if "inputs" in description:
        parts.append(f"I/O: {description['inputs']}/{description['outputs']}")
    parts.extend(f"{key}: {description[key]}" for key in ("gates", "dots", "cells", "vars") if key in description)
    simulation = description.get("simulation")
    if isinstance(simulation, dict):
        simulation = cast("dict[str, object]", simulation)
        parts.append(f"simulated with {simulation['engine']}: {simulation['stable_states']} stable states")
    body = ", ".join(parts)
    return f"{head} - {body}" if head and body else head or body
