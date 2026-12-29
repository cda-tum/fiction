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
 * @brief Python bindings for `fiction/physical_design/orthogonal.hpp`.
 * @author Marcel Walter (marcelwa)
 * @author Simon Hofmann (simon1hofmann)
 */

#include <fiction/layouts/clocking_scheme.hpp>
#include <fiction/layouts/gate_layout.hpp>
#include <fiction/physical_design/orthogonal.hpp>
#include <fiction/types.hpp>

#include <sstream>
#include <type_traits>

#include <nanobind/nanobind.h>
#include <nanobind/stl/array.h>          // NOLINT(misc-include-cleaner)
#include <nanobind/stl/chrono.h>         // NOLINT(misc-include-cleaner)
#include <nanobind/stl/function.h>       // NOLINT(misc-include-cleaner)
#include <nanobind/stl/optional.h>       // NOLINT(misc-include-cleaner)
#include <nanobind/stl/pair.h>           // NOLINT(misc-include-cleaner)
#include <nanobind/stl/shared_ptr.h>     // NOLINT(misc-include-cleaner)
#include <nanobind/stl/string.h>         // NOLINT(misc-include-cleaner)
#include <nanobind/stl/string_view.h>    // NOLINT(misc-include-cleaner)
#include <nanobind/stl/unordered_map.h>  // NOLINT(misc-include-cleaner)
#include <nanobind/stl/vector.h>         // NOLINT(misc-include-cleaner)

/**
 * @brief Namespace alias for nanobind.
 */
namespace nb = nanobind;

namespace pyfiction
{

/** @brief Native options constructed for each Python call. */
using orthogonal_physical_design_options = fiction::physical_design::orthogonal_physical_design_params;

namespace detail
{
/** @brief Python documentation shared by the `orthogonal` layout overloads. */
constexpr auto ORTHOGONAL_HELP = R"doc(Place and route a technology network using orthogonal graph drawing.

Args:
    network: Technology network with at most two nonconstant inputs per node.
    layout_type: Output class, either ``cartesian_gate_layout`` (default)
        or ``hexagonal_gate_layout``.
    statistics: Optional ``orthogonal_stats`` object to update.
    number_of_clock_phases: Use ``num_clks.THREE`` or ``num_clks.FOUR`` (default).
    layout_arrangement: Row or column arrangement for hexagonal layouts.
        Cartesian layouts ignore this option.
    on_progress: Optional callable receiving ``(task, completed, total)``.

Returns:
    A new gate layout of the selected type.

Raises:
    TypeError: If ``layout_type`` is not a supported gate layout class.
    ValueError: If a hexagonal layout has no ``layout_arrangement``.
    networks.high_degree_fanin_exception: If a node has more than two nonconstant inputs.)doc";

/**
 * @brief Bind orthogonal physical design for a registered output layout class.
 * @tparam Lyt Layout representation.
 * @param m Physical design module.
 * @param signature Python signature including the selected return type.
 */
template <typename Lyt>
void register_orthogonal(nb::module_& m, const char* signature)
{
    /** @brief Compute orthogonal physical design for the selected layout representation. */
    const auto design =
        [](const fiction::networks::named_technology_network& network, const nb::handle layout_type,
           fiction::physical_design::orthogonal_physical_design_stats*                 statistics,
           const decltype(orthogonal_physical_design_options{}.number_of_clock_phases) number_of_clock_phases,
           const decltype(orthogonal_physical_design_options{}.layout_arrangement)     layout_arrangement,
           const decltype(orthogonal_physical_design_options{}.on_progress)&           on_progress)
    {
        // Python type comparison requires the GIL; release it only for native design below.
        if (!layout_type.is(nb::type<Lyt>()))
        {
            throw nb::next_overload();
        }
        const orthogonal_physical_design_options parameters{.number_of_clock_phases = number_of_clock_phases,
                                                            .layout_arrangement     = layout_arrangement,
                                                            .on_progress            = on_progress};
        const nb::gil_scoped_release             release{};
        return fiction::physical_design::orthogonal<typename Lyt::coordinate_layout>(network, parameters, statistics);
    };
    if constexpr (std::is_same_v<Lyt, fiction::layouts::cartesian_gate_layout>)
    {
        m.def("orthogonal", design, nb::arg("network"), nb::kw_only(), nb::arg("layout_type") = nb::type<Lyt>(),
              nb::arg("statistics")             = nullptr,
              nb::arg("number_of_clock_phases") = orthogonal_physical_design_options{}.number_of_clock_phases,
              nb::arg("layout_arrangement")     = orthogonal_physical_design_options{}.layout_arrangement,
              nb::arg("on_progress").none()     = nb::none(), nb::sig(signature), ORTHOGONAL_HELP);
    }
    else
    {
        m.def("orthogonal", design, nb::arg("network"), nb::kw_only(), nb::arg("layout_type"),
              nb::arg("statistics")             = nullptr,
              nb::arg("number_of_clock_phases") = orthogonal_physical_design_options{}.number_of_clock_phases,
              nb::arg("layout_arrangement")     = orthogonal_physical_design_options{}.layout_arrangement,
              nb::arg("on_progress").none()     = nb::none(), nb::sig(signature), ORTHOGONAL_HELP);
    }
}
}  // namespace detail

/**
 * @brief Binds orthogonal helpers.
 * @param m Python module.
 */
void register_orthogonal(nb::module_& m)
{
    nb::enum_<fiction::layouts::clocking::num_clks>(m, "num_clks", R"doc(Number of phases in a clock cycle.)doc")
        .value("THREE", fiction::layouts::clocking::num_clks::THREE, R"doc(Use three clock phases.)doc")
        .value("FOUR", fiction::layouts::clocking::num_clks::FOUR, R"doc(Use four clock phases.)doc");

    // Keep the GIL for statistics construction, field access, and bounded report formatting.
    nb::class_<fiction::physical_design::orthogonal_physical_design_stats>(
        m, "orthogonal_stats", R"doc(Placement and routing statistics from ``orthogonal``.)doc")
        .def(nb::init<>(), R"doc(Create an empty statistics object to pass as ``statistics``.)doc")
        .def(
            "__repr__",
            [](const fiction::physical_design::orthogonal_physical_design_stats& stats)
            {
                std::stringstream stream{};
                stats.report(stream);
                return stream.str();
            },
            R"doc(Return a text report of the collected statistics.)doc")
        .def_ro("time_total", &fiction::physical_design::orthogonal_physical_design_stats::time_total,
                R"doc(Elapsed time as a ``datetime.timedelta``.)doc")
        .def_ro("x_size", &fiction::physical_design::orthogonal_physical_design_stats::x_size,
                R"doc(Width of the resulting layout in tiles.)doc")
        .def_ro("y_size", &fiction::physical_design::orthogonal_physical_design_stats::y_size,
                R"doc(Height of the resulting layout in tiles.)doc")
        .def_ro("num_gates", &fiction::physical_design::orthogonal_physical_design_stats::num_gates,
                R"doc(Number of logic gates, excluding primary inputs and outputs.)doc")
        .def_ro("num_wires", &fiction::physical_design::orthogonal_physical_design_stats::num_wires,
                R"doc(Number of wire segments, excluding primary inputs and outputs.)doc")
        .def_ro("num_crossings", &fiction::physical_design::orthogonal_physical_design_stats::num_crossings,
                R"doc(Number of wires crossing occupied ground-layer tiles.)doc");

    detail::register_orthogonal<fiction::layouts::cartesian_gate_layout>(
        m, "def orthogonal(network: mnt.pyfiction.networks.technology_network, *, layout_type: "
           "type[mnt.pyfiction.layouts.cartesian_gate_layout] = mnt.pyfiction.layouts.cartesian_gate_layout, "
           "statistics: orthogonal_stats | None = None, number_of_clock_phases: num_clks = ..., layout_arrangement: "
           "mnt.pyfiction.layouts.arrangement | None = ..., on_progress: Callable[[str, int, int], None] | None = ...) "
           "-> mnt.pyfiction.layouts.cartesian_gate_layout");
    detail::register_orthogonal<fiction::layouts::hexagonal_gate_layout>(
        m,
        "def orthogonal(network: mnt.pyfiction.networks.technology_network, *, layout_type: "
        "type[mnt.pyfiction.layouts.hexagonal_gate_layout], statistics: orthogonal_stats | None = None, "
        "number_of_clock_phases: num_clks = ..., layout_arrangement: mnt.pyfiction.layouts.arrangement | None = ..., "
        "on_progress: Callable[[str, int, int], None] | None = ...) -> mnt.pyfiction.layouts.hexagonal_gate_layout");
    // Keep the GIL while rejecting an unsupported Python layout type.
    m.def(
        "orthogonal",
        [](const fiction::networks::named_technology_network&, const nb::handle,
           fiction::physical_design::orthogonal_physical_design_stats*,
           const decltype(orthogonal_physical_design_options{}.number_of_clock_phases),
           const decltype(orthogonal_physical_design_options{}.layout_arrangement),
           const decltype(orthogonal_physical_design_options{}.on_progress)&) -> nb::object
        { throw nb::type_error("layout_type must be a supported registered gate layout class"); },
        nb::arg("network"), nb::kw_only(), nb::arg("layout_type"), nb::arg("statistics") = nullptr,
        nb::arg("number_of_clock_phases") = orthogonal_physical_design_options{}.number_of_clock_phases,
        nb::arg("layout_arrangement")     = orthogonal_physical_design_options{}.layout_arrangement,
        nb::arg("on_progress").none()     = nb::none(),
        nb::sig(
            "def orthogonal(network: mnt.pyfiction.networks.technology_network, *, layout_type: "
            "type[mnt.pyfiction.layouts.cartesian_gate_layout | mnt.pyfiction.layouts.hexagonal_gate_layout], "
            "statistics: orthogonal_stats | None = None, number_of_clock_phases: num_clks = ..., layout_arrangement: "
            "mnt.pyfiction.layouts.arrangement | None = ..., on_progress: Callable[[str, int, int], None] | None = "
            "...) -> mnt.pyfiction.layouts.cartesian_gate_layout | mnt.pyfiction.layouts.hexagonal_gate_layout"),
        detail::ORTHOGONAL_HELP);
}

}  // namespace pyfiction
