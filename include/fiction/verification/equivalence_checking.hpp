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
 * @brief SAT-based equivalence checking of a specification against an implementation.
 * @author Marcel Walter (marcelwa)
 * @author Jan Drewniok (Drewniok)
 */

#pragma once

#include "fiction/layouts/gate_layout.hpp"
#include "fiction/networks/extract_layout_network.hpp"
#include "fiction/networks/interface_matching.hpp"
#include "fiction/networks/network_utils.hpp"
#include "fiction/traits.hpp"
#include "fiction/verification/critical_path_length_and_throughput.hpp"
#include "fiction/verification/design_rule_violations.hpp"

#include <mockturtle/algorithms/cleanup.hpp>
#include <mockturtle/algorithms/equivalence_checking.hpp>
#include <mockturtle/algorithms/miter.hpp>
#include <mockturtle/networks/klut.hpp>
#include <mockturtle/traits.hpp>
#include <mockturtle/utils/stopwatch.hpp>

#include <algorithm>
#include <concepts>
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <iostream>
#include <numeric>
#include <sstream>
#include <stdexcept>
#include <type_traits>
#include <vector>

namespace fiction::verification
{
/**
 * @brief Equivalence classification for logic and layout throughput.
 */
// NOLINTNEXTLINE(performance-enum-size): The public enum uses int in its C++ interface.
enum class eq_type
{
    /**
     * `Spec` and `Impl` differ logically, contain required topology defects, or either layout has DRVs.
     */
    NO,
    /**
     * `Spec` and `Impl` are logically equivalent and have different throughput denominators.
     */
    WEAK,
    /**
     * `Spec` and `Impl` are logically equivalent and have equal throughput denominators.
     */
    STRONG
};

/** @brief Parameters for equivalence checking. */
struct equivalence_checking_params
{
    /**
     * @brief Specification input that every implementation input reads, in declared order.
     *
     * Empty: the inputs match by names unique on both sides, then by remaining declared positions, which requires equal
     * input counts. Otherwise, entry `i` names the specification input that implementation input `i` reads, and the
     * input counts may differ: several implementation inputs read the same specification input, as the duplicated
     * inputs of a planarized layout do. The outputs match by names and positions either way.
     */
    std::vector<uint32_t> input_mapping{};
};

/** @brief Physical equivalence result, throughput, and diagnostics. */
struct equivalence_checking_stats
{
    /**
     * Stores the equivalence type.
     */
    eq_type eq = eq_type::NO;
    /** @brief Specification throughput denominator. Defaults to `1`. */
    int64_t tp_spec = 1ll;
    /** @brief Implementation throughput denominator. Defaults to `1`. */
    int64_t tp_impl = 1ll;
    /** @brief Absolute difference between the throughput denominators. Defaults to `0`. */
    int64_t tp_diff = 0ll;
    /**
     * Stores a possible counter example.
     */
    std::vector<bool> counter_example{};
    /**
     * Stores the runtime.
     */
    mockturtle::stopwatch<>::duration runtime{0};
    /** @brief Design rule violations in the specification layout. */
    fiction::verification::gate_level_drv_stats spec_drv_stats{};
    /** @brief Design rule violations in the implementation layout. */
    fiction::verification::gate_level_drv_stats impl_drv_stats{};
};

namespace detail
{

/** @brief Compares logical interfaces and physical layout timing. @tparam Spec Specification. @tparam Impl
 * Implementation. */
template <typename Spec, typename Impl>
class equivalence_checking_impl
{
  public:
    /**
     * Standard constructor.
     *
     * @param specification Logical specification of intended functionality.
     * @param implementation Implementation of specified functionality.
     * @param p Parameters.
     * @param st Statistics.
     */
    explicit equivalence_checking_impl(const Spec& specification, const Impl& implementation,
                                       const equivalence_checking_params& p, equivalence_checking_stats& st) :
            spec{specification},
            impl{implementation},
            ps{p},
            pst{st}
    {}

    /**
     * @brief Checks design rules, aligned logic, and throughput.
     * @return Physical equivalence type.
     * @throws std::invalid_argument If the input mapping is non-empty and does not name one specification input for
     * every implementation input.
     */
    eq_type run()
    {
        mockturtle::stopwatch stop{pst.runtime};

        if (!ps.input_mapping.empty() &&
            (ps.input_mapping.size() != impl.num_pis() ||
             std::ranges::any_of(ps.input_mapping, [this](const auto input) { return input >= spec.num_pis(); })))
        {
            throw std::invalid_argument(
                "The input mapping must name one specification input for every implementation input");
        }

        if constexpr (requires { requires std::same_as<typename Spec::object_id, fiction::layouts::layout_object_id>; })
        {
            if (has_drvs(spec, &pst.spec_drv_stats))
            {
                return eq_type::NO;
            }
        }
        if constexpr (requires { requires std::same_as<typename Impl::object_id, fiction::layouts::layout_object_id>; })
        {
            if (has_drvs(impl, &pst.impl_drv_stats))
            {
                return eq_type::NO;
            }
        }

        if (networks::detail::is_sequential(spec) || networks::detail::is_sequential(impl) ||
            (ps.input_mapping.empty() && spec.num_pis() != impl.num_pis()) || spec.num_pos() != impl.num_pos())
        {
            return eq_type::NO;
        }
        try
        {
            return compare_logic();
        }
        catch (const std::invalid_argument&)
        {
            pst.eq = eq_type::NO;
            return pst.eq;
        }
    }

  private:
    /**
     * @brief Provides a logical network for a layout or an existing network.
     * @tparam NtkOrLyt Network or layout type.
     * @param source Comparison operand.
     * @return Extracted network value or const reference to the existing network.
     */
    template <typename NtkOrLyt>
    static decltype(auto) logical_network(const NtkOrLyt& source)
    {
        if constexpr (requires {
                          requires std::same_as<typename NtkOrLyt::object_id, fiction::layouts::layout_object_id>;
                      })
        {
            return networks::extract_layout_network(source);
        }
        else
        {
            return (source);
        }
    }

    /** @brief Compares aligned logical interfaces and retains physical throughput. @return Equivalence type. */
    eq_type compare_logic()
    {
        const auto&              spec_ntk = logical_network(spec);
        const auto&              impl_ntk = logical_network(impl);
        mockturtle::klut_network aligned{};
        // the aligned copy of the implementation reads the specification inputs in their declared order
        std::vector<mockturtle::klut_network::signal> spec_inputs(spec_ntk.num_pis());
        std::vector<uint32_t>                         spec_order(spec_inputs.size());
        std::iota(spec_order.begin(), spec_order.end(), 0u);
        if constexpr (has_foreach_pi_unranked_v<std::remove_cvref_t<decltype(spec_ntk)>>)
        {
            spec_order = networks::inputs_in_traversal_order(spec_ntk, spec_order);
        }
        for (const auto input : spec_order)
        {
            spec_inputs[input] = aligned.create_pi();
        }
        std::vector<mockturtle::klut_network::signal> inputs(impl_ntk.num_pis());
        std::vector<uint32_t>                         output_order{};
        if (ps.input_mapping.empty())
        {
            const auto matching = networks::match_interfaces(spec, impl);
            for (uint32_t input{}; input < spec_ntk.num_pis(); ++input)
            {
                inputs[matching.inputs[input]] = spec_inputs[input];
            }
            output_order = matching.outputs;
        }
        else
        {
            for (uint32_t input{}; input < impl_ntk.num_pis(); ++input)
            {
                inputs[input] = spec_inputs[ps.input_mapping[input]];
            }
            output_order = networks::match_outputs(spec, impl);
        }
        if constexpr (has_foreach_pi_unranked_v<std::remove_cvref_t<decltype(impl_ntk)>>)
        {
            inputs = networks::inputs_in_traversal_order(impl_ntk, inputs);
        }
        const auto outputs = mockturtle::cleanup_dangling(impl_ntk, aligned, inputs.begin(), inputs.end());
        for (const auto output : output_order)
        {
            aligned.create_po(outputs[output]);
        }
        const auto miter = mockturtle::miter<mockturtle::klut_network>(spec_ntk, aligned);

        if (miter)
        {
            mockturtle::equivalence_checking_stats st;

            const auto eq = mockturtle::equivalence_checking(*miter, {}, &st);

            if (eq.has_value())
            {
                pst.eq = *eq ? eq_type::STRONG : eq_type::NO;

                if (pst.eq == eq_type::STRONG)
                {
                    // compute TP of specification
                    if constexpr (requires {
                                      requires std::same_as<typename Spec::object_id,
                                                            fiction::layouts::layout_object_id>;
                                  })
                    {
                        const auto cp_tp = fiction::verification::critical_path_length_and_throughput(spec);

                        pst.tp_spec = static_cast<int64_t>(cp_tp.throughput);
                    }
                    // compute TP of implementation
                    if constexpr (requires {
                                      requires std::same_as<typename Impl::object_id,
                                                            fiction::layouts::layout_object_id>;
                                  })
                    {
                        const auto cp_tp = fiction::verification::critical_path_length_and_throughput(impl);

                        pst.tp_impl = static_cast<int64_t>(cp_tp.throughput);
                    }

                    pst.tp_diff = std::abs(pst.tp_spec - pst.tp_impl);

                    if (pst.tp_diff != 0)
                    {
                        pst.eq = eq_type::WEAK;
                    }
                }

                if (!(*eq))
                {
                    if constexpr (has_foreach_pi_unranked_v<std::remove_cvref_t<decltype(spec_ntk)>>)
                    {
                        pst.counter_example.resize(st.counter_example.size());
                        for (std::size_t i = 0; i < st.counter_example.size(); ++i)
                        {
                            pst.counter_example[spec_order[i]] = st.counter_example[i];
                        }
                    }
                    else
                    {
                        pst.counter_example = st.counter_example;
                    }
                }
            }
            else
            {
                std::cout << "[e] resource limit exceeded" << '\n';

                return eq_type::NO;
            }
        }
        else
        {
            std::cout << "[w] both networks/layouts must have the same number of primary inputs and outputs" << '\n';

            return eq_type::NO;
        }

        return pst.eq;
    }

    /**
     * Specification.
     */
    const Spec& spec;
    /**
     * Implementation.
     */
    const Impl& impl;
    /**
     * Parameters.
     */
    const equivalence_checking_params& ps;

    /** @brief Result statistics. */
    equivalence_checking_stats& pst;

    /** @brief Checks physical legality without printing a report. @tparam NtkOrLyt Layout type. @param ntk_or_lyt
     * Layout. @param stats DRV statistics. @return Whether a DRV exists. */
    template <typename NtkOrLyt>
    bool has_drvs(const NtkOrLyt& ntk_or_lyt, gate_level_drv_stats* stats) const
    {
        // suppress DRV output
        std::ostringstream                                 null_stream{};
        const fiction::verification::gate_level_drv_params drv_ps{.out = &null_stream};

        gate_level_drvs(ntk_or_lyt, drv_ps, stats);

        return stats->drvs != 0;
    }
};

}  // namespace detail

/**
 * Performs SAT-based equivalence checking between a specification of type `Spec` and an implementation of type `Impl`.
 * Each operand is a combinational logic network or a placed gate-level layout. A network that reports sequential
 * state returns `NO`. Layout logic is extracted before SAT checking.
 * Interfaces match by names unique on both sides, then by remaining declared positions. Unequal interface sizes,
 * missing required inputs, and required dependency cycles return `NO`. `ps.input_mapping` replaces the input
 * matching with an explicit one, under which the implementation may have more inputs than the specification, as a
 * layout with duplicated inputs does.
 *
 * This implementation enables the comparison of two logic networks, a logic network and a gate-level layout or two
 * gate-level layouts. Since gate-level layouts have a notion of timing that logic networks do not, this function does
 * not simply prove logical equivalence but, additionally, takes timing aspects into account as well.
 *
 * Thereby, three different types of equivalences arise:
 *
 * - `NO` equivalence: Spec and Impl are not logically equivalent or one of them is a gate-level layout that contains
 * DRVs and, thus, cannot be checked for equivalence.
 * - `WEAK` equivalence: Spec and Impl are logically equivalent and have different throughput denominators.
 * - `STRONG` equivalence: Spec and Impl are logically equivalent and have equal throughput denominators.
 * Logic networks have throughput denominator one.
 *
 * This approach was first proposed in \"Verification for Field-coupled Nanocomputing Circuits\" by M. Walter, R. Wille,
 * F. Sill Torres, D. Große, and R. Drechsler in DAC 2020.
 *
 * @tparam Spec Specification type.
 * @tparam Impl Implementation type.
 * @param spec The specification.
 * @param impl The implementation.
 * @param ps Parameters.
 * @param pst Statistics.
 * @return The equivalence type of `spec` and `impl`.
 * @throws std::invalid_argument If `ps.input_mapping` is non-empty and does not name one specification input for
 * every implementation input.
 */
template <typename Spec, typename Impl>
    requires(mockturtle::is_network_type_v<Spec> ||
             requires { requires std::same_as<typename Spec::object_id, layouts::layout_object_id>; }) &&
            (mockturtle::is_network_type_v<Impl> ||
             requires { requires std::same_as<typename Impl::object_id, layouts::layout_object_id>; })
eq_type equivalence_checking(const Spec& spec, const Impl& impl, const equivalence_checking_params& ps = {},
                             equivalence_checking_stats* pst = nullptr)
{
    equivalence_checking_stats        st{};
    detail::equivalence_checking_impl p{spec, impl, ps, st};

    const auto result = p.run();

    if (pst)
    {
        *pst = st;
    }

    return result;
}
/**
 * Same as the other `equivalence_checking` function with default parameters.
 *
 * @tparam Spec Specification type.
 * @tparam Impl Implementation type.
 * @param spec The specification.
 * @param impl The implementation.
 * @param pst Statistics.
 * @return The equivalence type of `spec` and `impl`.
 */
template <typename Spec, typename Impl>
    requires(mockturtle::is_network_type_v<Spec> ||
             requires { requires std::same_as<typename Spec::object_id, layouts::layout_object_id>; }) &&
            (mockturtle::is_network_type_v<Impl> ||
             requires { requires std::same_as<typename Impl::object_id, layouts::layout_object_id>; })
eq_type equivalence_checking(const Spec& spec, const Impl& impl, equivalence_checking_stats* pst)
{
    return equivalence_checking(spec, impl, {}, pst);
}

}  // namespace fiction::verification
