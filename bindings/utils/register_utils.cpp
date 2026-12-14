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
 * @brief Entry point of the `mnt.pyfiction.utils` extension module.
 * @author Marcel Walter (marcelwa)
 */

#include <nanobind/nanobind.h>

/**
 * @brief Namespace alias for nanobind.
 */
namespace nb = nanobind;

namespace pyfiction
{

/**
 * @brief Binds version info helpers.
 * @param m Python module.
 */
void register_version_info(nb::module_& m);

}  // namespace pyfiction

NB_MODULE(utils, m)
{
    m.doc() = R"doc(Build version, source repository, and compilation date and time.)doc";

    pyfiction::register_version_info(m);
}
