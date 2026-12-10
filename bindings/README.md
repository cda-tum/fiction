# Python bindings for the _fiction_ library

This directory contains Python bindings for the _fiction_ library built
with [nanobind](https://github.com/wjakob/nanobind).

## Installation

Install [uv](https://docs.astral.sh/uv/getting-started/installation/) and the
[C++ build tools](../docs/getting_started.md#compilation-requirements). Run `uv sync` from the
repository root to build and install the bindings. The
[build guide](../docs/getting_started.md#building-the-python-bindings) covers direct CMake builds.
See the [contribution guide](../docs/contributing.md) for installing and running prek.

### Running Python tests

A `nox` session is provided to conveniently run the Python tests.

```bash
uvx nox -s tests
```

This installs all dependencies for running the tests in an isolated environment, builds the Python package, and then
runs the tests.

The `minimums` session runs the same tests against the lowest declared direct dependencies instead of the newest
compatible ones, which exercises the lower bounds in `pyproject.toml`. It requires Python 3.11, the oldest version
_fiction_ supports.

```bash
uvx nox -s minimums
```

## Usage

The bindings are available as the Python package `mnt.pyfiction`, with one submodule per C++ namespace:
`fiction::layouts` is `mnt.pyfiction.layouts`, `fiction::sidb::simulation::engines` is
`mnt.pyfiction.sidb.simulation.engines`. Import what you need from its submodule:

```python
from mnt.pyfiction.layouts import cartesian_layout
```

The bindings are documented using [pybind11's mkdoc utility tool](https://github.com/pybind/pybind11_mkdoc). To see
the documentation for a function, simply call `help` on it:

```python
help(cartesian_layout)
```

## Extending the bindings

We try to keep the bindings as close to the C++ API as possible. However, due to language differences, some
functionality might not be available in Python or differ slightly in its syntax compared to its C++ counterpart.

Our goal is to expose as much of _fiction_'s library features in some way in `pyfiction` as well. Therefore, whenever a
new feature is added to the C++ library, please also add the respective bindings here. To not duplicate
docstrings and run out of sync, we use the `pybind11_mkdoc` tool to automatically generate the documentation from the
C++ docstrings.

A few things must be noted when adding new bindings:

- Name C++ binding helpers `register_<name>`, including internal template helpers. Use the same prefix for module registries.

- Do not use `""_a` literals in the bindings. Instead, use `nb::arg` to specify the argument names.
- Regenerate the type stubs with `uvx nox -s stubs` and commit them.
- Do not use `from mnt.pyfiction.<submodule> import *` in the Python code. Instead, use explicit imports like
  `from mnt.pyfiction.layouts import cartesian_layout`. This speeds up the import process and helps narrow down the origin of a
  failing test.

### Docstrings

The auto-generated file `include/pyfiction/pybind11_mkdoc_docstrings.hpp` contains the docstrings extracted from the C++ code.
Since it does not contain include guards, we offer the (manually created)
file `include/pyfiction/documentation.hpp`, which acts as a wrapper around the generated docstrings. Should it be necessary
to adjust certain docstrings for Python bindings, this can be done here.

> ⚠️ **Do not directly include the auto-generated file!** Due to the lack of header guards, it leads to compilation
> errors. Instead, only include `documentation.hpp`.

`pybind11_mkdoc_docstrings.hpp` is committed, and a Doxygen comment you add in `include/fiction/` only reaches
Python once the regenerated file is committed with it. CI's `🐍 Docstrings` job regenerates the header on every
pull request that can affect it and fails when the committed file differs. The job cannot commit the regeneration
for you: it would have to push to your pull request head with a token that starts no workflow run, leaving that
commit without the `🚦 Check` its merge waits for.

So when the check fails, download the `pyfiction-docstrings` artifact from that run, put it in place of
`bindings/include/pyfiction/pybind11_mkdoc_docstrings.hpp`, and commit it. The job summary repeats
these instructions and shows what changed.

You can also regenerate the file locally, which is what CI does. `pybind11_mkdoc` parses with libclang, so it needs
the same include paths, defines, and language standard as the real build. Without them it parses this C++20 code
base as C++11 and silently drops the docstrings that follow anything it cannot parse, such as a `requires` clause.

On Linux, install LLVM 18 and the libclang development package, such as `libclang-18-dev`.
From the repository root, configure the compile database and run the generator with uv.
The Python `clang` package matches libclang 18.

```bash
(
  set -euo pipefail
  uv sync --locked --inexact --no-dev --group build --no-install-project
  uv run --no-sync cmake --preset pyfiction
  mkdoc_flags="$(uv run --no-sync .github/scripts/mkdoc_compile_flags.py build-pyfiction)"
  mkdoc_headers="$(find include/fiction -name "*.hpp" -print | LC_ALL=C sort)"
  LIBCLANG_PATH="$(llvm-config-18 --libdir)/libclang.so" \
  uv run --no-project --with pybind11_mkdoc==3.0.0 --with clang==18.1.8 .github/scripts/generate_docstrings.py \
    -o bindings/include/pyfiction/pybind11_mkdoc_docstrings.hpp \
    -std=c++20 \
    "-resource-dir=$(llvm-config-18 --libdir)/clang/18" \
    ${mkdoc_flags} \
    ${mkdoc_headers}
)
```

Resolve the flags and the header list before the generator runs, as the subshell above does and as CI does. Passing
them inline as `$(...)` hides a failure of either: the generator still runs, just without include paths or without
inputs, and writes a header that is truncated rather than absent. The subshell keeps `set -euo pipefail` from
reaching your interactive shell.

Expect zero parse errors. A drop in the number of generated symbols means the flags did not take effect.

Keep the `sort`. The generator numbers repeated symbol names in the order it meets them, so an unsorted header list
produces a file that disagrees with CI's for no reason other than the order your filesystem reports.
