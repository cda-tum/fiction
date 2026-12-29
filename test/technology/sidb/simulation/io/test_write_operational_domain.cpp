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
 * @brief Tests for `fiction/technology/sidb/simulation/io/write_operational_domain.hpp`.
 * @author Marcel Walter (marcelwa)
 * @author Jan Drewniok (Drewniok)
 */

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers.hpp>
#include <catch2/matchers/catch_matchers_range_equals.hpp>
#include <catch2/matchers/catch_matchers_string.hpp>

#include <fiction/technology/sidb/simulation/domain.hpp>
#include <fiction/technology/sidb/simulation/io/write_operational_domain.hpp>
#include <fiction/technology/sidb/simulation/logic/critical_temperature_domain.hpp>
#include <fiction/technology/sidb/simulation/logic/is_operational.hpp>
#include <fiction/technology/sidb/simulation/logic/operational_domain.hpp>

#include <sstream>
#include <string>
#include <vector>

using namespace fiction;
using namespace fiction::sidb::simulation;
using namespace fiction::sidb::simulation::io;
using namespace fiction::sidb::simulation::logic;

namespace
{

/**
 * @brief Checks the CSV header and every data row without imposing sample order.
 *
 * @param output Serialized domain.
 * @param expected Expected header followed by every sample, including multiplicity.
 */
void check_csv_output(const std::string& output, const std::vector<std::string>& expected)
{
    std::istringstream       is{output};
    std::vector<std::string> emitted{};
    for (std::string line{}; std::getline(is, line);)
    {
        emitted.push_back(line);
    }
    REQUIRE_FALSE(emitted.empty());
    CHECK(emitted.front() == expected.front());
    CHECK_THAT(emitted, Catch::Matchers::UnorderedRangeEquals(expected));
}

}  // namespace

TEST_CASE("Write empty operational domain", "[write-operational-domain]")
{
    std::ostringstream os{};

    SECTION("default sweep dimensions")
    {
        operational_domain opdom{};

        opdom.add_dimension(sweep_parameter::EPSILON_R);
        opdom.add_dimension(sweep_parameter::LAMBDA_TF);

        static constexpr const char* expected = "epsilon_r,lambda_tf,operational status\n";

        write_operational_domain(opdom, os);

        CHECK_THAT(os.str(), Catch::Matchers::Equals(expected));
    }
    SECTION("One sweep dimensions")
    {
        operational_domain opdom{};

        opdom.add_dimension(sweep_parameter::LAMBDA_TF);

        static constexpr const char* expected = "lambda_tf,operational status\n";

        write_operational_domain(opdom, os);

        CHECK_THAT(os.str(), Catch::Matchers::Equals(expected));
    }
    SECTION("Two sweep dimensions")
    {
        operational_domain opdom{};

        opdom.add_dimension(sweep_parameter::LAMBDA_TF);
        opdom.add_dimension(sweep_parameter::MU_MINUS);

        static constexpr const char* expected = "lambda_tf,mu_minus,operational status\n";

        write_operational_domain(opdom, os);

        CHECK_THAT(os.str(), Catch::Matchers::Equals(expected));
    }
    SECTION("Three sweep dimensions")
    {
        operational_domain opdom{};

        opdom.add_dimension(sweep_parameter::LAMBDA_TF);
        opdom.add_dimension(sweep_parameter::MU_MINUS);
        opdom.add_dimension(sweep_parameter::EPSILON_R);

        static constexpr const char* expected = "lambda_tf,mu_minus,epsilon_r,operational status\n";

        write_operational_domain(opdom, os);

        CHECK_THAT(os.str(), Catch::Matchers::Equals(expected));
    }
}

TEST_CASE("Write simple operational domain", "[write-operational-domain]")
{
    operational_domain opdom{};

    opdom.add_dimension(sweep_parameter::EPSILON_R);
    opdom.add_dimension(sweep_parameter::LAMBDA_TF);

    opdom.add_value(parameter_point{{0, 0}}, {operational_status::OPERATIONAL});
    opdom.add_value(parameter_point{{0, 1}}, {operational_status::NON_OPERATIONAL});

    std::ostringstream os{};

    SECTION("default operational tags")
    {
        const std::vector<std::string> expected{"epsilon_r,lambda_tf,operational status", "0,0,1", "0,1,0"};

        write_operational_domain(opdom, os);
        check_csv_output(os.str(), expected);
    }

    SECTION("custom operational tags")
    {
        const write_operational_domain_params params{.operational_tag = "True", .non_operational_tag = "False"};

        const std::vector<std::string> expected{"epsilon_r,lambda_tf,operational status", "0,0,True", "0,1,False"};

        write_operational_domain(opdom, os, params);
        check_csv_output(os.str(), expected);
    }

    SECTION("skip non-operational samples")
    {
        write_operational_domain_params const params{
            .writing_mode = write_operational_domain_params::sample_writing_mode::OPERATIONAL_ONLY};

        const std::vector<std::string> expected{"epsilon_r,lambda_tf,operational status", "0,0,1"};

        write_operational_domain(opdom, os, params);
        check_csv_output(os.str(), expected);
    }
}

TEST_CASE("Write operational domain with one and three sweep dimensions", "[write-operational-domain]")
{
    SECTION("one sweep dimension")
    {
        operational_domain opdom{};

        opdom.add_dimension(sweep_parameter::EPSILON_R);

        opdom.add_value(parameter_point{{0.1}}, {operational_status::OPERATIONAL});
        opdom.add_value(parameter_point{{0.3}}, {operational_status::NON_OPERATIONAL});

        const std::vector<std::string> expected{"epsilon_r,operational status", "0.1,1", "0.3,0"};

        std::ostringstream os{};
        write_operational_domain(opdom, os);

        check_csv_output(os.str(), expected);
    }

    SECTION("three sweep dimensions")
    {
        operational_domain opdom{};

        opdom.add_dimension(sweep_parameter::EPSILON_R);
        opdom.add_dimension(sweep_parameter::LAMBDA_TF);
        opdom.add_dimension(sweep_parameter::MU_MINUS);

        opdom.add_value(parameter_point{{0.1, 0.2, -0.3}}, {operational_status::OPERATIONAL});
        opdom.add_value(parameter_point{{0.4, 0.5, -0.6}}, {operational_status::NON_OPERATIONAL});

        const std::vector<std::string> expected{"epsilon_r,lambda_tf,mu_minus,operational status", "0.1,0.2,-0.3,1",
                                                "0.4,0.5,-0.6,0"};

        std::ostringstream os{};
        write_operational_domain(opdom, os);

        check_csv_output(os.str(), expected);
    }

    SECTION("three sweep dimensions with critical temperature")
    {
        critical_temperature_domain opdom{};

        opdom.add_dimension(sweep_parameter::EPSILON_R);
        opdom.add_dimension(sweep_parameter::LAMBDA_TF);
        opdom.add_dimension(sweep_parameter::MU_MINUS);

        opdom.add_value(parameter_point{{0.1, 0.2, -0.3}}, {operational_status::OPERATIONAL, 50.3});
        opdom.add_value(parameter_point{{0.4, 0.5, -0.6}}, {operational_status::NON_OPERATIONAL, 0.0});

        const std::vector<std::string> expected{"epsilon_r,lambda_tf,mu_minus,operational status,critical temperature",
                                                "0.1,0.2,-0.3,1,50.3", "0.4,0.5,-0.6,0,0"};

        std::ostringstream os{};
        write_operational_domain(opdom, os);

        check_csv_output(os.str(), expected);
    }
}

TEST_CASE("Domain CSV preserves distinct sweep points and critical temperatures", "[write-operational-domain]")
{
    /** @brief CSV stream with the default precision of six significant digits. */
    std::ostringstream os{};
    SECTION("nearby points with opposite statuses")
    {
        /** @brief Two points that would both round to 1 at the default precision. */
        operational_domain opdom{};
        opdom.add_dimension(sweep_parameter::EPSILON_R);
        opdom.add_value(parameter_point{{1.000001}}, {operational_status::OPERATIONAL});
        opdom.add_value(parameter_point{{1.000002}}, {operational_status::NON_OPERATIONAL});
        REQUIRE(opdom.size() == 2);
        write_operational_domain(opdom, os);
        check_csv_output(os.str(), {"epsilon_r,operational status", "1.000001,1", "1.000002,0"});
    }
    SECTION("critical temperature and sweep coordinates")
    {
        /** @brief Temperature sample with more than six significant digits in both numeric columns. */
        critical_temperature_domain opdom{};
        opdom.add_dimension(sweep_parameter::LAMBDA_TF);
        opdom.add_value(parameter_point{{5.1234567}}, {operational_status::OPERATIONAL, 50.123456});
        write_operational_domain(opdom, os);
        check_csv_output(os.str(), {"lambda_tf,operational status,critical temperature", "5.1234567,1,50.123456"});
    }
}

TEST_CASE("Write operational domain with floating-point parameter values", "[write-operational-domain]")
{
    operational_domain opdom{};

    opdom.add_dimension(sweep_parameter::EPSILON_R);
    opdom.add_dimension(sweep_parameter::LAMBDA_TF);

    opdom.add_value(parameter_point{{0.1, 0.2}}, {operational_status::OPERATIONAL});
    opdom.add_value(parameter_point{{0.3, 0.4}}, {operational_status::NON_OPERATIONAL});
    opdom.add_value(parameter_point{{1.2, 1.4}}, {operational_status::OPERATIONAL});
    opdom.add_value(parameter_point{{2.4, 5.75}}, {operational_status::NON_OPERATIONAL});

    std::ostringstream os{};

    SECTION("default operational tags")
    {
        const std::vector<std::string> expected{"epsilon_r,lambda_tf,operational status", "0.1,0.2,1", "0.3,0.4,0",
                                                "1.2,1.4,1", "2.4,5.75,0"};

        write_operational_domain(opdom, os);
        check_csv_output(os.str(), expected);
    }
    SECTION("custom operational tags")
    {
        const write_operational_domain_params params{.operational_tag     = "operational",
                                                     .non_operational_tag = "non-operational"};

        const std::vector<std::string> expected{"epsilon_r,lambda_tf,operational status", "0.1,0.2,operational",
                                                "0.3,0.4,non-operational", "1.2,1.4,operational",
                                                "2.4,5.75,non-operational"};

        write_operational_domain(opdom, os, params);
        check_csv_output(os.str(), expected);
    }

    SECTION("skip non-operational samples")
    {
        write_operational_domain_params const params{
            .writing_mode = write_operational_domain_params::sample_writing_mode::OPERATIONAL_ONLY};

        const std::vector<std::string> expected{"epsilon_r,lambda_tf,operational status", "0.1,0.2,1", "1.2,1.4,1"};

        write_operational_domain(opdom, os, params);
        check_csv_output(os.str(), expected);
    }
}

TEST_CASE("Write operational domain with floating-point parameter and temperature values", "[write-operational-domain]")
{
    SECTION("One sweep parameters")
    {
        critical_temperature_domain opdom{};

        opdom.add_dimension(sweep_parameter::EPSILON_R);

        opdom.add_value(parameter_point{{0.1}}, {operational_status::OPERATIONAL, 50.3});
        opdom.add_value(parameter_point{{0.3}}, {operational_status::NON_OPERATIONAL, 0.0});
        opdom.add_value(parameter_point{{1.2}}, {operational_status::OPERATIONAL, 400.0});
        opdom.add_value(parameter_point{{2.4}}, {operational_status::NON_OPERATIONAL, 0.0});

        std::ostringstream os{};

        SECTION("default operational tags")
        {
            const std::vector<std::string> expected{"epsilon_r,operational status,critical temperature", "0.1,1,50.3",
                                                    "0.3,0,0", "1.2,1,400", "2.4,0,0"};

            write_operational_domain(opdom, os);
            check_csv_output(os.str(), expected);
        }
        SECTION("custom operational tags")
        {
            const write_operational_domain_params params{.operational_tag     = "operational",
                                                         .non_operational_tag = "non-operational"};

            const std::vector<std::string> expected{"epsilon_r,operational status,critical temperature",
                                                    "0.1,operational,50.3", "0.3,non-operational,0",
                                                    "1.2,operational,400", "2.4,non-operational,0"};

            write_operational_domain(opdom, os, params);
            check_csv_output(os.str(), expected);
        }

        SECTION("skip non-operational samples")
        {
            write_operational_domain_params const params{
                .writing_mode = write_operational_domain_params::sample_writing_mode::OPERATIONAL_ONLY};

            const std::vector<std::string> expected{"epsilon_r,operational status,critical temperature", "0.1,1,50.3",
                                                    "1.2,1,400"};

            write_operational_domain(opdom, os, params);
            check_csv_output(os.str(), expected);
        }
    }
    SECTION("Two sweep parameters")
    {
        critical_temperature_domain opdom{};

        opdom.add_dimension(sweep_parameter::EPSILON_R);
        opdom.add_dimension(sweep_parameter::LAMBDA_TF);

        opdom.add_value(parameter_point{{0.1, 0.2}}, {operational_status::OPERATIONAL, 50.3});
        opdom.add_value(parameter_point{{0.3, 0.4}}, {operational_status::NON_OPERATIONAL, 0.0});
        opdom.add_value(parameter_point{{1.2, 1.4}}, {operational_status::OPERATIONAL, 400.0});
        opdom.add_value(parameter_point{{2.4, 5.75}}, {operational_status::NON_OPERATIONAL, 0.0});

        std::ostringstream os{};

        SECTION("default operational tags")
        {
            const std::vector<std::string> expected{"epsilon_r,lambda_tf,operational status,critical temperature",
                                                    "0.1,0.2,1,50.3", "0.3,0.4,0,0", "1.2,1.4,1,400", "2.4,5.75,0,0"};

            write_operational_domain(opdom, os);
            check_csv_output(os.str(), expected);
        }
        SECTION("custom operational tags")
        {
            const write_operational_domain_params params{.operational_tag     = "operational",
                                                         .non_operational_tag = "non-operational"};

            const std::vector<std::string> expected{"epsilon_r,lambda_tf,operational status,critical temperature",
                                                    "0.1,0.2,operational,50.3", "0.3,0.4,non-operational,0",
                                                    "1.2,1.4,operational,400", "2.4,5.75,non-operational,0"};

            write_operational_domain(opdom, os, params);
            check_csv_output(os.str(), expected);
        }

        SECTION("skip non-operational samples")
        {
            write_operational_domain_params const params{
                .writing_mode = write_operational_domain_params::sample_writing_mode::OPERATIONAL_ONLY};

            const std::vector<std::string> expected{"epsilon_r,lambda_tf,operational status,critical temperature",
                                                    "0.1,0.2,1,50.3", "1.2,1.4,1,400"};

            write_operational_domain(opdom, os, params);
            check_csv_output(os.str(), expected);
        }
    }
}
