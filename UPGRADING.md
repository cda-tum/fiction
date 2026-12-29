# Upgrade Guide

This guide covers migrations between published versions of _fiction_. Follow
the sections for the releases you cross, starting with the oldest. For the
full release history, see the [changelog](CHANGELOG.md).

## [0.9.0]

### Building and installing

Use CPython 3.11 or later and CMake 3.26 or later. Direct builds of the Python
bindings require nanobind 3.1 or later. Link C++ clients to
`fiction::libfiction` in place of `fiction::mockturtle`.

Replace the removed CMake presets in build scripts:

| Removed preset           | Replacement                                                          |
| ------------------------ | -------------------------------------------------------------------- |
| `dev`, `tests-slim`      | `debug`                                                              |
| `dev-full`, `tests-full` | `debug` with `-DFICTION_Z3=ON -DFICTION_ALGLIB=ON`, or `experiments` |
| `dev-asan`               | `sanitizers` on Linux or macOS                                       |
| `ci-tidy`                | `lint`                                                               |
| `deploy`                 | `release`                                                            |

Drop `FICTION_CLI`, `FICTION_ABC`, `FICTION_PROGRESS_BARS`, and the
`FICTION_EXECUTION_POLICY_*` macros. _fiction_ no longer uses TBB. Pass an
`on_progress` callback to follow long-running algorithms.

### Moving to the Python shell

The `fiction` shell ships with the Python package and replaces the C++ CLI.
Start it with `uvx --from mnt.pyfiction fiction`, or install it with
`uv tool install mnt.pyfiction`. Update scripts as follows:

- Count store positions from one.
- Hyphenate long options, as in `--no-via-layers`.
- Pass one file per `read`.
- Run script files with `-f` and leave the shell with `quit`.
- Drop `--lattice_orientation`. The shell reads the lattice from the SQD file.

The [command migration table](https://github.com/cda-tum/fiction/blob/main/docs/cli.md#migration-from-the-c-shell)
lists every renamed option and the commands without a counterpart.

### Updating C++ includes and names

Headers and namespaces follow the module structure, and no aliases remain.
Update includes and qualified names together:

| v0.8.0                                                             | v0.9.0                                                                                                           |
| ------------------------------------------------------------------ | ---------------------------------------------------------------------------------------------------------------- |
| `fiction/algorithms/physical_design/exact.hpp`                     | `fiction/physical_design/exact.hpp`                                                                              |
| `fiction/algorithms/path_finding/a_star.hpp`                       | `fiction/physical_design/path_finding/a_star.hpp`                                                                |
| `fiction/algorithms/network_transformation/technology_mapping.hpp` | `fiction/synthesis/technology_mapping.hpp`                                                                       |
| `fiction/algorithms/simulation/sidb/quickexact.hpp`                | `fiction/technology/sidb/simulation/engines/quickexact.hpp`                                                      |
| `fiction::quickexact`                                              | `fiction::sidb::simulation::engines::quickexact`                                                                 |
| `fiction::sidb_simulation_parameters`                              | `fiction::sidb::model::simulation_parameters`                                                                    |
| `fiction::design_sidb_gates`                                       | `fiction::sidb::generators::design_gates`                                                                        |
| `fiction::twoddwave_clocking<Lyt>()`                               | `fiction::layouts::clocking::twoddwave()`                                                                        |
| `fiction::tec_nt`, `aig_nt`, `xag_nt`, `mig_nt`                    | `named_technology_network`, `named_aig_network`, `named_xag_network`, `named_mig_network` in `fiction::networks` |
| `fiction::tt`                                                      | `kitty::dynamic_truth_table`                                                                                     |

Set engine parameters in `sim_params`. Replace `network_reader` with
`networks::io::read_network<Ntk>` or `read_networks<Ntk>`. Bind values from
Gray-code iterators with `auto` in place of `auto&`. Pass
`fiction::utils::stl::hash<Key>` to unordered containers keyed by pairs,
arrays, sets, or multisets.

### Updating layouts

Layout sizes are counts in C++ and Python. A Cartesian layout constructed with
`{3, 3}` had 4 × 4 tiles in v0.8.0 and has 3 × 3 tiles now. Add one to each
former maximum coordinate, use one or two layers, and check the result with
`get_extent()`.

Replace `gate_level_layout` and its clocking, synchronization, and obstruction
wrappers with `gate_layout`. Its creation functions return object IDs. Connect
them through input ports as shown in the
[gate-level layout guide](https://github.com/cda-tum/fiction/blob/main/docs/layouts/gate_layout.md).
`assign_clock_number` applies to all layers of a tile. Check designs that
assigned different phases to crossing layers.

Use `qca::layout`, `mol_qca::layout`, `inml::layout`, and `sidb::layout` in
place of `cell_level_layout`. Gate-library application returns the matching
type without a layout template argument. SiDB layouts address dots with
`lattice_site` and take the lattice at construction or from an SQD file.
FQCA and QCA-STACK files are no longer supported.

FGL files are written in version 2. Readers accept legacy files. Do not open
version 2 files with v0.8.0, which does not check the format version.

### Updating physical design and routing

Convert networks to `networks::named_technology_network` with
`synthesis::convert_network` before placement. Pass the geometry as the
template argument, as in `physical_design::exact<layouts::cartesian_layout>(ntk)`.
Set `layout_arrangement` for shifted Cartesian and hexagonal layouts. A missing
arrangement raises `std::invalid_argument`.

A\*, path enumeration, and Yen's algorithm avoid occupied gates and wires by
default. Pass further constraints through `obstructions` and remove path
template arguments. A\* may return a different route of the same cost.

The `exact` timeout covers the whole search. Zero expires immediately.

### Updating Python code

Import names from the submodules of `mnt.pyfiction` and pass options as keyword
arguments. In v0.8.0:

```python
from mnt.pyfiction import exact_cartesian, exact_params

params = exact_params()
params.crossings = True
layout = exact_cartesian(network, params)
```

In v0.9.0:

```python
from mnt.pyfiction.physical_design import exact

layout = exact(network, crossings=True)
```

Select variants with `layout_type` or `network_type`, as in
`exact(network, layout_type=hexagonal_gate_layout, layout_arrangement=arrangement.EVEN_ROW)`.
Replace `offset_coordinate` with `coordinate` and `read_sqd_layout_100` or
`read_sqd_layout_111` with `read_sqd_layout`. Missing neighbors
return `None`. `bounding_box()` returns `(None, None)` for an empty gate-level, QCA,
iNML, or molQCA layout, so check an unpacked corner. Key collections of `lattice`, `bdl_wire`, and
`bdl_input_iterator` objects by their field values. Synchronize threads that
share native objects because more calls release the GIL.

### Checking results

Rerun or recheck results from v0.8.0 that depend on:

- QuickExact simulations at charge transitions, which could omit charge distributions
- `energy_distribution::degeneracy` and gate-based critical temperatures
- `physical_population_stability` margins of neutral SiDBs
- `operational_input_patterns` when simulations returned no states
- Python loops over the BDL input iterator, which skipped the all-ones pattern
- technology mapping with LT, GT, LE, or GE gates, and designs that used the LE
  or GE truth tables

Use `FILTER_THEN_SIMULATION` for critical temperature domains because
`FILTER_ONLY` is rejected. Expect higher `num_simulator_invocations` in critical
temperature and defect influence statistics, which count every physical
simulation.

## [0.8.0]

### Building and installing

Compile C++ clients in C++20 mode. For Python source builds, use
`scikit-build-core~=1.0.3`. Python installations require `z3-solver>=4.10.2`
and `nanobind-backend>=1.0`. Linux aarch64 wheels require glibc 2.34 or
later. Use a standard CPython interpreter for this release. The free-threaded
CPython 3.14 wheel was removed.

### Mapping and physical design

The default technology mapper is now `mockturtle::emap`. Replace
`mockturtle::map_params` and `mockturtle::map_stats` with
`mockturtle::emap_params` and `mockturtle::emap_stats` when passing mapper
options or reading statistics. Check the base network's required gates before
mapping. A missing gate raises `missing_required_gates_exception`. Remove
`--logic_sharing` from `map` commands and check for a successful mapping before
using the result.

To migrate from `one_pass_synthesis()` or the `onepass` command, install Z3
and configure CMake with `-DFICTION_Z3=ON`. If you start with truth tables,
synthesize a logic network first. Place and route the network with
`fiction::exact<Lyt>(network)` in C++ or `exact` in the CLI.
Convert positive C++ `timeout` values from seconds to milliseconds. The CLI
still takes seconds. If you used zero for unlimited time, choose a positive
limit for `exact`.

Replace `jump_point_search()` with `a_star()`. This release removes the
`energy` command, `qca_energy_dissipation()`, and the bundled Mugen solver.

### Updating C++ code

- Qualify scoped cell types for QCA, iNML, and SiDB. For example, change
  `sidb_technology::INPUT` to `sidb_technology::cell_type::INPUT`. Replace
  implicit integer conversions with explicit casts. Python is unaffected.
- Include `fiction/utils/combination_utils.hpp` for
  `determine_all_combinations_of_distributing_k_entities_on_n_positions`.
- Replace explicit `range_t` declarations with `auto` when using
  `coordinates()` or `ground_coordinates()`. Both return a
  `std::ranges::subrange`.
- Rename hand-written `__doc_*` symbols to `mkd_doc_*`. Keep `DOC(...)` calls.

### Checking SiDB results

Use `FILTER_ONLY` with `REJECT_KINKS` and layouts containing `LOGIC` cells.
Recheck contour searches that relied on enclosure inference or the first
dimension's lowest step. Regenerate defective surfaces if earlier runs of
`generate_defective_surface.py` could have clipped defects at an edge.
Use positive dimensions and coverage in `[0.0, 1.0]`.

## [0.7.0]

CMake fetches dependencies with `FetchContent`. Update build scripts that
reference `libs/` to use `vendors/` for vendored sources. For local checks,
replace `pre-commit run -a` with `prek run -a`.

The [macOS wheels](https://pypi.org/project/mnt.pyfiction/0.7.0/#files)
require Apple silicon and macOS 13 or later. On Intel Macs, build
`pyfiction` from source.

## [0.6.12]

Use Python 3.10 or later. For Windows builds, move off Windows Server 2019
and the v142 toolset.

## [0.6.7]

Upgrade from Python 3.8 to Python 3.9 or later.

## [0.6.2]

In Python, call `detect_bdl_pairs` without the lattice-specific `_100`
or `_111` suffix.

## [0.6.0]

Express `lambda_tf` in nanometers. Multiply values stored in meters by
`10⁹` before passing them to the simulator. Read the results of `area`,
`critical_path_length_and_throughput`, and `equivalence_checking` from
their return values. Keep statistics objects for additional measurements.

## [0.5.0]

Replace `--upper_bound` in `exact` and `onepass` with separate `--upper_x`
and `--upper_y` limits. Use the ESR clocking scheme name in place of ESP.

## [0.4.0]

### Layouts and networks

Replace the legacy `fcn_layout` hierarchy with coordinate, tile, gate-level,
and cell-level layouts. For an offset grid use `shifted_cartesian_layout`.
For clock latches use `synchronization_element_layout`. To check layout and
network types, use `is_gate_level_layout`, `is_cell_level_layout`, and
`mockturtle::is_network_type`. Use `technology_network` in place of the
legacy `logic_network` for technology-specific gates.

### Commands and builds

Replace `exact --clock_latches/-l` with `exact --sync_elems/-e`.
Remove `ortho -b` because border routing is now the default.
Rename the ToPoliNano clocking scheme to Columnar. For algorithms that
require Z3, configure with `-DFICTION_Z3=ON` and verify that CMake finds Z3.

## [0.3.2]

Use `exact --async` or `-a` in place of `--asynchronous`. Replace
`--asynchronous_max` or `-A` with `--async_max`.

## [0.3.1]

Replace `exact --artificial_latches/-a` with `exact --clock_latches/-l`
and `exact -m` with `exact -c`. Replace wire and crossing limits with
the corresponding minimization options. Use `energy` to log energy
dissipation in place of `ps -g`.

## [0.3.0]

Build with C++17. Include `version_info.h` in place of `version.h` and
use `operation::W` in place of `operation::BUF`. Switch from `print -n`
to `show -n`. Use `fanouts` for explicit fan-out substitution after
`read`, or let `exact` and `ortho` handle it.

Pass `exact --timeout` in seconds instead of milliseconds. Supply a
separate argument to `--fixed_size`. Rename `--path_discrepancy/-p` to
`--desynchronize/-d`.

## [0.2.1]

Pass the clocking scheme name to `exact -s`, for example `exact -s use`.
For diagonal clocking, use `2DDWAVE3` for three phases or `2DDWAVE4` for four.
Replace `incoming_information_flow_tiles` and `outgoing_information_flow_tiles`
with `incoming_data_flow` and `outgoing_data_flow`.

## [0.2.0]

Replace `read_verilog`, `gate_to_cell`, and `write_qca` in scripts with
`read`, `cell`, and `qca`, respectively.

<!-- Version links -->

[0.9.0]: https://github.com/cda-tum/fiction/releases/tag/v0.9.0
[0.8.0]: https://github.com/cda-tum/fiction/releases/tag/v0.8.0
[0.7.0]: https://github.com/cda-tum/fiction/releases/tag/v0.7.0
[0.6.12]: https://github.com/cda-tum/fiction/releases/tag/v0.6.12
[0.6.7]: https://github.com/cda-tum/fiction/releases/tag/v0.6.7
[0.6.2]: https://github.com/cda-tum/fiction/releases/tag/v0.6.2
[0.6.0]: https://github.com/cda-tum/fiction/releases/tag/v0.6.0
[0.5.0]: https://github.com/cda-tum/fiction/releases/tag/v0.5.0
[0.4.0]: https://github.com/cda-tum/fiction/releases/tag/v0.4.0
[0.3.2]: https://github.com/cda-tum/fiction/releases/tag/v0.3.2
[0.3.1]: https://github.com/cda-tum/fiction/releases/tag/v0.3.1
[0.3.0]: https://github.com/cda-tum/fiction/releases/tag/v0.3.0
[0.2.1]: https://github.com/cda-tum/fiction/releases/tag/v0.2.1
[0.2.0]: https://github.com/cda-tum/fiction/releases/tag/v0.2.0
