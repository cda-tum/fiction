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
 * @brief Builds a combinational miter from networks that may carry virtual PIs.
 * @author Benjamin Hien (hibenj)
 * @author Marcel Walter (marcelwa)
 */

#pragma once

#include "fiction/networks/network_utils.hpp"
#include "fiction/traits.hpp"

#include <fiction/synthesis/delete_virtual_pis.hpp>

// NOLINTNEXTLINE(misc-include-cleaner): Provides cleanup_dangling for argument-dependent lookup.
#include <mockturtle/algorithms/cleanup.hpp>
#include <mockturtle/networks/aig.hpp>
#include <mockturtle/traits.hpp>

#include <algorithm>
#include <iterator>
#include <optional>
#include <type_traits>
#include <vector>

namespace fiction::verification
{

namespace detail
{

/**
 * Removes virtual primary inputs from a network if supported. Otherwise the input network is returned unmodified.
 *
 * @tparam Ntk The network type.
 * @param network The input network to process.
 * @return The network with virtual primary inputs removed, or the original network if unsupported.
 */
template <typename Ntk>
Ntk handle_virtual_pis(const Ntk& network)
{
    if constexpr (has_num_virtual_pis_v<Ntk>)
    {
        Ntk return_ntk = synthesis::delete_virtual_pis(network);
        if constexpr (has_update_ranks_v<Ntk>)
        {
            return_ntk.update_ranks();
        }
        else if constexpr (mockturtle::has_update_levels_v<Ntk>)
        {
            return_ntk.update_levels();
        }
        return return_ntk;
    }
    else
    {
        return network;
    }
}

/**
 * @brief Builds a miter in declared input order without removing virtual primary inputs.
 * @tparam NtkDest Destination network type.
 * @tparam NtkSrc1 First input network type.
 * @tparam NtkSrc2 Second input network type.
 * @param ntk1 First network, whose output relation takes precedence.
 * @param ntk2 Second network.
 * @return The miter or `std::nullopt` for incompatible primary interfaces.
 */
template <typename NtkDest, typename NtkSrc1, typename NtkSrc2>
[[nodiscard]] std::optional<NtkDest> combinational_miter(const NtkSrc1& ntk1, const NtkSrc2& ntk2);

}  // namespace detail

/**
 * Combines two networks into a combinational miter, similar to `mockturtle::miter`. Either input network may include
 * virtual primary inputs (PIs). Virtual PIs are removed during miter construction, and all edges connected to them are
 * remapped to their corresponding original PIs, ensuring consistent PI counts when the networks are equivalent.
 *
 * The resulting miter connects two networks with the same number of inputs and produces a single primary output.
 * Without external observability don't-cares (EXODCs), the output is the OR of the XORs of all primary output pairs.
 * With EXODCs, the output is 1 when the output pair is not observably equivalent under the source's relation.
 * If both networks carry EXODC relations, the first network's relation takes precedence.
 *
 * The input networks may have different types. If the two input networks have mismatched numbers of primary inputs or
 * outputs, the method returns `std::nullopt`.
 * Primary inputs are paired by creation order, also for ranked networks that list them in rank order.
 *
 * @tparam NtkDest The type of the resulting network.
 * @tparam NtkSrc1 Type of the first input network with interface counts.
 * @tparam NtkSrc2 Type of the second input network with interface counts.
 * @param ntk1_in The first input network.
 * @param ntk2_in The second input network.
 * @return An `optional` containing the virtual miter network if successful, or `std::nullopt` if the networks are
 * incompatible.
 */

template <typename NtkDest, typename NtkSrc1, typename NtkSrc2>
    requires mockturtle::is_network_type_v<NtkSrc1> && mockturtle::is_network_type_v<NtkSrc2> &&
             mockturtle::is_network_type_v<NtkDest> && mockturtle::has_num_pis_v<NtkSrc1> &&
             mockturtle::has_num_pos_v<NtkSrc1> && mockturtle::has_num_pis_v<NtkSrc2> &&
             mockturtle::has_num_pos_v<NtkSrc2> && mockturtle::has_create_pi_v<NtkDest> &&
             mockturtle::has_create_po_v<NtkDest> && mockturtle::has_create_xor_v<NtkDest> &&
             mockturtle::has_create_nary_or_v<NtkDest>
[[nodiscard]] std::optional<NtkDest> virtual_miter(const NtkSrc1& ntk1_in, const NtkSrc2& ntk2_in)
{
    // handle (delete and remap) virtual primary inputs
    const NtkSrc1 ntk1 = detail::handle_virtual_pis(ntk1_in);
    const NtkSrc2 ntk2 = detail::handle_virtual_pis(ntk2_in);

    return detail::combinational_miter<NtkDest>(ntk1, ntk2);
}

namespace detail
{

/** @brief Copies both networks into a shared miter and compares the output pairs. */
template <typename NtkDest, typename NtkSrc1, typename NtkSrc2>
[[nodiscard]] std::optional<NtkDest> combinational_miter(const NtkSrc1& ntk1, const NtkSrc2& ntk2)
{
    // both networks must have same number of inputs and outputs
    if ((ntk1.num_pis() != ntk2.num_pis()) || (ntk1.num_pos() != ntk2.num_pos()))
    {
        return std::nullopt;
    }

    // create primary inputs
    NtkDest                                  dest;
    std::vector<mockturtle::signal<NtkDest>> pis{};
    pis.reserve(ntk1.num_pis());
    for (auto i = 0u; i < ntk1.num_pis(); ++i)
    {
        pis.push_back(dest.create_pi());
    }

    // copy networks, pairing the primary inputs by creation order
    const auto leaves1 = networks::inputs_in_traversal_order(ntk1, pis);
    const auto leaves2 = networks::inputs_in_traversal_order(ntk2, pis);

    const auto pos1 = cleanup_dangling(ntk1, dest, leaves1.cbegin(), leaves1.cend());
    const auto pos2 = cleanup_dangling(ntk2, dest, leaves2.cbegin(), leaves2.cend());

    if constexpr (mockturtle::has_EXODC_interface_v<NtkSrc1> || mockturtle::has_EXODC_interface_v<NtkSrc2>)
    {
        /** @brief Builds the output relation without applying Boolean negation to integer signals. */
        const auto build_oe_miter = [&](const auto& ntk)
        {
            if constexpr (std::is_integral_v<mockturtle::signal<NtkDest>>)
            {
                mockturtle::aig_network                      oe{};
                std::vector<mockturtle::aig_network::signal> inputs1(pos1.size()), inputs2(pos2.size());
                std::ranges::generate(inputs1, [&] { return oe.create_pi(); });
                std::ranges::generate(inputs2, [&] { return oe.create_pi(); });
                ntk.build_oe_miter(oe, inputs1, inputs2);
                auto leaves = pos1;
                leaves.insert(leaves.end(), pos2.begin(), pos2.end());
                const auto outputs = cleanup_dangling(oe, dest, leaves.cbegin(), leaves.cend());
                dest.create_po(outputs.front());
            }
            else
            {
                ntk.build_oe_miter(dest, pos1, pos2);
            }
        };

        if constexpr (mockturtle::has_EXODC_interface_v<NtkSrc1>)
        {
            build_oe_miter(ntk1);
        }
        else
        {
            build_oe_miter(ntk2);
        }
        return dest;
    }

    // create XOR of output pairs
    std::vector<mockturtle::signal<NtkDest>> xor_outputs{};
    xor_outputs.reserve(ntk1.num_pos());
    std::ranges::transform(pos1, pos2, std::back_inserter(xor_outputs),
                           [&](auto const& o1, auto const& o2) { return dest.create_xor(o1, o2); });

    // create big OR of XOR gates
    dest.create_po(dest.create_nary_or(xor_outputs));

    return dest;
}

}  // namespace detail

}  // namespace fiction::verification
