# Operational Checks

`is_operational` returns the operational status and simulator invocation count. Use
`assess_operationality` to inspect the evidence for individual input patterns. By default,
the check stops at the first failing input and discards simulation results. Request
`ALL_INPUT_COMBINATIONS_ASSESSED` for one verdict per input in binary order, or
`KEEP_SIMULATION_RESULTS` to retain the selected engine's charge distributions for each
simulated input. Inputs decided by a filter have no simulation result and do not count as
simulator invocations. Both entry points use the same physical parameters and timeout.

In C++, `is_operational` honors the assessment options but discards the per-input
results. Keep the default termination and retention settings for status-only checks
to avoid extra simulations and storage at each sample of an operational domain.

The default positive-charge policy rejects inputs that could carry a positive charge in
base 2 and simulates them in base 3. `TOLERATE_POSITIVE_CHARGES` skips that precheck
and keeps the selected base. In base 2 the engine considers only negative and neutral
SiDBs, so an operational verdict applies to those charge states. Use base 3 with a
compatible engine to include positive charge states in the verdict.

Canvas pruning varies the charges on logic dots while holding the other SiDBs at the
charges assumed by the wire model. Use `SIMULATION_ONLY` to check a layout whose
non-canvas SiDBs may need different charges.

::::{tab-set}
:sync-group: language

:::{tab-item} C++
:sync: cpp

**Header:** `fiction/technology/sidb/simulation/logic/is_operational.hpp`

```{doxygenenum} fiction::sidb::simulation::logic::operational_status

```

```{doxygenstruct} fiction::sidb::simulation::logic::is_operational_params
:members:
```

```{doxygenstruct} fiction::sidb::simulation::logic::operational_assessment
:members:
```

```{doxygenfunction} fiction::sidb::simulation::logic::assess_operationality(const layout& lyt, const std::vector<kitty::dynamic_truth_table>& spec, const is_operational_params& params = {})

```

```{doxygenfunction} fiction::sidb::simulation::logic::assess_operationality(const layout& lyt, const std::vector<kitty::dynamic_truth_table>& spec, const is_operational_params& params, const std::vector<bdl_wire>& input_bdl_wire, const std::vector<bdl_wire>& output_bdl_wire, const std::optional<layout>& canvas_lyt = std::nullopt)

```

```{doxygenfunction} fiction::sidb::simulation::logic::assess_operationality(const std::vector<layout>& input_pattern_layouts, const std::vector<kitty::dynamic_truth_table>& spec, const is_operational_params& params, const std::vector<bdl_wire>& input_bdl_wire, const std::vector<bdl_wire>& output_bdl_wire, const std::optional<layout>& canvas_lyt = std::nullopt)

```

```{doxygenfunction} fiction::sidb::simulation::logic::is_operational(const layout& lyt, const std::vector<kitty::dynamic_truth_table>& spec, const is_operational_params& params = {})

```

```{doxygenfunction} fiction::sidb::simulation::logic::is_operational(const layout& lyt, const std::vector<kitty::dynamic_truth_table>& spec, const is_operational_params& params, const std::vector<bdl_wire>& input_bdl_wire, const std::vector<bdl_wire>& output_bdl_wire, const std::optional<layout>& canvas_lyt = std::nullopt)

```

```{doxygenfunction} fiction::sidb::simulation::logic::is_operational(const std::vector<layout>& input_pattern_layouts, const std::vector<kitty::dynamic_truth_table>& spec, const is_operational_params& params, const std::vector<bdl_wire>& input_bdl_wire, const std::vector<bdl_wire>& output_bdl_wire, const std::optional<layout>& canvas_lyt = std::nullopt)

```

```{doxygenfunction} fiction::sidb::simulation::logic::operational_input_patterns(const layout& lyt, const std::vector<kitty::dynamic_truth_table>& spec, const is_operational_params& params = {})

```

```{doxygenfunction} fiction::sidb::simulation::logic::operational_input_patterns(const layout& lyt, const std::vector<kitty::dynamic_truth_table>& spec, const is_operational_params& params, const std::vector<bdl_wire>& input_bdl_wire, const std::vector<bdl_wire>& output_bdl_wire, const std::optional<layout>& canvas_lyt = std::nullopt)

```

```{doxygenfunction} fiction::sidb::simulation::logic::is_kink_induced_non_operational(const layout& lyt, const std::vector<kitty::dynamic_truth_table>& spec, const is_operational_params& params = {})

```

```{doxygenfunction} fiction::sidb::simulation::logic::is_kink_induced_non_operational(const layout& lyt, const std::vector<kitty::dynamic_truth_table>& spec, const is_operational_params& params, const std::vector<bdl_wire>& input_bdl_wire, const std::vector<bdl_wire>& output_bdl_wire, const std::optional<layout>& canvas_lyt = std::nullopt)

```

```{doxygenfunction} fiction::sidb::simulation::logic::kink_induced_non_operational_input_patterns(const layout& lyt, const std::vector<kitty::dynamic_truth_table>& spec, const is_operational_params& params = {})

```

```{doxygenfunction} fiction::sidb::simulation::logic::kink_induced_non_operational_input_patterns(const layout& lyt, const std::vector<kitty::dynamic_truth_table>& spec, const is_operational_params& params, const std::vector<bdl_wire>& input_bdl_wire, const std::vector<bdl_wire>& output_bdl_wire, const std::optional<layout>& canvas_lyt = std::nullopt)

```

:::

:::{tab-item} Python
:sync: python

```{eval-rst}
.. autoclass:: mnt.pyfiction.sidb.simulation.logic.operational_status
   :members:

.. autoclass:: mnt.pyfiction.sidb.simulation.logic.operational_condition
   :members:

.. autoclass:: mnt.pyfiction.sidb.simulation.logic.operational_analysis_strategy
   :members:

.. autofunction:: mnt.pyfiction.sidb.simulation.logic.is_operational

.. autofunction:: mnt.pyfiction.sidb.simulation.logic.assess_operationality

.. autoclass:: mnt.pyfiction.sidb.simulation.logic.operational_assessment
   :members:

.. autoclass:: mnt.pyfiction.sidb.simulation.logic.operational_assessment_for_input
   :members:

.. autoclass:: mnt.pyfiction.sidb.simulation.logic.operational_condition_positive_charges
   :members:

.. autoclass:: mnt.pyfiction.sidb.simulation.logic.is_operational_params_termination_condition
   :members:

.. autoclass:: mnt.pyfiction.sidb.simulation.logic.simulation_results_mode
   :members:

.. autofunction:: mnt.pyfiction.sidb.simulation.logic.operational_input_patterns

.. autofunction:: mnt.pyfiction.sidb.simulation.logic.is_kink_induced_non_operational

.. autofunction:: mnt.pyfiction.sidb.simulation.logic.kink_induced_non_operational_input_patterns
```

:::

::::
