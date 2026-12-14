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

    Distributions are ordered by energy. Invalid input leaves an existing file unchanged.

    Args:
        sim_result: Simulation result to export.
        filename: Path of the SiQAD result file.

    Raises:
        ValueError: If distribution sites differ from the layout, a parameter name is
            invalid for XML, or the metadata contains invalid UTF-8 or XML characters.
        RuntimeError: If the output file cannot be created, written, closed, or replaced.
    """

class sample_writing_mode(enum.Enum):
    """Select which domain samples to include in CSV output."""

    ALL_SAMPLES = 0
    """Include every sampled parameter combination."""

    OPERATIONAL_ONLY = 1
    """Include only combinations for which the layout operates correctly."""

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

    Args:
        opdom: Operational domain to export.
        filename: Path of the CSV file.
        operational_tag: Label for an operational sample.
        non_operational_tag: Label for a non-operational sample.
        writing_mode: Set to sample_writing_mode.OPERATIONAL_ONLY to omit non-operational samples.

    Raises:
        ValueError: If the domain has fewer than one or more than three sweep dimensions.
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

    Args:
        opdom: Operational or critical temperature domain to export.
        operational_tag: Label for an operational sample.
        non_operational_tag: Label for a non-operational sample.
        writing_mode: Set to sample_writing_mode.OPERATIONAL_ONLY to omit non-operational samples.

    Returns:
        A string with a header and one row per selected sample. Critical temperature
        domains include an additional temperature column.

    Raises:
        ValueError: If the domain has fewer than one or more than three sweep dimensions.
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
    Write sweep values, operational status, and critical temperatures to a CSV file.

    Args:
        opdom: Critical temperature domain to export.
        filename: Path of the CSV file.
        operational_tag: Label for an operational sample.
        non_operational_tag: Label for a non-operational sample.
        writing_mode: Set to sample_writing_mode.OPERATIONAL_ONLY to omit non-operational samples.

    Raises:
        ValueError: If the domain has fewer than one or more than three sweep dimensions.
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

    Args:
        opdom: Operational or critical temperature domain to export.
        operational_tag: Label for an operational sample.
        non_operational_tag: Label for a non-operational sample.
        writing_mode: Set to sample_writing_mode.OPERATIONAL_ONLY to omit non-operational samples.

    Returns:
        A string with a header and one row per selected sample. Critical temperature
        domains include an additional temperature column.

    Raises:
        ValueError: If the domain has fewer than one or more than three sweep dimensions.
    """

def write_location_and_ground_state(
    sim_result: mnt.pyfiction.sidb.simulation.sidb_simulation_result, filename: str
) -> None:
    """
    Write SiDB positions in nm and ground-state charges as semicolon-separated CSV.

    Each ground state gets a column. Duplicate states and their order are preserved.
    Invalid input leaves an existing file unchanged.

    Args:
        sim_result: Simulation result to export.
        filename: Path of the CSV file.

    Raises:
        ValueError: If a distribution has nonfinite energy or its sites differ from the layout.
        IndexError: If a site has an invalid lattice basis index.
        RuntimeError: If the output file cannot be created, written, closed, or replaced.
    """
