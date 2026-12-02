# Getting started

The _fiction_ framework provides a stand-alone CLI tool as well as a C++20 header-only library and a Python module which
can be used in external projects. Additionally, we provide an experimentation playground that can be used to quickly
prototype new ideas or script evaluations.

We are continuously testing on Ubuntu, macOS, and Windows with multiple compilers and various Python versions.
See the badges in the README file for more information.

CI builds every commit in Debug and Release with the following combinations. Any C++20 compiler should work; these are
the ones we verify.

| Platform                     | Compilers                                    |
| ---------------------------- | -------------------------------------------- |
| Ubuntu 24.04 (x86-64)        | GCC 13, GCC 14, Clang 18                     |
| Ubuntu 24.04 (ARM64)         | Clang 20                                    |
| Ubuntu 26.04 (x86-64)        | GCC 15, Clang 20, Clang 22                   |
| Ubuntu 26.04 (ARM64)         | Clang 22                                    |
| macOS 15 (ARM64)             | Apple Clang                                  |
| Windows Server 2025 (x86-64) | MSVC `v143`, `ClangCL`                       |
| Windows 11 (ARM64)           | MSVC                                        |

Native Windows ARM64 wheels support CPython 3.11–3.15 and free-threaded CPython 3.15.
Install with `pip install mnt.pyfiction` from a native ARM64 Python and run `fiction --help` to check the installation.

## Quick Start

To help you getting started with _fiction_, pick the interface that best fits your use case:

| Goal                                   | Recommended Path          | Section                                  |
| -------------------------------------- | ------------------------- | ---------------------------------------- |
| Try the tool immediately               | 🐍 `pip install`          | {ref}`CLI (pip) <cli-pip>`               |
| Run the CLI without installing Python  | 🐳 Docker CLI image       | {ref}`CLI (Docker) <cli-docker>`         |
| Develop the C++ library                | 💻 Native build           | {ref}`Building from source <cli-source>` |
| Integrate into a C++ project           | 📚 Header-only library    | {ref}`C++ Library <header-only>`         |
| Script / notebooks / rapid prototyping | 🐍 Python bindings (PyPI) | {ref}`Python Bindings <python-bindings>` |

For a full CLI command list or API reference, see the respective documentation sections.

<span id="cli"></span>

(cli-pip)=

## CLI (pip)

The `fiction` command-line interface is part of the `mnt.pyfiction` Python package:

```console
$ pip install mnt.pyfiction
$ fiction
```

Type `help` at the prompt for the list of commands, or run a flow without entering the shell:

```console
$ fiction -c "read c17.v; ortho; cell; write_qca c17.qca"
```

See {ref}`cli` for the full user guide.

(cli-docker)=

## CLI (Docker)

This is the fastest zero-install path. We release pre-built images of the latest CLI
on [Docker Hub](https://hub.docker.com/r/mawalter/fiction). Make sure you
have [Docker installed](https://docs.docker.com/get-docker/) on your local system.

Pull the latest image:

```console
$ docker pull mawalter/fiction:latest
```

Run the interactive CLI session:

```console
$ docker run --rm -it mawalter/fiction
```

Internally, the repository lives at `/app/fiction`.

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
sudo apt-get install build-essential cmake ninja-build python3 python3-dev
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

Use {ref}`CLI (pip) <cli-pip>` to install the `fiction` shell from the Python package.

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
#include <fiction/...>
```

Symbols live in namespaces that mirror the directory tree, so a header under
`fiction/technology/sidb/simulation/engines/` declares into
`fiction::sidb::simulation::engines`. `fiction/technology/` itself adds no namespace
level: its subdirectories map straight to `fiction::fcn`, `fiction::qca`,
`fiction::inml`, and `fiction::sidb`.

(python-bindings)=

## Python Bindings

Ideal for notebooks, exploratory scripts, and integration with Python tooling.

Install the library from PyPI:

```console
$ pip install mnt.pyfiction
```

Import what you need from the submodule that mirrors its C++ namespace:

```python
from mnt.pyfiction.layouts import cartesian_layout
```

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

```python
from mnt.pyfiction.sidb.simulation.engines import quickexact
from mnt.pyfiction.synthesis import and_or_not, technology_mapping

result = quickexact(layout, base=2, mu_minus=-0.32, epsilon_r=5.6, lambda_tf=5.0)
mapped = technology_mapping(network, **and_or_not())
```

Gate-set factories return dictionaries typed as `TechnologyMappingOptions`, whose keys match `technology_mapping`.

SiDB computational inputs use the scalar keywords `base`, `mu_minus`, `epsilon_r`, and `lambda_tf`.
`base` must be 2 or 3, `mu_minus` must be finite, and `epsilon_r` must be positive and finite.
`lambda_tf` must be positive; positive infinity selects the unscreened model.
`sidb_simulation_parameters` describes physical model data returned by `result.simulation_parameters`
and `potential_landscape.params()`. Its keyword-only constructor uses `base_number`, `mu_minus`,
`relative_permittivity`, and `screening_distance`; algorithms do not accept this object as an option.

### Virtual Environment Setup

In order to set up a virtual environment on UNIX-like systems, you can use the following commands:

```console
$ python3 -m venv venv
$ source venv/bin/activate
```

If you are using Windows, you can use the following commands instead:

```console
$ python3 -m venv venv
$ venv\Scripts\activate.bat
```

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
`nox -s stubs` to regenerate the `.pyi` files under `python/mnt/pyfiction/` and commit them.

:::{note}
The bindings are built with [nanobind](https://github.com/wjakob/nanobind), which (unlike the previous
[pybind11](https://github.com/pybind/pybind11)-based setup) is resolved as an installed Python package rather
than fetched by CMake. When configuring the `pyfiction` preset directly (e.g. for IDE-based iteration, outside
of `pip install`), make sure the Python interpreter CMake picks up has `nanobind` installed — the project's
`uv`-managed virtual environment already does, so pass
`-DPython_EXECUTABLE=<path_to_repo>/.venv/bin/python3` (or the equivalent `.venv\Scripts\python.exe` on
Windows) if CMake would otherwise pick up a different interpreter.

The preset uses `Release` to match the packaged `nanobind-backend` ABI on MSVC.
:::

:::{note}
nanobind is used in _split mode_: the extension contains no nanobind library code and resolves it at import time
from the separate `nanobind-backend` package, which is therefore a runtime dependency of `mnt.pyfiction`.
Ordinary CPython uses one `cp311-abi3` wheel per platform. Free-threaded CPython 3.15 uses a separate
`cp315-abi3t` wheel ([PEP 803](https://peps.python.org/pep-0803/)). CMake rejects free-threaded interpreters
older than 3.15. To verify that all of the native modules load with the GIL disabled, run this command
with the free-threaded interpreter.

```console
python -c "import sys; from mnt.pyfiction import *; assert not sys._is_gil_enabled()"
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

#### SMT-based `exact` P&R

The {ref}`exact placement and routing algorithm <exact>` utilizes the [SMT solver Z3](https://github.com/Z3Prover/z3).
Follow the [installation instructions](https://github.com/Z3Prover/z3/blob/master/README-CMake.md) and call
`sudo make install` to install headers, scripts, and the binary.

:::{note}
Be sure to compile Z3 in **Release mode** to avoid performance issues when running _fiction_'s dependent functions!
This can be achieved by passing `-DCMAKE_BUILD_TYPE=Release` to Z3's `cmake` call.
:::

Finally, before building _fiction_, pass `-DFICTION_Z3=ON` to the `cmake` call. It should be able to find
Z3's include path and link against the binary automatically if installed correctly. Otherwise, you can use
`-DZ3_ROOT=<path_to_z3_root>` to set Z3's root directory that is to be searched for the installed solver.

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

Since all tools were built locally, simply delete the git folder cloned initially to uninstall this project.
