# Gate-Level Layout

A gate-level layout places logic gates, wires, and primary inputs and outputs on tiles.
It records the connections between them and the clocking scheme. To turn the result
into a cell layout, {doc}`apply a gate library </physical_design/apply_gate_library>`.

(construction-and-capabilities)=

## Place and connect a wire

Place a primary input, a wire, and a primary output on three consecutive tiles of a
2DDWave layout. The wire starts with an empty input. Connect the primary input to port
zero of the wire to complete the path. Query the port to check which object drives it.

::::{tab-set}
:sync-group: language

:::{tab-item} C++
:sync: cpp

```cpp
#include <fiction/layouts/gate_layout.hpp>

#include <cassert>

int main()
{
    fiction::layouts::cartesian_gate_layout lyt{{4, 4}, fiction::layouts::clocking::twoddwave()};
    const auto a = lyt.create_pi("a", {0, 0});
    const auto wire = lyt.create_buf({1, 0});
    lyt.create_po(wire, "f", {2, 0});
    lyt.connect(a, {wire, 0});
    assert(lyt.source({wire, 0}) == a);
}
```

:::

:::{tab-item} Python
:sync: python

```python
from mnt.pyfiction.layouts import cartesian_gate_layout, layout_input_port

lyt = cartesian_gate_layout((4, 4), "2DDWave")
a = lyt.create_pi("a", (0, 0))
wire = lyt.create_buf((1, 0))
lyt.create_po(wire, "f", (2, 0))
port = layout_input_port(wire, 0)
lyt.connect(a, port)
assert lyt.source(port) == a
```

:::

::::

## Edit objects and connections

Use `find_object(tile)` to look up an object's ID and `get_tile(id)` for the reverse lookup.
Moving an object to a free tile preserves its ID and connections. Removing it invalidates
its ID and disconnects its destinations. Each destination keeps its input port numbers.

An input port identifies a destination object and the argument it receives. For example,
`connect(a, {wire, 0})` in C++ replaces the source of the wire's first input with `a`.
To trace connections in the other direction, use `foreach_sink` in C++ or `sinks` in Python.
If one gate receives the same signal at two ports, both are sinks of the source and count toward the source's fanout. Sink order is unspecified.

A layout under construction can contain disconnected inputs, cycles, and objects outside
the frame. Run the {doc}`design-rule checks </verification/design_rule_violations>` to
check placement and clocking. To use the circuit with a logic-network algorithm,
{doc}`extract its network </networks/layout_network_extraction>`. Extraction preserves
primary input order and rejects missing inputs and cycles in an output's dependency cone.

A default layout uses the four-phase OPEN scheme. Replacing the scheme preserves the layout's
{doc}`synchronization delays <clocking_state>`. A delay of zero removes a synchronization element. A manual {doc}`obstruction <obstructions>`
stays on its tile when an object moves away. To count only physical wires, use `num_wires`.
Primary inputs and outputs are counted separately.

## Copy or traverse a layout

A C++ copy, `clone()`, or a Python shallow or deep copy can be edited independently.
Copies preserve the numeric IDs of corresponding objects. An ID carries no layout identity:
`contains` can accept a foreign ID if its slot and generation match. Discard old IDs when
replacing the contents of a layout. After moving a whole C++ layout, use its IDs with the destination.

For C++ object and terminal visitors, collect the IDs first if you need to create or remove
objects or reorder terminals. During connection traversal, keep the traversed object and
its visited connections intact. Primary inputs and outputs have their own declared order, independent of coordinates.
Use `set_input_order` or `set_output_order` with a permutation of all the corresponding
terminals to change it. See {doc}`how interfaces are matched </networks/interface_matching>` when comparing circuits.

## Layout and Object Types

`gate_layout<>` uses Cartesian geometry. For hexagonal and shifted Cartesian layouts,
choose an explicit `arrangement` when you construct the layout.

::::{tab-set}
:sync-group: language

:::{tab-item} C++
:sync: cpp

**Header:** `fiction/layouts/gate_layout.hpp`

```{doxygenstruct} fiction::layouts::layout_object_id
:members:
```

```{doxygenstruct} fiction::layouts::layout_input_port
:members:
```

```{doxygenclass} fiction::layouts::gate_layout
:members:
```

```{doxygentypedef} fiction::layouts::cartesian_gate_layout
```

```{doxygentypedef} fiction::layouts::hexagonal_gate_layout
```

```{doxygentypedef} fiction::layouts::shifted_cartesian_gate_layout
```

:::

:::{tab-item} Python
:sync: python

```{eval-rst}
.. autoclass:: mnt.pyfiction.layouts.layout_object_id
   :members:

.. autoclass:: mnt.pyfiction.layouts.layout_input_port
   :members:

.. autoclass:: mnt.pyfiction.layouts.cartesian_gate_layout
   :members:

.. autoclass:: mnt.pyfiction.layouts.hexagonal_gate_layout
   :members:

.. autoclass:: mnt.pyfiction.layouts.shifted_cartesian_gate_layout
   :members:
```

:::

::::
