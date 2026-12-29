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
 * @brief Entry point of the `mnt.pyfiction.inml` extension module.
 * @author Marcel Walter (marcelwa)
 */

#include "pyfiction/submodule.hpp"

#include <nanobind/nanobind.h>

/**
 * @brief Namespace alias for nanobind.
 */
namespace nb = nanobind;

namespace pyfiction
{

/**
 * @brief Binds inml layout helpers.
 * @param m Python module.
 */
void register_inml_layout(nb::module_& m);

/**
 * @brief Registers the bindings of the `mnt.pyfiction.inml.io` submodule.
 *
 * @param m Python submodule.
 */
void register_inml_io(nb::module_& m);

}  // namespace pyfiction

NB_MODULE(inml, m)
{
    m.doc() = R"doc(In-plane nanomagnet logic (iNML) layouts and magnet types.)doc";

    // Registers the types this module names in signatures and default arguments.
    nb::module_::import_("mnt.pyfiction.layouts");

    pyfiction::register_inml_layout(m);
    auto io = pyfiction::def_submodule(m, "io", R"doc(Export iNML components in QCC format.)doc");
    pyfiction::register_inml_io(io);
}
