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
 * @brief Allocation failures in truth table constructors.
 */

#include <fiction/synthesis/truth_tables.hpp>

// Test dependencies follow the defining header to expose missing direct includes.
#include <catch2/catch_test_macros.hpp>

#include "utils/allocation_failure.hpp"

#include <array>
#include <new>

using namespace fiction;
using namespace fiction::synthesis;
using namespace fiction::test;

TEST_CASE("Truth table constructors propagate allocation failures", "[truth-tables]")
{
    require_allocation_failure_support();

    /** @brief Inject a failure before constructing a table and check that a retry succeeds. */
    const auto check_constructor = [](const auto construct)
    {
        REQUIRE_FALSE(noexcept(construct()));
        try
        {
            allocation_budget = 0;
            static_cast<void>(construct());
            allocation_budget.reset();
            FAIL("The constructor did not report the allocation failure");
        }
        catch (const std::bad_alloc&)
        {
            allocation_budget.reset();
        }
        catch (...)
        {
            allocation_budget.reset();
            throw;
        }
        CHECK_NOTHROW(construct());
    };

    SECTION("Single output")
    {
        /** @brief Constructors returning one truth table. */
        constexpr std::array constructors{
            create_id_tt,   create_not_tt,     create_and_tt,     create_or_tt,     create_nand_tt, create_nor_tt,
            create_xor_tt,  create_xnor_tt,    create_lt_tt,      create_gt_tt,     create_le_tt,   create_ge_tt,
            create_and3_tt, create_xor_and_tt, create_or_and_tt,  create_onehot_tt, create_maj_tt,  create_gamble_tt,
            create_dot_tt,  create_ite_tt,     create_and_xor_tt, create_xor3_tt};
        for (const auto construct : constructors)
        {
            check_constructor(construct);
        }
    }
    SECTION("Multiple outputs")
    {
        for (const auto construct :
             {create_double_wire_tt, create_crossing_wire_tt, create_fan_out_tt, create_half_adder_tt})
        {
            check_constructor(construct);
        }
    }
}
