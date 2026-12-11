# Python bindings for the _fiction_ library

This directory contains Python bindings for the _fiction_ library built
with [nanobind](https://github.com/wjakob/nanobind).

## Installation

Install the [native build prerequisites](../docs/getting_started.md#building-from-source) and
[Z3](../docs/getting_started.md#z3), then run `uv sync` from the repository root.
See [Getting Started](../docs/getting_started.md#python-bindings) for examples.

Run `uvx nox -s tests` for the Python tests or `uvx nox -s minimums` to check the dependency floors.

## Building with CMake

To build the extension modules directly, sync the build dependencies and use the `pyfiction` preset.

```bash
uv sync --locked --inexact --no-dev --group build --no-install-project
uv run --no-sync cmake --preset pyfiction
uv run --no-sync cmake --build --preset pyfiction --parallel
```

The preset uses Release to match the ABI of the packaged nanobind backend on MSVC.

## Extending the bindings

Follow the [binding conventions](AGENTS.md). Regenerate type stubs with `uvx nox -s stubs`
and commit them with the binding changes.

Use `nanobind::call_guard<nanobind::gil_scoped_release>()` when an entire call can release the GIL. In mixed
wrappers, scope the release to native work after Python validation and before creating Python results.
Keep Python objects and callback wrappers alive until the GIL is reacquired.

### Docstrings

Edit Doxygen comments in `include/fiction/` and include `pyfiction/documentation.hpp` in the bindings.
If CI reports stale docstrings, replace `bindings/include/pyfiction/pybind11_mkdoc_docstrings.hpp`
with the `pyfiction-docstrings` artifact and commit it.

For local regeneration on Linux, install LLVM 18 and `libclang-18-dev`, then run this from the checkout.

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

The compile flags let libclang parse the headers as C++20. Sorting keeps generated symbol numbering stable.
