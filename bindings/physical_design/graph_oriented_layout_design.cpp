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
 * @brief Python bindings for `fiction/physical_design/graph_oriented_layout_design.hpp`.
 * @author Simon Hofmann (simon1hofmann)
 * @author Marcel Walter (marcelwa)
 */

#include <fiction/layouts/gate_layout.hpp>
#include <fiction/physical_design/graph_oriented_layout_design.hpp>
#include <fiction/types.hpp>

#include <cstdint>
#include <functional>
#include <sstream>
#include <utility>

#include <nanobind/nanobind.h>
#include <nanobind/stl/array.h>          // NOLINT(misc-include-cleaner)
#include <nanobind/stl/chrono.h>         // NOLINT(misc-include-cleaner)
#include <nanobind/stl/function.h>       // NOLINT(misc-include-cleaner)
#include <nanobind/stl/optional.h>       // NOLINT(misc-include-cleaner)
#include <nanobind/stl/pair.h>           // NOLINT(misc-include-cleaner)
#include <nanobind/stl/set.h>            // NOLINT(misc-include-cleaner)
#include <nanobind/stl/shared_ptr.h>     // NOLINT(misc-include-cleaner)
#include <nanobind/stl/string.h>         // NOLINT(misc-include-cleaner)
#include <nanobind/stl/string_view.h>    // NOLINT(misc-include-cleaner)
#include <nanobind/stl/tuple.h>          // NOLINT(misc-include-cleaner)
#include <nanobind/stl/unordered_map.h>  // NOLINT(misc-include-cleaner)
#include <nanobind/stl/vector.h>         // NOLINT(misc-include-cleaner)

/**
 * @brief Namespace alias for nanobind.
 */
namespace nb = nanobind;

namespace pyfiction
{

/** @brief Native options constructed for each Python call. */
using graph_oriented_layout_design_options = fiction::physical_design::graph_oriented_layout_design_params;

/** @brief Registers graph-oriented layout design. @param m Python module. */
void register_graph_oriented_layout_design(nb::module_& m)
{
    nb::enum_<graph_oriented_layout_design_options::effort_mode>(
        m, "gold_effort_mode", R"doc(How many alternative search graphs GOLD explores.)doc")
        .value("HIGH_EFFICIENCY", graph_oriented_layout_design_options::effort_mode::HIGH_EFFICIENCY,
               R"doc(Explore two search graphs to favor short runtimes.)doc")
        .value("HIGH_EFFORT", graph_oriented_layout_design_options::effort_mode::HIGH_EFFORT,
               R"doc(Explore twelve graphs with different fanout strategies and input placements.)doc")
        .value("HIGHEST_EFFORT", graph_oriented_layout_design_options::effort_mode::HIGHEST_EFFORT,
               R"doc(Explore 48 graphs across cost objectives, or 60 with a custom cost.)doc")
        .value("MAXIMUM_EFFORT", graph_oriented_layout_design_options::effort_mode::MAXIMUM_EFFORT,
               R"doc(Include randomized fanout and node orders for 96 graphs, or 120 with a custom cost.)doc");

    nb::enum_<graph_oriented_layout_design_options::cost_objective>(
        m, "gold_cost_objective", R"doc(Metric that GOLD minimizes when selecting layouts.)doc")
        .value("AREA", graph_oriented_layout_design_options::cost_objective::AREA,
               R"doc(Minimize the area in tiles.)doc")
        .value("WIRES", graph_oriented_layout_design_options::cost_objective::WIRES,
               R"doc(Minimize the number of wire segments.)doc")
        .value("CROSSINGS", graph_oriented_layout_design_options::cost_objective::CROSSINGS,
               R"doc(Minimize the number of wire crossings.)doc")
        .value("ACP", graph_oriented_layout_design_options::cost_objective::ACP,
               R"doc(Minimize ``area * (crossings + 1)``.)doc")
        .value("CUSTOM", graph_oriented_layout_design_options::cost_objective::CUSTOM,
               R"doc(Minimize the value returned by ``custom_cost_objective``.)doc");

    // Keep the GIL for statistics construction, field access, and bounded report formatting.
    nb::class_<fiction::physical_design::graph_oriented_layout_design_stats>(
        m, "graph_oriented_layout_design_stats",
        R"doc(Search time and layout statistics from ``graph_oriented_layout_design``.)doc")
        .def(nb::init<>(), R"doc(Create an empty statistics object to pass as ``statistics``.)doc")
        .def(
            "__repr__",
            [](const fiction::physical_design::graph_oriented_layout_design_stats& stats)
            {
                std::stringstream stream{};
                stats.report(stream);
                return stream.str();
            },
            R"doc(Return a text report of the collected statistics.)doc")
        .def_ro("time_total", &fiction::physical_design::graph_oriented_layout_design_stats::time_total,
                R"doc(Elapsed time as a ``datetime.timedelta``.)doc")
        .def_ro("x_size", &fiction::physical_design::graph_oriented_layout_design_stats::x_size,
                R"doc(Width of the resulting layout in tiles.)doc")
        .def_ro("y_size", &fiction::physical_design::graph_oriented_layout_design_stats::y_size,
                R"doc(Height of the resulting layout in tiles.)doc")
        .def_ro("num_gates", &fiction::physical_design::graph_oriented_layout_design_stats::num_gates,
                R"doc(Number of logic gates, excluding primary inputs and outputs.)doc")
        .def_ro("num_wires", &fiction::physical_design::graph_oriented_layout_design_stats::num_wires,
                R"doc(Number of wire segments, excluding primary inputs and outputs.)doc")
        .def_ro("num_crossings", &fiction::physical_design::graph_oriented_layout_design_stats::num_crossings,
                R"doc(Number of wires crossing occupied ground-layer tiles.)doc");

    m.def(
        "graph_oriented_layout_design",
        [](fiction::networks::named_technology_network&                                     network,
           const decltype(graph_oriented_layout_design_options{}.timeout)                   timeout,
           const decltype(graph_oriented_layout_design_options{}.num_vertex_expansions)     num_vertex_expansions,
           const decltype(graph_oriented_layout_design_options{}.verbose)                   verbose,
           const decltype(graph_oriented_layout_design_options{}.mode)                      mode,
           const decltype(graph_oriented_layout_design_options{}.cost)                      cost,
           const decltype(graph_oriented_layout_design_options{}.return_first)              return_first,
           const decltype(graph_oriented_layout_design_options{}.planar)                    planar,
           const decltype(graph_oriented_layout_design_options{}.enable_multithreading)     enable_multithreading,
           const decltype(graph_oriented_layout_design_options{}.seed)                      seed,
           const decltype(graph_oriented_layout_design_options{}.straight_inverters)        straight_inverters,
           const decltype(graph_oriented_layout_design_options{}.tiles_to_skip_between_pis) tiles_to_skip_between_pis,
           const decltype(graph_oriented_layout_design_options{}
                              .randomize_tiles_to_skip_between_pis)            randomize_tiles_to_skip_between_pis,
           const decltype(graph_oriented_layout_design_options{}.on_progress)& on_progress,
           const decltype(graph_oriented_layout_design_options{}.on_worker_progress)&     on_worker_progress,
           fiction::physical_design::graph_oriented_layout_design_stats*                  statistics,
           const std::function<uint64_t(const fiction::layouts::cartesian_gate_layout&)>& custom_cost_objective)
        {
            graph_oriented_layout_design_options params{.mode                      = mode,
                                                        .num_vertex_expansions     = num_vertex_expansions,
                                                        .return_first              = return_first,
                                                        .timeout                   = timeout,
                                                        .planar                    = planar,
                                                        .cost                      = cost,
                                                        .enable_multithreading     = enable_multithreading,
                                                        .verbose                   = verbose,
                                                        .seed                      = seed,
                                                        .straight_inverters        = straight_inverters,
                                                        .tiles_to_skip_between_pis = tiles_to_skip_between_pis,
                                                        .randomize_tiles_to_skip_between_pis =
                                                            randomize_tiles_to_skip_between_pis,
                                                        .on_progress        = on_progress,
                                                        .on_worker_progress = on_worker_progress};
            const nb::gil_scoped_release         release{};
            return fiction::physical_design::graph_oriented_layout_design(network, std::move(params), statistics,
                                                                          custom_cost_objective);
        },
        nb::arg("network"), nb::kw_only(), nb::arg("timeout") = graph_oriented_layout_design_options{}.timeout,
        nb::arg("num_vertex_expansions")     = graph_oriented_layout_design_options{}.num_vertex_expansions,
        nb::arg("verbose")                   = graph_oriented_layout_design_options{}.verbose,
        nb::arg("mode")                      = graph_oriented_layout_design_options{}.mode,
        nb::arg("cost")                      = graph_oriented_layout_design_options{}.cost,
        nb::arg("return_first")              = graph_oriented_layout_design_options{}.return_first,
        nb::arg("planar")                    = graph_oriented_layout_design_options{}.planar,
        nb::arg("enable_multithreading")     = graph_oriented_layout_design_options{}.enable_multithreading,
        nb::arg("seed")                      = graph_oriented_layout_design_options{}.seed,
        nb::arg("straight_inverters")        = graph_oriented_layout_design_options{}.straight_inverters,
        nb::arg("tiles_to_skip_between_pis") = graph_oriented_layout_design_options{}.tiles_to_skip_between_pis,
        nb::arg("randomize_tiles_to_skip_between_pis") =
            graph_oriented_layout_design_options{}.randomize_tiles_to_skip_between_pis,
        nb::arg("on_progress").none() = nb::none(), nb::arg("on_worker_progress").none() = nb::none(),
        nb::arg("statistics") = nullptr, nb::arg("custom_cost_objective") = nullptr,
        R"doc(Search partial placements and routes with graph-oriented layout design (GOLD).

For reproducible results in the same build, use a fixed seed, sequential
execution, and a deterministic cost function. A timeout or parallel worker
scheduling can affect which candidates are evaluated.

Args:
    network: Technology network to implement.
    timeout: Wall-clock budget in milliseconds. Without an explicit limit,
        ``HIGH_EFFICIENCY`` stops after ten seconds once a solution exists.
    num_vertex_expansions: Number of candidate positions to try per gate.
    verbose: Print search details.
    mode: Search effort. Defaults to ``gold_effort_mode.HIGH_EFFORT``.
    cost: Objective to minimize. Defaults to ``gold_cost_objective.AREA``.
    return_first: Stop after finding the first valid layout.
    planar: Require crossing-free wiring.
    enable_multithreading: Explore search graphs in parallel.
    seed: Random seed for input spacing, fanout substitution, and node
        ordering. None selects a fresh seed.
    straight_inverters: Require wires to run straight through inverters.
    tiles_to_skip_between_pis: Empty tiles to reserve between primary
        inputs, from 0 through ``2**20``.
    randomize_tiles_to_skip_between_pis: Choose the requested spacing
        or one tile less for each input, with a minimum of zero.
    on_progress: Optional callable receiving ``(task, completed, total)``
        for search graph expansions.
    on_worker_progress: Optional callable receiving
        ``(worker, count, description, completed, total, active)``.
        Worker IDs start at zero. A total of zero means the amount
        of work is unknown. The callback must not raise exceptions.
    statistics: Optional ``graph_oriented_layout_design_stats`` object to update.
    custom_cost_objective: Callable taking a Cartesian gate layout and
        returning a nonnegative integer cost. Required for ``CUSTOM`` and
        must be thread-safe when running in parallel.

Returns:
    A Cartesian gate layout, or None if the search finds no solution.
    Parallel search may return a layout that costs more than another
    layout found by a worker.

Raises:
    ValueError: If ``CUSTOM`` has no cost function, input spacing is out
        of range, or a zero-input node is neither a primary input nor a constant output.
    networks.high_degree_fanin_exception: If a node has more than two nonconstant inputs.)doc");
}

}  // namespace pyfiction
