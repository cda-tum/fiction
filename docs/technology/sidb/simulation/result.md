# Simulation Result

A simulation result holds the layout, the physically valid charge distributions the engine found,
and the algorithm name, runtime, and physical parameters.

`groundstates()` returns the distinct charge distributions at the lowest energy in the result.
{ref}`QuickSim <quicksim>` can miss a lower-energy state or another state at the same energy.
To check whether it found every ground state, compare its result with an exact simulation of the
same layout and physical parameters using {doc}`is_ground_state`.

::::{tab-set}
:sync-group: language

:::{tab-item} C++
:sync: cpp

**Header:** `fiction/technology/sidb/simulation/result.hpp`

```{doxygenstruct} fiction::sidb::simulation::result
:members:
```

:::

:::{tab-item} Python
:sync: python

```{eval-rst}
.. autoclass:: mnt.pyfiction.sidb.simulation.sidb_simulation_result
   :members:
```

:::

::::
