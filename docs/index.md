# Let there be a _fiction_

_fiction_ provides a C++20 header-only library, the `mnt.pyfiction` Python package,
and a command-line interface for Field-coupled Nanocomputing design automation.
Design and inspect QCA, SiDB, and iNML layouts with algorithms for logic synthesis,
placement, routing, clocking, and verification.

(get-started)=

## Start with your task

Install the [Python package](https://pypi.org/project/mnt.pyfiction/) or follow the
{ref}`source-build instructions <cli-source>`. Then choose a starting point:

- {ref}`Run the released CLI <cli-docker>` with Docker, or {ref}`try the development shell <cli-pip>` to export a first QCA layout.
- {ref}`Use the Python bindings <python-bindings>` to work with layouts in scripts and notebooks.
- {ref}`Link the C++ library <header-only>` to use _fiction_ in a CMake project.

## Explore the library

Start with {doc}`layouts <layouts/layouts>` and {doc}`networks <networks/networks>`,
then explore {doc}`synthesis <synthesis/synthesis>`,
{doc}`physical design <physical_design/physical_design>`, and
{doc}`verification <verification/verification>`.
The {doc}`technology reference <technology/technology>` covers FCN, QCA, iNML, and SiDB.
API pages provide C++ and Python tabs where both interfaces exist.

Source code is available on [GitHub](https://github.com/cda-tum/fiction).
For installation options, platform requirements, and development setup, see {doc}`getting_started`.

```{toctree}
:hidden:
:maxdepth: 1
:caption: User Guide

about
getting_started
cli
publications
changelog
acknowledgments
```

```{toctree}
:hidden:
:maxdepth: 1
:caption: API Reference

layouts/layouts
networks/networks
synthesis/synthesis
physical_design/physical_design
verification/verification
technology/technology
utils/utils
```

```{toctree}
:hidden:
:maxdepth: 1
:caption: Development

contributing
tooling
support
```
