---
file_format: mystnb
kernelspec:
  name: python3
---

# Progress Reporting

Long-running algorithms report their progress through a callback in their C++ parameters or an `on_progress`
keyword argument in Python. The callback receives the name
of the task the algorithm is working on, the number of work items completed so far, and the total number of work items,
where `0` stands for an unknown total. The `fiction` shell renders these reports as progress bars. Passing no callback
turns the reporting off.

Generate an AND-inverter graph to meet the two-input limit of `orthogonal`, then convert it to a technology
network. Report the completed count and omit the denominator until the algorithm supplies a total.

```{code-cell} ipython3
:tags: [remove-cell]
:name: report-progress
from threading import Event

from mnt.pyfiction.networks import aig_network, random_network
from mnt.pyfiction.physical_design import orthogonal
from mnt.pyfiction.synthesis import convert_network

reported = Event()


def report(task: str, done: int, total: int) -> None:
    reported.set()
    count = f"{done}/{total}" if total else str(done)
    print(f"{task}: {count}")


network = convert_network(random_network(3, 4, 42, network_type=aig_network))
layout = orthogonal(network, on_progress=report)
assert reported.is_set()
```

::::{tab-set}
:sync-group: language

:::{tab-item} C++
:sync: cpp

**Header:** `fiction/utils/progress.hpp`

```cpp
bool reported{false};
const fiction::physical_design::orthogonal_physical_design_params params{
    .on_progress = [&reported](const std::string_view task, const std::size_t done, const std::size_t total)
    {
        reported = true;
        std::cout << task << ": " << done;
        if (total != 0) { std::cout << '/' << total; }
        std::cout << '\n';
    }};
const auto specification = fiction::synthesis::convert_network<fiction::networks::named_technology_network>(source);
const auto layout = fiction::physical_design::orthogonal<fiction::layouts::cartesian_layout>(specification, params);
assert(reported);
```

```{doxygentypedef} fiction::utils::progress_callback

```

```{doxygenclass} fiction::utils::progress_reporter
:members:
```

:::

:::{tab-item} Python
:sync: python

```{literalinclude} progress.md
:language: python
:start-after: :name: report-progress
:end-before: ```
```

One run produces the following output. The total depends on the network.

```text
placing gates: 0/15
placing gates: 15/15
```

The algorithms release the global interpreter lock while they run. Callbacks acquire the lock and may run on the calling
thread or a worker thread before the algorithm returns.

:::

::::

Algorithms use a `progress_reporter` to forward their progress. Each reporter serializes its callbacks and throttles
intermediate reports to whole percents and at most ten reports per second. It always forwards the first and final count
of a task, including before a reset starts another pass. Construction and progress updates propagate callback exceptions
on the calling thread; destruction ignores callback exceptions from the final report. Callbacks shared by multiple
reporters must synchronize access to shared state, including Python callbacks that release the global interpreter lock.

Parallel algorithms accept an optional `on_worker_progress` callback. Its arguments are the stable logical
worker ID, fixed worker count, description, completed count, total (`0` for unknown), and active state.
Descriptions can change without changing the worker ID. `gold` uses search-space graph IDs across rounds;
`exact` describes candidate extents in tiles. A candidate's placed-node count describes that candidate, not the
fraction of the search completed.

Log when an exact placement candidate becomes inactive. The worker label distinguishes
reports from different threads. The result gives the dimensions of the accepted layout.

```{code-cell} ipython3
from threading import Event

from mnt.pyfiction.networks import random_network
from mnt.pyfiction.physical_design import exact

reported_inactive = Event()


def report_candidate(worker: int, count: int, description: str, done: int, total: int, active: bool) -> None:
    if not active:
        reported_inactive.set()
        progress = f" ({done}/{total})" if total else ""
        print(f"Worker {worker + 1}/{count} inactive: {description}{progress}")


layout = exact(
    random_network(2, 1, 42),
    timeout=10_000,
    on_worker_progress=report_candidate,
)
assert layout is not None
assert reported_inactive.is_set()
print(f"Accepted layout: {layout.width()} x {layout.height()} tiles")
```

```{doxygentypedef} fiction::utils::worker_progress_callback
```

```{doxygenclass} fiction::utils::worker_progress_scope
:members:
```

```{doxygenclass} fiction::utils::worker_progress_reporter
:members:
```

Worker reporters serialize callbacks and throttle ordinary updates to ten per second per worker. Activity
transitions publish immediately. Inactive reports retain the final completed count, including on early exits.
Algorithms join their workers before destroying callback state. Callbacks run outside solver, queue, and
result locks. A callback must not throw or re-enter its reporter.

Gate-library application and layout writers also accept aggregate callbacks through `on_progress`.
Python callbacks are keyword-only; C++ callbacks can also be members of parameter structs. Counted phases use their actual units: gates, rows, tiles, cell
positions, dots, defects, or rendering passes. The shell hides empty phases and keeps the last completed
count on failure. Readers do not scan input solely to determine progress totals.
