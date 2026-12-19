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
 * @brief Python bindings for `fiction/technology/sidb/simulation/engine.hpp`.
 * @author Marcel Walter (marcelwa)
 * @author Jan Drewniok (Drewniok)
 * @author Willem Lambooy (wlambooy)
 */

#include <fiction/technology/sidb/simulation/engine.hpp>

#include <string_view>

#include <nanobind/nanobind.h>
#include <nanobind/stl/optional.h>     // NOLINT(misc-include-cleaner)
#include <nanobind/stl/string_view.h>  // NOLINT(misc-include-cleaner)

/**
 * @brief Namespace alias for nanobind.
 */
namespace nb = nanobind;

namespace pyfiction
{

namespace detail
{

/**
 * @brief Binds sidb simulation engine name helpers.
 * @param m Python module.
 * @tparam EngineType Engine enumeration type.
 */
template <typename EngineType>
void register_sidb_simulation_engine_name_impl(nb::module_& m)
{
    m.def(
        "sidb_simulation_engine_name",
        [](const EngineType& engine) -> std::string_view { return fiction::sidb::simulation::engine_name(engine); },
        nb::arg("engine"), R"doc(Look up the display name of a simulation engine.

Args:
    engine: A member of any SiDB simulation engine enum.

Returns:
    The engine name as a string.)doc");
}

}  // namespace detail

/**
 * @brief Binds engine helpers.
 * @param m Python module.
 */
void register_engine(nb::module_& m)
{
    // Keep the GIL for engine-name lookups; releasing it costs more than the lookup.
    nb::enum_<fiction::sidb::simulation::engine>(m, "sidb_simulation_engine",
                                                 R"doc(Available SiDB simulation algorithms.)doc")
        .value(
            "EXGS", fiction::sidb::simulation::engine::EXGS,
            R"doc(Search all charge configurations exactly. Runtime grows exponentially with the number of SiDBs.)doc")
        .value("QUICKSIM", fiction::sidb::simulation::engine::QUICKSIM,
               R"doc(Estimate ground states in polynomial time with the QuickSim heuristic.)doc")
        .value("QUICKEXACT", fiction::sidb::simulation::engine::QUICKEXACT,
               R"doc(Find all physically valid distributions with QuickExact.

Pruning reduces the search space compared with EXGS, but the worst-case
runtime remains exponential.)doc")
#if (FICTION_ALGLIB_ENABLED)
        .value("CLUSTERCOMPLETE", fiction::sidb::simulation::engine::CLUSTERCOMPLETE,
               R"doc(Find all physically valid distributions with ClusterComplete.

Hierarchical pruning reduces the search space for both two and three
charge states. Worst-case runtime remains exponential.)doc")
#endif  // FICTION_ALGLIB_ENABLED

        ;

    nb::enum_<fiction::sidb::simulation::exact_engine>(
        m, "exact_sidb_simulation_engine", R"doc(SiDB simulation algorithms that perform an exact search.)doc")
        .value(
            "EXGS", fiction::sidb::simulation::exact_engine::EXGS,
            R"doc(Search all charge configurations exactly. Runtime grows exponentially with the number of SiDBs.)doc")
        .value("QUICKEXACT", fiction::sidb::simulation::exact_engine::QUICKEXACT,
               R"doc(Find all physically valid distributions with QuickExact.

Pruning reduces the search space compared with EXGS, but the worst-case
runtime remains exponential.)doc")
#if (FICTION_ALGLIB_ENABLED)
        .value("CLUSTERCOMPLETE", fiction::sidb::simulation::exact_engine::CLUSTERCOMPLETE,
               R"doc(Find all physically valid distributions with ClusterComplete.

Hierarchical pruning reduces the search space for both two and three
charge states. Worst-case runtime remains exponential.)doc")
#endif  // FICTION_ALGLIB_ENABLED

        ;

    nb::enum_<fiction::sidb::simulation::heuristic_engine>(
        m, "heuristic_sidb_simulation_engine", R"doc(SiDB simulation algorithms that use a heuristic search.)doc")
        .value("QUICKSIM", fiction::sidb::simulation::heuristic_engine::QUICKSIM,
               R"doc(Estimate ground states in polynomial time with the QuickSim heuristic.)doc")

        ;

    detail::register_sidb_simulation_engine_name_impl<fiction::sidb::simulation::engine>(m);
    detail::register_sidb_simulation_engine_name_impl<fiction::sidb::simulation::exact_engine>(m);
    detail::register_sidb_simulation_engine_name_impl<fiction::sidb::simulation::heuristic_engine>(m);
}

}  // namespace pyfiction
