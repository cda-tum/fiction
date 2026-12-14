# Copyright (c) 2018 - 2023 Marcel Walter
# Copyright (c) 2023 - present Chair for Design Automation, Technical University of Munich
# All rights reserved.
#
# SPDX-License-Identifier: MIT
#
# Licensed under the MIT License

"""Physical dimensions of field-coupled nanocomputing layouts."""

from typing import overload

import mnt.pyfiction.inml
import mnt.pyfiction.mol_qca
import mnt.pyfiction.qca
import mnt.pyfiction.sidb
from mnt.pyfiction.fcn import io as io

@overload
def area(
    layout: mnt.pyfiction.qca.qca_layout,
    width: float = 18.0,
    height: float = 18.0,
    hspace: float = 2.0,
    vspace: float = 2.0,
) -> float: ...
@overload
def area(
    layout: mnt.pyfiction.mol_qca.mol_qca_layout,
    width: float = 2.0,
    height: float = 2.0,
    hspace: float = 0.0,
    vspace: float = 0.0,
) -> float: ...
@overload
def area(
    layout: mnt.pyfiction.inml.inml_layout,
    width: float = 50.0,
    height: float = 100.0,
    hspace: float = 10.0,
    vspace: float = 25.0,
) -> float:
    """
    Measure the footprint of a cell grid, including vacant positions and gaps between neighboring cells.

    All lengths are in nanometers. The defaults depend on the layout technology.

    Args:
        layout: QCA, molQCA, or iNML layout to measure.
        width: Cell width. Defaults to 18 for QCA, 2 for molQCA, and 50 for iNML.
        height: Cell height. Defaults to 18 for QCA, 2 for molQCA, and 100 for iNML.
        hspace: Column spacing. Defaults to 2 for QCA, 0 for molQCA, and 10 for iNML.
        vspace: Row spacing. Defaults to 2 for QCA, 0 for molQCA, and 25 for iNML.

    Returns:
        The grid area in square nanometers, independent of the layer count.
    """

@overload
def area(
    layout: mnt.pyfiction.sidb.sidb_layout,
    width: float = 0.0,
    height: float = 0.0,
    hspace: float = 0.384,
    vspace: float = 0.384,
) -> float:
    """
    Measure the bounding rectangle of all SiDBs and defects.

    All lengths are in nanometers. The calculation counts single-SiDB rows and
    includes the gaps between neighboring columns and rows.

    Args:
        layout: SiDB layout to measure.
        width: Column width. Defaults to 0.
        height: Row height. Defaults to 0.
        hspace: Column spacing. Defaults to 0.384.
        vspace: Row spacing. Defaults to 0.384.

    Returns:
        The area in square nanometers, or 0.0 if the layout is empty.
    """
