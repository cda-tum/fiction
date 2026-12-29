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
 * @brief Open an input file without truncating its filename at a NUL byte.
 */

#pragma once

#include <fstream>
#include <ios>
#include <string>
#include <string_view>

namespace fiction::detail
{

/**
 * Open the complete filename for reading.
 *
 * @param filename Path to the input file.
 * @param mode File open mode. Defaults to text input.
 * @return Open input stream.
 * @throws std::ifstream::failure If the filename contains a NUL byte or the file cannot be opened.
 */
[[nodiscard]] inline std::ifstream open_input_file(const std::string_view   filename,
                                                   const std::ios::openmode mode = std::ios::in)
{
    if (filename.find('\0') != std::string_view::npos)
    {
        throw std::ifstream::failure("could not open file");
    }

    /** @brief The file stream owns the open file until the caller finishes reading. */
    std::ifstream file{std::string{filename}, mode};
    if (!file.is_open())
    {
        throw std::ifstream::failure("could not open file");
    }

    return file;
}

}  // namespace fiction::detail
