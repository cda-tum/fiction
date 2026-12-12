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
 * @brief Python access to sampled defect influence domains.
 */

#include "pyfiction/documentation.hpp"
#include "pyfiction/domain_numpy.hpp"

#include <fiction/technology/sidb/lattice.hpp>
#include <fiction/technology/sidb/layout.hpp>
#include <fiction/technology/sidb/model/defect.hpp>
#include <fiction/technology/sidb/simulation/defects/defect_influence.hpp>

#include <kitty/dynamic_truth_table.hpp>

#include <cstddef>
#include <cstdint>
#include <optional>
#include <tuple>
#include <utility>
#include <vector>

#include <nanobind/nanobind.h>
#include <nanobind/stl/optional.h>  // NOLINT(misc-include-cleaner)
#include <nanobind/stl/pair.h>      // NOLINT(misc-include-cleaner)
#include <nanobind/stl/vector.h>    // NOLINT(misc-include-cleaner)

namespace pyfiction
{

namespace nb = nanobind;

/**
 * @brief Binds defect influence domains and grid search.
 * @param m Python module.
 */
void register_defect_influence(nb::module_& m)
{
    using fiction::sidb::lattice_site;
    using fiction::sidb::simulation::defects::defect_influence_domain;
    using fiction::sidb::simulation::defects::defect_influence_params;
    using fiction::sidb::simulation::defects::defect_influence_status;

    nb::enum_<defect_influence_status>(m, "defect_influence_status",
                                       DOC(fiction_sidb_simulation_defects_defect_influence_status))
        .value("INFLUENTIAL", defect_influence_status::INFLUENTIAL,
               DOC(fiction_sidb_simulation_defects_defect_influence_status_INFLUENTIAL))
        .value("NON_INFLUENTIAL", defect_influence_status::NON_INFLUENTIAL,
               DOC(fiction_sidb_simulation_defects_defect_influence_status_NON_INFLUENTIAL));

    nb::class_<defect_influence_domain>(m, "defect_influence_domain",
                                        DOC(fiction_sidb_simulation_defects_defect_influence_domain))
        .def(nb::init<>(), "Create an empty domain.")
        .def("__len__", [](const defect_influence_domain& self) { return self.size(); })
        .def(
            "__getitem__",
            [](const defect_influence_domain& self, const lattice_site& site)
            {
                const auto value = self.contains(site);
                if (!value)
                {
                    throw nb::key_error("Unsampled lattice site");
                }
                return std::get<0>(*value);
            },
            nb::arg("site"), "Return the site's influence status or raise KeyError for an unsampled site.")
        .def(
            "__setitem__",
            [](defect_influence_domain& self, const lattice_site& site, const defect_influence_status status)
            { self.add_value(site, {status}); }, nb::arg("site"), nb::arg("status"),
            "Store a sampled lattice site and its influence status.")
        .def("to_numpy", &detail::domain_to_numpy<defect_influence_domain>,
             "Return sampled (x, y, z) lattice sites as an int32 array of shape (points, 3) and matching Boolean "
             "flags of shape (points,), True for influential sites. The third coordinate is the basis index. "
             "Sample order is unspecified. The arrays outlive the domain. Raises ImportError if NumPy is unavailable.");

    m.def(
        "defect_influence_grid_search",
        [](const fiction::sidb::layout& lyt, const fiction::sidb::model::defect& defect,
           const std::optional<std::vector<kitty::dynamic_truth_table>>& spec,
           const std::pair<std::int32_t, std::int32_t>& additional_scanning_area, const std::size_t step_size)
        {
            using definition = defect_influence_params::influence_definition;
            const defect_influence_params params{.defect                   = defect,
                                                 .additional_scanning_area = additional_scanning_area,
                                                 .influence_def            = spec ? definition::OPERATIONALITY_CHANGE :
                                                                                    definition::GROUND_STATE_CHANGE};
            const nb::gil_scoped_release  release{};
            if (spec)
            {
                return fiction::sidb::simulation::defects::defect_influence_grid_search(lyt, *spec, params, step_size);
            }
            return fiction::sidb::simulation::defects::defect_influence_grid_search(lyt, params, step_size);
        },
        nb::arg("layout"), nb::arg("defect"), nb::kw_only(), nb::arg("spec") = nb::none(),
        nb::arg("additional_scanning_area") = defect_influence_params{}.additional_scanning_area,
        nb::arg("step_size")                = 1,
        "Scan a defect across a layout with the native simulation defaults. With a truth-table specification, "
        "flag positions where the gate fails it. Otherwise flag ground-state changes. "
        "The additional area extends each side by (columns, rows). Sample columns and rows divisible by step_size. "
        "Raises ValueError for negative margins, a zero step or an empty specification.");
}

}  // namespace pyfiction
