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
 * @brief Python bindings for `fiction/technology/fcn/io/write_qll_layout.hpp`.
 * @author Marcel Walter (marcelwa)
 * @author Benjamin Hien (hibenj)
 */

#include <fiction/technology/fcn/io/write_qll_layout.hpp>
#include <fiction/technology/inml/layout.hpp>
#include <fiction/technology/mol_qca/layout.hpp>
#include <fiction/technology/qca/layout.hpp>
#include <fiction/utils/progress.hpp>

#include <string_view>

#include <nanobind/nanobind.h>
#include <nanobind/stl/array.h>          // NOLINT(misc-include-cleaner)
#include <nanobind/stl/function.h>       // NOLINT(misc-include-cleaner): enables callback conversion
#include <nanobind/stl/pair.h>           // NOLINT(misc-include-cleaner)
#include <nanobind/stl/string_view.h>    // NOLINT(misc-include-cleaner)
#include <nanobind/stl/unordered_map.h>  // NOLINT(misc-include-cleaner)
#include <nanobind/stl/unordered_set.h>  // NOLINT(misc-include-cleaner)
#include <nanobind/stl/vector.h>         // NOLINT(misc-include-cleaner)

/**
 * @brief Namespace alias for nanobind.
 */
namespace nb = nanobind;

namespace pyfiction
{

namespace detail
{

/**
 * @brief Binds write qll layout helpers.
 * @param m Python module.
 * @tparam Lyt Layout type.
 */
template <typename Lyt>
void register_write_qll_layout(nb::module_& m)
{
    m.def("write_qll_layout",
          nb::overload_cast<const Lyt&, const std::string_view&, fiction::utils::progress_callback>(
              &fiction::fcn::io::write_qll_layout<Lyt>),
          nb::arg("layout"), nb::arg("filename"), nb::arg("on_progress").none() = nb::none(),
          R"doc(Write a QLL file for ToPoliNano, MagCAD, or the molQCA simulator SCERPA.

Args:
    layout: QCA, molQCA, or iNML layout to save. For iNML, inputs must be in the
        leftmost occupied column. Counting from that column as zero, outputs
        must be in column ``max(0, layout.width() - 1)``.
    filename: Output path, conventionally ending in .qll.
    on_progress: Optional callback receiving (task, completed, total). None disables progress reports.

Raises:
    ValueError: An iNML pin is on the wrong border or a pin name contains invalid XML 1.0 text.
    RuntimeError: The output file cannot be created, written, closed, or replaced.)doc",
          nb::call_guard<nb::gil_scoped_release>());
}

}  // namespace detail

/**
 * @brief Binds write qll layout helpers.
 * @param m Python module.
 */
void register_write_qll_layout(nb::module_& m)
{
    detail::register_write_qll_layout<fiction::qca::layout>(m);
    detail::register_write_qll_layout<fiction::inml::layout>(m);
    detail::register_write_qll_layout<fiction::mol_qca::layout>(m);
}

}  // namespace pyfiction
