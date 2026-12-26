# Copyright (c) 2018 - 2023 Marcel Walter
# Copyright (c) 2023 - present Chair for Design Automation, Technical University of Munich
# All rights reserved.
#
# SPDX-License-Identifier: MIT
#
# Licensed under the MIT License

"""Export SiDB simulation results and sampled domains."""

import enum

import mnt.pyfiction.sidb.simulation
import mnt.pyfiction.sidb.simulation.logic

def write_sqd_sim_result(sim_result: mnt.pyfiction.sidb.simulation.sidb_simulation_result, filename: str) -> None:
    """
    Save a simulation result in SiQAD XML format.

    The file uses ångströms for SiDB coordinates, eV for energies, and seconds
    for runtime. Distributions are sorted by energy, with no guaranteed order
    for ties. Invalid input leaves an existing file unchanged.

    Args:
        sim_result: Simulation result to export.
        filename: Path of the SiQAD result file.

    Raises:
        ValueError: If distribution sites differ from the layout, a parameter name is
            invalid for XML, or the metadata contains invalid UTF-8 or XML characters.
        IndexError: If a site has an invalid lattice basis index.
        RuntimeError: If the output file cannot be created, written, closed, or replaced.
    """

class sample_writing_mode(enum.Enum):
    """Select which domain samples to include in CSV output."""

    ALL_SAMPLES = 0
    """Include every sampled parameter combination."""

    OPERATIONAL_ONLY = 1
    """Include only samples classified as operational."""

def write_operational_domain(
    opdom: mnt.pyfiction.sidb.simulation.logic.operational_domain,
    filename: str,
    *,
    operational_tag: str = "1",
    non_operational_tag: str = "0",
    writing_mode: sample_writing_mode = ...,
) -> None:
    """
    Write sweep values and operational status to a CSV file.

    Supply literal tags. The writer quotes tags containing commas, double
    quotes, or line breaks and doubles embedded double quotes.

    The sweep columns precede the status tag. Relative permittivity is
    dimensionless, screening length is in nm, and transition energy is in eV.

    Args:
        opdom: Operational domain to export.
        filename: Path of the CSV file.
        operational_tag: Label for an operational sample, default "1".
        non_operational_tag: Label for a non-operational sample, default "0".
        writing_mode: Set to sample_writing_mode.OPERATIONAL_ONLY to omit non-operational samples.

    Raises:
        ValueError: If the domain has fewer than one or more than three sweep dimensions.
        IndexError: If a selected point has fewer coordinates than the domain has dimensions.
        RuntimeError: If the output file cannot be created, written, closed, or replaced.
    """

def write_operational_domain_to_string(
    opdom: mnt.pyfiction.sidb.simulation.logic.operational_domain,
    *,
    operational_tag: str = "1",
    non_operational_tag: str = "0",
    writing_mode: sample_writing_mode = ...,
) -> str:
    """
    Format sampled parameter values and operational status as CSV.

    Supply literal tags. The writer quotes tags containing commas, double
    quotes, or line breaks and doubles embedded double quotes.

    The sweep columns precede the status tag. Relative permittivity is
    dimensionless, screening length is in nm, and transition energy is in eV.

    Args:
        opdom: An ``operational_domain`` for ``write_operational_domain_to_string``
            or a ``critical_temperature_domain`` for ``write_critical_temperature_domain_to_string``.
        operational_tag: Label for an operational sample, default "1".
        non_operational_tag: Label for a non-operational sample, default "0".
        writing_mode: Set to sample_writing_mode.OPERATIONAL_ONLY to omit non-operational samples.

    Returns:
        A string with a header and one row per selected sample. Critical temperature
        domains include an additional temperature column in K.

    Raises:
        ValueError: If the domain has fewer than one or more than three sweep dimensions.
        IndexError: If a selected point has fewer coordinates than the domain has dimensions.
    """

def write_critical_temperature_domain(
    opdom: mnt.pyfiction.sidb.simulation.logic.critical_temperature_domain,
    filename: str,
    *,
    operational_tag: str = "1",
    non_operational_tag: str = "0",
    writing_mode: sample_writing_mode = ...,
) -> None:
    """
    Write sweep values, operational status, and critical temperatures in K to a CSV file.

    Supply literal tags. The writer quotes tags containing commas, double
    quotes, or line breaks and doubles embedded double quotes.

    The sweep columns precede the status tag. Relative permittivity is
    dimensionless, screening length is in nm, and transition energy is in eV.

    Args:
        opdom: Critical temperature domain to export.
        filename: Path of the CSV file.
        operational_tag: Label for an operational sample, default "1".
        non_operational_tag: Label for a non-operational sample, default "0".
        writing_mode: Set to sample_writing_mode.OPERATIONAL_ONLY to omit non-operational samples.

    Raises:
        ValueError: If the domain has fewer than one or more than three sweep dimensions.
        IndexError: If a selected point has fewer coordinates than the domain has dimensions.
        RuntimeError: If the output file cannot be created, written, closed, or replaced.
    """

def write_critical_temperature_domain_to_string(
    opdom: mnt.pyfiction.sidb.simulation.logic.critical_temperature_domain,
    *,
    operational_tag: str = "1",
    non_operational_tag: str = "0",
    writing_mode: sample_writing_mode = ...,
) -> str:
    """
    Format sampled parameter values and operational status as CSV.

    Supply literal tags. The writer quotes tags containing commas, double
    quotes, or line breaks and doubles embedded double quotes.

    The sweep columns precede the status tag. Relative permittivity is
    dimensionless, screening length is in nm, and transition energy is in eV.

    Args:
        opdom: An ``operational_domain`` for ``write_operational_domain_to_string``
            or a ``critical_temperature_domain`` for ``write_critical_temperature_domain_to_string``.
        operational_tag: Label for an operational sample, default "1".
        non_operational_tag: Label for a non-operational sample, default "0".
        writing_mode: Set to sample_writing_mode.OPERATIONAL_ONLY to omit non-operational samples.

    Returns:
        A string with a header and one row per selected sample. Critical temperature
        domains include an additional temperature column in K.

    Raises:
        ValueError: If the domain has fewer than one or more than three sweep dimensions.
        IndexError: If a selected point has fewer coordinates than the domain has dimensions.
    """

def write_location_and_ground_state(
    sim_result: mnt.pyfiction.sidb.simulation.sidb_simulation_result, filename: str
) -> None:
    """
    Write SiDB positions in nm and ground-state charges as semicolon-separated CSV.

    Each ground state gets a column, preserving duplicates and input order.
    The writer compares energies in eV rounded to six decimal places and
    includes states less than 1e-6 eV above the rounded minimum. An empty
    result produces an empty file.
    Invalid input leaves an existing file unchanged.

    Args:
        sim_result: Simulation result to export.
        filename: Path of the CSV file.

    Raises:
        ValueError: If a distribution has nonfinite energy or its sites differ from the layout.
        IndexError: If a site has an invalid lattice basis index.
        RuntimeError: If the output file cannot be created, written, closed, or replaced.
    """
