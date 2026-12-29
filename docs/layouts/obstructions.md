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

Block a tile on the straight path between two coordinates. The shortest route grows
from three to five steps because it must detour around the blocked tile.

```{code-cell} ipython3
:tags: [remove-cell]
:name: obstruct-coordinate
from mnt.pyfiction.layouts import cartesian_layout, coordinate, obstructions
from mnt.pyfiction.physical_design.path_finding import a_star, yen_k_shortest_paths

lyt = cartesian_layout((4, 4))
start, end = (0, 1), (3, 1)
direct = a_star(lyt, start, end)
blocked = obstructions()
site = coordinate(1, 1)
blocked.obstruct_coordinate(site)
paths = yen_k_shortest_paths(lyt, start, end, 3, obstructions=blocked)

assert paths and all(site not in path for path in paths)
assert len(direct) == 4 and len(paths[0]) == 6
print(f"Shortest route: {len(direct) - 1} steps unblocked, {len(paths[0]) - 1} with the detour")
```

::::{tab-set}
:sync-group: language

:::{tab-item} C++
:sync: cpp

**Header:** `fiction/layouts/obstructions.hpp`

```cpp
using grid = fiction::layouts::cartesian_layout;
grid lyt{{4, 4}};
const grid::coordinate start{0, 1}, end{3, 1};
const auto direct = fiction::physical_design::path_finding::a_star(lyt, {start, end});
fiction::layouts::obstructions blocked;
blocked.obstruct_coordinate({1, 1});
const auto paths = fiction::physical_design::path_finding::yen_k_shortest_paths(
    lyt, {start, end}, 3, {}, blocked);
assert(!paths.empty());
assert(direct.size() == 4 && paths.front().size() == 6);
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
