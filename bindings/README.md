# Python bindings for the _fiction_ library

This directory contains Python bindings for the _fiction_ library built
with [nanobind](https://github.com/wjakob/nanobind).

## Installation

Run `uv sync` from the repository root. See the [build guide](../docs/getting_started.md#building-the-python-bindings)
for prerequisites and direct CMake builds, and [Getting Started](../docs/getting_started.md#python-bindings)
for Python examples.

Run `uvx nox -s tests` for the Python tests or `uvx nox -s minimums` to check the dependency floors.

## Extending the bindings

Follow the [binding conventions](AGENTS.md). Regenerate type stubs with `uvx nox -s stubs`
and commit them with the binding changes.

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
