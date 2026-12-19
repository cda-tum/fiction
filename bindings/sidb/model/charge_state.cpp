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
 * @brief Python bindings for `fiction/technology/sidb/model/charge_state.hpp`.
 * @author Marcel Walter (marcelwa)
 * @author Willem Lambooy (wlambooy)
 */

#include <fiction/technology/sidb/model/charge_state.hpp>

#include <nanobind/nanobind.h>
#include <nanobind/stl/string.h>  // NOLINT(misc-include-cleaner)
#include <nanobind/stl/vector.h>  // NOLINT(misc-include-cleaner)

/**
 * @brief Namespace alias for nanobind.
 */
namespace nb = nanobind;

namespace pyfiction
{

/**
 * @brief Binds charge state helpers.
 * @param m Python module.
 */
void register_charge_state(nb::module_& m)
{
    // Keep the GIL for scalar charge conversions; formatting a charge configuration releases it.
    nb::enum_<fiction::sidb::model::charge_state>(
        m, "sidb_charge_state", R"doc(Charge of an SiDB, with a separate value for an empty site.)doc")
        .value("NEGATIVE", fiction::sidb::model::charge_state::NEGATIVE, R"doc(An SiDB with one excess electron.)doc")
        .value("NEUTRAL", fiction::sidb::model::charge_state::NEUTRAL, R"doc(An electrically neutral SiDB.)doc")
        .value("POSITIVE", fiction::sidb::model::charge_state::POSITIVE, R"doc(An SiDB missing one electron.)doc")
        .value("NONE", fiction::sidb::model::charge_state::NONE, R"doc(No SiDB is present at this site.)doc")

        ;
    m.attr("SIDB_CHARGE_STATES_BASE_2") = nb::cast(fiction::sidb::model::CHARGE_STATES_BASE_2);
    m.attr("SIDB_CHARGE_STATES_BASE_3") = nb::cast(fiction::sidb::model::CHARGE_STATES_BASE_3);

    m.def("sidb_charge_states_for_base_number", &fiction::sidb::model::charge_states_for_base_number, nb::arg("base"),
          R"doc(List the charge states considered by a simulation.

Args:
    base: Number of states to consider, normally 2 or 3.

Returns:
    A list containing the negative and neutral states for base 2.
    Every other base also includes the positive state.

Raises:
    TypeError: If ``base`` is outside the range 0 to 255.)doc");
    m.def("charge_state_to_sign", &fiction::sidb::model::charge_state_to_sign, nb::arg("cs"),
          R"doc(Convert a charge state to a signed integer.

Args:
    cs: Charge state to convert.

Returns:
    -1 for a negative state, 1 for a positive state, and 0 for a
    neutral state or an empty site.)doc");
    m.def("sign_to_charge_state", &fiction::sidb::model::sign_to_charge_state, nb::arg("sg"),
          R"doc(Convert a signed integer to a charge state.

Args:
    sg: Charge in units of the elementary charge.

Returns:
    The negative, neutral, or positive state for -1, 0, or 1, respectively.
    Other values map to ``sidb_charge_state.NONE``.

Raises:
    TypeError: If ``sg`` is outside the range -128 to 127.)doc");
    m.def("charge_configuration_to_string", &fiction::sidb::model::charge_configuration_to_string,
          nb::call_guard<nb::gil_scoped_release>(), nb::arg("cc"),
          R"doc(Format an ordered sequence of charge states.

Args:
    cc: Charge states in the desired display order.

Returns:
    A string with ``-``, ``0``, and ``+`` for negative, neutral, and positive
    charges. Empty sites are omitted.)doc");
}

}  // namespace pyfiction
