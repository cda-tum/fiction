---
file_format: mystnb
kernelspec:
  name: python3
---

# Path Finding Example

Find a forward path through a 2DDWave-clocked Cartesian layout. The path includes both
endpoints. Swapping the endpoints leaves no path because every move must advance to
the next clock phase.

```{code-cell} ipython3
:tags: [remove-cell]
:name: find-path
from mnt.pyfiction.layouts import cartesian_gate_layout, coordinate
from mnt.pyfiction.physical_design.path_finding import a_star

layout = cartesian_gate_layout((5, 5), "2DDWave")
start, end = coordinate(0, 0), coordinate(2, 2)
path = a_star(layout, start, end)
assert len(path) == 5
assert path[0] == start and path[-1] == end
assert not a_star(layout, end, start)
```

::::{tab-set}
:sync-group: language

:::{tab-item} C++
:sync: cpp

```cpp
#include <fiction/layouts/gate_layout.hpp>
#include <fiction/layouts/clocking_scheme.hpp>
#include <fiction/physical_design/path_finding/a_star.hpp>
#include <cassert>

int main()
{
    fiction::layouts::cartesian_gate_layout lyt{{5, 5}, fiction::layouts::clocking::twoddwave()};
    const fiction::layouts::cartesian_gate_layout::coordinate start{0, 0}, end{2, 2};
    const auto path = fiction::physical_design::path_finding::a_star(lyt, {start, end});
    assert(path.size() == 5);
    assert(path.front() == start && path.back() == end);
    assert(fiction::physical_design::path_finding::a_star(lyt, {end, start}).empty());
}
```

:::

:::{tab-item} Python
:sync: python

```{literalinclude} example.md
:language: python
:start-after: :name: find-path
:end-before: ```
```

:::

::::
