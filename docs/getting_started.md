---
file_format: mystnb
kernelspec:
  name: python3
---

# Getting started

Install [uv](https://docs.astral.sh/uv/getting-started/installation/) for the Python commands on this page.

(python-quick-start)=

## Quick Start

Try the released Python package from [PyPI](https://pypi.org/project/mnt.pyfiction/). The command prints
the package version.

```console
$ uv run --no-project --with mnt.pyfiction python -c "from mnt import pyfiction; print(pyfiction.__version__)"
```

See {ref}`python-bindings` to add the package to a project, {ref}`cli-docker` to run the released CLI,
or {ref}`header-only` to use the C++ library.

<span id="cli"></span>

(cli-docker)=

## CLI (Docker)

Choose a [Docker Hub release tag](https://hub.docker.com/r/mawalter/fiction/tags) and start the shell.

```console
$ docker run --rm -it mawalter/fiction:v0.8.0
```

Type `help` to list the commands in that release.

(cli-pip)=
(development-cli)=

## Development CLI

From a clone with the {ref}`C++ build tools <cli-source>` and {ref}`Z3 <z3-build-dependency>`,
start the shell.

```console
$ uv run fiction
```

(preview-wheels)=

### Preview wheels

Sign in to GitHub and download the wheel artifact for your platform from a successful
[main CI run](https://github.com/cda-tum/fiction/actions/workflows/ci.yml?query=branch%3Amain).
Extract the wheel that matches your platform and Python variant, then run:

```console
$ uvx --from path/to/mnt_pyfiction-<version>-<tags>.whl fiction
```

Install the wheel with `uv tool install path/to/wheel.whl` to make `fiction` available as a standalone command.

### Export a first layout

Enter this command at the shell prompt in a writable directory to export a 2-to-1 multiplexer for QCADesigner.

```text
generate mux -b 1; ortho; cell; write_qca mux.qca
```

See {ref}`cli` for descriptions and scripting examples.

(development-docker)=

### Build the development image

Run these commands from the repository root to start the development shell in Docker.

```console
$ docker build -t fiction-dev .
$ docker run --rm -it fiction-dev
```

(cli-source)=

## Building from source

Install CMake 3.26 or later, Ninja, and a C++20 toolchain with link-time optimization support for Release.
On Windows with MSVC, use a Visual Studio developer shell. Clone the repository:

```console
$ git clone https://github.com/cda-tum/fiction.git
$ cd fiction
```

(building-tests)=

### Building the tests

```console
$ cmake -S . --preset release
$ cmake --build --preset release --parallel
$ ctest --preset release
```

(cmake-presets)=

### CMake presets

When building tests, use the same preset to configure, build, and run them. Each preset uses its own `build-<preset>` directory.

| Preset | Use |
| --- | --- |
| `release` | Run optimized C++ tests. |
| `debug` | Iterate on C++ tests with precompiled headers. |
| `sanitizers` | Check for memory errors and undefined behavior on Linux and macOS. |
| `coverage` | Collect C++ coverage with GCC and lcov. |
| `experiments` | Build research experiment executables. |
| `pyfiction` | Build the Python extension modules. |
| `lint` | Generate a compilation database for Clang-Tidy. |

See [CMakePresets.json](https://github.com/cda-tum/fiction/blob/main/CMakePresets.json) for preset settings.

### Optional dependencies

(z3-build-dependency)=

#### Z3

The {ref}`exact placement and routing algorithm <exact>` uses Z3. Install the headers and library from a system
package or the [Z3 releases](https://github.com/Z3Prover/z3/releases). Set `Z3_ROOT` to the installation directory if
CMake cannot find Z3. Enable Z3 with `-DFICTION_Z3=ON` for presets that leave it off.

(alglib-build-dependency)=

#### ALGLIB

{ref}`ClusterComplete <clustercomplete>` uses [ALGLIB](https://www.alglib.net). CMake downloads and links it
when a preset or `-DFICTION_ALGLIB=ON` enables it.

(header-only)=

## C++ library

Add _fiction_ as a subdirectory and link it to an existing CMake target.

```cmake
add_subdirectory(fiction)
target_link_libraries(fanfiction PRIVATE libfiction)
```

Use the namespaced target when consuming an installed package.

```cmake
find_package(fiction CONFIG REQUIRED)
target_link_libraries(fanfiction PRIVATE fiction::libfiction)
```

Browse the {doc}`layout reference <layouts/layouts>` for headers and examples.

(python-bindings)=

## Python bindings

The bindings require CPython 3.11 or later. Run `uv init --bare` first if your project has no `pyproject.toml`.

```console
$ uv add mnt.pyfiction
```

The [PyPI guide](https://pypi.org/project/mnt.pyfiction/#description) covers the released API.
Use a checkout or a {ref}`preview wheel <preview-wheels>` for examples that use the development API.
The example below connects an input and output through a wire with 2DDWave clocking.

```{code-cell} ipython3
from mnt.pyfiction.layouts import cartesian_gate_layout

layout = cartesian_gate_layout((3, 1), "2DDWave")
signal = layout.create_pi("a", (0, 0))
wire = layout.create_buf(signal, (1, 0))
layout.create_po(wire, "f", (2, 0))
phases = [layout.get_clock_number((x, 0)) for x in range(3)]
assert phases == [0, 1, 2]
print(f"Clock phases along the wire: {phases}")
```

See the {doc}`gate-level layout guide <layouts/gate_layout>` for layout operations. Python algorithms accept keyword-only options and use the C++ defaults for omitted arguments. See the {doc}`SiDB simulation example
<technology/sidb/simulation/engines/example>` for a parameterized call.

### GIL handling

The bindings release the global interpreter lock during substantial native work and acquire it when a callback
enters Python. Use independent objects or a lock when threads share layouts, networks, iterators, or statistics.
This also applies to copies that share storage and read-only operations that update traversal state.
Callbacks may read their arguments. They must avoid other native objects the algorithm is using.

Concurrent `next()` calls on a BDL iterator consume distinct patterns.
Use a lock when mixing iteration with snapshots or cursor changes.

(development-setup)=

## Development setup

For Python or CLI work, install the {ref}`C++ build tools <cli-source>` and {ref}`Z3 <z3-build-dependency>`,
then run `uv sync` from the checkout. Install the formatting and lint hooks before committing.

```console
$ uv tool install --upgrade prek
$ prek install
```

(bindings-architecture)=
(building-python-bindings)=

### Building the Python bindings

The [binding developer guide](https://github.com/cda-tum/fiction/tree/main/bindings) covers binding layout, direct CMake
builds, and stub generation. See {doc}`contributing` for tests, code review, and documentation builds.

### Building experiments

Install {ref}`Z3 <z3-build-dependency>` and build an experiment by target name.

```console
$ cmake -S . --preset experiments
$ cmake --build --preset experiments --target libfiction_demo
```

The `test/benchmark` directory contains Catch2 microbenchmarks. Enable them with `-DFICTION_BENCHMARK=ON`.
