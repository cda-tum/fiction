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
                                       R"doc(Effect of placing a defect at a sampled lattice site.)doc")
        .value("INFLUENTIAL", defect_influence_status::INFLUENTIAL,
               R"doc(The defect changes the ground state or the gate fails its specification.)doc")
        .value("NON_INFLUENTIAL", defect_influence_status::NON_INFLUENTIAL,
               R"doc(The defect has no detected influence, or the site is occupied.)doc");

    nb::class_<defect_influence_domain>(m, "defect_influence_domain",
                                        R"doc(Map sampled lattice sites to their defect influence status.)doc")
        .def(nb::init<>(), "Create an empty domain.")
        .def(
            "__len__", [](const defect_influence_domain& self) { return self.size(); },
            R"doc(Return the number of sampled lattice sites.)doc")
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
            nb::arg("site"), R"doc(Return the site's influence status.

Args:
    site: Lattice site to look up.

Raises:
    KeyError: The domain has no sample at this site.)doc")
        .def(
            "__setitem__",
            [](defect_influence_domain& self, const lattice_site& site, const defect_influence_status status)
            { self.add_value(site, {status}); }, nb::arg("site"), nb::arg("status"),
            R"doc(Record the influence status of a new site. Existing samples keep their value.

Args:
    site: Lattice site to add.
    status: Influence status at this site.)doc")
        .def("to_numpy", &detail::domain_to_numpy<defect_influence_domain>,
             R"doc(Return a NumPy snapshot of the sampled sites.

Returns:
    An int32 array of shape (points, 3) with signed x and y coordinates and the
    basis index z, and a Boolean array of shape (points,) marking influential sites.
    Both arrays use the same unspecified site order and outlive the domain.

Raises:
    ImportError: NumPy cannot be imported. Install mnt-pyfiction[plot].)doc");

    m.def(
        "defect_influence_grid_search",
        // Python can mutate the original layout once the binding releases the GIL.
        // NOLINTNEXTLINE(performance-unnecessary-value-param)
        [](const fiction::sidb::layout lyt, const fiction::sidb::model::defect& defect,
           const std::optional<std::vector<kitty::dynamic_truth_table>>& spec,
           const std::pair<std::int32_t, std::int32_t>& additional_scanning_area, const std::size_t step_size,
           const std::uint64_t timeout, const std::optional<std::size_t> number_of_threads)
        {
            using definition = defect_influence_params::influence_definition;
            defect_influence_params params{.defect                   = defect,
                                           .operational_params       = {.timeout = timeout},
                                           .additional_scanning_area = additional_scanning_area,
                                           .influence_def            = spec ? definition::OPERATIONALITY_CHANGE :
                                                                              definition::GROUND_STATE_CHANGE};
            if (number_of_threads)
            {
                params.number_of_threads = *number_of_threads;
            }
            const nb::gil_scoped_release release{};
            if (spec)
            {
                return fiction::sidb::simulation::defects::defect_influence_grid_search(lyt, *spec, params, step_size);
            }
            return fiction::sidb::simulation::defects::defect_influence_grid_search(lyt, params, step_size);
        },
        nb::arg("layout"), nb::arg("defect"), nb::kw_only(), nb::arg("spec") = nb::none(),
        nb::arg("additional_scanning_area") = defect_influence_params{}.additional_scanning_area,
        nb::arg("step_size") = 1, nb::arg("timeout") = defect_influence_params{}.operational_params.timeout,
        nb::arg("number_of_threads") = nb::none(),
        R"doc(Scan a defect across a layout with the default simulation settings.

Args:
    layout: SiDB layout to scan.
    defect: Defect to place at each unoccupied site.
    spec: One truth table per output. With a specification, mark positions
        where the gate fails it. With None, mark ground-state changes.
    additional_scanning_area: Extra columns and rows on each side of the layout.
    step_size: Sample sites whose x coordinate and row (2 * y + z) are both
        divisible by this positive integer.
    timeout: Total time budget in milliseconds. The default is unlimited and zero expires immediately.
    number_of_threads: Worker count. None uses the available hardware threads and zero selects one worker.

Returns:
    A defect influence domain. Occupied sites count as non-influential.

Raises:
    ValueError: The margins are negative, the step is zero, the grid exceeds the addressable size,
        or the specification is empty or incompatible with the gate.
    TimeoutError: If the time budget expires. The search discards partial results.)doc");
}

}  // namespace pyfiction
