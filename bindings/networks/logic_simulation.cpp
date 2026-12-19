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
 * @brief Python bindings for simulating a logic network into truth tables.
 * @author Marcel Walter (marcelwa)
 */

#include <fiction/layouts/gate_layout.hpp>
#include <fiction/networks/extract_layout_network.hpp>
#include <fiction/types.hpp>

#include <fmt/format.h>
#include <kitty/bit_operations.hpp>
#include <kitty/dynamic_truth_table.hpp>
#include <mockturtle/algorithms/simulation.hpp>

#include <cassert>
#include <concepts>
#include <stdexcept>
#include <string>
#include <unordered_map>
#include <utility>
#include <vector>

#include <nanobind/nanobind.h>
#include <nanobind/stl/array.h>          // NOLINT(misc-include-cleaner)
#include <nanobind/stl/optional.h>       // NOLINT(misc-include-cleaner)
#include <nanobind/stl/pair.h>           // NOLINT(misc-include-cleaner): Required by nanobind return-value conversion.
#include <nanobind/stl/shared_ptr.h>     // NOLINT(misc-include-cleaner)
#include <nanobind/stl/string.h>         // NOLINT(misc-include-cleaner)
#include <nanobind/stl/unordered_map.h>  // NOLINT(misc-include-cleaner)
#include <nanobind/stl/vector.h>         // NOLINT(misc-include-cleaner)

/**
 * @brief Namespace alias for nanobind.
 */
namespace nb = nanobind;

namespace pyfiction
{

namespace detail
{

/** @brief Bind ordered truth-table simulation. @tparam NtkOrLyt Network or layout. @param m Module. @param type_name
 * Argument name. */
template <typename NtkOrLyt>
void register_logic_simulation_impl(nb::module_& m, const std::string& type_name)
{
    /**
     * @brief Simulate outputs in declaration order, including repeated labels.
     */
    const auto outputs = [](const NtkOrLyt& ntk)
    {
        if (ntk.num_pis() >= 38u)
        {
            throw std::invalid_argument("simulation requires fewer than 38 inputs");
        }
        const auto& network = [&]() -> decltype(auto)
        {
            if constexpr (requires {
                              requires std::same_as<typename NtkOrLyt::object_id, fiction::layouts::layout_object_id>;
                          })
            {
                return fiction::networks::extract_layout_network(ntk);
            }
            else
            {
                return (ntk);
            }
        }();
        const auto tables = mockturtle::simulate<kitty::dynamic_truth_table>(
            network,
            mockturtle::default_simulator<kitty::dynamic_truth_table>{static_cast<unsigned>(network.num_pis())});
        std::vector<std::pair<std::string, std::vector<bool>>> result{};
        result.reserve(ntk.num_pos());
        ntk.foreach_po(
            [&](const auto&, const auto i)
            {
                const auto        name = ntk.has_output_name(i) ? ntk.get_output_name(i) : fmt::format("po{}", i);
                std::vector<bool> bits{};
                bits.reserve(tables[i].num_bits());
                for (auto bit = tables[i].num_bits(); bit != 0u; --bit)
                {
                    bits.push_back(kitty::get_bit(tables[i], bit - 1u));
                }
                result.emplace_back(name, std::move(bits));
            });
        return result;
    };
    m.def("simulate_outputs", outputs, nb::arg(type_name.c_str()),
          type_name == "layout" ? R"doc(Simulate every output in declaration order.

Bits run from the highest input assignment to zero. The first input is
the least significant bit. Truth table storage doubles with each additional
input and may exhaust memory even below the limit of 38 inputs.

Args:
    layout: Gate-level layout to simulate.

Returns:
    A list of (name, bits) tuples, preserving duplicate names.
    Unnamed outputs use names such as ``po0``.

Raises:
    ValueError: An output depends on a cycle or disconnected input, or the layout
        has at least 38 inputs.)doc" :
                                  R"doc(Simulate every output in declaration order.

Bits run from the highest input assignment to zero. The first input is
the least significant bit. Truth table storage doubles with each additional
input and may exhaust memory even below the limit of 38 inputs.

Args:
    network: Logic network to simulate.

Returns:
    A list of (name, bits) tuples, preserving duplicate names.
    Unnamed outputs use names such as ``po0``.

Raises:
    ValueError: The network has at least 38 inputs.)doc",
          nb::call_guard<nb::gil_scoped_release>());
    m.def(
        "simulate",
        [outputs](const NtkOrLyt& ntk)
        {
            std::unordered_map<std::string, std::vector<bool>> result{};
            for (auto&& [name, bits] : outputs(ntk))
            {
                result[name] = std::move(bits);
            }
            return result;
        },
        nb::arg(type_name.c_str()),
        type_name == "layout" ? R"doc(Simulate all input combinations and look up outputs by name.

Bits run from the highest input assignment to zero. The first input is
the least significant bit. Truth table storage doubles with each additional
input and may exhaust memory even below the limit of 38 inputs.

Args:
    layout: Gate-level layout to simulate.

Returns:
    A dictionary mapping names to lists of booleans. Later outputs replace
    earlier ones of the same name. Key order is unspecified. Use
    ``simulate_outputs`` to preserve declaration order and duplicate names.
    Unnamed outputs use names such as ``po0``.

Raises:
    ValueError: An output depends on a cycle or disconnected input, or the layout
        has at least 38 inputs.)doc" :
                                R"doc(Simulate all input combinations and look up outputs by name.

Bits run from the highest input assignment to zero. The first input is
the least significant bit. Truth table storage doubles with each additional
input and may exhaust memory even below the limit of 38 inputs.

Args:
    network: Logic network to simulate.

Returns:
    A dictionary mapping names to lists of booleans. Later outputs replace
    earlier ones of the same name. Key order is unspecified. Use
    ``simulate_outputs`` to preserve declaration order and duplicate names.
    Unnamed outputs use names such as ``po0``.

Raises:
    ValueError: The network has at least 38 inputs.)doc",
        nb::call_guard<nb::gil_scoped_release>());
}

}  // namespace detail

/** @brief Register network and layout simulation. @param m Module. */
void register_logic_simulation(nb::module_& m)
{
    detail::register_logic_simulation_impl<fiction::networks::named_technology_network>(m, "network");
    detail::register_logic_simulation_impl<fiction::networks::named_aig_network>(m, "network");
    detail::register_logic_simulation_impl<fiction::networks::named_xag_network>(m, "network");
    detail::register_logic_simulation_impl<fiction::networks::named_mig_network>(m, "network");
    detail::register_logic_simulation_impl<fiction::layouts::cartesian_gate_layout>(m, "layout");
    detail::register_logic_simulation_impl<fiction::layouts::shifted_cartesian_gate_layout>(m, "layout");
    detail::register_logic_simulation_impl<fiction::layouts::hexagonal_gate_layout>(m, "layout");
}

}  // namespace pyfiction
