# Simulation Domain

**Header:** `fiction/technology/sidb/simulation/domain.hpp`

```{doxygenclass} fiction::sidb::simulation::domain
:members:
```

The parameter domains, i.e., the {ref}`operational domain <opdom>` and the
{ref}`critical temperature domain <ct-domain>`, map the points of a parameter sweep to their outcomes.

::::{tab-set}
:sync-group: language

:::{tab-item} C++
:sync: cpp

```{doxygenstruct} fiction::sidb::simulation::parameter_point
:members:
```

```{doxygenenum} fiction::sidb::simulation::sweep_parameter

```

```{doxygenclass} fiction::sidb::simulation::parameter_domain
:members:
```

:::

:::{tab-item} Python
:sync: python

```{eval-rst}
.. autoclass:: mnt.pyfiction.sidb.simulation.sweep_parameter
   :members:

.. autoclass:: mnt.pyfiction.sidb.simulation.parameter_point
   :members:
```

:::

::::
