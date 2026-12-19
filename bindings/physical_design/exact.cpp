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
 * @brief Python bindings for `fiction/physical_design/exact.hpp`.
 * @author Marcel Walter (marcelwa)
 * @author Simon Hofmann (simon1hofmann)
 */

#include <nanobind/nanobind.h>

#if (FICTION_Z3_SOLVER)

#include "pyfiction/types.hpp"  // NOLINT(misc-include-cleaner): preserves coordinate and extent tuple signatures.

#include <fiction/layouts/gate_layout.hpp>
#include <fiction/physical_design/exact.hpp>
#include <fiction/types.hpp>

#include <sstream>
#include <type_traits>

#include <nanobind/stl/array.h>          // NOLINT(misc-include-cleaner)
#include <nanobind/stl/chrono.h>         // NOLINT(misc-include-cleaner)
#include <nanobind/stl/function.h>       // NOLINT(misc-include-cleaner)
#include <nanobind/stl/optional.h>       // NOLINT(misc-include-cleaner)
#include <nanobind/stl/pair.h>           // NOLINT(misc-include-cleaner)
#include <nanobind/stl/set.h>            // NOLINT(misc-include-cleaner)
#include <nanobind/stl/shared_ptr.h>     // NOLINT(misc-include-cleaner)
#include <nanobind/stl/string.h>         // NOLINT(misc-include-cleaner)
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

/** @brief Native options constructed for each Python call. */
using exact_physical_design_options = fiction::physical_design::exact_physical_design_params;

namespace detail
{
/** @brief Python documentation shared by the `exact` layout overloads. */
constexpr auto EXACT_HELP = R"doc(Place and route a network with the Z3 solver.

This function is available in builds with Z3 support. The area and both
axis bounds apply together. Constraint generation and layout extraction
can run past the time limit.

Args:
    network: Technology network to implement.
    layout_type: Cartesian (default), shifted Cartesian, or hexagonal
        gate layout class.
    statistics: Optional ``exact_stats`` object to update.
    scheme: Clocking scheme name. Defaults to ``"2DDWave"``.
    layout_arrangement: Row or column arrangement required for shifted
        Cartesian and hexagonal layouts. Cartesian layouts ignore it.
    upper_bound_area: Maximum number of tiles in the layout.
    upper_bound_x: Maximum width in tiles.
    upper_bound_y: Maximum height in tiles.
    fixed_size: Only search layouts of area
        ``min(upper_bound_area, upper_bound_x * upper_bound_y)``.
    num_threads: Number of workers exploring aspect ratios. Using more
        than one worker is experimental.
    synchronization_elements: Allow extra clock delays to balance paths.
    crossings: Allow wires to cross on separate layers.
    border_io: Place primary inputs and outputs on the boundary.
    straight_inverters: Require wires to run straight through inverters.
    desynchronize: Allow unequal path lengths at gate inputs.
    minimize_wires: Minimize the number of wire tiles.
    minimize_crossings: Minimize the number of crossing tiles.
    timeout: Budget in milliseconds shared by search, feasibility checks,
        and optimization. Defaults to 4,294,967 milliseconds.
        Zero expires immediately.
    technology_specifics: Additional technology constraints, disabled by default.
    on_progress: Optional callable receiving ``(task, completed, total)``
        for aspect ratios examined.
    on_worker_progress: Optional callable receiving
        ``(worker, count, description, completed, total, active)``.
        Worker IDs start at zero. A total of zero means the amount
        of work is unknown. The callback must not raise exceptions.

Returns:
    A gate layout of the selected type, or None if the search finds no
    solution within the bounds or the solver is inconclusive.

Raises:
    TypeError: If ``layout_type`` is not a supported gate layout class.
    ValueError: If a required ``layout_arrangement`` is missing.
    RuntimeError: If the clocking scheme is unsupported.
    networks.high_degree_fanin_exception: If a node has more nonconstant inputs than the
        topology or clocking scheme supports.)doc";

/**
 * @brief Bind exact physical design for a registered output layout class.
 * @tparam Lyt Layout representation.
 * @param m Physical design module.
 * @param signature Python signature including the selected return type.
 */
template <typename Lyt>
void register_exact(nb::module_& m, const char* signature)
{
    /** @brief Compute exact physical design for the selected layout representation. */
    const auto design =
        [](const fiction::networks::named_technology_network& network, const nb::handle layout_type,
           fiction::physical_design::exact_physical_design_stats*                   statistics,
           const decltype(exact_physical_design_options{}.scheme)&                  scheme,
           const decltype(exact_physical_design_options{}.layout_arrangement)       layout_arrangement,
           const decltype(exact_physical_design_options{}.upper_bound_area)         upper_bound_area,
           const decltype(exact_physical_design_options{}.upper_bound_x)            upper_bound_x,
           const decltype(exact_physical_design_options{}.upper_bound_y)            upper_bound_y,
           const decltype(exact_physical_design_options{}.fixed_size)               fixed_size,
           const decltype(exact_physical_design_options{}.num_threads)              num_threads,
           const decltype(exact_physical_design_options{}.synchronization_elements) synchronization_elements,
           const decltype(exact_physical_design_options{}.crossings)                crossings,
           const decltype(exact_physical_design_options{}.border_io)                border_io,
           const decltype(exact_physical_design_options{}.straight_inverters)       straight_inverters,
           const decltype(exact_physical_design_options{}.desynchronize)            desynchronize,
           const decltype(exact_physical_design_options{}.minimize_wires)           minimize_wires,
           const decltype(exact_physical_design_options{}.minimize_crossings)       minimize_crossings,
           const decltype(exact_physical_design_options{}.timeout)                  timeout,
           const decltype(exact_physical_design_options{}.technology_specifics)     technology_specifics,
           const decltype(exact_physical_design_options{}.on_progress)&             on_progress,
           const decltype(exact_physical_design_options{}.on_worker_progress)&      on_worker_progress)
    {
        // Python type comparison requires the GIL; release it only for native design below.
        if (!layout_type.is(nb::type<Lyt>()))
        {
            throw nb::next_overload();
        }
        const exact_physical_design_options parameters{.scheme                   = scheme,
                                                       .layout_arrangement       = layout_arrangement,
                                                       .upper_bound_area         = upper_bound_area,
                                                       .upper_bound_x            = upper_bound_x,
                                                       .upper_bound_y            = upper_bound_y,
                                                       .fixed_size               = fixed_size,
                                                       .num_threads              = num_threads,
                                                       .crossings                = crossings,
                                                       .border_io                = border_io,
                                                       .synchronization_elements = synchronization_elements,
                                                       .straight_inverters       = straight_inverters,
                                                       .desynchronize            = desynchronize,
                                                       .minimize_wires           = minimize_wires,
                                                       .minimize_crossings       = minimize_crossings,
                                                       .timeout                  = timeout,
                                                       .technology_specifics     = technology_specifics,
                                                       .on_progress              = on_progress,
                                                       .on_worker_progress       = on_worker_progress};
        const nb::gil_scoped_release        release{};
        return fiction::physical_design::exact<typename Lyt::coordinate_layout>(network, parameters, statistics);
    };
    if constexpr (std::is_same_v<Lyt, fiction::layouts::cartesian_gate_layout>)
    {
        m.def("exact", design, nb::arg("network"), nb::kw_only(), nb::arg("layout_type") = nb::type<Lyt>(),
              nb::arg("statistics") = nullptr, nb::arg("scheme") = exact_physical_design_options{}.scheme,
              nb::arg("layout_arrangement")       = exact_physical_design_options{}.layout_arrangement,
              nb::arg("upper_bound_area")         = exact_physical_design_options{}.upper_bound_area,
              nb::arg("upper_bound_x")            = exact_physical_design_options{}.upper_bound_x,
              nb::arg("upper_bound_y")            = exact_physical_design_options{}.upper_bound_y,
              nb::arg("fixed_size")               = exact_physical_design_options{}.fixed_size,
              nb::arg("num_threads")              = exact_physical_design_options{}.num_threads,
              nb::arg("synchronization_elements") = exact_physical_design_options{}.synchronization_elements,
              nb::arg("crossings")                = exact_physical_design_options{}.crossings,
              nb::arg("border_io")                = exact_physical_design_options{}.border_io,
              nb::arg("straight_inverters")       = exact_physical_design_options{}.straight_inverters,
              nb::arg("desynchronize")            = exact_physical_design_options{}.desynchronize,
              nb::arg("minimize_wires")           = exact_physical_design_options{}.minimize_wires,
              nb::arg("minimize_crossings")       = exact_physical_design_options{}.minimize_crossings,
              nb::arg("timeout")                  = exact_physical_design_options{}.timeout,
              nb::arg("technology_specifics")     = exact_physical_design_options{}.technology_specifics,
              nb::arg("on_progress").none() = nb::none(), nb::arg("on_worker_progress").none() = nb::none(),
              nb::sig(signature), EXACT_HELP);
    }
    else
    {
        m.def("exact", design, nb::arg("network"), nb::kw_only(), nb::arg("layout_type"),
              nb::arg("statistics") = nullptr, nb::arg("scheme") = exact_physical_design_options{}.scheme,
              nb::arg("layout_arrangement")       = exact_physical_design_options{}.layout_arrangement,
              nb::arg("upper_bound_area")         = exact_physical_design_options{}.upper_bound_area,
              nb::arg("upper_bound_x")            = exact_physical_design_options{}.upper_bound_x,
              nb::arg("upper_bound_y")            = exact_physical_design_options{}.upper_bound_y,
              nb::arg("fixed_size")               = exact_physical_design_options{}.fixed_size,
              nb::arg("num_threads")              = exact_physical_design_options{}.num_threads,
              nb::arg("synchronization_elements") = exact_physical_design_options{}.synchronization_elements,
              nb::arg("crossings")                = exact_physical_design_options{}.crossings,
              nb::arg("border_io")                = exact_physical_design_options{}.border_io,
              nb::arg("straight_inverters")       = exact_physical_design_options{}.straight_inverters,
              nb::arg("desynchronize")            = exact_physical_design_options{}.desynchronize,
              nb::arg("minimize_wires")           = exact_physical_design_options{}.minimize_wires,
              nb::arg("minimize_crossings")       = exact_physical_design_options{}.minimize_crossings,
              nb::arg("timeout")                  = exact_physical_design_options{}.timeout,
              nb::arg("technology_specifics")     = exact_physical_design_options{}.technology_specifics,
              nb::arg("on_progress").none() = nb::none(), nb::arg("on_worker_progress").none() = nb::none(),
              nb::sig(signature), EXACT_HELP);
    }
}
}  // namespace detail

/**
 * @brief Binds exact helpers.
 * @param m Python module.
 */
void register_exact(nb::module_& m)
{
    nb::enum_<fiction::physical_design::technology_constraints>(
        m, "technology_constraints", R"doc(Technology-specific placement and routing constraints for ``exact``.)doc")
        .value("NONE", fiction::physical_design::technology_constraints::NONE,
               R"doc(Apply no additional technology constraints.)doc")
        .value("TOPOLINANO", fiction::physical_design::technology_constraints::TOPOLINANO,
               R"doc(Enforce the ToPoliNano gate library constraints.)doc");

    // Keep the GIL for statistics construction, field access, and bounded report formatting.
    nb::class_<fiction::physical_design::exact_physical_design_stats>(
        m, "exact_stats", R"doc(Solver and layout statistics from ``exact``.)doc")
        .def(nb::init<>(), R"doc(Create an empty statistics object to pass as ``statistics``.)doc")
        .def(
            "__repr__",
            [](const fiction::physical_design::exact_physical_design_stats& stats)
            {
                std::stringstream stream{};
                stats.report(stream);
                return stream.str();
            },
            R"doc(Return a text report of the collected statistics.)doc")
        .def_ro("time_total", &fiction::physical_design::exact_physical_design_stats::time_total,
                R"doc(Elapsed time as a ``datetime.timedelta``.)doc")
        .def_ro("x_size", &fiction::physical_design::exact_physical_design_stats::x_size,
                R"doc(Width of the resulting layout in tiles.)doc")
        .def_ro("y_size", &fiction::physical_design::exact_physical_design_stats::y_size,
                R"doc(Height of the resulting layout in tiles.)doc")
        .def_ro("num_gates", &fiction::physical_design::exact_physical_design_stats::num_gates,
                R"doc(Number of logic gates, excluding primary inputs and outputs.)doc")
        .def_ro("num_wires", &fiction::physical_design::exact_physical_design_stats::num_wires,
                R"doc(Number of wire segments, excluding primary inputs and outputs.)doc")
        .def_ro("num_crossings", &fiction::physical_design::exact_physical_design_stats::num_crossings,
                R"doc(Number of wires crossing occupied ground-layer tiles.)doc")
        .def_ro("num_aspect_ratios", &fiction::physical_design::exact_physical_design_stats::num_aspect_ratios,
                R"doc(Number of candidate aspect ratios examined by the solver.)doc");

    detail::register_exact<fiction::layouts::cartesian_gate_layout>(
        m,
        "def exact(network: mnt.pyfiction.networks.technology_network, *, layout_type: "
        "type[mnt.pyfiction.layouts.cartesian_gate_layout] = mnt.pyfiction.layouts.cartesian_gate_layout, statistics: "
        "exact_stats | None = None, scheme: str = ..., layout_arrangement: mnt.pyfiction.layouts.arrangement | None = "
        "..., upper_bound_area: int = ..., upper_bound_x: int = ..., upper_bound_y: int = ..., fixed_size: bool = ..., "
        "num_threads: int = ..., synchronization_elements: bool = ..., crossings: bool = ..., border_io: bool = ..., "
        "straight_inverters: bool = ..., desynchronize: bool = ..., minimize_wires: bool = ..., minimize_crossings: "
        "bool = ..., timeout: int = ..., technology_specifics: technology_constraints = ..., on_progress: "
        "Callable[[str, int, int], None] | None = ..., on_worker_progress: Callable[[int, int, str, int, int, bool], "
        "None] | None = ...) -> mnt.pyfiction.layouts.cartesian_gate_layout | None");
    detail::register_exact<fiction::layouts::shifted_cartesian_gate_layout>(
        m, "def exact(network: mnt.pyfiction.networks.technology_network, *, layout_type: "
           "type[mnt.pyfiction.layouts.shifted_cartesian_gate_layout], statistics: exact_stats | None = None, scheme: "
           "str = ..., layout_arrangement: mnt.pyfiction.layouts.arrangement | None = ..., upper_bound_area: int = "
           "..., upper_bound_x: int = ..., upper_bound_y: int = ..., fixed_size: bool = ..., num_threads: int = ..., "
           "synchronization_elements: bool = ..., crossings: bool = ..., border_io: bool = ..., straight_inverters: "
           "bool = ..., desynchronize: bool = ..., minimize_wires: bool = ..., minimize_crossings: bool = ..., "
           "timeout: int = ..., technology_specifics: technology_constraints = ..., on_progress: Callable[[str, int, "
           "int], None] | None = ..., on_worker_progress: Callable[[int, int, str, int, int, bool], None] | None = "
           "...) -> mnt.pyfiction.layouts.shifted_cartesian_gate_layout | None");
    detail::register_exact<fiction::layouts::hexagonal_gate_layout>(
        m, "def exact(network: mnt.pyfiction.networks.technology_network, *, layout_type: "
           "type[mnt.pyfiction.layouts.hexagonal_gate_layout], statistics: exact_stats | None = None, scheme: str = "
           "..., layout_arrangement: mnt.pyfiction.layouts.arrangement | None = ..., upper_bound_area: int = ..., "
           "upper_bound_x: int = ..., upper_bound_y: int = ..., fixed_size: bool = ..., num_threads: int = ..., "
           "synchronization_elements: bool = ..., crossings: bool = ..., border_io: bool = ..., straight_inverters: "
           "bool = ..., desynchronize: bool = ..., minimize_wires: bool = ..., minimize_crossings: bool = ..., "
           "timeout: int = ..., technology_specifics: technology_constraints = ..., on_progress: Callable[[str, int, "
           "int], None] | None = ..., on_worker_progress: Callable[[int, int, str, int, int, bool], None] | None = "
           "...) -> mnt.pyfiction.layouts.hexagonal_gate_layout | None");
    // Keep the GIL while rejecting an unsupported Python layout type.
    m.def(
        "exact",
        [](const fiction::networks::named_technology_network&, const nb::handle,
           fiction::physical_design::exact_physical_design_stats*,
           const decltype(exact_physical_design_options{}.scheme)&,
           const decltype(exact_physical_design_options{}.layout_arrangement),
           const decltype(exact_physical_design_options{}.upper_bound_area),
           const decltype(exact_physical_design_options{}.upper_bound_x),
           const decltype(exact_physical_design_options{}.upper_bound_y),
           const decltype(exact_physical_design_options{}.fixed_size),
           const decltype(exact_physical_design_options{}.num_threads),
           const decltype(exact_physical_design_options{}.synchronization_elements),
           const decltype(exact_physical_design_options{}.crossings),
           const decltype(exact_physical_design_options{}.border_io),
           const decltype(exact_physical_design_options{}.straight_inverters),
           const decltype(exact_physical_design_options{}.desynchronize),
           const decltype(exact_physical_design_options{}.minimize_wires),
           const decltype(exact_physical_design_options{}.minimize_crossings),
           const decltype(exact_physical_design_options{}.timeout),
           const decltype(exact_physical_design_options{}.technology_specifics),
           const decltype(exact_physical_design_options{}.on_progress)&,
           const decltype(exact_physical_design_options{}.on_worker_progress)&) -> nb::object
        { throw nb::type_error("layout_type must be a supported registered gate layout class"); },
        nb::arg("network"), nb::kw_only(), nb::arg("layout_type"), nb::arg("statistics") = nullptr,
        nb::arg("scheme")                   = exact_physical_design_options{}.scheme,
        nb::arg("layout_arrangement")       = exact_physical_design_options{}.layout_arrangement,
        nb::arg("upper_bound_area")         = exact_physical_design_options{}.upper_bound_area,
        nb::arg("upper_bound_x")            = exact_physical_design_options{}.upper_bound_x,
        nb::arg("upper_bound_y")            = exact_physical_design_options{}.upper_bound_y,
        nb::arg("fixed_size")               = exact_physical_design_options{}.fixed_size,
        nb::arg("num_threads")              = exact_physical_design_options{}.num_threads,
        nb::arg("synchronization_elements") = exact_physical_design_options{}.synchronization_elements,
        nb::arg("crossings")                = exact_physical_design_options{}.crossings,
        nb::arg("border_io")                = exact_physical_design_options{}.border_io,
        nb::arg("straight_inverters")       = exact_physical_design_options{}.straight_inverters,
        nb::arg("desynchronize")            = exact_physical_design_options{}.desynchronize,
        nb::arg("minimize_wires")           = exact_physical_design_options{}.minimize_wires,
        nb::arg("minimize_crossings")       = exact_physical_design_options{}.minimize_crossings,
        nb::arg("timeout")                  = exact_physical_design_options{}.timeout,
        nb::arg("technology_specifics")     = exact_physical_design_options{}.technology_specifics,
        nb::arg("on_progress").none() = nb::none(), nb::arg("on_worker_progress").none() = nb::none(),
        nb::sig(
            "def exact(network: mnt.pyfiction.networks.technology_network, *, layout_type: "
            "type[mnt.pyfiction.layouts.cartesian_gate_layout | mnt.pyfiction.layouts.shifted_cartesian_gate_layout | "
            "mnt.pyfiction.layouts.hexagonal_gate_layout], statistics: exact_stats | None = None, scheme: str = ..., "
            "layout_arrangement: mnt.pyfiction.layouts.arrangement | None = ..., upper_bound_area: int = ..., "
            "upper_bound_x: int = ..., upper_bound_y: int = ..., fixed_size: bool = ..., num_threads: int = ..., "
            "synchronization_elements: bool = ..., crossings: bool = ..., border_io: bool = ..., straight_inverters: "
            "bool = ..., desynchronize: bool = ..., minimize_wires: bool = ..., minimize_crossings: bool = ..., "
            "timeout: int = ..., technology_specifics: technology_constraints = ..., on_progress: Callable[[str, int, "
            "int], None] | None = ..., on_worker_progress: Callable[[int, int, str, int, int, bool], None] | None = "
            "...) -> mnt.pyfiction.layouts.cartesian_gate_layout | mnt.pyfiction.layouts.shifted_cartesian_gate_layout "
            "| mnt.pyfiction.layouts.hexagonal_gate_layout | None"),
        detail::EXACT_HELP);
}

}  // namespace pyfiction

#else  // FICTION_Z3_SOLVER

/**
 * @brief Namespace alias for nanobind.
 */
namespace nb = nanobind;

namespace pyfiction
{

/**
 * @brief Disable SMT-based exact physical design.
 * @param m Python module.
 */
void register_exact([[maybe_unused]] nb::module_& m) {}

}  // namespace pyfiction

#endif  // FICTION_Z3_SOLVER
