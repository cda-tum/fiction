---
file_format: mystnb
kernelspec:
  name: python3
---

# Getting started

(python-quick-start)=

## Quick Start

Install [uv](https://docs.astral.sh/uv/getting-started/installation/) to try the
released Python package from [PyPI](https://pypi.org/project/mnt.pyfiction/):

```console
$ uv run --no-project --python 3.12 --with mnt.pyfiction python -c "from mnt import pyfiction; print(pyfiction.__version__)"
```

This prints the _fiction_ library version. To add the package to your own project,
see {ref}`python-bindings`.
To try the released CLI, run the {ref}`Docker image <cli-docker>`. The [published package guide](https://pypi.org/project/mnt.pyfiction/#description)
describes the release. The examples below use the {ref}`development shell <development-cli>` and
{ref}`Python API <python-bindings>`. For C++ projects, {ref}`link the header-only library <header-only>`
or {ref}`build the tests from source <cli-source>`.

<span id="cli"></span>

(cli-docker)=

## CLI (Docker)

Select a release tag on [Docker Hub](https://hub.docker.com/r/mawalter/fiction/tags). For example:

```console
$ docker run --rm -it mawalter/fiction:v0.8.0
```

Type `help` at the prompt to list the commands in that release.

(cli-pip)=

(development-cli)=

## Development CLI

From a clone with [uv](https://docs.astral.sh/uv/), the {ref}`C++ build tools <cli-source>`, and
{ref}`Z3 development headers and library <z3-build-dependency>`, start the shell with:

```console
$ uv run fiction
```

(preview-wheels)=

### Preview wheels

To run the development shell without compiling C++, download the `cibw-wheels-<runner>` artifact for your
operating system and processor from a [main CI run](https://github.com/cda-tum/fiction/actions/workflows/ci.yml?query=branch%3Amain)
with a successful **Packaging** wheel job for that runner. Sign in to GitHub, find **Artifacts** at the bottom of the run summary,
and download and extract the archive. CI builds for Linux and Windows on x86-64 and ARM64, and for macOS on ARM64.
Choose `cp311-abi3` for ordinary CPython 3.11–3.15, or `cp315-abi3t` for free-threaded CPython 3.15.
On Windows ARM64, select `windows-11-arm`. If the artifact has expired or your
platform has no wheel, build from a checkout or use the {ref}`development Docker image <development-docker>`.

Replace the path below with the extracted wheel's filename. Run the shell in an isolated
tool environment:

```console
$ uvx --from path/to/mnt_pyfiction-<version>-<tags>.whl fiction
```

For a free-threaded wheel, add `--python 3.15t` before `--from`. On Windows ARM64,
use the ARM64 build of uv so it selects a matching interpreter.

### Export a first layout

From either installation, enter this command at the shell prompt in a writable directory to generate a 2-to-1 multiplexer:

```text
generate mux -b 1; ortho; cell; write_qca mux.qca
```

`ortho` places and routes the logic network. `cell` maps its gates to QCA cells, and `write_qca` writes
`mux.qca` in the current directory for use with QCADesigner. See {ref}`cli` for commands and scripting.

(development-docker)=

### Build the development image

For the Python shell described on this page, build the image from the root of a clone of the development branch:

```console
$ docker build -t fiction-dev .
$ docker run --rm -it fiction-dev
```

The shell starts in `/app/fiction`. To keep a layout after a `--rm` session, mount a writable host directory
and write the layout there.

(cli-source)=

## Building from source

When you want to add your own algorithms or contribute to the project, you should build _fiction_ from source.

### Compilation requirements

Clone the repository:

```console
$ git clone https://github.com/cda-tum/fiction.git
$ cd fiction
```

CMake 3.26 or later and a C++20 compiler are required for the C++ build. CMake fetches third-party libraries during
configuration. The Python bindings require CPython 3.11 or newer. CI tests CPython 3.11–3.15 and free-threaded CPython 3.15.

On Ubuntu 24.04 or later, install the build dependencies with:

```text
sudo apt-get install build-essential cmake ninja-build
```

(building-tests)=

### Building the tests

Configure and build with CMake:

```console
$ cmake -S . --preset debug
$ cmake --build --preset debug --parallel
$ ctest --preset debug
```

Several options can be toggled during the build. For a more interactive interface, please refer to `ccmake` for a
full list of supported customizations.

(cmake-presets)=

### CMake Presets

The [CMake presets](https://github.com/cda-tum/fiction/blob/main/CMakePresets.json) use Ninja.
On Windows with MSVC, run the commands from a Visual Studio developer shell for your target architecture.
Each preset configures a separate `build-<preset>` directory.

```console
$ cmake --list-presets
```

| Task | Preset | What it configures |
| --- | --- | --- |
| Iterate on C++ tests | `debug` | Debug tests with precompiled headers and reduced debug information |
| Test optimized C++ code | `release` | Release tests with IPO when supported |
| Check memory errors and undefined behavior | `sanitizers` | Debug tests with ASan and UBSan on Linux and macOS. Z3 and ALGLIB are off by default. |
| Collect C++ coverage | `coverage` | Instrumented Debug tests with Z3 and ALGLIB. CI uses GCC and `lcov`. |
| Build research experiments | `experiments` | Release experiment executables with Z3 and ALGLIB |
| Iterate on Python bindings | `pyfiction` | Release extension modules with Z3, ALGLIB, and [nanobind](https://nanobind.readthedocs.io/) |
| Prepare Clang-Tidy | `lint` | A compilation database for tests, benchmarks, experiments, and bindings. Requires Z3 and nanobind. |

Presets that enable Z3 expect it to be installed. CMake fetches ALGLIB for the presets that enable it.
Use the same preset name for configure and build, and for `ctest` when the preset enables a C++ test workflow.
CTest reports an error if no tests match the selection.
The `sanitizers` preset requires a compiler and runtime that support ASan and UBSan. With `ctest --preset sanitizers`,
UBSan reports cause a test failure by default, and CTest stops after the first failure.

Use `debug` in place of `dev` or `tests-slim`, and `sanitizers` in place of `dev-asan` on Linux or macOS.
If you used `dev-full` or `tests-full`, configure `debug` with `-DFICTION_Z3=ON -DFICTION_ALGLIB=ON` for
solver-enabled tests. Use `experiments` to build experiment executables.

See {ref}`development-cli` to run the `fiction` shell from a checkout or preview wheel.

(header-only)=

## C++ Library

Use _fiction_ as a header-only dependency in your C++ project.

Add _fiction_ as a sub-directory to your CMake project and link against `libfiction` (assuming your project is
called _fanfiction_):

```cmake
add_subdirectory(fiction)
target_link_libraries(fanfiction PRIVATE libfiction)
```

:::{note}
The command `target_link_libraries` must be called after the respective `add_executable` statement that defines
`fanfiction`.
:::

An installed _fiction_ package provides `fiction::libfiction`:

```cmake
find_package(fiction CONFIG REQUIRED)
target_link_libraries(fanfiction PRIVATE fiction::libfiction)
```

_fiction_ installs mockturtle into the same prefix and its package configuration finds it there,
so no extra `CMAKE_PREFIX_PATH` entry is needed for it.

Then include what you need:

```c++
#include <fiction/layouts/clocking_scheme.hpp>
#include <fiction/technology/qca/layout.hpp>
#include <fiction/technology/qca/qca_one_library.hpp>
#include <fiction/technology/qca/io/write_qca_layout.hpp>
```

Symbols live in namespaces that mirror the directory tree, so a header under
`fiction/technology/sidb/simulation/engines/` declares into
`fiction::sidb::simulation::engines`. `fiction/technology/` itself adds no namespace
level: its subdirectories map straight to `fiction::fcn`, `fiction::qca`,
`fiction::inml`, and `fiction::sidb`.

(python-bindings)=

## Python Bindings

To use the released bindings in your own project, run `uv init` in a new project directory
if it has no `pyproject.toml`, then run `uv add mnt.pyfiction`.
The [published package guide](https://pypi.org/project/mnt.pyfiction/#description) covers the released API.

The examples on this site use the development API. To run the example below, save it as
`example.py` in a _fiction_ checkout and run `uv run example.py`. To run it in your own
project, add a {ref}`preview wheel <preview-wheels>` with `uv add path/to/wheel.whl` first.
The example connects an input to an output through a wire. The three tiles advance through
clock phases 0, 1, and 2 under 2DDWave clocking.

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

See the {doc}`gate-level layout guide <layouts/gate_layout>` to inspect and edit connections.

The Python synopsis is modeled after the C++ API to make it feel as familiar as possible. However, all available Python
bindings are additionally documented together with the C++ code on this site to make it easier to get started. For each
module, you can toggle between the two languages using the tabs.

:::{note}
The _fiction_ framework is primarily developed for C++ as a header-only library. The Python bindings are a thin
wrapper around the C++ code. We try our best to keep the bindings in sync with the C++ code, and to expose most of
_fiction_'s functionality in both C++ and Python. This is, unfortunately, not always possible. Should you encounter
features that are not (yet) available in _pyfiction_, please open
an [issue on GitHub](https://github.com/cda-tum/fiction/issues).
:::

### Algorithm Options

Python algorithms accept options as keyword-only arguments. Replace parameter-object construction and
member assignments with keywords on the algorithm call; omitted options use the C++ defaults.
Nested options use their leaf names. Circuit design distinguishes `timeout` from `design_gate_timeout`;
`time_to_solution` distinguishes `timeout` and `on_progress` from `quicksim_timeout` and `quicksim_on_progress`.

Set the screening distance and relative permittivity for a two-SiDB simulation. The two
ground states place a negative charge on either site. The result records the physical values
used by the simulation.

```{code-cell} ipython3
from mnt.pyfiction.sidb import lattice_site, sidb_layout
from mnt.pyfiction.sidb.simulation.engines import automatic_base_number_detection, quickexact

layout = sidb_layout()
layout.assign_sidb(lattice_site(0, 0, 0))
layout.assign_sidb(lattice_site(1, 0, 0))
result = quickexact(
    layout,
    base=2,
    mu_minus=-0.32,
    epsilon_r=6.0,
    lambda_tf=4.0,
    base_number_detection=automatic_base_number_detection.OFF,
)
states = result.groundstates()
assert len(states) == 2 and all(state.num_negative_sidbs() == 1 for state in states)
params = result.simulation_parameters
assert (params.epsilon_r, params.lambda_tf) == (6.0, 4.0)
print(f"{len(states)} ground states at a screening distance of {params.lambda_tf:g} nm")
```

Gate-set factories return dictionaries typed as `TechnologyMappingOptions`, whose keys match `technology_mapping`.
See the {ref}`worked AND mapping example <technology-mapping-example>` for their use.

SiDB computational inputs use the scalar keywords `base`, `mu_minus`, `epsilon_r`, and `lambda_tf`.
`base` must be 2 or 3, `mu_minus` must be finite, and `epsilon_r` must be positive and finite.
`lambda_tf` must be positive; positive infinity selects the unscreened model.
`sidb_simulation_parameters` describes physical model data returned by `result.simulation_parameters`
and `potential_landscape.params()`. Its keyword-only constructor uses `base_number`, `mu_minus`,
`relative_permittivity`, and `screening_distance`; algorithms do not accept this object as an option.

(bindings-architecture)=

### Bindings Architecture

If you want to add or extend Python bindings, the C++ side lives under `bindings/`, the Python package under
`python/mnt/`, and the Python tests under `test/python/`. The bindings use one translation unit per binding, which
keeps compile time and memory usage manageable as the number of bindings grows:

```text
bindings/
├── CMakeLists.txt                                 # one extension module per top-level namespace
├── include/pyfiction/                             # shared type aliases, docstrings, helpers
├── physical_design/
│   ├── register_physical_design.cpp               # NB_MODULE(physical_design, m): register_exact(m), ...
│   └── path_finding/
│       ├── a_star.cpp                             # defines register_a_star(nb::module_&)
│       └── register_path_finding.cpp              # calls register_a_star(m), register_distance(m), ...
├── sidb/
│   ├── register_sidb.cpp                          # NB_MODULE(sidb, m): register_lattice(m), ...
│   └── simulation/engines/
│       ├── quickexact.cpp                         # defines register_quickexact(nb::module_&)
│       └── register_sidb_simulation_engines.cpp   # calls register_quickexact(m), register_quicksim(m), ...
└── ...
python/mnt/pyfiction/
├── __init__.py                                    # loads the submodules lazily
├── physical_design/__init__.pyi, path_finding.pyi # generated stubs
└── ...
```

The Python module tree mirrors the C++ namespaces: `fiction::sidb::simulation::engines::quickexact` is
`mnt.pyfiction.sidb.simulation.engines.quickexact`. Each top-level namespace (`layouts`, `networks`, `synthesis`,
`physical_design`, `verification`, `utils`, `qca`, `mol_qca`, `inml`, `sidb`, `fcn`) is its own extension module.
Each nested namespace is a submodule of it. For example, import the coordinate type with
`from mnt.pyfiction.layouts import coordinate`. The directories under `bindings/`
follow the same tree, so a binding sits in the directory of the namespace it wraps: `a_star.cpp` is under `physical_design/path_finding/`.

Binding files declare `namespace nb = nanobind;` after their includes.
Each leaf `.cpp` file defines public binding helpers with a `register_` prefix (e.g.
`void register_a_star(nb::module_& m)`) that binds a class, function, or related group. Internal template helpers use the same prefix. Each
directory that holds binding sources has exactly one `register_<path>.cpp`, named after the directory, that
forward-declares and calls the binding helpers beside it. Module registries use the same prefix. In a top-level directory, that file holds the
`NB_MODULE` block. The block imports the modules whose types it names in signatures or default arguments, calls the
binding functions of its directory, and creates each nested submodule with `pyfiction::def_submodule` before calling
the submodule's registry.

New source files do not need to be added anywhere manually: `bindings/CMakeLists.txt` collects each module's
sources with `file(GLOB_RECURSE ...)`. Wire the new function into the directory's `register_<path>.cpp`, then run
`uvx nox -s stubs` to regenerate the `.pyi` files under `python/mnt/pyfiction/` and commit them.

(building-python-bindings)=

### Building the Python Bindings

From the checkout, run `uv sync` to build and install the bindings for Python use. To build the
extension modules directly with CMake, for example when iterating in an IDE, sync the build dependencies
and run CMake in the project environment:

```console
$ uv sync --locked --inexact --no-dev --group build --no-install-project
$ uv run --no-sync cmake --preset pyfiction
$ uv run --no-sync cmake --build --preset pyfiction --parallel
```

CMake finds [nanobind](https://github.com/wjakob/nanobind) through the interpreter that uv provides.
The `pyfiction` preset also requires {ref}`Z3 <z3-build-dependency>`.
The preset uses `Release` to match the packaged `nanobind-backend` ABI on MSVC.

:::{note}
nanobind is used in _split mode_: the extension contains no nanobind library code and resolves it at import time
from the separate `nanobind-backend` package, which is therefore a runtime dependency of `mnt.pyfiction`.
Ordinary CPython uses one `cp311-abi3` wheel per platform. Free-threaded CPython 3.15 uses a separate
`cp315-abi3t` wheel ([PEP 803](https://peps.python.org/pep-0803/)). CMake rejects free-threaded interpreters
older than 3.15. From the checkout, verify that all native modules load with the GIL disabled:

```console
$ uv run --isolated --python 3.15t python -c "import sys; from mnt.pyfiction import *; assert not sys._is_gil_enabled()"
```

:::

\---

## Advanced Configuration

### GIL handling

On ordinary CPython, `pyfiction` releases the global interpreter lock (GIL) during substantial native computation, collection
traversal, and file I/O. Other Python threads can run while these calls execute. Small accessors and mutations
retain the GIL because a release would add overhead. Python object construction, imports, and printing also
require the GIL; wrappers release it only around their native work.

Python callbacks passed through nanobind's `std::function` conversion acquire the GIL for each invocation.
Native calls that wait for callback workers release the GIL so those workers can enter Python.

GIL release does not synchronize native objects. Do not access an object from another thread or callback while a
released call uses it. Even read-only operations can update native traversal state. This restriction includes
copies that share native storage and statistics objects supplied to a running algorithm. Use a Python lock around
all such access or pass independent objects. A callback may read its supplied arguments; it must not access other
native objects still in use by the algorithm.

Retaining the GIL in a small accessor or mutation does not protect that object from calls that release the GIL.
On free-threaded CPython, synchronize shared native objects across all threads.

Concurrent `next()` calls on a BDL iterator consume distinct patterns in both interpreter modes.
Use a lock when mixing `next()` with other operations on the same iterator, including snapshots and cursor jumps.

Binding contributors should use `nanobind::call_guard<nanobind::gil_scoped_release>()` for entirely native call
bodies. Mixed wrappers need an inner release scope after Python validation and before Python result construction.
Keep Python-owned objects and callback wrappers alive until the GIL is reacquired. Explain retained-GIL decisions
once per binding group and locally at Python-sensitive boundaries.

### Enabling dependent functions

Some functionalities require the presence of third-party dependencies. In the following, it is discussed how to enable
them.

(z3-build-dependency)=

#### SMT-based `exact` P&R

The {ref}`exact placement and routing algorithm <exact>` uses the SMT solver Z3.
Install the Z3 development headers and library from a system package or the
[Z3 releases](https://github.com/Z3Prover/z3/releases). If you build Z3 from source,
use [Release mode](https://github.com/Z3Prover/z3/blob/master/README-CMake.md).

For C++ builds, enable Z3 with `-DFICTION_Z3=ON` if the preset leaves it off.
CMake can also find Z3 in the `z3-solver` Python package on platforms where the wheel
supplies both the headers and link library. On MSVC, use a Z3 development package that
includes the import library. If CMake cannot find Z3, set the `Z3_ROOT` environment
variable to the installation directory.

#### ALGLIB-dependent `ClusterComplete` exact SiDB simulation

The {ref}`ClusterComplete <clustercomplete>` exact SiDB simulation algorithm relies on functionality offered by
[ALGLIB](https://www.alglib.net) by the ALGLIB Project.
When enabled, it will be downloaded automatically and linked against _fiction_.

To enable it, before building _fiction_, pass `-DFICTION_ALGLIB=ON` to the `cmake` call.

### Building experiments

The `experiments` folder provides a playground for quickly scripting some ideas by plugging algorithms together.
`experiments/libfiction_demo.cpp` demonstrates the usage. Any `*.cpp` file in this folder or its subfolders is
automatically linked against `libfiction` and compiled as a stand-alone binary. Simply add a `main` function and
include the desired header files to get started:

```c++
#include <fiction/technology/qca/layout.hpp>

int main()
{
    fiction::qca::layout layout{};
    layout.assign_cell_type({0, 0}, fiction::qca::cell_type::NORMAL);
    return layout.num_cells() == 1 ? 0 : 1;
}
```

Install Z3 before configuring the `experiments` preset. Build individual experiments by target name:

```console
$ cmake -S . --preset experiments
$ cmake --build --preset experiments --target libfiction_demo
```

### Building tests

See {ref}`building-tests` for the configure, build, and test commands.

### Building code benchmarks

Using `Catch2`'s micro-benchmarking feature, you can compile and run code tests that evaluate the performance of
certain code constructs. The `test/benchmark` folder provides a selection of benchmarks we were running to evaluate
the performance of our code during development. Any `*.cpp` file that is placed in that folder is automatically
linked against _fiction_ and compiled as a stand-alone binary using the following commands:

```console
$ cmake -S . --preset release -DFICTION_BENCHMARK=ON
$ cmake --build --preset release --parallel
$ ctest --preset release
```

To time ClusterComplete on a Bestagon crossing and diagonal wires, run the tagged Catch2 cases.
Add `-DFICTION_ENABLE_JEMALLOC=ON` at configure time to compare allocators.

```console
$ cmake -S . --preset release -DFICTION_BENCHMARK=ON -DFICTION_ALGLIB=ON
$ cmake --build --preset release --target bench_simulation --parallel
$ ./build-release/test/benchmark/bench_simulation "[benchmark][clustercomplete]"
```

### Noteworthy CMake options

The following CMake options are available which have a potential positive impact on the build process, debugging
attempts, or performance of the resulting binaries:

- `-DFICTION_ENABLE_IPO=ON`: Enable IPO/LTO to improve performance of resulting binaries on some systems.
- `-DFICTION_ENABLE_PCH=ON`: Enable precompiled headers (PCH) for the test suite to speed up compilation.
  The `debug` preset turns this on. On Windows, add `sloppiness = pch_defines,time_macros` to your
  ccache configuration, or ccache will stop caching the compilations that use the PCH.
- `-DFICTION_LIGHTWEIGHT_DEBUG_BUILDS=ON`: Cut debug information down to `-g1` and disable inlining. This is by far
  the largest single lever on Debug build cost. The `debug` preset enables it.
- `-DFICTION_ENABLE_SANITIZER_ADDRESS=ON`: Enable the address sanitizer to detect memory issues.
- `-DFICTION_ENABLE_SANITIZER_LEAK=ON`: Enable the leak sanitizer to detect memory leaks.
- `-DFICTION_ENABLE_SANITIZER_UNDEFINED=ON`: Enable the undefined behavior sanitizer to detect undefined behavior.
- `-DFICTION_ENABLE_SANITIZER_THREAD=ON`: Enable the thread sanitizer to detect multithreading-related problems.
- `-DFICTION_ENABLE_SANITIZER_MEMORY=ON`: Enable the memory sanitizer to detect uninitialized reads.
- `-DFICTION_ENABLE_JEMALLOC=ON`: Enable the usage of jemalloc by Jason Evans to speed up `malloc` in parallelized processes.
- `-DFICTION_ENABLE_TIME_TRACE=ON`: Emit Clang `-ftime-trace` compilation profiles to find out where build time goes.

#### Profiling compilation time

_fiction_ is header-only and template-heavy, so a translation unit's build time is dominated by the headers it pulls in
and the templates it instantiates. `-DFICTION_ENABLE_TIME_TRACE=ON` makes Clang write a `.json` profile next to
every object file. [ClangBuildAnalyzer](https://github.com/aras-p/ClangBuildAnalyzer) aggregates those into a ranking
of the most expensive headers, template instantiations, and functions:

```console
$ cmake -S . --preset debug -DCMAKE_CXX_COMPILER=clang++ -DFICTION_ENABLE_TIME_TRACE=ON
$ cmake --build --preset debug
$ ClangBuildAnalyzer --all build-debug trace.bin
$ ClangBuildAnalyzer --analyze trace.bin
```

The option is Clang-only; it warns and does nothing on GCC and MSVC. Combine it with `-DFICTION_ENABLE_CACHE=OFF`, as
a ccache hit produces no profile.

#### Usage of jemalloc

While enabling jemalloc through the above CMake is not beneficial to every application (and may add runtime due to overhead), it can bring significant runtime improvements to some applications. In particular, it is recommended to use jemalloc for parallelized applications in which allocations are predominantly non-ephemeral.

:::{note}
Windows users need to install jemalloc manually. It can be done by following [these steps](https://github.com/jemalloc/jemalloc/blob/dev/INSTALL.md#building-for-windows).
:::

### Uninstall

Run `uv remove mnt.pyfiction` from the project where you added the dependency.
For a local CMake test build, the build outputs are in `build-<preset>` inside the checkout.
