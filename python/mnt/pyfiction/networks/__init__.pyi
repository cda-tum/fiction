# Copyright (c) 2018 - 2023 Marcel Walter
# Copyright (c) 2023 - present Chair for Design Automation, Technical University of Munich
# All rights reserved.
#
# SPDX-License-Identifier: MIT
#
# Licensed under the MIT License

"""Logic networks, node queries, and truth-table simulation."""

from typing import overload

import mnt.pyfiction.inml
import mnt.pyfiction.layouts
import mnt.pyfiction.mol_qca
import mnt.pyfiction.qca
import mnt.pyfiction.sidb
from mnt.pyfiction.networks import io as io

class technology_network:
    """
    A logic network with explicit gates, buffers, and fanout nodes.

    Identical gates can remain separate nodes because the network disables
    structural hashing. Buffers compute the identity function and count
    toward the network size. A buffer with multiple loads acts as a fanout.
    Use ``synthesis.convert_network`` to convert another network to this type.
    """

    def __init__(self) -> None:
        """Create an empty logic network."""

    def size(self) -> int:
        """Return the number of nodes, including inputs and constants."""

    def num_gates(self) -> int:
        """Return the number of logic gates."""

    def num_pis(self) -> int:
        """Return the number of primary inputs."""

    def num_pos(self) -> int:
        """Return the number of primary outputs."""

    def depth(self) -> int:
        """Return the number of gates on the longest input-to-output path."""

    def nodes(self) -> list[int]:
        """Return a list of integer node IDs, including inputs and constants."""

    def gates(self) -> list[int]:
        """Return the node IDs of the gates as a list."""

    def pis(self) -> list[int]:
        """Return the input node IDs in primary input order."""

    def pos(self) -> list[int]:
        """Return the node IDs driving the primary outputs in declaration order."""

    def fanins(self, n: int) -> list[int]:
        """
        List the nodes that drive a node's inputs.

        Args:
            n: Node ID.

        Returns:
            A list of node IDs in input order. IDs do not encode edge polarity.
        """

    def is_constant(self, n: int) -> bool:
        """
        Test whether a node represents a constant.

        Args:
            n: Node ID.

        Returns:
            True if the node is constant.
        """

    def is_pi(self, n: int) -> bool:
        """
        Test whether a node is a primary input.

        Args:
            n: Node ID.

        Returns:
            True if the node is a primary input.
        """

    def has_name(self, n: int) -> bool:
        """
        Test whether a node has a signal name.

        Args:
            n: Node ID.

        Returns:
            True if a signal name is set.
        """

    def get_name(self, n: int) -> str:
        """
        Look up a node's signal name.

        Args:
            n: Node ID.

        Returns:
            The name of the uncomplemented signal.

        Raises:
            IndexError: No name is set for this signal.
        """

    def set_name(self, n: int, name: str) -> None:
        """
        Name a signal in place.

        Args:
            n: Node ID.
            name: New name.
        """

    def has_output_name(self, index: int) -> bool:
        """
        Test whether a primary output has a name.

        Args:
            index: Zero-based primary output index.

        Returns:
            True if an output name is set.
        """

    def get_output_name(self, index: int) -> str:
        """
        Look up a primary output by index.

        Args:
            index: Zero-based primary output index.

        Returns:
            The assigned output name.

        Raises:
            IndexError: No name is set for this output.
        """

    def set_output_name(self, index: int, name: str) -> None:
        """
        Name a primary output in place.

        Args:
            index: Zero-based primary output index.
            name: New name.
        """

    def is_po(self, n: int) -> bool:
        """
        Test whether a node drives a primary output.

        Args:
            n: Node ID.

        Returns:
            True if at least one output uses this node.
        """

    def is_buf(self, n: int) -> bool:
        """
        Check for an identity buffer.

        Args:
            n: Node ID.

        Returns:
            True for identity buffers, including fanout nodes. Primary inputs
            are not buffers.
        """

    def is_fanout(self, n: int) -> bool:
        """
        Check for a buffer with more than one outgoing connection.

        Args:
            n: Node ID.

        Returns:
            True if the node is a buffer with more than one outgoing connection.
        """

    def is_inv(self, n: int) -> bool:
        """
        Check for an inverter.

        Args:
            n: Node ID.

        Returns:
            True if the node is an inverter.
        """

    def is_and(self, n: int) -> bool:
        """
        Check for an AND gate.

        Args:
            n: Node ID.

        Returns:
            True if the node is an AND gate.
        """

    def is_or(self, n: int) -> bool:
        """
        Check for an OR gate.

        Args:
            n: Node ID.

        Returns:
            True if the node is an OR gate.
        """

    def is_xor(self, n: int) -> bool:
        """
        Check for an XOR gate.

        Args:
            n: Node ID.

        Returns:
            True if the node is an XOR gate.
        """

    def is_maj(self, n: int) -> bool:
        """
        Check for a majority gate.

        Args:
            n: Node ID.

        Returns:
            True if the node is a majority gate.
        """

    def is_nand(self, n: int) -> bool:
        """
        Check for a NAND gate.

        Args:
            n: Node ID.

        Returns:
            True if the node is a NAND gate.
        """

    def is_nor(self, n: int) -> bool:
        """
        Check for a NOR gate.

        Args:
            n: Node ID.

        Returns:
            True if the node is a NOR gate.
        """

    def is_xnor(self, n: int) -> bool:
        """
        Check for an XNOR gate.

        Args:
            n: Node ID.

        Returns:
            True if the node is an XNOR gate.
        """

    def po_index(self, n: int) -> int:
        """
        Return the first output index driven by a node.

        Args:
            n: Node ID.

        Returns:
            The zero-based index, or 4294967295 if the node drives no output.
        """

    def po_at(self, index: int) -> int:
        """
        Look up the driver of a primary output.

        Args:
            index: Output index in the range ``0 <= index < num_pos()``.

        Returns:
            The node ID driving this output.
        """

class aig_network:
    """An AND-inverter graph (AIG) with node and output names."""

    def __init__(self) -> None:
        """Create an empty logic network."""

    def size(self) -> int:
        """Return the number of nodes, including inputs and constants."""

    def num_gates(self) -> int:
        """Return the number of logic gates."""

    def num_pis(self) -> int:
        """Return the number of primary inputs."""

    def num_pos(self) -> int:
        """Return the number of primary outputs."""

    def depth(self) -> int:
        """Return the number of gates on the longest input-to-output path."""

    def nodes(self) -> list[int]:
        """Return a list of integer node IDs, including inputs and constants."""

    def gates(self) -> list[int]:
        """Return the node IDs of the gates as a list."""

    def pis(self) -> list[int]:
        """Return the input node IDs in primary input order."""

    def pos(self) -> list[int]:
        """Return the node IDs driving the primary outputs in declaration order."""

    def fanins(self, n: int) -> list[int]:
        """
        List the nodes that drive a node's inputs.

        Args:
            n: Node ID.

        Returns:
            A list of node IDs in input order. IDs do not encode edge polarity.
        """

    def is_constant(self, n: int) -> bool:
        """
        Test whether a node represents a constant.

        Args:
            n: Node ID.

        Returns:
            True if the node is constant.
        """

    def is_pi(self, n: int) -> bool:
        """
        Test whether a node is a primary input.

        Args:
            n: Node ID.

        Returns:
            True if the node is a primary input.
        """

    def has_name(self, n: int) -> bool:
        """
        Test whether a node has a signal name.

        Args:
            n: Node ID.

        Returns:
            True if a signal name is set.
        """

    def get_name(self, n: int) -> str:
        """
        Look up a node's signal name.

        Args:
            n: Node ID.

        Returns:
            The name of the uncomplemented signal.

        Raises:
            IndexError: No name is set for this signal.
        """

    def set_name(self, n: int, name: str) -> None:
        """
        Name a signal in place.

        Args:
            n: Node ID.
            name: New name.
        """

    def has_output_name(self, index: int) -> bool:
        """
        Test whether a primary output has a name.

        Args:
            index: Zero-based primary output index.

        Returns:
            True if an output name is set.
        """

    def get_output_name(self, index: int) -> str:
        """
        Look up a primary output by index.

        Args:
            index: Zero-based primary output index.

        Returns:
            The assigned output name.

        Raises:
            IndexError: No name is set for this output.
        """

    def set_output_name(self, index: int, name: str) -> None:
        """
        Name a primary output in place.

        Args:
            index: Zero-based primary output index.
            name: New name.
        """

    def is_and(self, n: int) -> bool:
        """
        Check for an AND gate.

        Args:
            n: Node ID.

        Returns:
            True if the node is an AND gate.
        """

    def is_or(self, n: int) -> bool:
        """
        Check for an OR gate.

        Args:
            n: Node ID.

        Returns:
            True if the node is an OR gate.
        """

    def is_xor(self, n: int) -> bool:
        """
        Check for an XOR gate.

        Args:
            n: Node ID.

        Returns:
            True if the node is an XOR gate.
        """

    def is_maj(self, n: int) -> bool:
        """
        Check for a majority gate.

        Args:
            n: Node ID.

        Returns:
            True if the node is a majority gate.
        """

class xag_network:
    """An XOR-AND-inverter graph (XAG) with node and output names."""

    def __init__(self) -> None:
        """Create an empty logic network."""

    def size(self) -> int:
        """Return the number of nodes, including inputs and constants."""

    def num_gates(self) -> int:
        """Return the number of logic gates."""

    def num_pis(self) -> int:
        """Return the number of primary inputs."""

    def num_pos(self) -> int:
        """Return the number of primary outputs."""

    def depth(self) -> int:
        """Return the number of gates on the longest input-to-output path."""

    def nodes(self) -> list[int]:
        """Return a list of integer node IDs, including inputs and constants."""

    def gates(self) -> list[int]:
        """Return the node IDs of the gates as a list."""

    def pis(self) -> list[int]:
        """Return the input node IDs in primary input order."""

    def pos(self) -> list[int]:
        """Return the node IDs driving the primary outputs in declaration order."""

    def fanins(self, n: int) -> list[int]:
        """
        List the nodes that drive a node's inputs.

        Args:
            n: Node ID.

        Returns:
            A list of node IDs in input order. IDs do not encode edge polarity.
        """

    def is_constant(self, n: int) -> bool:
        """
        Test whether a node represents a constant.

        Args:
            n: Node ID.

        Returns:
            True if the node is constant.
        """

    def is_pi(self, n: int) -> bool:
        """
        Test whether a node is a primary input.

        Args:
            n: Node ID.

        Returns:
            True if the node is a primary input.
        """

    def has_name(self, n: int) -> bool:
        """
        Test whether a node has a signal name.

        Args:
            n: Node ID.

        Returns:
            True if a signal name is set.
        """

    def get_name(self, n: int) -> str:
        """
        Look up a node's signal name.

        Args:
            n: Node ID.

        Returns:
            The name of the uncomplemented signal.

        Raises:
            IndexError: No name is set for this signal.
        """

    def set_name(self, n: int, name: str) -> None:
        """
        Name a signal in place.

        Args:
            n: Node ID.
            name: New name.
        """

    def has_output_name(self, index: int) -> bool:
        """
        Test whether a primary output has a name.

        Args:
            index: Zero-based primary output index.

        Returns:
            True if an output name is set.
        """

    def get_output_name(self, index: int) -> str:
        """
        Look up a primary output by index.

        Args:
            index: Zero-based primary output index.

        Returns:
            The assigned output name.

        Raises:
            IndexError: No name is set for this output.
        """

    def set_output_name(self, index: int, name: str) -> None:
        """
        Name a primary output in place.

        Args:
            index: Zero-based primary output index.
            name: New name.
        """

    def is_and(self, n: int) -> bool:
        """
        Check for an AND gate.

        Args:
            n: Node ID.

        Returns:
            True if the node is an AND gate.
        """

    def is_or(self, n: int) -> bool:
        """
        Check for an OR gate.

        Args:
            n: Node ID.

        Returns:
            True if the node is an OR gate.
        """

    def is_xor(self, n: int) -> bool:
        """
        Check for an XOR gate.

        Args:
            n: Node ID.

        Returns:
            True if the node is an XOR gate.
        """

    def is_maj(self, n: int) -> bool:
        """
        Check for a majority gate.

        Args:
            n: Node ID.

        Returns:
            True if the node is a majority gate.
        """

class mig_network:
    """A majority-inverter graph (MIG) with node and output names."""

    def __init__(self) -> None:
        """Create an empty logic network."""

    def size(self) -> int:
        """Return the number of nodes, including inputs and constants."""

    def num_gates(self) -> int:
        """Return the number of logic gates."""

    def num_pis(self) -> int:
        """Return the number of primary inputs."""

    def num_pos(self) -> int:
        """Return the number of primary outputs."""

    def depth(self) -> int:
        """Return the number of gates on the longest input-to-output path."""

    def nodes(self) -> list[int]:
        """Return a list of integer node IDs, including inputs and constants."""

    def gates(self) -> list[int]:
        """Return the node IDs of the gates as a list."""

    def pis(self) -> list[int]:
        """Return the input node IDs in primary input order."""

    def pos(self) -> list[int]:
        """Return the node IDs driving the primary outputs in declaration order."""

    def fanins(self, n: int) -> list[int]:
        """
        List the nodes that drive a node's inputs.

        Args:
            n: Node ID.

        Returns:
            A list of node IDs in input order. IDs do not encode edge polarity.
        """

    def is_constant(self, n: int) -> bool:
        """
        Test whether a node represents a constant.

        Args:
            n: Node ID.

        Returns:
            True if the node is constant.
        """

    def is_pi(self, n: int) -> bool:
        """
        Test whether a node is a primary input.

        Args:
            n: Node ID.

        Returns:
            True if the node is a primary input.
        """

    def has_name(self, n: int) -> bool:
        """
        Test whether a node has a signal name.

        Args:
            n: Node ID.

        Returns:
            True if a signal name is set.
        """

    def get_name(self, n: int) -> str:
        """
        Look up a node's signal name.

        Args:
            n: Node ID.

        Returns:
            The name of the uncomplemented signal.

        Raises:
            IndexError: No name is set for this signal.
        """

    def set_name(self, n: int, name: str) -> None:
        """
        Name a signal in place.

        Args:
            n: Node ID.
            name: New name.
        """

    def has_output_name(self, index: int) -> bool:
        """
        Test whether a primary output has a name.

        Args:
            index: Zero-based primary output index.

        Returns:
            True if an output name is set.
        """

    def get_output_name(self, index: int) -> str:
        """
        Look up a primary output by index.

        Args:
            index: Zero-based primary output index.

        Returns:
            The assigned output name.

        Raises:
            IndexError: No name is set for this output.
        """

    def set_output_name(self, index: int, name: str) -> None:
        """
        Name a primary output in place.

        Args:
            index: Zero-based primary output index.
            name: New name.
        """

    def is_and(self, n: int) -> bool:
        """
        Check for an AND gate.

        Args:
            n: Node ID.

        Returns:
            True if the node is an AND gate.
        """

    def is_or(self, n: int) -> bool:
        """
        Check for an OR gate.

        Args:
            n: Node ID.

        Returns:
            True if the node is an OR gate.
        """

    def is_xor(self, n: int) -> bool:
        """
        Check for an XOR gate.

        Args:
            n: Node ID.

        Returns:
            True if the node is an XOR gate.
        """

    def is_maj(self, n: int) -> bool:
        """
        Check for a majority gate.

        Args:
            n: Node ID.

        Returns:
            True if the node is a majority gate.
        """

@overload
def get_name(ntk_or_lyt: mnt.pyfiction.layouts.cartesian_gate_layout) -> str: ...
@overload
def get_name(ntk_or_lyt: mnt.pyfiction.layouts.shifted_cartesian_gate_layout) -> str: ...
@overload
def get_name(ntk_or_lyt: mnt.pyfiction.layouts.hexagonal_gate_layout) -> str: ...
@overload
def get_name(ntk_or_lyt: mnt.pyfiction.qca.qca_layout) -> str: ...
@overload
def get_name(ntk_or_lyt: mnt.pyfiction.mol_qca.mol_qca_layout) -> str: ...
@overload
def get_name(ntk_or_lyt: mnt.pyfiction.inml.inml_layout) -> str: ...
@overload
def get_name(ntk_or_lyt: mnt.pyfiction.sidb.sidb_layout) -> str: ...
@overload
def get_name(ntk_or_lyt: technology_network) -> str: ...
@overload
def get_name(ntk_or_lyt: aig_network) -> str: ...
@overload
def get_name(ntk_or_lyt: xag_network) -> str: ...
@overload
def get_name(ntk_or_lyt: mig_network) -> str:
    """
    Look up the name of a network or layout.

    Args:
        ntk_or_lyt: Network or layout to inspect.

    Returns:
        The name as a string, or an empty string if no name is set.
    """

@overload
def set_name(ntk_or_lyt: mnt.pyfiction.layouts.cartesian_gate_layout, name: str) -> None: ...
@overload
def set_name(ntk_or_lyt: mnt.pyfiction.layouts.shifted_cartesian_gate_layout, name: str) -> None: ...
@overload
def set_name(ntk_or_lyt: mnt.pyfiction.layouts.hexagonal_gate_layout, name: str) -> None: ...
@overload
def set_name(ntk_or_lyt: mnt.pyfiction.qca.qca_layout, name: str) -> None: ...
@overload
def set_name(ntk_or_lyt: mnt.pyfiction.mol_qca.mol_qca_layout, name: str) -> None: ...
@overload
def set_name(ntk_or_lyt: mnt.pyfiction.inml.inml_layout, name: str) -> None: ...
@overload
def set_name(ntk_or_lyt: mnt.pyfiction.sidb.sidb_layout, name: str) -> None: ...
@overload
def set_name(ntk_or_lyt: technology_network, name: str) -> None: ...
@overload
def set_name(ntk_or_lyt: aig_network, name: str) -> None: ...
@overload
def set_name(ntk_or_lyt: xag_network, name: str) -> None: ...
@overload
def set_name(ntk_or_lyt: mig_network, name: str) -> None:
    """
    Rename a network or layout in place.

    Args:
        ntk_or_lyt: Network or layout to rename.
        name: New name.
    """

class high_degree_fanin_exception(ValueError):
    """A node has more nonconstant inputs than the algorithm supports."""

def has_high_degree_fanin_nodes(ntk: technology_network, threshold: int = 2) -> bool:
    """
    Check the number of nonconstant inputs to each node.

    Args:
        ntk: Technology network to inspect.
        threshold: Maximum allowed fanin per node. Defaults to two.

    Returns:
        True if any node exceeds the threshold.
    """

@overload
def random_network(
    inputs: int, gates: int, seed: int, *, network_type: type[technology_network] = ...
) -> technology_network: ...
@overload
def random_network(inputs: int, gates: int, seed: int, *, network_type: type[aig_network]) -> aig_network: ...
@overload
def random_network(inputs: int, gates: int, seed: int, *, network_type: type[xag_network]) -> xag_network: ...
@overload
def random_network(inputs: int, gates: int, seed: int, *, network_type: type[mig_network]) -> mig_network: ...
@overload
def random_network(
    inputs: int,
    gates: int,
    seed: int,
    *,
    network_type: type[technology_network | aig_network | xag_network | mig_network],
) -> technology_network | aig_network | xag_network | mig_network:
    """
    Generate a seeded random network.

    Args:
        inputs: Number of primary inputs, at least two.
        gates: Requested number of gates, at least one.
        seed: Integer seed for the generator.
        network_type: Pass the desired network class by keyword. Omitting it
            selects ``technology_network``.

    Returns:
        A network of the selected type named after the seed.

    Raises:
        ValueError: There are fewer than two inputs or no gates.
        TypeError: The requested network class is unsupported.
    """

@overload
def simulate_outputs(network: technology_network) -> list[tuple[str, list[bool]]]: ...
@overload
def simulate_outputs(network: aig_network) -> list[tuple[str, list[bool]]]: ...
@overload
def simulate_outputs(network: xag_network) -> list[tuple[str, list[bool]]]: ...
@overload
def simulate_outputs(network: mig_network) -> list[tuple[str, list[bool]]]:
    """
    Simulate every output in declaration order.

    Bits run from the highest input assignment to zero. The first input is
    the least significant bit. Truth table storage doubles with each additional
    input and may exhaust memory even below the limit of 38 inputs.

    Args:
        network: Logic network to simulate.

    Returns:
        A list of (name, bits) tuples, preserving duplicate names.
        Unnamed outputs use names such as ``po0``.

    Raises:
        ValueError: The network has at least 38 inputs.
    """

@overload
def simulate_outputs(layout: mnt.pyfiction.layouts.cartesian_gate_layout) -> list[tuple[str, list[bool]]]: ...
@overload
def simulate_outputs(layout: mnt.pyfiction.layouts.shifted_cartesian_gate_layout) -> list[tuple[str, list[bool]]]: ...
@overload
def simulate_outputs(layout: mnt.pyfiction.layouts.hexagonal_gate_layout) -> list[tuple[str, list[bool]]]:
    """
    Simulate every output in declaration order.

    Bits run from the highest input assignment to zero. The first input is
    the least significant bit. Truth table storage doubles with each additional
    input and may exhaust memory even below the limit of 38 inputs.

    Args:
        layout: Gate-level layout to simulate.

    Returns:
        A list of (name, bits) tuples, preserving duplicate names.
        Unnamed outputs use names such as ``po0``.

    Raises:
        ValueError: An output depends on a cycle or disconnected input, or the layout
            has at least 38 inputs.
    """

@overload
def simulate(network: technology_network) -> dict[str, list[bool]]: ...
@overload
def simulate(network: aig_network) -> dict[str, list[bool]]: ...
@overload
def simulate(network: xag_network) -> dict[str, list[bool]]: ...
@overload
def simulate(network: mig_network) -> dict[str, list[bool]]:
    """
    Simulate all input combinations and look up outputs by name.

    Bits run from the highest input assignment to zero. The first input is
    the least significant bit. Truth table storage doubles with each additional
    input and may exhaust memory even below the limit of 38 inputs.

    Args:
        network: Logic network to simulate.

    Returns:
        A dictionary mapping names to lists of booleans. Later outputs replace
        earlier ones of the same name. Key order is unspecified. Use
        ``simulate_outputs`` to preserve declaration order and duplicate names.
        Unnamed outputs use names such as ``po0``.

    Raises:
        ValueError: The network has at least 38 inputs.
    """

@overload
def simulate(layout: mnt.pyfiction.layouts.cartesian_gate_layout) -> dict[str, list[bool]]: ...
@overload
def simulate(layout: mnt.pyfiction.layouts.shifted_cartesian_gate_layout) -> dict[str, list[bool]]: ...
@overload
def simulate(layout: mnt.pyfiction.layouts.hexagonal_gate_layout) -> dict[str, list[bool]]:
    """
    Simulate all input combinations and look up outputs by name.

    Bits run from the highest input assignment to zero. The first input is
    the least significant bit. Truth table storage doubles with each additional
    input and may exhaust memory even below the limit of 38 inputs.

    Args:
        layout: Gate-level layout to simulate.

    Returns:
        A dictionary mapping names to lists of booleans. Later outputs replace
        earlier ones of the same name. Key order is unspecified. Use
        ``simulate_outputs`` to preserve declaration order and duplicate names.
        Unnamed outputs use names such as ``po0``.

    Raises:
        ValueError: An output depends on a cycle or disconnected input, or the layout
            has at least 38 inputs.
    """
