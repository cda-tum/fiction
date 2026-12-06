(magcad-scerpa)=

# QLL Layouts for MagCAD and SCERPA

The QLL writer exports QCA and molQCA layouts as `MolFCN` cells. For molQCA simulation in SCERPA,
each regular cell's type supplies its clock phase. QCA layouts use the phase assigned to the cell's clock zone.

For ToPoliNano and MagCAD, the writer exports iNML magnets and named input and output pins.
The writer measures horizontal positions from the leftmost occupied column. Place every iNML input pin
in that column and every output pin `layout.width() - 1` columns to its right.
A misplaced pin raises `std::invalid_argument` in C++ or `ValueError` in Python.

::::{tab-set}
:sync-group: language

:::{tab-item} C++
:sync: cpp

**Header:** `fiction/technology/fcn/io/write_qll_layout.hpp`

```{doxygenconcept} fiction::fcn::io::qll_layout
```

```{doxygenfunction} fiction::fcn::io::write_qll_layout(const Lyt& lyt, std::ostream& os, utils::progress_callback on_progress = {})

```

```{doxygenfunction} fiction::fcn::io::write_qll_layout(const Lyt& lyt, const std::string_view& filename, utils::progress_callback on_progress = {})

```

:::

:::{tab-item} Python
:sync: python

```{eval-rst}
.. autofunction:: mnt.pyfiction.fcn.io.write_qll_layout
```

:::

::::
