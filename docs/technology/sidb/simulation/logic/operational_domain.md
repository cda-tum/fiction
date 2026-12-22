---
file_format: mystnb
kernelspec:
  name: python3
mystnb:
  execution_in_temp: false
---

(opdom)=

# Operational Domain Computation

The plots below show the {download}`SiQAD OR gate <../../../../../test/python/resources/siqad_or_gate.sqd>`
with each reconstruction method. QuickExact evaluates the OR truth table with two charge states,
distance-encoded inputs, tolerated kinks, and $\mu^{-} = -0.32\,\mathrm{eV}$. Both $\epsilon_r$ and
$\lambda_{\mathrm{TF}}$ range from 1 to 10 in steps of 0.1; the latter is measured in nm.
Purple marks operational samples, gray marks non-operational samples, and blank areas contain no samples.
Adaptive sampling evaluates 500 distinct points. Random sampling, flood fill and contour tracing
start from 500 random draws, which can include duplicates.
These four methods draw a random seed by default. To repeat a run, set `seed` in C++ or Python, or
`--seed` in the CLI. The CLI log includes the chosen seed. For C++ and Python calls, supply
a seed to replay the selection. With the same build and deterministic simulation settings, changing the worker
count preserves the sampled points. Timing and timeout behavior can vary. Record the compiler and
standard library when comparing runs across builds, as distributions and shuffles can differ.

Run this command from the checkout root to reproduce the grid-search plot. Use
`--algorithm random_sampling`, `adaptive_sampling`, `flood_fill`, or `contour_tracing` with `--samples 500` and a
distinct output filename for the other methods. See {ref}`opdom-plots` for preview-wheel usage.

```bash
uv run --extra plot fiction opdom test/python/resources/siqad_or_gate.sqd --gate or \
    --bdl-wire-distance 1.5 --threads 4 --width 7 --height 5 --dpi 180 \
    --title "SiQAD OR gate: grid search" --plot opdom_siqad_or_grid_search.png
```

```{image} /_static/opdom_siqad_or_grid_search.png
:alt: SiQAD OR gate grid search with every point sampled.
```

Grid search evaluates every point in the grid.

```{image} /_static/opdom_siqad_or_random_sampling.png
:alt: SiQAD OR gate random sampling with isolated samples.
```

Random sampling evaluates isolated points across the grid.

```{image} /_static/opdom_siqad_or_adaptive_sampling.png
:alt: SiQAD OR gate adaptive sampling with samples concentrated in and around the operational region.
```

Adaptive sampling starts with a Latin hypercube design for about a fifth of the budget. Several draws
can map to the same grid point. The sampler spends the remaining budget in up to 16 rounds, updating
the distribution after each round. With deterministic simulations, the worker count only affects
how points in a round are evaluated. Small rounds can leave some workers idle.

Until the sampler finds an operational point, it draws all candidates uniformly. After that, each
candidate has a 10% chance of a uniform draw. The other candidates cluster around known operational
points. Of eight candidates, the sampler chooses the one farthest from its nearest sampled point.
If all eight are known, it scans from a random grid index to the next unknown point.
Distance comparisons can grow quadratically with the sample budget. A budget that covers the
whole grid runs grid search directly and skips candidate selection.

The 10% probability applies to candidates. The fraction of evaluated points drawn uniformly varies
with the domain. A sharper outline of one region can still miss a small, isolated region. Use grid
search when every region must be found.

```{image} /_static/opdom_siqad_or_flood_fill.png
:alt: SiQAD OR gate flood fill with samples covering the operational region.
```

Flood fill expands from operational seeds and retains its initial random samples.

```{image} /_static/opdom_siqad_or_contour_tracing.png
:alt: SiQAD OR gate contour tracing with samples concentrated along the operational boundary.
```

Contour tracing follows the operational boundary and retains its initial random samples.

(nearest-sampled-failure)=

## Measure the nearest sampled failure

After reconstruction, use `domain.nearest_non_operational(target)` to measure the distance to a
sampled failure without further simulation. Supply a `parameter_point` in sweep-axis order. The
result contains the selected point, its signed displacement from the target, and the Euclidean
distance in the original numeric coordinates. The distance combines different units without
rescaling, so use the signed displacement to interpret each axis separately.
If no sampled failure exists, the result is empty
(`std::nullopt` in C++, `None` in Python). Off-grid targets are supported. Sweep resolution and
coverage determine how closely this distance approximates a physical boundary.

The examples use a 12-point grid of the same OR gate. Keep the 1.5 nm BDL wire threshold to
separate its two BDL inputs. From the checkout root, the examples find 7 operational points and
measure from the operational target `(5, 3)` to the sampled failure `(6, 3)`.

```{code-cell} ipython3
:tags: [remove-cell]

import os

os.chdir("../../../../..")
```

```{code-cell} ipython3
:tags: [remove-cell]
:name: nearest-failure
from mnt.pyfiction.sidb.io import read_sqd_layout
from mnt.pyfiction.sidb.simulation.logic import (
    operational_domain_grid_search,
    operational_domain_value_range,
    operational_status,
    parameter_point,
    sweep_parameter,
)
from mnt.pyfiction.synthesis import create_or_tt

gate = read_sqd_layout("test/python/resources/siqad_or_gate.sqd")
domain = operational_domain_grid_search(
    gate,
    [create_or_tt()],
    base=2,
    threshold_bdl_interdistance=1.5,
    sweep_dimensions=[
        operational_domain_value_range(sweep_parameter.EPSILON_R, 5, 7, 1),
        operational_domain_value_range(sweep_parameter.LAMBDA_TF, 3, 6, 1),
    ],
    number_of_threads=1,
    timeout=5_000,
)
target = parameter_point([5, 3])
assert len(domain) == 12
assert domain.values().count(operational_status.OPERATIONAL) == 7
assert domain[target] == operational_status.OPERATIONAL
failure = domain.nearest_non_operational(target)
assert failure is not None
assert failure.point.get_parameters() == [6, 3]
assert failure.displacement == [1, 0]
assert failure.distance == 1
```

::::{tab-set}
:sync-group: language

:::{tab-item} C++
:sync: cpp

```cpp
#include <fiction/synthesis/truth_tables.hpp>
#include <fiction/technology/sidb/io/read_sqd_layout.hpp>
#include <fiction/technology/sidb/simulation/logic/operational_domain.hpp>

#include <cassert>
#include <vector>

int main()
{
    namespace sidb = fiction::sidb;
    namespace logic = sidb::simulation::logic;
    const auto gate = sidb::io::read_sqd_layout("test/python/resources/siqad_or_gate.sqd");
    const logic::operational_domain_params params{
        .operational_params = {.sim_params = sidb::model::simulation_parameters{2},
                               .input_bdl_iterator_params = {.bdl_wire_params = {.threshold_bdl_interdistance = 1.5}},
                               .timeout = 5'000},
        .sweep_dimensions = {{logic::sweep_parameter::EPSILON_R, 5, 7, 1},
                             {logic::sweep_parameter::LAMBDA_TF, 3, 6, 1}},
        .number_of_threads = 1};
    logic::operational_domain_stats stats{};
    const auto domain = logic::operational_domain_grid_search(gate, {fiction::synthesis::create_or_tt()}, params, &stats);
    const logic::parameter_point target{{5, 3}};
    const auto failure = domain.nearest_non_operational(target);
    assert(domain.size() == 12 && stats.num_operational_parameter_combinations == 7);
    assert((failure && failure->point.get_parameters() == std::vector<double>{6, 3}));
    assert((failure->displacement == std::vector<double>{1, 0} && failure->distance == 1));
}
```

:::

:::{tab-item} Python
:sync: python

```{literalinclude} operational_domain.md
:language: python
:start-after: :name: nearest-failure
:end-before: ```
```

:::

::::

## API reference

::::{tab-set}
:sync-group: language

:::{tab-item} C++
:sync: cpp

**Header:** `fiction/technology/sidb/simulation/logic/operational_domain.hpp`

```{doxygenstruct} fiction::sidb::simulation::logic::parameter_point
:members:
```

```{doxygenenum} fiction::sidb::simulation::logic::sweep_parameter

```

```{doxygenclass} fiction::sidb::simulation::logic::operational_domain
:members:
```

```{doxygenstruct} fiction::sidb::simulation::logic::nearest_non_operational_sample
:members:
```

```{doxygenclass} fiction::sidb::simulation::logic::critical_temperature_domain
:members:
```

```{doxygenstruct} fiction::sidb::simulation::logic::operational_domain_value_range
:members:
```

```{doxygenstruct} fiction::sidb::simulation::logic::operational_domain_params
:members:
```

```{doxygenstruct} fiction::sidb::simulation::logic::operational_domain_stats
:members:
```

Five strategies sample the parameter space. Grid search and random sampling place their samples
independently. Adaptive sampling steers its samples towards operational points while spreading them
out. These three accept one or more sweep dimensions. The critical temperature domain offers all five
strategies. Flood fill and contour tracing follow the
shape of the operational region and therefore need a neighborhood to expand over, which requires at
least two dimensions. In two dimensions, contour tracing walks the boundary as a closed curve; in
three or more, where the boundary is a surface, it collects the boundary instead.

Setting `strategy_to_analyze_operational_status` to `FILTER_ONLY` computes the _operational
domain sketch_: each parameter point is classified by filtering alone, without physical simulation.
This is dramatically faster and never rejects a point that is operational, but it does report some
non-operational points as operational. The sketch requires `REJECT_KINKS` and a layout with
`LOGIC` dots, since the filtering steps enumerate the charge configurations of the canvas those
dots define; without either, it is rejected with `std::invalid_argument`.

The sketch combines with any of the five strategies, but pairs best with the exhaustive ones. Grid
search and random sampling place their samples independently of the result, so the sketch simply makes
each of them cheaper. Flood fill and contour tracing instead follow the boundary of the _sketch_
region rather than of the operational region. That is sound, since the former contains the latter, but
it is only useful when the initial random sampling lands inside the region: over a three-dimensional
range, a sample count that suffices in two dimensions frequently misses the region altogether and
returns almost nothing. Where the sketch region does fill the swept range, the frontier never stops
and the flood fill visits every point anyway, at a higher per-point cost than a grid search. Prefer
grid search with the sketch, and raise the sample count substantially before combining the sketch with
flood fill or contour tracing in three dimensions.

```{doxygenfunction} fiction::sidb::simulation::logic::operational_domain_grid_search(const layout& lyt, const std::vector<kitty::dynamic_truth_table>& spec, const operational_domain_params& params = {}, operational_domain_stats* stats = nullptr)

```

```{doxygenfunction} fiction::sidb::simulation::logic::operational_domain_random_sampling(const layout& lyt, const std::vector<kitty::dynamic_truth_table>& spec, const std::size_t samples, const operational_domain_params& params = {}, operational_domain_stats* stats = nullptr)

```

```{doxygenfunction} fiction::sidb::simulation::logic::operational_domain_adaptive_sampling(const layout& lyt, const std::vector<kitty::dynamic_truth_table>& spec, const std::size_t samples, const operational_domain_params& params = {}, operational_domain_stats* stats = nullptr)

```

```{doxygenfunction} fiction::sidb::simulation::logic::operational_domain_flood_fill(const layout& lyt, const std::vector<kitty::dynamic_truth_table>& spec, const std::size_t samples, const operational_domain_params& params = {}, operational_domain_stats* stats = nullptr)

```

```{doxygenfunction} fiction::sidb::simulation::logic::operational_domain_contour_tracing(const layout& lyt, const std::vector<kitty::dynamic_truth_table>& spec, const std::size_t samples, const operational_domain_params& params = {}, operational_domain_stats* stats = nullptr)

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

The same five strategies are available here, for both the operational and the critical
temperature domain. Grid search, random sampling, and adaptive sampling accept one or more sweep
dimensions; flood fill and contour tracing follow the shape of the operational region and
therefore need at least two. In two dimensions, contour tracing walks the boundary as a closed
curve; in three or more, where the boundary is a surface, it collects the boundary instead.

Setting `strategy_to_analyze_operational_status` to `FILTER_ONLY` computes the _operational
domain sketch_, which classifies each parameter point by filtering alone instead of by physical
simulation. It requires `REJECT_KINKS` and a layout with `LOGIC` dots; without either, the
call raises `ValueError`. The sketch pairs best with grid search and random sampling — see the
C++ tab for why combining it with flood fill or contour tracing needs a much higher sample count.

```{eval-rst}
.. autoclass:: mnt.pyfiction.sidb.simulation.logic.sweep_parameter
   :members:

.. autoclass:: mnt.pyfiction.sidb.simulation.logic.parameter_point
   :members:

.. autoclass:: mnt.pyfiction.sidb.simulation.logic.operational_domain
   :members:

.. autoclass:: mnt.pyfiction.sidb.simulation.logic.nearest_non_operational_sample
   :members:

.. autoclass:: mnt.pyfiction.sidb.simulation.logic.critical_temperature_domain
   :members:

.. autoclass:: mnt.pyfiction.sidb.simulation.logic.operational_domain_value_range
   :members:

.. autoclass:: mnt.pyfiction.sidb.simulation.logic.operational_domain_stats
   :members:

.. autofunction:: mnt.pyfiction.sidb.simulation.logic.operational_domain_grid_search

.. autofunction:: mnt.pyfiction.sidb.simulation.logic.operational_domain_random_sampling

.. autofunction:: mnt.pyfiction.sidb.simulation.logic.operational_domain_adaptive_sampling

.. autofunction:: mnt.pyfiction.sidb.simulation.logic.operational_domain_flood_fill

.. autofunction:: mnt.pyfiction.sidb.simulation.logic.operational_domain_contour_tracing

.. autofunction:: mnt.pyfiction.sidb.simulation.logic.critical_temperature_domain_grid_search

.. autofunction:: mnt.pyfiction.sidb.simulation.logic.critical_temperature_domain_random_sampling

.. autofunction:: mnt.pyfiction.sidb.simulation.logic.critical_temperature_domain_adaptive_sampling

.. autofunction:: mnt.pyfiction.sidb.simulation.logic.critical_temperature_domain_flood_fill

.. autofunction:: mnt.pyfiction.sidb.simulation.logic.critical_temperature_domain_contour_tracing
```

:::

::::
