# Exhaustive Ground State Simulation

(quickexact)=

## QuickExact

QuickExact uses automatic base detection by default. Even with `base=2`, it includes positive
charges if the layout and physical parameters allow them. To restrict the search to negative and
neutral charges, set the base to two and turn off `base_number_detection`, as in the
{doc}`worked example <example>`.

::::{tab-set}
:sync-group: language

:::{tab-item} C++
:sync: cpp

**Header:** `fiction/technology/sidb/simulation/engines/quickexact.hpp`

```{doxygenstruct} fiction::sidb::simulation::engines::quickexact_params
:members:
```

```{doxygenfunction} fiction::sidb::simulation::engines::quickexact(const layout& lyt, const quickexact_params& params = {})

```

:::

:::{tab-item} Python
:sync: python

```{eval-rst}
.. autoclass:: mnt.pyfiction.sidb.simulation.engines.automatic_base_number_detection
   :members:

.. autofunction:: mnt.pyfiction.sidb.simulation.engines.quickexact
```

:::

::::

(clustercomplete)=

## ClusterComplete

::::{tab-set}
:sync-group: language

:::{tab-item} C++
:sync: cpp

**Header:** `fiction/technology/sidb/simulation/engines/clustercomplete.hpp`

```{doxygenstruct} fiction::sidb::simulation::engines::clustercomplete_params
:members:
```

```{doxygenfunction} fiction::sidb::simulation::engines::clustercomplete(const layout& lyt, const clustercomplete_params& params = {})

```

:::

:::{tab-item} Python
:sync: python

```{eval-rst}
.. autoclass:: mnt.pyfiction.sidb.simulation.engines.ground_state_space_reporting
   :members:

.. autofunction:: mnt.pyfiction.sidb.simulation.engines.clustercomplete
```

:::

::::

(exgs)=

## ExGS

::::{tab-set}
:sync-group: language

:::{tab-item} C++
:sync: cpp

**Header:** `fiction/technology/sidb/simulation/engines/exhaustive_ground_state_simulation.hpp`

```{doxygenfunction} fiction::sidb::simulation::engines::exhaustive_ground_state_simulation

```

:::

:::{tab-item} Python
:sync: python

```{eval-rst}
.. autofunction:: mnt.pyfiction.sidb.simulation.engines.exhaustive_ground_state_simulation
```

:::

::::
