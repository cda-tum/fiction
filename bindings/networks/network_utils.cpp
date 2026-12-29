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
 * @brief Python bindings for `fiction/networks/network_utils.hpp`.
 * @author Marcel Walter (marcelwa)
 */

#include <fiction/networks/network_utils.hpp>
#include <fiction/synthesis/network_conversion.hpp>
#include <fiction/types.hpp>

#include <mockturtle/generators/random_network.hpp>

#include <cstdint>
#include <stdexcept>
#include <string>
#include <type_traits>

#include <nanobind/nanobind.h>
#include <nanobind/stl/array.h>     // NOLINT(misc-include-cleaner)
#include <nanobind/stl/function.h>  // NOLINT(misc-include-cleaner)
#include <nanobind/stl/optional.h>  // NOLINT(misc-include-cleaner)
#include <nanobind/stl/pair.h>      // NOLINT(misc-include-cleaner)
#include <nanobind/stl/set.h>       // NOLINT(misc-include-cleaner)
#include <nanobind/stl/vector.h>    // NOLINT(misc-include-cleaner)

/**
 * @brief Namespace alias for nanobind.
 */
namespace nb = nanobind;

namespace pyfiction
{

namespace detail
{

/** @brief Python help for the random_network overloads. */
inline constexpr auto RANDOM_NETWORK_HELP = R"doc(Generate a seeded random network.

Args:
    inputs: Number of primary inputs, at least two.
    gates: Requested number of gates, at least one.
    seed: Integer seed for the generator.
    network_type: Pass the desired network class by keyword. Omitting it
        selects ``technology_network``.

Returns:
    A network of the selected type named after the seed.

Raises:
    ValueError: There are fewer than two inputs or no gates.
    TypeError: The requested network class is unsupported.)doc";

/**
 * @brief Bind random generation for the selected registered network class.
 * @tparam Ntk Network representation.
 * @param m Networks module.
 * @param signature Python signature including the selected return type.
 */
template <typename Ntk>
void register_random_network(nb::module_& m, const char* signature)
{
    /** @brief Generate the selected registered network representation. */
    const auto generate =
        [](const uint32_t inputs, const uint32_t gates, const uint64_t seed, const nb::handle network_type)
    {
        // Keep the GIL for Python type dispatch, then release it for native generation.
        if (!network_type.is(nb::type<Ntk>()))
        {
            throw nb::next_overload();
        }
        if (inputs < 2u || gates == 0u)
        {
            throw std::invalid_argument("random generation requires at least two inputs and one gate");
        }
        const nb::gil_scoped_release                           release{};
        const mockturtle::random_network_generator_params_size params{.seed      = seed,
                                                                      .num_pis   = inputs,
                                                                      .num_gates = gates};
        auto                                                   generator = [&params]()
        {
            if constexpr (std::is_same_v<Ntk, fiction::networks::named_aig_network>)
            {
                return mockturtle::random_aig_generator(params);
            }
            else if constexpr (std::is_same_v<Ntk, fiction::networks::named_xag_network>)
            {
                return mockturtle::random_xag_generator(params);
            }
            else if constexpr (std::is_same_v<Ntk, fiction::networks::named_mig_network>)
            {
                return mockturtle::random_mig_generator(params);
            }
            else
            {
                return mockturtle::mixed_random_mig_generator(params);
            }
        }();
        auto network = fiction::synthesis::convert_network<Ntk>(generator.generate());
        network.set_network_name(std::to_string(seed));
        return network;
    };
    if constexpr (std::is_same_v<Ntk, fiction::networks::named_technology_network>)
    {
        m.def("random_network", generate, nb::arg("inputs"), nb::arg("gates"), nb::arg("seed"), nb::kw_only(),
              nb::arg("network_type") = nb::type<Ntk>(), nb::sig(signature), RANDOM_NETWORK_HELP);
    }
    else
    {
        m.def("random_network", generate, nb::arg("inputs"), nb::arg("gates"), nb::arg("seed"), nb::kw_only(),
              nb::arg("network_type"), nb::sig(signature), RANDOM_NETWORK_HELP);
    }
}

}  // namespace detail

/**
 * @brief Binds `network_utils`.
 * @param m Python module.
 */
void register_network_utils(nb::module_& m)
{
    // NOLINTBEGIN(bugprone-throw-keyword-missing,bugprone-unused-raii): registers the exception
    // translator with the module; it is not meant to be thrown here
    nb::exception<fiction::networks::high_degree_fanin_exception>(
        m, "high_degree_fanin_exception",
        PyExc_ValueError);  // NOLINT(misc-include-cleaner): included through nanobind.h
    // NOLINTEND(bugprone-throw-keyword-missing,bugprone-unused-raii)

    m.attr("high_degree_fanin_exception").attr("__doc__") =
        R"doc(A node has more nonconstant inputs than the algorithm supports.)doc";

    m.def("has_high_degree_fanin_nodes",
          &fiction::networks::has_high_degree_fanin_nodes<fiction::networks::named_technology_network>, nb::arg("ntk"),
          nb::arg("threshold") = 2, R"doc(Check the number of nonconstant inputs to each node.

Args:
    ntk: Technology network to inspect.
    threshold: Maximum allowed fanin per node. Defaults to two.

Returns:
    True if any node exceeds the threshold.)doc",
          nb::call_guard<nb::gil_scoped_release>());
    detail::register_random_network<fiction::networks::named_technology_network>(
        m, "def random_network(inputs: int, gates: int, seed: int, *, network_type: "
           "type[mnt.pyfiction.networks.technology_network] = mnt.pyfiction.networks.technology_network) -> "
           "mnt.pyfiction.networks.technology_network");
    detail::register_random_network<fiction::networks::named_aig_network>(
        m, "def random_network(inputs: int, gates: int, seed: int, *, network_type: "
           "type[mnt.pyfiction.networks.aig_network]) -> mnt.pyfiction.networks.aig_network");
    detail::register_random_network<fiction::networks::named_xag_network>(
        m, "def random_network(inputs: int, gates: int, seed: int, *, network_type: "
           "type[mnt.pyfiction.networks.xag_network]) -> mnt.pyfiction.networks.xag_network");
    detail::register_random_network<fiction::networks::named_mig_network>(
        m, "def random_network(inputs: int, gates: int, seed: int, *, network_type: "
           "type[mnt.pyfiction.networks.mig_network]) -> mnt.pyfiction.networks.mig_network");
    // Keep the GIL for the Python type-error fallback.
    m.def(
        "random_network", [](const uint32_t, const uint32_t, const uint64_t, const nb::handle) -> nb::object
        { throw nb::type_error("network_type must be a registered network class"); }, nb::arg("inputs"),
        nb::arg("gates"), nb::arg("seed"), nb::kw_only(), nb::arg("network_type"),
        nb::sig("def random_network(inputs: int, gates: int, seed: int, *, network_type: "
                "type[mnt.pyfiction.networks.technology_network | mnt.pyfiction.networks.aig_network | "
                "mnt.pyfiction.networks.xag_network | mnt.pyfiction.networks.mig_network]) -> "
                "mnt.pyfiction.networks.technology_network | mnt.pyfiction.networks.aig_network | "
                "mnt.pyfiction.networks.xag_network | mnt.pyfiction.networks.mig_network"),
        detail::RANDOM_NETWORK_HELP);
}

}  // namespace pyfiction
