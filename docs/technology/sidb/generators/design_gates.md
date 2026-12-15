---
file_format: mystnb
kernelspec:
  name: python3
---

(gate_design)=

# SiDB Gate Designer

Set `operational_params.timeout` in C++ or the `timeout` keyword in Python to limit a gate search in milliseconds. See {ref}`sidb_timeouts`
for defaults, exceptions, and cancellation limits.

To rank every operational design, select `ALL_COMBINATIONS_ENUMERATED` and supply an ordered
list of criteria in `post_design_process`. The built-in criteria rank larger ground-state
energy gaps first. Minimum isolation uses the weakest input. Average isolation uses inputs
with an excited state. A gate with no excited state on any input has infinite isolation.
These criteria require physical simulation with an exact engine. Pruning alone cannot rank gates.
QuickCell simulates its pruning survivors. In exhaustive and random search, `FILTER_ONLY`
skips simulation when the check rejects kinks and the candidate contains logic dots.
Otherwise those searches simulate the candidate and can rank it.

Criteria are applied in list order. A positive `sensitivity` groups scores into intervals
of that width for tie-breaking. Zero sensitivity and the last criterion use exact scores.
Equal final scores have unspecified order. With `OBTAINED_N_SOLUTIONS`, the search stops
after `maximum_number_of_solutions` distinct designs, so the ranking covers the returned
subset. Set `available_threads` to limit search workers, or leave it at zero for automatic selection.
Simulation engines can start additional threads within each search worker.

Random search always uses `maximum_number_of_solutions`, regardless of `termination_cond`.
It stops after finding that many distinct designs or spending `maximal_random_design_attempts`
across all workers. The default requests one gate. A zero solution or attempt limit returns an empty result.
If a search worker or its score function throws, other workers finish their current candidate and stop.
The caller receives the first reported exception after the workers finish.

::::{tab-set}
:sync-group: language

:::{tab-item} C++
:sync: cpp

**Header:** `fiction/technology/sidb/generators/design_gates.hpp`

```{doxygenstruct} fiction::sidb::generators::design_gates_stats
:members:
```

```{doxygenstruct} fiction::sidb::generators::design_gates_params
:members:
```

```{doxygenenum} fiction::sidb::generators::gate_ordering_metric

```

```{doxygenstruct} fiction::sidb::generators::gate_ordering_criterion
:members:
```

```{doxygenfunction} fiction::sidb::generators::ground_state_isolation

```

```{doxygenfunction} fiction::sidb::generators::design_gates(const layout& skeleton, const std::vector<kitty::dynamic_truth_table>& spec, const design_gates_params& params = {}, design_gates_stats* stats = nullptr)

```

:::

:::{tab-item} Python
:sync: python

The Python call releases the GIL and leaves the input skeleton unchanged.

The worked example below sets a five-second gate-search timeout.

```{eval-rst}
.. autoclass:: mnt.pyfiction.sidb.generators.design_sidb_gates_stats
   :members:

.. autoclass:: mnt.pyfiction.sidb.generators.design_sidb_gates_mode
   :members:

.. autoclass:: mnt.pyfiction.sidb.generators.termination_condition
   :members:
   :undoc-members:

.. autofunction:: mnt.pyfiction.sidb.generators.design_sidb_gates

.. autoclass:: mnt.pyfiction.sidb.generators.gate_ordering_criterion
   :members:

.. autoclass:: mnt.pyfiction.sidb.generators.gate_ordering_metric
   :members:
```

:::

::::

## Example

Search for a two-input AND gate by adding one SiDB inside the canvas.
The skeleton supplies the input and output wires. The search returns at least one
operational layout; the number of returned layouts is not fixed.

```{code-cell} ipython3
:tags: [remove-cell]
:name: design-and
from mnt.pyfiction.sidb import lattice_site, sidb_dot_tag, sidb_layout
from mnt.pyfiction.sidb.generators import design_sidb_gates
from mnt.pyfiction.synthesis import create_and_tt

skeleton = sidb_layout()
for tag, sites in (
    (sidb_dot_tag.INPUT, ((0, 0, 1), (2, 1, 1), (20, 0, 1), (18, 1, 1))),
    (sidb_dot_tag.NORMAL, ((4, 2, 1), (6, 3, 1), (14, 3, 1), (16, 2, 1), (10, 9, 1))),
    (sidb_dot_tag.OUTPUT, ((10, 6, 0), (10, 7, 0))),
):
    for site in sites:
        skeleton.assign_sidb(lattice_site(*site), tag)
gates = design_sidb_gates(
    skeleton,
    [create_and_tt()],
    base=2,
    mu_minus=-0.28,
    canvas=(lattice_site(4, 4, 0), lattice_site(14, 5, 1)),
    number_of_canvas_sidbs=1,
    timeout=5_000,
)
assert gates
print(len(gates))
```

::::{tab-set}
:sync-group: language

:::{tab-item} C++
:sync: cpp

```cpp
#include <fiction/technology/sidb/generators/design_gates.hpp>
#include <fiction/technology/sidb/layout.hpp>
#include <fiction/synthesis/truth_tables.hpp>
#include <cassert>
#include <initializer_list>
#include <iostream>

int main()
{
    namespace sidb = fiction::sidb;
    sidb::layout skeleton{};
    const auto place = [&](sidb::dot_tag tag, std::initializer_list<sidb::lattice_site> sites)
    {
        for (const auto& site : sites) { skeleton.assign_sidb(site, tag); }
    };
    place(sidb::dot_tag::INPUT, {{0, 0, 1}, {2, 1, 1}, {20, 0, 1}, {18, 1, 1}});
    place(sidb::dot_tag::NORMAL, {{4, 2, 1}, {6, 3, 1}, {14, 3, 1}, {16, 2, 1}, {10, 9, 1}});
    place(sidb::dot_tag::OUTPUT, {{10, 6, 0}, {10, 7, 0}});
    const sidb::generators::design_gates_params params{
        .operational_params = {.sim_params = sidb::model::simulation_parameters{2, -0.28}, .timeout = 5'000},
        .canvas = {{4, 4, 0}, {14, 5, 1}},
        .number_of_canvas_sidbs = 1};
    const auto gates = sidb::generators::design_gates(skeleton, {fiction::synthesis::create_and_tt()}, params);
    assert(!gates.empty());
    std::cout << gates.size() << '\n';
}
```

:::

:::{tab-item} Python
:sync: python

```{literalinclude} design_gates.md
:language: python
:start-after: :name: design-and
:end-before: ```
```

:::

::::
