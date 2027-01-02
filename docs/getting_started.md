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

See {ref}`python-bindings` to add the package to a project, {ref}`cli-uv` to run the CLI,
or {ref}`header-only` to use the C++ library.

<span id="cli"></span>

(cli-pip)=
(cli-uv)=

## CLI (uv)

The CLI ships with the Python package from version 0.9.0. Start it from
[PyPI](https://pypi.org/project/mnt.pyfiction/) without a permanent installation.

```console
$ uvx --from mnt.pyfiction fiction
```

Install it to make `fiction` available as a standalone command. Run `uv tool upgrade mnt-pyfiction` to update it.

```console
$ uv tool install mnt.pyfiction
$ fiction
```

Type `help` to list the commands. For operational domain plots, install `"mnt.pyfiction[plot]"` instead.

### Export a first layout

Enter this command at the shell prompt in a writable directory to export a 2-to-1 multiplexer for QCADesigner.

```text
generate mux -b 1; ortho; cell; write_qca mux.qca
```

See {ref}`cli` for descriptions and scripting examples.

(cli-docker)=

## CLI (Docker)

Choose a [Docker Hub release tag](https://hub.docker.com/r/mawalter/fiction/tags) and start the shell.

```console
$ docker run --rm -it mawalter/fiction:v0.9.0
```

Type `help` to list the commands in that release.

(development-cli)=

## Development CLI

Use a source build or a {ref}`preview wheel <preview-wheels>` to try unreleased changes. From a clone with the
{ref}`C++ build tools <cli-source>` and {ref}`Z3 <z3-build-dependency>`, start the shell.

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
For plots, append `[plot]` to the wheel path and quote it.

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

### Build dependencies

(alglib-build-dependency)=

#### ALGLIB

CMake downloads and links the [ALGLIB C++ Free Edition](https://www.alglib.net/download.php) for
{ref}`ClusterComplete <clustercomplete>` in every build. ALGLIB uses the GNU GPL version 2 or later.
The C++ installation includes the license texts in `share/licenses/fiction/alglib`. Python wheels include
them in `mnt/pyfiction/licenses/alglib`.

On Windows, use MSVC or ClangCL. When relocating an installed _fiction_ package, keep its ALGLIB files in the same prefix.

(z3-build-dependency)=

#### Z3 (optional)

The {ref}`exact placement and routing algorithm <exact>` uses Z3. Enable it with `-DFICTION_Z3=ON` if the preset
leaves it off. Install Z3 4.8.5 or later with headers and a link library from a system package or the
[Z3 releases](https://github.com/Z3Prover/z3/releases). With MSVC, use a development package that includes a
matching import library.

Set `Z3_ROOT` to the installation directory if CMake cannot find Z3. CMake can also use `z3-solver` from the
Python environment it detects when the package includes compatible headers and a link library.

### Noteworthy CMake options

Pass these options when configuring a build.

| Option | Use |
| --- | --- |
| `-DFICTION_ENABLE_PCH=ON` | Precompile headers for C++ tests on supported compilers. The `debug` preset enables it. |
| `-DFICTION_LIGHTWEIGHT_DEBUG_BUILDS=ON` | Reduce Debug build memory use. The `debug` preset enables it. |
| `-DFICTION_ENABLE_CACHE=ON` | Use ccache or sccache with Ninja. Enabled by default when a cache is available. |
| `-DFICTION_ENABLE_SANITIZER_ADDRESS=ON` | Detect invalid memory access. |
| `-DFICTION_ENABLE_SANITIZER_LEAK=ON` | Detect memory leaks on supported toolchains. |
| `-DFICTION_ENABLE_SANITIZER_UNDEFINED=ON` | Detect undefined behavior. |
| `-DFICTION_ENABLE_SANITIZER_THREAD=ON` | Detect data races. Use a separate build from AddressSanitizer or LeakSanitizer. |
| `-DFICTION_ENABLE_SANITIZER_MEMORY=ON` | Detect uninitialized reads with Clang and instrumented dependencies. |
| `-DFICTION_ENABLE_JEMALLOC=ON` | Link jemalloc. See {ref}`jemalloc`. |
| `-DFICTION_ENABLE_TIME_TRACE=ON` | Record Clang compilation times. See {ref}`clang-time-trace`. |

On Windows, when using ccache with precompiled headers, set `sloppiness = pch_defines,time_macros` and
`keep_comments_cpp = true` in your ccache configuration.

(clang-time-trace)=

#### Profiling compilation time

Use a fresh build directory so Clang compiles each file and writes its trace. Disable the compiler cache for that
build. [ClangBuildAnalyzer](https://github.com/aras-p/ClangBuildAnalyzer) aggregates the traces.

```console
$ cmake -S . --preset debug -B build-debug-trace -DCMAKE_CXX_COMPILER=clang++ -DFICTION_ENABLE_TIME_TRACE=ON -DFICTION_ENABLE_CACHE=OFF
$ cmake --build build-debug-trace --parallel
$ ClangBuildAnalyzer --all build-debug-trace trace.bin
$ ClangBuildAnalyzer --analyze trace.bin
```

(jemalloc)=

#### Usage of jemalloc

On Linux and macOS, the build uses an installed jemalloc package if CMake finds one. Otherwise, it builds
jemalloc with Bash, Autotools, and Make. On Windows, install a jemalloc package that provides a CMake package
configuration and add its installation prefix to `CMAKE_PREFIX_PATH` if needed.

Compare allocators on the same workload. The {ref}`benchmark example <building-code-benchmarks>` shows how to
run the ClusterComplete cases.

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

The installed target links the graph-coloring archive automatically. If the package was built
with `FICTION_Z3=ON`, the consuming project also needs a {ref}`Z3 installation <z3-build-dependency>`.
Set `Z3_ROOT` when configuring that project if CMake cannot locate Z3.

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

(building-code-benchmarks)=

### Building code benchmarks

The `test/benchmark` directory contains Catch2 microbenchmarks. Enable them with `-DFICTION_BENCHMARK=ON`.
To run the ClusterComplete benchmarks, pass the Catch2 tag filter.

```console
$ cmake -S . --preset release -DFICTION_BENCHMARK=ON
$ cmake --build --preset release --target bench_simulation --parallel
$ ./build-release/test/benchmark/bench_simulation "[benchmark][clustercomplete]"
```

To compare jemalloc with the default allocator, repeat the build and benchmark with `-DFICTION_ENABLE_JEMALLOC=ON`.
