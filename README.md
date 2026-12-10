# _fiction_ &ndash; Design Automation for Field-coupled Nanotechnologies

<p align="center">
  <picture>
    <source media="(prefers-color-scheme: dark)" srcset="https://raw.githubusercontent.com/cda-tum/fiction/main/docs/_static/mnt_light.svg" width="320">
    <img src="https://raw.githubusercontent.com/cda-tum/fiction/main/docs/_static/mnt_dark.svg" width="320" alt="Munich Nanotech Toolkit logo">
  </picture>
</p>

<p align="center">
  <a href="https://github.com/cda-tum/fiction/releases"><picture><source media="(prefers-color-scheme: dark)"
    srcset="https://img.shields.io/github/v/release/cda-tum/fiction?label=Release&amp;color=0071b8&amp;style=flat-square&amp;logo=github&amp;logoColor=f0f6fc&amp;labelColor=212830"><img
    src="https://img.shields.io/github/v/release/cda-tum/fiction?label=Release&amp;color=0071b8&amp;style=flat-square&amp;logo=github&amp;logoColor=181717&amp;labelColor=e9eef4" alt="Latest fiction release"></picture></a>
  <a href="https://fiction.readthedocs.io/"><picture><source media="(prefers-color-scheme: dark)"
    srcset="https://img.shields.io/readthedocs/fiction?label=Docs&amp;style=flat-square&amp;logo=readthedocs&amp;logoColor=f0f6fc&amp;labelColor=212830"><img
    src="https://img.shields.io/readthedocs/fiction?label=Docs&amp;style=flat-square&amp;logo=readthedocs&amp;logoColor=000000&amp;labelColor=e9eef4" alt="Documentation build status"></picture></a>
  <a href="https://github.com/cda-tum/fiction/actions/workflows/ci.yml"><picture><source media="(prefers-color-scheme: dark)"
    srcset="https://img.shields.io/github/actions/workflow/status/cda-tum/fiction/ci.yml?branch=main&amp;event=push&amp;label=CI&amp;style=flat-square&amp;logo=githubactions&amp;labelColor=212830"><img
    src="https://img.shields.io/github/actions/workflow/status/cda-tum/fiction/ci.yml?branch=main&amp;event=push&amp;label=CI&amp;style=flat-square&amp;logo=githubactions&amp;labelColor=e9eef4" alt="CI status on main"></picture></a>
  <a href="https://codecov.io/gh/cda-tum/fiction"><picture><source media="(prefers-color-scheme: dark)"
    srcset="https://img.shields.io/codecov/c/github/cda-tum/fiction?label=Coverage&amp;style=flat-square&amp;logo=codecov&amp;labelColor=212830"><img
    src="https://img.shields.io/codecov/c/github/cda-tum/fiction?label=Coverage&amp;style=flat-square&amp;logo=codecov&amp;labelColor=e9eef4" alt="Code coverage"></picture></a>
  <a href="https://github.com/cda-tum/fiction/blob/main/LICENSE.txt"><picture><source media="(prefers-color-scheme: dark)"
    srcset="https://img.shields.io/github/license/cda-tum/fiction?label=License&amp;color=0071b8&amp;style=flat-square&amp;logo=opensourceinitiative&amp;labelColor=212830"><img
    src="https://img.shields.io/github/license/cda-tum/fiction?label=License&amp;color=0071b8&amp;style=flat-square&amp;logo=opensourceinitiative&amp;labelColor=e9eef4" alt="MIT license"></picture></a>
  <a href="https://doi.org/10.48550/arXiv.1905.02477"><picture><source media="(prefers-color-scheme: dark)"
    srcset="https://img.shields.io/static/v1?label=arXiv&amp;message=1905.02477&amp;color=0071b8&amp;style=flat-square&amp;logo=arxiv&amp;logoColor=ff7b72&amp;labelColor=212830"><img
    src="https://img.shields.io/static/v1?label=arXiv&amp;message=1905.02477&amp;color=0071b8&amp;style=flat-square&amp;logo=arxiv&amp;logoColor=b31b1b&amp;labelColor=e9eef4" alt="fiction paper on arXiv"></picture></a>
</p>

<p align="center">
  <picture><source media="(prefers-color-scheme: dark)"
    srcset="https://img.shields.io/badge/Ubuntu-212830?style=flat-square&amp;logo=ubuntu"><img
    src="https://img.shields.io/badge/Ubuntu-e9eef4?style=flat-square&amp;logo=ubuntu" alt="Ubuntu"></picture>
  <picture><source media="(prefers-color-scheme: dark)"
    srcset="https://img.shields.io/badge/macOS-212830?style=flat-square&amp;logo=apple&amp;logoColor=f0f6fc"><img
    src="https://img.shields.io/badge/macOS-e9eef4?style=flat-square&amp;logo=apple&amp;logoColor=000000" alt="macOS"></picture>
  <picture><source media="(prefers-color-scheme: dark)"
    srcset="https://img.shields.io/badge/Windows-212830?logo=data%3Aimage%2Fsvg%2Bxml%3Bbase64%2CPD94bWwgdmVyc2lvbj0iMS4wIiBlbmNvZGluZz0iVVRGLTgiPz4KPHN2ZyB2ZXJzaW9uPSIxLjEiIHZpZXdCb3g9IjAgMCAyMyAyMyIgeG1sbnM9Imh0dHA6Ly93d3cudzMub3JnLzIwMDAvc3ZnIj4KIDxwYXRoIGQ9Ik0xIDFoMTB2MTBIMXoiIGZpbGw9IiNmMzUzMjUiLz4KIDxwYXRoIGQ9Ik0xMiAxaDEwdjEwSDEyeiIgZmlsbD0iIzgxYmMwNiIvPgogPHBhdGggZD0iTTEgMTJoMTB2MTBIMXoiIGZpbGw9IiMwNWE2ZjAiLz4KIDxwYXRoIGQ9Ik0xMiAxMmgxMHYxMEgxMnoiIGZpbGw9IiNmZmJhMDgiLz4KPC9zdmc%2BCg%3D%3D&amp;style=flat-square"><img
    src="https://img.shields.io/badge/Windows-e9eef4?logo=data%3Aimage%2Fsvg%2Bxml%3Bbase64%2CPD94bWwgdmVyc2lvbj0iMS4wIiBlbmNvZGluZz0iVVRGLTgiPz4KPHN2ZyB2ZXJzaW9uPSIxLjEiIHZpZXdCb3g9IjAgMCAyMyAyMyIgeG1sbnM9Imh0dHA6Ly93d3cudzMub3JnLzIwMDAvc3ZnIj4KIDxwYXRoIGQ9Ik0xIDFoMTB2MTBIMXoiIGZpbGw9IiNmMzUzMjUiLz4KIDxwYXRoIGQ9Ik0xMiAxaDEwdjEwSDEyeiIgZmlsbD0iIzgxYmMwNiIvPgogPHBhdGggZD0iTTEgMTJoMTB2MTBIMXoiIGZpbGw9IiMwNWE2ZjAiLz4KIDxwYXRoIGQ9Ik0xMiAxMmgxMHYxMEgxMnoiIGZpbGw9IiNmZmJhMDgiLz4KPC9zdmc%2BCg%3D%3D&amp;style=flat-square" alt="Windows"></picture>
  <a href="https://hub.docker.com/r/mawalter/fiction"><picture><source media="(prefers-color-scheme: dark)"
    srcset="https://img.shields.io/badge/Docker-212830?style=flat-square&amp;logo=docker"><img
    src="https://img.shields.io/badge/Docker-e9eef4?style=flat-square&amp;logo=docker" alt="Docker image"></picture></a>
  <a href="https://pypi.org/project/mnt.pyfiction/"><picture><source media="(prefers-color-scheme: dark)"
    srcset="https://img.shields.io/static/v1?label=PyPI&amp;message=mnt.pyfiction&amp;color=0071b8&amp;style=flat-square&amp;logo=pypi&amp;labelColor=212830"><img
    src="https://img.shields.io/static/v1?label=PyPI&amp;message=mnt.pyfiction&amp;color=0071b8&amp;style=flat-square&amp;logo=pypi&amp;labelColor=e9eef4" alt="mnt.pyfiction on PyPI"></picture></a>
  <a href="https://fiction.readthedocs.io/en/latest/getting_started.html#python-bindings"><picture><source media="(prefers-color-scheme: dark)"
    srcset="https://img.shields.io/python/required-version-toml?tomlFilePath=https%3A%2F%2Fraw.githubusercontent.com%2Fcda-tum%2Ffiction%2Fmain%2Fpyproject.toml&amp;label=Python&amp;style=flat-square&amp;logo=python&amp;labelColor=212830"><img
    src="https://img.shields.io/python/required-version-toml?tomlFilePath=https%3A%2F%2Fraw.githubusercontent.com%2Fcda-tum%2Ffiction%2Fmain%2Fpyproject.toml&amp;label=Python&amp;style=flat-square&amp;logo=python&amp;labelColor=e9eef4" alt="Supported Python versions"></picture></a>
</p>

_fiction_ is a C++20 design automation framework for
[field-coupled nanocomputing (FCN)](https://www.springer.com/de/book/9783662437216).
The [Chair for Design Automation](https://www.cda.cit.tum.de/) at the
[Technical University of Munich](https://www.tum.de/) develops _fiction_ as part of the _Munich Nanotech Toolkit_ (_MNT_).
_fiction_ supports logic synthesis, placement, routing, clocking, verification, and physical simulation.

To this end, most physical design tasks can be performed on generic data structures that abstract from particular
technology or cell design. Using an extensible set of gate libraries, technologies, and cell types, these can easily
be compiled down to any desired FCN technology for physical simulation.

For these use cases, _fiction_ provides
a [C++ header-only library](https://fiction.readthedocs.io/en/latest/getting_started.html#header-only)
as well as [Python bindings](https://fiction.readthedocs.io/en/latest/getting_started.html#python-bindings)
that provide data types and algorithms for recurring tasks, e.g., logic network and layout types on different
abstraction levels, clocking schemes, gate libraries, design automation algorithms, etc. Additionally, _fiction_ comes
with an ABC-like
[CLI tool](https://fiction.readthedocs.io/en/latest/cli.html)
that allows quick access to its core functionality.

<a id="-getting-started"></a>

## Start with your task

Install [mnt.pyfiction](https://pypi.org/project/mnt.pyfiction/) in a virtual environment to use the released Python bindings.
For other installation options, follow the
[source-build instructions](https://fiction.readthedocs.io/en/latest/getting_started.html#cli-source).
Then choose a starting point:

| Task                                    | Start here                                                                     |
| --------------------------------------- | ------------------------------------------------------------------------------ |
| 🐳 **Run the released CLI**             | Start the [Docker CLI](#-cli-docker).                                          |
| 🐍 **Use Python scripts and notebooks** | Install the [Python bindings](#-python-bindings).                              |
| 📐 **Export a first layout**            | Use the [development CLI](#-development-cli) from a checkout or preview wheel. |
| 💻 **Develop the C++ library**          | [Build and run the tests](#-building-from-source).                             |
| 📚 **Integrate into a C++ project**     | Link the [header-only library](#-c-library).                                   |

See the [command-line guide](https://fiction.readthedocs.io/en/latest/cli.html)
for installation paths and command options.

### 🐳 CLI (Docker)

Run the Docker image tagged `latest`. To run a specific release, choose a [version tag](https://hub.docker.com/r/mawalter/fiction/tags).

```bash
docker run --rm -it mawalter/fiction:latest
```

Type `help` inside the shell to list the commands in that release.

<a id="-cli-pip"></a>

### 🐍 Development CLI

Run `uv run fiction` from a checkout with the
[build prerequisites](https://fiction.readthedocs.io/en/latest/getting_started.html#development-cli),
or use a [preview wheel](https://fiction.readthedocs.io/en/latest/getting_started.html#preview-wheels).
Enter this command at the shell prompt to generate a 2-to-1 multiplexer and export its layout for QCADesigner:

```text
generate mux -b 1; ortho; cell; write_qca mux.qca
```

The output is `mux.qca` in the current directory.

### 💻 Building from source

When you want to add your own algorithms or contribute to the project, you should build _fiction_ from source.

Clone the project:

```bash
git clone https://github.com/cda-tum/fiction.git
cd fiction
```

With CMake 3.26 or later, Ninja, and a C++20 compiler, configure, build, and run the C++ tests:

```bash
cmake -S . --preset debug
cmake --build --preset debug --parallel
ctest --preset debug
```

On Windows with MSVC, run these commands in a Visual Studio developer shell.

See the
[contribution guide](https://fiction.readthedocs.io/en/latest/contributing.html)
for development setup and checks. For questions and suggestions, open a
[discussion](https://github.com/cda-tum/fiction/discussions) or an
[issue](https://github.com/cda-tum/fiction/issues).

### 📚 C++ Library

If you want to use _fiction_ as a dependency in your project, use its header-only library.

Add `fiction` as a subdirectory to your CMake project and link against `libfiction` (assuming your project is
called `fanfiction`):

```CMake
add_subdirectory(fiction)
target_link_libraries(fanfiction PRIVATE libfiction)
```

Then include what you need:

```c++
#include <fiction/layouts/clocking_scheme.hpp>
#include <fiction/technology/qca/layout.hpp>
#include <fiction/technology/qca/qca_one_library.hpp>
#include <fiction/technology/qca/io/write_qca_layout.hpp>
```

### 🐍 Python Bindings

Install [uv](https://docs.astral.sh/uv/getting-started/installation/) and try the released
bindings from PyPI:

```bash
uv run --no-project --python 3.12 --with mnt.pyfiction python -c "from mnt import pyfiction; print(pyfiction.__version__)"
```

This prints the _fiction_ library version. To use the bindings in your own uv project,
run `uv add mnt.pyfiction` and execute scripts with `uv run`.
The [published package guide](https://pypi.org/project/mnt.pyfiction/#description) covers the release.

---

## 🧪 Supported Technologies

Physical design in _fiction_ can be performed technology-independently. Only if the resulting layouts are to be
physically simulated is a specific technology implementation required. To this end, _fiction_ supports various FCN
implementations together with gate libraries to compile gate-level layout abstractions down to the cell level.
Additionally, output formats for external physical simulator engines are also supported.

### Quantum-dot Cellular Automata (QCA)

<img src="https://raw.githubusercontent.com/cda-tum/fiction/main/docs/_static/qca_cells.png" alt="QCA cells" align="right" height="70"/>

Gate libraries:

- [QCA ONE](https://doi.org/10.1109/ISCAS.2016.7538997)

File formats:

- `*.qca` for [QCADesigner](https://waluslab.ece.ubc.ca/qcadesigner/)
- `*.qll` for [MagCAD](https://topolinano.polito.it/) and [SCERPA](https://doi.org/10.1109/TCAD.2019.2960360)
- `*.svg` for visual representation

Many thanks to Frank Sill Torres for his support with the QCADesigner format and to Sophia Kuhn for implementing the SVG writer!

### in-plane Nanomagnet Logic (iNML)

<img src="https://raw.githubusercontent.com/cda-tum/fiction/main/docs/_static/nml_cells.png" alt="iNML cells" align="right" height="70"/>

Gate libraries:

- [ToPoliNano](https://topolinano.polito.it/supported-technologies/)

File formats:

- `*.qcc` for [ToPoliNano](https://topolinano.polito.it/)
- `*.qll` for [ToPoliNano & MagCAD](https://topolinano.polito.it/)

Many thanks to Umberto Garlando, Fabrizio Riente, and Giuliana Beretta for their support!

### Silicon Dangling Bonds (SiDBs)

<img src="https://raw.githubusercontent.com/cda-tum/fiction/main/docs/_static/sidb_cells.png" alt="SiDB cells" align="right" height="70"/>

Gate libraries:

- [Bestagon](https://doi.org/10.1145/3489517.3530525)

File formats:

- `*.sqd` for [SiQAD](https://github.com/siqad/siqad)

Many thanks to Samuel Sze Hang Ng for his support!

## ⚙️ Implemented Design Automation Algorithms

The _fiction_ framework provides implementations of state-of-the-art design automation algorithms for FCN technologies.
These algorithms can be used in evaluation scripts to perform logic synthesis, physical design, layout verification, and
physical simulation.

### Logic Synthesis

For logic synthesis, _fiction_ utilizes [ABC](https://github.com/berkeley-abc/abc) and
the [mockturtle library](https://github.com/lsils/mockturtle) that
offer a multitude of logic network types and optimization algorithms. Logic synthesis can be performed in external tools
and resulting Verilog/AIGER/BLIF/... files can be parsed by _fiction_. Alternatively, since _mockturtle_ is included in
_fiction_, synthesis can be applied in the same evaluation script.

### Physical Design

For automatic FCN layout obtainment, _fiction_ provides algorithms that
receive [mockturtle logic networks](https://mockturtle.readthedocs.io/en/latest/implementations.html) as input
specification and output placed, routed, and clocked generic FCN circuits.

<img src="https://raw.githubusercontent.com/cda-tum/fiction/main/docs/_static/compare1.png" alt="QCA Layout" align="right" width="280"/>

Among these algorithms are

- SMT-based [exact placement and routing](https://doi.org/10.23919/DATE.2018.8342060)
- OGD-based [scalable placement and routing](https://doi.org/10.1145/3287624.3287705)
- SAT-based [one-pass synthesis](https://doi.org/10.1145/3394885.3431607)
- SAT-based [multi-path routing](https://doi.org/10.1145/3565478.3572539)
- Graph-oriented [layout design](https://doi.org/10.1109/NANO61778.2024.10628808)

plus several path-finding algorithms that work on generic layouts:

- shortest path via the [A\* algorithm](https://doi.org/10.1109/TSSC.1968.300136)
- _k_ shortest paths via [Yen's algorithm](https://doi.org/10.1287/mnsc.17.11.712)

On top, there is a [hexagonalization algorithm](https://doi.org/10.1109/NANO58406.2023.10231278) to transform Cartesian
layouts suitable for QCA into hexagonal layouts suitable for SiDBs,
and multiple algorithms to optimize gate-level layouts post-placement:

- [post-layout optimization](https://doi.org/10.1145/3611315.3633247)
- [wiring reduction](https://doi.org/10.1145/3649329.3663491)

### Verification

Layout correctness can be [validated](https://fiction.readthedocs.io/en/latest/verification/verification.html)
using

- [Design Rule Violation (DRV)](https://fiction.readthedocs.io/en/latest/verification/verification.html#design-rule-violations-drvs)
  checking
- SAT-based [formal verification](https://doi.org/10.1109/DAC18072.2020.9218641) (equivalence checking)

### Physical Simulation

<img src="https://raw.githubusercontent.com/cda-tum/fiction/main/docs/_static/sidb_simulation.png" alt="SiDB simulation result" align="right" width="270"/>

When a layout is compiled to the cell level via the application of a technology-dependent gate library, it can be
simulated using a physical model. Currently, the following simulation algorithms are implemented in _fiction_:

- Silicon Dangling Bonds (SiDBs)
  - Electrostatic Ground State Simulation
    - [_ClusterComplete_](https://fiction.readthedocs.io/en/latest/technology/sidb/simulation/engines/engines.html#clustercomplete)
    - [_QuickExact_](https://doi.org/10.1109/ASP-DAC58780.2024.10473946)
    - [_QuickSim_](https://doi.org/10.1109/NANO58406.2023.10231266)
    - [Exhaustive _(ExGS)_](https://doi.org/10.14288/1.0392909)
  - [Critical Temperature Simulation](https://doi.org/10.1109/NANO58406.2023.10231259)
  - [Operational Domain Computation](https://doi.org/10.1145/3611315.3633246)

## ⏰ Clocking Schemes

Regular clocking schemes have been proposed in the FCN literature and can be used as floor plans for physical
design. However, sometimes it makes sense to assign clock numbers on the fly. Therefore, _fiction_ supports both
[regular and irregular clocking schemes](https://fiction.readthedocs.io/en/latest/layouts/clocking_scheme.html)
with variable numbers of clock phases: for instance, QCA uses four phases, whereas iNML needs only three.

Built-in schemes are

|                                       [Columnar](https://doi.org/10.1109/5.573740)                                        |                                     [Row](https://doi.org/10.1109/5.573740)                                     |                                  [2DDWave](https://doi.org/10.1109/NANO.2006.1717097)                                   |
| :-----------------------------------------------------------------------------------------------------------------------: | :-------------------------------------------------------------------------------------------------------------: | :---------------------------------------------------------------------------------------------------------------------: |
| <img src="https://raw.githubusercontent.com/cda-tum/fiction/main/docs/_static/columnar.png" alt="Columnar" height="200"/> | <img src="https://raw.githubusercontent.com/cda-tum/fiction/main/docs/_static/row.png" alt="Row" height="200"/> | <img src="https://raw.githubusercontent.com/cda-tum/fiction/main/docs/_static/2ddwave.png" alt="2DDWave" height="200"/> |

|                                [USE](https://doi.org/10.1109/TCAD.2015.2471996)                                 |                              [RES](https://doi.org/10.1080/21681724.2019.1570551)                               |                                [ESR](https://doi.org/10.1007/s10470-020-01760-4)                                |
| :-------------------------------------------------------------------------------------------------------------: | :-------------------------------------------------------------------------------------------------------------: | :-------------------------------------------------------------------------------------------------------------: |
| <img src="https://raw.githubusercontent.com/cda-tum/fiction/main/docs/_static/use.png" alt="USE" height="200"/> | <img src="https://raw.githubusercontent.com/cda-tum/fiction/main/docs/_static/res.png" alt="RES" height="200"/> | <img src="https://raw.githubusercontent.com/cda-tum/fiction/main/docs/_static/esr.png" alt="ESR" height="200"/> |

|                                [CFE](https://doi.org/10.1049/iet-cds.2019.0096)                                 |     [Ripple](https://scholarworks.rit.edu/cgi/viewcontent.cgi?referer=&httpsredir=1&article=8266&context=theses)      |                              [SRS](https://doi.org/10.1080/21681724.2025.2453910)                               |
| :-------------------------------------------------------------------------------------------------------------: | :-------------------------------------------------------------------------------------------------------------------: | :-------------------------------------------------------------------------------------------------------------: |
| <img src="https://raw.githubusercontent.com/cda-tum/fiction/main/docs/_static/cfe.png" alt="CFE" height="200"/> | <img src="https://raw.githubusercontent.com/cda-tum/fiction/main/docs/_static/ripple.png" alt="Ripple" height="200"/> | <img src="https://raw.githubusercontent.com/cda-tum/fiction/main/docs/_static/srs.png" alt="SRS" height="200"/> |

|                                 [BANCS](https://doi.org/10.1109/SBCCI.2018.8533251)                                 |
| :-----------------------------------------------------------------------------------------------------------------: |
| <img src="https://raw.githubusercontent.com/cda-tum/fiction/main/docs/_static/bancs.png" alt="BANCS" height="300"/> |

plus the mentioned irregular open clocking that works via a clock map instead of a regular extrapolated cutout.

## ❎ Wire Crossings

<img src="https://raw.githubusercontent.com/cda-tum/fiction/main/docs/_static/cross.png" alt="Second layer crossing" align="left" width="200"/>

With many FCN technologies considered planar, wire crossings should be minimized if possible. However, there are some
options in QCA where, using a second layer, crossings over short distances and co-planar rotated cells become possible.
As both are just technical implementations of the same concept, _fiction_ supports crossings as wires in a second grid
layer in its data structures for all FCN technologies. They will also be represented as such in corresponding SVG and
QCADesigner output. However, note that it is to be interpreted as the concept of crossings and could also be realized
co-planar.

Wires are only allowed to cross other wires! Wires crossing gates is considered to lead to unstable signals.

## ⏳ Synchronization Elements

<img src="https://raw.githubusercontent.com/cda-tum/fiction/main/docs/_static/se.png" alt="Synchronization element" align="right" width="150"/>

A technology extension proposes to utilize the external clock signal generator in an unconventional way: by creating
further asymmetric clock signals with extended _Hold_ phases that are assigned to specific wire
tiles, [synchronization elements](https://doi.org/10.1109/NANO.2018.8626294) can be created that stall signals over
multiple clock cycles. These artificial latches are able to feed information to any other clock number, but their usage
reduces the overall throughput of the layout. In return, long wire detours for signal synchronization can be prevented.

## 💰 Cost Metrics

Designed layouts can be evaluated with regard to several cost functions. The following metrics are currently
implemented:

Gate-level layouts:

- Circuit dimension in tiles
- Number of gate tiles
- Number of wire tiles
- Number of wire crossings
- Number of [synchronization elements](#-synchronization-elements)
- Critical path
- Throughput
- Bounding box
- Energy dissipation based on a [physical model](https://doi.org/10.1109/TCAD.2018.2789782) (QCA only)

Cell-level layouts:

- Circuit dimension in cells
- Number of cells
- Bounding box
- Area usage in nm²

## 📊 Benchmark Library

To objectively evaluate and compare software and design automation
tools, [MNT Bench](https://www.cda.cit.tum.de/mntbench/) provides gate-level
layouts for various gate libraries and clocking schemes, generated using the latest physical design and
optimization algorithms, with _fiction_ offering the corresponding read and write utilities to generate gate-level
layouts from gate-level layout files (`.fgl`) and vice versa.

Additionally, the [benchmarks](https://github.com/cda-tum/fiction/tree/main/benchmarks) folder contains the function
descriptions of frequently used benchmark sets in Verilog format (`.v`) provided
by [MNT Bench](https://www.cda.cit.tum.de/mntbench/).

<a id="-reference"></a>

## Cite This

Please cite the work that best fits your use case.

### _fiction_ (the tool)

When citing the software itself or results produced with it, cite the _fiction_ paper:

```bibtex
@misc{fiction,
      author = {Walter, Marcel and Wille, Robert and Sill Torres, Frank and Gro{\ss}e, Daniel and Drechsler, Rolf},
      title = {{fiction: An Open Source Framework for the Design of Field-coupled Nanocomputing Circuits}},
      archivePrefix = {arXiv},
      eprint = {1905.02477},
      note = {arXiv:1905.02477},
      year = {2019},
      month = {May}
}
```

### The Munich Nanotech Toolkit (the project)

When discussing the overall MNT project or its ecosystem, cite the MNT paper:

```bibtex
@inproceedings{mnt,
    author = {Walter, Marcel and Drewniok, Jan and Hofmann, Simon and Hien, Benjamin and Wille, Robert},
    title = {{The Munich Nanotech Toolkit (MNT)}},
    booktitle = {IEEE International Conference on Nanotechnology (IEEE NANO)},
    pages = {454--459},
    year = {2024}
}
```

Additionally, many algorithms implemented in _fiction_ have been published individually. For a full list of
publications, please refer to the [documentation](https://fiction.readthedocs.io/en/latest/publications.html).

## 🙏 Acknowledgements

The Munich Nanotech Toolkit has been supported by the Bavarian State Ministry for Science and Arts through the
Distinguished Professorship Program.

<p align="center">
<picture>
<source media="(prefers-color-scheme: dark)" srcset="https://raw.githubusercontent.com/munich-quantum-toolkit/.github/refs/heads/main/docs/_static/logo-tum-dark.svg" width="28%">
<img src="https://raw.githubusercontent.com/munich-quantum-toolkit/.github/refs/heads/main/docs/_static/logo-tum-light.svg" width="28%" alt="TUM Logo">
</picture>
&nbsp;&nbsp;&nbsp;&nbsp;&nbsp; <!-- Non-breaking spaces for spacing -->
<picture>
<img src="https://raw.githubusercontent.com/munich-quantum-toolkit/.github/refs/heads/main/docs/_static/logo-bavaria.svg" width="16%" alt="Coat of Arms of Bavaria">
</picture>
</p>
