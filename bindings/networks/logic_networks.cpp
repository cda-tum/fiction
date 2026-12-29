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
 * @brief Python bindings for the technology, AIG, XAG, and MIG network types.
 * @author Marcel Walter (marcelwa)
 * @author Jan Drewniok (Drewniok)
 */

#include <fiction/traits.hpp>
#include <fiction/types.hpp>

#include <mockturtle/traits.hpp>
#include <mockturtle/views/depth_view.hpp>

#include <cstdint>
#include <string>
#include <type_traits>
#include <vector>

#include <nanobind/nanobind.h>
#include <nanobind/stl/string.h>  // NOLINT(misc-include-cleaner)
#include <nanobind/stl/vector.h>  // NOLINT(misc-include-cleaner)

/**
 * @brief Namespace alias for nanobind.
 */
namespace nb = nanobind;

namespace pyfiction
{

namespace detail
{

/**
 * @brief Binds one network type. Node-type queries are bound only where the network implements them, so an AIG
 * exposes `is_and` but not `is_maj`. Output lookups by index (`po_index`, `po_at`) exist on the technology network
 * alone, whose signals are nodes; the mockturtle networks answer them with signals, which have no Python type.
 * @param m Python module.
 * @param network_name Python network type name.
 * @param doc Python type documentation.
 * @tparam Ntk Network type.
 */
template <typename Ntk>
void register_network(nb::module_& m, const char* network_name, const char* doc)
{
    // Network node: mockturtle::node<Ntk> is a plain uint64_t, which nanobind already represents
    // as a Python int via its built-in integer type caster -- no separate class binding needed
    // (and nanobind disallows binding a type that already has a built-in caster).

    auto cls = nb::class_<Ntk>(m, network_name, doc);

    // Keep the GIL for cached counts, local node queries, names, and mutations; releasing it adds overhead.
    cls.def(nb::init<>(), R"doc(Create an empty logic network.)doc")

        .def("size", &Ntk::size, R"doc(Return the number of nodes, including inputs and constants.)doc")
        .def("num_gates", &Ntk::num_gates, R"doc(Return the number of logic gates.)doc")
        .def("num_pis", &Ntk::num_pis, R"doc(Return the number of primary inputs.)doc")
        .def("num_pos", &Ntk::num_pos, R"doc(Return the number of primary outputs.)doc")
        .def(
            "depth", [](const Ntk& ntk) { return mockturtle::depth_view<Ntk>{ntk}.depth(); },
            R"doc(Return the number of gates on the longest input-to-output path.)doc",
            nb::call_guard<nb::gil_scoped_release>())

        .def(
            "nodes",
            [](const Ntk& ntk)
            {
                std::vector<mockturtle::node<Ntk>> nodes{};
                nodes.reserve(ntk.size());
                ntk.foreach_node([&nodes](const auto& n) { nodes.push_back(n); });
                return nodes;
            },
            R"doc(Return a list of integer node IDs, including inputs and constants.)doc",
            nb::call_guard<nb::gil_scoped_release>())
        .def(
            "gates",
            [](const Ntk& ntk)
            {
                std::vector<mockturtle::node<Ntk>> gates{};
                gates.reserve(ntk.num_gates());
                ntk.foreach_gate([&gates](const auto& g) { gates.push_back(g); });
                return gates;
            },
            R"doc(Return the node IDs of the gates as a list.)doc", nb::call_guard<nb::gil_scoped_release>())
        .def(
            "pis",
            [](const Ntk& ntk)
            {
                std::vector<mockturtle::node<Ntk>> pis{};
                pis.reserve(ntk.num_pis());
                ntk.foreach_pi([&pis](const auto& pi) { pis.push_back(pi); });
                return pis;
            },
            R"doc(Return the input node IDs in primary input order.)doc", nb::call_guard<nb::gil_scoped_release>())
        .def(
            "pos",
            [](const Ntk& ntk)
            {
                std::vector<mockturtle::node<Ntk>> pos{};
                pos.reserve(ntk.num_pos());
                ntk.foreach_po([&pos, &ntk](const auto& po) { pos.push_back(ntk.get_node(po)); });
                return pos;
            },
            R"doc(Return the node IDs driving the primary outputs in declaration order.)doc",
            nb::call_guard<nb::gil_scoped_release>())

        .def(
            "fanins",
            [](const Ntk& ntk, const mockturtle::node<Ntk>& n)
            {
                std::vector<mockturtle::node<Ntk>> fanins{};
                fanins.reserve(ntk.fanin_size(n));
                ntk.foreach_fanin(n, [&fanins, &ntk](const auto& f) { fanins.push_back(ntk.get_node(f)); });
                return fanins;
            },
            // Keep the GIL for AIG/XAG/MIG fanins: releasing it adds overhead for at most three inputs.
            nb::arg("n"), R"doc(List the nodes that drive a node's inputs.

Args:
    n: Node ID.

Returns:
    A list of node IDs in input order. IDs do not encode edge polarity.)doc",
            std::conditional_t<std::is_same_v<Ntk, fiction::networks::named_technology_network>,
                               nb::call_guard<nb::gil_scoped_release>, nb::call_guard<>>{})

        .def("is_constant", &Ntk::is_constant, nb::arg("n"), R"doc(Test whether a node represents a constant.

Args:
    n: Node ID.

Returns:
    True if the node is constant.)doc")
        .def("is_pi", &Ntk::is_pi, nb::arg("n"), R"doc(Test whether a node is a primary input.

Args:
    n: Node ID.

Returns:
    True if the node is a primary input.)doc")

        .def(
            "has_name", [](const Ntk& ntk, const mockturtle::node<Ntk>& n) { return ntk.has_name(ntk.make_signal(n)); },
            nb::arg("n"), R"doc(Test whether a node has a signal name.

Args:
    n: Node ID.

Returns:
    True if a signal name is set.)doc")
        .def(
            "get_name", [](const Ntk& ntk, const mockturtle::node<Ntk>& n) { return ntk.get_name(ntk.make_signal(n)); },
            nb::arg("n"), R"doc(Look up a node's signal name.

Args:
    n: Node ID.

Returns:
    The name of the uncomplemented signal.

Raises:
    IndexError: No name is set for this signal.)doc")
        .def(
            "set_name", [](Ntk& ntk, const mockturtle::node<Ntk>& n, const std::string& name)
            { ntk.set_name(ntk.make_signal(n), name); }, nb::arg("n"), nb::arg("name"), R"doc(Name a signal in place.

Args:
    n: Node ID.
    name: New name.)doc")
        .def(
            "has_output_name", [](const Ntk& ntk, const uint32_t index) { return ntk.has_output_name(index); },
            nb::arg("index"), R"doc(Test whether a primary output has a name.

Args:
    index: Zero-based primary output index.

Returns:
    True if an output name is set.)doc")
        .def(
            "get_output_name", [](const Ntk& ntk, const uint32_t index) { return ntk.get_output_name(index); },
            nb::arg("index"), R"doc(Look up a primary output by index.

Args:
    index: Zero-based primary output index.

Returns:
    The assigned output name.

Raises:
    IndexError: No name is set for this output.)doc")
        .def(
            "set_output_name",
            [](Ntk& ntk, const uint32_t index, const std::string& name) { ntk.set_output_name(index, name); },
            nb::arg("index"), nb::arg("name"), R"doc(Name a primary output in place.

Args:
    index: Zero-based primary output index.
    name: New name.)doc");

    // the is_* functions are wrapped in lambdas so that the bound overload is the one of Ntk itself
    if constexpr (fiction::has_is_po_v<Ntk>)
    {
        cls.def(
            "is_po", [](const Ntk& ntk, const mockturtle::node<Ntk>& n) { return ntk.is_po(n); }, nb::arg("n"),
            R"doc(Test whether a node drives a primary output.

Args:
    n: Node ID.

Returns:
    True if at least one output uses this node.)doc");
    }
    if constexpr (fiction::has_is_buf_v<Ntk>)
    {
        cls.def(
            "is_buf", [](const Ntk& ntk, const mockturtle::node<Ntk>& n) { return ntk.is_buf(n); }, nb::arg("n"),
            R"doc(Check for an identity buffer.

Args:
    n: Node ID.

Returns:
    True for identity buffers, including fanout nodes. Primary inputs
    are not buffers.)doc");
    }
    if constexpr (fiction::has_is_fanout_v<Ntk>)
    {
        cls.def(
            "is_fanout", [](const Ntk& ntk, const mockturtle::node<Ntk>& n) { return ntk.is_fanout(n); }, nb::arg("n"),
            R"doc(Check for a buffer with more than one outgoing connection.

Args:
    n: Node ID.

Returns:
    True if the node is a buffer with more than one outgoing connection.)doc");
    }
    if constexpr (fiction::has_is_inv_v<Ntk>)
    {
        cls.def(
            "is_inv", [](const Ntk& ntk, const mockturtle::node<Ntk>& n) { return ntk.is_inv(n); }, nb::arg("n"),
            R"doc(Check for an inverter.

Args:
    n: Node ID.

Returns:
    True if the node is an inverter.)doc");
    }
    if constexpr (mockturtle::has_is_and_v<Ntk>)
    {
        cls.def(
            "is_and", [](const Ntk& ntk, const mockturtle::node<Ntk>& n) { return ntk.is_and(n); }, nb::arg("n"),
            R"doc(Check for an AND gate.

Args:
    n: Node ID.

Returns:
    True if the node is an AND gate.)doc");
    }
    if constexpr (mockturtle::has_is_or_v<Ntk>)
    {
        cls.def(
            "is_or", [](const Ntk& ntk, const mockturtle::node<Ntk>& n) { return ntk.is_or(n); }, nb::arg("n"),
            R"doc(Check for an OR gate.

Args:
    n: Node ID.

Returns:
    True if the node is an OR gate.)doc");
    }
    if constexpr (mockturtle::has_is_xor_v<Ntk>)
    {
        cls.def(
            "is_xor", [](const Ntk& ntk, const mockturtle::node<Ntk>& n) { return ntk.is_xor(n); }, nb::arg("n"),
            R"doc(Check for an XOR gate.

Args:
    n: Node ID.

Returns:
    True if the node is an XOR gate.)doc");
    }
    if constexpr (mockturtle::has_is_maj_v<Ntk>)
    {
        cls.def(
            "is_maj", [](const Ntk& ntk, const mockturtle::node<Ntk>& n) { return ntk.is_maj(n); }, nb::arg("n"),
            R"doc(Check for a majority gate.

Args:
    n: Node ID.

Returns:
    True if the node is a majority gate.)doc");
    }
    if constexpr (fiction::has_is_nand_v<Ntk>)
    {
        cls.def(
            "is_nand", [](const Ntk& ntk, const mockturtle::node<Ntk>& n) { return ntk.is_nand(n); }, nb::arg("n"),
            R"doc(Check for a NAND gate.

Args:
    n: Node ID.

Returns:
    True if the node is a NAND gate.)doc");
    }
    if constexpr (fiction::has_is_nor_v<Ntk>)
    {
        cls.def(
            "is_nor", [](const Ntk& ntk, const mockturtle::node<Ntk>& n) { return ntk.is_nor(n); }, nb::arg("n"),
            R"doc(Check for a NOR gate.

Args:
    n: Node ID.

Returns:
    True if the node is a NOR gate.)doc");
    }
    if constexpr (fiction::has_is_xnor_v<Ntk>)
    {
        cls.def(
            "is_xnor", [](const Ntk& ntk, const mockturtle::node<Ntk>& n) { return ntk.is_xnor(n); }, nb::arg("n"),
            R"doc(Check for an XNOR gate.

Args:
    n: Node ID.

Returns:
    True if the node is an XNOR gate.)doc");
    }
    if constexpr (std::is_same_v<Ntk, fiction::networks::named_technology_network>)
    {
        cls.def(
               "po_index", [](const Ntk& ntk, const mockturtle::node<Ntk>& n) { return ntk.po_index(n); }, nb::arg("n"),
               R"doc(Return the first output index driven by a node.

Args:
    n: Node ID.

Returns:
    The zero-based index, or 4294967295 if the node drives no output.)doc")
            .def(
                "po_at", [](const Ntk& ntk, const uint32_t index) { return ntk.po_at(index); }, nb::arg("index"),
                R"doc(Look up the driver of a primary output.

Args:
    index: Output index in the range ``0 <= index < num_pos()``.

Returns:
    The node ID driving this output.)doc");
    }
}

}  // namespace detail

/**
 * @brief Binds logic networks helpers.
 * @param m Python module.
 */
void register_logic_networks(nb::module_& m)
{
    detail::register_network<fiction::networks::named_technology_network>(
        m, "technology_network", R"doc(A logic network with explicit gates, buffers, and fanout nodes.

Identical gates can remain separate nodes because the network disables
structural hashing. Buffers compute the identity function and count
toward the network size. A buffer with multiple loads acts as a fanout.
Use ``synthesis.convert_network`` to convert another network to this type.)doc");
    detail::register_network<fiction::networks::named_aig_network>(
        m, "aig_network", R"doc(An AND-inverter graph (AIG) with node and output names.)doc");
    detail::register_network<fiction::networks::named_xag_network>(
        m, "xag_network", R"doc(An XOR-AND-inverter graph (XAG) with node and output names.)doc");
    detail::register_network<fiction::networks::named_mig_network>(
        m, "mig_network", R"doc(A majority-inverter graph (MIG) with node and output names.)doc");
}

}  // namespace pyfiction
