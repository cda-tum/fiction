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
 * @brief Python bindings for `fiction/technology/sidb/simulation/result.hpp`.
 * @author Marcel Walter (marcelwa)
 * @author Jan Drewniok (Drewniok)
 */

#include <fiction/technology/sidb/simulation/result.hpp>

#include <fmt/format.h>

#include <any>
#include <cstdint>
#include <exception>
#include <stdexcept>
#include <string>
#include <unordered_map>

#include <nanobind/nanobind.h>
// These headers register nanobind type casters without exposing directly referenced symbols.
#include <nanobind/stl/chrono.h>         // NOLINT(misc-include-cleaner)
#include <nanobind/stl/string.h>         // NOLINT(misc-include-cleaner)
#include <nanobind/stl/unordered_map.h>  // NOLINT(misc-include-cleaner)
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
 * Converts a supported simulation parameter to a Python value.
 *
 * @param value C++ simulation parameter.
 * @return The Python value.
 * @throws std::runtime_error if the stored type is unsupported or conversion fails.
 */
inline nb::object convert_any_to_py(const std::any& value)
{
    try
    {
        if (value.type() == typeid(int))
        {
            return nb::int_(std::any_cast<int>(value));
        }
        if (value.type() == typeid(double))
        {
            return nb::float_(std::any_cast<double>(value));
        }
        if (value.type() == typeid(bool))
        {
            return nb::bool_(std::any_cast<bool>(value));
        }
        if (value.type() == typeid(std::string))
        {
            return nb::str(std::any_cast<std::string>(value).c_str());
        }
        if (value.type() == typeid(uint64_t))
        {
            return nb::int_(std::any_cast<uint64_t>(value));
        }
    }
    catch (const std::bad_any_cast& e)
    {
        throw std::runtime_error(std::string("Error casting std::any: ") + e.what());
    }

    throw std::runtime_error(std::string("Unsupported type in std::any: ") + value.type().name());
}

/**
 * Converts named simulation parameters to a Python dictionary.
 *
 * @param map Named C++ simulation parameters.
 * @return Python dictionary.
 * @throws std::runtime_error if a parameter cannot be converted.
 */
inline nb::dict convert_map_to_py(const std::unordered_map<std::string, std::any>& map)
{
    // Keep the GIL: dictionary insertion and value conversion call the Python API.
    nb::dict result;

    for (const auto& [key, value] : map)
    {
        try
        {
            result[key.c_str()] = convert_any_to_py(value);
        }
        catch (const std::exception& e)
        {
            throw std::runtime_error(fmt::format("Error converting key: {}", e.what()));
        }
    }

    return result;
}

}  // namespace detail

/**
 * @brief Registers SiDB simulation results.
 *
 * @param m Python module.
 */
void register_result(nb::module_& m)
{
    // Keep the GIL for result properties; additional_simulation_parameters creates Python objects.
    using fiction::sidb::simulation::result;

    nb::class_<result>(m, "sidb_simulation_result",
                       R"doc(Charge distributions, physical parameters, and timing for one SiDB simulation.

Each distribution holds one charge state per SiDB in the layout's raster
order and the electrostatic energy in eV.)doc")
        .def(nb::init<>(), R"doc(Create an empty result with default physical parameters.)doc")
        .def_rw("algorithm_name", &result::algorithm_name,
                R"doc(Name of the simulation algorithm, initially an empty string.)doc")
        .def_rw("simulation_runtime", &result::simulation_runtime,
                R"doc(Elapsed simulation time as a datetime.timedelta, initially zero seconds.

Call simulation_runtime.total_seconds() to read the duration in seconds.)doc")
        .def_rw("layout", &result::lyt, R"doc(Shared layout, initially an empty Si(100)-2x1 layout.)doc")
        .def_rw("charge_distributions", &result::charge_distributions,
                R"doc(List of physically valid charge distributions found by the simulation, initially empty.)doc")
        .def_rw("simulation_parameters", &result::sim_params,
                R"doc(Physical parameters for the layout, initialized with the simulation defaults.)doc")
        .def_prop_ro(
            "additional_simulation_parameters",
            [](const result& self) { return detail::convert_map_to_py(self.additional_simulation_parameters); },
            nb::sig("def additional_simulation_parameters(self) -> dict[str, int | float | bool | str]"),
            R"doc(Dictionary of algorithm-specific settings keyed by parameter name.

Each access returns a new dictionary with int, float, bool, or str values.

Raises:
    RuntimeError: If a setting cannot be converted to a supported Python type.)doc")
        .def("charge_state", &result::charge_state, nb::arg("distribution"), nb::arg("site"),
             R"doc(Look up the charge state at a lattice site.

Args:
    distribution: Zero-based index in charge_distributions.
    site: Lattice site to inspect.

Returns:
    The site's charge state, or sidb_charge_state.NONE if it holds no SiDB.

Raises:
    IndexError: If distribution is at least the number of charge distributions.)doc")
        .def("groundstates", &result::groundstates, nb::call_guard<nb::gil_scoped_release>(),
             R"doc(Collect the distinct lowest-energy charge distributions.

Include all configurations less than 1e-6 eV above the minimum energy.
Different configurations at the same energy count as separate ground states.

Returns:
    A list containing each ground state once, or an empty list for an empty result.)doc")

        ;
}

}  // namespace pyfiction
