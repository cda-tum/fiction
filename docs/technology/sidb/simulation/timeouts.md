---
file_format: mystnb
kernelspec:
  name: python3
---

(sidb_timeouts)=

# Timeouts

SiDB timeouts use milliseconds: `2**64 - 1` (default) is unlimited; `0` expires immediately.
Nested calls and workers share the enclosing deadline without extending it.

The table names C++ parameter members. Python uses the keyword `timeout` for these bound applications;
circuit design also accepts `design_gate_timeout` for each gate search.

| Application | C++ budget member |
| --- | --- |
| Gate design | `operational_params.timeout` |
| Circuit design, including defect-aware placement and routing | `timeout` |
| Operational checks and input-pattern analysis | `timeout` |
| Operational and critical-temperature domains, physical-validity sweeps | `operational_params.timeout` |
| Critical temperature, defect influence, displacement robustness and fabrication probability | `operational_params.timeout` |
| Operational-domain ratio | `op_domain_params.operational_params.timeout` |
| Population stability and time-to-solution | `timeout` |
| Band-bending resilience | `assess_population_stability_params.timeout` |

Expiration throws `fiction::utils::timeout_error` in C++ or `TimeoutError` in Python,
without publishing partial results or statistics. A completed result is returned even if the
last operation or callback overruns the deadline. Circuit design aborts on a gate timeout;
only a completed, unsuccessful gate search triggers defect-aware placement-and-routing retries.

Finite budgets support QuickExact, ExGS, and QuickSim. ClusterComplete rejects them with
`std::invalid_argument` (`ValueError` in Python). QuickSim's `quicksim_params.timeout` in C++ and
`quicksim_timeout` in Python set a separate per-attempt limit in time-to-solution measurements.

Cancellation is cooperative: individual operations and callbacks can overrun the budget before
the next check, and cleanup callbacks can run afterward. Use a separate process for a hard deadline.

Run a two-point sweep with a five-second budget, then repeat it with a zero budget.
The zero budget exercises the timeout handler independently of machine speed.

```{code-cell} ipython3
:tags: [remove-cell]
:name: timed-search
from mnt.pyfiction.sidb import lattice_site, sidb_dot_tag, sidb_layout
from mnt.pyfiction.sidb.simulation.logic import operational_domain_grid_search, operational_domain_value_range
from mnt.pyfiction.sidb.simulation import sweep_parameter
from mnt.pyfiction.synthesis import create_id_tt

layout = sidb_layout()
for tag, xs in (
    (sidb_dot_tag.INPUT, (0, 2)),
    (sidb_dot_tag.NORMAL, (6, 8, 18)),
    (sidb_dot_tag.OUTPUT, (12, 14)),
):
    for x in xs:
        layout.assign_sidb(lattice_site(x, 0, 0), tag)
spec = [create_id_tt()]

axis = operational_domain_value_range(sweep_parameter.EPSILON_R, 5.5, 5.6, 0.1)
domain = operational_domain_grid_search(layout, spec, base=2, sweep_dimensions=[axis], timeout=5_000)
assert len(domain.values()) == 2
print(f"Classified {len(domain.values())} points")

try:
    operational_domain_grid_search(layout, spec, base=2, sweep_dimensions=[axis], timeout=0)
except TimeoutError:
    print("The sweep timed out")
else:
    raise AssertionError("A zero budget must time out")
```

::::{tab-set}
:sync-group: language

:::{tab-item} C++
:sync: cpp

In the {doc}`logic simulation example <logic/example>`, keep the wire setup through the
last `place` call. Replace the domain search and CSV output with the block below.

```cpp
const std::vector spec{fiction::synthesis::create_id_tt()};
logic::operational_domain_params params{
    .operational_params = {.sim_params = fiction::sidb::model::simulation_parameters{2}, .timeout = 5'000},
    .sweep_dimensions = {{sidb::simulation::sweep_parameter::EPSILON_R, 5.5, 5.6, 0.1}}};
const auto domain = logic::operational_domain_grid_search(wire, spec, params);
assert(domain.size() == 2);

params.operational_params.timeout = 0;
try
{
    static_cast<void>(logic::operational_domain_grid_search(wire, spec, params));
    assert(false && "A zero budget must time out");
}
catch (const fiction::utils::timeout_error&)
{
    std::cout << "The sweep timed out\n";
}
```

:::

:::{tab-item} Python
:sync: python

```{literalinclude} timeouts.md
:language: python
:start-after: :name: timed-search
:end-before: ```
```

:::

::::
