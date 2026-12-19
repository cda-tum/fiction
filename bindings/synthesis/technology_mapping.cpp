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
 * @brief Python bindings for `fiction/synthesis/technology_mapping.hpp`.
 * @author Marcel Walter (marcelwa)
 * @author Jan Drewniok (Drewniok)
 * @author Simon Hofmann (simon1hofmann)
 */

#include <fiction/synthesis/technology_mapping.hpp>
#include <fiction/types.hpp>

#include <mockturtle/algorithms/emap.hpp>

#include <nanobind/nanobind.h>
#include <nanobind/stl/chrono.h>      // NOLINT(misc-include-cleaner): Required by nanobind return-value conversion.
#include <nanobind/stl/shared_ptr.h>  // NOLINT(misc-include-cleaner)
#include <nanobind/stl/string.h>      // NOLINT(misc-include-cleaner): Required by nanobind return-value conversion.
#include <nanobind/stl/vector.h>      // NOLINT(misc-include-cleaner)

/**
 * @brief Namespace alias for nanobind.
 */
namespace nb = nanobind;

namespace pyfiction
{

namespace detail
{

/**
 * @brief Convert native gate choices to Python mapping keywords.
 * @param params Native gate choices.
 * @return Boolean keyword options accepted by technology_mapping.
 */
inline nb::dict technology_mapping_keywords(const fiction::synthesis::technology_mapping_params& params)
{
    // Keep the GIL while constructing and populating the Python dictionary.
    nb::dict options{};
    options["decay"]   = params.decay;
    options["inv"]     = params.inv;
    options["and2"]    = params.and2;
    options["nand2"]   = params.nand2;
    options["or2"]     = params.or2;
    options["nor2"]    = params.nor2;
    options["xor2"]    = params.xor2;
    options["xnor2"]   = params.xnor2;
    options["lt2"]     = params.lt2;
    options["gt2"]     = params.gt2;
    options["le2"]     = params.le2;
    options["ge2"]     = params.ge2;
    options["and3"]    = params.and3;
    options["xor_and"] = params.xor_and;
    options["or_and"]  = params.or_and;
    options["onehot"]  = params.onehot;
    options["maj3"]    = params.maj3;
    options["gamble"]  = params.gamble;
    options["dot"]     = params.dot;
    options["mux"]     = params.mux;
    options["and_xor"] = params.and_xor;
    return options;
}

/**
 * @brief Binds technology mapping helpers.
 * @param m Python module.
 * @tparam Ntk Network type.
 */
template <typename Ntk>
void register_technology_mapping_impl(nb::module_& m)
{
    m.def(
        "technology_mapping",
        [](const Ntk& network, const decltype(fiction::synthesis::technology_mapping_params{}.decay) decay,
           const decltype(fiction::synthesis::technology_mapping_params{}.inv)     inv,
           const decltype(fiction::synthesis::technology_mapping_params{}.and2)    and2,
           const decltype(fiction::synthesis::technology_mapping_params{}.nand2)   nand2,
           const decltype(fiction::synthesis::technology_mapping_params{}.or2)     or2,
           const decltype(fiction::synthesis::technology_mapping_params{}.nor2)    nor2,
           const decltype(fiction::synthesis::technology_mapping_params{}.xor2)    xor2,
           const decltype(fiction::synthesis::technology_mapping_params{}.xnor2)   xnor2,
           const decltype(fiction::synthesis::technology_mapping_params{}.lt2)     lt2,
           const decltype(fiction::synthesis::technology_mapping_params{}.gt2)     gt2,
           const decltype(fiction::synthesis::technology_mapping_params{}.le2)     le2,
           const decltype(fiction::synthesis::technology_mapping_params{}.ge2)     ge2,
           const decltype(fiction::synthesis::technology_mapping_params{}.and3)    and3,
           const decltype(fiction::synthesis::technology_mapping_params{}.xor_and) xor_and,
           const decltype(fiction::synthesis::technology_mapping_params{}.or_and)  or_and,
           const decltype(fiction::synthesis::technology_mapping_params{}.onehot)  onehot,
           const decltype(fiction::synthesis::technology_mapping_params{}.maj3)    maj3,
           const decltype(fiction::synthesis::technology_mapping_params{}.gamble)  gamble,
           const decltype(fiction::synthesis::technology_mapping_params{}.dot)     dot,
           const decltype(fiction::synthesis::technology_mapping_params{}.mux)     mux,
           const decltype(fiction::synthesis::technology_mapping_params{}.and_xor) and_xor,
           fiction::synthesis::technology_mapping_stats*                           stats)
        {
            const fiction::synthesis::technology_mapping_params params{.decay   = decay,
                                                                       .inv     = inv,
                                                                       .and2    = and2,
                                                                       .nand2   = nand2,
                                                                       .or2     = or2,
                                                                       .nor2    = nor2,
                                                                       .xor2    = xor2,
                                                                       .xnor2   = xnor2,
                                                                       .lt2     = lt2,
                                                                       .gt2     = gt2,
                                                                       .le2     = le2,
                                                                       .ge2     = ge2,
                                                                       .and3    = and3,
                                                                       .xor_and = xor_and,
                                                                       .or_and  = or_and,
                                                                       .onehot  = onehot,
                                                                       .maj3    = maj3,
                                                                       .gamble  = gamble,
                                                                       .dot     = dot,
                                                                       .mux     = mux,
                                                                       .and_xor = and_xor};
            const nb::gil_scoped_release                        release{};
            return fiction::synthesis::technology_mapping<Ntk>(network, params, stats);
        },
        nb::arg("network"), nb::kw_only(), nb::arg("decay") = fiction::synthesis::technology_mapping_params{}.decay,
        nb::arg("inv")     = fiction::synthesis::technology_mapping_params{}.inv,
        nb::arg("and2")    = fiction::synthesis::technology_mapping_params{}.and2,
        nb::arg("nand2")   = fiction::synthesis::technology_mapping_params{}.nand2,
        nb::arg("or2")     = fiction::synthesis::technology_mapping_params{}.or2,
        nb::arg("nor2")    = fiction::synthesis::technology_mapping_params{}.nor2,
        nb::arg("xor2")    = fiction::synthesis::technology_mapping_params{}.xor2,
        nb::arg("xnor2")   = fiction::synthesis::technology_mapping_params{}.xnor2,
        nb::arg("lt2")     = fiction::synthesis::technology_mapping_params{}.lt2,
        nb::arg("gt2")     = fiction::synthesis::technology_mapping_params{}.gt2,
        nb::arg("le2")     = fiction::synthesis::technology_mapping_params{}.le2,
        nb::arg("ge2")     = fiction::synthesis::technology_mapping_params{}.ge2,
        nb::arg("and3")    = fiction::synthesis::technology_mapping_params{}.and3,
        nb::arg("xor_and") = fiction::synthesis::technology_mapping_params{}.xor_and,
        nb::arg("or_and")  = fiction::synthesis::technology_mapping_params{}.or_and,
        nb::arg("onehot")  = fiction::synthesis::technology_mapping_params{}.onehot,
        nb::arg("maj3")    = fiction::synthesis::technology_mapping_params{}.maj3,
        nb::arg("gamble")  = fiction::synthesis::technology_mapping_params{}.gamble,
        nb::arg("dot")     = fiction::synthesis::technology_mapping_params{}.dot,
        nb::arg("mux")     = fiction::synthesis::technology_mapping_params{}.mux,
        nb::arg("and_xor") = fiction::synthesis::technology_mapping_params{}.and_xor, nb::arg("stats") = nullptr,
        R"doc(Map a combinational network to a set of gates.

All gates start disabled. Pass a gate-set dictionary as keyword arguments,
for example ``technology_mapping(network, **and_or_not())``. Each source
gate must have a library match, even if the library can express the
network's overall function. Enable at least one non-affine gate such as
AND or majority. AIGs require AND and INV, XAGs require AND, XOR, and
INV, and MIGs require majority and INV.

Args:
    network: Logic network to map.
    decay: Require at least one constant input on three-input gates.
    inv: Enable inverters.
    and2: Enable two-input AND.
    nand2: Enable two-input NAND.
    or2: Enable two-input OR.
    nor2: Enable two-input NOR.
    xor2: Enable two-input XOR.
    xnor2: Enable two-input XNOR.
    lt2: Enable less-than comparison.
    gt2: Enable greater-than comparison.
    le2: Enable less-than-or-equal comparison.
    ge2: Enable greater-than-or-equal comparison.
    and3: Enable three-input AND.
    xor_and: Enable XOR-AND.
    or_and: Enable OR-AND.
    onehot: Enable three-input ONEHOT.
    maj3: Enable three-input majority.
    gamble: Enable three-input GAMBLE.
    dot: Enable three-input DOT.
    mux: Enable two-way multiplexers.
    and_xor: Enable AND-XOR.
    stats: Optional technology_mapping_stats object to populate in place.

Returns:
    A technology network. Mapping failure produces an empty network and
    sets ``stats.mapper_stats.mapping_error`` when statistics are requested.

Raises:
    missing_required_gates_exception: The gate set lacks a required gate.)doc");
}

}  // namespace detail

/**
 * @brief Binds technology mapping helpers.
 * @param m Python module.
 */
void register_technology_mapping(nb::module_& m)
{
    m.attr("TechnologyMappingOptions") = nb::module_::import_("mnt.pyfiction._types").attr("TechnologyMappingOptions");
    // NOLINTBEGIN(bugprone-throw-keyword-missing,bugprone-unused-raii): registers the exception
    // translator with the module; it is not meant to be thrown here
    nb::exception<fiction::synthesis::missing_required_gates_exception>(
        m, "missing_required_gates_exception",
        PyExc_RuntimeError);  // NOLINT(misc-include-cleaner): included through nanobind.h
    // NOLINTEND(bugprone-throw-keyword-missing,bugprone-unused-raii)

    m.attr("missing_required_gates_exception").attr("__doc__") =
        R"doc(The selected gate set lacks gates required for technology mapping.)doc";

    // Keep the GIL for statistics construction, field access, and bounded report formatting.
    nb::class_<mockturtle::emap_stats>(m, "mapper_stats",
                                       R"doc(Quality estimates, timing, and status of a mapping run.)doc")
        .def_ro("mapping_error", &mockturtle::emap_stats::mapping_error, R"doc(True if mapping failed.)doc")
        .def_ro("area", &mockturtle::emap_stats::area, R"doc(Estimated area of the mapped network.)doc")
        .def_ro("delay", &mockturtle::emap_stats::delay, R"doc(Estimated delay of the critical path.)doc")
        .def_ro("power", &mockturtle::emap_stats::power, R"doc(Estimated switching activity of the mapped network.)doc")
        .def_ro("inverters", &mockturtle::emap_stats::inverters, R"doc(Number of inverters in the result.)doc")
        .def_ro("multioutput_gates", &mockturtle::emap_stats::multioutput_gates,
                R"doc(Number of gates with multiple outputs.)doc")
        .def_ro("time_multioutput", &mockturtle::emap_stats::time_multioutput,
                R"doc(Time spent on multi-output mapping as a timedelta.)doc")
        .def_ro("time_total", &mockturtle::emap_stats::time_total, R"doc(Total mapper runtime as a timedelta.)doc")
        .def_ro("round_stats", &mockturtle::emap_stats::round_stats,
                R"doc(List of text reports for the mapping rounds.)doc");

    nb::class_<fiction::synthesis::technology_mapping_stats>(m, "technology_mapping_stats",
                                                             R"doc(Statistics collected by technology mapping.)doc")
        .def(nb::init<>(), R"doc(Create an empty mapping report.)doc")
        .def("report", &fiction::synthesis::technology_mapping_stats::report,
             R"doc(Print the mapping report to standard output.)doc")
        .def_ro("mapper_stats", &fiction::synthesis::technology_mapping_stats::mapper_stats,
                R"doc(Mapper results, including the mapping error flag.)doc");

    m.def(
        "and_or_not",
        []()
        {
            const auto params = fiction::synthesis::and_or_not();
            return detail::technology_mapping_keywords(params);
        },
        nb::sig("def and_or_not() -> TechnologyMappingOptions"),
        R"doc(Return a dictionary of mapping options for AND, OR, and NOT gates.)doc");

    m.def(
        "and_or_not_maj",
        []()
        {
            const auto params = fiction::synthesis::and_or_not_maj();
            return detail::technology_mapping_keywords(params);
        },
        nb::sig("def and_or_not_maj() -> TechnologyMappingOptions"),
        R"doc(Return a dictionary of mapping options for AND, OR, NOT, and MAJ gates.)doc");

    m.def(
        "all_standard_2_input_functions",
        []()
        {
            const auto params = fiction::synthesis::all_standard_2_input_functions();
            return detail::technology_mapping_keywords(params);
        },
        nb::sig("def all_standard_2_input_functions() -> TechnologyMappingOptions"),
        R"doc(Return a dictionary of mapping options for standard two-input functions.)doc");

    m.def(
        "all_standard_3_input_functions",
        []()
        {
            const auto params = fiction::synthesis::all_standard_3_input_functions();
            return detail::technology_mapping_keywords(params);
        },
        nb::sig("def all_standard_3_input_functions() -> TechnologyMappingOptions"),
        R"doc(Return a dictionary of mapping options for standard three-input functions.)doc");

    m.def(
        "all_supported_standard_functions",
        []()
        {
            const auto params = fiction::synthesis::all_supported_standard_functions();
            return detail::technology_mapping_keywords(params);
        },
        nb::sig("def all_supported_standard_functions() -> TechnologyMappingOptions"),
        R"doc(Return a dictionary of mapping options for all supported standard functions.)doc");

    detail::register_technology_mapping_impl<fiction::networks::named_technology_network>(m);
    detail::register_technology_mapping_impl<fiction::networks::named_aig_network>(m);
    detail::register_technology_mapping_impl<fiction::networks::named_xag_network>(m);
    detail::register_technology_mapping_impl<fiction::networks::named_mig_network>(m);
}

}  // namespace pyfiction
