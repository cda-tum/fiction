# Copyright (c) 2018 - 2023 Marcel Walter
# Copyright (c) 2023 - present Chair for Design Automation, Technical University of Munich
# All rights reserved.
#
# SPDX-License-Identifier: MIT
#
# Licensed under the MIT License

"""Measure distances and find paths through layouts."""

from typing import overload

import mnt.pyfiction.layouts

def manhattan_distance(
    source: mnt.pyfiction.layouts.coordinate | tuple[int, int] | tuple[int, int, int],
    target: mnt.pyfiction.layouts.coordinate | tuple[int, int] | tuple[int, int, int],
) -> int:
    """
    Measure the number of horizontal and vertical steps between two positions.

    Args:
        source: Starting coordinate.
        target: Destination coordinate.

    Returns:
        The sum of the absolute changes in x and y, ignoring the layer.
    """

def euclidean_distance(
    source: mnt.pyfiction.layouts.coordinate | tuple[int, int] | tuple[int, int, int],
    target: mnt.pyfiction.layouts.coordinate | tuple[int, int] | tuple[int, int, int],
) -> float:
    """
    Measure straight-line distance in the layout plane.

    Args:
        source: Starting coordinate.
        target: Destination coordinate.

    Returns:
        The distance as a float, ignoring the layer.
    """

def squared_euclidean_distance(
    source: mnt.pyfiction.layouts.coordinate | tuple[int, int] | tuple[int, int, int],
    target: mnt.pyfiction.layouts.coordinate | tuple[int, int] | tuple[int, int, int],
) -> int:
    """
    Compute squared straight-line distance in the layout plane.

    Args:
        source: Starting coordinate.
        target: Destination coordinate.

    Returns:
        The sum of the squared x and y differences. The sum must fit in an
        unsigned 64-bit integer.
    """

def twoddwave_distance(
    source: mnt.pyfiction.layouts.coordinate | tuple[int, int] | tuple[int, int, int],
    target: mnt.pyfiction.layouts.coordinate | tuple[int, int] | tuple[int, int, int],
) -> int:
    """
    Measure directed distance under 2DDWave clocking.

    Args:
        source: Starting coordinate.
        target: Destination coordinate.

    Returns:
        The Manhattan distance if neither x nor y decreases. Otherwise the
        result is ``2**32 - 1``, the marker for an unreachable target.
    """

def chebyshev_distance(
    source: mnt.pyfiction.layouts.coordinate | tuple[int, int] | tuple[int, int, int],
    target: mnt.pyfiction.layouts.coordinate | tuple[int, int] | tuple[int, int, int],
) -> int:
    """
    Measure distance with equal costs for axial and diagonal moves.

    Args:
        source: Starting coordinate.
        target: Destination coordinate.

    Returns:
        The larger of the absolute x and y differences, ignoring the layer.
    """

@overload
def a_star(
    layout: mnt.pyfiction.layouts.cartesian_gate_layout,
    source: mnt.pyfiction.layouts.coordinate | tuple[int, int] | tuple[int, int, int],
    target: mnt.pyfiction.layouts.coordinate | tuple[int, int] | tuple[int, int, int],
    *,
    crossings: bool = False,
    obstructions: mnt.pyfiction.layouts.obstructions | None = None,
) -> list[mnt.pyfiction.layouts.coordinate]: ...
@overload
def a_star(
    layout: mnt.pyfiction.layouts.cartesian_layout,
    source: mnt.pyfiction.layouts.coordinate | tuple[int, int] | tuple[int, int, int],
    target: mnt.pyfiction.layouts.coordinate | tuple[int, int] | tuple[int, int, int],
    *,
    crossings: bool = False,
    obstructions: mnt.pyfiction.layouts.obstructions | None = None,
) -> list[mnt.pyfiction.layouts.coordinate]: ...
@overload
def a_star(
    layout: mnt.pyfiction.layouts.shifted_cartesian_gate_layout,
    source: mnt.pyfiction.layouts.coordinate | tuple[int, int] | tuple[int, int, int],
    target: mnt.pyfiction.layouts.coordinate | tuple[int, int] | tuple[int, int, int],
    *,
    crossings: bool = False,
    obstructions: mnt.pyfiction.layouts.obstructions | None = None,
) -> list[mnt.pyfiction.layouts.coordinate]: ...
@overload
def a_star(
    layout: mnt.pyfiction.layouts.shifted_cartesian_layout,
    source: mnt.pyfiction.layouts.coordinate | tuple[int, int] | tuple[int, int, int],
    target: mnt.pyfiction.layouts.coordinate | tuple[int, int] | tuple[int, int, int],
    *,
    crossings: bool = False,
    obstructions: mnt.pyfiction.layouts.obstructions | None = None,
) -> list[mnt.pyfiction.layouts.coordinate]: ...
@overload
def a_star(
    layout: mnt.pyfiction.layouts.hexagonal_gate_layout,
    source: mnt.pyfiction.layouts.coordinate | tuple[int, int] | tuple[int, int, int],
    target: mnt.pyfiction.layouts.coordinate | tuple[int, int] | tuple[int, int, int],
    *,
    crossings: bool = False,
    obstructions: mnt.pyfiction.layouts.obstructions | None = None,
) -> list[mnt.pyfiction.layouts.coordinate]: ...
@overload
def a_star(
    layout: mnt.pyfiction.layouts.hexagonal_layout,
    source: mnt.pyfiction.layouts.coordinate | tuple[int, int] | tuple[int, int, int],
    target: mnt.pyfiction.layouts.coordinate | tuple[int, int] | tuple[int, int, int],
    *,
    crossings: bool = False,
    obstructions: mnt.pyfiction.layouts.obstructions | None = None,
) -> list[mnt.pyfiction.layouts.coordinate]:
    """
    Find a shortest loop-free path using A* with unit step costs.

    Args:
        layout: Layout whose geometry and clocking constrain the search.
            Gate layouts also block occupied tiles and existing connections.
        source: Starting coordinate. The tile may be blocked.
        target: Destination coordinate. The tile may be blocked, but the
            connection to it must be free.
        crossings: Allow a route over a crossable wire on a free crossing layer.
            Also allow a final step to a target above a blocked tile. Defaults to False.
        obstructions: Additional coordinates and connections to avoid, or None.
            The search leaves these and the layout's obstructions unchanged.

    Returns:
        A list of coordinates including both endpoints, or an empty list
        if no path exists.

    Raises:
        ValueError: If either endpoint is outside the layout.
    """

@overload
def a_star_distance(
    layout: mnt.pyfiction.layouts.cartesian_gate_layout,
    source: mnt.pyfiction.layouts.coordinate | tuple[int, int] | tuple[int, int, int],
    target: mnt.pyfiction.layouts.coordinate | tuple[int, int] | tuple[int, int, int],
    obstructions: mnt.pyfiction.layouts.obstructions = ...,
) -> int: ...
@overload
def a_star_distance(
    layout: mnt.pyfiction.layouts.cartesian_layout,
    source: mnt.pyfiction.layouts.coordinate | tuple[int, int] | tuple[int, int, int],
    target: mnt.pyfiction.layouts.coordinate | tuple[int, int] | tuple[int, int, int],
    obstructions: mnt.pyfiction.layouts.obstructions = ...,
) -> int: ...
@overload
def a_star_distance(
    layout: mnt.pyfiction.layouts.shifted_cartesian_gate_layout,
    source: mnt.pyfiction.layouts.coordinate | tuple[int, int] | tuple[int, int, int],
    target: mnt.pyfiction.layouts.coordinate | tuple[int, int] | tuple[int, int, int],
    obstructions: mnt.pyfiction.layouts.obstructions = ...,
) -> int: ...
@overload
def a_star_distance(
    layout: mnt.pyfiction.layouts.shifted_cartesian_layout,
    source: mnt.pyfiction.layouts.coordinate | tuple[int, int] | tuple[int, int, int],
    target: mnt.pyfiction.layouts.coordinate | tuple[int, int] | tuple[int, int, int],
    obstructions: mnt.pyfiction.layouts.obstructions = ...,
) -> int: ...
@overload
def a_star_distance(
    layout: mnt.pyfiction.layouts.hexagonal_gate_layout,
    source: mnt.pyfiction.layouts.coordinate | tuple[int, int] | tuple[int, int, int],
    target: mnt.pyfiction.layouts.coordinate | tuple[int, int] | tuple[int, int, int],
    obstructions: mnt.pyfiction.layouts.obstructions = ...,
) -> int: ...
@overload
def a_star_distance(
    layout: mnt.pyfiction.layouts.hexagonal_layout,
    source: mnt.pyfiction.layouts.coordinate | tuple[int, int] | tuple[int, int, int],
    target: mnt.pyfiction.layouts.coordinate | tuple[int, int] | tuple[int, int, int],
    obstructions: mnt.pyfiction.layouts.obstructions = ...,
) -> int:
    """
    Count steps along a shortest path without wire crossings.

    Args:
        layout: Layout whose geometry and clocking constrain the search.
            Gate layouts also block occupied tiles and existing connections.
        source: Starting coordinate. The tile may be blocked.
        target: Destination coordinate. The tile may be blocked, but the
            connection to it must be free.
        obstructions: Additional blocked coordinates and connections. Empty
            by default. The search leaves all obstructions unchanged.

    Returns:
        The minimum number of steps, or ``2**64 - 1`` if no path exists.

    Raises:
        ValueError: If either endpoint is outside the layout.
    """

@overload
def yen_k_shortest_paths(
    layout: mnt.pyfiction.layouts.cartesian_gate_layout,
    source: mnt.pyfiction.layouts.coordinate | tuple[int, int] | tuple[int, int, int],
    target: mnt.pyfiction.layouts.coordinate | tuple[int, int] | tuple[int, int, int],
    k: int,
    *,
    crossings: bool = False,
    obstructions: mnt.pyfiction.layouts.obstructions | None = None,
) -> list[list[mnt.pyfiction.layouts.coordinate]]: ...
@overload
def yen_k_shortest_paths(
    layout: mnt.pyfiction.layouts.cartesian_layout,
    source: mnt.pyfiction.layouts.coordinate | tuple[int, int] | tuple[int, int, int],
    target: mnt.pyfiction.layouts.coordinate | tuple[int, int] | tuple[int, int, int],
    k: int,
    *,
    crossings: bool = False,
    obstructions: mnt.pyfiction.layouts.obstructions | None = None,
) -> list[list[mnt.pyfiction.layouts.coordinate]]: ...
@overload
def yen_k_shortest_paths(
    layout: mnt.pyfiction.layouts.shifted_cartesian_gate_layout,
    source: mnt.pyfiction.layouts.coordinate | tuple[int, int] | tuple[int, int, int],
    target: mnt.pyfiction.layouts.coordinate | tuple[int, int] | tuple[int, int, int],
    k: int,
    *,
    crossings: bool = False,
    obstructions: mnt.pyfiction.layouts.obstructions | None = None,
) -> list[list[mnt.pyfiction.layouts.coordinate]]: ...
@overload
def yen_k_shortest_paths(
    layout: mnt.pyfiction.layouts.shifted_cartesian_layout,
    source: mnt.pyfiction.layouts.coordinate | tuple[int, int] | tuple[int, int, int],
    target: mnt.pyfiction.layouts.coordinate | tuple[int, int] | tuple[int, int, int],
    k: int,
    *,
    crossings: bool = False,
    obstructions: mnt.pyfiction.layouts.obstructions | None = None,
) -> list[list[mnt.pyfiction.layouts.coordinate]]: ...
@overload
def yen_k_shortest_paths(
    layout: mnt.pyfiction.layouts.hexagonal_gate_layout,
    source: mnt.pyfiction.layouts.coordinate | tuple[int, int] | tuple[int, int, int],
    target: mnt.pyfiction.layouts.coordinate | tuple[int, int] | tuple[int, int, int],
    k: int,
    *,
    crossings: bool = False,
    obstructions: mnt.pyfiction.layouts.obstructions | None = None,
) -> list[list[mnt.pyfiction.layouts.coordinate]]: ...
@overload
def yen_k_shortest_paths(
    layout: mnt.pyfiction.layouts.hexagonal_layout,
    source: mnt.pyfiction.layouts.coordinate | tuple[int, int] | tuple[int, int, int],
    target: mnt.pyfiction.layouts.coordinate | tuple[int, int] | tuple[int, int, int],
    k: int,
    *,
    crossings: bool = False,
    obstructions: mnt.pyfiction.layouts.obstructions | None = None,
) -> list[list[mnt.pyfiction.layouts.coordinate]]:
    """
    Find the shortest loop-free routes using Yen's algorithm.

    Args:
        layout: Layout whose geometry and clocking constrain the search.
            Gate layouts also block occupied tiles and existing connections.
        source: Starting coordinate. The tile may be blocked.
        target: Destination coordinate. The tile may be blocked, but the
            connection to it must be free.
        k: Maximum number of paths. Zero skips the search and endpoint checks.
        crossings: Allow a route over a crossable wire on a free crossing layer.
            Also allow a final step to a target above a blocked tile. Defaults to False.
        obstructions: Additional coordinates and connections to avoid, or None.
            The search leaves these and the layout's obstructions unchanged.

    Returns:
        Up to ``k`` paths in order of increasing length, each a list of
        coordinates including both endpoints. An unreachable target gives
        an empty list.

    Raises:
        ValueError: If ``k`` is positive and either endpoint is outside the layout.
    """

@overload
def enumerate_all_paths(
    layout: mnt.pyfiction.layouts.cartesian_gate_layout,
    source: mnt.pyfiction.layouts.coordinate | tuple[int, int] | tuple[int, int, int],
    target: mnt.pyfiction.layouts.coordinate | tuple[int, int] | tuple[int, int, int],
    *,
    crossings: bool = False,
    obstructions: mnt.pyfiction.layouts.obstructions | None = None,
) -> list[list[mnt.pyfiction.layouts.coordinate]]: ...
@overload
def enumerate_all_paths(
    layout: mnt.pyfiction.layouts.cartesian_layout,
    source: mnt.pyfiction.layouts.coordinate | tuple[int, int] | tuple[int, int, int],
    target: mnt.pyfiction.layouts.coordinate | tuple[int, int] | tuple[int, int, int],
    *,
    crossings: bool = False,
    obstructions: mnt.pyfiction.layouts.obstructions | None = None,
) -> list[list[mnt.pyfiction.layouts.coordinate]]: ...
@overload
def enumerate_all_paths(
    layout: mnt.pyfiction.layouts.shifted_cartesian_gate_layout,
    source: mnt.pyfiction.layouts.coordinate | tuple[int, int] | tuple[int, int, int],
    target: mnt.pyfiction.layouts.coordinate | tuple[int, int] | tuple[int, int, int],
    *,
    crossings: bool = False,
    obstructions: mnt.pyfiction.layouts.obstructions | None = None,
) -> list[list[mnt.pyfiction.layouts.coordinate]]: ...
@overload
def enumerate_all_paths(
    layout: mnt.pyfiction.layouts.shifted_cartesian_layout,
    source: mnt.pyfiction.layouts.coordinate | tuple[int, int] | tuple[int, int, int],
    target: mnt.pyfiction.layouts.coordinate | tuple[int, int] | tuple[int, int, int],
    *,
    crossings: bool = False,
    obstructions: mnt.pyfiction.layouts.obstructions | None = None,
) -> list[list[mnt.pyfiction.layouts.coordinate]]: ...
@overload
def enumerate_all_paths(
    layout: mnt.pyfiction.layouts.hexagonal_gate_layout,
    source: mnt.pyfiction.layouts.coordinate | tuple[int, int] | tuple[int, int, int],
    target: mnt.pyfiction.layouts.coordinate | tuple[int, int] | tuple[int, int, int],
    *,
    crossings: bool = False,
    obstructions: mnt.pyfiction.layouts.obstructions | None = None,
) -> list[list[mnt.pyfiction.layouts.coordinate]]: ...
@overload
def enumerate_all_paths(
    layout: mnt.pyfiction.layouts.hexagonal_layout,
    source: mnt.pyfiction.layouts.coordinate | tuple[int, int] | tuple[int, int, int],
    target: mnt.pyfiction.layouts.coordinate | tuple[int, int] | tuple[int, int, int],
    *,
    crossings: bool = False,
    obstructions: mnt.pyfiction.layouts.obstructions | None = None,
) -> list[list[mnt.pyfiction.layouts.coordinate]]:
    """
    Find every loop-free route between two sites.

    The number of paths and the time and memory needed to store them can
    grow exponentially. Use ``yen_k_shortest_paths`` to limit the result.

    Args:
        layout: Layout whose geometry and clocking constrain the search.
            Gate layouts also block occupied tiles and existing connections.
        source: Starting coordinate. The tile may be blocked.
        target: Destination coordinate. The tile may be blocked, but the
            connection to it must be free.
        crossings: Allow a route over a crossable wire on a free crossing layer.
            Also allow a final step to a target above a blocked tile. Defaults to False.
        obstructions: Additional coordinates and connections to avoid, or None.
            The search leaves these and the layout's obstructions unchanged.

    Returns:
        A list of distinct paths, each a list of coordinates including both
        endpoints. The list is empty if no path exists.

    Raises:
        ValueError: If either endpoint is outside the layout.
    """
