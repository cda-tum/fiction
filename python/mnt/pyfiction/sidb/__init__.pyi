# Copyright (c) 2018 - 2023 Marcel Walter
# Copyright (c) 2023 - present Chair for Design Automation, Technical University of Munich
# All rights reserved.
#
# SPDX-License-Identifier: MIT
#
# Licensed under the MIT License

"""
Silicon dangling bond (SiDB) lattices, layouts, charge distributions, and simulations.
"""

import enum
import sys
from collections.abc import Sequence
from typing import overload

from mnt.pyfiction.sidb import generators as generators
from mnt.pyfiction.sidb import io as io
from mnt.pyfiction.sidb import model as model
from mnt.pyfiction.sidb import simulation as simulation

if sys.version_info >= (3, 12):
    from typing import override
else:
    from typing_extensions import override

class lattice_site:
    """
    A site on the silicon surface, identified by ``(x, y, z)``.

    The coordinates correspond to SiQAD's ``(n, m, l)`` in SQD files. The first
    two select a unit cell. The third picks one of its two basis sites.
    Sorting sites gives raster order by ``y``, then ``z``, then ``x``.
    """

    @overload
    def __init__(self) -> None:
        """Create the site at the origin, ``(0, 0, 0)``."""

    @overload
    def __init__(self, x: int, y: int, z: int) -> None:
        """
        Select a basis site in a unit cell.

        Args:
            x: Steps along the first lattice vector.
            y: Steps along the second lattice vector.
            z: Basis index, either 0 or 1.

        Raises:
            TypeError: The x or y value does not fit in 32 signed bits, or z
                does not fit in 8 signed bits.
            IndexError: The signed 8-bit basis index is neither 0 nor 1.
        """

    @overload
    def __init__(self, x: int, y: int) -> None:
        """
        Select the first basis site, ``(x, y, 0)``.

        Args:
            x: Steps along the first lattice vector.
            y: Steps along the second lattice vector.

        Raises:
            TypeError: A coordinate is outside the signed 32-bit range.
        """

    @property
    def x(self) -> int:
        """Signed 32-bit step count along the first lattice vector."""

    @x.setter
    def x(self, arg: int, /) -> None: ...
    @property
    def y(self) -> int:
        """Signed 32-bit step count along the second lattice vector."""

    @y.setter
    def y(self, arg: int, /) -> None: ...
    @property
    def z(self) -> int:
        """
        Basis index within the unit cell.

        Raises:
            TypeError: The value is outside the signed 64-bit range.
            IndexError: The signed 64-bit index is neither 0 nor 1.
        """

    @z.setter
    def z(self, arg: int, /) -> None: ...
    @override
    def __eq__(self, arg: object, /) -> bool:
        """
        Compare all three coordinates.

        Args:
            arg: Site to compare.

        Returns:
            True if both sites have the same coordinates.
        """

    @override
    def __ne__(self, arg: object, /) -> bool:
        """
        Check whether two sites differ.

        Args:
            arg: Site to compare.

        Returns:
            True if any coordinate differs.
        """

    def __lt__(self, arg: lattice_site, /) -> bool:
        """
        Compare sites in raster order.

        Args:
            arg: Site to compare.

        Returns:
            True if this site comes before ``arg``.
        """

    def __le__(self, arg: lattice_site, /) -> bool:
        """
        Compare sites in raster order.

        Args:
            arg: Site to compare.

        Returns:
            True if this site comes before or equals ``arg``.
        """

    def __gt__(self, arg: lattice_site, /) -> bool:
        """
        Compare sites in raster order.

        Args:
            arg: Site to compare.

        Returns:
            True if this site comes after ``arg``.
        """

    def __ge__(self, arg: lattice_site, /) -> bool:
        """
        Compare sites in raster order.

        Args:
            arg: Site to compare.

        Returns:
            True if this site comes after or equals ``arg``.
        """

    def __add__(self, arg: lattice_site, /) -> lattice_site:
        """
        Add the column and row coordinates of two sites.

        Args:
            arg: Site to add.

        Returns:
            A new site. If both basis indices are 1, the result has basis index 0
            and advances one cell along the second lattice vector.

        Raises:
            IndexError: If the resulting unit cell exceeds the signed 32-bit range.
        """

    def __sub__(self, arg: lattice_site, /) -> lattice_site:
        """
        Subtract the column and row coordinates of two sites.

        Args:
            arg: Site to subtract.

        Returns:
            A new site. Subtracting basis index 1 from 0 gives index 1 in the
            previous cell along the second lattice vector.

        Raises:
            IndexError: If the resulting unit cell exceeds the signed 32-bit range.
        """

    @override
    def __hash__(self) -> int:
        """Return a hash of the current coordinates."""

def row_of(site: lattice_site) -> int:
    """
    Return the single-SiDB row used by gate libraries.

    Args:
        site: Site on the two-site lattice.

    Returns:
        The signed row number ``2 * site.y + site.z``.
    """

def site_at_row(x: int, row: int) -> lattice_site:
    """
    Convert a column and raster row to a lattice site.

    Args:
        x: Column along the first lattice vector.
        row: Signed row number, including the basis offset.

    Returns:
        The site at ``(x, row // 2, row % 2)``. For example, row -1 selects
        the site ``(x, -1, 1)``.

    Raises:
        IndexError: If ``row // 2`` is outside the signed 32-bit range.
    """

def sites_in_area(first_corner: lattice_site, second_corner: lattice_site) -> list[lattice_site]:
    """
    List all lattice sites in an inclusive rectangle.

    Args:
        first_corner: One corner of the rectangle.
        second_corner: Diagonally opposite corner, in either direction.

    Returns:
        A list of sites ordered by raster row and then column.

    Raises:
        ValueError: If the rectangle contains too many sites to represent.
        MemoryError: If there is insufficient memory to store the sites.
    """

class lattice:
    """
    Geometry of a silicon surface with two sites per unit cell.

    The position of site ``(x, y, z)`` in angstroms is the vector sum
    ``x * a1 + y * a2 + basis[z]``. Both ``nm_position`` and ``nm_distance``
    return values in nanometers. Use ``si_100_2x1()`` or ``si_111_1x1()`` for
    SiQAD's predefined surfaces, or supply your own vectors and basis.
    """

    @overload
    def __init__(self) -> None:
        """Create an unnamed lattice with all vectors and offsets set to zero."""

    @overload
    def __init__(
        self, name: str, a1: tuple[float, float], a2: tuple[float, float], basis: Sequence[tuple[float, float]]
    ) -> None:
        """
        Define a custom two-site surface lattice.

        Supply the vectors and offsets in angstroms. Position and distance
        queries return nanometers.

        Args:
            name: Reconstruction name as used in SQD files.
            a1: First lattice vector as an ``(x, y)`` pair in angstroms.
            a2: Second lattice vector as an ``(x, y)`` pair in angstroms.
            basis: Two ``(x, y)`` offsets from the cell origin in angstroms.
        """

    @staticmethod
    def si_100_2x1() -> lattice:
        """
        Return the H-Si(100)-2x1 lattice.

        Dimer rows are 7.68 angstroms apart. The atoms are spaced 3.84 angstroms
        apart along each row and 2.25 angstroms apart within a dimer.
        """

    @staticmethod
    def si_111_1x1() -> lattice:
        """
        Return the hexagonal H-Si(111)-1x1 lattice.

        Neighboring sites are about 3.84 angstroms apart. The rectangular unit
        cell measures 6.65 by 3.84 angstroms, with a second site near its center.
        """

    @property
    def name(self) -> str:
        """
        Reconstruction name in SQD files, such as ``"Si(100) 2x1"``. Empty by default.
        """

    @name.setter
    def name(self, arg: str, /) -> None: ...
    @property
    def a1(self) -> tuple[float, float]:
        """First lattice vector as an ``(x, y)`` pair in angstroms."""

    @a1.setter
    def a1(self, arg: tuple[float, float], /) -> None: ...
    @property
    def a2(self) -> tuple[float, float]:
        """Second lattice vector as an ``(x, y)`` pair in angstroms."""

    @a2.setter
    def a2(self, arg: tuple[float, float], /) -> None: ...
    @property
    def basis(self) -> list[tuple[float, float]]:
        """Offsets of the two basis sites from the cell origin in angstroms."""

    @basis.setter
    def basis(self, arg: Sequence[tuple[float, float]], /) -> None: ...
    def nm_position(self, site: lattice_site) -> tuple[float, float]:
        """
        Convert lattice coordinates to a physical position.

        Args:
            site: Lattice site to locate.

        Returns:
            An ``(x, y)`` pair in nanometers.

        Raises:
            IndexError: If the site has an invalid basis index.
        """

    def nm_distance(self, source: lattice_site, target: lattice_site) -> float:
        """
        Measure the straight-line distance between two sites.

        Args:
            source: First site on this lattice.
            target: Second site on this lattice.

        Returns:
            The distance in nanometers.

        Raises:
            IndexError: If either site has an invalid basis index.
        """

    @override
    def __eq__(self, arg: object, /) -> bool:
        """
        Compare two named surface lattices.

        Args:
            arg: Lattice to compare.

        Returns:
            True if their names, lattice vectors, and basis offsets match.
        """

    @override
    def __ne__(self, arg: object, /) -> bool:
        """
        Check for differences between two named surface lattices.

        Args:
            arg: Lattice to compare.

        Returns:
            True if their names, lattice vectors, or basis offsets differ.
        """

    __hash__: None = None

class sidb_dot_tag(enum.Enum):
    """Role of an SiDB in a layout, including an empty site."""

    EMPTY = 32
    """No SiDB occupies this site."""

    NORMAL = 120
    """An SiDB without a special role."""

    INPUT = 105
    """A primary input SiDB."""

    OUTPUT = 111
    """A primary output SiDB."""

    LOGIC = 108
    """An SiDB used for logic, such as a dot in a gate design canvas."""

class sidb_layout:
    """
    Tagged SiDBs and surface defects on a silicon lattice.

    The layout lists SiDBs and defects in raster order. Charge distributions
    use the order of ``sidbs()`` at creation. Adding or removing an SiDB can
    change the indices of sites that follow it.
    """

    @overload
    def __init__(self) -> None:
        """Create an unnamed, empty layout on the H-Si(100)-2x1 lattice."""

    @overload
    def __init__(self, lattice: lattice, name: str = "") -> None:
        """
        Create an empty layout on a chosen surface.

        Args:
            lattice: Surface geometry for the SiDBs and defects.
            name: Optional layout name. The default is an empty string.
        """

    def get_lattice(self) -> lattice:
        """Return the surface lattice used to locate dots and defects."""

    def set_lattice(self, lattice: lattice) -> None:
        """
        Change the surface geometry while keeping all lattice coordinates.

        Args:
            lattice: New lattice for converting sites to physical positions.
        """

    def get_layout_name(self) -> str:
        """Return the layout name, or an empty string for an unnamed layout."""

    def set_layout_name(self, name: str) -> None:
        """
        Rename the layout.

        Args:
            name: New layout name.
        """

    def assign_sidb(self, site: lattice_site, dot_tag: sidb_dot_tag = ...) -> None:
        """
        Place, retag, or remove an SiDB.

        Args:
            site: Lattice site to update.
            dot_tag: New role, defaulting to ``sidb_dot_tag.NORMAL``. Use
                ``sidb_dot_tag.EMPTY`` to remove the SiDB.

        Raises:
            MemoryError: If the new SiDB cannot be allocated. Existing dots are unchanged.
        """

    def get_dot_tag(self, site: lattice_site) -> sidb_dot_tag:
        """
        Look up the role of an SiDB.

        Args:
            site: Lattice site to inspect.

        Returns:
            The dot tag, or ``sidb_dot_tag.EMPTY`` if the site has no SiDB.
        """

    def is_empty_site(self, site: lattice_site) -> bool:
        """
        Check whether a site is free of SiDBs.

        Args:
            site: Lattice site to inspect.

        Returns:
            True if the site has no SiDB, even if it has a defect.
        """

    def is_empty(self) -> bool:
        """Return True if the layout contains no SiDBs, regardless of defects."""

    def num_dots(self) -> int:
        """Return the number of SiDBs in the layout."""

    def num_dots_with_tag(self, dot_tag: sidb_dot_tag) -> int:
        """
        Count SiDBs with a given role.

        Args:
            dot_tag: Role to count.

        Returns:
            The number of matching SiDBs. Empty sites never count.
        """

    def dots_with_tag(self, dot_tag: sidb_dot_tag) -> list[lattice_site]:
        """
        Find SiDBs with a given role.

        Args:
            dot_tag: Role to select.

        Returns:
            A list of matching sites in raster order. Empty sites are omitted.
        """

    def sidbs(self) -> list[lattice_site]:
        """Return all SiDB sites in raster order, sorted by row and then column."""

    def index_of(self, site: lattice_site) -> int | None:
        """
        Find the position of an SiDB in raster order.

        Args:
            site: Lattice site to locate.

        Returns:
            The zero-based index in ``sidbs()``, or None if the site has no SiDB.
        """

    def num_pis(self) -> int:
        """Return the number of primary input SiDBs."""

    def num_pos(self) -> int:
        """Return the number of primary output SiDBs."""

    def is_pi(self, site: lattice_site) -> bool:
        """
        Check for a primary input.

        Args:
            site: Lattice site to inspect.

        Returns:
            True if the SiDB at this site has the input tag.
        """

    def is_po(self, site: lattice_site) -> bool:
        """
        Check for a primary output.

        Args:
            site: Lattice site to inspect.

        Returns:
            True if the SiDB at this site has the output tag.
        """

    def pis(self) -> list[lattice_site]:
        """Return the list of primary input sites in raster order."""

    def pos(self) -> list[lattice_site]:
        """Return the list of primary output sites in raster order."""

    def assign_defect(self, site: lattice_site, defect: model.sidb_defect) -> None:
        """
        Place, replace, or remove a surface defect.

        Args:
            site: Lattice site to update.
            defect: Defect to place. A defect of type ``sidb_defect_type.NONE``
                removes the current defect.
        """

    def move_defect(self, source: lattice_site, target: lattice_site) -> None:
        """
        Move a surface defect, replacing any defect at the destination.

        Args:
            source: Site of the defect. If absent, the layout stays unchanged.
            target: Destination site. Moving a defect to its own site has no effect.
        """

    def get_defect(self, site: lattice_site) -> model.sidb_defect:
        """
        Look up a surface defect.

        Args:
            site: Lattice site to inspect.

        Returns:
            The defect at this site, or a defect of type ``sidb_defect_type.NONE``.
        """

    def num_defects(self) -> int:
        """Return the number of surface defects."""

    def num_positively_charged_defects(self) -> int:
        """Return the number of defects with positive charge."""

    def num_negatively_charged_defects(self) -> int:
        """Return the number of defects with negative charge."""

    def num_charged_defects(self) -> int:
        """
        Count defects with nonzero charge or a charged defect type.

        This uses ``is_charged_defect_type``. At zero charge, stray dangling bonds
        and silicon vacancies count toward both this total and ``num_neutral_defects()``.
        """

    def num_neutral_defects(self) -> int:
        """
        Return the number of defects with zero charge, including charged types.
        """

    def defects(self) -> list[tuple[lattice_site, model.sidb_defect]]:
        """Return a list of ``(site, defect)`` pairs in raster order."""

    def affected_sidbs(
        self,
        site: lattice_site,
        charged_defect_spacing_overwrite: tuple[int, int] | None = None,
        neutral_defect_spacing_overwrite: tuple[int, int] | None = None,
    ) -> set[lattice_site]:
        """
        Find the lattice sites within the reach of one defect.

        The rectangle extends in both directions along each lattice vector and
        stops at the signed 32-bit coordinate limits. Every site keeps the defect's
        basis index. The set includes empty sites and can use substantial memory.

        Args:
            site: Location of the defect.
            charged_defect_spacing_overwrite: Horizontal and vertical extents in
                unit cells for charged defects. None selects ``(26, 13)``.
            neutral_defect_spacing_overwrite: Horizontal and vertical extents in
                unit cells for neutral defects. None selects ``(1, 0)``.

        Returns:
            A set of affected sites, empty if the site has no defect.

        Raises:
            TypeError: If an extent is outside the range 0 to 65535.
        """

    def all_affected_sidbs(
        self,
        charged_defect_spacing_overwrite: tuple[int, int] | None = None,
        neutral_defect_spacing_overwrite: tuple[int, int] | None = None,
    ) -> set[lattice_site]:
        """
        Find the sites within reach of any surface defect.

        The result includes every affected site and can use substantial memory.

        Args:
            charged_defect_spacing_overwrite: Horizontal and vertical extents in
                unit cells for charged defects. None selects ``(26, 13)``.
            neutral_defect_spacing_overwrite: Horizontal and vertical extents in
                unit cells for neutral defects. None selects ``(1, 0)``.

        Returns:
            The union of the sets from ``affected_sidbs()``, including empty sites.

        Raises:
            TypeError: If an extent is outside the range 0 to 65535.
        """

    def bounding_box(self) -> tuple[lattice_site, lattice_site]:
        """
        Return the smallest rectangle covering all SiDBs and defects.

        Returns:
            A pair of sites at the northwest and southeast corners. Both are
            the origin if there are no SiDBs or defects.
        """

    @override
    def __eq__(self, arg: object, /) -> bool:
        """
        Compare the contents of two layouts.

        Args:
            arg: Layout to compare.

        Returns:
            True if the lattices, names, tagged SiDBs, and defects match.
        """

    @override
    def __ne__(self, arg: object, /) -> bool:
        """
        Check whether two layouts differ.

        Args:
            arg: Layout to compare.

        Returns:
            True if the lattices, names, tagged SiDBs, or defects differ.
        """

    @override
    def __hash__(self) -> int:
        """Return a hash of the current SiDB sites and tags."""

class charge_distribution:
    """
    Charge states and electrostatic energy for the SiDBs of a layout.

    Distributions from the same simulation result share a fixed site list.
    Use the same index in ``sites()`` and ``charge_states()`` to pair a site with
    its charge state. Changing charge states leaves the stored energy in eV
    unchanged.
    """

    @overload
    def __init__(self) -> None:
        """Create an empty distribution with zero energy."""

    @overload
    def __init__(self, layout: sidb_layout, charge_state: model.sidb_charge_state = ...) -> None:
        """
        Give every SiDB the same initial charge state and set the energy to zero.

        Args:
            layout: Layout whose current SiDB sites to copy in raster order.
            charge_state: Initial state, defaulting to ``sidb_charge_state.NEGATIVE``.
        """

    def sites(self) -> list[lattice_site]:
        """Return the list of SiDB sites in raster order."""

    def size(self) -> int:
        """Return the number of SiDBs in the distribution."""

    def empty(self) -> bool:
        """Return True if the distribution contains no SiDBs."""

    def index_of(self, site: lattice_site) -> int | None:
        """
        Look up an SiDB by lattice site.

        Args:
            site: Lattice site to locate.

        Returns:
            The zero-based index in ``sites()``, or None if the site is absent.
        """

    def get_charge_state(self, site: lattice_site) -> model.sidb_charge_state:
        """
        Look up the charge state at a lattice site.

        Args:
            site: Lattice site to inspect.

        Returns:
            The assigned state, or ``sidb_charge_state.NONE`` if the site is absent.
        """

    def get_charge_state_by_index(self, index: int) -> model.sidb_charge_state:
        """
        Look up a charge state in raster order.

        Args:
            index: Nonnegative position in ``sites()``, starting at zero.

        Returns:
            The assigned state, or ``sidb_charge_state.NONE`` past the last site.

        Raises:
            TypeError: If ``index`` is negative.
        """

    def assign_charge_state(self, site: lattice_site, charge_state: model.sidb_charge_state) -> None:
        """
        Change the charge at a site if the distribution includes it.

        Args:
            site: Lattice site to update. An absent site is ignored.
            charge_state: New state of the SiDB.
        """

    def assign_charge_state_by_index(self, index: int, charge_state: model.sidb_charge_state) -> None:
        """
        Change a charge state by position in raster order.

        Args:
            index: Nonnegative position in ``sites()``, starting at zero.
            charge_state: New state of the SiDB.

        Raises:
            TypeError: If ``index`` is negative.
            IndexError: If ``index`` is at least the number of SiDBs.
        """

    def assign_all_charge_states(self, charge_state: model.sidb_charge_state) -> None:
        """
        Set all SiDBs to the same charge state.

        Args:
            charge_state: State to assign to each SiDB.
        """

    def charge_states(self) -> list[model.sidb_charge_state]:
        """Return the list of charge states in the order of ``sites()``."""

    def energy(self) -> float:
        """Return the stored electrostatic energy in eV."""

    def assign_energy(self, energy: float) -> None:
        """
        Record the electrostatic energy of the distribution.

        Args:
            energy: New energy in eV.
        """

    def charge_exists(self, charge_state: model.sidb_charge_state) -> bool:
        """
        Check whether any SiDB has a particular charge state.

        Args:
            charge_state: State to look for.

        Returns:
            True if at least one SiDB has this state.
        """

    def num_negative_sidbs(self) -> int:
        """Return the number of negatively charged SiDBs."""

    def num_neutral_sidbs(self) -> int:
        """Return the number of neutral SiDBs."""

    def num_positive_sidbs(self) -> int:
        """Return the number of positively charged SiDBs."""

    def charge_index(self, base: int) -> int:
        """
        Encode the charge states as digits in raster order.

        Negative, neutral, and positive states map to 0, 1, and 2. The first
        SiDB gives the most significant digit.

        Args:
            base: Use 2 for negative and neutral states or 3 to include positive states.

        Returns:
            The index modulo ``2**64``. It uniquely identifies configurations of up
            to 64 SiDBs in base 2 or 40 SiDBs in base 3.
        """

    def same_charge_states(self, other: charge_distribution) -> bool:
        """
        Compare the ordered charge states, ignoring sites and energy.

        Args:
            other: Distribution to compare with this one.

        Returns:
            True if both lists of charge states match.
        """

    @override
    def __eq__(self, arg: object, /) -> bool:
        """
        Compare the charge states and stored energy.

        Args:
            arg: Distribution to compare with this one.

        Returns:
            True if the ordered states and energy match, regardless of site coordinates.
        """

    @override
    def __ne__(self, arg: object, /) -> bool:
        """
        Check for different charge states or energies.

        Args:
            arg: Distribution to compare with this one.

        Returns:
            True if the ordered states or energy differ.
        """

    def __len__(self) -> int:
        """Return the number of charge states in the distribution."""

    __hash__: None = None
