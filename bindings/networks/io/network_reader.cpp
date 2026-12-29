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
 * @brief Python bindings for reading logic networks from Verilog, AIGER, and BLIF files.
 * @author Marcel Walter (marcelwa)
 */

#include <fiction/networks/io/network_reader.hpp>
#include <fiction/types.hpp>

#include <filesystem>
#include <string>
#include <type_traits>

#include <nanobind/nanobind.h>
#include <nanobind/stl/string.h>  // NOLINT(misc-include-cleaner)

/**
 * @brief Namespace alias for nanobind.
 */
namespace nb = nanobind;

namespace pyfiction
{

namespace detail
{

/** @brief Python help for the read_network overloads. */
inline constexpr auto READ_NETWORK_HELP = R"doc(Read a logic network without adding output buffers.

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
    TypeError: The requested network class is unsupported.)doc";

/**
 * @brief Bind a reader that preserves the parsed network's output signals.
 * @tparam Ntk Network type to read.
 * @param m Python module.
 * @param signature Python signature including the selected return type.
 */
template <typename Ntk>
void register_network_reader(nb::module_& m, const char* signature)
{
    /** @brief Read the selected registered network representation. */
    const auto read = [](const std::string& filename, const std::string& format, const nb::handle network_type) -> Ntk
    {
        // Keep the GIL for Python type dispatch, then release it for native parsing.
        if (!network_type.is(nb::type<Ntk>()))
        {
            throw nb::next_overload();
        }
        const nb::gil_scoped_release release{};
        return fiction::networks::io::read_network<Ntk>(
            std::filesystem::path{std::u8string{filename.begin(), filename.end()}}, format);
    };
    if constexpr (std::is_same_v<Ntk, fiction::networks::named_technology_network>)
    {
        m.def("read_network", read, nb::arg("filename"), nb::arg("format") = "", nb::kw_only(),
              nb::arg("network_type") = nb::type<Ntk>(), nb::sig(signature), READ_NETWORK_HELP);
    }
    else
    {
        m.def("read_network", read, nb::arg("filename"), nb::arg("format") = "", nb::kw_only(), nb::arg("network_type"),
              nb::sig(signature), READ_NETWORK_HELP);
    }
}

}  // namespace detail

/**
 * @brief Register readers for the supported logic network types.
 * @param m Python module.
 */
void register_network_reader(nb::module_& m)
{
    detail::register_network_reader<fiction::networks::named_technology_network>(
        m, "def read_network(filename: str, format: str = \"\", *, network_type: "
           "type[mnt.pyfiction.networks.technology_network] = mnt.pyfiction.networks.technology_network) -> "
           "mnt.pyfiction.networks.technology_network");
    detail::register_network_reader<fiction::networks::named_aig_network>(
        m, "def read_network(filename: str, format: str = \"\", *, network_type: "
           "type[mnt.pyfiction.networks.aig_network]) -> mnt.pyfiction.networks.aig_network");
    detail::register_network_reader<fiction::networks::named_xag_network>(
        m, "def read_network(filename: str, format: str = \"\", *, network_type: "
           "type[mnt.pyfiction.networks.xag_network]) -> mnt.pyfiction.networks.xag_network");
    detail::register_network_reader<fiction::networks::named_mig_network>(
        m, "def read_network(filename: str, format: str = \"\", *, network_type: "
           "type[mnt.pyfiction.networks.mig_network]) -> mnt.pyfiction.networks.mig_network");
    m.def(
        "read_network", [](const std::string&, const std::string&, const nb::handle) -> nb::object
        { throw nb::type_error("network_type must be a registered network class"); }, nb::arg("filename"),
        nb::arg("format") = "", nb::kw_only(), nb::arg("network_type"),
        nb::sig("def read_network(filename: str, format: str = \"\", *, network_type: "
                "type[mnt.pyfiction.networks.technology_network | mnt.pyfiction.networks.aig_network | "
                "mnt.pyfiction.networks.xag_network | mnt.pyfiction.networks.mig_network]) -> "
                "mnt.pyfiction.networks.technology_network | mnt.pyfiction.networks.aig_network | "
                "mnt.pyfiction.networks.xag_network | mnt.pyfiction.networks.mig_network"),
        detail::READ_NETWORK_HELP);
}

}  // namespace pyfiction
