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
 * @brief Writer that serializes an operational domain to CSV.
 * @author Marcel Walter (marcelwa)
 * @author Jan Drewniok (Drewniok)
 */

#pragma once

#include "fiction/technology/sidb/simulation/domain.hpp"
#include "fiction/technology/sidb/simulation/logic/critical_temperature_domain.hpp"
#include "fiction/technology/sidb/simulation/logic/is_operational.hpp"
#include "fiction/technology/sidb/simulation/logic/operational_domain.hpp"
#include "fiction/utils/atomic_write.hpp"
#include "fiction/utils/io/csv_writer.hpp"

#include <cstdint>
#include <iomanip>
#include <ios>
#include <ostream>
#include <sstream>
#include <stdexcept>
#include <string>
#include <string_view>

namespace fiction::sidb::simulation::io
{

/**
 * Parameters for writing an operational domain to a CSV file.
 */
struct write_operational_domain_params
{
    /**
     * Mode selector for writing samples to file.
     */
    enum class sample_writing_mode : uint8_t
    {
        /**
         * Write all samples, including non-operational ones. This may lead to large file sizes.
         */
        ALL_SAMPLES,
        /**
         * Write operational samples only. This can drastically reduce file size and help with visibility in 3D plots.
         */
        OPERATIONAL_ONLY
    };
    /**
     * The tag used to represent the operational value of a parameter set.
     */
    std::string_view operational_tag = "1";
    /**
     * The tag used to represent the non-operational value of a parameter set.
     */
    std::string_view non_operational_tag = "0";
    /**
     * Whether to write non-operational samples to the CSV file. If set to `OPERATIONAL_ONLY`, operational samples are
     * written exclusively. This yields a significantly smaller CSV file. It is recommended to set this option for 3D
     * plots because the non-operational samples would shadow the operational samples anyway.
     */
    sample_writing_mode writing_mode = sample_writing_mode::ALL_SAMPLES;
};

namespace detail
{

/**
 * Converts a sweep parameter to a string representation. This is used to write the parameter name to the CSV file.
 *
 * @param param The sweep parameter to be converted.
 * @return The string representation of the sweep parameter.
 */
[[nodiscard]] constexpr std::string_view sweep_parameter_to_string(const sweep_parameter param) noexcept
{
    switch (param)
    {
        case sweep_parameter::EPSILON_R:
        {
            return "epsilon_r";
        }
        case sweep_parameter::LAMBDA_TF:
        {
            return "lambda_tf";
        }
        case sweep_parameter::MU_MINUS:
        {
            return "mu_minus";
        }
    }

    return "";
}

/**
 * @brief Encode one status tag as a CSV field.
 *
 * @param tag Literal text supplied by the caller.
 * @return The tag enclosed in double quotes with internal quotes doubled when CSV quoting is needed.
 */
[[nodiscard]] inline std::string csv_status_tag(const std::string_view tag)
{
    if (tag.find_first_of(",\"\r\n") == std::string_view::npos)
    {
        return std::string{tag};
    }

    std::ostringstream field{};
    field.exceptions(std::ios::badbit | std::ios::failbit);
    field << std::quoted(tag, '"', '"');
    return field.str();
}

}  // namespace detail

/**
 * Writes a CSV representation of an operational domain to the specified output stream. The data are written
 * as rows, each corresponding to one set of simulation parameters and their corresponding operational status.
 *
 * The sweep columns hold dimensionless relative permittivity, screening length in nm, or transition energy
 * in eV, in sweep order. Critical temperature domains append a temperature column in K after the status tag.
 * Supply literal tags. The writer quotes tags containing commas, double quotes, or line breaks and doubles
 * embedded double quotes.
 *
 * The output CSV format is e.g. as follows:
    \verbatim embed:rst
    .. code-block:: RST

     epsilon_r, lambda_tf, operational status
     0.0, 0.0, 0
     0.1, 0.0, 1
     ... subsequent rows for each set of simulation parameters
    \endverbatim
 *
 * The operational status is a binary value represented by specified tags in `params` indicating whether the simulation
 * parameters are within the operational domain or not.
 *
 * @tparam OpDomain The type of the operational domain.
 * @param opdom The operational domain to be written. It represents a mapping between sets of simulation parameters
 * (one to three sweep parameters, written as the X, Y, and Z columns) and a tuple containing detailed information
 * about the SiDB layout associated with those simulation parameters.
 * @param os The output stream where the CSV representation of the operational domain is written to.
 * @param params The parameters used for writing, including the operational and non-operational tags. Defaults to an
 * empty `write_operational_domain_params` object, which provides standard tags.
 * @throws std::invalid_argument if the number of dimensions in the operational domain is 0 or greater than 3. Three is
 * the number of enumerators of `sweep_parameter`, so a fourth dimension could only repeat one of them.
 * @throws std::out_of_range if a selected point has fewer coordinates than the domain has dimensions.
 */
template <typename OpDomain>
void write_operational_domain(const OpDomain& opdom, std::ostream& os,
                              const write_operational_domain_params& params = {})
{
    utils::io::csv_writer writer{os};

    const auto num_dimensions = opdom.get_number_of_dimensions();

    // the CSV format writes one sweep column per dimension, and `sweep_parameter` has exactly three enumerators, each
    // mapping to a distinct field of `sidb::model::simulation_parameters`. A fourth dimension could therefore only
    // repeat a parameter, which `set_dimension_value` would overwrite, leaving that axis without an effect on the
    // simulation. The cap is that enum, not this writer: should `sweep_parameter` ever gain a fourth sweepable
    // parameter, the branches below are what needs extending
    if (num_dimensions == 0 || num_dimensions > 3)
    {
        throw std::invalid_argument("unsupported number of dimensions in the given operational domain");
    }

    /** @brief Encode the operational tag once for all samples. */
    const auto operational_tag = detail::csv_status_tag(params.operational_tag);
    /** @brief Encode the non-operational tag once for all samples. */
    const auto non_operational_tag = detail::csv_status_tag(params.non_operational_tag);

    if constexpr (std::is_same_v<OpDomain, sidb::simulation::logic::critical_temperature_domain>)
    {
        if (num_dimensions == 1)
        {
            writer.write_line(detail::sweep_parameter_to_string(opdom.get_dimension(0)), "operational status",
                              "critical temperature");
        }
        else if (num_dimensions == 2)
        {
            writer.write_line(detail::sweep_parameter_to_string(opdom.get_dimension(0)),
                              detail::sweep_parameter_to_string(opdom.get_dimension(1)), "operational status",
                              "critical temperature");
        }
        else  // num_dimensions == 3
        {
            writer.write_line(detail::sweep_parameter_to_string(opdom.get_dimension(0)),
                              detail::sweep_parameter_to_string(opdom.get_dimension(1)),
                              detail::sweep_parameter_to_string(opdom.get_dimension(2)), "operational status",
                              "critical temperature");
        }

        opdom.for_each(
            [&params, &writer, &num_dimensions, &operational_tag, &non_operational_tag](const auto& sim_param,
                                                                                        const auto& op_val)
            {
                // skip non-operational samples if the respective flag is set
                if (params.writing_mode == write_operational_domain_params::sample_writing_mode::OPERATIONAL_ONLY &&
                    std::get<0>(op_val) == sidb::simulation::logic::operational_status::NON_OPERATIONAL)
                {
                    return;
                }

                const auto& tag = std::get<0>(op_val) == sidb::simulation::logic::operational_status::OPERATIONAL ?
                                      operational_tag :
                                      non_operational_tag;
                const auto& pp  = sim_param.get_parameters();

                if (num_dimensions == 1)
                {
                    writer.write_line(pp.at(0), tag, std::get<1>(op_val));
                }
                else if (num_dimensions == 2)
                {
                    writer.write_line(pp.at(0), pp.at(1), tag, std::get<1>(op_val));
                }
                else  // num_dimensions == 3
                {
                    writer.write_line(pp.at(0), pp.at(1), pp.at(2), tag, std::get<1>(op_val));
                }
            });
    }
    else if constexpr (std::is_same_v<OpDomain, sidb::simulation::logic::operational_domain>)
    {
        if (num_dimensions == 1)
        {
            writer.write_line(detail::sweep_parameter_to_string(opdom.get_dimension(0)), "operational status");
        }
        else if (num_dimensions == 2)
        {
            writer.write_line(detail::sweep_parameter_to_string(opdom.get_dimension(0)),
                              detail::sweep_parameter_to_string(opdom.get_dimension(1)), "operational status");
        }
        else  // num_dimensions == 3
        {
            writer.write_line(detail::sweep_parameter_to_string(opdom.get_dimension(0)),
                              detail::sweep_parameter_to_string(opdom.get_dimension(1)),
                              detail::sweep_parameter_to_string(opdom.get_dimension(2)), "operational status");
        }

        opdom.for_each(
            [&params, &writer, &num_dimensions, &operational_tag, &non_operational_tag](const auto& sim_param,
                                                                                        const auto& op_val)
            {
                // skip non-operational samples if the respective flag is set
                if (params.writing_mode == write_operational_domain_params::sample_writing_mode::OPERATIONAL_ONLY &&
                    std::get<0>(op_val) == sidb::simulation::logic::operational_status::NON_OPERATIONAL)
                {
                    return;
                }

                const auto& tag = std::get<0>(op_val) == sidb::simulation::logic::operational_status::OPERATIONAL ?
                                      operational_tag :
                                      non_operational_tag;

                const auto& pp = sim_param.get_parameters();

                if (num_dimensions == 1)
                {
                    writer.write_line(pp.at(0), tag);
                }
                else if (num_dimensions == 2)
                {
                    writer.write_line(pp.at(0), pp.at(1), tag);
                }
                else  // num_dimensions == 3
                {
                    writer.write_line(pp.at(0), pp.at(1), pp.at(2), tag);
                }
            });
    }
}
/**
 * Writes a CSV representation of an operational domain to the specified file. The data are written as rows, each
 * corresponding to one set of simulation parameters and their corresponding operational status.
 *
 * The sweep columns hold dimensionless relative permittivity, screening length in nm, or transition energy
 * in eV, in sweep order. Critical temperature domains append a temperature column in K after the status tag.
 * Supply literal tags. The writer quotes tags containing commas, double quotes, or line breaks and doubles
 * embedded double quotes.
 *
 * The output CSV format is e.g. as follows:
    \verbatim embed:rst
    .. code-block:: RST

     epsilon_r, lambda_tf, operational status
     0.0, 0.0, 0
     0.1, 0.0, 1
     ... subsequent rows for each set of simulation parameters
    \endverbatim
 *
 * The operational status is a binary value represented by specified tags in `params` indicating whether the simulation
 * parameters are within the operational domain or not.
 *
 * @tparam OpDomain The type of the operational domain.
 * @param opdom The operational domain to be written. It represents a mapping between sets of simulation parameters
 * (one to three sweep parameters, written as the X, Y, and Z columns) and a tuple containing detailed information
 * about the SiDB layout associated with those simulation parameters.
 * @param filename The filename where the CSV representation of the operational domain is written to.
 * @param params The parameters used for writing, including the operational and non-operational tags. Defaults to an
 * empty `write_operational_domain_params` object, which provides standard tags.
 * @throws std::invalid_argument if the number of dimensions in the operational domain is 0 or greater than 3. Three is
 * the number of enumerators of `sweep_parameter`, so a fourth dimension could only repeat one of them.
 * @throws std::out_of_range if a selected point has fewer coordinates than the domain has dimensions.
 * @throws std::ios_base::failure If creating, writing, closing, or replacing the output file fails.
 */
template <typename OpDomain>
void write_operational_domain(const OpDomain& opdom, const std::string_view& filename,
                              const write_operational_domain_params& params = {})
{
    fiction::detail::atomic_write(filename, [&](std::ostream& os) { write_operational_domain(opdom, os, params); });
}

}  // namespace fiction::sidb::simulation::io
