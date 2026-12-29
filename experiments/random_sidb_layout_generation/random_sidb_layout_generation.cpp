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

#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <exception>
#include <filesystem>
#include <iostream>
#include <span>
#include <string>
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
 * @return Returns 0 if all batches are complete, or EXIT_FAILURE on error or incomplete generation. When the
 * attempt limit prevents a full batch, the generator keeps the available layouts and continues the sweep.
 *
 * Command-line Options:
 *   --folder_name <name>       Writes each batch under <name>/number_sidbs_<count>/sqd and prepares a sibling loc
 *                              folder for simulation. Relative names start in the experiments directory. The default
 *                              is random_sidb_layouts/. A trailing separator is optional.
 *   --NW_x <value>             Sets the x coordinate of the north-west cell corner in SiQAD coordinates.
 *   --NW_y <value>             Sets the y coordinate of the north-west cell corner in SiQAD coordinates.
 *   --SE_x <value>             Sets the x coordinate of the south-east cell corner in SiQAD coordinates.
 *   --SE_y <value>             Sets the y coordinate of the south-east cell corner in SiQAD coordinates.
 *   --positive_charges <type>  Specifies whether positively charged SiDBs are allowed ("ALLOWED") or forbidden
 * ("FORBIDDEN") for default physical parameters.
 *   --lower <value>            Sets the number of SiDBs for the first bunch of layouts.
 *   --upper <value>            Sets the number of SiDBs for the last bunch of layouts.
 *   --num_layouts <value>      Sets the number of layouts to generate for each SiDB count.
 *   --step <value>             Sets the step size for incrementing the SiDB count from lower to upper limit.
 *
 * Example Usage:
 *   To generate layouts with default options and save them in a folder named "random_sidb_layouts/":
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

    // Parse command-line arguments
    for (std::size_t i = 1; i < arguments.size(); ++i)
    {
        const std::string arg{arguments[i]};
        if (options.contains(arg))
        {
            if (i + 1 < arguments.size())
            {
                options[arg] = arguments[i + 1];
                ++i;  // Skip the next argument
            }
            else
            {
                std::cerr << fmt::format("Error: Argument {} is missing a value\n", arg);
                return EXIT_FAILURE;
            }
        }
    }

    // specifies the name of the folder to store generated layouts
    const std::string folder_name = options["--folder_name"];
    // sets the x coordinate of the north-west cell corner in SiQAD coordinates
    const int32_t nw_x = std::stoi(options["--NW_x"]);
    // sets the y-coordinate of the north-west cell corner in SiQAD coordinates
    const int32_t nw_y = std::stoi(options["--NW_y"]);
    // sets the x-coordinate of the south-east cell corner in SiQAD coordinates
    const int32_t se_x = std::stoi(options["--SE_x"]);
    // sets the y-coordinate of the south-east cell corner in SiQAD coordinates
    const int32_t se_y = std::stoi(options["--SE_y"]);
    // specifies whether positively charged SiDBs are allowed ("ALLOWED") or forbidden ("FORBIDDEN")
    const std::string charges_str = options["--positive_charges"];

    // specifies whether positively charged SiDBs are allowed ("ALLOWED"), forbidden ("FORBIDDEN") or can occur
    // ("MAY_OCCUR")
    generate_random_layout_params::positive_charges charges{};
    if (charges_str == "ALLOWED")
    {
        charges = generate_random_layout_params::positive_charges::ALLOWED;
    }
    else if (charges_str == "MAY_OCCUR")
    {
        charges = generate_random_layout_params::positive_charges::MAY_OCCUR;
    }
    else
    {
        charges = generate_random_layout_params::positive_charges::FORBIDDEN;
    }

    // sets the number of SiDBs for the first bunch of layouts
    const uint64_t lower_limit = std::stoull(options["--lower"]);
    // sets the number of SiDBs for the last bunch of layouts
    const uint64_t upper_limit = std::stoull(options["--upper"]);
    // sets the number of layouts to generate for each SiDB count
    const uint64_t number_of_layouts = std::stoull(options["--num_layouts"]);
    // sets the step size for incrementing the SiDB count from lower to upper limit
    const uint64_t step = std::stoull(options["--step"]);

    // print the parsed values
    std::cout << fmt::format("Folder name: {}\n", folder_name);
    std::cout << fmt::format("NW: {} | {}\n", nw_x, nw_y);
    std::cout << fmt::format("SE: {} | {}\n", se_x, se_y);
    std::cout << fmt::format("positive_charges: {}\n", charges_str);
    std::cout << fmt::format("lower_limit: {}\n", lower_limit);
    std::cout << fmt::format("upper_limit: {}\n", upper_limit);
    std::cout << fmt::format("number_of_layouts: {}\n", number_of_layouts);
    std::cout << fmt::format("step: {}\n", step);

    /** @brief Whether any batch fell short of the requested number of unique layouts. */
    bool incomplete = false;
    try
    {
        std::filesystem::path folder_path(EXPERIMENTS_PATH);

        folder_path /= folder_name;

        if (std::filesystem::create_directories(folder_path))
        {
            std::cout << fmt::format("Folder {} created successfully\n", folder_name);
        }
        else
        {
            std::cout << fmt::format("Folder * {} * exists!\n", folder_path.string());
        }

        for (uint64_t number_of_placed_sidbs = lower_limit; number_of_placed_sidbs <= upper_limit;
             number_of_placed_sidbs += step)
        {
            const auto dir_path     = folder_path / fmt::format("number_sidbs_{}", number_of_placed_sidbs);
            const auto dir_path_sqd = dir_path / "sqd";
            try
            {
                if (std::filesystem::create_directory(dir_path))
                {
                    std::cout << "Folder created.\n";
                }
                else
                {
                    std::cout << "Folder already exists.\n";
                }
                std::filesystem::create_directory(dir_path_sqd);
                std::filesystem::create_directory(dir_path / "loc");

                const generate_random_layout_params params{
                    .coordinate_pair                    = {site_at_row(nw_x, nw_y), site_at_row(se_x, se_y)},
                    .number_of_sidbs                    = number_of_placed_sidbs,
                    .positive_sidbs                     = charges,
                    .sim_params                         = simulation_parameters{3, -0.32},
                    .maximal_attempts                   = static_cast<uint64_t>(10E6),
                    .number_of_unique_generated_layouts = number_of_layouts};
                const auto unique_lyts = generate_multiple_random_layouts(params);

                /** @brief Number of distinct layouts available after the attempt limit. */
                const auto generated = unique_lyts ? unique_lyts->size() : 0;
                if (generated < number_of_layouts)
                {
                    incomplete = true;
                    std::cerr << fmt::format("Generated {} of {} requested layouts with {} SiDBs.\n", generated,
                                             number_of_layouts, number_of_placed_sidbs);
                }

                if (unique_lyts.has_value())
                {
                    for (uint64_t i = 0; i < generated; ++i)
                    {
                        write_sqd_layout(unique_lyts.value()[i],
                                         (dir_path_sqd / fmt::format("layout_{}.sqd", i)).string());
                    }
                }
            }
            catch (const std::filesystem::filesystem_error& ex)
            {
                std::cerr << fmt::format("Filesystem error: {}\n", ex.what());
                return EXIT_FAILURE;
            }
        }
    }
    catch (const std::filesystem::filesystem_error& ex)
    {
        std::cerr << fmt::format("Filesystem error: {}\n", ex.what());
        return EXIT_FAILURE;
    }

    return incomplete ? EXIT_FAILURE : EXIT_SUCCESS;
}
catch (const std::exception& exception)
{
    static_cast<void>(std::fputs("[e] Experiment failed: ", stderr));
    static_cast<void>(std::fputs(exception.what(), stderr));
    static_cast<void>(std::fputc('\n', stderr));
    return EXIT_FAILURE;
}
