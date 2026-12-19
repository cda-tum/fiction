# Copyright (c) 2018 - 2023 Marcel Walter
# Copyright (c) 2023 - present Chair for Design Automation, Technical University of Munich
# All rights reserved.
#
# SPDX-License-Identifier: MIT
#
# Licensed under the MIT License

"""Read, write, and visualize logic networks."""

from typing import overload

import mnt.pyfiction.networks

@overload
def read_network(
    filename: str, format: str = "", *, network_type: type[mnt.pyfiction.networks.technology_network] = ...
) -> mnt.pyfiction.networks.technology_network: ...
@overload
def read_network(
    filename: str, format: str = "", *, network_type: type[mnt.pyfiction.networks.aig_network]
) -> mnt.pyfiction.networks.aig_network: ...
@overload
def read_network(
    filename: str, format: str = "", *, network_type: type[mnt.pyfiction.networks.xag_network]
) -> mnt.pyfiction.networks.xag_network: ...
@overload
def read_network(
    filename: str, format: str = "", *, network_type: type[mnt.pyfiction.networks.mig_network]
) -> mnt.pyfiction.networks.mig_network: ...
@overload
def read_network(
    filename: str,
    format: str = "",
    *,
    network_type: type[
        mnt.pyfiction.networks.technology_network
        | mnt.pyfiction.networks.aig_network
        | mnt.pyfiction.networks.xag_network
        | mnt.pyfiction.networks.mig_network
    ],
) -> (
    mnt.pyfiction.networks.technology_network
    | mnt.pyfiction.networks.aig_network
    | mnt.pyfiction.networks.xag_network
    | mnt.pyfiction.networks.mig_network
):
    """
    Read a logic network without adding output buffers.

    Args:
        filename: File path or directory. In a directory, the first readable
            network in filename order is used.
        format: Format override (``"v"``, ``"aig"``, or ``"blif"``). An empty
            string selects the format by file extension.
        network_type: Network class to construct. BLIF requires the default
            ``technology_network`` class.

    Returns:
        The parsed network. Verilog input must define a module named ``top``.

    Raises:
        RuntimeError: The format is unknown or no network can be read.
        TypeError: The requested network class is unsupported.
    """

@overload
def write_verilog(network: mnt.pyfiction.networks.technology_network, filename: str) -> None: ...
@overload
def write_verilog(network: mnt.pyfiction.networks.aig_network, filename: str) -> None: ...
@overload
def write_verilog(network: mnt.pyfiction.networks.xag_network, filename: str) -> None: ...
@overload
def write_verilog(network: mnt.pyfiction.networks.mig_network, filename: str) -> None:
    """
    Write gate-level Verilog with a module named ``top``.

    Technology networks are converted to equivalent XOR-AND-inverter graphs
    to eliminate explicit buffers and fanout nodes.

    Args:
        network: Logic network to write.
        filename: Destination path.

    Raises:
        RuntimeError: The file cannot be written.
    """

@overload
def write_blif(network: mnt.pyfiction.networks.technology_network, filename: str) -> None: ...
@overload
def write_blif(network: mnt.pyfiction.networks.aig_network, filename: str) -> None: ...
@overload
def write_blif(network: mnt.pyfiction.networks.xag_network, filename: str) -> None: ...
@overload
def write_blif(network: mnt.pyfiction.networks.mig_network, filename: str) -> None:
    """
    Write a logic network in BLIF format.

    Args:
        network: Logic network to write.
        filename: Destination path.

    Raises:
        RuntimeError: The file cannot be written.
    """

def write_aiger(network: mnt.pyfiction.networks.aig_network, filename: str) -> None:
    """
    Write a binary AIGER file with input, output, and network names.

    Args:
        network: AND-inverter graph to write.
        filename: Destination path.

    Raises:
        RuntimeError: The file cannot be written.
    """

@overload
def write_dot_network(
    network: mnt.pyfiction.networks.technology_network, filename: str, indexes: bool = True
) -> None: ...
@overload
def write_dot_network(network: mnt.pyfiction.networks.aig_network, filename: str, indexes: bool = True) -> None: ...
@overload
def write_dot_network(network: mnt.pyfiction.networks.xag_network, filename: str, indexes: bool = True) -> None: ...
@overload
def write_dot_network(network: mnt.pyfiction.networks.mig_network, filename: str, indexes: bool = True) -> None:
    """
    Write a Graphviz DOT file with nodes colored by gate type.

    Args:
        network: Logic network to write.
        filename: Path of the output file.
        indexes: Include node indices in labels. Defaults to True.

    Raises:
        RuntimeError: The output file cannot be written.
    """
