(ct-domain)=

# Critical Temperature Domain

The critical temperature domain extends the {ref}`operational domain <opdom>`: it uses the same five
strategies to sample the parameter space and additionally stores the critical temperature of each
operational point. Non-operational points are stored with a critical temperature of 0 K.

::::{tab-set}
:sync-group: language

:::{tab-item} C++
:sync: cpp

**Header:** `fiction/technology/sidb/simulation/logic/critical_temperature_domain.hpp`

The functions take `operational_domain_params` and `operational_domain_stats`. The `confidence_level` and
`max_temperature` of the parameters control the critical temperature computation, and
`num_simulator_invocations` includes its simulations. The operational domain sketch (`FILTER_ONLY`) is
rejected with `std::invalid_argument`: the critical temperature of every point the filters accept is
computed by simulation, so the sketch would save nothing.

```{doxygenclass} fiction::sidb::simulation::logic::critical_temperature_domain
:members:
```

```{doxygenfunction} fiction::sidb::simulation::logic::critical_temperature_domain_grid_search(const layout& lyt, const std::vector<kitty::dynamic_truth_table>& spec, const operational_domain_params& params = {}, operational_domain_stats* stats = nullptr)

```

```{doxygenfunction} fiction::sidb::simulation::logic::critical_temperature_domain_random_sampling(const layout& lyt, const std::vector<kitty::dynamic_truth_table>& spec, const std::size_t samples, const operational_domain_params& params = {}, operational_domain_stats* stats = nullptr)

```

```{doxygenfunction} fiction::sidb::simulation::logic::critical_temperature_domain_adaptive_sampling(const layout& lyt, const std::vector<kitty::dynamic_truth_table>& spec, const std::size_t samples, const operational_domain_params& params = {}, operational_domain_stats* stats = nullptr)

```

```{doxygenfunction} fiction::sidb::simulation::logic::critical_temperature_domain_flood_fill(const layout& lyt, const std::vector<kitty::dynamic_truth_table>& spec, const std::size_t samples, const operational_domain_params& params = {}, operational_domain_stats* stats = nullptr)

```

```{doxygenfunction} fiction::sidb::simulation::logic::critical_temperature_domain_contour_tracing(const layout& lyt, const std::vector<kitty::dynamic_truth_table>& spec, const std::size_t samples, const operational_domain_params& params = {}, operational_domain_stats* stats = nullptr)

```

:::

:::{tab-item} Python
:sync: python

The functions take the keyword options of the operational domain functions, plus `confidence_level`
and `max_temperature`. The operational domain sketch (`FILTER_ONLY`) raises `ValueError`.

Use `coordinates, operational, kelvin = domain.to_numpy()` to retrieve all sampled points.
Select `coordinates[operational]` and `kelvin[operational]` together. A temperature
of zero alone does not determine operational status.

```{eval-rst}
.. autoclass:: mnt.pyfiction.sidb.simulation.logic.critical_temperature_domain
   :members:

.. autofunction:: mnt.pyfiction.sidb.simulation.logic.critical_temperature_domain_grid_search

.. autofunction:: mnt.pyfiction.sidb.simulation.logic.critical_temperature_domain_random_sampling

.. autofunction:: mnt.pyfiction.sidb.simulation.logic.critical_temperature_domain_adaptive_sampling

.. autofunction:: mnt.pyfiction.sidb.simulation.logic.critical_temperature_domain_flood_fill

.. autofunction:: mnt.pyfiction.sidb.simulation.logic.critical_temperature_domain_contour_tracing
```

:::

::::
