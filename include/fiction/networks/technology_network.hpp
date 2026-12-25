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
 * @brief Logic network that disables structural hashing and adds FCN-specific gate types.
 * @author Marcel Walter (marcelwa)
 * @author Jan Drewniok (Drewniok)
 */

#pragma once

#include <kitty/constructors.hpp>
#include <kitty/dynamic_truth_table.hpp>
#include <kitty/operations.hpp>
#include <mockturtle/networks/klut.hpp>
#include <mockturtle/utils/algorithm.hpp>

#include <algorithm>
#include <cassert>
#include <cstdint>
#include <iterator>
#include <memory>
#include <utility>
#include <vector>

namespace fiction::networks
{

/**
 * A `mockturtle` logic network type that extends `klut_network`. It reimplements all node creation functions to disable
 * structural hashing. Furthermore, `create_buf` is overwritten such that it creates real buffer nodes that count
 * towards the size of the network and compute the identity function. In the same way, a buffer with more than one
 * fanout node is considered a fanout node (or splitter in some contexts) that copies an incoming signal to two or more
 * data paths.
 *
 * This network is used internally for most implemented FCN physical design algorithms and extends `klut_network` by
 * some further convenience functions but is still fully compatible with the mockturtle network API. The function
 * convert_network can be used to convert any other mockturtle network to this type.
 *
 * Most functions in this class are borrowed and reimplemented directly from `klut_network` and are, therefore, only
 * sporadically documented where their behavior might differ. For information consider `mockturtle/networks/klut.hpp`.
 */
class technology_network : public mockturtle::klut_network
{
  public:
#pragma region Types and constructors

    technology_network()
    {
        add_additional_functions();
    }

    /** @brief Constructs a network sharing the supplied LUT storage. */
    explicit technology_network(std::shared_ptr<mockturtle::klut_storage> s) : mockturtle::klut_network(std::move(s))
    {
        add_additional_functions();
    }

    /** @brief Returns a network with independent storage. */
    [[nodiscard]] technology_network clone() const
    {
        return technology_network{std::make_shared<mockturtle::klut_storage>(*_storage)};
    }

#pragma endregion

#pragma region Primary I / O and functions

    /**
     * @brief Checks whether a node is a combinational input in constant time.
     *
     * A node is an input iff it is not a constant and has no fanins, because every gate has at least one fanin and
     * `create_node` maps functions without fanins to constants. `klut_network::is_ci` scans all inputs instead.
     *
     * @param n Node to consider.
     * @return `true` iff `n` is a combinational input.
     */
    [[nodiscard]] bool is_ci(const node& n) const noexcept
    {
        return n > 1 && n < _storage->nodes.size() && _storage->nodes[n].children.empty();
    }
    /**
     * @brief Checks whether a node is a primary input in constant time.
     *
     * Equals `is_ci`, because this network has no further kinds of combinational inputs.
     *
     * @param n Node to consider.
     * @return `true` iff `n` is a primary input.
     */
    [[nodiscard]] bool is_pi(const node& n) const noexcept
    {
        return is_ci(n);
    }
    /**
     * @brief Applies a function to every gate in constant time per node.
     *
     * `klut_network::foreach_gate` tests every node with `klut_network::is_ci`, which scans all inputs.
     *
     * @tparam Fn Functor type.
     * @param fn Function to apply to each gate.
     */
    template <typename Fn>
    void foreach_gate(Fn&& fn) const
    {
        auto r = mockturtle::range<uint64_t>(2u, _storage->nodes.size());  // start at 2 to skip the constants
        mockturtle::detail::foreach_element_if(
            r.begin(), r.end(), [this](const auto n) { return !is_ci(n); }, std::forward<Fn>(fn));
    }
    /**
     * @brief Applies a function to every fanin of a node in constant time per node.
     *
     * Constants and inputs have no fanins. `klut_network::foreach_fanin` tells inputs from gates with
     * `klut_network::is_ci`, which scans all inputs.
     *
     * @tparam Fn Functor type.
     * @param n Node whose fanins to visit.
     * @param fn Function to apply to each fanin.
     */
    template <typename Fn>
    void foreach_fanin(const node& n, Fn&& fn) const
    {
        const auto& children = _storage->nodes[n].children;

        mockturtle::detail::foreach_element_transform<decltype(children.begin()), uint32_t>(
            children.begin(), children.end(), [](const auto f) { return f.index; }, std::forward<Fn>(fn));
    }
    /**
     * Checks whether a node is primary output by considering the signal pointing to it. This is possible because this
     * network does not use complemented signals.
     *
     * @param n Node to consider.
     * @return `true` iff `n`'s signal is primary output.
     */
    [[nodiscard]] bool is_po(const node& n) const
    {
        return std::ranges::find_if(_storage->outputs, [this, &n](const auto& p)
                                    { return this->get_node(p.index) == n; }) != _storage->outputs.cend();
    }

#pragma endregion

#pragma region Create unary functions

    /**
     * Creates a buffer node in the network that computes the identity function and counts towards the network size and
     * depth. A buffer node with more than one output is called a fanout.
     *
     * @param a Incoming signal to the newly created buffer node.
     * @return Outgoing signal of the newly created buffer node.
     */
    signal create_buf(const signal& a)
    {
        return _create_node({a}, 2);
    }

    /** @brief Creates a NOT gate with the supplied signal. */
    signal create_not(const signal& a)
    {
        return is_constant(a) ? get_constant(!constant_value(a)) : _create_node({a}, 3);
    }

#pragma endregion

#pragma region Create binary functions

    /** @brief Creates an AND gate with the supplied signals. */
    signal create_and(signal a, signal b)
    {
        return _create_node({a, b}, 4);
    }

    /** @brief Creates a NAND gate with the supplied signals. */
    signal create_nand(signal a, signal b)
    {
        return _create_node({a, b}, 5);
    }

    /** @brief Creates an OR gate with the supplied signals. */
    signal create_or(signal a, signal b)
    {
        return _create_node({a, b}, 6);
    }

    /** @brief Creates a NOR gate with the supplied signals. */
    signal create_nor(signal a, signal b)
    {
        return _create_node({a, b}, 7);
    }

    /** @brief Creates an LT gate with the function `a & !b`. */
    signal create_lt(signal a, signal b)
    {
        return _create_node({a, b}, lt_literal);
    }

    /** @brief Creates a GE gate with the function `!a | b`. */
    signal create_ge(signal a, signal b)
    {
        return _create_node({a, b}, ge_literal);
    }

    /** @brief Creates a GT gate with the function `!a & b`. */
    signal create_gt(signal a, signal b)
    {
        return _create_node({a, b}, gt_literal);
    }

    /** @brief Creates an LE gate with the function `a | !b`. */
    signal create_le(signal a, signal b)
    {
        return _create_node({a, b}, le_literal);
    }

    /** @brief Creates an XOR gate with the supplied signals. */
    signal create_xor(signal a, signal b)
    {
        return _create_node({a, b}, 12);
    }

    /** @brief Creates an XNOR gate with the supplied signals. */
    signal create_xnor(signal a, signal b)
    {
        return _create_node({a, b}, 13);
    }
#pragma endregion

#pragma region Create ternary functions

    /** @brief Creates a MAJ gate with the supplied signals. */
    signal create_maj(signal a, signal b, signal c)
    {
        return _create_node({a, b, c}, 14);
    }

    /** @brief Creates an ITE gate with the supplied signals. */
    signal create_ite(signal a, signal b, signal c)
    {
        return _create_node({a, b, c}, 16);
    }

    /** @brief Creates an XOR3 gate with the supplied signals. */
    signal create_xor3(signal a, signal b, signal c)
    {
        return _create_node({a, b, c}, 18);
    }

    /** @brief Creates a DOT gate with the supplied signals. */
    signal create_dot(signal a, signal b, signal c)
    {
        return _create_node({a, b, c}, 20);
    }
#pragma endregion

#pragma region Create nary functions

    /**
     * @brief Reduces the supplied signals through a tree of binary AND gates.
     *
     * An empty input returns constant `true`; a single input returns that signal.
     */
    signal create_nary_and(const std::vector<signal>& fs)
    {
        return mockturtle::tree_reduce(fs.begin(), fs.end(), get_constant(true),
                                       [this](auto const& a, auto const& b) { return create_and(a, b); });
    }

    /**
     * @brief Reduces the supplied signals through a tree of binary OR gates.
     *
     * An empty input returns constant `false`; a single input returns that signal.
     */
    signal create_nary_or(const std::vector<signal>& fs)
    {
        return mockturtle::tree_reduce(fs.begin(), fs.end(), get_constant(false),
                                       [this](auto const& a, auto const& b) { return create_or(a, b); });
    }

    /**
     * @brief Reduces the supplied signals through a tree of binary XOR gates.
     *
     * An empty input returns constant `false`; a single input returns that signal.
     */
    signal create_nary_xor(const std::vector<signal>& fs)
    {
        return mockturtle::tree_reduce(fs.begin(), fs.end(), get_constant(false),
                                       [this](auto const& a, auto const& b) { return create_xor(a, b); });
    }
#pragma endregion

#pragma region Create arbitrary functions

    /**
     * Disable structural hashing.
     */
    signal _create_node(const std::vector<signal>& children, uint32_t literal)
    {
        storage::element_type::node_type node_data;
        std::ranges::copy(children, std::back_inserter(node_data.children));
        node_data.data[1].h1 = literal;

        const auto index = _storage->nodes.size();
        _storage->nodes.push_back(node_data);

        /* increase ref-count to children */
        std::ranges::for_each(children, [this](const auto& c) { _storage->nodes[c].data[0].h1++; });

        set_value(index, 0);

        std::ranges::for_each(_events->on_add, [&index](const auto& fn) { (*fn)(index); });

        return index;
    }
    /**
     * Disable structural hashing.
     */
    signal create_node(const std::vector<signal>& children, const kitty::dynamic_truth_table& function)
    {
        if (children.empty())
        {
            assert(function.num_vars() == 0u);
            return get_constant(!kitty::is_const0(function));
        }
        return _create_node(children, _storage->data.cache.insert(function));
    }

    /** @brief Copies a node function with the supplied children. */
    signal clone_node(const klut_network& other, const node& source, const std::vector<signal>& children)
    {
        assert(!children.empty());
        const auto tt = other._storage->data.cache[other._storage->nodes[source].data[1].h1];
        return create_node(children, tt);
    }

#pragma endregion

#pragma region Structural properties

    /**
     * Returns whether the given node `n` is a buffer node, i.e., whether `n` computes the identity function and is not
     * a PI. This also returns `true` on fanout nodes.
     *
     * @param n Node to consider.
     * @return `true` iff `n` is a buffer node.
     */
    [[nodiscard]] bool is_buf(const node& n) const noexcept
    {
        return _storage->nodes[n].data[1].h1 == 2 && !is_pi(n);
    }
    /**
     * Returns whether the given node `n` is a fanout node, i.e., whether `n` is a buffer node and has more than one
     * output signal.
     *
     * @param n Node to consider.
     * @return `true` iff `n` is a fanout node.
     */
    [[nodiscard]] bool is_fanout(const node& n) const noexcept
    {
        return is_buf(n) && fanout_size(n) > 1;
    }
    /**
     * Returns whether the given node `n` is an inverter node.
     *
     * @param n Node to consider.
     * @return `true` iff `n` is an inverter node.
     */
    [[nodiscard]] bool is_inv(const node& n) const noexcept
    {
        return _storage->nodes[n].data[1].h1 == 3;
    }

    /** @brief Returns whether the node implements the AND function. */
    [[nodiscard]] bool is_and(const node& n) const noexcept
    {
        return _storage->nodes[n].data[1].h1 == 4;
    }

    /** @brief Returns whether the node implements the NAND function. */
    [[nodiscard]] bool is_nand(const node& n) const noexcept
    {
        return _storage->nodes[n].data[1].h1 == 5;
    }

    /** @brief Returns whether the node implements the OR function. */
    [[nodiscard]] bool is_or(const node& n) const noexcept
    {
        return _storage->nodes[n].data[1].h1 == 6;
    }

    /** @brief Returns whether the node implements the NOR function. */
    [[nodiscard]] bool is_nor(const node& n) const noexcept
    {
        return _storage->nodes[n].data[1].h1 == 7;
    }

    /** @brief Returns whether the node implements the LT function. */
    [[nodiscard]] bool is_lt(const node& n) const noexcept
    {
        return _storage->nodes[n].data[1].h1 == lt_literal;
    }

    /** @brief Returns whether the node implements the GE function. */
    [[nodiscard]] bool is_ge(const node& n) const noexcept
    {
        return _storage->nodes[n].data[1].h1 == ge_literal;
    }

    /** @brief Returns whether the node implements the GT function. */
    [[nodiscard]] bool is_gt(const node& n) const noexcept
    {
        return _storage->nodes[n].data[1].h1 == gt_literal;
    }

    /** @brief Returns whether the node implements the LE function. */
    [[nodiscard]] bool is_le(const node& n) const noexcept
    {
        return _storage->nodes[n].data[1].h1 == le_literal;
    }

    /** @brief Returns whether the node implements the XOR function. */
    [[nodiscard]] bool is_xor(const node& n) const noexcept
    {
        return _storage->nodes[n].data[1].h1 == 12;
    }

    /** @brief Returns whether the node implements the XNOR function. */
    [[nodiscard]] bool is_xnor(const node& n) const noexcept
    {
        return _storage->nodes[n].data[1].h1 == 13;
    }

    /** @brief Returns whether the node implements the MAJ function. */
    [[nodiscard]] bool is_maj(const node& n) const noexcept
    {
        return _storage->nodes[n].data[1].h1 == 14;
    }

    /** @brief Returns whether the node implements the ITE function. */
    [[nodiscard]] bool is_ite(const node& n) const noexcept
    {
        return _storage->nodes[n].data[1].h1 == 16;
    }

    /** @brief Returns whether the node implements the XOR3 function. */
    [[nodiscard]] bool is_xor3(const node& n) const noexcept
    {
        return _storage->nodes[n].data[1].h1 == 18;
    }

    /** @brief Returns whether the node implements the DOT function. */
    [[nodiscard]] bool is_dot(const node& n) const noexcept
    {
        return _storage->nodes[n].data[1].h1 == 20;
    }

    /** @brief Returns whether the node implements the AND3 function. */
    [[nodiscard]] bool is_and3(const node& n) const noexcept
    {
        return _storage->nodes[n].data[1].h1 == 22;
    }

    /** @brief Returns whether the node implements the XOR AND function. */
    [[nodiscard]] bool is_xor_and(const node& n) const noexcept
    {
        return _storage->nodes[n].data[1].h1 == 24;
    }

    /** @brief Returns whether the node implements the OR AND function. */
    [[nodiscard]] bool is_or_and(const node& n) const noexcept
    {
        return _storage->nodes[n].data[1].h1 == 26;
    }

    /** @brief Returns whether the node implements the ONEHOT function. */
    [[nodiscard]] bool is_onehot(const node& n) const noexcept
    {
        return _storage->nodes[n].data[1].h1 == 28;
    }

    /** @brief Returns whether the node implements the GAMBLE function. */
    [[nodiscard]] bool is_gamble(const node& n) const noexcept
    {
        return _storage->nodes[n].data[1].h1 == 31;  // 31 since gamble is not normal
    }

    /** @brief Returns whether the node implements the AND XOR function. */
    [[nodiscard]] bool is_and_xor(const node& n) const noexcept
    {
        return _storage->nodes[n].data[1].h1 == 32;
    }

#pragma endregion

#pragma region Structural manipulation

    /**
     * Adds additional buffer nodes for each primary output that does not already point to a buffer.
     */
    void substitute_po_signals() noexcept
    {
        foreach_po(
            [this](const auto& po, auto index)
            {
                if (!is_buf(get_node(po)) || is_fanout(get_node(po)))
                {
                    // decrease ref-count
                    _storage->nodes[po].data[0].h1--;
                    // create a new buf node
                    const auto b = create_buf(po);
                    // bend PO signal to point to the new node
                    _storage->outputs[index] = b;
                }
            });
    }

#pragma endregion

  protected:
    /**
     * Adds some further Boolean functions to the truth table cache for fixed indexing.
     *
     * @throws std::bad_alloc If initializing the truth-table cache fails.
     */
    void add_additional_functions()
    {
        // NOLINTBEGIN(*-pointer-arithmetic): mockturtle requirement

        // create dot function: a xor (c or a and b)
        static uint64_t dot = 0x52;

        kitty::dynamic_truth_table tt_dot(3);
        kitty::create_from_words(tt_dot, &dot, &dot + 1);
        _storage->data.cache.insert(tt_dot);

        // create and3 function: a and b and c
        static uint64_t and3 = 0x80;

        kitty::dynamic_truth_table tt_and3(3);
        kitty::create_from_words(tt_and3, &and3, &and3 + 1);
        _storage->data.cache.insert(tt_and3);

        // create xor_and function: a and (b xor c)
        static uint64_t xor_and = 0x28;

        kitty::dynamic_truth_table tt_xor_and(3);
        kitty::create_from_words(tt_xor_and, &xor_and, &xor_and + 1);
        _storage->data.cache.insert(tt_xor_and);

        // create or_and function: a and (b or c)
        static uint64_t or_and = 0xa8;

        kitty::dynamic_truth_table tt_or_and(3);
        kitty::create_from_words(tt_or_and, &or_and, &or_and + 1);
        _storage->data.cache.insert(tt_or_and);

        // create onehot function: exactly one of a,b,c
        static uint64_t onehot = 0x16;

        kitty::dynamic_truth_table tt_onehot(3);
        kitty::create_from_words(tt_onehot, &onehot, &onehot + 1);
        _storage->data.cache.insert(tt_onehot);

        // create gamble function: all or nothing of a,b,c
        static uint64_t gamble = 0x81;

        kitty::dynamic_truth_table tt_gamble(3);
        kitty::create_from_words(tt_gamble, &gamble, &gamble + 1);
        _storage->data.cache.insert(tt_gamble);

        // create and_xor function: a xor b and c
        static uint64_t and_xor = 0x6a;

        kitty::dynamic_truth_table tt_and_xor(3);
        kitty::create_from_words(tt_and_xor, &and_xor, &and_xor + 1);
        _storage->data.cache.insert(tt_and_xor);

        // NOLINTEND(*-pointer-arithmetic): mockturtle requirement
    }

  private:
    /** @brief k-LUT cache literal for fiction's GT function `!a & b`. */
    static constexpr uint32_t gt_literal{8};
    /** @brief k-LUT cache literal for fiction's LE function `a | !b`. */
    static constexpr uint32_t le_literal{9};
    /** @brief k-LUT cache literal for fiction's LT function `a & !b`. */
    static constexpr uint32_t lt_literal{10};
    /** @brief k-LUT cache literal for fiction's GE function `!a | b`. */
    static constexpr uint32_t ge_literal{11};
};

}  // namespace fiction::networks
