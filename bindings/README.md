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

Write a Google-style docstring directly in each nanobind registration as a
`R"doc(...)doc"` raw string. Start with a short summary. Use `Args:` for the
Python parameters in signature order, including keyword-only options. Omit
`self`. Describe the result in `Returns:` and list exceptions by their Python
names in `Raises:` when applicable. Document each overload separately.

When you edit a C++ Doxygen comment or a Python docstring, check its counterpart.
Update both in the same change whenever they describe shared behavior. Preserve
units, defaults, valid ranges, special values, side effects, and failure conditions.
For example, state that cell width and height are in nanometers in both APIs.
If a wrapper converts a value or supplies a different default, document what
callers of each language actually pass and receive.

Check the result with `help()` in Python and review the regenerated stubs.
