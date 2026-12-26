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
 * @brief Generates random SiDB layouts and writes them as SQD files.
 * @author Jan Drewniok (Drewniok)
 * @author Marcel Walter (marcelwa)
 */

#include <fiction/technology/sidb/generators/random_layout_generator.hpp>
#include <fiction/technology/sidb/io/write_sqd_layout.hpp>
#include <fiction/technology/sidb/lattice.hpp>
#include <fiction/technology/sidb/model/simulation_parameters.hpp>

#include <fmt/format.h>

#include <charconv>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <exception>
#include <filesystem>
#include <iostream>
#include <memory>
#include <span>
#include <stdexcept>
#include <string>
#include <string_view>
#include <system_error>
#include <unordered_map>

using namespace fiction;
using namespace fiction::sidb;
using namespace fiction::sidb::generators;
using namespace fiction::sidb::io;
using namespace fiction::sidb::model;

/**
 * This program generates random SiDB layouts and saves them as .sqd files (provide SiQAD
 * (https://github.com/siqad/siqad) compatibility) in a specified folder. It allows configuring various layout
 * parameters through command-line arguments, including the folder name, layout dimensions, allowed charges (2- or
 * 3-states), number of layouts for each SiDB count, and step size for SiDB count increments.
 *
 * @param argc The number of command-line arguments.
 * @param argv An array of C-style strings containing the command-line arguments.
 * @return Returns 0 on successful execution, or EXIT_FAILURE if an error occurs.
 *
 * Unknown options, missing values and invalid charge policies fail before generation. Coordinates must be signed
 * 32-bit decimal integers. Values beginning with -- are treated as options. Prefix such folder names with ./.
 *
 * Command-line Options:
 *   --folder_name <name>       Specifies the name of the folder to store generated layouts.
 *   --NW_x <value>             Sets the x coordinate of the north-west cell corner in SiQAD coordinates.
 *   --NW_y <value>             Sets the y coordinate of the north-west cell corner in SiQAD coordinates.
 *   --SE_x <value>             Sets the x coordinate of the south-east cell corner in SiQAD coordinates.
 *   --SE_y <value>             Sets the y coordinate of the south-east cell corner in SiQAD coordinates.
 *   --positive_charges <type>  ALLOWED permits any layout. FORBIDDEN (default) excludes layouts where positive
 *                              charges are possible. MAY_OCCUR requires such layouts.
 *   Counts and the step must be unsigned decimal integers that fit in 64 bits. Invalid sweeps fail before any
 *   output folders are created.
 *   --lower <value>            Sets the number of SiDBs for the first bunch of layouts.
 *   --upper <value>            Sets the inclusive upper bound on the SiDB count. Must be at least --lower.
 *   --num_layouts <value>      Sets the positive number of layouts to generate for each SiDB count.
 *   --step <value>             Sets the positive increment between counts. Defaults to 1.
 *
 * Example Usage:
 *   To generate layouts with default options and save them in a folder named "layout_random_cli/":
 *   ./random_sidb_layout_generation
 *
 *   To specify custom options:
 *   ./random_sidb_layout_generation --folder_name my_layouts --NW_x 0 --NW_y 0 --SE_x 20 --SE_y 20 --positive_charges
 * ALLOWED --lower 5 --upper 10 --num_layouts 10 --step 1
 */
int main(int argc, const char* argv[])
try
{
    std::unordered_map<std::string, std::string> options{{"--folder_name", "random_sidb_layouts/"},
                                                         {"--NW_x", "0"},
                                                         {"--NW_y", "0"},
                                                         {"--SE_x", "20"},
                                                         {"--SE_y", "20"},
                                                         {"--positive_charges", "FORBIDDEN"},
                                                         {"--lower", "5"},
                                                         {"--upper", "10"},
                                                         {"--num_layouts", "10"},
                                                         {"--step", "1"}};

    const std::span<const char* const> arguments{argv, static_cast<std::size_t>(argc)};

    for (std::size_t i = 1; i < arguments.size(); i += 2)
    {
        const std::string arg{arguments[i]};
        if (!options.contains(arg))
        {
            std::cerr << fmt::format("Error: Unknown argument {}\n", arg);
            return EXIT_FAILURE;
        }
        if (i + 1 == arguments.size() || std::string_view{arguments[i + 1]}.starts_with("--"))
        {
            std::cerr << fmt::format("Error: Argument {} is missing a value\n", arg);
            return EXIT_FAILURE;
        }
        options[arg] = arguments[i + 1];
    }

    /** Keep signed coordinates, including an explicit plus sign, and reject partial conversions. */
    const auto parse_coordinate = [&options](const std::string& option)
    {
        const auto&   text = options.at(option);
        std::size_t   parsed{};
        const int32_t value = std::stoi(text, &parsed);
        if (parsed != text.size())
        {
            throw std::invalid_argument{fmt::format("{} requires a decimal integer", option)};
        }
        return value;
    };

    const auto& folder_name = options.at("--folder_name");
    const auto  nw_x        = parse_coordinate("--NW_x");
    const auto  nw_y        = parse_coordinate("--NW_y");
    const auto  se_x        = parse_coordinate("--SE_x");
    const auto  se_y        = parse_coordinate("--SE_y");
    const auto& charges_str = options.at("--positive_charges");

    generate_random_layout_params::positive_charges charges{};
    if (charges_str == "ALLOWED")
    {
        charges = generate_random_layout_params::positive_charges::ALLOWED;
    }
    else if (charges_str == "MAY_OCCUR")
    {
        charges = generate_random_layout_params::positive_charges::MAY_OCCUR;
    }
    else if (charges_str == "FORBIDDEN")
    {
        charges = generate_random_layout_params::positive_charges::FORBIDDEN;
    }
    else
    {
        std::cerr << "Error: --positive_charges requires ALLOWED, FORBIDDEN or MAY_OCCUR.\n";
        return EXIT_FAILURE;
    }

    /** Parse one unsigned count without accepting a minus sign or trailing characters. */
    const auto parse_count = [&options](const std::string& option)
    {
        const auto& text = options.at(option);
        const auto* end  = std::to_address(text.end());
        uint64_t    value{};
        const auto  result = std::from_chars(text.data(), end, value);
        if (result.ec != std::errc{} || result.ptr != end)
        {
            throw std::invalid_argument{fmt::format("{} requires an unsigned decimal integer", option)};
        }
        return value;
    };

    const auto lower_limit       = parse_count("--lower");
    const auto upper_limit       = parse_count("--upper");
    const auto number_of_layouts = parse_count("--num_layouts");
    const auto step              = parse_count("--step");
    if (lower_limit > upper_limit || step == 0 || number_of_layouts == 0)
    {
        std::cerr << "Error: Require --lower <= --upper and positive --step and --num_layouts.\n";
        return EXIT_FAILURE;
    }

    // print the parsed values
    std::cout << fmt::format("Folder name: {}\n", folder_name);
    std::cout << fmt::format("NW: {} | {}\n", nw_x, nw_y);
    std::cout << fmt::format("SE: {} | {}\n", se_x, se_y);
    std::cout << fmt::format("positive_charges: {}\n", charges_str);
    std::cout << fmt::format("lower_limit: {}\n", lower_limit);
    std::cout << fmt::format("upper_limit: {}\n", upper_limit);
    std::cout << fmt::format("number_of_layouts: {}\n", number_of_layouts);
    std::cout << fmt::format("step: {}\n", step);

    // generates random SiDB layouts as .sqd file
    try
    {
        std::filesystem::path folder_path(EXPERIMENTS_PATH);

        folder_path /= folder_name;

        if (std::filesystem::exists(folder_path))
        {
            std::cout << fmt::format("Folder * {} * exists!\n", folder_path.string());
        }
        else
        {
            if (std::filesystem::create_directory(folder_path))
            {
                std::cout << fmt::format("Folder {} created successfully\n", folder_name);
            }
            else
            {
                std::cout << "Failed to create folder\n";
            }
        }

        for (uint64_t number_of_placed_sidbs = lower_limit; number_of_placed_sidbs <= upper_limit;
             number_of_placed_sidbs += step)
        {
            const std::filesystem::path dir_path =
                folder_path.string() + "number_sidbs_" + std::to_string(number_of_placed_sidbs);
            const std::filesystem::path dir_path_sqd =
                folder_path.string() + "number_sidbs_" + std::to_string(number_of_placed_sidbs) + "/sqd";
            const std::filesystem::path dir_path_loc =
                folder_path.string() + "number_sidbs_" + std::to_string(number_of_placed_sidbs) + "/loc";
            try
            {
                if (!std::filesystem::exists(dir_path))
                {
                    std::filesystem::create_directory(dir_path);
                    std::cout << "Folder created.\n";
                    std::filesystem::create_directory(dir_path_sqd);
                    std::filesystem::create_directory(dir_path_loc);
                }
                else
                {
                    std::cout << "Folder already exists.\n";
                }

                const generate_random_layout_params params{
                    .coordinate_pair                    = {site_at_row(nw_x, nw_y), site_at_row(se_x, se_y)},
                    .number_of_sidbs                    = number_of_placed_sidbs,
                    .positive_sidbs                     = charges,
                    .sim_params                         = simulation_parameters{3, -0.32},
                    .maximal_attempts                   = static_cast<uint64_t>(10E6),
                    .number_of_unique_generated_layouts = number_of_layouts};
                const auto unique_lyts = generate_multiple_random_layouts(params);

                if (unique_lyts.has_value())
                {
                    for (auto i = 0u; i < unique_lyts.value().size(); i++)
                    {
                        write_sqd_layout(unique_lyts.value()[i],
                                         fmt::format("{}/layout_{}.sqd", dir_path_sqd.string(), i));
                    }
                }
            }
            catch (const std::filesystem::filesystem_error& ex)
            {
                // exception is handled
                std::cerr << fmt::format("Filesystem error: {}\n", ex.what());
            }

            // Check the remaining range before incrementing to avoid unsigned wraparound.
            if (step > upper_limit - number_of_placed_sidbs)
            {
                break;
            }
        }
    }
    catch (const std::filesystem::filesystem_error& ex)
    {
        // exception occurred, handle it here
        std::cerr << fmt::format("Filesystem error: {}\n", ex.what());
    }

    return EXIT_SUCCESS;
}
catch (const std::exception& exception)
{
    static_cast<void>(std::fputs("[e] Experiment failed: ", stderr));
    static_cast<void>(std::fputs(exception.what(), stderr));
    static_cast<void>(std::fputc('\n', stderr));
    return EXIT_FAILURE;
}
