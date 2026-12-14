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

    The defaults match QCADesigner for QCA, SIM(7) for molQCA, and NMLSim for iNML.

    Args:
        layout: QCA, molQCA, or iNML layout to measure.
        width: Cell width in nanometers. Defaults to 18 for QCA, 2 for molQCA, and 50 for iNML.
        height: Cell height in nanometers. Defaults to 18 for QCA, 2 for molQCA, and 100 for iNML.
        hspace: Horizontal gap in nanometers. Defaults to 2 for QCA, 0 for molQCA, and 10 for iNML.
        vspace: Vertical gap in nanometers. Defaults to 2 for QCA, 0 for molQCA, and 25 for iNML.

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

    The defaults treat SiDBs as points and use SiQAD spacing. The calculation
    counts individual SiDB rows and uses the same average gap between all rows,
    even though SiDBs on the same dimer row are closer together.

    Args:
        layout: SiDB layout to measure.
        width: Column width in nanometers. Defaults to 0.
        height: Height of one SiDB row in nanometers. Defaults to 0.
        hspace: Horizontal gap between columns in nanometers. Defaults to 0.384.
        vspace: Average vertical gap between SiDB rows in nanometers. Defaults to 0.384.

    Returns:
        The area in square nanometers, or 0.0 if the layout is empty.
    """
