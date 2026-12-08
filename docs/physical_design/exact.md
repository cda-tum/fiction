---
file_format: mystnb
kernelspec:
  name: python3
---

(exact)=

# SMT-Based Exact Physical Design

Utilizes the SMT solver [Z3](https://github.com/Z3Prover/z3) to generate minimal FCN gate-level layouts from logic
network specifications under constraints. This approach finds exact results but has a large runtime overhead.

The `timeout` argument sets the search budget in milliseconds. A budget of zero expires immediately.
If Z3 cannot rule out a smaller area or complete a requested optimization, the search can return
`std::nullopt` in C++ or `None` in Python. Constraint generation and model extraction can run past the deadline.

::::{tab-set}
:sync-group: language

:::{tab-item} C++
:sync: cpp

**Header:** `fiction/physical_design/exact.hpp`

```{doxygenenum} fiction::physical_design::technology_constraints
```

```{doxygenstruct} fiction::physical_design::exact_physical_design_params
:members:
```

```{doxygenstruct} fiction::physical_design::exact_physical_design_stats
:members:
```

```{doxygenfunction} fiction::physical_design::exact(const fiction::networks::named_technology_network& ntk, const exact_physical_design_params& ps = {}, exact_physical_design_stats *pst = nullptr)

```

```{doxygenfunction} fiction::physical_design::exact_with_blacklist

```

:::

:::{tab-item} Python
:sync: python

```{eval-rst}
.. autoclass:: mnt.pyfiction.physical_design.technology_constraints
   :members:

.. autoclass:: mnt.pyfiction.physical_design.exact_stats
   :members:
   :undoc-members:

.. autofunction:: mnt.pyfiction.physical_design.exact
```

:::

::::

Python `exact` and `orthogonal` select their output with the keyword-only `layout_type` class,
which defaults to `cartesian_gate_layout`. `exact` also supports shifted Cartesian and hexagonal
layouts; `orthogonal` also supports hexagonal layouts. Non-Cartesian layouts require an explicit
`layout_arrangement`. Pass the exact registered class; subclasses are not supported.

```{code-cell} ipython3
from mnt.pyfiction.layouts import arrangement, hexagonal_gate_layout
from mnt.pyfiction.networks import random_network
from mnt.pyfiction.physical_design import exact

network = random_network(2, 1, 42)
layout = exact(network, layout_type=hexagonal_gate_layout, layout_arrangement=arrangement.EVEN_ROW)
assert layout is not None and layout.get_arrangement() == arrangement.EVEN_ROW
```
