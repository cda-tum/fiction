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
 * @brief Python bindings for `fiction/synthesis/planarization.hpp`.
 * @author Benjamin Hien (hibenj)
 */

#include <fiction/networks/views/mutable_rank_view.hpp>
#include <fiction/synthesis/network_balancing.hpp>
#include <fiction/synthesis/node_duplication_planarization.hpp>
#include <fiction/synthesis/planarization.hpp>
#include <fiction/types.hpp>

#include <mockturtle/algorithms/cleanup.hpp>

#include <sstream>
#include <stdexcept>

#include <nanobind/nanobind.h>
#include <nanobind/stl/chrono.h>       // NOLINT(misc-include-cleaner): converts the runtime of the statistics
#include <nanobind/stl/function.h>     // NOLINT(misc-include-cleaner): enables callback conversion
#include <nanobind/stl/optional.h>     // NOLINT(misc-include-cleaner)
#include <nanobind/stl/pair.h>         // NOLINT(misc-include-cleaner)
#include <nanobind/stl/string.h>       // NOLINT(misc-include-cleaner): converts the statistics report
#include <nanobind/stl/string_view.h>  // NOLINT(misc-include-cleaner): converts callback task names
#include <nanobind/stl/vector.h>       // NOLINT(misc-include-cleaner)

/**
 * @brief Namespace alias for nanobind.
 */
namespace nb = nanobind;

namespace pyfiction
{

/**
 * @brief Binds the planarization pipeline.
 * @param m Python module.
 */
void register_planarization(nb::module_& m)
{
    using params = fiction::synthesis::node_duplication_planarization_params;
    using stats  = fiction::synthesis::planarization_stats;

    // the keyword defaults are those of the pipeline, which differ from the duplication stage's own (strategy)
    const auto defaults = fiction::synthesis::planarization_params{};

    nb::enum_<params::planarization_strategy>(m, "planarization_strategy",
                                              R"doc(How to remove crossings between adjacent levels.)doc")
        .value("DUPLICATION", params::planarization_strategy::DUPLICATION,
               R"doc(Resolve crossings by duplicating nodes.)doc")
        .value("HYBRID", params::planarization_strategy::HYBRID,
               R"doc(Choose between duplication and crossing gates at each level.)doc");

    nb::enum_<params::decision_criterion>(m, "decision_criterion",
                                          R"doc(How the hybrid strategy estimates duplication cost.)doc")
        .value("WEIGHTED_CONE", params::decision_criterion::WEIGHTED_CONE,
               R"doc(Estimate cost from weighted nodes in the input cone.)doc")
        .value("LOOKAHEAD", params::decision_criterion::LOOKAHEAD,
               R"doc(Try a bounded duplication before deciding.)doc");

    nb::enum_<params::output_order>(m, "output_order", R"doc(Order of primary outputs used to start planarization.)doc")
        .value("KEEP_PO_ORDER", params::output_order::KEEP_PO_ORDER, R"doc(Start with the original output order.)doc")
        .value("RANDOM_PO_ORDER", params::output_order::RANDOM_PO_ORDER,
               R"doc(Shuffle the outputs before planarization.)doc");

    nb::class_<stats>(m, "planarization_stats", R"doc(Timing and node counts recorded by planarization.)doc")
        .def(nb::init<>(), R"doc(Create an empty planarization report.)doc")
        .def_ro("time_total", &stats::time_total, R"doc(Elapsed time for all stages as a timedelta.)doc")
        .def_prop_ro(
            "num_duplications", [](const stats& st) { return st.duplication.num_duplications; },
            R"doc(Net increase in node count during duplication.)doc")
        .def_prop_ro(
            "num_crossing_levels", [](const stats& st) { return st.duplication.num_crossing_levels; },
            R"doc(Number of levels left for crossing gates by the hybrid strategy.)doc")
        .def_prop_ro(
            "num_crossings", [](const stats& st) { return st.crossing_gates.num_crossings; },
            R"doc(Number of crossings replaced by gates.)doc")
        .def_ro("num_nodes", &stats::num_nodes, R"doc(Number of nodes in the final network.)doc")
        .def(
            "__repr__",
            [](const stats& st)
            {
                std::ostringstream os{};
                st.report(os);
                return os.str();
            },
            R"doc(Return a summary of the planarization results.)doc");

    m.def(
        "planarization",
        [](const fiction::networks::named_technology_network& network,
           const decltype(params{}.on_progress)& on_progress, const decltype(params{}.strategy) strategy,
           const decltype(params{}.criterion) criterion, const decltype(params{}.crossing_gates.xor_gates) xor_gates,
           const decltype(params{}.max_swaps)                              max_swaps,
           const decltype(params{}.crossing_gates.max_crossings_per_level) max_crossings_per_level,
           const decltype(params{}.duplication_cost.node_weight)           node_weight,
           const decltype(params{}.duplication_cost.buffer_weight)         buffer_weight,
           const decltype(params{}.duplication_cost.depth_growth)          depth_growth,
           const decltype(params{}.lookahead_budget)                       lookahead_budget,
           const decltype(params{}.max_duplications) max_duplications, const decltype(params{}.po_order) po_order,
           const decltype(params{}.seed)&                                           seed,
           const decltype(fiction::synthesis::planarization_params{}.fanout_degree) fanout_degree, stats* statistics)
        {
            const fiction::synthesis::planarization_params ps{
                .on_progress   = on_progress,
                .duplication   = {.strategy         = strategy,
                                  .po_order         = po_order,
                                  .seed             = seed,
                                  .max_swaps        = max_swaps,
                                  .crossing_gates   = {.xor_gates               = xor_gates,
                                                       .max_crossings_per_level = max_crossings_per_level},
                                  .criterion        = criterion,
                                  .duplication_cost = {.node_weight   = node_weight,
                                                       .buffer_weight = buffer_weight,
                                                       .depth_growth  = depth_growth},
                                  .lookahead_budget = lookahead_budget,
                                  .max_duplications = max_duplications},
                .fanout_degree = fanout_degree};

            // gates that no output reaches have no level and cannot be ranked, so they are dropped
            const auto cleaned = mockturtle::cleanup_dangling(network);

            // the pipeline needs a balanced network with unified outputs and ranks; the ranks follow the node order.
            // The result's node order is its rank order, and every input is reported with the index of the original
            // input it stands for, so that virtual inputs can be tied to their real ones.
            if (!fiction::synthesis::is_balanced(cleaned, {.unify_outputs = true, .buffer_constant_outputs = false}))
            {
                throw std::invalid_argument("The network must be balanced with unified outputs; see network_balancing");
            }

            const nb::gil_scoped_release release{};

            const fiction::networks::views::mutable_rank_view ranked{cleaned};

            return fiction::synthesis::flatten_planarization(fiction::synthesis::planarization(ranked, ps, statistics));
        },
        nb::arg("network"), nb::kw_only(), nb::arg("on_progress").none() = nb::none(),
        nb::arg("strategy") = defaults.duplication.strategy, nb::arg("criterion") = defaults.duplication.criterion,
        nb::arg("xor_gates")               = defaults.duplication.crossing_gates.xor_gates,
        nb::arg("max_swaps")               = defaults.duplication.max_swaps,
        nb::arg("max_crossings_per_level") = defaults.duplication.crossing_gates.max_crossings_per_level,
        nb::arg("node_weight")             = defaults.duplication.duplication_cost.node_weight,
        nb::arg("buffer_weight")           = defaults.duplication.duplication_cost.buffer_weight,
        nb::arg("depth_growth")            = defaults.duplication.duplication_cost.depth_growth,
        nb::arg("lookahead_budget")        = defaults.duplication.lookahead_budget,
        nb::arg("max_duplications")        = defaults.duplication.max_duplications,
        nb::arg("po_order") = defaults.duplication.po_order, nb::arg("seed") = defaults.duplication.seed,
        nb::arg("fanout_degree") = defaults.fanout_degree, nb::arg("statistics") = nullptr,
        R"doc(Remove crossings and rebalance a technology network.

Start with a balanced network whose nonconstant outputs have equal depth.
Gates that cannot reach an output are discarded. Duplication can grow
exponentially with network depth. After resolving crossings, the algorithm
inserts fanout buffers and rebalances the network. It checks planarity
and balance. Use ``is_fanout_substituted`` to check the fanout limit.

Args:
    network: Technology network prepared with ``network_balancing`` using
        ``unify_outputs=True`` and ``buffer_constant_outputs=False``.
    on_progress: Optional callback receiving (task, completed, total).
    strategy: Duplicate nodes everywhere or choose per level.
    criterion: Cost estimate to use with the hybrid strategy.
    xor_gates: Use XOR gates for crossings instead of AND, OR, and NOT.
    max_swaps: Maximum adjacent swaps per level in the hybrid strategy.
    max_crossings_per_level: Crossing limit above which duplication is required.
    node_weight: Finite, nonnegative cost per duplicated gate.
    buffer_weight: Finite, nonnegative cost per buffer or inverter in a chain.
    depth_growth: Finite, positive growth factor per level.
    lookahead_budget: Positive node budget for trial duplication.
    max_duplications: Maximum nodes duplicated at once. Zero removes the limit.
    po_order: Initial order of primary outputs.
    seed: Seed for shuffled outputs. None selects a fresh seed.
    fanout_degree: Maximum loads per fanout, at least two.
    statistics: Optional planarization_stats object to populate in place.

Returns:
    A tuple containing the planar network in rank order and a list mapping
    each new input to its original zero-based index. Duplicated inputs
    keep the original name. Drive them together in simulation or pass
    the list as ``input_mapping`` to ``equivalence_checking``.

Raises:
    ValueError: The network lacks balance or unified outputs, a gate has
        only constant inputs, the fanout degree is too small, the budget
        is zero, a weight is negative, depth growth is not positive, or
        a cost parameter is not finite.
    RuntimeError: A duplication or crossing limit is exceeded, or the
        result still has crossings or unequal path lengths.)doc");
}

}  // namespace pyfiction
