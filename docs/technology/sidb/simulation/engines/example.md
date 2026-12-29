---
file_format: mystnb
kernelspec:
  name: python3
---

# Simulation Engine Example

Simulate three SiDBs with negative and neutral charge states. Turn off QuickExact's automatic
base detection to enforce the two-state model. With detection enabled, QuickExact also finds a
valid distribution with a positive charge on the middle SiDB.

For this layout and these parameters, three charge distributions have a minimum energy of approximately 0 eV.
Each has one negative SiDB and two neutral SiDBs.

```{code-cell} ipython3
:tags: [remove-cell]
:name: simulate-layout
from mnt.pyfiction.sidb import lattice_site, sidb_layout
from mnt.pyfiction.sidb.simulation.engines import automatic_base_number_detection, quickexact

layout = sidb_layout()
for x in range(3):
    layout.assign_sidb(lattice_site(x, 0, 0))
result = quickexact(layout, base=2, mu_minus=-0.25, base_number_detection=automatic_base_number_detection.OFF)
states = result.groundstates()
assert len(states) == 3
assert all(abs(state.energy()) < 1e-12 for state in states)
assert all((state.num_negative_sidbs(), state.num_neutral_sidbs()) == (1, 2) for state in states)
print(len(states), states[0].energy())
```

::::{tab-set}
:sync-group: language

:::{tab-item} C++
:sync: cpp

```cpp
#include <fiction/technology/sidb/layout.hpp>
#include <fiction/technology/sidb/simulation/engines/quickexact.hpp>
#include <cassert>
#include <cmath>
#include <iostream>

int main()
{
    namespace sidb = fiction::sidb;
    sidb::layout layout{};
    for (int x = 0; x < 3; ++x)
    {
        layout.assign_sidb({x, 0, 0});
    }
    using params_type = sidb::simulation::engines::quickexact_params;
    const params_type params{.sim_params = sidb::model::simulation_parameters{2, -0.25},
                             .base_number_detection = params_type::automatic_base_number_detection::OFF};
    const auto result = sidb::simulation::engines::quickexact(layout, params);
    const auto states = result.groundstates();
    assert(states.size() == 3);
    for (const auto& state : states)
    {
        assert(std::abs(state.energy()) < 1e-12);
        assert(state.num_negative_sidbs() == 1 && state.num_neutral_sidbs() == 2);
    }
    std::cout << states.size() << ' ' << states.front().energy() << '\n';
}
```

:::

:::{tab-item} Python
:sync: python

```{literalinclude} example.md
:language: python
:start-after: :name: simulate-layout
:end-before: ```
```

:::

::::
