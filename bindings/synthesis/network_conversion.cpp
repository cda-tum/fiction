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
 * @brief Python bindings for converting logic networks between AIG, XAG, MIG, and technology networks.
 * @author Marcel Walter (marcelwa)
 */

#include <fiction/synthesis/network_conversion.hpp>
#include <fiction/types.hpp>

#include <cstdint>
#include <type_traits>
#include <utility>
#include <variant>

#include <nanobind/nanobind.h>
#include <nanobind/stl/variant.h>  // NOLINT(misc-include-cleaner): converts the source network

/**
 * @brief Namespace alias for nanobind.
 */
namespace nb = nanobind;

namespace pyfiction
{

namespace detail
{

/**
 * The network types `convert_network` produces, under the names its `target` argument takes.
 */
enum class network_target : std::uint8_t
{
    /**
     * @brief Technology network.
     */
    TEC,
    /**
     * @brief AND-inverter graph.
     */
    AIG,
    /**
     * @brief XOR-AND-inverter graph.
     */
    XAG,
    /**
     * @brief Majority-inverter graph.
     */
    MIG
};

/**
 * @brief A network of any type that `convert_network` accepts.
 */
using any_network =
    std::variant<const fiction::networks::named_technology_network*, const fiction::networks::named_aig_network*,
                 const fiction::networks::named_xag_network*, const fiction::networks::named_mig_network*>;

/**
 * @brief Converts a network into `NtkDest` while the GIL is released.
 *
 * @tparam NtkDest Target network type.
 * @param network Network to convert.
 * @return The converted network as a Python object.
 */
template <typename NtkDest>
nb::object convert_to(const any_network& network)
{
    return std::visit(
        [](const auto* ntk)
        {
            auto converted = [ntk]()
            {
                const nb::gil_scoped_release release{};
                return fiction::synthesis::convert_network<NtkDest, std::remove_cvref_t<decltype(*ntk)>>(*ntk);
            }();
            // Python object construction requires the GIL after native conversion.
            return nb::cast(std::move(converted));
        },
        network);
}

/**
 * @brief Converts a network into the network type that `target` names.
 *
 * @param network Network to convert.
 * @param target Target network type.
 * @return The converted network as a Python object.
 */
inline nb::object convert_to_target(const any_network& network, const network_target target)
{
    switch (target)
    {
        case network_target::AIG: return convert_to<fiction::networks::named_aig_network>(network);
        case network_target::XAG: return convert_to<fiction::networks::named_xag_network>(network);
        case network_target::MIG: return convert_to<fiction::networks::named_mig_network>(network);
        default: return convert_to<fiction::networks::named_technology_network>(network);
    }
}

/** @brief Python help shared by network conversion overloads. */
inline constexpr auto CONVERT_NETWORK_HELP = R"doc(Convert a logic network to a different representation.

Args:
    network: Source network, which may contain fanout and balancing buffers.
    target: Member of ``network_target``. Defaults to ``network_target.TEC``.

Returns:
    An equivalent network of the selected type. Selecting the original
    type makes a copy without dangling nodes.)doc";

/**
 * @brief Registers the `convert_network` overload whose `target` is `Target`.
 *
 * The overload hands every other target on to the next overload. Its signature names the result type
 * that `Target` selects, so a type checker infers the result of a call with a literal target.
 *
 * @tparam Target Target network type of the overload.
 * @param m Python module.
 * @param signature Python signature of the overload.
 */
template <network_target Target>
void register_convert_network_to(nb::module_& m, const char* signature)
{
    m.def(
        "convert_network",
        [](const any_network& network, const network_target target) -> nb::object
        {
            if (target != Target)
            {
                throw nb::next_overload();
            }

            return convert_to_target(network, target);
        },
        nb::arg("network"), nb::arg("target"), nb::sig(signature), CONVERT_NETWORK_HELP);
}

}  // namespace detail

/**
 * @brief Register conversion targets and network overloads.
 * @param m Python module.
 */
void register_network_conversion(nb::module_& m)
{
    nb::enum_<detail::network_target>(m, "network_target", R"doc(Output representations for network conversion.)doc")
        .value("TEC", detail::network_target::TEC, R"doc(A technology network.)doc")
        .value("AIG", detail::network_target::AIG, R"doc(An AND-inverter graph.)doc")
        .value("XAG", detail::network_target::XAG, R"doc(An XOR-AND-inverter graph.)doc")
        .value("MIG", detail::network_target::MIG, R"doc(A majority-inverter graph.)doc");

    m.def(
        "convert_network",
        [](const detail::any_network& network, const detail::network_target target) -> nb::object
        {
            if (target != detail::network_target::TEC)
            {
                throw nb::next_overload();
            }

            return detail::convert_to_target(network, target);
        },
        nb::arg("network"), nb::arg("target") = detail::network_target::TEC,
        nb::sig(
            "def convert_network(network: mnt.pyfiction.networks.technology_network | "
            "mnt.pyfiction.networks.aig_network | mnt.pyfiction.networks.xag_network | "
            "mnt.pyfiction.networks.mig_network, target: typing.Literal[mnt.pyfiction.synthesis.network_target.TEC] = "
            "mnt.pyfiction.synthesis.network_target.TEC) "
            "-> mnt.pyfiction.networks.technology_network"),
        detail::CONVERT_NETWORK_HELP);
    detail::register_convert_network_to<detail::network_target::AIG>(
        m, "def convert_network(network: mnt.pyfiction.networks.technology_network | "
           "mnt.pyfiction.networks.aig_network | mnt.pyfiction.networks.xag_network | "
           "mnt.pyfiction.networks.mig_network, target: typing.Literal[mnt.pyfiction.synthesis.network_target.AIG]) "
           "-> mnt.pyfiction.networks.aig_network");
    detail::register_convert_network_to<detail::network_target::XAG>(
        m, "def convert_network(network: mnt.pyfiction.networks.technology_network | "
           "mnt.pyfiction.networks.aig_network | mnt.pyfiction.networks.xag_network | "
           "mnt.pyfiction.networks.mig_network, target: typing.Literal[mnt.pyfiction.synthesis.network_target.XAG]) "
           "-> mnt.pyfiction.networks.xag_network");
    detail::register_convert_network_to<detail::network_target::MIG>(
        m, "def convert_network(network: mnt.pyfiction.networks.technology_network | "
           "mnt.pyfiction.networks.aig_network | mnt.pyfiction.networks.xag_network | "
           "mnt.pyfiction.networks.mig_network, target: typing.Literal[mnt.pyfiction.synthesis.network_target.MIG]) "
           "-> mnt.pyfiction.networks.mig_network");
    // a target that is not a literal
    m.def("convert_network", &detail::convert_to_target, nb::arg("network"), nb::arg("target"),
          nb::sig("def convert_network(network: mnt.pyfiction.networks.technology_network | "
                  "mnt.pyfiction.networks.aig_network | mnt.pyfiction.networks.xag_network | "
                  "mnt.pyfiction.networks.mig_network, target: mnt.pyfiction.synthesis.network_target) -> "
                  "mnt.pyfiction.networks.technology_network | mnt.pyfiction.networks.aig_network | "
                  "mnt.pyfiction.networks.xag_network | mnt.pyfiction.networks.mig_network"),
          detail::CONVERT_NETWORK_HELP);
}

}  // namespace pyfiction
