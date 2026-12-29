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
 * @brief A* shortest-path search between two layout coordinates, plus its distance functor.
 * @author Marcel Walter (marcelwa)
 * @author Simon Hofmann (simon1hofmann)
 */

#pragma once

#include "fiction/layouts/cartesian_layout.hpp"
#include "fiction/layouts/gate_layout.hpp"
#include "fiction/layouts/layout_base.hpp"
#include "fiction/layouts/obstructions.hpp"
#include "fiction/physical_design/path_finding/cost.hpp"
#include "fiction/physical_design/path_finding/distance.hpp"
#include "fiction/physical_design/routing_utils.hpp"

#include <phmap.h>

#include <algorithm>
#include <cassert>
#include <concepts>
#include <cstdint>
#include <functional>
#include <limits>
#include <queue>
#include <stdexcept>
#include <type_traits>
#include <vector>

namespace fiction::physical_design::path_finding
{

/**
 * Parameters for the A* algorithm.
 */
struct a_star_params
{
    /**
     * Allow paths to cross over obstructed tiles if they are occupied by wire segments.
     */
    bool crossings = false;
};

namespace detail
{
/**
 * @brief Selects a consistent heuristic for unit-cost steps in the layout geometry.
 * @tparam Lyt Coordinate or gate-level layout type.
 */
template <typename Lyt>
using default_distance_functor = std::conditional_t<std::derived_from<Lyt, layouts::cartesian_layout>,
                                                    manhattan_distance_functor, chebyshev_distance_functor>;

/**
 * @brief Implements A* search.
 * @tparam Lyt Layout type.
 * @tparam Dist Distance value type.
 * @tparam Cost Step cost value type.
 */
template <typename Lyt, typename Dist, typename Cost>
class a_star_impl
{
  public:
    /**
     * @brief Initializes the A* search.
     * @param lyt Layout to search.
     * @param obj Routing endpoints.
     * @param dist_fn Distance heuristic.
     * @param cost_fn Step cost.
     * @param p Search parameters.
     * @param extra Additional routing obstructions.
     */
    a_star_impl(const Lyt& lyt, const routing_objective obj, const distance_functor<Dist>& dist_fn,
                const cost_functor<Cost>& cost_fn, const a_star_params p, const layouts::obstructions& extra) :
            layout{lyt},
            search_obstructions{extra},
            objective{obj},
            distance{dist_fn},
            cost{cost_fn},
            params{p}
    {
        search_nodes.try_emplace(objective.source);
        open_list.push(coordinate_f{objective.source, 0, 0});
    }

    /**
     * Determine the shortest path in a layout that starts at `objective.source` and leads to `objective.target`.
     *
     * @return The shortest path in `layout` from `objective.source` to `objective.target`.
     */
    [[nodiscard]] layout_coordinate_path run()
    {
        if (!layout.contains_coordinate(objective.source) || !layout.contains_coordinate(objective.target))
        {
            throw std::invalid_argument("Routing endpoints must lie within the layout extent");
        }

        while (!open_list.empty())  // until the open list is empty
        {
            // get coordinate with lowest f-value
            const auto current = get_lowest_f_coord();

            // if coord is the target, a path has been found
            if (current == objective.target)
            {
                return reconstruct_path();
            }
            // Superseded queue entries must not expand a processed coordinate again.
            auto& node = search_nodes.at(current);
            if (node.closed)
            {
                continue;
            }

            node.closed = true;
            expand(current, node.g);
        }

        return {};  // open list is empty, no path has been found
    }

  private:
    /**
     * The layout in which the shortest path between `source` and `target` is to be found.
     */
    const Lyt& layout;
    /** @brief Additional constraints owned by the caller. */
    const layouts::obstructions& search_obstructions;
    /**
     * The source-target coordinate pair.
     */
    const routing_objective objective;
    /**
     * The distance functor that implements the heuristic estimation function.
     */
    const distance_functor<Dist>& distance;
    /**
     * The cost functor that implements the cost function.
     */
    const cost_functor<Cost>& cost;
    /**
     * Routing parameters.
     */
    const a_star_params params;

    /** @brief Common type of individual heuristic and step values. */
    using value_type = std::common_type_t<Dist, Cost>;
    /** @brief Widen narrow integers before summing step costs and estimating total costs. */
    using g_f_type =
        std::conditional_t<std::integral<value_type> && sizeof(value_type) < sizeof(uint64_t),
                           std::conditional_t<std::signed_integral<value_type>, int64_t, uint64_t>, value_type>;
    /**
     * Stores a coordinate and its search priorities.
     */
    struct coordinate_f
    {
        /**
         * Coordinate.
         */
        fiction::layouts::layout_base::coordinate
            coord;  // cannot be const because operator= is required by std::priority_queue
        /**
         * f-value of the coordinate.
         */
        g_f_type f;
        /** @brief Estimated cost remaining to the target. */
        g_f_type h;

        /**
         * Orders by total estimated cost, then by remaining estimated cost.
         *
         * @param other Other coordinate_f to compare with.
         * @return `true` if this entry has lower priority than `other`.
         */
        bool operator>(const coordinate_f& other) const
        {
            return f > other.f || (!(other.f > f) && h > other.h);
        }
    };

    /**
     * Priority queue for coordinates sorted by increasing f-values.
     */
    using a_star_priority_queue = std::priority_queue<coordinate_f, std::vector<coordinate_f>, std::greater<>>;
    /**
     * Queued improvements sorted by f-value. Superseded entries are skipped after their coordinate is processed.
     */
    a_star_priority_queue open_list{};
    /** @brief Search state of a discovered coordinate. */
    struct search_node
    {
        /** @brief Cost of the best path from the source. */
        g_f_type g{0};
        /** @brief Previous coordinate on that path. */
        fiction::layouts::layout_base::coordinate predecessor{};
        /** @brief Whether the search has expanded this coordinate. */
        bool closed{};
    };
    /** @brief Best path and expansion state for each discovered coordinate. */
    phmap::flat_hash_map<fiction::layouts::layout_base::coordinate, search_node> search_nodes{};
    /**
     * Fetches and pops the coordinate with the lowest f-value from the open list priority queue.
     *
     * @return Coordinate with the lowest f-value from the open list.
     */
    fiction::layouts::layout_base::coordinate get_lowest_f_coord()
    {
        const auto current = open_list.top().coord;
        open_list.pop();

        return current;
    }
    /**
     * Expands the frontier of coordinates to visit next in the direction of the heuristic cost function.
     *
     * @param current Coordinate that is currently examined.
     * @param current_g Cost of the best path to the coordinate.
     */
    void expand(const fiction::layouts::layout_base::coordinate& current, const g_f_type current_g)
    {
        const auto explore_successor = [this, &current, &current_g](const auto& adjacent)
        {
            const auto next = physical_design::detail::routing_successor(layout, current, adjacent, objective.target,
                                                                         params.crossings, search_obstructions);
            if (!next.has_value())
            {
                return;  // skip the obstructed step and keep looping
            }

            const auto successor = *next;

            const auto [entry, inserted] = search_nodes.try_emplace(successor);
            auto& node                   = entry->second;
            if (node.closed)
            {
                return;
            }

            const g_f_type tentative_g = current_g + cost(current, successor);

            if (!inserted && tentative_g >= node.g)
            {
                return;  // skip the coordinate if it does not offer improvement
            }

            node.predecessor = current;
            node.g           = tentative_g;

            /** @brief Heuristic estimate used to prioritize equal total costs. */
            const auto h = static_cast<g_f_type>(distance(successor, objective.target));
            /** @brief Total estimated cost through the successor. */
            const auto f = tentative_g + h;

            open_list.push({successor, f, h});
        };

        if constexpr (requires { requires std::same_as<typename Lyt::object_id, fiction::layouts::layout_object_id>; })
        {
            // recurse for all outgoing clock zones
            layout.foreach_outgoing_clocked_zone(current, explore_successor);
        }
        else
        {
            // recurse for all adjacent coordinates
            layout.foreach_adjacent_coordinate(current, explore_successor);
        }
    }
    /**
     * Reconstructs the path by following each coordinate's predecessor.
     *
     * @return The shortest path connecting source and target.
     */
    [[nodiscard]] layout_coordinate_path reconstruct_path() const
    {
        /** @brief Coordinates on the path. */
        layout_coordinate_path path{};

        // iterate backwards over the found connections and add them to the path
        for (auto current = objective.target; current != objective.source;
             current      = search_nodes.at(current).predecessor)
        {
            path.push_back(current);
        }
        // finally, add the source coordinate
        path.push_back(objective.source);
        // and reverse the path to bring it in proper order
        std::ranges::reverse(path);

        return path;
    }
};
}  // namespace detail

/**
 * The A* path finding algorithm for shortest loop-less paths between a given source and target coordinate in a layout.
 * This function automatically detects whether the given layout implements a clocking interface (see
 * `gate_layout`) and respects the underlying information flow imposed by `layout`'s clocking scheme.
 *
 * A* is an extension of Dijkstra's algorithm for shortest paths but offers better average complexity. It uses a
 * heuristic distance function that estimates the remaining costs towards the target in every step. The heuristic must
 * be consistent with the step costs: `h(u) <= cost(u, v) + h(v)` for every traversable step, with `h(target) = 0`.
 * Step costs must be nonnegative. Accumulated costs and their sums with heuristic estimates must fit in the
 * common type of `Dist` and `Cost`, widened to at least 64 bits for integers.
 *
 * Manhattan and Euclidean distance satisfy the consistency condition for unit-cost Cartesian
 * steps. The default uses Manhattan distance for Cartesian layouts and Chebyshev distance for shifted Cartesian and
 * hexagonal layouts, whose unit-cost steps can change both planar coordinates. See `distance_functor` for
 * implementations.
 *
 * When estimated total costs tie, the queue prefers the lower remaining estimate. On an unclocked Cartesian layout
 * with no obstructions, unit costs, and the default heuristic, it examines a number of steps proportional to the
 * shortest path length.
 *
 * The search combines the layout's obstructions with `obstructions`. Gate-level layouts also block occupied
 * tiles and existing signal connections. The source and target may be blocked, but every directed connection
 * along the path must be free, including the final step.
 *
 * With crossings enabled, the search can pass over a crossable wire on a free crossing layer. It can also
 * reach a target on the crossing layer directly above a blocked tile, even if the tile holds no wire.
 *
 * In certain cases it might be desirable to determine regular coordinate paths even if the layout implements a clocking
 * interface. This can be achieved by static-casting the layout to a coordinate layout when calling this function:
 * @code{.cpp}
 * fiction::layouts::cartesian_gate_layout layout = ...;
 * auto shortest_path = a_star(static_cast<cartesian_layout>(layout), {source, target});
 * @endcode
 *
 * A* was introduced in \"A Formal Basis for the Heuristic Determination of Minimum Cost Paths\" by Peter E. Hart, Nils
 * J. Nilsson, and Bertram Raphael in IEEE Transactions on Systems Science and Cybernetics 1968, Volume 4, Issue 2.
 *
 * This implementation is based on the pseudocode from https://en.wikipedia.org/wiki/A_star_search_algorithm.
 *
 * @tparam Lyt Type of the layout to perform path finding on.
 * @tparam Dist Distance value type to be used in the heuristic estimation function.
 * @tparam Cost Cost value type to be used when determining moving cost between coordinates.
 * @param layout The layout in which the shortest path between a source and target coordinate is to be found.
 * @param objective Source-target coordinate pair.
 * @param dist_fn A distance functor that implements the desired heuristic estimation function.
 * @param cost_fn A cost functor that implements the desired cost function.
 * @param params Parameters.
 * @param obstructions Additional coordinate and connection constraints; the search does not modify them.
 * @return The shortest loop-less path in `layout` from `objective.source` to `objective.target`.
 * @throws std::invalid_argument If either endpoint lies outside the layout extent.
 */
template <typename Lyt, typename Dist = uint64_t, typename Cost = uint8_t>
    requires std::derived_from<Lyt, fiction::layouts::layout_base>
[[nodiscard]] layout_coordinate_path
a_star(const Lyt& layout, const routing_objective& objective,
       const distance_functor<Dist>& dist_fn = detail::default_distance_functor<Lyt>{},
       const cost_functor<Cost>& cost_fn = unit_cost_functor<uint8_t>(), const a_star_params& params = {},
       const layouts::obstructions& obstructions = {})
{
    return detail::a_star_impl<Lyt, Dist, Cost>{layout, objective, dist_fn, cost_fn, params, obstructions}.run();
}
/**
 * A distance function that does not approximate but compute the actual minimum path length on the given layout via A*
 * traversal. Naturally, this function cannot be evaluated in \f$\mathcal{O}(1)\f$, but has the polynomial complexity
 * of A*.
 *
 * If no path between `source` and `target` exists in `layout`, the returned distance is
 * 18,446,744,073,709,551,615 (2^64 - 1) (`std::numeric_limits<uint64_t>::max()` in C++).
 *
 * @tparam Lyt Coordinate layout type.
 * @param layout The layout in which the distance between `source` and `target` is to be determined.
 * @param source Source coordinate.
 * @param target Target coordinate.
 * @param obstructions Additional constraints; caller and layout obstructions remain unchanged.
 * @return Minimum path length between `source` and `target` in `layout`.
 * @throws std::invalid_argument If source or target lies outside the layout extent.
 */
template <typename Lyt>
    requires std::derived_from<Lyt, fiction::layouts::layout_base>
[[nodiscard]] uint64_t a_star_distance(const Lyt& layout, const fiction::layouts::layout_base::coordinate& source,
                                       const fiction::layouts::layout_base::coordinate& target,
                                       const layouts::obstructions&                     obstructions = {})
{
    const auto path_length = a_star(layout, {source, target}, detail::default_distance_functor<Lyt>{},
                                    unit_cost_functor<>(), {}, obstructions)
                                 .size();

    if (path_length == 0ul)
    {
        return std::numeric_limits<uint64_t>::max();
    }

    return static_cast<uint64_t>(path_length - 1);
}
/**
 * A pre-defined distance functor that uses the A* distance.
 * Calling this functor throws std::invalid_argument if source or target lies outside the layout extent.
 *
 * @tparam Lyt Coordinate layout type.
 */
template <typename Lyt>
class a_star_distance_functor : public distance_functor<uint64_t>
{
  public:
    /**
     * @brief Borrows a layout for distance evaluations.
     * @param lyt Layout that outlives this functor.
     */
    explicit a_star_distance_functor(const Lyt& lyt) :
            distance_functor<uint64_t>(
                [&lyt](const layouts::layout_base::coordinate& source, const layouts::layout_base::coordinate& target)
                { return a_star_distance<Lyt>(lyt, source, target); })
    {}
};

}  // namespace fiction::physical_design::path_finding
