---
file_format: mystnb
kernelspec:
  name: python3
---

# Gate-Level Layout

A gate-level layout places logic gates, wires, and primary inputs and outputs on tiles.
It records the connections between them and the clocking scheme. To turn the result
into a cell layout, {doc}`apply a gate library </physical_design/apply_gate_library>`.

(construction-and-capabilities)=

## Construct a gate layout

Place a primary input, a wire, and a primary output on three consecutive tiles of a
2DDWave layout. The wire starts with an empty input. Connect the primary input to port
zero of the wire to complete the path. Query the port to check which object drives it.

```{code-cell} ipython3
:tags: [remove-cell]
:name: connect-input

from mnt.pyfiction.layouts import cartesian_gate_layout, layout_input_port

lyt = cartesian_gate_layout((4, 4), "2DDWave")
a = lyt.create_pi("a", (0, 0))
wire = lyt.create_buf((1, 0))
lyt.create_po(wire, "f", (2, 0))
port = layout_input_port(wire, 0)
lyt.connect(a, port)
assert lyt.source(port) == a
```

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

```{literalinclude} gate_layout.md
:language: python
:start-after: :name: connect-input
:end-before: ```
```

:::

::::

## Edit objects and connections

Use `find_object(tile)` to look up an object's ID and `get_tile(id)` for the reverse lookup.
Moving an object to a free tile preserves its ID and connections. Removing it invalidates
its ID and disconnects its destinations. Each destination keeps its input port numbers.
Placing an object on a tile that another object occupies raises `std::invalid_argument` in C++
or `ValueError` in Python.

An input port identifies a destination object and the argument it receives. For example,
`connect(a, {wire, 0})` in C++ replaces the source of the wire's first input with `a`.
An input index outside the object's arity raises `std::out_of_range` in C++ or `IndexError` in Python.
To trace connections in the other direction, use `foreach_sink` in C++ or `sinks` in Python.
If one gate receives the same signal at two ports, both are sinks of the source and count toward the source's fanout. Sink order is unspecified.

A layout under construction can contain disconnected inputs, cycles, and objects outside
the frame. Run the {doc}`design-rule checks </verification/design_rule_violations>` to
check placement and clocking. To use the circuit with a logic-network algorithm,
{doc}`extract its network </networks/layout_network_extraction>`. Extraction preserves
primary input order and rejects missing inputs and cycles in an output's dependency cone.

A default layout uses the four-phase OPEN scheme. A {doc}`synchronization delay <clocking_state>` extends
the Hold phase of a clock zone and changes which neighbors clocked traversal can reach.
The circuit still represents combinational logic. Replacing the scheme
preserves these delays, and assigning zero removes a synchronization element.

A manual {doc}`obstruction <obstructions>` stays on its tile when an object moves away.
Clearing it leaves any gate or wire in place, so an occupied tile still reports as obstructed.
Use `is_wire` and `num_wires` for physical wires.
The identity-function test `is_buf` also returns true for primary inputs and outputs.

### Try an edit on a copy

Disconnect a wire on a cloned layout and move it to a new tile. The manual obstruction stays at its
original position, and the original layout retains the connection.

```{code-cell} ipython3
:tags: [remove-cell]
:name: edit-copy

from mnt.pyfiction.layouts import cartesian_gate_layout, layout_input_port

original = cartesian_gate_layout((3, 2))
input_signal = original.create_pi("a", (0, 0))
wire = original.create_buf(input_signal, (1, 0))
port = layout_input_port(wire, 0)
edited = original.clone()
edited.obstruct_coordinate((1, 0))
edited.disconnect(port)
edited.move_object(wire, (1, 1))
edited.assign_synchronization_element((1, 1), 2)

assert edited.source(port) is None and original.source(port) == input_signal
assert edited.is_obstructed_coordinate((1, 0))
assert edited.get_synchronization_element((1, 1)) == 2
```

::::{tab-set}
:sync-group: language

:::{tab-item} C++
:sync: cpp

```cpp
#include <fiction/layouts/gate_layout.hpp>

#include <cassert>

int main()
{
    fiction::layouts::cartesian_gate_layout original{{3, 2}};
    const auto input = original.create_pi("a", {0, 0});
    const auto wire = original.create_buf(input, {1, 0});
    auto edited = original.clone();
    edited.obstruct_coordinate({1, 0});
    edited.disconnect({wire, 0});
    edited.move_object(wire, {1, 1});
    edited.assign_synchronization_element({1, 1}, 2);

    assert(!edited.source({wire, 0}) && original.source({wire, 0}) == input);
    assert(edited.is_obstructed_coordinate({1, 0}));
    assert(edited.get_synchronization_element({1, 1}) == 2);
}
```

:::

:::{tab-item} Python
:sync: python

```{literalinclude} gate_layout.md
:language: python
:start-after: :name: edit-copy
:end-before: ```
```

:::

::::

## Copy or traverse a layout

A C++ copy, `clone()`, or a Python shallow or deep copy can be edited independently.
Copies preserve the numeric IDs of corresponding objects. Use an ID with the layout that issued it
or a copy that still contains the corresponding object. `contains` can accept an unrelated layout's
ID if its slot and generation match. Discard old IDs when
replacing the contents of a layout. After moving a whole C++ layout, use its IDs with the destination.

C++ object and terminal visitors allow edits to coordinates, names, clocking, and obstructions.
Their callbacks must not create or remove objects, reorder terminals, or replace the whole layout.
For these edits, collect the IDs and wait until traversal finishes.
A full `foreach_object` traversal scans one bitmap word per 64 retained slots and visits every live object.
For $H$ allocated object slots and $L$ live objects, traversal takes $O(\lceil H/64\rceil + L)$ time
and constant auxiliary space, excluding the callback. Removing objects leaves their slots available
for reuse, so a layout can have far fewer live objects than allocated slots.

In `foreach_fanin`, keep the destination object and all of its input connections.
In `foreach_sink` and `foreach_fanout`, keep the source object and all of its sink connections.
These callbacks can create or remove unrelated objects while preserving those connections.

Primary inputs and outputs have their own declared order, independent of coordinates.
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
