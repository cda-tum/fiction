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
 * @brief Tests inverter substitution in technology networks.
 * @author Benjamin Hien (hibenj)
 */

#include <catch2/catch_test_macros.hpp>

#include <fiction/networks/technology_network.hpp>
#include <fiction/networks/views/mutable_rank_view.hpp>
#include <fiction/synthesis/inverter_substitution.hpp>
#include <fiction/verification/count_gate_types.hpp>
#include <fiction/verification/virtual_miter.hpp>

#include <mockturtle/algorithms/equivalence_checking.hpp>
#include <mockturtle/traits.hpp>

#include <vector>

using namespace fiction;
using namespace fiction::networks;
using namespace fiction::networks::views;
using namespace fiction::synthesis;
using namespace fiction::verification;

TEST_CASE("Early termination 0", "[inverter-substitution]")
{
    technology_network tec{};
    const auto         pi0  = tec.create_pi();
    const auto         pi1  = tec.create_pi();
    const auto         pi2  = tec.create_pi();
    const auto         and0 = tec.create_and(pi0, pi1);
    const auto         xor0 = tec.create_xor(pi0, pi1);
    const auto         maj0 = tec.create_maj(pi0, pi1, pi2);
    tec.create_po(and0);
    tec.create_po(xor0);
    tec.create_po(maj0);

    CHECK(tec.num_gates() == 3);

    inverter_substitution_params ps{};
    ps.mode = inverter_substitution_params::operation_mode::FO_ONLY;

    auto substituted_network = inverter_substitution(tec, ps);
    CHECK(substituted_network.num_gates() == 3);
    ps.mode             = inverter_substitution_params::operation_mode::AND_OR_ONLY;
    substituted_network = inverter_substitution(tec, ps);
    CHECK(substituted_network.num_gates() == 3);
    ps.mode             = inverter_substitution_params::operation_mode::ALL_NODES;
    substituted_network = inverter_substitution(tec, ps);
    CHECK(substituted_network.num_gates() == 3);
}

TEST_CASE("Early termination 1", "[inverter-substitution]")
{
    technology_network tec{};
    const auto         pi0  = tec.create_pi();
    const auto         pi1  = tec.create_pi();
    const auto         pi2  = tec.create_pi();
    const auto         and0 = tec.create_and(pi0, pi1);
    const auto         xor0 = tec.create_xor(pi0, pi1);
    const auto         maj0 = tec.create_maj(pi0, pi1, pi2);
    const auto         inv0 = tec.create_not(pi0);
    const auto         inv1 = tec.create_not(pi1);
    tec.create_po(and0);
    tec.create_po(xor0);
    tec.create_po(maj0);
    tec.create_po(inv0);
    tec.create_po(inv1);

    const auto tec_r = mutable_rank_view(tec);

    CHECK(tec_r.num_gates() == 5);

    inverter_substitution_params ps{};
    ps.mode = inverter_substitution_params::operation_mode::FO_ONLY;

    auto substituted_network = inverter_substitution(tec_r, ps);
    CHECK(substituted_network.num_gates() == 5);

    ps.mode             = inverter_substitution_params::operation_mode::AND_OR_ONLY;
    substituted_network = inverter_substitution(tec_r, ps);
    CHECK(substituted_network.num_gates() == 5);

    ps.mode             = inverter_substitution_params::operation_mode::ALL_NODES;
    substituted_network = inverter_substitution(tec_r, ps);
    CHECK(substituted_network.num_gates() == 5);
}

TEST_CASE("Minimal FO inverter substitution with output preservation", "[inverter-substitution]")
{
    technology_network tec{};
    const auto         pi0  = tec.create_pi();
    const auto         buf0 = tec.create_buf(pi0);
    const auto         inv0 = tec.create_not(buf0);
    const auto         inv1 = tec.create_not(buf0);
    tec.create_po(inv0);
    tec.create_po(inv1);

    inverter_substitution_params ps{};
    ps.mode                  = inverter_substitution_params::operation_mode::FO_ONLY;
    auto substituted_network = inverter_substitution(tec, ps);

    count_gate_types_stats st_before{};
    count_gate_types(tec, &st_before);

    count_gate_types_stats st_after{};
    count_gate_types(substituted_network, &st_after);

    CHECK(st_before.num_inv == 2);
    CHECK(st_after.num_inv == 1);
    CHECK(st_before.num_fanout == st_after.num_fanout);
}

TEST_CASE("Ranked FO inverter substitution", "[inverter-substitution]")
{
    technology_network tec{};
    const auto         pi0  = tec.create_pi();
    const auto         buf0 = tec.create_buf(pi0);
    const auto         pi1  = tec.create_pi();
    const auto         inv0 = tec.create_not(buf0);
    const auto         inv1 = tec.create_not(buf0);
    const auto         buf1 = tec.create_buf(inv0);
    const auto         buf2 = tec.create_buf(inv1);
    tec.create_po(buf1);
    tec.create_po(buf2);
    tec.create_po(pi1);

    std::vector<mockturtle::node<technology_network>> nodes;
    const auto                                        tec_rank = mutable_rank_view(tec);
    tec_rank.foreach_node(
        [&](const auto n)
        {
            if (tec_rank.is_fanout(n))
            {
                nodes.push_back(n);
            }
        });
    CHECK(tec_rank.level(nodes[0]) == 1);

    inverter_substitution_params ps{};
    ps.mode                  = inverter_substitution_params::operation_mode::FO_ONLY;
    auto substituted_network = inverter_substitution(tec_rank, ps);
    CHECK(substituted_network.rank_position(substituted_network.pi_at(1)) == tec_rank.rank_position(tec_rank.pi_at(1)));
    nodes.clear();
    substituted_network.foreach_node(
        [&](const auto n)
        {
            if (substituted_network.is_fanout(n))
            {
                nodes.push_back(n);
            }
        });
    CHECK(substituted_network.level(nodes[0]) == 2);

    count_gate_types_stats st_before{};
    count_gate_types(tec, &st_before);

    count_gate_types_stats st_after{};
    count_gate_types(substituted_network, &st_after);

    CHECK(st_before.num_inv == 2);
    CHECK(st_after.num_inv == 1);
    CHECK(st_before.num_fanout == 1);
    CHECK(st_after.num_fanout == 1);
}

TEST_CASE("Minimal AND/OR inverter substitution", "[inverter-substitution]")
{
    technology_network tec_and{};
    const auto         pi0  = tec_and.create_pi();
    const auto         pi1  = tec_and.create_pi();
    const auto         inv0 = tec_and.create_not(pi0);
    const auto         inv1 = tec_and.create_not(pi1);
    const auto         and0 = tec_and.create_and(inv0, inv1);
    tec_and.create_po(and0);

    inverter_substitution_params ps{};
    ps.mode                  = inverter_substitution_params::operation_mode::AND_OR_ONLY;
    auto substituted_network = inverter_substitution(tec_and, ps);

    count_gate_types_stats st_before{};
    count_gate_types(tec_and, &st_before);

    count_gate_types_stats st_after{};
    count_gate_types(substituted_network, &st_after);

    CHECK(st_before.num_inv == 2);
    CHECK(st_after.num_inv == 1);
    CHECK(st_before.num_and2 == st_after.num_or2);

    technology_network tec_or{};
    const auto         pi0_or  = tec_or.create_pi();
    const auto         pi1_or  = tec_or.create_pi();
    const auto         inv0_or = tec_or.create_not(pi0_or);
    const auto         inv1_or = tec_or.create_not(pi1_or);
    const auto         and0_or = tec_or.create_or(inv0_or, inv1_or);

    tec_or.create_po(and0_or);

    substituted_network = inverter_substitution(tec_or, ps);

    count_gate_types(tec_or, &st_before);
    count_gate_types(substituted_network, &st_after);

    CHECK(st_before.num_inv == 2);
    CHECK(st_after.num_inv == 1);
    CHECK(st_before.num_or2 == st_after.num_and2);
}

TEST_CASE("Propagating AND/OR inverter substitution", "[inverter-substitution]")
{
    technology_network tec{};
    const auto         pi0  = tec.create_pi();
    const auto         pi1  = tec.create_pi();
    const auto         pi2  = tec.create_pi();
    const auto         inv0 = tec.create_not(pi0);
    const auto         inv1 = tec.create_not(pi1);
    const auto         buf0 = tec.create_buf(pi2);
    const auto         inv2 = tec.create_not(buf0);
    const auto         and0 = tec.create_and(inv0, inv1);
    const auto         or0  = tec.create_or(and0, inv2);
    tec.create_po(or0);

    inverter_substitution_params ps{};
    ps.mode                  = inverter_substitution_params::operation_mode::AND_OR_ONLY;
    auto substituted_network = inverter_substitution(tec, ps);

    count_gate_types_stats st_before{};
    count_gate_types(tec, &st_before);

    count_gate_types_stats st_after{};
    count_gate_types(substituted_network, &st_after);

    CHECK(st_before.num_inv == 3);
    CHECK(st_after.num_inv == 1);
    CHECK(st_before.num_and2 == st_after.num_or2);
    CHECK(st_before.num_or2 == st_after.num_and2);

    const auto miter = virtual_miter<technology_network>(substituted_network, tec);
    REQUIRE(miter.has_value());
    CHECK(mockturtle::equivalence_checking(*miter).value_or(false));
}

TEST_CASE("Inverter substitution preserves all three inverted fanout branches", "[inverter-substitution]")
{
    technology_network ntk{};
    const auto         splitter = ntk.create_buf(ntk.create_pi());
    ntk.create_po(ntk.create_not(splitter));
    ntk.create_po(ntk.create_not(splitter));
    ntk.create_po(ntk.create_not(splitter));

    const auto result = inverter_substitution(ntk);
    const auto miter  = virtual_miter<technology_network>(result, ntk);
    REQUIRE(miter.has_value());
    CHECK(mockturtle::equivalence_checking(*miter).value_or(false));
}

TEST_CASE("Inverter substitution preserves overlapping rewrites and repeated outputs", "[inverter-substitution]")
{
    technology_network ntk{};
    const auto         a        = ntk.create_pi();
    const auto         b        = ntk.create_pi();
    const auto         splitter = ntk.create_buf(a);
    const auto         left     = ntk.create_not(splitter);
    const auto         right    = ntk.create_not(splitter);

    SECTION("A fanout and an AND share an inverter")
    {
        ntk.create_po(ntk.create_and(left, ntk.create_not(b)));
        ntk.create_po(right);
    }
    SECTION("The same inverter drives two primary outputs")
    {
        ntk.create_po(left);
        ntk.create_po(right);
        ntk.create_po(right);
    }
    SECTION("Primary outputs interleave two fanouts")
    {
        const auto other  = ntk.create_buf(b);
        const auto first  = ntk.create_not(other);
        const auto second = ntk.create_not(other);
        ntk.create_po(left);
        ntk.create_po(ntk.create_xor(right, b));
        ntk.create_po(first);
        ntk.create_po(second);
        ntk.create_po(right);
    }

    const auto             result = inverter_substitution(ntk);
    count_gate_types_stats before{};
    count_gate_types_stats after{};
    count_gate_types(ntk, &before);
    count_gate_types(result, &after);
    CHECK(after.num_inv < before.num_inv);

    const auto miter = virtual_miter<technology_network>(result, ntk);
    REQUIRE(miter.has_value());
    CHECK(mockturtle::equivalence_checking(*miter).value_or(false));
}
