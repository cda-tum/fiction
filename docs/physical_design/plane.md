---
file_format: mystnb
kernelspec:
  name: python3
mystnb:
  execution_in_temp: false
---

(plane)=

# Planar Placement and Routing

Planar Layout from Network Embedding (PLANE) produces a 2DDWave-clocked gate-level layout without wire
crossings {cite:p}`nano_2025_3`. It places each network level on one anti-diagonal, preserving the node order
within that level.

Balance the network with unified outputs, then run {ref}`planarization <planarization>` to establish the
order and insert fanouts. Keep planarization's default `fanout_degree` of two. A larger value can produce
a node with more than two fanouts, which PLANE rejects. Each node can have at most two nonconstant fanins.

The examples read `benchmarks/TOY/FA.v` from the repository root.
Save the Python example as `example.py` and run `uv run example.py` from that directory.
To use a {ref}`preview wheel <preview-wheels>`, run the command below from the same directory.
Use `--python 3.15t` for a free-threaded wheel.

```console
$ uv run --no-project --isolated --python 3.12 --with path/to/wheel.whl example.py
```

Planarization can duplicate primary inputs. Keep the input mapping so that
{ref}`equivalence checking <equiv>` drives each layout input with its original specification input.
The full adder has three inputs, and its layout has six. The mapped comparison returns `WEAK`
because the layout computes the same sum and carry with a different throughput. Require `STRONG` when
the throughput must also match.

```{code-cell} ipython3
:tags: [remove-cell]

import os

os.chdir("../..")
```

```{code-cell} ipython3
:tags: [remove-cell]
:name: place-full-adder
from mnt.pyfiction.networks.io import read_network
from mnt.pyfiction.physical_design import plane
from mnt.pyfiction.synthesis import network_balancing, planarization
from mnt.pyfiction.verification import eq_type, equivalence_checking

source = read_network("benchmarks/TOY/FA.v")
balanced = network_balancing(source, unify_outputs=True, buffer_constant_outputs=False)
planar, input_mapping = planarization(balanced)
layout = plane(planar)

assert source.num_pis() == 3 and layout.num_pis() == 6
assert layout.num_crossings() == 0
assert equivalence_checking(source, layout, input_mapping=input_mapping) == eq_type.WEAK
```

::::{tab-set}
:sync-group: language

:::{tab-item} C++
:sync: cpp

**Header:** `fiction/physical_design/plane.hpp`

The file reader removes dangling gates. For an in-memory network, use
`mockturtle::cleanup_dangling` before balancing and ranking so every gate has a path to an output.

```cpp
#include <fiction/networks/io/network_reader.hpp>
#include <fiction/networks/views/mutable_rank_view.hpp>
#include <fiction/physical_design/plane.hpp>
#include <fiction/synthesis/network_balancing.hpp>
#include <fiction/synthesis/planarization.hpp>
#include <fiction/types.hpp>
#include <fiction/verification/equivalence_checking.hpp>

#include <cassert>

int main()
{
    using network = fiction::networks::named_technology_network;
    const auto source = fiction::networks::io::read_network<network>("benchmarks/TOY/FA.v");
    const auto balanced = fiction::synthesis::network_balancing<network>(
        source, {.unify_outputs = true, .buffer_constant_outputs = false});
    const fiction::networks::views::mutable_rank_view ranked{balanced};
    const auto [planar, input_mapping] =
        fiction::synthesis::flatten_planarization(fiction::synthesis::planarization(ranked));
    const auto layout = fiction::physical_design::plane(planar);

    assert(source.num_pis() == 3 && layout.num_pis() == 6);
    assert(layout.num_crossings() == 0);
    const auto result = fiction::verification::equivalence_checking(source, layout, {.input_mapping = input_mapping});
    assert(result == fiction::verification::eq_type::WEAK);
}
```

```{doxygenstruct} fiction::physical_design::plane_params
:members:
```

```{doxygenstruct} fiction::physical_design::plane_stats
:members:
```

```{doxygenfunction} fiction::physical_design::plane

```

:::

:::{tab-item} Python
:sync: python

The Python `planarization` binding removes dangling gates before ranking. It raises `ValueError`
if the remaining network is unbalanced or its nonconstant outputs end on different levels.

```{literalinclude} plane.md
:language: python
:start-after: :name: place-full-adder
:end-before: ```
```

```{eval-rst}
.. autoclass:: mnt.pyfiction.physical_design.plane_stats
   :members:

.. autofunction:: mnt.pyfiction.physical_design.plane
```

:::

::::
