(defect_influence)=

# Defect Influence

::::{tab-set}
:sync-group: language

:::{tab-item} C++
:sync: cpp

**Header:** `fiction/technology/sidb/simulation/defects/defect_influence.hpp`

```{doxygenstruct} fiction::sidb::simulation::defects::defect_influence_params
:members:
```

```{doxygenenum} fiction::sidb::simulation::defects::defect_influence_status

```

```{doxygenclass} fiction::sidb::simulation::defects::defect_influence_domain
:members:
```

```{doxygenstruct} fiction::sidb::simulation::defects::defect_influence_stats
:members:
```

```{doxygenfunction} fiction::sidb::simulation::defects::defect_influence_grid_search(const layout& lyt, const std::vector<kitty::dynamic_truth_table>& spec, const defect_influence_params& params = {}, const std::size_t step_size = 1, defect_influence_stats* stats = nullptr)

```

```{doxygenfunction} fiction::sidb::simulation::defects::defect_influence_grid_search(const layout& lyt, const defect_influence_params& params = {}, const std::size_t step_size = 1, defect_influence_stats* stats = nullptr)

```

```{doxygenfunction} fiction::sidb::simulation::defects::defect_influence_random_sampling(const layout& lyt, const std::vector<kitty::dynamic_truth_table>& spec, const std::size_t samples, const defect_influence_params& params = {}, defect_influence_stats* stats = nullptr)

```

```{doxygenfunction} fiction::sidb::simulation::defects::defect_influence_random_sampling(const layout& lyt, const std::size_t samples, const defect_influence_params& params = {}, defect_influence_stats* stats = nullptr)

```

```{doxygenfunction} fiction::sidb::simulation::defects::defect_influence_quicktrace(const layout& lyt, const std::vector<kitty::dynamic_truth_table>& spec, const std::size_t samples, const defect_influence_params& params = {}, defect_influence_stats* stats = nullptr)

```

```{doxygenfunction} fiction::sidb::simulation::defects::defect_influence_quicktrace(const layout& lyt, const std::size_t samples, const defect_influence_params& params = {}, defect_influence_stats* stats = nullptr)

```

**Header:** `fiction/technology/sidb/simulation/defects/defect_clearance.hpp`

```{doxygenstruct} fiction::sidb::simulation::defects::defect_clearance
:members:
```

```{doxygenfunction} fiction::sidb::simulation::defects::calculate_defect_clearance

```

:::

:::{tab-item} Python
:sync: python

Use `sites, influential = domain.to_numpy()` to select the sampled lattice sites
that affect the layout with `sites[influential]`. Each site retains the two lattice
coordinates and the basis index. Unvisited sites have no row in either array.

```{eval-rst}
.. autoclass:: mnt.pyfiction.sidb.simulation.defects.defect_influence_status
   :members:

.. autoclass:: mnt.pyfiction.sidb.simulation.defects.defect_influence_domain
   :members:

.. autofunction:: mnt.pyfiction.sidb.simulation.defects.defect_influence_grid_search
```

:::

::::
