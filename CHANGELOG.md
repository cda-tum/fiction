# Changelog

All notable changes to _fiction_ are documented here. The format combines
[Keep a Changelog] and [Common Changelog]. See the [upgrade guide](UPGRADING.md)
for migration steps. Early changes made without a pull request link to their
original commits.

## [Unreleased]

### Changed

#### Algorithms

- ⚡ Update SiDB potentials in QuickExact and QuickSim from one matrix row per charge
  change. ([#1679]) ([**@marcelwa**])
- ⚡ Skip SiDB generation without progress reports when the requested number of new dots
  exceeds the site count or attempt limit. ([#1672]) ([**@marcelwa**])

#### Build system

- 🔧 Include ClusterComplete and ALGLIB (GPL-2.0-or-later) in every build while
  preserving consumer optimization settings. Remove the `FICTION_ALGLIB` option and
  `FICTION_ALGLIB_ENABLED` guards from downstream projects. ([#1680]) ([**@marcelwa**])

#### Continuous integration

- 👷 Run C++ tests in Release on current toolchains, trim repeated Python tests, and
  run CodeQL on pull requests without recompiling C++. ([#1684]) ([**@marcelwa**])
- ⚡ Speed up C++ coverage by skipping dependency counters in GCC and reducing SiDB test
  workloads. ([#1686]) ([**@marcelwa**])

#### Data structures

- ⚡ Reduce coordinate hash collisions when building dense gate layouts. ([#1678])
  ([**@marcelwa**])

#### Dependencies

- ⬆️ Update `codecov/codecov-action` to 7.2.0 for C++ and Python coverage uploads.
  ([#1627]) ([**@marcelwa**])

#### Documentation

- 📝 Clarify how the QCC magnet count differs from inverter component grouping.
  ([#1674]) ([**@marcelwa**])

#### Python bindings

- 💥 Use `(x, y)` as the Python coordinate key on layer zero and `(x, y, z)` elsewhere.
  Convert explicit zero-layer triples to `coordinate` before comparing positions.
  ([#1676]) ([**@marcelwa**])

### Fixed

#### Algorithms

- 🐛 Preserve valid charge distributions in ClusterComplete when SiDBs can accept multiple
  charges. ([#1677]) ([**@marcelwa**])
- 🐛 Reject charged defects in QuickSim physical-validity sweeps. Rerun affected sweeps
  with QuickExact or EXGS. ([#1675]) ([**@marcelwa**])
- 🐛 Reject competing routes to one input and leave the layout unchanged when a required
  crossing is unavailable in complete routing mode. ([#1671]) ([**@marcelwa**])
- 🐛 Respect fixed SiDBs in fabrication estimates and reject impossible displacement
  counts. Rerun estimates that used fixed sites or partial sampling.
  ([#1667]) ([**@marcelwa**])

#### Build system

- 🐛 Warn when GCC cannot enable MemorySanitizer. ([#1682]) ([**@marcelwa**])
- 🐛 Keep _fiction_ as the generator name in layouts exported from CMake subprojects.
  ([#1673]) ([**@marcelwa**])
- 🐛 Link installed packages to the graph coloring archive and locate Z3 for consumers of
  Z3-enabled builds. ([#1668]) ([**@marcelwa**])

#### Experiments

- 🐛 Reject invalid SiDB count sweeps and stop before unsigned steps wrap around.
  ([#1666]) ([**@marcelwa**])

#### Documentation

- 🐛 Preserve notebook figures, asset links, and C++/Python API anchors in Markdown
  documentation. ([#1687]) ([**@marcelwa**])

## [0.9.0] - 2026-12-26

_See the [upgrade guide](UPGRADING.md#090) for migration steps._

> As a fiction writer, I don't speak message. I speak story.
>
> — Ursula K. Le Guin

### Added

#### Algorithms

- ✨ Add PLANE, which places and routes planarized networks without wire crossings.
  Planarize a network with `planarization` and use the input mapping to check equivalence
  when planarization duplicates inputs. ([#1295], [#1341]) ([**@hibenj**],
  [**@marcelwa**])
- ✨ Report the progress of long-running algorithms through callbacks. ([#1199])
  ([**@marcelwa**])
- ✨ Add a shared timeout in milliseconds for SiDB design and simulation, unlimited by
  default. ClusterComplete rejects finite deadlines. ([#1209]) ([**@simon1hofmann**],
  [**@marcelwa**])
- ✨ Add adaptive sampling, which reconstructs operational and critical temperature domains
  within a fixed sample budget. ([#1547]) ([**@marcelwa**])
- ✨ Add `operational_domain_params::seed` in C++ and `seed` in Python to repeat domain
  sampling with the same build and deterministic simulation settings. ([#1557])
  ([**@marcelwa**])
- ✨ Add `nearest_non_operational`, which returns the closest sampled failure, its offset
  from a target, and its distance. ([#1294]) ([**@marcelwa**])
- ✨ Add `confidence_level` and `max_temperature` to the critical temperature domain
  functions in C++ and Python. The defaults are 0.99 and 400 K. ([#1558])
  ([**@marcelwa**])

#### CLI

- ✨ Add a Python shell with completion, scripts, JSON logs, and progress displays. Start
  it with `fiction repl`. ([#1197], [#1199], [#1294], [#1567]) ([**@marcelwa**])
- ✨ Add `plane` for crossing-free physical design. Run `equiv -n -g` to check the layout
  against its source network. ([#1341]) ([**@hibenj**], [**@marcelwa**])
- ✨ Add `fiction opdom` to preview operational domains and export CSV. Install the `plot`
  extra for static plots and interactive HTML in 2D and 3D. ([#1294]) ([**@marcelwa**])
- ✨ Add `opdom --target` to locate the nearest sampled failure and
  `--algorithm adaptive_sampling --samples N` to limit sampling. Replay the seed from the
  JSON result with `--seed`. ([#1294], [#1547], [#1557]) ([**@marcelwa**])

#### Continuous integration

- 👷 Measure Python source coverage alongside C++ coverage. ([#1190], [#1521])
  ([**@marcelwa**])

#### Data structures

- ✨ Add `std::hash` specializations for `cell_grid` and the QCA, iNML, and molQCA layouts.
  ([#1555]) ([**@marcelwa**])

#### Documentation

- 📝 Add synchronized C++ and Python tabs, `llms.txt`, and Markdown exports of the
  documentation pages. ([#1179]) ([**@marcelwa**])
- 📝 Add a bibliography of FCN publications with a BibTeX download. ([#1184])
  ([**@marcelwa**])
- 📝 Add the missing public API entries and short C++ and Python examples for design and
  simulation. ([#1316]) ([**@marcelwa**])
- 📝 Compare five reconstruction methods in the operational domain guide and work through a
  nearest-failure example. ([#1294], [#1547]) ([**@marcelwa**])
- 📝 Add worked examples for routing around an obstacle, handling a timeout, and
  round-tripping an SQD file. The support guide explains how to identify the version in
  bug reports. ([#1504], [#1532], [#1533]) ([**@marcelwa**])
- 📝 Publish release notes and version-specific migration steps in `CHANGELOG.md` and
  `UPGRADING.md` at the repository root. ([#1556]) ([**@marcelwa**])

#### Experiments

- ✨ Add the `planarization` and `plane` experiments, which run both flows on common
  benchmark suites and verify the results. Select benchmarks by name. ([#1295], [#1341],
  [#1583], [#1585]) ([**@hibenj**], [**@marcelwa**])

#### Python bindings

- ✨ Add AIG, XAG, and MIG support for network I/O, conversion, mapping, and simulation.
  ([#1197], [#1307]) ([**@marcelwa**])
- ✨ Add on-the-fly SiDB circuit design from routed hexagonal gate layouts. ([#1203])
  ([**@simon1hofmann**])
- ✨ Ship type stubs and a `py.typed` marker with `mnt.pyfiction`. Python help and stubs
  describe each overload's arguments, results, and exceptions. ([#1249], [#1596], [#1597],
  [#1598], [#1599], [#1600]) ([**@marcelwa**])
- ✨ Support CPython 3.15, including separate wheels for free-threaded CPython 3.15.
  Concurrent BDL iterator calls yield distinct patterns there, and editable wheels built
  on 3.15 require 3.15 or later. ([#1494], [#1609]) ([**@marcelwa**])
- ✨ Publish native Windows ARM64 wheels for CPython 3.11–3.15 and free-threaded 3.15.
  ([#1493]) ([**@marcelwa**])
- ✨ Add `to_numpy()` to operational, critical temperature, and defect influence domains,
  and `sample_status_grid()` to look up a rectangular slice of an operational domain.
  ([#1294], [#1588]) ([**@marcelwa**])
- ✨ Add `timeout` and `number_of_threads` to `defect_influence_grid_search()` and default
  to the standard physical parameters. ([#1588]) ([**@marcelwa**])

#### Tooling

- 🔧 Add the nox sessions `docs` for documentation builds, `cpp_lint` for local Clang-Tidy
  checks, and `stubs` to regenerate the Python type stubs. ([#1178], [#1219], [#1249])
  ([**@marcelwa**])
- 🔧 Add EditorConfig settings that match the formatters. ([#1185]) ([**@marcelwa**])
- 🔧 Select the ClusterComplete benchmarks with `[benchmark][clustercomplete]`. ([#1525])
  ([**@marcelwa**])

### Changed

#### Algorithms

- 💥 Require `networks::named_technology_network` inputs for physical design and take the
  geometry as the template argument, as in `exact<cartesian_layout>`. Set
  `layout_arrangement` for shifted Cartesian and hexagonal layouts. ([#1276], [#1317],
  [#1318]) ([**@marcelwa**])
- 💥 Avoid occupied gates and wires by default in A\*, path enumeration, and Yen routing.
  Pass extra constraints through `obstructions`. ([#1239]) ([**@marcelwa**])
- 💥 Use `layout_coordinate_path` in routing algorithms and path containers. Remove path
  template arguments from C++ calls. ([#1314]) ([**@marcelwa**])
- 💥 Use `sidb::layout` and `lattice_site` for SiDB simulation, analysis, and design, and
  set C++ engine parameters in `sim_params`. Engines return one layout with separate
  charge distributions. ([#1175], [#1176], [#1177], [#1180], [#1181]) ([**@marcelwa**])
- 💥 Reject `FILTER_ONLY` for critical temperature domains. Use `FILTER_THEN_SIMULATION`
  instead. ([#1558]) ([**@marcelwa**])
- ♻️ Return no QuickSim result for layouts with charged surface defects. ([#1176])
  ([**@marcelwa**])
- ♻️ Reject incompatible specifications and QuickSim in base 3 for gate-based critical
  temperatures. Kink checks use the specified BDL distances and require one wire per input
  and output. ([#1558]) ([**@marcelwa**])
- ♻️ Reject unsupported engines such as ExGS in non-gate-based critical temperature
  simulation. ([#1558]) ([**@marcelwa**])
- ♻️ Count every physical simulation in `num_simulator_invocations` for critical
  temperatures, including domain sweeps, and for defect influence scans. Expect higher
  counts than before. ([#1558], [#1588]) ([**@marcelwa**])
- ⚡ Speed up ClusterComplete, QuickSim, and ExGS. ClusterComplete simulates a 56-SiDB NAND
  gate in 3.3 s, down from 19.7 s. ([#1176]) ([**@marcelwa**])
- ⚡ Locate the changed SiDB directly in QuickExact's two-state Gray-code enumeration.
  ([#1519]) ([**@marcelwa**])
- ⚡ Explore boundary surfaces in parallel in multidimensional contour tracing. ([#1205])
  ([**@marcelwa**])
- ⚡ Skip redundant temperature scans and reuse Boltzmann factors in gate-based critical
  temperature searches. ([#1558], [#1563]) ([**@marcelwa**])
- ⚡ Generate only the sampled sites in defect grid searches and reuse the reference ground
  states when no specification is given. ([#1588]) ([**@marcelwa**])
- ⚡ Reduce the memory use of QuickCell and pruning-only gate design on large canvases.
  Both `pruning_total` and `time_total` include enumeration and candidate construction.
  ([#1516]) ([**@marcelwa**])
- ⚡ Build only complete rows in `cartesian_combinations` and throw `std::length_error` for
  oversized products. ([#1561]) ([**@marcelwa**])
- ⚡ Skip Cartesian 2DDWave rectangles in `exact` that are too shallow for the network, and
  prevent routing cycles under non-linear clocking with one constraint per possible
  connection. ([#1497], [#1499]) ([**@marcelwa**])
- ⚡ Reduce allocations in A\* and prefer smaller remaining estimates when total costs tie.
  It may return a different route of the same cost. ([#1348], [#1486], [#1518])
  ([**@marcelwa**])
- ⚡ Reduce placement overhead in GOLD and wait for workers without polling, which speeds
  up multithreaded searches, especially on Windows. ([#1340], [#1551]) ([**@marcelwa**])
- ⚡ Look up clock numbers only at path sources in critical path and throughput analysis.
  ([#1485]) ([**@marcelwa**])
- ⚡ Count neighbors on built-in layouts without allocating a vector in
  `num_adjacent_coordinates`. ([#1572]) ([**@marcelwa**])

#### Build system

- 💥 Require CMake 3.26 or later for source builds and nanobind 3.1 or later for direct
  builds of the Python bindings. ([#1272], [#1492]) ([**@marcelwa**])
- 💥 Replace the CMake presets `dev` and `tests-slim` with `debug`, `ci-tidy` with `lint`,
  and `dev-asan` with `sanitizers` on Linux or macOS. For `dev-full` and `tests-full`,
  enable `FICTION_Z3` and `FICTION_ALGLIB` in `debug` or use `experiments`. ([#1492])
  ([**@marcelwa**])
- 💥 Replace the `fiction::mockturtle` target with `fiction::libfiction`. ([#1206])
  ([**@marcelwa**])
- 🔧 Default the `pyfiction` preset to Release to match the ABI of the packaged bindings on
  MSVC. ([#1492]) ([**@marcelwa**])
- ⚡ Compile Catch2 in batches in standalone test builds. Set `CMAKE_UNITY_BUILD=OFF` to
  disable batching. ([#1514]) ([**@marcelwa**])
- ⚡ Reuse ccache entries for Clang and AppleClang test builds with precompiled headers
  when only file timestamps differ. ([#1515]) ([**@marcelwa**])

#### CLI

- 💥 Count store positions from one, run scripts with `-f`, exit with `quit`, and hyphenate
  long options. Pass one file per `read`. ([#1197], [#1198]) ([**@marcelwa**])
- 💥 Read the lattice from SQD files. Drop `--lattice_orientation` from scripts. ([#1181])
  ([**@marcelwa**])

#### Continuous integration

- 👷 Replace Ubuntu 22.04 jobs with Ubuntu 26.04, GCC 15, and Clang 22. Ubuntu 24.04 covers
  the older compilers. ([#1228], [#1235]) ([**@marcelwa**])
- 👷 Publish to PyPI with trusted publishing instead of an API token. ([#1192])
  ([**@marcelwa**])
- 👷 Select jobs from every changed path, including both names of a renamed file. ([#1570])
  ([**@marcelwa**])
- 👷 Drop five jobs that only generated README badges. ([#1504]) ([**@marcelwa**])
- ⚡ Reuse source-built dependencies in Linux ARM64 wheel tests, build wheels with uv, and
  collect Python coverage with `sys.monitoring`. ([#1520], [#1521]) ([**@marcelwa**])
- ⚡ Skip precompiled headers in MSVC Debug test builds so that ccache can reuse their
  objects, and prune superseded compiler caches on `main`. ([#1549], [#1550])
  ([**@marcelwa**])

#### Data structures

- 💥 Restructure the C++ headers and namespaces by module, as in
  `fiction::sidb::simulation::engines::quickexact` and
  `fiction::layouts::clocking::scheme`. Update includes and qualified names, since no
  aliases remain. ([#1164]) ([**@marcelwa**])
- 💥 Replace `gate_level_layout` with `gate_layout` and tile-valued signals with object IDs
  and typed ports. Gate layouts own clocking, synchronization, and obstructions. ([#1239],
  [#1291], [#1313]) ([**@marcelwa**])
- 💥 Use signed coordinates and read width, height, and layer counts from `get_extent()`.
  Pass the arrangement at construction for shifted Cartesian and hexagonal layouts.
  ([#1276], [#1279], [#1292]) ([**@marcelwa**])
- 💥 Return a technology-specific QCA, molQCA, iNML, or SiDB layout from gate-library
  application. QCA, molQCA, and iNML support QLL export, and QCA and iNML assign clock
  zones by tile. ([#1180], [#1246]) ([**@marcelwa**])
- 💥 Assign one clock number to all layers of a gate-layout tile in `assign_clock_number`.
  Check designs that assigned different phases on crossing layers. ([#1247])
  ([**@marcelwa**])
- 💥 Return a `std::string_view` from `clocking::scheme::name()`. Copy the name if it must
  outlive the scheme. ([#1247]) ([**@marcelwa**])
- 💥 Rename the network presets to `named_aig_network`, `named_xag_network`,
  `named_mig_network`, and `named_technology_network`, and use
  `kitty::dynamic_truth_table` instead of `fiction::tt`. ([#1336]) ([**@marcelwa**])
- 💥 Return values from Gray-code iterators, which support C++20 random access. Replace
  `auto&` bindings with `auto`. ([#1343]) ([**@marcelwa**])
- 💥 Require `fiction::utils::stl::hash<Key>` for pair, array, set, and multiset keys in
  unordered containers. ([#1566]) ([**@marcelwa**])
- 💥 Move critical temperature domains to
  `fiction/technology/sidb/simulation/logic/critical_temperature_domain.hpp` and
  `parameter_point`, `sweep_parameter`, and `parameter_domain` to `sidb::simulation` in
  `domain.hpp`. ([#1558]) ([**@marcelwa**])

#### Dependencies

- ⬆️ Update `fmt` to 12.2, `parallel-hashmap` to 2.1, and `scikit-build-core` to 1.2.
  ([#1234], [#1467], [#1594]) ([**@marcelwa**])
- ⬆️ Update Z3 to 5.1.0 in native CI and the Docker image. Linux wheels keep Z3 4.14.1 for
  glibc 2.34 compatibility. ([#1228]) ([**@marcelwa**])
- ♻️ Depend on `aigverse`, `prompt_toolkit`, and `rich` for the Python shell. ([#1197])
  ([**@marcelwa**])

#### Documentation

- 📝 Migrate the documentation to MyST Markdown and the Furo theme with light and dark
  modes. ([#1179]) ([**@marcelwa**])
- 📝 Rework the README, project overview, and getting started guide around a circuit design
  workflow. Setup instructions use uv throughout. ([#1504], [#1527], [#1529], [#1531])
  ([**@marcelwa**])
- 📝 Execute the Python guides as notebooks during documentation builds. ([#1533])
  ([**@marcelwa**])

#### Experiments

- ♻️ Include the shared parameter space and critical temperature domain headers in
  `critical_temperature_domain_bestagon`. ([#1558]) ([**@marcelwa**])

#### I/O

- 💥 Write FGL version 2 with size counts, interface order, and numbered connections.
  Readers still accept legacy files. ([#1291]) ([**@marcelwa**])
- 💥 Replace the C++ `network_reader` with `read_network<Ntk>` and `read_networks<Ntk>`.
  ([#1460]) ([**@marcelwa**])
- 💥 Use `sidb::layout` for SQD I/O and read the lattice from the file. ([#1175], [#1181])
  ([**@marcelwa**])

#### Python bindings

- 💥 Import names from `mnt.pyfiction` submodules and pass algorithm options as keyword
  arguments instead of parameter objects. Select reader and design variants with
  `network_type` or `layout_type`. ([#1248], [#1307], [#1308]) ([**@marcelwa**])
- 💥 Move `parameter_point` and `sweep_parameter` to `mnt.pyfiction.sidb.simulation`.
  ([#1558]) ([**@marcelwa**])
- 💥 Replace `offset_coordinate` with `coordinate`. `coordinate()` denotes the origin, and
  missing neighbors and empty bounds return `None`. ([#1279], [#1292]) ([**@marcelwa**])
- 💥 Make `lattice`, `bdl_wire`, and `bdl_input_iterator` unhashable. Key collections by
  their field values. ([#1555]) ([**@marcelwa**])
- ♻️ Release the GIL in more native calls. Synchronize concurrent access to shared native
  objects. ([#1311]) ([**@marcelwa**])

#### Tooling

- 🔧 Check Python types with ty instead of mypy. ([#1260], [#1536]) ([**@marcelwa**])
- 🔧 Format CMake files with `cmakefmt` and `pyproject.toml` with `pyproject-fmt`.
  ([#1217], [#1490]) ([**@marcelwa**])
- 🔧 Stage whitespace fixes automatically in the commit hook. Upgrade to prek 0.6.0 or
  later. ([#1543]) ([**@marcelwa**])
- 🔧 Require Nox 2026.08.10 or later to discover free-threaded interpreters. ([#1494])
  ([**@marcelwa**])

### Removed

#### Build system

- 🔥 Remove `FICTION_CLI`, `FICTION_ABC`, `FICTION_PROGRESS_BARS`, and the `alice`
  dependency. Use the Python shell and `on_progress` callbacks. ([#1198], [#1199])
  ([**@marcelwa**])
- 🔥 Remove the optional TBB dependency, `execution_utils.hpp`, and the
  `FICTION_EXECUTION_POLICY_*` macros. ([#1293]) ([**@marcelwa**])

#### CLI

- 🔥 Remove the C++ CLI in favor of the Python shell. See the
  [CLI guide](https://github.com/cda-tum/fiction/blob/main/docs/cli.md#migration-from-the-c-shell)
  for the command and option migration table. ([#1197], [#1198]) ([**@marcelwa**])

#### Data structures

- 🔥 Remove generic cell layouts and lattice-specific SiDB templates. Use the
  technology-specific layouts. ([#1181], [#1246]) ([**@marcelwa**])
- 🔥 Remove stacked layouts and the volume API. Layouts support a ground layer and an
  optional crossing layer. ([#1292]) ([**@marcelwa**])

#### Documentation

- 🔥 Remove the bundled overview paper and poster PDFs. ([#1309]) ([**@marcelwa**])

#### I/O

- 🔥 Remove FQCA and QCA-STACK import and export. ([#1238]) ([**@marcelwa**])

#### Python bindings

- 🔥 Drop support for Python 3.10. Upgrade to CPython 3.11 or later. ([#1494])
  ([**@marcelwa**])

#### Tooling

- 🔥 Remove the Python docstring generation workflow. Bindings carry their docstrings
  directly. ([#1595], [#1601]) ([**@marcelwa**])

### Fixed

#### Algorithms

- 🐛 Include charge distributions that QuickExact omitted at charge transitions. Rerun
  affected simulations and analyses of ground or excited states. ([#1495])
  ([**@marcelwa**])
- 🐛 Preserve constant-one signals and respect the selected comparison gates in technology
  mapping. Rerun mapping with LT, GT, LE, or GE selectors. ([#1400], [#1454])
  ([**@marcelwa**])
- 🐛 Correct the LE and GE truth tables and restore Bestagon skeleton lookup. Recheck
  designs that used the old tables, which published reproductions retain. ([#1400])
  ([**@marcelwa**])
- 🐛 Preserve inverters when converting technology networks to AIG, XAG, or MIG. ([#1197])
  ([**@marcelwa**])
- 🐛 Preserve complemented gate inputs in network balancing and fanout substitution.
  Complemented outputs respect fanout limits on networks with buffers. ([#1574])
  ([**@marcelwa**])
- 🐛 Find shortest paths on shifted Cartesian and hexagonal layouts with the default A\*
  and Yen routing. ([#1340], [#1450]) ([**@marcelwa**])
- 🐛 Detect shared interior tiles in routing conflict graphs in either objective order.
  ([#1565]) ([**@marcelwa**])
- 🐛 Check the first aspect ratio in parallel `exact` and respect area and axis bounds,
  including in large and fixed-size searches. ([#1496], [#1503]) ([**@marcelwa**])
- 🐛 Consider both orientations for OPEN clocking in `exact` when constraints or geometry
  distinguish them. ([#1498]) ([**@marcelwa**])
- 🐛 Share the `exact` timeout across feasibility checks and optimizations. Zero expires
  immediately, inconclusive checks may leave no layout, and constraint generation and
  model extraction can overrun the deadline. ([#1500]) ([**@marcelwa**])
- 🐛 Allow gates and wires in `exact_with_blacklist` that match only part of a forbidden
  port pattern. ([#1501]) ([**@marcelwa**])
- 🐛 Terminate SiDB contour tracing on isolated operational points and reject invalid sweep
  ranges and steps. ([#1321]) ([**@marcelwa**])
- 🐛 Preserve high output bits in SiDB filtering on Windows and reject more than 63 output
  wires or 64 canvas SiDBs. ([#1294]) ([**@marcelwa**])
- 🐛 Validate specifications in domain sweeps even with zero samples. ([#1547])
  ([**@marcelwa**])
- 🐛 Validate gate specifications in defect influence scans and compare ground states even
  when three-state candidates permit positive charges. ([#1588]) ([**@marcelwa**])
- 🐛 Exclude patterns without physically valid charge distributions from
  `operational_input_patterns`. Recheck earlier results if simulations returned no states.
  ([#1324]) ([**@marcelwa**])
- 🐛 Track transitions to negative and positive charge independently in
  `physical_population_stability` and report infinite distance for a zero potential
  difference. Recheck the stability margins of neutral SiDBs. ([#1310]) ([**@marcelwa**])
- 🐛 Distinguish SiDB ground states beyond the 64-bit charge-index range. ([#1176],
  [#1177]) ([**@marcelwa**])
- 🐛 Count failed QuickSim attempts in time-to-solution estimates and require a reference
  ground state for a success. ([#1176], [#1573]) ([**@marcelwa**])
- 🐛 Reject non-finite energies in SiDB result comparisons and energy distributions.
  ([#1488], [#1569]) ([**@marcelwa**])
- 🐛 Count each SiDB configuration once in energy distributions and gate-based critical
  temperatures, and use one energy tolerance to identify excited states. Recheck
  `energy_distribution::degeneracy` results and derived analyses. ([#1311], [#1339],
  [#1488]) ([**@marcelwa**])
- 🐛 Yield one empty combination when choosing zero entities. Asking for more entities than
  positions still yields none. ([#1537]) ([**@marcelwa**])
- 🐛 Count repeated edges in crossing minimization and its statistics, and reject
  unbalanced networks. ([#1399]) ([**@marcelwa**])
- 🐛 Preserve 64-bit integers in `round_to_n_decimal_places`. ([#1560]) ([**@marcelwa**])
- 🐛 Support C++20 forward iteration and `std::distance` in `aspect_ratio_iterator`.
  ([#1562]) ([**@marcelwa**])

#### Build system

- 🐛 Link ALGLIB from installed CMake packages for ClusterComplete consumers. ([#1525])
  ([**@marcelwa**])
- 🐛 Preserve the parent project's library type when ALGLIB is enabled. If CMake cached an
  unintended choice, reconfigure with `-U BUILD_SHARED_LIBS`. ([#1584]) ([**@marcelwa**])

#### Data structures

- 🐛 Apply QCA synchronization assignments to the same clock zone on every layer. ([#1487])
  ([**@marcelwa**])
- 🐛 Visit gates with repeated fanins in breadth-first topological views and refresh
  critical paths in depth views after explicit updates. ([#1346]) ([**@marcelwa**])

#### Dependencies

- 🔧 Require `uv` 0.13.4 or later for downloads and lock files to reject compromised
  eMudhra certificate chains. Rebuild older Docker images to pick up the fix. ([#1338])
  ([**@marcelwa**])

#### Gate libraries

- 🐛 Swap the dimensions of rectangular gates in quarter-turn rotations. ([#1502])
  ([**@marcelwa**])

#### I/O

- 🐛 Keep signals distinct when writing BLIF files. Rewrite files whose generated signal
  names clashed with your own, since they can describe a different circuit. ([#1616])
  ([**@marcelwa**])
- 🐛 Preserve three-phase clocking and irregular clocks on crossing layers in FGL round
  trips. ([#1197], [#1247]) ([**@marcelwa**])
- 🐛 Preserve XML punctuation and whitespace in QLL and QCC component and pin names.
  ([#1564]) ([**@marcelwa**])
- 🐛 Preserve custom lattice geometry in SQD import and reject fractional coordinates,
  invalid defect parameters, embedded NUL bytes, extra roots, and text outside the root
  element. ([#1175], [#1349], [#1386]) ([**@marcelwa**])
- 🐛 Report malformed truth-table records and unreadable files in `tt_reader`. ([#1347])
  ([**@marcelwa**])
- 🐛 Enclose rotated and oblique lattice reconstructions in SiDB SVG viewports. ([#1575])
  ([**@marcelwa**])
- 🐛 Replace existing files only after successful serialization and report replacement
  errors as stream failures. ([#1197], [#1291]) ([**@marcelwa**])

#### Python bindings

- 🐛 Include the final all-ones pattern in the BDL input iterator and reject more than 63
  input pairs. Recheck analyses that iterated until exhaustion. ([#1177], [#1274])
  ([**@marcelwa**])
- 🐛 Support equality comparisons between BDL pairs, wires, and input iterators and
  unrelated Python objects. ([#1544]) ([**@marcelwa**])
- 🐛 Hash equal `sidb_defect` objects and equal QCA, iNML, and molQCA layouts alike.
  ([#1555]) ([**@marcelwa**])
- 🐛 Share the `mnt` namespace with packages on other Python paths. ([#1576])
  ([**@marcelwa**])

## [0.8.0] - 2026-09-02

_See the [upgrade guide](UPGRADING.md#080) for migration steps._

> Fiction when we're not together; Mistaken for a vision, something of my own creation
>
> — The xx

### Added

#### Algorithms

- ✨ Add `missing_required_gates_exception`, which `technology_mapping` throws when the
  gate library lacks a gate the base network type requires. ([#866]) ([**@marcelwa**])
- ✨ Add an `is_operational` overload that takes one layout per input pattern, and
  `generate_bdl_input_pattern_layouts` to generate them. ([#1069]) ([**@marcelwa**])
- ✨ Add a `critical_temperature_gate_based` overload that takes the pre-generated input
  pattern layouts and BDL detection results instead of deriving them from the layout.
  ([#1071]) ([**@marcelwa**])
- ✨ Add `number_of_threads` to `operational_domain_params`, `defect_influence_params`, and
  `displacement_robustness_domain_params`. Keep hardware concurrency as the default or pin
  a count for reproducible timings. ([#1071]) ([**@marcelwa**])
- ✨ Collect boundary surfaces in three or more sweep dimensions with
  `operational_domain_contour_tracing` and lift the three-dimensional limit on
  `operational_domain_flood_fill`. ([#1072]) ([**@marcelwa**])
- ✨ Add `cell_layout_digest`, which hashes a cell-level layout in agreement with
  `are_cell_layouts_identical` so that callers can group candidates before comparing them
  exactly. ([#1146]) ([**@marcelwa**])

#### Build system

- 🔧 Add `-DFICTION_ENABLE_TIME_TRACE=ON` to emit Clang `-ftime-trace` compilation
  profiles. ([#1081]) ([**@marcelwa**])

#### CLI

- ✨ Add `opdom --sketch/-s`, which determines the operational status by filtering instead
  of by physical simulation. It implies kink rejection, since the filtering steps are only
  defined there. ([#1072]) ([**@marcelwa**])

#### Continuous integration

- 👷 Add source distribution checks and Python lint and test jobs, including
  minimum-dependency tests. ([#1093], [#1144], [#1162]) ([**@marcelwa**])

#### Data structures

- ✨ Add a `std::hash` specialization for `fiction::sidb_defect`. ([#1146])
  ([**@marcelwa**])
- ✨ Add `hash_combine_unordered`, which folds hash values commutatively and therefore
  suits containers whose iteration order is not canonical. ([#1146]) ([**@marcelwa**])

#### Experiments

- ✨ Add `operational_domain_3d_bestagon_grid_vs_sketch`, which compares grid search
  against the operational domain sketch over a three-dimensional parameter space.
  ([#1072]) ([**@marcelwa**])

#### Gate libraries

- ✨ Add `sim7_mol_library` and `mol_qca_technology`, which apply the SIM(7)-MolPDK
  molecular QCA standard-cell library to gate-level layouts, with QLL/SVG export and
  Python bindings. ([#846]) ([**@hibenj**], [**@marcelwa**], [**@Drewniok**])

#### Python bindings

- ✨ Expose `generate_bdl_input_pattern_layouts` and the new `is_operational` and
  `critical_temperature_gate_based` overloads. ([#1069], [#1071]) ([**@marcelwa**])
- ✨ Expose `number_of_threads` on `operational_domain_params` and
  `displacement_robustness_domain_params`. ([#1071]) ([**@marcelwa**])
- ✨ Expose `mol_qca_technology`, `mol_qca_layout`, `write_mol_qca_layout_svg`, and
  `apply_sim7_mol_library`. ([#846]) ([**@hibenj**], [**@marcelwa**], [**@Drewniok**])
- ✨ Expose `state_type`, which makes
  `calculate_energy_and_state_type_with_kinks_accepted`/`_rejected` and
  `occupation_probability_gate_based` callable from Python. ([#1142]) ([**@marcelwa**])

#### Tooling

- 🔧 Add the `license-tools` hook to enforce the MIT copyright header on Python files.
  ([#1143]) ([**@marcelwa**])
- 🔧 Add the `minimums` nox session, which runs the Python test suite on Python 3.10
  against the lowest declared direct dependencies instead of the newest compatible ones.
  ([#1144]) ([**@marcelwa**])

### Changed

#### Algorithms

- ♻️ Default to `mockturtle::emap` in `technology_mapping` and the `map` command. ([#866])
  ([**@marcelwa**])
- 💥 Change `technology_mapping_params::mapper_params` and
  `technology_mapping_stats::mapper_stats` to `mockturtle::emap_params` and
  `mockturtle::emap_stats`. ([#866]) ([**@marcelwa**])
- 💥 Warn when `map` remaps a mapped network and report mapping errors without storing a
  failed result. ([#866]) ([**@marcelwa**])
- ⚡ Generate input pattern layouts once per `operational_domain` or
  `critical_temperature_domain` call, speeding up SiQAD grid search by about 10%.
  ([#1069]) ([**@marcelwa**])
- ⚡ Parallelize `operational_domain_flood_fill` over a pool of worker threads. The result
  is independent of exploration order and therefore unchanged. ([#1046]) ([**@marcelwa**])
- ⚡ Reuse input layouts and BDL detection results from the operational domain at every
  `critical_temperature_domain` sample. ([#1071]) ([**@marcelwa**])
- ⚡ Build the canvas charge distribution surface once per `is_operational` call. ([#1071])
  ([**@marcelwa**])
- ⚡ Compute the fixed BDL dot distances for input assignment once in the
  `bdl_input_iterator` constructor. ([#1071]) ([**@marcelwa**])
- ⚡ Detect output BDL pairs once per operational check under `TOLERATE_KINKS`. ([#1071])
  ([**@marcelwa**])
- ⚡ Reject duplicates by digest in `generate_multiple_random_sidb_layouts`. Collecting
  4,000 layouts with ten SiDBs each takes about 7 ms, down from 160 ms. ([#1146])
  ([**@marcelwa**])

#### Build system

- 🔧 Raise the required C++ standard from C++17 to C++20. ([#1038]) ([**@marcelwa**])
- 🔧 Fetch dependencies as release archives instead of git clones, which cuts
  `tests-slim`'s `_deps` from 504 MB to 262 MB. `mockturtle` stays a clone because it uses
  a submodule. ([#1080]) ([**@marcelwa**])
- ⚡ Enable `FICTION_LIGHTWEIGHT_DEBUG_BUILDS` for `ci-debug`, `dev`, and `tests-slim` to
  reduce Debug compile time and memory. ([#1081]) ([**@marcelwa**])
- ⚡ Extend `FICTION_ENABLE_PCH` to tests as well as the CLI and enable it in `dev` and
  `tests-slim`. ([#1081]) ([**@marcelwa**])
- 🔧 Move experiment builds from CI presets to a dedicated Experiments job. ([#1081])
  ([**@marcelwa**])
- 🔧 Replace `setuptools-scm` with `vcs-versioning` for Git version detection and drop
  `setuptools`. Require `scikit-build-core~=1.0.3` for source builds. ([#1132])
  ([**@marcelwa**])
- 🔧 Extend the CMake policy range to 4.4. ([#1132]) ([**@marcelwa**])

#### Code quality

- 💥 Scope the C++ `cell_type` enums for QCA, iNML, and SiDB. Python is unaffected.
  ([#1137]) ([**@hibenj**])
- ♻️ Reduce the dependencies transitively included by `traits.hpp`. ([#1081])
  ([**@marcelwa**])
- 💥 Move `determine_all_combinations_of_distributing_k_entities_on_n_positions` from
  `fiction/utils/math_utils.hpp` to `fiction/utils/combination_utils.hpp`. Include the new
  header. ([#1081]) ([**@marcelwa**])
- ♻️ Modernize the entire code base for C++20, adopting `std::ranges` algorithms,
  concepts, defaulted comparison operators, and designated initializers throughout.
  ([#1038], [#1039], [#1040], [#1041], [#1042], [#1044], [#1048], [#1049], [#1059])
  ([**@marcelwa**])
- ♻️ Use `requires` clauses on path-finding, operational domain, and `hexagonal_layout`
  entry points to report failed type checks at the call site. ([#1084]) ([**@marcelwa**])
- ♻️ Reject invalid `HexagonalCoordinateSystem` arguments when naming the
  `hexagonal_layout` type, before construction. ([#1084]) ([**@marcelwa**])
- ♻️ Propagate asynchronous worker failures in `exact` instead of reporting that no layout
  was found. ([#1084]) ([**@marcelwa**])
- ♻️ Migrate the `pyfiction` tests from `unittest` to pytest and expand Python linting.
  ([#1087]) ([**@marcelwa**])

#### Continuous integration

- 👷 Parse docstrings with pinned libclang, `-std=c++20`, and the configured build's
  includes and defines, eliminating about 180 parse errors. ([#1077]) ([**@marcelwa**])
- 👷 Consolidate twelve workflows into `ci.yml` and `cd.yml` with reusable jobs. Select
  jobs by changed paths and aggregate their results in `🚦 Check`. ([#1134])
  ([**@marcelwa**])
- ⚠️ Update branch protection to require `🚦 Check`, `🔍 Change / 🕵️ Check`,
  `pre-commit.ci - pr`, and `docs/readthedocs.org:fiction`. Remove obsolete checks and
  avoid requiring individual matrix jobs. ([#1134]) ([**@marcelwa**])
- 👷 Restrict publishing credentials for PyPI, Docker Hub, and ghcr.io to `cd.yml`, which
  runs on published releases. ([#1134]) ([**@marcelwa**])
- 👷 Trigger wheel builds on changes to any extension input, including source files and
  packaging metadata. ([#1134]) ([**@marcelwa**])
- 👷 Update Ubuntu compilers for C++20 by dropping `g++-10`, `clang++-14`, and `clang++-15`
  and adding `clang++-19` and `clang++-20`. ([#1038]) ([**@marcelwa**])
- 👷 Run the `pyfiction` test suite against each repaired wheel in place of an import smoke
  test. ([#1081]) ([**@marcelwa**])
- ⚡ Run independent prek checks concurrently, reducing warm `prek run -a` time by about
  18%. ([#1133]) ([**@marcelwa**])
- 👷 Check the generated header in `🐍 Docstrings` and upload it as an artifact. Fail on
  differences without committing the file automatically. ([#1148]) ([**@marcelwa**])
- 👷 Enable Z3 on `ubuntu-24.04-arm` test jobs using the `arm64` archive from
  `cda-tum/setup-z3`. ([#1163]) ([**@marcelwa**])

#### Dependencies

- 💥 Raise the `z3-solver` minimum from 4.8.0 to 4.10.2 for wheel coverage on all supported
  platforms. Earlier versions can trigger unsupported source builds on macOS and Linux
  aarch64. ([#1162]) ([**@marcelwa**])
- ♻️ Raise the Z3 version pinned in CI and in the Docker image from 4.13.4 to 4.14.1.
  Newer releases require glibc 2.38, which the `ubuntu-22.04` job does not provide.
  ([#1163]) ([**@marcelwa**])
- ♻️ Pin `z3-solver` in Linux wheels and move aarch64 builds to `manylinux_2_34`. These
  aarch64 wheels require glibc 2.34. ([#1163]) ([**@marcelwa**])

#### Documentation

- 📝 Update the contributor guide and README badges for the consolidated CI and CD
  workflows. ([#1134], [#1147]) ([**@marcelwa**])

#### Experiments

- ♻️ Write generated surfaces from `generate_defective_surface.py`, accept command-line
  parameters, and declare dependencies inline for standalone execution. ([#1093])
  ([**@marcelwa**])

#### Python bindings

- 💥 Rename generated docstring symbols from `__doc_*` to `mkd_doc_*`. Rename matching
  hand-written symbols and keep `DOC(...)` calls unchanged. ([#1077]) ([**@marcelwa**])
- ♻️ Adopt nanobind's split mode, so one `abi3` wheel per platform now covers Python 3.10
  and up instead of four. `mnt.pyfiction` gains a `nanobind-backend` runtime dependency.
  ([#1160]) ([**@marcelwa**])
- ⚡ Hide the embedded `tinyxml2`, `graph-coloring`, and ALGLIB symbols in `pyfiction` and
  discard unreferenced sections, reducing the extension from 12.0 MB to 9.1 MB. ([#1174])
  ([**@marcelwa**])

### Removed

#### Algorithms

- 🔥 Remove Mugen, its vendored Glucose solver, the `onepass` command, and
  `one_pass_synthesis()`. Use `exact` with Z3 to place and route a logic network.
  ([#1043]) ([**@marcelwa**])
- 🔥 Remove `jump_point_search()`. Use `a_star()` instead. ([#1043]) ([**@marcelwa**])
- 🔥 Remove `qca_energy_dissipation()` and the `energy` CLI command. ([#1043])
  ([**@marcelwa**])

#### Build system

- 🔥 Remove `FICTION_ENABLE_UNITY_BUILD`, which set a non-propagating property on an
  `INTERFACE` target and therefore never did anything. ([#1081]) ([**@marcelwa**])

#### CLI

- 🔥 Remove the `--logic_sharing` flag from `map`, which `mockturtle::emap` does not
  support. ([#866]) ([**@marcelwa**])

#### Continuous integration

- 🔥 Retire the separate Python CI workflow in favor of wheel tests. Run `nox -s tests`
  locally. ([#1081]) ([**@marcelwa**])

#### Data structures

- 🔥 Remove `range_t` from `fiction/utils/range.hpp`. Iterate over `coordinates()` and
  `ground_coordinates()` as before using their new `std::ranges::subrange` results.
  ([#1043]) ([**@marcelwa**])

#### Python bindings

- 🔥 Drop the free-threaded `cp314t` wheel pending the Python 3.15 `abi3t` stable ABI
  ([PEP 803](https://peps.python.org/pep-0803/)). ([#1160]) ([**@marcelwa**])
- 🔥 Remove the `DISABLE_GIL` scikit-build-core override for free-threaded Windows builds.
  No CMake code ever read the define, and split mode rejects free-threaded interpreters
  outright. ([#1160]) ([**@marcelwa**])

### Fixed

#### Algorithms

- 🐛 Reject operational domain sketches (`FILTER_ONLY`) without `REJECT_KINKS` or `LOGIC`
  cells instead of silently simulating the full space. ([#1072]) ([**@marcelwa**])
- 🐛 Fix a division by zero in the parallel operational domain, defect influence, and
  displacement robustness helpers, which divided by a worker count of zero when there is
  no work at all. `operational_domain_random_sampling` with `samples = 0` reached it.
  ([#1071]) ([**@marcelwa**])
- 🐛 Fix `is_operational` reporting every layout operational without checking it when
  `FILTER_ONLY` was combined with `TOLERATE_KINKS`. All entry points now decide canvas
  filtering in one place. ([#1071]) ([**@marcelwa**])
- 🐛 Fix the enclosure inference of `operational_domain_contour_tracing`, which an inverted
  guard had left permanently inactive, so its flood fill could suppress the tracing of
  other operational islands. ([#1045]) ([**@marcelwa**])
- 🐛 Fix an off-by-one in `operational_domain_contour_tracing`'s boundary search that
  skipped the first sweep dimension's lowest step index, marking every reachable point
  operational without simulation. ([#1072]) ([**@marcelwa**])
- 🐛 Fix a data race on `quicksim`'s timeout flag, which every worker thread wrote as a
  plain `bool`. It is now `std::atomic_bool`. ([#1086]) ([**@marcelwa**])

#### Build system

- 🔧 Exclude local build, virtual environment, and editor files from source distributions.
  ([#1093]) ([**@marcelwa**])
- 🔧 Fix the source distribution shipping none of the C++ sources it needs to build, which
  made `pip install mnt.pyfiction` fail wherever no matching wheel exists. ([#1093])
  ([**@marcelwa**])

#### CLI

- 🐛 Update the `qll` command's description to mention molQCA layouts and SCERPA
  simulations. ([#1136]) ([**@hibenj**])

#### Code quality

- 🐛 Fix the execution-policy guard in `execution_utils.hpp`, which read the feature-test
  macros before including `<version>` and disabled parallel STL algorithms on every Clang
  build. ([#1086]) ([**@marcelwa**])
- 🐛 Fix `fmt` compile-time format-string errors exposed by the C++20 upgrade. ([#1038])
  ([**@marcelwa**])
- 🐛 Fix `std::string_view::data()` calls that assumed null termination, which
  `std::string_view` does not guarantee. ([#1042], [#1044], [#1049]) ([**@marcelwa**])
- 🐛 Fix plain `char` values being passed to `::toupper`, `::tolower`, `::isdigit`, and
  `::isxdigit`, which is undefined behavior on platforms with a signed `char`. ([#1042],
  [#1044]) ([**@marcelwa**])
- 🐛 Fix a signed-integer overflow in `to_siqad_coord` for the minimum representable `y`
  value. ([#1042]) ([**@marcelwa**])

#### Continuous integration

- 👷 Rename `.readthedocs.yml` to `.readthedocs.yaml`, the name the preview guard and the
  `check-readthedocs` hook expect, so editing the file rebuilds the documentation preview.
  ([#1134]) ([**@marcelwa**])
- 👷 Pin the vendored `alice` dependency's `GIT_TAG` to a fixed commit carrying a C++20
  fix, instead of floating on `master`. ([#1038]) ([**@marcelwa**])
- 👷 Restore compiler caching on the `ubuntu-24.04-arm` test jobs. ([#1081])
  ([**@marcelwa**])
- 👷 Fix the packaging path filter still pointing at the removed `bindings/pyfiction/**`.
  ([#1134]) ([**@marcelwa**])

#### Documentation

- 🐛 Fix the `doc_overview_table` directive rendering `None` in the description column for
  a function without a Doxygen brief description. ([#1093]) ([**@marcelwa**])

#### Experiments

- 💥 Prevent `generate_defective_surface.py` from clipping defects at surface edges. This
  changes the generated surface. ([#1093]) ([**@marcelwa**])
- 🐛 Reject coverage outside `[0.0, 1.0]` and nonpositive dimensions in
  `generate_defective_surface.py` instead of silently writing an empty surface. ([#1093])
  ([**@marcelwa**])

#### I/O

- 🐛 Fix `write_qca_layout_svg`'s simple-mode output emitting malformed `fill:##000000` for
  constant-0/1 QCA cells instead of `fill:#000000`. ([#1136]) ([**@hibenj**])

#### Python bindings

- 🐛 Fix the `sidb_defect` `operator!=` binding, which referenced a docstring symbol that
  is no longer emitted now that the operator is compiler-synthesized. ([#1041])
  ([**@marcelwa**])
- 🐛 Fix nine `DOC(...)` references to nonexistent symbols from the old parser. Document
  `*_stats` runtime members under their real names. ([#1077]) ([**@marcelwa**])
- 🐛 Fix pytest collection of the BDL input iterator tests. ([#1081]) ([**@marcelwa**])

## [0.7.0] - 2026-07-31

_See the [upgrade guide](UPGRADING.md#070) for migration steps._

> Cliché or not, "stranger than fiction" expresses exactly how I feel about the truth.
>
> — Richard Dawkins

### Added

#### Documentation

- 📝 Add `AGENTS.md` to guide AI agents in the repository. ([#890]) ([**@marcelwa**])

#### Build system

- 🔧 Add `CMakePresets.json` with presets for common local development workflows (`dev`,
  `dev-asan`, `dev-full`, `release`, `deploy`, `coverage`) as well as CI-mirroring presets
  (`ci-debug`, `ci-release`, `ci-codeql`, `ci-tidy`) that let CI failures be reproduced
  locally with a single `cmake --preset <name>` invocation. ([#1008]) ([**@marcelwa**])
- 🔧 Add support for CMake version 4+. ([#898]) ([**@marcelwa**])

#### Tooling

- 🔧 Add the `check-vcs-permalinks`, `check-symlinks`, `check-json`,
  `cmake-format-precommit`, and `uv-pre-commit` hooks. ([#898]) ([**@marcelwa**])
- 🔧 Enable auto-merging stable non-major dependency releases via Renovate. ([#903],
  [#904]) ([**@marcelwa**])

#### Continuous integration

- 👷 Scan workflows with Zizmor on pushes, pull requests, and merge groups. Upload results
  to code scanning or print them in the log for fork PRs with read-only tokens. ([#1015])
  ([**@marcelwa**])

### Changed

#### Build system

- 🔧 Restructure the CLI command implementation to improve code organization, modularity,
  and compilation speed. ([#854]) ([**@marcelwa**])
- 🔧 Refactor the entire CMake build system to use `FetchContent` for dependency management
  instead of git submodules. ([#898]) ([**@marcelwa**])
- 🔧 Move vendored libraries from `libs/` to `vendors/`. ([#898]) ([**@marcelwa**])
- 🔧 Improve build configuration and option handling for better modularity. ([#898])
  ([**@marcelwa**])
- 🔧 Address several CMake and compiler warnings (including CMP0148 and Pybind11
  compatibility) as well as CMake code smells. ([#898]) ([**@marcelwa**])
- 🔧 Streamline package installation and discovery process. ([#898]) ([**@marcelwa**])

#### Continuous integration

- 👷 Configure Linux, macOS, Windows, coverage, CodeQL, Clang-Tidy Review, and Docker
  builds through CMake presets in place of manual `-D` flags. ([#1008]) ([**@marcelwa**])
- 👷 Run Release Drafter on `ubuntu-slim` because it needs only the GitHub API. ([#1015])
  ([**@marcelwa**])
- 👷 Harden workflows following the Zizmor audit. Limit job permissions, disable credential
  persistence on read-only checkouts, pass matrix and workspace values through environment
  variables, and disable the PyPI build cache to prevent cache poisoning. ([#1015])
  ([**@marcelwa**])

#### Python bindings

- ♻️ Restructure the `pyfiction` bindings to use multiple translation units (one `.cpp`
  file per binding) for better modularity and faster incremental compilation. ([#926])
  ([**@marcelwa**])

#### Tooling

- 🔧 Replace `pre-commit` with `prek`, a faster Rust reimplementation that stays compatible
  with `pre-commit.ci`. ([#1007]) ([**@marcelwa**])

#### Dependencies

- ⬆️ Update all dependencies to their latest versions. ([#898], [#1018]) ([**@marcelwa**])

### Fixed

#### Code quality

- 🐛 Address several `clang-tidy` warnings throughout the code base. ([#898], [#926])
  ([**@marcelwa**])
- 🐛 Fix potential unsigned underflow in a test, simplify a nested single-value `switch`,
  tighten Python assertions, and remove duplicate imports, an unused variable, and dead
  code flagged by CodeQL. ([#1016]) ([**@marcelwa**])

#### Continuous integration

- 👷 Keep Renovate from selecting Sphinx 8.2 or newer for Python versions below 3.11.
  ([#1006]) ([**@marcelwa**])
- 👷 Exclude vendored third-party dependencies (fetched via CMake `FetchContent`) and the
  purely stylistic `cpp/poorly-documented-function` query from CodeQL analysis, removing
  hundreds of alerts this project cannot act on. ([#1016]) ([**@marcelwa**])

#### Documentation

- 🐛 Fix several stale `**Header:**` references pointing at renamed header files. ([#1014])
  ([**@marcelwa**])
- 🐛 Fix an inconsistent `fiction::` namespace omission in a `doxygenfunction` directive.
  ([#1014]) ([**@marcelwa**])
- 🐛 Fix a duplicated `doxygenstruct` directive for `displacement_robustness_domain`.
  ([#1014]) ([**@marcelwa**])
- 🐛 Fix broken internal references in the publications list. ([#1014]) ([**@marcelwa**])
- 🐛 Add missing Python binding exports (`charge_distribution_history`,
  `sidb_charge_states_for_base_number`) that were referenced by the documentation but not
  importable. ([#1014]) ([**@marcelwa**])

#### Python bindings

- 🐛 Add missing docstrings for numerous `pyfiction` constructors (e.g.,
  `cartesian_gate_layout`) that were previously undocumented despite an equivalent,
  documented constructor overload existing. ([#1017]) ([**@marcelwa**])
- 🐛 Add missing docstrings for several dunder/operator methods (e.g.,
  `bdl_input_iterator_params`, `__repr__`, `__hash__`, `__getitem__`) across the layout,
  network, and SiDB simulation bindings. ([#1017]) ([**@marcelwa**])

### Removed

#### Continuous integration

- 🔥 Drop the macOS 13 Intel runner from CI and Python wheel builds. ([#860])
  ([**@Drewniok**])

## [0.6.12] - 2025-10-29

_See the [upgrade guide](UPGRADING.md#0612) for migration steps._

### Added

#### Algorithms

- ✨ Add a random fanout substitution strategy. ([#743]) ([**@simon1hofmann**],
  [**@marcelwa**])
- ✨ Add a maximum-effort `gold` mode that combines random fanout substitution and random
  topological orders to improve layout quality. ([#743]) ([**@simon1hofmann**],
  [**@marcelwa**])
- ✨ Add a `gold` flag to require straight routing of NOT gates. ([#784])
  ([**@simon1hofmann**], [**@marcelwa**])
- ✨ Add a `gold` parameter to skip tiles during PI placement and improve the chance of
  finding a layout. ([#820]) ([**@simon1hofmann**], [**@marcelwa**])
- ✨ Add a `gold` flag to randomize the number of tiles skipped during PI placement.
  ([#820]) ([**@simon1hofmann**], [**@marcelwa**])
- ⚡ Improve performance of `hexagonalization`. ([#837]) ([**@simon1hofmann**],
  [**@marcelwa**])
- ⚡ Improve performance of SiDB simulation algorithms through changes in the underlying
  data structures. ([#738]) ([**@wlambooy**], [**@Drewniok**])
- ✨ Reimplement Graphviz's Mincross algorithm. ([#736]) ([**@hibenj**], [**@marcelwa**])
- ✨ Add a breadth-first topological view. ([#736]) ([**@hibenj**], [**@marcelwa**])
- ✨ Add `PRUNING_BASED` to speed up SiDB gate design by pruning non-operational layouts.
  ([#760]) ([**@Drewniok**])

#### Experiments

- ✨ Add a script to analyze SiDB layout figures of merit. ([#778]) ([**@Drewniok**])
- ✨ Add a QuickCell experiment script. ([#762]) ([**@Drewniok**])
- ✨ Add a minimal SiDB gate design experiment script. ([#763]) ([**@Drewniok**])

#### Continuous integration

- 👷 Support Python 3.14. ([#864]) ([**@marcelwa**])

#### Documentation

- 📝 Add references to newly published papers. ([#753], [#776], [#817], [#839])
  ([**@Drewniok**], [**@simon1hofmann**])

### Changed

#### CLI

- ♻️ Report layout width and height alongside the area in `area`. ([#828])
  ([**@marcelwa**], [**@simon1hofmann**])

#### Continuous integration

- 👷 Switch to the `Ninja` generator for Windows CI builds. ([#865]) ([**@marcelwa**])

#### Documentation

- 📝 Modernize README and Getting Started section of the documentation. ([#818])
  ([**@marcelwa**])

#### Dependencies

- ⬆️ Update all dependencies to their latest versions. ([#754], [#847], [#861], [#867],
  [#871]) ([**@marcelwa**])

### Fixed

#### Data structures

- 🐛 Fix I/O cell handling in `cell_level_layout`'s `assign_cell_type` member function.
  ([#747]) ([**@Drewniok**], [**@marcelwa**])
- 🐛 Fix system energy calculation in `charge_distribution_surface` in corner cases.
  ([#738]) ([**@wlambooy**], [**@Drewniok**])
- 🐛 Add missing `clone` member functions to _pyfiction_'s SiDB lattices. ([#748])
  ([**@marcelwa**])

#### Algorithms

- 🐛 Fix a corner case in `hexagonalization` when extending POs to the bottom border.
  ([#819]) ([**@simon1hofmann**])
- 🐛 Preserve POs at the borders during `post_layout_optimization` and `wiring_reduction`
  and prevent them from disappearing. ([#796]) ([**@simon1hofmann**], [**@marcelwa**])
- 🐛 Fix `band_bending_resilience` calculation of SiDB layouts for unspecified transition
  types. ([#770]) ([**@Drewniok**])

#### Experiments

- 🐛 Report a missing ALGLIB dependency in experiment scripts that require it, avoiding
  compilation failures. ([#826]) ([**@Drewniok**], [**@marcelwa**])

#### Continuous integration

- 👷 Fix `clang-tidy` CI failures on pull requests from forks. ([#853]) ([**@marcelwa**])

#### Code quality

- 🐛 Address several `clang-tidy` warnings throughout the code base. ([#827])
  ([**@simon1hofmann**])

### Removed

#### Continuous integration

- 🔥 Drop Windows 2019 and v142 support. ([#757]) ([**@marcelwa**])
- 🔥 Drop Python 3.9 support due to its end-of-life status. ([#864]) ([**@marcelwa**])

## [0.6.11] - 2025-04-23

### Added

#### Algorithms

- ✨ Add parameters to move inputs to the top border or outputs to the bottom border after
  `hexagonalization`. ([#692]) ([**@simon1hofmann**], [**@marcelwa**])

#### Experiments

- ✨ Add an experiment for comprehensive critical-temperature domain analysis. ([#684])
  ([**@Drewniok**])
- ✨ Report total simulation runtime in the physical simulation experiment. ([#680])
  ([**@Drewniok**])

#### Python bindings

- ✨ Add a dictionary-like Python interface for `operational_domain` and
  `critical_temperature_domain`. ([#741]) ([**@marcelwa**], [**@Drewniok**])

### Changed

#### Documentation

- 📝 Modernize the documentation builds by migrating the RTD build from `pip` to `uv`.
  ([#731]) ([**@marcelwa**])

#### Algorithms

- ♻️ Refactor `QuickSim` to remove magic number for upper limit calculation. ([#679])
  ([**@Drewniok**])
- ♻️ Refactor random layout design functions. ([#678]) ([**@Drewniok**])

### Fixed

- 🐛 Fix a bug in the z-dimension when determining the aspect ratio for cell-level layouts.
  ([#730]) ([**@wlambooy**], [**@Drewniok**])
- 🐛 Fix an issue in the TTS calculation caused by the automatic base detection being
  activated. ([#721]) ([**@Drewniok**])
- 🐛 Fix links in the README after the linked repository moved. ([#718]) ([**@Drewniok**])
- 🐛 Exclude `ClusterComplete` from engine selection when ALGLIB is disabled. ([#700])
  ([**@Drewniok**])
- 🐛 Fix inconsistencies and various bugs in SiDB simulation/analysis. ([#693])
  ([**@Drewniok**], [**@marcelwa**])
- 🐛 Fix LT, LE, GT, and GE gate handling in gate-level layouts and their readers and
  writers. ([#689]) ([**@marcelwa**])
- 🐛 Fix a bug in the crossing count calculation of gate-level layouts. ([#686])
  ([**@simon1hofmann**])
- 🐛 Increase floating point precision to avoid undetected degeneracy in the physical
  simulation of SiDB layouts. ([#685]) ([**@Drewniok**], [**@marcelwa**])

## [0.6.10] - 2025-02-21

### Fixed

- 🐛 Fix the Python bindings for the critical temperature domain simulation. ([#673])
  ([**@Drewniok**])

## [0.6.9] - 2025-02-12

### Added

#### Algorithms

- ✨ Add `ClusterComplete`, a novel exact physical simulator for SiDB layouts with
  substantially improved runtimes, allowing the simulation of multi-gate SiDB layouts.
  ([#390]) ([**@wlambooy**], [**@Drewniok**])
- ✨ Add temperature-aware operational domain simulation and simplify integration of
  additional figures of merit. ([#646]) ([**@Drewniok**], [**@marcelwa**])

### Changed

#### Build and documentation

- 📝 Add optional usage of [jemalloc](https://github.com/jemalloc/jemalloc) to speed up
  certain parallelized applications. ([#640]) ([**@wlambooy**])

### Fixed

#### Algorithms

- 🐛 Fix a bug in `apply_gate_library` that resulted in incorrect cell-level layout sizing.
  ([#653]) ([**@wlambooy**])

#### Build and documentation

- 🐛 Add a CMake file for detecting pre-installed jemalloc. ([#657]) ([**@wlambooy**])

#### Experiments

- 🐛 Fix a non-critical bug that occurred when ALGLIB was disabled. ([#652])
  ([**@wlambooy**], [**@Drewniok**])

## [0.6.8] - 2025-01-25

### Added

#### Data structures

- ✨ Add `virtual_pi_network` that allows for the duplication of input signals. ([#543])
  ([**@hibenj**], [**@marcelwa**])
- ✨ Add `mutable_rank_view` that allows for the reordering of nodes. ([#543])
  ([**@hibenj**], [**@marcelwa**])
- ✨ Add `static_depth_view` that disables depth recomputation. ([#543]) ([**@hibenj**],
  [**@marcelwa**])

#### Algorithms

- ✨ Check equivalence for networks with virtual PIs. ([#543]) ([**@hibenj**],
  [**@marcelwa**])

#### Clocking schemes

- ✨ Add the SRS clocking scheme. ([#641]) ([**@simon1hofmann**])

#### Continuous integration

- 👷 Add Linux on ARM runners. ([#635]) ([**@marcelwa**])

### Fixed

#### Continuous deployment

- 🐛 Fix a critical issue with wheel building and deployment to PyPI that caused some
  operating systems to not be served. ([#644]) ([**@simon1hofmann**])

#### Experiments

- 🐛 Fix outdated paths in the `QuickCell` experiment script. ([#643]) ([**@Drewniok**])

## [0.6.7] - 2025-01-20

_See the [upgrade guide](UPGRADING.md#067) for migration steps._

### Added

#### Algorithms

- ✨ Measure SiDB defect clearance with grid search, random sampling, and contour tracing.
  Simplify defect influence simulation and use QuickCell pruning to identify
  non-operational layouts. ([#546], [#602]) ([**@Drewniok**], [**@marcelwa**])

#### Experiments

- ✨ Add rectangular SiDB gate skeletons (16.896 nm x 16.896 nm) and a script for designing
  a corresponding library. ([#600]) ([**@Drewniok**])
- ✨ Enhance results tables in the `QuickCell` experiment script with information about how
  many layouts remain and are pruned at each pruning step. ([#595]) ([**@Drewniok**],
  [**@marcelwa**])

#### Continuous integration

- 👷 Add macOS 15 and Windows 2025 to the CI. ([#624], [#625]) ([**@Drewniok**],
  [**@marcelwa**])
- 👷 Add [Renovate](https://github.com/renovatebot/renovate) to keep dependencies
  up-to-date. ([#608]) ([**@marcelwa**])
- 👷 Add [ruff](https://docs.astral.sh/ruff/) as a Python linter and
  [mypy](https://mypy-lang.org/) for static Python type checking. Extended the pre-commit
  configuration with `check-jsonschema`, `validate-pyproject-schema-store`, `nb-clean`,
  `prettier`, `ruff`, and `mypy`. ([#603]) ([**@marcelwa**])

#### CLI

- ✨ Add an optional callback to [ABC](https://github.com/berkeley-abc/abc) in the
  _fiction_ CLI. ([#605]) ([**@marcelwa**])

### Changed

#### Continuous integration

- 👷 Update the workflow to reduce runtime when building the wheels by excluding redundant
  combinations of OSs and Python versions. ([#601]) ([**@marcelwa**])

### Fixed

- 🐛 Fix a bug in the `show` command of the CLI. ([#615]) ([**@simon1hofmann**],
  [**@marcelwa**])

### Removed

#### Continuous integration

- 🔥 Drop Python 3.8 support due to its end-of-life status. ([#629]) ([**@marcelwa**])
- 🔥 Drop Dependabot. ([#608]) ([**@marcelwa**])

## [0.6.6] - 2024-11-26

### Added

#### Algorithms

- ✨ Detect layouts that fail because of kinks and control kink handling in SiDB
  critical-temperature simulations. ([#573], [#587]) ([**@Drewniok**])

#### Python bindings

- ✨ Support Python 3.13 (including GIL-free multi-threading). ([#557], [#567])
  ([**@marcelwa**])

#### I/O

- ✨ Add an SVG writer for SiDB layouts. ([#565], [#590]) ([**@Drewniok**],
  [**@marcelwa**])

#### Experiments

- ✨ Ship the SiQAD and Bestagon gate libraries as SQD files. ([#554], [#555])
  ([**@Drewniok**])

#### Documentation

- 📝 Add the wiring reduction paper to the publication list. ([#571])
  ([**@simon1hofmann**])
- 📝 Add Willem Lambooy to the authors list. ([#581]) ([**@marcelwa**])

#### Continuous integration

- 👷 Improve the Docker workflow and publish images to Docker Hub. ([#558], [#580])
  ([**@marcelwa**])

### Changed

#### Continuous integration

- 👷 Exclude long-running tests from the Debug CI workflows. ([#574]) ([**@Drewniok**])

### Fixed

- 🐛 Fix a bug in SiDB gate design when using skeletons with I/O wires facing east.
  ([#594]) ([**@Drewniok**])
- 🐛 Handle layouts with PIs away from the borders in post-layout optimization and wiring
  reduction. ([#566]) ([**@simon1hofmann**])
- 🐛 Fix neutral defect handling in CDS and correct gate design termination condition.
  ([#551]) ([**@Drewniok**])
- 🐛 Evaluate dynamic format strings at runtime to avoid `consteval` errors. ([#585])
  ([**@marcelwa**])
- 🐛 Restore the Microsoft logo in the CI badge with a base64-encoded SVG. ([#582])
  ([**@marcelwa**])
- 🐛 Remove explicit Xcode version setup for macOS 13 CIs. ([#570]) ([**@marcelwa**])
- 🐛 Adjust the PyPI deployment target for macOS. ([#572]) ([**@marcelwa**])
- 🐛 Fix bugs introduced by `cell_type::LOGIC` in SiDB layouts. ([#553]) ([**@Drewniok**])
- 🐛 Fix several compiler and linter warnings. ([#559]) ([**@marcelwa**])
- 🐛 Fix documentation for BDL wire detection. ([#556]) ([**@marcelwa**])

## [0.6.5] - 2024-10-22

### Added

#### Experiments

- ✨ Add a script to simulate the critical temperature of SiQAD and Bestagon gates.
  ([#521]) ([**@Drewniok**])

#### Algorithms

- ✨ Add QuickCell for automatic SiDB standard cell design. Support custom cost objectives
  and multithreading in GOLD and a timeout for post-layout optimization. ([#481], [#525],
  [#529], [#538]) ([**@Drewniok**], [**@marcelwa**], [**@simon1hofmann**])
- ✨ Extend the BDL input iterator to support multiple SiDB input representations. ([#521])
  ([**@Drewniok**])

#### Documentation

- 📝 Add a `CITATION.cff` file. ([#537]) ([**@marcelwa**])
- 📝 Add documentation on our latest papers from IEEE-NANO. ([#510]) ([**@marcelwa**],
  [**@simon1hofmann**], [**@Drewniok**])

### Fixed

- 🐛 Address some `clang-tidy` warnings. ([#519], [#522]) ([**@Drewniok**],
  [**@marcelwa**])

## [0.6.4] - 2024-08-30

### Added

#### Algorithms

- ✨ Add squared Euclidean and Chebyshev distance functions for path-finding. ([#512])
  ([**@marcelwa**])

#### Data structures

- ✨ Track the number of crossings in `gate_level_layout`. ([#514]) ([**@simon1hofmann**],
  [**@marcelwa**])

#### CLI

- ✨ Display the current gate layout's crossing count in `ps -g` and `store -g`. ([#514])
  ([**@simon1hofmann**], [**@marcelwa**])

### Fixed

- 🐛 Fix disappearing clocking schemes when applying a gate library to a gate-level layout.
  ([#515]) ([**@marcelwa**])
- 🐛 Fix a few oversights in the RTD documentation of SiDB simulation functionality.
  ([#513]) ([**@marcelwa**])
- 🐛 Fix several typos and docstrings in the codebase. ([#511], [#513]) ([**@marcelwa**])
- 🐛 Address some `clang-tidy` warnings. ([#507]) ([**@simon1hofmann**])

## [0.6.3] - 2024-08-22

### Added

#### Algorithms

- ✨ Add
  [Graph-Oriented Layout Design (GOLD)](https://doi.org/10.1109/NANO61778.2024.10628808)
  for 2DDWave-clocked Cartesian gate-level layouts to trade runtime for quality. Add
  planar and PO-only post-layout optimization flags. ([#456], [#461], [#496])
  ([**@simon1hofmann**], [**@marcelwa**])
- ✨ Add
  [on-the-fly SiDB circuit design on defective H-Si surfaces](https://doi.org/10.1109/NANO61778.2024.10628962),
  displacement robustness domains, physical parameter searches for a given charge
  distribution, and multidimensional operational domains. ([#317], [#416], [#424], [#493])
  ([**@Drewniok**], [**@marcelwa**])

### Changed

- ⚡ Switch from execution policy-based multithreading to manual thread management in
  operational domain computation for platform-independence and better performance in the
  Python bindings. ([#493]) ([**@marcelwa**], [**@Drewniok**])
- ♻️ Extend time-to-solution (TTS) calculation functions. ([#500]) ([**@Drewniok**],
  [**@marcelwa**])
- ♻️ Add a warning when leak sanitizers are used with AppleClang since they are not
  supported. ([#482]) ([**@Drewniok**])
- ♻️ Switch to new compiler and OS versions in the GitHub Actions workflows. ([#466],
  [#499]) ([**@marcelwa**], [**@Drewniok**])
- ⬆️ Update all libraries to the latest versions. ([#459], [#504]) ([**@marcelwa**],
  [**@Drewniok**])

### Fixed

- 🐛 Use tolerances for floating-point comparisons in operational domain computation.
  ([#483]) ([**@Drewniok**])
- 🐛 Fix several post-layout optimization bugs. ([#472]) ([**@simon1hofmann**],
  [**@marcelwa**])
- 🐛 Fix a corner case in `ortho` regarding multi-output nodes. ([#451])
  ([**@simon1hofmann**], [**@marcelwa**])
- 🐛 Enable relocation of all two-input gates during post-layout optimization. ([#453])
  ([**@simon1hofmann**], [**@marcelwa**])

## [0.6.2] - 2024-05-22

_See the [upgrade guide](UPGRADING.md#062) for migration steps._

### Added

#### Experiments

- ✨ Add a script for runtime evaluation of ExGS, QuickExact, and QuickSim on the Bestagon
  gate set. ([#441]) ([**@Drewniok**])

### Fixed

#### Python bindings

- 🐛 Drop the `_100` and `_111` suffix requirement for `detect_bdl_pairs`. ([#442])
  ([**@Drewniok**])
- 🐛 Fix minor Python binding inconsistencies. ([#442]) ([**@Drewniok**])

## [0.6.1] - 2024-05-16

### Added

#### Utils

- ✨ Add truth table helpers for the creation of 3-input functions (NPN class
  representatives). ([#430]) ([**@marcelwa**])

#### Documentation

- 📝 Add information on hexagonalization and post-layout optimization in README and
  ReadTheDocs. ([#434], [#435]) ([**@simon1hofmann**], [**@marcelwa**])

### Changed

#### Continuous integration

- 👷 Limit the number of CI runs for PyPI deployment. ([#436]) ([**@simon1hofmann**])

### Fixed

#### Continuous deployment

- 🐛 Fix the PyPI deployment workflow to publish all wheels properly. ([#431])
  ([**@simon1hofmann**])

## [0.6.0] - 2024-05-05

_See the [upgrade guide](UPGRADING.md#060) for migration steps._

_When it comes to the past, everyone writes fiction._ --- Stephen King

### Added

#### Python bindings

- ✨ Add Python bindings for most of the core functionality of _fiction_ using
  [pybind11](https://github.com/pybind/pybind11). ([#371]) ([**@marcelwa**],
  [**@simon1hofmann**], [**@Drewniok**])
- ✨ Publish the Python bindings on [PyPI](https://pypi.org/project/mnt.pyfiction/).
  ([#371]) ([**@marcelwa**], [**@simon1hofmann**], [**@Drewniok**])

#### Technology

- ✨ Support the H-Si(100)-2x1 and H-Si(111)-1x1 lattice orientations. ([#380])
  ([**@Drewniok**])

#### Algorithms

- ✨ Add post-layout optimization and wiring reduction for 2DDWave-clocked Cartesian
  gate-level layouts (based on [this paper](https://doi.org/10.1145/3611315.3633247)).
  ([#260], [#367]) ([**@simon1hofmann**], [**@marcelwa**])
- ✨ Add SAT-based clock number assignment. ([#381]) ([**@marcelwa**])
- ✨ Add an upper bound option for the total layout area to `exact`. ([#360])
  ([**@marcelwa**])
- ✨ Add an automatic and exhaustive SiDB gate designer (based on
  [this paper](https://doi.org/10.1145/3611315.3633241)). ([#282], [#289])
  ([**@Drewniok**], [**@marcelwa**])
- ✨ Add operational domain computation for SiDB layouts (based on
  [this paper](https://doi.org/10.1145/3611315.3633246)). ([#255]) ([**@marcelwa**])
- ✨ Add the SiDB simulator `quickexact` for exhaustive but fast SiDB layout simulation
  including atomic defects (based on
  [this paper](https://doi.org/10.1109/ASP-DAC58780.2024.10473946)). ([#203])
  ([**@Drewniok**], [**@marcelwa**])
- ✨ Add a random SiDB layout generator. ([#200]) ([**@Drewniok**])
- ✨ Add a 2DDWave distance function. ([#250], [#257]) ([**@marcelwa**])
- ✨ Add a hexagonalization algorithm for transforming Cartesian 2DDWave-clocked layouts
  into ROW-clocked hexagonal layouts (based on
  [this paper](https://doi.org/10.1109/NANO58406.2023.10231278)). ([#198], [#316])
  ([**@simon1hofmann**], [**@marcelwa**])
- ✨ Add temperature-aware SiDB simulation (based on
  [this paper](https://doi.org/10.1109/NANO58406.2023.10231259)). ([#120])
  ([**@Drewniok**], [**@marcelwa**])

#### Data types

- ✨ Add distance maps for faster path-finding via caching or pre-computation. ([#250])
  ([**@marcelwa**])
- ✨ Enable `coord_iterator` for `siqad::coord_t`. ([#223]) ([**@wlambooy**])

#### I/O

- ✨ Add a unified `print_layout` function for all layout types. ([#240]) ([**@marcelwa**])
- ✨ Support `charge_distribution_surface` in `print_layout`. ([#219]) ([**@wlambooy**])
- ✨ Support atomic defects in `print_layout`. ([#261]) ([**@Drewniok**])
- ✨ Support atomic defects in reading and writing SQD files. ([#269]) ([**@Drewniok**])
- ✨ Add a proprietary file format writer for SiDB layouts together with simulation
  results. ([#200]) ([**@Drewniok**])
- ✨ Add a SiDB simulation file writer for [SiQAD](https://github.com/siqad/siqad).
  ([#176], [#197]) ([**@marcelwa**], [**@Drewniok**])

#### Clocking schemes

- ✨ Add the Ripple clocking scheme. ([#358]) ([**@marcelwa**])

#### CLI

- ✨ Add the `miginvopt` and `miginvprop` commands for MIG network optimization and
  inverter propagation from `mockturtle`. ([#248]) ([**@marcelwa**], [**@hibenj**])

#### Utils

- ✨ Add function to round a number to `n` decimal places. ([#189]) ([**@Drewniok**])

#### Libraries

- ⬆️ Update all libraries to the latest versions. ([#405], [#421], [#426])
  ([**@marcelwa**])

#### Continuous integration

- 👷 Add a workflow to build and test the Python bindings. ([#371]) ([**@marcelwa**],
  [**@simon1hofmann**], [**@Drewniok**])
- 👷 Add a workflow to publish the Python bindings to
  [PyPI](https://pypi.org/project/mnt.pyfiction/). ([#371]) ([**@marcelwa**],
  [**@simon1hofmann**], [**@Drewniok**])
- 👷 Add a workflow to extract the docstrings from C++ to make them available in Python.
  ([#371], [#420]) ([**@marcelwa**], [**@simon1hofmann**], [**@Drewniok**])
- 👷 Add a [CodeCov](https://about.codecov.io/) configuration file. ([#339])
  ([**@marcelwa**])
- 👷 Set up [pre-commit](https://pre-commit.com/) checks for formatting and linting.
  ([#341]) ([**@marcelwa**])

#### Build and documentation

- 📝 Add documentation on the Python bindings. ([#371]) ([**@marcelwa**],
  [**@simon1hofmann**], [**@Drewniok**])
- 📝 Overhaul the README. ([#304]) ([**@marcelwa**])
- 📝 Add flags to partially compile select features of the CLI. ([#349]) ([**@marcelwa**],
  [**@Drewniok**])
- 📝 Add latest paper references to the documentation. ([#274], [#275], [#372], [#389])
  ([**@Drewniok**], [**@simon1hofmann**], [**@marcelwa**])
- 📝 Add the Munich Nanotech Toolkit logo. ([#215]) ([**@marcelwa**])
- 📝 Add missing thanks to Giuliana Beretta. ([#217]) ([**@marcelwa**])
- 📝 Add contribution and support info. ([#216]) ([**@marcelwa**])

#### Benchmarks

- ✨ Add combinational networks from the
  [IWLS93 suite](https://ddd.fit.cvut.cz/www/prj/Benchmarks/IWLS93.pdf). ([#394])
  ([**@marcelwa**])
- ✨ Add code benchmarking via [Catch2](https://github.com/catchorg/Catch2). ([#338])
  ([**@Drewniok**])

### Changed

#### Usability

- ♻️ Add return types to the `area`, `critical_path_length_and_throughput`, and
  `equivalence_checking` functions instead of relying on the passed statistics objects.
  ([#395]) ([**@marcelwa**])
- ♻️ Refactor the technology mapping interface. ([#278]) ([**@marcelwa**])
- ♻️ Enable `offset::ucoord_t` and `cube::coord_t` as coordinate types for SiDB
  simulations. ([#336]) ([**@Drewniok**])
- ♻️ Enable path-finding on all layout abstractions. ([#279]) ([**@marcelwa**])
- ♻️ Extend `random_coordinate` to all layout types. ([#233]) ([**@Drewniok**])
- ♻️ Add the EPFL and ISCAS85 benchmarks to the benchmark selector in the experiments.
  ([#221]) ([**@simon1hofmann**])
- ♻️ Change the unit of the `lambda_tf` physical parameter from meter to nanometer.
  ([#188]) ([**@Drewniok**])

#### Experiments

- 🧪 Update the atomic defect-aware SiDB physical design experiment to reproduce
  [the paper](https://doi.org/10.48550/arXiv.2311.12042). Many thanks to Jeremiah
  Croshaw and Samuel Sze Hang Ng for the collaboration! ([#330]) ([**@marcelwa**])

#### Continuous integration

- ⚡ Increase parallelism for building and testing in the Ubuntu and Windows workflows.
  ([#370]) ([**@marcelwa**])
- ⚡ Use `mold` instead of `ld` for faster link times. ([#210]) ([**@marcelwa**])
- 👷 Switch to the newest OS versions in the GitHub Actions workflows. ([#376], [#418])
  ([**@Drewniok**], [**@marcelwa**])

#### Build and documentation

- 📝 Modernize the CMake build system. ([#288]) ([**@marcelwa**])
- 📝 Update the Doxygen documentation system. ([#302]) ([**@marcelwa**])

#### Linting

- ♻️ Make ClangFormat aware of different line ending types and enforce `LF`. ([#177])
  ([**@marcelwa**])

#### Miscellaneous

- ♻️ Update the linguist attributes. ([#301]) ([**@marcelwa**])
- ♻️ Move _fiction_ to the `cda-tum` GitHub organization. ([#249]) ([**@marcelwa**])

### Fixed

- 🐛 Fix minor oversights in using `static constexpr` and `noexcept`. ([#306])
  ([**@marcelwa**])
- 🐛 Fix conversion of cube coordinate with negative y-value to SiQAD coordinate. ([#410])
  ([**@Drewniok**])
- 🐛 Fix an inconsistency in SiDB layout printing. ([#396]) ([**@marcelwa**])
- 🐛 Fix hop energy calculation from neutral to positive SiDB. ([#364]) ([**@Drewniok**])
- 🐛 Update the aspect ratio correctly when `read_sqd_layout` reads SiQAD coordinates.
  ([#355]) ([**@wlambooy**])
- 🐛 Allow updates to atomic defects and assignment of new defects at specific coordinates.
  ([#354]) ([**@Drewniok**])
- 🐛 Correct experiment folder capitalization in `fiction_experiments.hpp`. ([#337])
  ([**@hibenj**])
- 🐛 Fix CodeQL warnings. ([#329]) ([**@Drewniok**])
- 🐛 Fix a bug that caused pre-mature termination of `sidb_surface_analysis`. ([#327])
  ([**@marcelwa**])
- 🐛 Fix design-rule violation testing and equivalence checking on empty gate-level
  layouts. ([#309]) ([**@marcelwa**])
- 🐛 Fix compiler warnings. ([#283], [#318]) ([**@Drewniok**])
- 🐛 Fix a documentation bug in the physical constants section. ([#270]) ([**@Drewniok**])
- 🐛 Fix the bug that some physical parameters were not correctly passed to the simulators.
  ([#262]) ([**@Drewniok**])
- 🐛 Fix `equivalence_checking` on `obstruction_layout` objects. ([#256]) ([**@marcelwa**])
- 🐛 Fix remaining references after the move to `cda-tum` and adjust publication tracking.
  ([#249]) ([**@marcelwa**])
- 🐛 Check physical validity in previously missed `quicksim` cases. ([#241])
  ([**@Drewniok**])
- 🐛 Fix and improve the coordinate system. ([#225]) ([**@wlambooy**])
- 🐛 Fix wrong SiDB locations in a Bestagon tile's input wire. ([#224]) ([**@Drewniok**])
- 🐛 Fix an issue with `charge_distribution_surface` not being recognized as a
  `cell_level_layout`. ([#222]) ([**@marcelwa**])
- 🐛 Fix port routing determination for unconnected gates in the Bestagon library. ([#212])
  ([**@marcelwa**])

## [0.5.0] - 2023-03-30

_See the [upgrade guide](UPGRADING.md#050) for migration steps._

_Fiction is a way to challenge the status quo and to push the boundaries of conventional thinking._ --- unknown

### Added

#### Technology

- ✨ Support the SiDB _Bestagon_ gate library, a standard-tile library for the SiDB
  technology based on hexagonal grids. Many thanks to Samuel Sze Hang Ng for the
  collaboration on [the paper](https://doi.org/10.1145/3489517.3530525)! ([#32])
  ([**@marcelwa**])
- ✨ Support charge states of SiDBs. ([#105]) ([**@Drewniok**], [**@marcelwa**])

#### Algorithms

- ✨ Add exhaustive and heuristic electrostatic ground state simulation and energy
  calculations for SiDB cell-level layouts. ([#105]) ([**@Drewniok**], [**@marcelwa**])
- ✨ Support recursive path enumeration, A* shortest paths, experimental Jump Point Search,
  and Yen's `k` shortest paths on arbitrary layouts and clocking schemes. ([#83])
  ([**@marcelwa**])
- ✨ Add Manhattan, Euclidean, and A* distance functions and functors for layouts. ([#83])
  ([**@marcelwa**])
- ✨ Add unit and random cost functions and functors for layouts. ([#83]) ([**@marcelwa**])
- ✨ Add graph coloring with a selection of SAT solvers or heuristic algorithms. ([#83])
  ([**@marcelwa**])
- ✨ Add efficient multi-path signal routing on gate-level layouts (based on
  [this paper](https://doi.org/10.1145/3565478.3572539)). ([#83]) ([**@marcelwa**])
- ✨ Allow users to blacklist tiles and gates in `exact` for atomic defect-aware
  physical design of SiDB layouts. ([#103]) ([**@marcelwa**], [**@Drewniok**])
- ✨ Add a generic function optimizer based on simulated annealing. ([#148])
  ([**@marcelwa**])

#### Data types

- ✨ Add obstruction layout to represent obstacles in a layout. ([#83]) ([**@marcelwa**])
- ✨ Add edge intersection graphs from enumerated routing paths. ([#83]) ([**@marcelwa**])
- ✨ Add a charge distribution surface for SiDB layouts. ([#105]) ([**@Drewniok**],
  [**@marcelwa**])
- ✨ Add a coordinate type `siqad::coord_t` representing signed SiDB coordinates as
  represented in [SiQAD](https://github.com/siqad/siqad). ([#103]) ([**@marcelwa**],
  [**@Drewniok**])

#### I/O

- ✨ Add molecular FCN support in the QLL writer for MagCAD and SCERPA (many thanks to
  Giuliana Beretta!). ([#49], [#102]) ([**@marcelwa**])
- ✨ Add an SQD reader for the SiDB technology. ([#103]) ([**@marcelwa**], [**@Drewniok**])

#### Clocking Schemes

- ✨ Add the CFE clocking scheme. ([#44]) ([**@marcelwa**])

#### Traits

- ✨ Add `has_*_technology` traits to check for specific cell technologies of layouts and
  libraries. ([#53]) ([**@marcelwa**])

#### Utils

- ✨ Add routing utils. ([#83]) ([**@marcelwa**])
- ✨ Add STL extensions. ([#83], [#119]) ([**@marcelwa**])
- ✨ Add truth table utils. ([#103]) ([**@marcelwa**], [**@Drewniok**])

#### Libraries

- ✨ Add [phmap](https://github.com/greg7mdp/parallel-hashmap) for faster hash maps
  (applied in many core data structures for performance reasons). ([#83], [#118])
  ([**@marcelwa**])
- ✨ Add [TinyXML2](https://github.com/leethomason/tinyxml2) for XML parsing. ([#103])
  ([**@marcelwa**], [**@Drewniok**])

#### Continuous integration

- 👷 Add [clang-tidy](https://clang.llvm.org/extra/clang-tidy/) workflow for static code
  analysis. ([#64]) ([**@marcelwa**])
- 👷 Add [ClangFormat](https://clang.llvm.org/docs/ClangFormat.html) workflow for automatic
  code formatting. ([#75]) ([**@marcelwa**])
- 👷 Add [Release Drafter](https://github.com/marketplace/actions/release-drafter) workflow
  to keep an up-to-date changelog for the next release. ([#139]) ([**@Drewniok**],
  [**@marcelwa**])
- 👷 Add a Docker image workflow to build Docker images for the latest release. ([#55])
  ([**@marcelwa**])

#### Build and documentation

- 📝 Add automatic linking with TBB for parallel algorithms. ([#57]) ([**@marcelwa**])
- 📝 Set up [Dependabot](https://github.com/dependabot) for automatic dependency updates.
  ([`e3822ddca`]) ([**@marcelwa**])
- 📝 Add [CodeQL](https://codeql.github.com/) to automatically scan the code for security
  vulnerabilities. ([#37]) ([**@marcelwa**])
- 📝 Add GitHub issue and pull request templates. ([#133]) ([**@marcelwa**])

### Changed

#### CLI

- ♻️ Split the `upper_bound` parameter of `exact` and `onepass` into `upper_x` and
  `upper_y`. ([#103]) ([**@marcelwa**], [**@Drewniok**])

#### Clocking schemes

- ♻️ Rename ESP to ESR. ([#51]) ([**@marcelwa**])

#### Libraries

- ⬆️ Update all libraries to the latest versions. ([#31]) ([**@marcelwa**])
- ♻️ Move to the upstream version of [Catch2 v3](https://github.com/catchorg/Catch2).
  ([#76]) ([**@marcelwa**])

#### Continuous integration

- 👷 Update CI runners to the latest versions. ([#45], [#132], [#166]) ([**@marcelwa**])
- 👷 Set up [Z3](https://github.com/Z3Prover/z3) with a dedicated action. Many thanks to
  Lukas Burgholzer for his support! ([#58]) ([**@marcelwa**])
- 👷 Enable [Ccache](https://ccache.dev/) for faster compilation in CIs. ([#60])
  ([**@marcelwa**])
- 👷 Build experiments in CI to catch compilation failures. ([#63]) ([**@marcelwa**])
- 👷 Run CI only when relevant files have changed. ([#73]) ([**@marcelwa**])
- 👷 Switch to single-threaded builds in CI to avoid out-of-memory issues. ([#86])
  ([**@marcelwa**])

#### Build and documentation

- 📝 Refactor the CMake build system. ([#42]) ([**@marcelwa**])
- 📝 Improve the README and the documentation. ([#77], [#87], [#167]) ([**@marcelwa**])

### Fixed

- 🐛 Fix compilation issues when a certain header was included multiple times. ([#34])
  ([**@marcelwa**])
- 🐛 Skip experiment compilation when the required Z3 solver is unavailable. ([#36])
  ([**@marcelwa**])
- 🐛 Fix wrong DOT drawer in `write_dot_layout`. ([#66]) ([**@marcelwa**])
- 🐛 Fix MSVC compilation issues. ([#82]) ([**@marcelwa**])
- ⚡ Fix performance issues with `foreach_*` functions on layout types. ([#83])
  ([**@marcelwa**])
- ⚡ Fix performance issues with `std::string` where `std::string_view` was sufficient.
  ([#153]) ([**@marcelwa**])
- 🐛 Fix regex in the FQCA reader. ([#88]) ([**@marcelwa**])
- 🐛 Preserve PI and PO counts when clearing tiles with `clear_tile`. ([#104])
  ([**@marcelwa**])
- 🐛 Fix duplicate crossing cells in the iNML ToPoliNano library. ([#110])
  ([**@marcelwa**])
- 🐛 Fix several I/O issues in the CLI. ([#111]) ([**@marcelwa**])
- 🐛 Fix excess template parameter in the `restore_names` utility function. ([#162])
  ([**@simon1hofmann**], [**@marcelwa**])
- 🐛 Fix errors with the CMake build system if IPO was enabled through multiple sources.
  ([#157]) ([**@lsschmid**])
- 🐛 Fix linker errors and CMake name collisions. ([#154]) ([**@marcelwa**])
- 🐛 Fix warnings detected by CodeQL. ([#151]) ([**@marcelwa**])

### Removed

- 🔥 Remove the LGTM badge after the service shut down. ([`47122c295`]) ([**@marcelwa**])

## [0.4.0] - 2022-01-27

_See the [upgrade guide](UPGRADING.md#040) for migration steps._

_Fiction is about stuff that's screwed up._ --- Nancy Kress

### Added

#### Technology

- ✨ Support the Silicon Dangling Bond (SiDB) technology with
  [SiQAD](https://github.com/siqad/siqad) tool support. Many thanks to Samuel Sze Hang Ng
  for the collaboration! ([#10]) ([**@marcelwa**])
- ✨ Support 3D QCA layouts with [QCA-STACK](https://github.com/wlambooy/QCA-STACK) tool
  support. Many thanks to Willem Lambooy for the collaboration! ([#10]) ([**@marcelwa**])

#### Data types

- ✨ Add a coordinate type `cube::coord_t` representing signed cube coordinates. ([#10])
  ([**@marcelwa**])
- ✨ Add a layout type `hexagonal_layout` representing a grid of hexagonal tiles. ([#10])
  ([**@marcelwa**])
- ✨ Add a layout type `shifted_cartesian_layout` replacing the `offset` parameter of
  legacy `fcn_layout`. ([#10]) ([**@marcelwa**])
- ✨ Add a layout type `synchronization_element_layout` replacing the `clock_latch` member
  of legacy `fcn_layout`. ([#10]) ([**@marcelwa**])
- ✨ Add layout types `cartesian_layout`, `tile_based_layout`, `gate_level_layout`, and
  `cell_level_layout` replacing various aspects of legacy `fcn_layout`, `fcn_gate_layout`,
  and `fcn_cell_layout` types. ([#10]) ([**@marcelwa**])
- ✨ Allow layouts to be layered, for example with
  `clocked_layout<cartesian_layout<offset::ucoord_t>>` for clocked Cartesian layouts with
  offset coordinates. ([#10]) ([**@marcelwa**])
- ✨ Support arbitrary `mockturtle` logic networks as layout specifications. ([#10])
  ([**@marcelwa**])
- ✨ Add a logic network type `technology_network` replacing legacy `logic_network` type.
  ([#10]) ([**@marcelwa**])
- ✨ Extract network traversal and edge coloring from `ortho` into composable
  `reverse_topo_view` and `out_of_place_edge_color_view` types. ([#10]) ([**@marcelwa**])

#### Traits

- ✨ Add a trait system that can identify the appropriateness of a data type for the usage
  as parameter to an algorithm at compile time. ([#10]) ([**@marcelwa**])
- ✨ Provide compile-time checks for members and functions with traits such as
  `is_clocked_layout` and `has_foreach_tile`. ([#10]) ([**@marcelwa**])
- ✨ Provide predefined CLI types in `types.hpp`. ([#10]) ([**@marcelwa**])

#### Algorithms

- ✨ Add `convert_network` as an extension of `mockturtle::cleanup_dangling` to convert
  between extended logic network types. ([#10]) ([**@marcelwa**])
- ✨ Add `apply_gate_library` to provide an interface that generates any cell-level layout
  type from any gate-level layout type via the application of any gate library type.
  ([#10]) ([**@marcelwa**])

#### Clocking schemes

- ✨ Add the Columnar clocking scheme. ([#10]) ([**@marcelwa**])
- ✨ Add the row-based clocking scheme. ([#10]) ([**@marcelwa**])
- ✨ Add the ESP clocking scheme. ([#10]) ([**@marcelwa**])

#### Visualization

- ✨ Add a custom `write_dot_layout` function that creates Graphviz DOT files from
  gate-level layouts together with custom DOT drawers for various layout types. ([#10])
  ([**@marcelwa**])
- ✨ Add a custom `technology_dot_drawer` as an extension to `mockturtle::gate_dot_drawer`
  that supports more gate types. ([#10]) ([**@marcelwa**])

#### CLI

- ✨ Add the `map` command for
  [technology mapping](https://mockturtle.readthedocs.io/en/latest/algorithms/mapper.html)
  of logic networks using a given set of gate functions. Many thanks to Alessandro Tempia
  Calvino for his support! ([#10]) ([**@marcelwa**])
- ✨ Add the `sqd` command to write SiDB layouts to [SiQAD](https://github.com/siqad/siqad)
  files. ([#10]) ([**@marcelwa**])
- ✨ Add the `qll` command to write iNML layouts to
  [ToPoliNano & MagCAD](https://topolinano.polito.it/) files (complements the existing
  `qcc` command). ([#10]) ([**@marcelwa**])
- ✨ Add the `fqca` command to write QCA layouts to
  [QCA-STACK](https://github.com/wlambooy/QCA-STACK) files. ([#10]) ([**@marcelwa**])
- ✨ Add the `blif` command to write logic networks to BLIF files. ([#10])
  ([**@marcelwa**])
- ✨ Add the `--hex` option to `exact` and `ortho` instructing the algorithms to create a
  hexagonal layout instead of a Cartesian one. The option expects a hexagonal orientation
  that has to be one of the following `odd_row`, `even_row`, `odd_column`, or
  `even_column`. ([#10]) ([**@marcelwa**])

#### Utility

- ✨ Add utility functions for networks, layouts, placement, names, arrays, ranges, and
  hashing to the `utils` folder. ([#10]) ([**@marcelwa**])

#### Build and documentation

- 📝 Add a build option to disable the CLI. ([#10]) ([**@marcelwa**])
- 📝 Add a build option to enable tests. ([#10]) ([**@marcelwa**])
- 📝 Add a build option to enable experiments. ([#10]) ([**@marcelwa**])
- 📝 Add code coverage CI via [Codecov](https://app.codecov.io/gh/cda-tum/fiction). ([#10])
  ([**@marcelwa**])
- 📝 Add online documentation via [Read the Docs](https://fiction.readthedocs.io/). ([#10])
  ([**@marcelwa**])
- 📝 Add code quality analysis with LGTM. Many thanks to Stefan Hillmich for his support!
  ([#10]) ([**@marcelwa**])

### Changed

#### Architecture

- ♻️ Rework _fiction_ into a header-only template library, a CLI built on it, and a
  framework for prototyping experiments as standalone binaries. ([#10]) ([**@marcelwa**])
- ♻️ Rework the CMake build system to be simpler to use, yet more capable. ([#10])
  ([**@marcelwa**])
- ♻️ Template algorithms and data structures and use traits to accept any type that
  implements the required operations. ([#10]) ([**@marcelwa**])

#### CLI

- ♻️ Parse BLIF and FQCA files with `read`. ([#10]) ([**@marcelwa**])
- ♻️ Select the network type created by `read` with flags such as `--aig`, `--mig`, and
  `--xag`. ([#10]) ([**@marcelwa**])
- ♻️ Extend `gates` to more gate types, including the three-input gates from
  [Marakkalage et al.](https://doi.org/10.1109/TCAD.2020.3032625). ([#10])
  ([**@marcelwa**])
- ♻️ Rename `exact --clock_latches/-l` to `exact --sync_elems/-e`. ([#10])
  ([**@marcelwa**])
- ♻️ Add `exact --topolinano` to enforce ToPoliNano requirements for iNML layouts. ([#10])
  ([**@marcelwa**])
- ♻️ Rename the `ToPoliNano` clocking scheme to `Columnar`. ([#10]) ([**@marcelwa**])

#### Continuous Integration

- 👷 Move from Travis CI to GitHub Actions with CI builds and testing under Ubuntu, macOS,
  and Windows. ([#10]) ([**@marcelwa**])

#### Build & Documentation

- ♻️ Make Z3 optional and enable automatic detection with `-DFICTION_Z3=ON`. Omit
  dependent algorithms when Z3 is unavailable. ([#10]) ([**@marcelwa**])
- ♻️ Trim README in favor of Read the Docs. ([#10]) ([**@marcelwa**])

### Fixed

- 🐛 Fix compilation issues under Windows. ([#10]) ([**@marcelwa**])
- 🐛 Fix a segmentation fault when using `ortho` under rare circumstances. ([#10])
  ([**@marcelwa**])

### Removed

#### Third-party dependencies

- 🔥 Remove Boost. ([#10]) ([**@marcelwa**])
- 🔥 Remove the requirement to install Z3. ([#10]) ([**@marcelwa**])
- 🔥 Remove cppitertools. ([#10]) ([**@marcelwa**])

#### Data types

- 🔥 Replace `fcn_gate_layout` type checks with the `is_gate_level_layout` trait. ([#10])
  ([**@marcelwa**])
- 🔥 Replace `fcn_cell_layout` type checks with the `is_cell_level_layout` trait. ([#10])
  ([**@marcelwa**])
- 🔥 Replace `logic_network` type checks with the `mockturtle::is_network_type` trait.
  ([#10]) ([**@marcelwa**])

#### CLI

- 🔥 Remove `ortho -b` flag because routing border I/Os is the default behavior now.
  ([#10]) ([**@marcelwa**])

## [0.3.2] - 2021-01-06

_See the [upgrade guide](UPGRADING.md#032) for migration steps._

_Sometimes fiction is more easily understood than true events._ --- Young-ha Kim

### Added

- ✨ Add the `onepass` command for a combined SAT-based logic synthesis and physical design
  using [Mugen](https://github.com/whaaswijk/mugen). Thanks to Winston Haaswijk for
  cooperating with us on this project! ([#9]) ([**@marcelwa**])
- ✨ Add SVG output for irregularly clocked, cell-based `fcn_cell_layout` objects (thanks
  to Sophia Kuhn!). ([#9]) ([**@marcelwa**])
- ✨ Add `csv_writer` for conveniently formatting experiments' results. ([#9])
  ([**@marcelwa**])
- ✨ Add `tt_reader` for reading truth tables from a
  [file format used by Alan Mishchenko](https://people.eecs.berkeley.edu/~alanmi/temp5/).
  ([#9]) ([**@marcelwa**])

### Changed

- ♻️ Rename `exact --asynchronous/-a` to `exact --async/-a` and
  `exact --asynchronous_max/-A` to `exact --async_max`. ([#9]) ([**@marcelwa**])
- ♻️ Extract Verilog and AIGER handling into a reusable `network_reader` class for custom
  experiments. ([#9]) ([**@marcelwa**])

### Fixed

- 🐛 Fix `Docker` build that broke down due to updates to `mockturtle` and `bill`. ([#9])
  ([**@marcelwa**])

## [0.3.1] - 2020-06-04

_See the [upgrade guide](UPGRADING.md#031) for migration steps._

_There is no doubt fiction makes a better job of the truth._ --- Doris Lessing

### Added

- ✨ Add the `equiv` command for logical and delay equivalence checking of
  `fcn_gate_layout`s against a specification. ([#7]) ([**@marcelwa**])
- ✨ Add the `energy` command to print and log energy dissipation of current
  `fcn_gate_layout` based on a physical model for the QCA-ONE library. ([#7])
  ([**@marcelwa**])
- ✨ Add the `area` command to print and log area usage in nm². ([#7]) ([**@marcelwa**])
- ✨ Add the `-a` parameter and `-A` flag for asynchronous parallelism in `exact`. ([#7])
  ([**@marcelwa**])
- ✨ Add the `--minimize_wires/-w` flag for `exact` to compute the minimum amount of wire
  segments needed. ([#7]) ([**@marcelwa**])
- ✨ Add the `-s` flag for `show -n` for less detailed visualization of `logic_network`
  objects. ([#7]) ([**@marcelwa**])
- ✨ Add `Dockerfile` and instructions for how to create an image using
  [Docker](https://www.docker.com/) (thanks to Mario Kneidinger!). ([#5]) ([**@mKay00**])
- ✨ Add a CMake option to toggle animated progress bars on command line. ([#7])
  ([**@marcelwa**])

### Changed

- ♻️ Rework `exact` to use incremental SMT solving without push/pop operations (thanks to
  Alan Mishchenko for the inspiration!). ([#7]) ([**@marcelwa**])
- ♻️ Rename `exact --artificial_latches/-a` to `exact --clock_latches/-l`. ([#7])
  ([**@marcelwa**])
- ♻️ Rename `exact -m` to `exact -c`. ([#7]) ([**@marcelwa**])
- ♻️ Resolve clocking scheme names to common variants by default, such as `2DDWave4` for
  `2DDWave`. ([#7]) ([**@marcelwa**])
- ♻️ Move energy dissipation logging from `ps -g` to `energy`. ([#7]) ([**@marcelwa**])
- ♻️ Move `cell` to the `Technology` command class. ([#7]) ([**@marcelwa**])
- ♻️ Increase font size of clock numbers in SVG files by 2pt for better readability.
  ([#7]) ([**@marcelwa**])
- ♻️ Change constructor parameter types for core data structures (network and layouts).
  ([#7]) ([**@marcelwa**])
- ♻️ Change `std::size_t` to fixed-size data types in lots of places. ([#7])
  ([**@marcelwa**])
- ♻️ Use library caching for _Travis_ builds to speed up build time. ([#6])
  ([**@marcelwa**])
- ⬆️ Move to the latest releases of all libraries. ([#7]) ([**@marcelwa**])

### Fixed

- 🐛 Fix Python detection in CMake under different versions. ([`bc3116e1b`])
  ([**@marcelwa**])
- 🐛 Fix runtime logging in `exact`. ([#7]) ([**@marcelwa**])
- 🐛 Fix performance issues in `ortho`. ([#7]) ([**@marcelwa**])
- 🐛 Fix segmentation faults in `ortho` on large networks compiled with GCC. ([#7])
  ([**@marcelwa**])
- 🐛 Preserve bent wire connections in `ortho -b`. ([#7]) ([**@marcelwa**])
- 🐛 Correct index-to-coordinate mapping in `fcn_layout::random_face` (thanks to Till
  Schlechtweg!). ([#7]) ([**@marcelwa**])
- 🐛 Deep-copy each `logic_network` for physical design to protect it from external
  changes. ([#7]) ([**@marcelwa**])
- 🐛 Map gates and wires without assigned directions to standard QCA-ONE rotations. ([#7])
  ([**@marcelwa**])
- 🐛 Fix rotation issues with border gate-pin I/Os using QCA-ONE library. ([#7])
  ([**@marcelwa**])
- 🐛 Print three-output fan-outs correctly with `print -g`. ([#7]) ([**@marcelwa**])
- 🐛 Check `is_open` on output streams in writers (thanks to DeepCode!). ([#7])
  ([**@marcelwa**])
- 🐛 Fix several compiler issues under macOS and Windows (thanks to Umberto Garlando and
  Fabrizio Riente for pointing them out!). ([#7]) ([**@marcelwa**])
- 🐛 Fix Z3 build script error under Unix with CMake version \<= 3.12.0. ([#7])
  ([**@marcelwa**])
- 🐛 Fix Z3 linking on macOS (thanks to Daniel Staack!). ([#7]) ([**@marcelwa**])
- 🐛 Handle surnames and arXiv prefixes correctly in BibTeX citations. ([#7])
  ([**@marcelwa**])

### Removed

- 🔥 Remove `exact --limit_crossings/-c` and `exact --limit_wires/-w` as they have been
  replaced by respective optimization flags. ([#7]) ([**@marcelwa**])
- 🔥 Remove legends in `print -g/-c`. ([#7]) ([**@marcelwa**])

## [0.3.0] - 2019-11-22

_See the [upgrade guide](UPGRADING.md#030) for migration steps._

_Sometimes, fiction was so powerful that it even had reverberations in the real world._ --- Delphine de Vigan

### Added

- ✨ Support iNML technology using [ToPoliNano](https://topolinano.polito.it/)'s gate
  library and clocking scheme. Thanks to Umberto Garlando for cooperating with us on this
  project! ([`a6206a7b5`]) ([**@marcelwa**])
- ✨ Support vertically shifted `fcn_layout`s to emulate column-based clocking schemes.
  ([`a6206a7b5`]) ([**@marcelwa**])
- ✨ Enhance `logic_network` by incorporating
  [mockturtle](https://github.com/lsils/mockturtle) for logic representation.
  ([`a6206a7b5`]) ([**@marcelwa**])
- ✨ Add a truth table store (mnemonic `-t`) and command `tt`. Thanks to Mathias Soeken for
  granting permission to use code from [CirKit](https://github.com/msoeken/cirkit)!
  ([`a6206a7b5`]) ([**@marcelwa**])
- ✨ Add the `simulate` command to compute truth tables for `logic_network` and
  `fcn_gate_layout` objects. Thanks to Mathias Soeken for granting permission to use code
  from [CirKit](https://github.com/msoeken/cirkit)! ([`a6206a7b5`]) ([**@marcelwa**])
- ✨ Add the `akers` command to perform Akers' Majority synthesis to generate a
  `logic_network` from a `truth_table`. ([`a6206a7b5`]) ([**@marcelwa**])
- ✨ Add the `random` command to generate random `logic_network` objects. ([`a6206a7b5`])
  ([**@marcelwa**])
- ✨ Add the `check` command to verify structural integrity of designed `fcn_gate_layout`
  objects. ([`a6206a7b5`]) ([**@marcelwa**])
- ✨ Add the `gates` command to list gate counts for each vertex type in the current
  `logic_network`. ([`a6206a7b5`]) ([**@marcelwa**])
- ✨ Add the `fanouts` command to substitute high-degree inputs into fan-out vertices in
  `logic_network`s using a given strategy. ([`a6206a7b5`]) ([**@marcelwa**])
- ✨ Add the `balance` command to subdivide `logic_network` edges to equalize path lengths
  by inserting auxiliary wire vertices. ([`a6206a7b5`]) ([**@marcelwa**])
- ✨ Add the `qcc` command to write `iNML` `cell_layout`s to component files readable by
  [ToPoliNano and MagCAD](https://topolinano.polito.it/). ([`a6206a7b5`])
  ([**@marcelwa**])
- ✨ Allow users to enforce straight inverter gates in `exact` with flag `-n`.
  ([`a6206a7b5`]) ([**@marcelwa**])
- ✨ Allow users to minimize the number of used crossing tiles in `exact` with flag `-m`.
  ([`a6206a7b5`]) ([**@marcelwa**])
- ✨ Allow users to parse AIGER (`*.aig`) files using `read`. ([`a6206a7b5`])
  ([**@marcelwa**])
- ✨ Add the `-b` parameter for `ortho`. ([`a6206a7b5`]) ([**@marcelwa**])
- ✨ Add progress bars for `exact` and `ortho`. ([`a6206a7b5`]) ([**@marcelwa**])
- ✨ Add `show -n` to display `logic_network` objects. ([`a6206a7b5`]) ([**@marcelwa**])
- ✨ Add several convenience functions in the core data structures for easier access.
  ([`a6206a7b5`]) ([**@marcelwa**])

### Changed

- ♻️ Move to C++17. ([`a6206a7b5`]) ([**@marcelwa**])
- ♻️ Move to version 1.0 of [cppitertools](https://github.com/ryanhaining/cppitertools).
  ([`a6206a7b5`]) ([**@marcelwa**])
- ♻️ Include latest updates for [alice](https://github.com/msoeken/alice). ([`a6206a7b5`])
  ([**@marcelwa**])
- ♻️ Switch `logic_network`'s CLI mnemonic to `-n` as it is no longer reserved by `alice`.
  ([`a6206a7b5`]) ([**@marcelwa**])
- ♻️ Rename PI and PO count accessors to `num_pis` and `num_pos`. ([`a6206a7b5`])
  ([**@marcelwa**])
- ♻️ Move automatic fan-out substitution from `read` to `exact` and `ortho` when `fanouts`
  has not run. ([`a6206a7b5`]) ([**@marcelwa**])
- ♻️ Rename `exact --path_discrepancy/-p` to `exact --desynchronize/-d` to clarify its
  purpose. ([`a6206a7b5`]) ([**@marcelwa**])
- ♻️ Specify `exact --timeout/-t` in seconds instead of milliseconds. ([`a6206a7b5`])
  ([**@marcelwa**])
- ♻️ Give `exact --fixed_size/-f` its own argument independent of `--upper_bound`.
  ([`a6206a7b5`]) ([**@marcelwa**])
- ♻️ Rename `version.h` to `version_info.h`. ([`a6206a7b5`]) ([**@marcelwa**])
- ♻️ Rename _Placement & Routing_ to _Physical Design_ where appropriate to match the
  documentation. ([`a6206a7b5`]) ([**@marcelwa**])

### Fixed

- 🐛 Fix segfault when using `ortho -i` with certain compilers in release mode.
  ([`a6206a7b5`]) ([**@marcelwa**])
- 🐛 Fix missing input ports for 3-output fan-out gates in QCA-ONE library. ([`a6206a7b5`])
  ([**@marcelwa**])
- 🐛 Fix wire vertices not handled properly by QCA-ONE library. ([`a6206a7b5`])
  ([**@marcelwa**])
- 🐛 Fix wrong clocking look-up for `BANCS` clocking in `fcn_cell_layout`. ([`a6206a7b5`])
  ([**@marcelwa**])
- 🐛 Fix tile directions when assigning and dissociating multiple edges. ([`a6206a7b5`])
  ([**@marcelwa**])
- 🐛 Fix `fcn_layout::random_face`'s index to coordinate mapping (thanks to Till
  Schlechtweg!). ([`a6206a7b5`]) ([**@marcelwa**])
- 🐛 Fix format issues with benchmark files. ([`a6206a7b5`]) ([**@marcelwa**])
- 🐛 Fix constant outputs of some benchmark files. ([`a6206a7b5`]) ([**@marcelwa**])
- ⚡ Improve performance in core data structures and algorithms. ([`a6206a7b5`])
  ([**@marcelwa**])

### Removed

- 🔥 Remove submodule `lorina` as it is included in `mockturtle`. ([`a6206a7b5`])
  ([**@marcelwa**])
- 🔥 Remove `verilog_parser.h` as `mockturtle` comes with its own one. ([`a6206a7b5`])
  ([**@marcelwa**])
- 🔥 Remove `print -n` as it is replaced by `show -n`. ([`a6206a7b5`]) ([**@marcelwa**])
- 🔥 Replace `operation::BUF` with `operation::W`. ([`a6206a7b5`]) ([**@marcelwa**])
- 🔥 Remove `operation::CONST0`, `operation::CONST1`, and `operation::XOR`. ([`a6206a7b5`])
  ([**@marcelwa**])
- 🔥 Remove the unused, slow `operator[x][y][z]` for `fcn_layout`. Access faces, tiles, and
  cells directly with `{x,y,z}`. ([`a6206a7b5`]) ([**@marcelwa**])

## [0.2.1] - 2019-05-02

_See the [upgrade guide](UPGRADING.md#021) for migration steps._

_Fiction is art and art is the triumph over chaos._ --- John Cheever

### Added

- ✨ Support BANCS clocking and integration in `exact`. ([`23c78c2f9`]) ([**@marcelwa**])
- ✨ Add name strings for `fcn_clocking_scheme` objects and corresponding name-based
  look-up. ([`23c78c2f9`]) ([**@marcelwa**])
- ✨ Add version and build information accessible within the code by including
  `util/version.h`. ([`23c78c2f9`]) ([**@marcelwa**])
- ✨ Add the `-i` parameter for command `ortho`. ([`23c78c2f9`]) ([**@marcelwa**])
- ✨ Add `shortcuts.fs` with predefined flows. ([`23c78c2f9`]) ([**@marcelwa**])
- ✨ Add `benchmarks/MAJ/` folder with some TOY benchmarks using MAJ gates. ([`23c78c2f9`])
  ([**@marcelwa**])

### Changed

- ♻️ Require a case-insensitive clocking name with `exact -s`, for example `exact -s use`.
  ([`23c78c2f9`]) ([**@marcelwa**])
- ♻️ Rename `incoming_information_flow_tiles` and `outgoing_information_flow_tiles` to
  `incoming_data_flow` and `outgoing_data_flow` and support multiple wires.
  ([`23c78c2f9`]) ([**@marcelwa**])
- ♻️ Rename diagonal clocking schemes to `2DDWAVE3` and `2DDWAVE4` and credit their
  authors. ([`23c78c2f9`]) ([**@marcelwa**])
- ♻️ Provide more detailed error messages. ([`23c78c2f9`]) ([**@marcelwa**])

### Fixed

- 🐛 Fix TP calculation for layouts without designated I/O pins (thanks to Mario
  Kneidinger!). ([#1]) ([**@mKay00**])
- 🐛 Fix I/O port orientation of PI/PO gates using QCA-ONE library. ([`23c78c2f9`])
  ([**@marcelwa**])
- 🐛 Fix usage of non-PI/PO MAJ gates in QCA-ONE library. ([`23c78c2f9`]) ([**@marcelwa**])
- 🐛 Fix visualization of clock latches in `show -c` (thanks to Sophia Kuhn!).
  ([`23c78c2f9`]) ([**@marcelwa**])
- 🐛 Fix multi direction assignment to wires and gates in `exact` leading to physically
  impossible layouts. ([`23c78c2f9`]) ([**@marcelwa**])
- 🐛 Work around Boost Graph Library ticket 11735 in `fcn_gate_layout::shrink_to_fit` by
  setting the minimum size to two in each dimension. ([`23c78c2f9`]) ([**@marcelwa**])
- 🐛 Allow `exact` parameters to be changed after their first assignment. ([`23c78c2f9`])
  ([**@marcelwa**])

### Removed

- 🔥 Remove the `-n` parameter for `exact`. ([`23c78c2f9`]) ([**@marcelwa**])

## [0.2.0] - 2019-03-21

_See the [upgrade guide](UPGRADING.md#020) for migration steps._

_Fiction reveals the truth that reality obscures._ --- Jessamyn West

### Added

- ✨ Export `fcn_cell_layout` objects as SVG using `show -c`. See README for more
  information. ([`e92c13565`]) ([**@marcelwa**])
- ✨ Display and log critical path and throughput for `fcn_gate_layout` objects with
  `ps -g`. ([`e92c13565`]) ([**@marcelwa**])
- ✨ Support RES clocking and integration in `exact`. ([`e92c13565`]) ([**@marcelwa**])
- ✨ Add TOY benchmarks in respective folder. ([`e92c13565`]) ([**@marcelwa**])
- ✨ Add command `clear` to remove all elements from stores (as a shorthand for
  `store --clear ...`). ([`e92c13565`]) ([**@marcelwa**])
- ✨ Explain how to build _fiction_ for WSL. ([`e92c13565`]) ([**@marcelwa**])
- ✨ Add functions to distinguish different `logic_network` types like AIGs/MIGs/...
  ([`e92c13565`]) ([**@marcelwa**])
- ✨ Add the `-n` parameter for command `ortho`. ([`e92c13565`]) ([**@marcelwa**])

### Changed

- ♻️ Revise folder structure due to the increasing amount of source files. ([`e92c13565`])
  ([**@marcelwa**])
- ♻️ Rename `read_verilog` to `read` and support directories. ([`e92c13565`])
  ([**@marcelwa**])
- ♻️ Rename `gate_to_cell` to `cell`. ([`e92c13565`]) ([**@marcelwa**])
- ♻️ Rename `write_qca` to `qca` and handle file names automatically when needed.
  ([`e92c13565`]) ([**@marcelwa**])
- ♻️ Make `-u` optional for `exact`. ([`e92c13565`]) ([**@marcelwa**])
- ♻️ Expand the output of `print -w`. ([`e92c13565`]) ([**@marcelwa**])
- ♻️ Include latest bugfixes for [alice](https://github.com/msoeken/alice).
  ([`e92c13565`]) ([**@marcelwa**])
- ♻️ Include latest update for [lorina](https://github.com/hriener/lorina).
  ([`e92c13565`]) ([**@marcelwa**])

### Fixed

- 🐛 Correct the undersized starting layout for `exact -i`. ([`e92c13565`])
  ([**@marcelwa**])
- 🐛 Fix several code and comment inconsistencies. ([`e92c13565`]) ([**@marcelwa**])

### Removed

- 🔥 Remove ITC99 benchmark files. ([`e92c13565`]) ([**@marcelwa**])

## [0.1.1] - 2018-12-29

_Literature is a luxury; fiction is a necessity._ --- G. K. Chesterton

### Added

- ✨ Add a technology-specific energy model for `fcn_gate_layout` with initial support for
  QCA. ([`14016a9c3`]) ([**@marcelwa**])
- ✨ Support `print -c` to write a textual representation of `fcn_cell_layout` objects.
  ([`14016a9c3`]) ([**@marcelwa**])
- ✨ Add information on nested _fiction_ scripts and documentation generation in README.
  ([`14016a9c3`]) ([**@marcelwa**])
- ✨ Add _linguist_ flags in `.gitattributes` to prevent benchmark files from being viewed
  as source code. ([`14016a9c3`]) ([**@marcelwa**])

### Changed

- ♻️ Move to version 0.4 of [alice](https://github.com/msoeken/alice). ([`14016a9c3`])
  ([**@marcelwa**])
- ♻️ Move to version 4.8.4 of [Z3](https://github.com/Z3Prover/z3). ([`14016a9c3`])
  ([**@marcelwa**])
- ♻️ Add name strings to `fcn_gate_library` objects. ([`14016a9c3`]) ([**@marcelwa**])
- ♻️ Display incorrect direction assignments with bidirectional arrows in `print -g`.
  ([`14016a9c3`]) ([**@marcelwa**])
- ♻️ Use Release as the default build mode. ([`14016a9c3`]) ([**@marcelwa**])

### Fixed

- 🐛 Fix the copy and move constructors of `logic_network`. ([`14016a9c3`])
  ([**@marcelwa**])
- 🐛 Handle empty layouts correctly when computing `bounding_box` sizes for
  `fcn_gate_layout`. ([`14016a9c3`]) ([**@marcelwa**])
- 🐛 Fix several minor and rare bugs, code inconsistencies, and performance issues.
  ([`14016a9c3`]) ([**@marcelwa**])

## [0.1.0] - 2018-10-29

Let there be a _fiction_.

This is the initial release. See the [README](https://github.com/cda-tum/fiction/blob/v0.1/README.md) for a feature overview.

<!-- Version links -->

[Unreleased]: https://github.com/cda-tum/fiction/compare/v0.9.0...main
[0.9.0]: https://github.com/cda-tum/fiction/releases/tag/v0.9.0
[0.8.0]: https://github.com/cda-tum/fiction/releases/tag/v0.8.0
[0.7.0]: https://github.com/cda-tum/fiction/releases/tag/v0.7.0
[0.6.12]: https://github.com/cda-tum/fiction/releases/tag/v0.6.12
[0.6.11]: https://github.com/cda-tum/fiction/releases/tag/v0.6.11
[0.6.10]: https://github.com/cda-tum/fiction/releases/tag/v0.6.10
[0.6.9]: https://github.com/cda-tum/fiction/releases/tag/v0.6.9
[0.6.8]: https://github.com/cda-tum/fiction/releases/tag/v0.6.8
[0.6.7]: https://github.com/cda-tum/fiction/releases/tag/v0.6.7
[0.6.6]: https://github.com/cda-tum/fiction/releases/tag/v0.6.6
[0.6.5]: https://github.com/cda-tum/fiction/releases/tag/v0.6.5
[0.6.4]: https://github.com/cda-tum/fiction/releases/tag/v0.6.4
[0.6.3]: https://github.com/cda-tum/fiction/releases/tag/v0.6.3
[0.6.2]: https://github.com/cda-tum/fiction/releases/tag/v0.6.2
[0.6.1]: https://github.com/cda-tum/fiction/releases/tag/v0.6.1
[0.6.0]: https://github.com/cda-tum/fiction/releases/tag/v0.6.0
[0.5.0]: https://github.com/cda-tum/fiction/releases/tag/v0.5.0
[0.4.0]: https://github.com/cda-tum/fiction/releases/tag/v0.4.0
[0.3.2]: https://github.com/cda-tum/fiction/releases/tag/v0.3.2
[0.3.1]: https://github.com/cda-tum/fiction/releases/tag/v0.3.1
[0.3.0]: https://github.com/cda-tum/fiction/releases/tag/v0.3.0
[0.2.1]: https://github.com/cda-tum/fiction/releases/tag/v0.2.1
[0.2.0]: https://github.com/cda-tum/fiction/releases/tag/v0.2.0
[0.1.1]: https://github.com/cda-tum/fiction/releases/tag/v0.1.1
[0.1.0]: https://github.com/cda-tum/fiction/releases/tag/v0.1

<!-- PR links -->

[#1]: https://github.com/cda-tum/fiction/pull/1
[#5]: https://github.com/cda-tum/fiction/pull/5
[#6]: https://github.com/cda-tum/fiction/pull/6
[#7]: https://github.com/cda-tum/fiction/pull/7
[#9]: https://github.com/cda-tum/fiction/pull/9
[#10]: https://github.com/cda-tum/fiction/pull/10
[#31]: https://github.com/cda-tum/fiction/pull/31
[#32]: https://github.com/cda-tum/fiction/pull/32
[#34]: https://github.com/cda-tum/fiction/pull/34
[#36]: https://github.com/cda-tum/fiction/pull/36
[#37]: https://github.com/cda-tum/fiction/pull/37
[#42]: https://github.com/cda-tum/fiction/pull/42
[#44]: https://github.com/cda-tum/fiction/pull/44
[#45]: https://github.com/cda-tum/fiction/pull/45
[#49]: https://github.com/cda-tum/fiction/pull/49
[#51]: https://github.com/cda-tum/fiction/pull/51
[#53]: https://github.com/cda-tum/fiction/pull/53
[#55]: https://github.com/cda-tum/fiction/pull/55
[#57]: https://github.com/cda-tum/fiction/pull/57
[#58]: https://github.com/cda-tum/fiction/pull/58
[#60]: https://github.com/cda-tum/fiction/pull/60
[#63]: https://github.com/cda-tum/fiction/pull/63
[#64]: https://github.com/cda-tum/fiction/pull/64
[#66]: https://github.com/cda-tum/fiction/pull/66
[#73]: https://github.com/cda-tum/fiction/pull/73
[#75]: https://github.com/cda-tum/fiction/pull/75
[#76]: https://github.com/cda-tum/fiction/pull/76
[#77]: https://github.com/cda-tum/fiction/pull/77
[#82]: https://github.com/cda-tum/fiction/pull/82
[#83]: https://github.com/cda-tum/fiction/pull/83
[#86]: https://github.com/cda-tum/fiction/pull/86
[#87]: https://github.com/cda-tum/fiction/pull/87
[#88]: https://github.com/cda-tum/fiction/pull/88
[#102]: https://github.com/cda-tum/fiction/pull/102
[#103]: https://github.com/cda-tum/fiction/pull/103
[#104]: https://github.com/cda-tum/fiction/pull/104
[#105]: https://github.com/cda-tum/fiction/pull/105
[#110]: https://github.com/cda-tum/fiction/pull/110
[#111]: https://github.com/cda-tum/fiction/pull/111
[#118]: https://github.com/cda-tum/fiction/pull/118
[#119]: https://github.com/cda-tum/fiction/pull/119
[#120]: https://github.com/cda-tum/fiction/pull/120
[#132]: https://github.com/cda-tum/fiction/pull/132
[#133]: https://github.com/cda-tum/fiction/pull/133
[#139]: https://github.com/cda-tum/fiction/pull/139
[#148]: https://github.com/cda-tum/fiction/pull/148
[#151]: https://github.com/cda-tum/fiction/pull/151
[#153]: https://github.com/cda-tum/fiction/pull/153
[#154]: https://github.com/cda-tum/fiction/pull/154
[#157]: https://github.com/cda-tum/fiction/pull/157
[#162]: https://github.com/cda-tum/fiction/pull/162
[#166]: https://github.com/cda-tum/fiction/pull/166
[#167]: https://github.com/cda-tum/fiction/pull/167
[#176]: https://github.com/cda-tum/fiction/pull/176
[#177]: https://github.com/cda-tum/fiction/pull/177
[#188]: https://github.com/cda-tum/fiction/pull/188
[#189]: https://github.com/cda-tum/fiction/pull/189
[#197]: https://github.com/cda-tum/fiction/pull/197
[#198]: https://github.com/cda-tum/fiction/pull/198
[#200]: https://github.com/cda-tum/fiction/pull/200
[#203]: https://github.com/cda-tum/fiction/pull/203
[#210]: https://github.com/cda-tum/fiction/pull/210
[#212]: https://github.com/cda-tum/fiction/pull/212
[#215]: https://github.com/cda-tum/fiction/pull/215
[#216]: https://github.com/cda-tum/fiction/pull/216
[#217]: https://github.com/cda-tum/fiction/pull/217
[#219]: https://github.com/cda-tum/fiction/pull/219
[#221]: https://github.com/cda-tum/fiction/pull/221
[#222]: https://github.com/cda-tum/fiction/pull/222
[#223]: https://github.com/cda-tum/fiction/pull/223
[#224]: https://github.com/cda-tum/fiction/pull/224
[#225]: https://github.com/cda-tum/fiction/pull/225
[#233]: https://github.com/cda-tum/fiction/pull/233
[#240]: https://github.com/cda-tum/fiction/pull/240
[#241]: https://github.com/cda-tum/fiction/pull/241
[#248]: https://github.com/cda-tum/fiction/pull/248
[#249]: https://github.com/cda-tum/fiction/pull/249
[#250]: https://github.com/cda-tum/fiction/pull/250
[#255]: https://github.com/cda-tum/fiction/pull/255
[#256]: https://github.com/cda-tum/fiction/pull/256
[#257]: https://github.com/cda-tum/fiction/pull/257
[#260]: https://github.com/cda-tum/fiction/pull/260
[#261]: https://github.com/cda-tum/fiction/pull/261
[#262]: https://github.com/cda-tum/fiction/pull/262
[#269]: https://github.com/cda-tum/fiction/pull/269
[#270]: https://github.com/cda-tum/fiction/pull/270
[#274]: https://github.com/cda-tum/fiction/pull/274
[#275]: https://github.com/cda-tum/fiction/pull/275
[#278]: https://github.com/cda-tum/fiction/pull/278
[#279]: https://github.com/cda-tum/fiction/pull/279
[#282]: https://github.com/cda-tum/fiction/pull/282
[#283]: https://github.com/cda-tum/fiction/pull/283
[#288]: https://github.com/cda-tum/fiction/pull/288
[#289]: https://github.com/cda-tum/fiction/pull/289
[#301]: https://github.com/cda-tum/fiction/pull/301
[#302]: https://github.com/cda-tum/fiction/pull/302
[#304]: https://github.com/cda-tum/fiction/pull/304
[#306]: https://github.com/cda-tum/fiction/pull/306
[#309]: https://github.com/cda-tum/fiction/pull/309
[#316]: https://github.com/cda-tum/fiction/pull/316
[#317]: https://github.com/cda-tum/fiction/pull/317
[#318]: https://github.com/cda-tum/fiction/pull/318
[#327]: https://github.com/cda-tum/fiction/pull/327
[#329]: https://github.com/cda-tum/fiction/pull/329
[#330]: https://github.com/cda-tum/fiction/pull/330
[#336]: https://github.com/cda-tum/fiction/pull/336
[#337]: https://github.com/cda-tum/fiction/pull/337
[#338]: https://github.com/cda-tum/fiction/pull/338
[#339]: https://github.com/cda-tum/fiction/pull/339
[#341]: https://github.com/cda-tum/fiction/pull/341
[#349]: https://github.com/cda-tum/fiction/pull/349
[#354]: https://github.com/cda-tum/fiction/pull/354
[#355]: https://github.com/cda-tum/fiction/pull/355
[#358]: https://github.com/cda-tum/fiction/pull/358
[#360]: https://github.com/cda-tum/fiction/pull/360
[#364]: https://github.com/cda-tum/fiction/pull/364
[#367]: https://github.com/cda-tum/fiction/pull/367
[#370]: https://github.com/cda-tum/fiction/pull/370
[#371]: https://github.com/cda-tum/fiction/pull/371
[#372]: https://github.com/cda-tum/fiction/pull/372
[#376]: https://github.com/cda-tum/fiction/pull/376
[#380]: https://github.com/cda-tum/fiction/pull/380
[#381]: https://github.com/cda-tum/fiction/pull/381
[#389]: https://github.com/cda-tum/fiction/pull/389
[#390]: https://github.com/cda-tum/fiction/pull/390
[#394]: https://github.com/cda-tum/fiction/pull/394
[#395]: https://github.com/cda-tum/fiction/pull/395
[#396]: https://github.com/cda-tum/fiction/pull/396
[#405]: https://github.com/cda-tum/fiction/pull/405
[#410]: https://github.com/cda-tum/fiction/pull/410
[#416]: https://github.com/cda-tum/fiction/pull/416
[#418]: https://github.com/cda-tum/fiction/pull/418
[#420]: https://github.com/cda-tum/fiction/pull/420
[#421]: https://github.com/cda-tum/fiction/pull/421
[#424]: https://github.com/cda-tum/fiction/pull/424
[#426]: https://github.com/cda-tum/fiction/pull/426
[#430]: https://github.com/cda-tum/fiction/pull/430
[#431]: https://github.com/cda-tum/fiction/pull/431
[#434]: https://github.com/cda-tum/fiction/pull/434
[#435]: https://github.com/cda-tum/fiction/pull/435
[#436]: https://github.com/cda-tum/fiction/pull/436
[#441]: https://github.com/cda-tum/fiction/pull/441
[#442]: https://github.com/cda-tum/fiction/pull/442
[#451]: https://github.com/cda-tum/fiction/pull/451
[#453]: https://github.com/cda-tum/fiction/pull/453
[#456]: https://github.com/cda-tum/fiction/pull/456
[#459]: https://github.com/cda-tum/fiction/pull/459
[#461]: https://github.com/cda-tum/fiction/pull/461
[#466]: https://github.com/cda-tum/fiction/pull/466
[#472]: https://github.com/cda-tum/fiction/pull/472
[#481]: https://github.com/cda-tum/fiction/pull/481
[#482]: https://github.com/cda-tum/fiction/pull/482
[#483]: https://github.com/cda-tum/fiction/pull/483
[#493]: https://github.com/cda-tum/fiction/pull/493
[#496]: https://github.com/cda-tum/fiction/pull/496
[#499]: https://github.com/cda-tum/fiction/pull/499
[#500]: https://github.com/cda-tum/fiction/pull/500
[#504]: https://github.com/cda-tum/fiction/pull/504
[#507]: https://github.com/cda-tum/fiction/pull/507
[#510]: https://github.com/cda-tum/fiction/pull/510
[#511]: https://github.com/cda-tum/fiction/pull/511
[#512]: https://github.com/cda-tum/fiction/pull/512
[#513]: https://github.com/cda-tum/fiction/pull/513
[#514]: https://github.com/cda-tum/fiction/pull/514
[#515]: https://github.com/cda-tum/fiction/pull/515
[#519]: https://github.com/cda-tum/fiction/pull/519
[#521]: https://github.com/cda-tum/fiction/pull/521
[#522]: https://github.com/cda-tum/fiction/pull/522
[#525]: https://github.com/cda-tum/fiction/pull/525
[#529]: https://github.com/cda-tum/fiction/pull/529
[#537]: https://github.com/cda-tum/fiction/pull/537
[#538]: https://github.com/cda-tum/fiction/pull/538
[#543]: https://github.com/cda-tum/fiction/pull/543
[#546]: https://github.com/cda-tum/fiction/pull/546
[#551]: https://github.com/cda-tum/fiction/pull/551
[#553]: https://github.com/cda-tum/fiction/pull/553
[#554]: https://github.com/cda-tum/fiction/pull/554
[#555]: https://github.com/cda-tum/fiction/pull/555
[#556]: https://github.com/cda-tum/fiction/pull/556
[#557]: https://github.com/cda-tum/fiction/pull/557
[#558]: https://github.com/cda-tum/fiction/pull/558
[#559]: https://github.com/cda-tum/fiction/pull/559
[#565]: https://github.com/cda-tum/fiction/pull/565
[#566]: https://github.com/cda-tum/fiction/pull/566
[#567]: https://github.com/cda-tum/fiction/pull/567
[#570]: https://github.com/cda-tum/fiction/pull/570
[#571]: https://github.com/cda-tum/fiction/pull/571
[#572]: https://github.com/cda-tum/fiction/pull/572
[#573]: https://github.com/cda-tum/fiction/pull/573
[#574]: https://github.com/cda-tum/fiction/pull/574
[#580]: https://github.com/cda-tum/fiction/pull/580
[#581]: https://github.com/cda-tum/fiction/pull/581
[#582]: https://github.com/cda-tum/fiction/pull/582
[#585]: https://github.com/cda-tum/fiction/pull/585
[#587]: https://github.com/cda-tum/fiction/pull/587
[#590]: https://github.com/cda-tum/fiction/pull/590
[#594]: https://github.com/cda-tum/fiction/pull/594
[#595]: https://github.com/cda-tum/fiction/pull/595
[#600]: https://github.com/cda-tum/fiction/pull/600
[#601]: https://github.com/cda-tum/fiction/pull/601
[#602]: https://github.com/cda-tum/fiction/pull/602
[#603]: https://github.com/cda-tum/fiction/pull/603
[#605]: https://github.com/cda-tum/fiction/pull/605
[#608]: https://github.com/cda-tum/fiction/pull/608
[#615]: https://github.com/cda-tum/fiction/pull/615
[#624]: https://github.com/cda-tum/fiction/pull/624
[#625]: https://github.com/cda-tum/fiction/pull/625
[#629]: https://github.com/cda-tum/fiction/pull/629
[#635]: https://github.com/cda-tum/fiction/pull/635
[#640]: https://github.com/cda-tum/fiction/pull/640
[#641]: https://github.com/cda-tum/fiction/pull/641
[#643]: https://github.com/cda-tum/fiction/pull/643
[#644]: https://github.com/cda-tum/fiction/pull/644
[#646]: https://github.com/cda-tum/fiction/pull/646
[#652]: https://github.com/cda-tum/fiction/pull/652
[#653]: https://github.com/cda-tum/fiction/pull/653
[#657]: https://github.com/cda-tum/fiction/pull/657
[#673]: https://github.com/cda-tum/fiction/pull/673
[#678]: https://github.com/cda-tum/fiction/pull/678
[#679]: https://github.com/cda-tum/fiction/pull/679
[#680]: https://github.com/cda-tum/fiction/pull/680
[#684]: https://github.com/cda-tum/fiction/pull/684
[#685]: https://github.com/cda-tum/fiction/pull/685
[#686]: https://github.com/cda-tum/fiction/pull/686
[#689]: https://github.com/cda-tum/fiction/pull/689
[#692]: https://github.com/cda-tum/fiction/pull/692
[#693]: https://github.com/cda-tum/fiction/pull/693
[#700]: https://github.com/cda-tum/fiction/pull/700
[#718]: https://github.com/cda-tum/fiction/pull/718
[#721]: https://github.com/cda-tum/fiction/pull/721
[#730]: https://github.com/cda-tum/fiction/pull/730
[#731]: https://github.com/cda-tum/fiction/pull/731
[#736]: https://github.com/cda-tum/fiction/pull/736
[#738]: https://github.com/cda-tum/fiction/pull/738
[#741]: https://github.com/cda-tum/fiction/pull/741
[#743]: https://github.com/cda-tum/fiction/pull/743
[#747]: https://github.com/cda-tum/fiction/pull/747
[#748]: https://github.com/cda-tum/fiction/pull/748
[#753]: https://github.com/cda-tum/fiction/pull/753
[#754]: https://github.com/cda-tum/fiction/pull/754
[#757]: https://github.com/cda-tum/fiction/pull/757
[#760]: https://github.com/cda-tum/fiction/pull/760
[#762]: https://github.com/cda-tum/fiction/pull/762
[#763]: https://github.com/cda-tum/fiction/pull/763
[#770]: https://github.com/cda-tum/fiction/pull/770
[#776]: https://github.com/cda-tum/fiction/pull/776
[#778]: https://github.com/cda-tum/fiction/pull/778
[#784]: https://github.com/cda-tum/fiction/pull/784
[#796]: https://github.com/cda-tum/fiction/pull/796
[#817]: https://github.com/cda-tum/fiction/pull/817
[#818]: https://github.com/cda-tum/fiction/pull/818
[#819]: https://github.com/cda-tum/fiction/pull/819
[#820]: https://github.com/cda-tum/fiction/pull/820
[#826]: https://github.com/cda-tum/fiction/pull/826
[#827]: https://github.com/cda-tum/fiction/pull/827
[#828]: https://github.com/cda-tum/fiction/pull/828
[#837]: https://github.com/cda-tum/fiction/pull/837
[#839]: https://github.com/cda-tum/fiction/pull/839
[#846]: https://github.com/cda-tum/fiction/pull/846
[#847]: https://github.com/cda-tum/fiction/pull/847
[#853]: https://github.com/cda-tum/fiction/pull/853
[#854]: https://github.com/cda-tum/fiction/pull/854
[#860]: https://github.com/cda-tum/fiction/pull/860
[#861]: https://github.com/cda-tum/fiction/pull/861
[#864]: https://github.com/cda-tum/fiction/pull/864
[#865]: https://github.com/cda-tum/fiction/pull/865
[#866]: https://github.com/cda-tum/fiction/pull/866
[#867]: https://github.com/cda-tum/fiction/pull/867
[#871]: https://github.com/cda-tum/fiction/pull/871
[#890]: https://github.com/cda-tum/fiction/pull/890
[#898]: https://github.com/cda-tum/fiction/pull/898
[#903]: https://github.com/cda-tum/fiction/pull/903
[#904]: https://github.com/cda-tum/fiction/pull/904
[#926]: https://github.com/cda-tum/fiction/pull/926
[#1006]: https://github.com/cda-tum/fiction/pull/1006
[#1007]: https://github.com/cda-tum/fiction/pull/1007
[#1008]: https://github.com/cda-tum/fiction/pull/1008
[#1014]: https://github.com/cda-tum/fiction/pull/1014
[#1015]: https://github.com/cda-tum/fiction/pull/1015
[#1016]: https://github.com/cda-tum/fiction/pull/1016
[#1017]: https://github.com/cda-tum/fiction/pull/1017
[#1018]: https://github.com/cda-tum/fiction/pull/1018
[#1038]: https://github.com/cda-tum/fiction/pull/1038
[#1039]: https://github.com/cda-tum/fiction/pull/1039
[#1040]: https://github.com/cda-tum/fiction/pull/1040
[#1041]: https://github.com/cda-tum/fiction/pull/1041
[#1042]: https://github.com/cda-tum/fiction/pull/1042
[#1043]: https://github.com/cda-tum/fiction/pull/1043
[#1044]: https://github.com/cda-tum/fiction/pull/1044
[#1045]: https://github.com/cda-tum/fiction/pull/1045
[#1046]: https://github.com/cda-tum/fiction/pull/1046
[#1048]: https://github.com/cda-tum/fiction/pull/1048
[#1049]: https://github.com/cda-tum/fiction/pull/1049
[#1059]: https://github.com/cda-tum/fiction/pull/1059
[#1069]: https://github.com/cda-tum/fiction/pull/1069
[#1071]: https://github.com/cda-tum/fiction/pull/1071
[#1072]: https://github.com/cda-tum/fiction/pull/1072
[#1077]: https://github.com/cda-tum/fiction/pull/1077
[#1080]: https://github.com/cda-tum/fiction/pull/1080
[#1081]: https://github.com/cda-tum/fiction/pull/1081
[#1084]: https://github.com/cda-tum/fiction/pull/1084
[#1086]: https://github.com/cda-tum/fiction/pull/1086
[#1087]: https://github.com/cda-tum/fiction/pull/1087
[#1093]: https://github.com/cda-tum/fiction/pull/1093
[#1132]: https://github.com/cda-tum/fiction/pull/1132
[#1133]: https://github.com/cda-tum/fiction/pull/1133
[#1134]: https://github.com/cda-tum/fiction/pull/1134
[#1136]: https://github.com/cda-tum/fiction/pull/1136
[#1137]: https://github.com/cda-tum/fiction/pull/1137
[#1142]: https://github.com/cda-tum/fiction/pull/1142
[#1143]: https://github.com/cda-tum/fiction/pull/1143
[#1144]: https://github.com/cda-tum/fiction/pull/1144
[#1146]: https://github.com/cda-tum/fiction/pull/1146
[#1147]: https://github.com/cda-tum/fiction/pull/1147
[#1148]: https://github.com/cda-tum/fiction/pull/1148
[#1160]: https://github.com/cda-tum/fiction/pull/1160
[#1162]: https://github.com/cda-tum/fiction/pull/1162
[#1163]: https://github.com/cda-tum/fiction/pull/1163
[#1164]: https://github.com/cda-tum/fiction/pull/1164
[#1174]: https://github.com/cda-tum/fiction/pull/1174
[#1175]: https://github.com/cda-tum/fiction/pull/1175
[#1176]: https://github.com/cda-tum/fiction/pull/1176
[#1177]: https://github.com/cda-tum/fiction/pull/1177
[#1178]: https://github.com/cda-tum/fiction/pull/1178
[#1179]: https://github.com/cda-tum/fiction/pull/1179
[#1180]: https://github.com/cda-tum/fiction/pull/1180
[#1181]: https://github.com/cda-tum/fiction/pull/1181
[#1184]: https://github.com/cda-tum/fiction/pull/1184
[#1185]: https://github.com/cda-tum/fiction/pull/1185
[#1190]: https://github.com/cda-tum/fiction/pull/1190
[#1192]: https://github.com/cda-tum/fiction/pull/1192
[#1197]: https://github.com/cda-tum/fiction/pull/1197
[#1198]: https://github.com/cda-tum/fiction/pull/1198
[#1199]: https://github.com/cda-tum/fiction/pull/1199
[#1203]: https://github.com/cda-tum/fiction/pull/1203
[#1205]: https://github.com/cda-tum/fiction/pull/1205
[#1206]: https://github.com/cda-tum/fiction/pull/1206
[#1209]: https://github.com/cda-tum/fiction/pull/1209
[#1217]: https://github.com/cda-tum/fiction/pull/1217
[#1219]: https://github.com/cda-tum/fiction/pull/1219
[#1228]: https://github.com/cda-tum/fiction/pull/1228
[#1234]: https://github.com/cda-tum/fiction/pull/1234
[#1235]: https://github.com/cda-tum/fiction/pull/1235
[#1238]: https://github.com/cda-tum/fiction/pull/1238
[#1239]: https://github.com/cda-tum/fiction/pull/1239
[#1246]: https://github.com/cda-tum/fiction/pull/1246
[#1247]: https://github.com/cda-tum/fiction/pull/1247
[#1248]: https://github.com/cda-tum/fiction/pull/1248
[#1249]: https://github.com/cda-tum/fiction/pull/1249
[#1260]: https://github.com/cda-tum/fiction/pull/1260
[#1272]: https://github.com/cda-tum/fiction/pull/1272
[#1274]: https://github.com/cda-tum/fiction/pull/1274
[#1276]: https://github.com/cda-tum/fiction/pull/1276
[#1279]: https://github.com/cda-tum/fiction/pull/1279
[#1291]: https://github.com/cda-tum/fiction/pull/1291
[#1292]: https://github.com/cda-tum/fiction/pull/1292
[#1293]: https://github.com/cda-tum/fiction/pull/1293
[#1294]: https://github.com/cda-tum/fiction/pull/1294
[#1295]: https://github.com/cda-tum/fiction/pull/1295
[#1307]: https://github.com/cda-tum/fiction/pull/1307
[#1308]: https://github.com/cda-tum/fiction/pull/1308
[#1309]: https://github.com/cda-tum/fiction/pull/1309
[#1310]: https://github.com/cda-tum/fiction/pull/1310
[#1311]: https://github.com/cda-tum/fiction/pull/1311
[#1313]: https://github.com/cda-tum/fiction/pull/1313
[#1314]: https://github.com/cda-tum/fiction/pull/1314
[#1316]: https://github.com/cda-tum/fiction/pull/1316
[#1317]: https://github.com/cda-tum/fiction/pull/1317
[#1318]: https://github.com/cda-tum/fiction/pull/1318
[#1321]: https://github.com/cda-tum/fiction/pull/1321
[#1324]: https://github.com/cda-tum/fiction/pull/1324
[#1336]: https://github.com/cda-tum/fiction/pull/1336
[#1338]: https://github.com/cda-tum/fiction/pull/1338
[#1339]: https://github.com/cda-tum/fiction/pull/1339
[#1340]: https://github.com/cda-tum/fiction/pull/1340
[#1341]: https://github.com/cda-tum/fiction/pull/1341
[#1343]: https://github.com/cda-tum/fiction/pull/1343
[#1346]: https://github.com/cda-tum/fiction/pull/1346
[#1347]: https://github.com/cda-tum/fiction/pull/1347
[#1348]: https://github.com/cda-tum/fiction/pull/1348
[#1349]: https://github.com/cda-tum/fiction/pull/1349
[#1386]: https://github.com/cda-tum/fiction/pull/1386
[#1399]: https://github.com/cda-tum/fiction/pull/1399
[#1400]: https://github.com/cda-tum/fiction/pull/1400
[#1450]: https://github.com/cda-tum/fiction/pull/1450
[#1454]: https://github.com/cda-tum/fiction/pull/1454
[#1460]: https://github.com/cda-tum/fiction/pull/1460
[#1467]: https://github.com/cda-tum/fiction/pull/1467
[#1485]: https://github.com/cda-tum/fiction/pull/1485
[#1486]: https://github.com/cda-tum/fiction/pull/1486
[#1487]: https://github.com/cda-tum/fiction/pull/1487
[#1488]: https://github.com/cda-tum/fiction/pull/1488
[#1490]: https://github.com/cda-tum/fiction/pull/1490
[#1492]: https://github.com/cda-tum/fiction/pull/1492
[#1493]: https://github.com/cda-tum/fiction/pull/1493
[#1494]: https://github.com/cda-tum/fiction/pull/1494
[#1495]: https://github.com/cda-tum/fiction/pull/1495
[#1496]: https://github.com/cda-tum/fiction/pull/1496
[#1497]: https://github.com/cda-tum/fiction/pull/1497
[#1498]: https://github.com/cda-tum/fiction/pull/1498
[#1499]: https://github.com/cda-tum/fiction/pull/1499
[#1500]: https://github.com/cda-tum/fiction/pull/1500
[#1501]: https://github.com/cda-tum/fiction/pull/1501
[#1502]: https://github.com/cda-tum/fiction/pull/1502
[#1503]: https://github.com/cda-tum/fiction/pull/1503
[#1504]: https://github.com/cda-tum/fiction/pull/1504
[#1514]: https://github.com/cda-tum/fiction/pull/1514
[#1515]: https://github.com/cda-tum/fiction/pull/1515
[#1516]: https://github.com/cda-tum/fiction/pull/1516
[#1518]: https://github.com/cda-tum/fiction/pull/1518
[#1519]: https://github.com/cda-tum/fiction/pull/1519
[#1520]: https://github.com/cda-tum/fiction/pull/1520
[#1521]: https://github.com/cda-tum/fiction/pull/1521
[#1525]: https://github.com/cda-tum/fiction/pull/1525
[#1527]: https://github.com/cda-tum/fiction/pull/1527
[#1529]: https://github.com/cda-tum/fiction/pull/1529
[#1531]: https://github.com/cda-tum/fiction/pull/1531
[#1532]: https://github.com/cda-tum/fiction/pull/1532
[#1533]: https://github.com/cda-tum/fiction/pull/1533
[#1536]: https://github.com/cda-tum/fiction/pull/1536
[#1537]: https://github.com/cda-tum/fiction/pull/1537
[#1543]: https://github.com/cda-tum/fiction/pull/1543
[#1544]: https://github.com/cda-tum/fiction/pull/1544
[#1547]: https://github.com/cda-tum/fiction/pull/1547
[#1549]: https://github.com/cda-tum/fiction/pull/1549
[#1550]: https://github.com/cda-tum/fiction/pull/1550
[#1551]: https://github.com/cda-tum/fiction/pull/1551
[#1555]: https://github.com/cda-tum/fiction/pull/1555
[#1556]: https://github.com/cda-tum/fiction/pull/1556
[#1557]: https://github.com/cda-tum/fiction/pull/1557
[#1558]: https://github.com/cda-tum/fiction/pull/1558
[#1560]: https://github.com/cda-tum/fiction/pull/1560
[#1561]: https://github.com/cda-tum/fiction/pull/1561
[#1562]: https://github.com/cda-tum/fiction/pull/1562
[#1563]: https://github.com/cda-tum/fiction/pull/1563
[#1564]: https://github.com/cda-tum/fiction/pull/1564
[#1565]: https://github.com/cda-tum/fiction/pull/1565
[#1566]: https://github.com/cda-tum/fiction/pull/1566
[#1567]: https://github.com/cda-tum/fiction/pull/1567
[#1569]: https://github.com/cda-tum/fiction/pull/1569
[#1570]: https://github.com/cda-tum/fiction/pull/1570
[#1572]: https://github.com/cda-tum/fiction/pull/1572
[#1573]: https://github.com/cda-tum/fiction/pull/1573
[#1574]: https://github.com/cda-tum/fiction/pull/1574
[#1575]: https://github.com/cda-tum/fiction/pull/1575
[#1576]: https://github.com/cda-tum/fiction/pull/1576
[#1583]: https://github.com/cda-tum/fiction/pull/1583
[#1584]: https://github.com/cda-tum/fiction/pull/1584
[#1585]: https://github.com/cda-tum/fiction/pull/1585
[#1588]: https://github.com/cda-tum/fiction/pull/1588
[#1594]: https://github.com/cda-tum/fiction/pull/1594
[#1595]: https://github.com/cda-tum/fiction/pull/1595
[#1596]: https://github.com/cda-tum/fiction/pull/1596
[#1597]: https://github.com/cda-tum/fiction/pull/1597
[#1598]: https://github.com/cda-tum/fiction/pull/1598
[#1599]: https://github.com/cda-tum/fiction/pull/1599
[#1600]: https://github.com/cda-tum/fiction/pull/1600
[#1601]: https://github.com/cda-tum/fiction/pull/1601
[#1609]: https://github.com/cda-tum/fiction/pull/1609
[#1616]: https://github.com/cda-tum/fiction/pull/1616
[#1627]: https://github.com/cda-tum/fiction/pull/1627
[#1666]: https://github.com/cda-tum/fiction/pull/1666
[#1667]: https://github.com/cda-tum/fiction/pull/1667
[#1668]: https://github.com/cda-tum/fiction/pull/1668
[#1671]: https://github.com/cda-tum/fiction/pull/1671
[#1672]: https://github.com/cda-tum/fiction/pull/1672
[#1673]: https://github.com/cda-tum/fiction/pull/1673
[#1674]: https://github.com/cda-tum/fiction/pull/1674
[#1675]: https://github.com/cda-tum/fiction/pull/1675
[#1676]: https://github.com/cda-tum/fiction/pull/1676
[#1677]: https://github.com/cda-tum/fiction/pull/1677
[#1678]: https://github.com/cda-tum/fiction/pull/1678
[#1679]: https://github.com/cda-tum/fiction/pull/1679
[#1680]: https://github.com/cda-tum/fiction/pull/1680
[#1682]: https://github.com/cda-tum/fiction/pull/1682
[#1684]: https://github.com/cda-tum/fiction/pull/1684
[#1686]: https://github.com/cda-tum/fiction/pull/1686
[#1687]: https://github.com/cda-tum/fiction/pull/1687

<!-- Commit links -->

[`14016a9c3`]: https://github.com/cda-tum/fiction/commit/14016a9c3e07042f6b766752377e4d167294d4a2
[`23c78c2f9`]: https://github.com/cda-tum/fiction/commit/23c78c2f910d0abe96fe11a62c1a374c690098be
[`47122c295`]: https://github.com/cda-tum/fiction/commit/47122c2959cccfefa47c9d47f655658a8957cebe
[`a6206a7b5`]: https://github.com/cda-tum/fiction/commit/a6206a7b550f8f1bcd21d63eb0a08f132258d58f
[`bc3116e1b`]: https://github.com/cda-tum/fiction/commit/bc3116e1b2ed9c599362fac019b04727f19852a8
[`e3822ddca`]: https://github.com/cda-tum/fiction/commit/e3822ddca68b996afacd43bfa76c28ee67f21e9b
[`e92c13565`]: https://github.com/cda-tum/fiction/commit/e92c135653b14fdeb9de8f351c68d766acde3a17

<!-- Contributor links -->

[**@Drewniok**]: https://github.com/Drewniok
[**@hibenj**]: https://github.com/hibenj
[**@lsschmid**]: https://github.com/lsschmid
[**@marcelwa**]: https://github.com/marcelwa
[**@mKay00**]: https://github.com/mKay00
[**@simon1hofmann**]: https://github.com/simon1hofmann
[**@wlambooy**]: https://github.com/wlambooy

<!-- General links -->

[Keep a Changelog]: https://keepachangelog.com/en/1.1.0/
[Common Changelog]: https://common-changelog.org/
