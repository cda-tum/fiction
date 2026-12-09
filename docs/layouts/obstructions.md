---
file_format: mystnb
kernelspec:
  name: python3
---

# Obstructions

Gate and cell layouts expose persistent obstruction methods directly. Occupied tiles or
cells remain obstructed regardless of manual assignments, and a gate layout also treats its
existing signal connections as obstructed. A*, path enumeration, and Yen's algorithm
therefore route around the gates and wires placed on any gate layout. Connections are
directed: blocking `a` to `b` does not block `b` to `a`.

Use standalone `obstructions` data for temporary search constraints. A*, path enumeration, and Yen's
algorithm combine this data with the layout's obstructions without changing either input.
The same data works with bare coordinate grids. Search data contains no layout or occupancy.
`foreach_obstructed_coordinate` and `foreach_obstructed_connection` enumerate manual assignments.
Python exposes these assignments through `obstructed_coordinates()` and `obstructed_connections()`.

```{code-cell} ipython3
:tags: [remove-cell]
:name: obstruct-coordinate
from mnt.pyfiction.layouts import cartesian_layout, coordinate, obstructions
from mnt.pyfiction.physical_design.path_finding import yen_k_shortest_paths

lyt = cartesian_layout((4, 4))
blocked = obstructions()
site = coordinate(1, 1)
blocked.obstruct_coordinate(site)
paths = yen_k_shortest_paths(lyt, (0, 0), (3, 3), 3, obstructions=blocked)
assert paths and all(site not in path for path in paths)
```

::::{tab-set}
:sync-group: language

:::{tab-item} C++
:sync: cpp

**Header:** `fiction/layouts/obstructions.hpp`

```cpp
using grid = fiction::layouts::cartesian_layout;
grid lyt{{4, 4}};
fiction::layouts::obstructions blocked;
blocked.obstruct_coordinate({1, 1});
auto paths = fiction::physical_design::path_finding::yen_k_shortest_paths(
    lyt, {{0, 0}, {3, 3}}, 3, {}, blocked);
```

```{doxygenclass} fiction::layouts::obstructions
:members:
```

:::

:::{tab-item} Python
:sync: python

```{literalinclude} obstructions.md
:language: python
:start-after: :name: obstruct-coordinate
:end-before: ```
```

```{eval-rst}
.. autoclass:: mnt.pyfiction.layouts.obstructions
   :members:
```

:::

::::
