# Copyright (c) 2018 - 2023 Marcel Walter
# Copyright (c) 2023 - present Chair for Design Automation, Technical University of Munich
# All rights reserved.
#
# SPDX-License-Identifier: MIT
#
# Licensed under the MIT License

from __future__ import annotations

from itertools import starmap

import pytest

from mnt.pyfiction.sidb import lattice, lattice_site, row_of, site_at_row, sites_in_area


def test_lattice_site() -> None:
    """Lattice sites support coordinates, ordering, arithmetic, and hashing."""
    origin = lattice_site()
    assert (origin.x, origin.y, origin.z) == (0, 0, 0)

    site = lattice_site(3, -4, 1)
    assert (site.x, site.y, site.z) == (3, -4, 1)
    assert lattice_site(3, -4) == lattice_site(3, -4, 0)
    assert repr(site) == "(3,-4,1)"

    assert lattice_site(5, 0, 0) < lattice_site(0, 0, 1) < lattice_site(0, 1, 0)
    assert lattice_site(1, 1, 1) + lattice_site(2, 3, 1) == lattice_site(3, 5, 0)
    assert lattice_site(3, 4, 0) - lattice_site(2, 3, 1) == lattice_site(1, 0, 1)
    assert len({lattice_site(0, 0, 0), lattice_site(0, 0, 0), lattice_site(0, 0, 1)}) == 2


def test_rows() -> None:
    """Rows cover every lattice site and reject unrepresentable coordinates."""
    assert row_of(lattice_site(4, 3, 1)) == 7
    assert site_at_row(4, 7) == lattice_site(4, 3, 1)
    assert site_at_row(0, -1) == lattice_site(0, -1, 1)
    for site in (lattice_site(0, -(2**31), 0), lattice_site(0, 2**31 - 1, 1)):
        assert site_at_row(site.x, row_of(site)) == site
    with pytest.raises(IndexError):
        site_at_row(0, 2**32)
    assert sites_in_area(lattice_site(0, 0, 0), lattice_site(1, 0, 1)) == [
        lattice_site(0, 0, 0),
        lattice_site(1, 0, 0),
        lattice_site(0, 0, 1),
        lattice_site(1, 0, 1),
    ]


def test_basis_indices() -> None:
    """Constructors and writable basis indices reject sites outside the two-site basis."""
    with pytest.raises(IndexError):
        lattice_site(0, 0, 2)
    site = lattice_site(0, 0, 1)
    for basis_index in (-1, 2, 256):
        with pytest.raises(IndexError):
            site.z = basis_index
        assert site.z == 1


def test_coordinate_ranges() -> None:
    """Python integers cannot wrap into fixed-width lattice coordinates."""
    for coordinate in (-(2**31) - 1, 2**31, 2**64):
        with pytest.raises(TypeError):
            lattice_site(coordinate, 0)
        with pytest.raises(TypeError):
            lattice_site(0, coordinate, 1)
        site = lattice_site(1, 2, 1)
        with pytest.raises(TypeError):
            site.x = coordinate
        with pytest.raises(TypeError):
            site.y = coordinate
        assert (site.x, site.y, site.z) == (1, 2, 1)
    for basis_index in (-129, 128, 256):
        with pytest.raises(TypeError):
            lattice_site(0, 0, basis_index)


def test_predefined_lattices() -> None:
    """Predefined silicon lattices map sites to nanometer positions."""
    si_100 = lattice.si_100_2x1()
    assert si_100.name == "Si(100) 2x1"
    assert si_100.nm_position(lattice_site(1, 1, 1)) == pytest.approx((0.384, 0.993))
    assert si_100.nm_distance(lattice_site(0, 0, 0), lattice_site(0, 0, 1)) == pytest.approx(0.225)

    si_111 = lattice.si_111_1x1()
    assert si_111.name == "Si(111) 1x1"
    assert si_111.nm_position(lattice_site(0, 0, 1)) == pytest.approx((0.33255, 0.192))
    assert si_111 != si_100


def test_custom_lattice() -> None:
    """Custom lattice vectors and basis sites determine physical positions."""
    square = lattice("square", (5.0, 0.0), (0.0, 5.0), [(0.0, 0.0), (2.5, 2.5)])
    assert square.nm_position(lattice_site(2, 3, 1)) == pytest.approx((1.25, 1.75))
    assert repr(square) == "square"


def test_arithmetic_boundaries() -> None:
    """Lattice-site arithmetic reports unrepresentable coordinates as IndexError."""
    with pytest.raises(IndexError):
        _ = lattice_site(2**31 - 1, 0) + lattice_site(1, 0)
    with pytest.raises(IndexError):
        _ = lattice_site(0, -(2**31), 0) - lattice_site(0, 0, 1)


@pytest.mark.parametrize(
    ("first", "last", "expected"),
    [
        ((0, 0, 0), (1, 1, 0), [(0, 0, 0), (1, 0, 0), (0, 0, 1), (1, 0, 1), (0, 1, 0), (1, 1, 0)]),
        ((-1, -1, 1), (0, 0, 0), [(-1, -1, 1), (0, -1, 1), (-1, 0, 0), (0, 0, 0)]),
        ((2, 3, 1), (2, 3, 1), [(2, 3, 1)]),
        (
            (2**31 - 2, 2**31 - 1, 0),
            (2**31 - 1, 2**31 - 1, 1),
            [
                (2**31 - 2, 2**31 - 1, 0),
                (2**31 - 1, 2**31 - 1, 0),
                (2**31 - 2, 2**31 - 1, 1),
                (2**31 - 1, 2**31 - 1, 1),
            ],
        ),
    ],
)
def test_area_raster_order(
    first: tuple[int, int, int], last: tuple[int, int, int], expected: list[tuple[int, int, int]]
) -> None:
    """Area traversal includes both corners, accepts either corner order, and retains the basis."""
    wanted = list(starmap(lattice_site, expected))
    assert sites_in_area(lattice_site(*first), lattice_site(*last)) == wanted
    assert sites_in_area(lattice_site(*last), lattice_site(*first)) == wanted


@pytest.mark.parametrize(
    ("lat", "position", "expected"),
    [
        (lattice.si_100_2x1(), (0, 8, 1), (0.0, 6.369)),
        (lattice.si_100_2x1(), (1, 10, 1), (0.384, 7.905)),
        (lattice.si_100_2x1(), (-5, -5, 0), (-1.92, -3.84)),
        (lattice.si_111_1x1(), (-5, -5, 0), (-3.325, -1.92)),
        (lattice.si_111_1x1(), (1, 1, 1), (0.99755, 0.576)),
    ],
)
def test_lattice_positions(lat: lattice, position: tuple[int, int, int], expected: tuple[float, float]) -> None:
    """Physical positions include negative unit cells and both lattice bases."""
    assert lat.nm_position(lattice_site(*position)) == pytest.approx(expected, abs=1e-5)
