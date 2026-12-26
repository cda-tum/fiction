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
 * @brief Edge type for mockturtle networks plus fanin, fanout, and edge iteration helpers.
 * @author Marcel Walter (marcelwa)
 * @author Benjamin Hien (hibenj)
 */

#pragma once

#include "fiction/traits.hpp"
#include "fiction/utils/stl/hash.hpp"

#include <mockturtle/traits.hpp>
#include <mockturtle/utils/node_map.hpp>

#include <algorithm>
#include <cassert>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <optional>
#include <stdexcept>
#include <utility>
#include <vector>

namespace mockturtle
{
/**
 * Representation of an edge between two network nodes.
 *
 * @tparam Ntk `mockturtle` network type.
 */
template <typename Ntk>
struct edge
{
    /** @brief Source node of the directed edge. */
    const node<Ntk> source;
    /** @brief Target node of the directed edge. */
    const node<Ntk> target;
    /**
     * Equality operator.
     *
     * @param other Edge to compare to.
     * @return `true` iff both sources and targets match.
     */
    bool operator==(const edge<Ntk>& other) const = default;
};
}  // namespace mockturtle

namespace std
{
/**
 * Provides a hash implementation for `mockturtle::edge<Ntk>`.
 *
 * @tparam Ntk Network type of edge.
 */
template <typename Ntk>
struct hash<mockturtle::edge<Ntk>>
{
    /** @brief Returns a hash of the supplied value. */
    std::size_t operator()(const mockturtle::edge<Ntk>& e) const noexcept
    {
        std::size_t h = 0;
        fiction::utils::stl::hash_combine(h, e.source, e.target);

        return h;
    }
};
}  // namespace std

namespace fiction::networks
{
namespace detail
{

/**
 * @brief Checks whether an optional network interface reports sequential state.
 * @tparam Ntk Network or layout type.
 * @param ntk Operand to inspect.
 * @return True for a non-combinational operand, false if neither query is available.
 */
template <typename Ntk>
[[nodiscard]] bool is_sequential(const Ntk& ntk)
{
    if constexpr (mockturtle::has_is_combinational_v<Ntk>)
    {
        return !ntk.is_combinational();
    }
    else if constexpr (mockturtle::has_num_registers_v<Ntk>)
    {
        return ntk.num_registers() != 0;
    }
    else
    {
        return false;
    }
}

}  // namespace detail

/**
 * Applies a function to all edges in a `mockturtle` network.
 *
 * @tparam Ntk `mockturtle` network type.
 * @tparam Fn Unary function type that takes a `mockturtle::edge<Ntk>` object as parameter.
 * @param ntk Network to iterate over.
 * @param fn Function object to apply to each edge in `ntk`.
 */
template <typename Ntk, typename Fn>
    requires mockturtle::has_foreach_node_v<Ntk> && mockturtle::has_foreach_fanin_v<Ntk> &&
             mockturtle::has_get_node_v<Ntk>
// fn is captured by two nested lambdas, so it cannot be forwarded
// NOLINTNEXTLINE(cppcoreguidelines-missing-std-forward)
void foreach_edge(const Ntk& ntk, Fn&& fn)
{
    ntk.foreach_node(
        [&ntk, &fn](const mockturtle::node<Ntk>& n)
        {
            ntk.foreach_fanin(n,
                              [&ntk, &fn, &n](const mockturtle::signal<Ntk>& fi)
                              {
                                  mockturtle::edge<Ntk> e{ntk.get_node(fi), n};

                                  fn(e);
                              });
        });
}
/**
 * Applies a function to all outgoing edges in a `mockturtle` network.
 *
 * @tparam Ntk `mockturtle` network type.
 * @tparam Fn Unary function type that takes a `mockturtle::edge<Ntk>` object as parameter.
 * @param ntk Network to iterate over.
 * @param n Node of `ntk` whose outgoing edges are to be considered.
 * @param fn Function object to apply to each outgoing edge of `n` in `ntk`.
 */
template <typename Ntk, typename Fn>
    requires mockturtle::has_foreach_fanout_v<Ntk>
// fn is invoked once per outgoing edge, so it cannot be forwarded
// NOLINTNEXTLINE(cppcoreguidelines-missing-std-forward)
void foreach_outgoing_edge(const Ntk& ntk, const mockturtle::node<Ntk>& n, Fn&& fn)
{
    ntk.foreach_fanout(n,
                       [&fn, &n](const mockturtle::node<Ntk>& fon)
                       {
                           mockturtle::edge<Ntk> e{n, fon};

                           fn(e);
                       });
}
/**
 * Applies a function to all incoming edges in a `mockturtle` network.
 *
 * @tparam Ntk `mockturtle` network type.
 * @tparam Fn Unary function type that takes a `mockturtle::edge<Ntk>` object as parameter.
 * @param ntk Network to iterate over.
 * @param n Node of `ntk` whose incoming edges are to be considered.
 * @param fn Function object to apply to each incoming edge of `n` in `ntk`.
 */
template <typename Ntk, typename Fn>
    requires mockturtle::has_foreach_fanin_v<Ntk> && mockturtle::has_get_node_v<Ntk>
// fn is invoked once per incoming edge, so it cannot be forwarded
// NOLINTNEXTLINE(cppcoreguidelines-missing-std-forward)
void foreach_incoming_edge(const Ntk& ntk, const mockturtle::node<Ntk>& n, Fn&& fn)
{
    ntk.foreach_fanin(n,
                      [&ntk, &fn, &n](const mockturtle::signal<Ntk>& fi)
                      {
                          mockturtle::edge<Ntk> e{ntk.get_node(fi), n};

                          fn(e);
                      });
}
/**
 * Returns a vector of all fanout nodes of some given network node.
 *
 * @tparam Ntk `mockturtle` network type.
 * @param ntk Network in which the fanouts are to be gathered.
 * @param n Node whose fanouts are desired.
 * @return A vector of all outgoing nodes directly adjacent to `n` in `ntk`.
 */
template <typename Ntk>
    requires mockturtle::has_foreach_fanout_v<Ntk>
std::vector<mockturtle::node<Ntk>> fanouts(const Ntk& ntk, const mockturtle::node<Ntk>& n) noexcept
{
    std::vector<mockturtle::node<Ntk>> fos{};

    ntk.foreach_fanout(n, [&fos](const auto& fon) { fos.push_back(fon); });

    return fos;
}
/**
 * Container that stores fanins of a node in a network, including whether one of them is a constant.
 *
 * Note that this container assumes that each node has a maximum of one constant fanin.
 *
 * @tparam Ntk `mockturtle` network type.
 */
template <typename Ntk>
struct fanin_container
{
    /**
     * A vector of all fanin nodes except for constants.
     */
    std::vector<mockturtle::node<Ntk>> fanin_nodes{};
    /**
     * Has a value if a fanin node is constant. In that case, it represents the constant value.
     */
    std::optional<bool> constant_fanin{std::nullopt};
};
/**
 * Returns a fanin container filled with all fanin nodes of some given network node.
 *
 * Note that this function assumes that each node has a maximum of one constant fanin.
 *
 * @tparam Ntk `mockturtle` network type.
 * @param ntk Network in which the fanins are to be gathered.
 * @param n Node whose fanins are desired.
 * @return A container of all incoming nodes directly adjacent to `n` in `ntk`.
 * @throws std::bad_alloc If allocating storage for the fanin nodes fails.
 */
template <typename Ntk>
    requires mockturtle::has_foreach_fanin_v<Ntk> && mockturtle::has_get_node_v<Ntk> &&
             mockturtle::has_is_constant_v<Ntk>
fanin_container<Ntk> fanins(const Ntk& ntk, const mockturtle::node<Ntk>& n)
{
    fanin_container<Ntk> fc{};

    ntk.foreach_fanin(n,
                      [&ntk, &fc](const auto& fi)
                      {
                          if (const auto fin = ntk.get_node(fi); ntk.is_constant(fin))
                          {
                              assert(!fc.constant_fanin.has_value());  // there can only be one constant input
                              fc.constant_fanin = ntk.constant_value(fin);
                          }
                          else
                          {
                              fc.fanin_nodes.push_back(fin);
                          }
                      });

    return fc;
}
/**
 * Computes the number of constant fanin nodes of some network node `n`.
 *
 * @tparam Ntk `mockturtle` network type.
 * @param ntk Network in which the constant fanins are to be counted.
 * @param n Node whose constant fanins are to be counted.
 * @return Number of constant fanins to `n` in `ntk`.
 */
template <typename Ntk>
    requires mockturtle::has_foreach_fanin_v<Ntk> && mockturtle::has_get_node_v<Ntk> &&
             mockturtle::has_is_constant_v<Ntk>
uint32_t num_constant_fanins(const Ntk& ntk, const mockturtle::node<Ntk>& n) noexcept
{
    uint32_t num_const_fi{0};

    ntk.foreach_fanin(n,
                      [&ntk, &num_const_fi](const auto& fi)
                      {
                          if (ntk.is_constant(ntk.get_node(fi)))
                          {
                              ++num_const_fi;
                          }
                      });

    return num_const_fi;
}
/**
 * Exception class that can be thrown if some network exceeds a legal number of fanins.
 */
class high_degree_fanin_exception : public std::invalid_argument
{
  public:
    high_degree_fanin_exception() : std::invalid_argument("network contains nodes that exceed the supported fanin size")
    {}
};
/**
 * Checks whether any nonconstant node exceeds the fanin threshold, excluding constant inputs.
 *
 * @tparam Ntk `mockturtle` network type.
 * @param ntk Network to check.
 * @param threshold Maximum number of nonconstant fanins, defaulting to two.
 * @return `true` iff any node in `ntk` has more than `threshold` nonconstant fanins.
 */
template <typename Ntk>
    requires mockturtle::has_foreach_node_v<Ntk> && mockturtle::has_is_constant_v<Ntk> &&
             mockturtle::has_fanin_size_v<Ntk> && mockturtle::has_foreach_fanin_v<Ntk> &&
             mockturtle::has_get_node_v<Ntk>
bool has_high_degree_fanin_nodes(const Ntk& ntk, const uint32_t threshold = 2) noexcept
{
    bool result = false;

    ntk.foreach_node(
        [&ntk, &threshold, &result](const auto& n)
        {
            // skip constants
            if (!ntk.is_constant(n))
            {
                if ((ntk.fanin_size(n) - num_constant_fanins(ntk, n)) > threshold)
                {
                    result = true;
                }
            }

            return !result;  // keep looping if no high-degree fanin node has yet been encountered
        });

    return result;
}
/**
 * Container that stores fanin edges of a node in a network, including whether one of them is a constant.
 *
 * @tparam Ntk `mockturtle` network type.
 */
template <typename Ntk>
struct fanin_edge_container
{
    /**
     * A vector of all fanin edges excluding for constants.
     */
    std::vector<mockturtle::edge<Ntk>> fanin_edges{};
};
/**
 * Returns a fanin edge container filled with all fanin edges `(fanin, node)` of some given network node.
 *
 * @tparam Ntk `mockturtle` network type.
 * @param ntk Network in which the fanin edges are to be gathered.
 * @param n Node whose fanins are desired.
 * @return A container of all incoming edges `(fanin, n)` in `ntk`.
 */
template <typename Ntk>
    requires mockturtle::has_foreach_fanin_v<Ntk> && mockturtle::has_get_node_v<Ntk> &&
             mockturtle::has_is_constant_v<Ntk>
fanin_edge_container<Ntk> fanin_edges(const Ntk& ntk, const mockturtle::node<Ntk>& n) noexcept
{
    fanin_edge_container<Ntk> fec{};

    ntk.foreach_fanin(n,
                      [&ntk, &n, &fec](const auto& fi)
                      {
                          if (const auto fin = ntk.get_node(fi); !ntk.is_constant(fin))
                          {
                              fec.fanin_edges.push_back({fin, n});
                          }
                      });

    return fec;
}
/**
 * Checks if a given node in a given network has fanins that are primary inputs.
 *
 * @tparam Ntk `mockturtle` network type.
 * @param ntk Network to check in.
 * @param n Node to check.
 * @return `true` iff any of `n`'s fanins are primary inputs.
 */
template <typename Ntk>
    requires mockturtle::has_foreach_fanin_v<Ntk> && mockturtle::has_get_node_v<Ntk> &&
             mockturtle::has_is_constant_v<Ntk> && mockturtle::has_is_pi_v<Ntk>
bool has_incoming_primary_input(const Ntk& ntk, const mockturtle::node<Ntk>& n) noexcept
{
    bool in_pi = false;

    ntk.foreach_fanin(n,
                      [&ntk, &in_pi](const auto& fi)
                      {
                          // skip constants
                          if (const auto fin = ntk.get_node(fi); !ntk.is_constant(fin))
                          {
                              if (ntk.is_pi(fin))
                              {
                                  in_pi = true;
                              }
                          }

                          return !in_pi;  // keep looping if no PI has yet been encountered
                      });

    return in_pi;
}
/**
 * Represents a path in a network as a walk of edges.
 */
template <typename Ntk>
using edge_path = std::vector<mockturtle::edge<Ntk>>;
/**
 * Returns a vector of all possible paths to reach the given node from the primary inputs within the given network.
 *
 * Each node without predecessors is considered a terminal and a path is defined as a sequence of edges.
 *
 * @param ntk Network containing the node.
 * @param n Node whose paths are desired.
 * @return A vector of all possible edge paths leading from terminals to `n`.
 */
template <typename Ntk>
    requires mockturtle::has_is_constant_v<Ntk> && mockturtle::has_fanin_size_v<Ntk> &&
             mockturtle::has_foreach_fanin_v<Ntk> && mockturtle::has_get_node_v<Ntk>
std::vector<edge_path<Ntk>> all_incoming_edge_paths(const Ntk& ntk, const mockturtle::node<Ntk>& n) noexcept
{
    if (ntk.fanin_size(n) == 0u)
    {
        // this creates an empty path for each PI to built upon recursively; very important!
        return std::vector<edge_path<Ntk>>{edge_path<Ntk>{}};
    }

    std::vector<edge_path<Ntk>> paths{};
    foreach_incoming_edge(ntk, n,
                          [&ntk, &paths](const auto& e)
                          {
                              if (!ntk.is_constant(e.source))
                              {
                                  auto ps = all_incoming_edge_paths(ntk, e.source);

                                  for (auto& p : ps)
                                  {
                                      p.push_back(e);
                                  }

                                  paths.insert(paths.end(), std::make_move_iterator(ps.begin()),
                                               std::make_move_iterator(ps.end()));
                              }
                          });

    return paths;
}
/**
 * A clumsy implementation that returns the inverse level of each node in a given network. Its behavior is similar to
 * `mockturtle::depth_view` but starting from the primary outputs instead of the primary inputs. An implementation along
 * the lines of `inv_depth_view` would be a lot more sophisticated and desirable, but this quick hack does the job well
 * so far. If anyone wants to build an `inv_depth_view`, please be my guest.
 *
 * @tparam Ntk `mockturtle` network type.
 * @param ntk The network whose inverse levels are desired.
 * @return A vector of inverse levels for each node where `ntk.node_to_index(n)` is the position where `n`'s inverse
 * level is stored.
 */
template <typename Ntk>
    requires mockturtle::has_foreach_fanin_v<Ntk> && mockturtle::has_get_node_v<Ntk> &&
             mockturtle::has_foreach_po_v<Ntk> && mockturtle::has_node_to_index_v<Ntk> &&
             mockturtle::has_foreach_fanout_v<Ntk>
std::vector<uint32_t> inverse_levels(const Ntk& ntk) noexcept
{
    // vector of all inverse levels by node index
    std::vector<uint32_t> inv_levels(ntk.size(), uint32_t{0});
    // vector to store a discovered flag to not visit nodes twice
    std::vector<bool> discovered(ntk.size(), false);

    // helper function to access a given node's inverse level
    const auto get_inv_level = [&inv_levels, &ntk](const auto& n) { return inv_levels[ntk.node_to_index(n)]; };
    // helper function to set a given node's inverse level
    const auto set_inv_level = [&inv_levels, &ntk](const auto& n, const auto& l)
    { inv_levels[ntk.node_to_index(n)] = l; };
    // helper function to check if a given node has already been discovered
    const auto is_discovered = [&discovered, &ntk](const auto& n) { return discovered[ntk.node_to_index(n)]; };
    // helper function to set a given node as discovered
    const auto set_discovered = [&discovered, &ntk](const auto& n) { discovered[ntk.node_to_index(n)] = true; };

    // inverse joint depth first search
    const std::function<void(const mockturtle::node<Ntk>& n)> inv_jdfs = [&](const auto& n)
    {
        auto fos = fanouts(ntk, n);
        // if all inverse predecessors are already discovered
        if (std::ranges::all_of(fos, is_discovered))
        {
            set_discovered(n);

            // determine successor's maximum level
            const auto post_l = std::ranges::max_element(fos, [&](const auto& n1, const auto& n2)
                                                         { return get_inv_level(n1) < get_inv_level(n2); });

            // if there are no successors, the level of current node is 0, else it is 1 higher than theirs
            set_inv_level(n, post_l != fos.cend() ? std::max(get_inv_level(n), get_inv_level(*post_l) + 1u) : 0u);

            ntk.foreach_fanin(n,
                              [&ntk, &is_discovered, &inv_jdfs](const auto& fi)
                              {
                                  if (const auto fin = ntk.get_node(fi); !is_discovered(fin))
                                  {
                                      inv_jdfs(fin);
                                  }
                              });
        }
    };

    // call inverse joint dfs for every PO node
    ntk.foreach_po([&ntk, &inv_jdfs](const auto& po) { inv_jdfs(ntk.get_node(po)); });

    return inv_levels;
}

/**
 * @brief Appends a chain of buffers to a signal.
 *
 * @tparam Ntk Network type.
 * @param ntk Network to extend.
 * @param sig Signal to buffer.
 * @param length Number of buffers.
 * @return The end of the chain, `sig` itself for a length of zero.
 */
template <typename Ntk>
[[nodiscard]] mockturtle::signal<Ntk> buffer_chain(Ntk& ntk, mockturtle::signal<Ntk> sig, const uint32_t length)
{
    static_assert(mockturtle::has_create_buf_v<Ntk>, "Ntk does not implement the create_buf method");

    for (uint32_t i = 0; i < length; ++i)
    {
        sig = ntk.create_buf(sig);
    }

    return sig;
}

/**
 * @brief Creates an empty network of the same type as `src` with copies of its constants and primary inputs, virtual
 * primary inputs included, and a map from the nodes of `src` to their copies.
 *
 * Primary inputs are created in the order that `foreach_pi_unranked` yields when `Ntk` offers it, so that rank
 * bookkeeping of the copy matches `src`.
 *
 * @tparam Ntk Network type.
 * @param src Source network.
 * @return The destination network and the node map from `src` to the destination.
 */
template <typename Ntk>
[[nodiscard]] std::pair<Ntk, mockturtle::node_map<mockturtle::signal<Ntk>, Ntk>>
initialize_copy_network_with_virtual_pis(const Ntk& src)
{
    static_assert(mockturtle::is_network_type_v<Ntk>, "Ntk is not a network type");
    static_assert(mockturtle::has_get_constant_v<Ntk>, "Ntk does not implement the get_constant method");
    static_assert(mockturtle::has_create_pi_v<Ntk>, "Ntk does not implement the create_pi method");

    mockturtle::node_map<mockturtle::signal<Ntk>, Ntk> old2new{src};
    Ntk                                                dest{};

    old2new[src.get_constant(false)] = dest.get_constant(false);
    if (src.get_node(src.get_constant(true)) != src.get_node(src.get_constant(false)))
    {
        old2new[src.get_constant(true)] = dest.get_constant(true);
    }

    const auto copy_pi = [&](const auto& n)
    {
        if constexpr (has_is_real_pi_v<Ntk>)
        {
            if (!src.is_real_pi(n))
            {
                old2new[n] = dest.create_virtual_pi(old2new[src.get_real_pi(n)]);
                return;
            }
        }
        old2new[n] = dest.create_pi();
    };

    if constexpr (has_foreach_pi_unranked_v<Ntk>)
    {
        src.foreach_pi_unranked(copy_pi);
    }
    else
    {
        src.foreach_pi(copy_pi);
    }

    return {std::move(dest), std::move(old2new)};
}

/**
 * @brief Reorders values indexed by declared primary input into primary input traversal order.
 *
 * A ranked network lists its inputs in rank order, so its leaves are permuted accordingly; any other network takes
 * `pis` as they are.
 *
 * @tparam T Value type.
 * @tparam Ntk Source network type.
 * @param ntk Source network.
 * @param pis Values in declared primary input order.
 * @return Values in the order of `ntk.foreach_pi`.
 */
template <typename T, typename Ntk>
[[nodiscard]] std::vector<T> inputs_in_traversal_order(const Ntk& ntk, const std::vector<T>& pis)
{
    if constexpr (has_foreach_pi_unranked_v<Ntk>)
    {
        mockturtle::node_map<std::size_t, Ntk> creation_index{ntk};
        ntk.foreach_pi_unranked([&creation_index](const auto& n, const auto i) { creation_index[n] = i; });

        std::vector<T> leaves{};
        leaves.reserve(pis.size());
        ntk.foreach_pi([&pis, &creation_index, &leaves](const auto& n) { leaves.push_back(pis[creation_index[n]]); });

        return leaves;
    }
    else
    {
        return pis;
    }
}

}  // namespace fiction::networks
