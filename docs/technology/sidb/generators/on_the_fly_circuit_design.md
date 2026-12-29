---
file_format: mystnb
kernelspec:
  name: python3
---

(on_the_fly_design)=

# On-the-Fly SiDB Circuit Design

(placed-and-routed-layouts)=

## Placed and Routed Layouts

The circuit designer implements each tile of a hexagonal gate-level layout with SiDBs.
The input must be placed and routed with port orientations supported by the Bestagon skeletons.
Convert Cartesian layouts with {ref}`hexagonalization` before designing the SiDB circuit.

The default search uses exhaustive gate design with one canvas SiDB and stops at the first
solution. Crossings and double wires use predefined implementations when possible.
The required number of canvas SiDBs depends on the gates; the example uses three with QuickCell.
The returned layout can be exported as SVG or SiQAD SQD.

The circuit's `timeout` covers all gate designs. Set `design_gate_params.operational_params.timeout` in C++
or `design_gate_timeout` in Python for a shorter per-gate limit. Both use milliseconds; see {ref}`sidb_timeouts` for defaults and limits.

```{code-cell} ipython3
:tags: [remove-cell]
:name: design-circuit
from pathlib import Path
from tempfile import TemporaryDirectory

from mnt.pyfiction.layouts import arrangement, hexagonal_gate_layout
from mnt.pyfiction.sidb import sidb_dot_tag, site_at_row
from mnt.pyfiction.sidb.generators import (
    design_sidb_gates_mode,
    on_the_fly_sidb_circuit_design,
)
from mnt.pyfiction.sidb.io import read_sqd_layout, write_sqd_layout

layout = hexagonal_gate_layout(arrangement.EVEN_ROW, (3, 3, 1), "ROW", "AND")
a = layout.create_pi("a", (0, 0, 0))
b = layout.create_pi("b", (1, 0, 0))
gate = layout.create_and(a, b, (1, 1, 0))
layout.create_po(gate, "f", (0, 2, 0))

circuit = on_the_fly_sidb_circuit_design(
    layout,
    design_mode=design_sidb_gates_mode.QUICKCELL,
    base=2,
    canvas=(site_at_row(26, 19), site_at_row(32, 26)),
    number_of_canvas_sidbs=3,
    timeout=60_000,
)
with TemporaryDirectory() as directory:
    filename = str(Path(directory) / "and.sqd")
    write_sqd_layout(circuit, filename)
    restored = read_sqd_layout(filename)

assert restored.num_dots() > 0
assert sorted(restored.sidbs()) == sorted(circuit.sidbs())
for tag in (sidb_dot_tag.INPUT, sidb_dot_tag.OUTPUT):
    terminals = restored.dots_with_tag(tag)
    assert terminals and sorted(terminals) == sorted(circuit.dots_with_tag(tag))
print(f"Restored {restored.num_dots()} SiDBs with their input and output tags")
```

::::{tab-set}
:sync-group: language

:::{tab-item} C++
:sync: cpp

**Header:** `fiction/technology/sidb/generators/on_the_fly_circuit_design.hpp`

```{doxygenclass} fiction::sidb::generators::unsuccessful_gate_design_error
:members:
```

```{doxygenstruct} fiction::sidb::generators::on_the_fly_circuit_design_params
:members:
```

```{doxygenfunction} fiction::sidb::generators::on_the_fly_circuit_design

```

:::

:::{tab-item} Python
:sync: python

The Python call accepts `hexagonal_gate_layout` and returns `sidb_layout`.
The call leaves its input unchanged and releases the GIL during circuit design.
An unsupported gate type or orientation raises `ValueError`; an unsuccessful gate search
raises `RuntimeError`. This interface does not accept defective surfaces or logic networks.

The example places a two-input AND gate on a single layer of a 3 × 3 even-row hexagonal layout.
QuickCell searches a 7 × 8 site canvas and simulates the surviving gate candidates with
negative and neutral charge states. The SQD round trip checks the dot positions and terminal
tags in the assembled layout. To keep the SQD file, write it to a path outside the temporary directory.
The `PRUNING_ONLY` mode skips operational simulation, so it does not verify the designed gates' functionality.

```{literalinclude} on_the_fly_circuit_design.md
:language: python
:start-after: :name: design-circuit
:end-before: ```
```

```{eval-rst}
.. autoclass:: mnt.pyfiction.sidb.generators.sidb_complex_gate_design_policy
   :members:

.. autofunction:: mnt.pyfiction.sidb.generators.on_the_fly_sidb_circuit_design
```

:::

::::

(defective-surfaces)=

## Defective Surfaces

The C++ interface for defective surfaces requires Z3 and a named technology network (`fiction::networks::named_technology_network`).
Convert other network types with `fiction::synthesis::convert_network<fiction::networks::named_technology_network>` before circuit design.
The circuit designer excludes gate-tile combinations whose skeletons overlap neutral defects,
then uses `exact` for placement and routing. The gate designer
implements the placed tiles while accounting for the surface's defects.

If gate design fails, the algorithm blacklists the failing gate-tile-port combination and retries
placement and routing. It raises `unsuccessful_pr_error` when no placement is possible.

**Header:** `fiction/technology/sidb/generators/on_the_fly_circuit_design.hpp`

```{doxygenclass} fiction::sidb::generators::unsuccessful_pr_error
:members:
```

```{doxygenstruct} fiction::sidb::generators::on_the_fly_circuit_design_on_defective_surface_params
:members:
```

```{doxygenstruct} fiction::sidb::generators::on_the_fly_circuit_design_on_defective_surface_stats
:members:
```

```{doxygenfunction} fiction::sidb::generators::on_the_fly_circuit_design_on_defective_surface

```
