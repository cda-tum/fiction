---
file_format: mystnb
kernelspec:
  name: python3
---

# Gate-Level Layouts

Can be used to read gate-level layout files (`.fgl`) as offered by [MNT Bench](https://www.cda.cit.tum.de/mntbench/).

The reader accepts legacy files with maximum-coordinate sizes and version 2 files with size counts.
Version 2 preserves declared PI/PO order, truth-table input indices, manual obstructions, and
whitespace in names. Version 2 accepts complete, acyclic, physically valid layouts. Objects are placed before
their connections are assigned, so file order does not constrain dependency order. A failed read
leaves an existing destination layout unchanged.

::::{tab-set}
:sync-group: language

:::{tab-item} C++
:sync: cpp

**Header:** `fiction/layouts/io/read_fgl_layout.hpp`

```{doxygenfunction} fiction::layouts::io::read_fgl_layout(std::istream& is, const std::string_view& name = "")

```

```{doxygenfunction} fiction::layouts::io::read_fgl_layout(layouts::gate_layout<Geometry>& lyt, std::istream& is)

```

```{doxygenfunction} fiction::layouts::io::read_fgl_layout(const std::string_view& filename, const std::string_view& name = "")

```

```{doxygenfunction} fiction::layouts::io::read_fgl_layout(layouts::gate_layout<Geometry>& lyt, const std::string_view& filename)

```

```{doxygenclass} fiction::layouts::io::fgl_parsing_error
:members:
```

:::

:::{tab-item} Python
:sync: python

```{eval-rst}
.. autofunction:: mnt.pyfiction.layouts.io.read_fgl_layout

.. autoclass:: mnt.pyfiction.layouts.io.fgl_parsing_error
   :members:
```

:::

::::

Python selects the FGL output representation with a keyword-only registered class. The file
supplies the layout arrangement. Pass the exact registered class; subclasses are not supported.

Write a routed signal to FGL and reload it as an odd-row hexagonal layout. Follow the
output's driver back through the wire to verify that the file preserves the connection.

```{code-cell} ipython3
from pathlib import Path
from tempfile import TemporaryDirectory

from mnt.pyfiction.layouts import arrangement, hexagonal_gate_layout, layout_input_port
from mnt.pyfiction.layouts.io import read_fgl_layout, write_fgl_layout

original = hexagonal_gate_layout(arrangement.ODD_ROW, (3, 3), "ROW")
signal = original.create_pi("a", (0, 0))
wire = original.create_buf(signal, (0, 1))
original.create_po(wire, "f", (0, 2))

with TemporaryDirectory() as directory:
    filename = str(Path(directory) / "layout.fgl")
    write_fgl_layout(original, filename)
    layout = read_fgl_layout(filename, layout_type=hexagonal_gate_layout)

assert layout.get_arrangement() == arrangement.ODD_ROW
signal, output = layout.pi_at(0), layout.pos()[0]
wire = layout.find_object((0, 1))
assert wire is not None
assert layout.source(layout_input_port(output, 0)) == wire
assert layout.source(layout_input_port(wire, 0)) == signal
print(f"{layout.get_name(signal)} -> wire -> {layout.get_name(output)}")
```
