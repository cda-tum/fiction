# Potential Landscape

The potential landscape stores the static electrostatics of one layout and parameter set: SiDB pair distances and
potentials, defect and external potentials, and charge transition thresholds. Simulations share the immutable
landscape across worker threads; it evaluates local potentials, energy, and physical validity for a
`charge_distribution`.

Give each defect with nonzero charge its own positive relative permittivity before simulation.
The landscape ignores defects on SiDB sites. For other charged defects, a missing or zero permittivity
raises `std::invalid_argument` in C++ or `ValueError` in Python. The surface permittivity does not supply
a default. Zero-charge defects can keep the default material parameters.

::::{tab-set}
:sync-group: language

:::{tab-item} C++
:sync: cpp

**Header:** `fiction/technology/sidb/simulation/potential_landscape.hpp`

```{doxygenenum} fiction::sidb::simulation::charge_transition_threshold_bounds
```

```{doxygenclass} fiction::sidb::simulation::potential_landscape
:members:
```

:::

:::{tab-item} Python
:sync: python

```{eval-rst}
.. autoclass:: mnt.pyfiction.sidb.simulation.charge_transition_threshold_bounds
   :members:

.. autoclass:: mnt.pyfiction.sidb.simulation.potential_landscape
   :members:
```

:::

::::
