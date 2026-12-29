/*
 * Copyright (c) 2018 - 2023 Marcel Walter
 * Copyright (c) 2023 - present Chair for Design Automation, Technical University of Munich
 * All rights reserved.
 *
 * SPDX-License-Identifier: MIT
 *
 * Licensed under the MIT License
 */

/**
 * @file
 * @brief Python bindings for `fiction/technology/sidb/simulation/io/write_operational_domain.hpp`.
 * @author Marcel Walter (marcelwa)
 * @author Jan Drewniok (Drewniok)
 */

#include <fiction/technology/sidb/simulation/io/write_operational_domain.hpp>
#include <fiction/technology/sidb/simulation/logic/critical_temperature_domain.hpp>
#include <fiction/technology/sidb/simulation/logic/operational_domain.hpp>

#include <sstream>
#include <string>
#include <string_view>

#include <nanobind/nanobind.h>
#include <nanobind/stl/array.h>          // NOLINT(misc-include-cleaner)
#include <nanobind/stl/map.h>            // NOLINT(misc-include-cleaner)
#include <nanobind/stl/optional.h>       // NOLINT(misc-include-cleaner)
#include <nanobind/stl/pair.h>           // NOLINT(misc-include-cleaner)
#include <nanobind/stl/set.h>            // NOLINT(misc-include-cleaner)
#include <nanobind/stl/string.h>         // NOLINT(misc-include-cleaner)
#include <nanobind/stl/string_view.h>    // NOLINT(misc-include-cleaner)
#include <nanobind/stl/tuple.h>          // NOLINT(misc-include-cleaner)
#include <nanobind/stl/unordered_map.h>  // NOLINT(misc-include-cleaner)
#include <nanobind/stl/unordered_set.h>  // NOLINT(misc-include-cleaner)
#include <nanobind/stl/vector.h>         // NOLINT(misc-include-cleaner)

/**
 * @brief Namespace alias for nanobind.
 */
namespace nb = nanobind;

namespace pyfiction
{

/** @brief Native options constructed for each Python call. */
using write_operational_domain_options = fiction::sidb::simulation::io::write_operational_domain_params;

namespace detail
{
/**
 * @brief Registers file and string writers for a domain type.
 * @tparam Domain Operational domain type.
 * @param m Python module.
 * @param file_name Exported file writer name.
 * @param string_name Exported string writer name.
 * @param file_doc File writer documentation.
 */
template <typename Domain>
void register_domain_writer(nb::module_& m, const char* file_name, const char* string_name, const char* file_doc)
{
    m.def(
        file_name,
        [](const Domain& opdom, const std::string_view& filename,
           const decltype(write_operational_domain_options{}.operational_tag)     operational_tag,
           const decltype(write_operational_domain_options{}.non_operational_tag) non_operational_tag,
           const decltype(write_operational_domain_options{}.writing_mode)        writing_mode)
        {
            const write_operational_domain_options params{.operational_tag     = operational_tag,
                                                          .non_operational_tag = non_operational_tag,
                                                          .writing_mode        = writing_mode};
            fiction::sidb::simulation::io::write_operational_domain(opdom, filename, params);
        },
        nb::call_guard<nb::gil_scoped_release>(), nb::arg("opdom"), nb::arg("filename"), nb::kw_only(),
        nb::arg("operational_tag")     = write_operational_domain_options{}.operational_tag,
        nb::arg("non_operational_tag") = write_operational_domain_options{}.non_operational_tag,
        nb::arg("writing_mode")        = write_operational_domain_options{}.writing_mode, file_doc);

    m.def(
        string_name,
        [](const Domain& opdom, const decltype(write_operational_domain_options{}.operational_tag) operational_tag,
           const decltype(write_operational_domain_options{}.non_operational_tag) non_operational_tag,
           const decltype(write_operational_domain_options{}.writing_mode)        writing_mode) -> std::string
        {
            const write_operational_domain_options params{.operational_tag     = operational_tag,
                                                          .non_operational_tag = non_operational_tag,
                                                          .writing_mode        = writing_mode};

            std::ostringstream oss;
            fiction::sidb::simulation::io::write_operational_domain(opdom, oss, params);
            return oss.str();
        },
        nb::call_guard<nb::gil_scoped_release>(), nb::arg("opdom"), nb::kw_only(),
        nb::arg("operational_tag")     = write_operational_domain_options{}.operational_tag,
        nb::arg("non_operational_tag") = write_operational_domain_options{}.non_operational_tag,
        nb::arg("writing_mode")        = write_operational_domain_options{}.writing_mode,
        R"doc(Format sampled parameter values and operational status as CSV.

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
    IndexError: If a selected point has fewer coordinates than the domain has dimensions.)doc");
}

}  // namespace detail

/**
 * @brief Binds write operational domain helpers.
 * @param m Python module.
 */
void register_write_operational_domain(nb::module_& m)
{
    nb::enum_<write_operational_domain_options::sample_writing_mode>(
        m, "sample_writing_mode", R"doc(Select which domain samples to include in CSV output.)doc")
        .value("ALL_SAMPLES", write_operational_domain_options::sample_writing_mode::ALL_SAMPLES,
               R"doc(Include every sampled parameter combination.)doc")
        .value("OPERATIONAL_ONLY", write_operational_domain_options::sample_writing_mode::OPERATIONAL_ONLY,
               R"doc(Include only samples classified as operational.)doc");

    detail::register_domain_writer<fiction::sidb::simulation::logic::operational_domain>(
        m, "write_operational_domain", "write_operational_domain_to_string",
        R"doc(Write sweep values and operational status to a CSV file.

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
    RuntimeError: If the output file cannot be created, written, closed, or replaced.)doc");
    detail::register_domain_writer<fiction::sidb::simulation::logic::critical_temperature_domain>(
        m, "write_critical_temperature_domain", "write_critical_temperature_domain_to_string",
        R"doc(Write sweep values, operational status, and critical temperatures in K to a CSV file.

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
    RuntimeError: If the output file cannot be created, written, closed, or replaced.)doc");
}

}  // namespace pyfiction
