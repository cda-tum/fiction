(magcad-scerpa)=

# QLL Layouts for MagCAD and SCERPA

The QLL writer exports QCA and molQCA layouts as `MolFCN` cells. For molQCA simulation in SCERPA,
each regular cell's type supplies its clock phase. QCA layouts use the phase assigned to the cell's clock zone.

For ToPoliNano and MagCAD, the writer exports iNML magnets and named input and output pins.
Place iNML input pins on the left border and output pins on the right border before exporting.
If a pin is on the wrong border or in the interior, the writer raises `std::invalid_argument` in C++ or `ValueError` in Python.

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
