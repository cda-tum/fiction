(color_routing)=

# Multi-Path Routing (Color Routing)

Color routing selects compatible paths between gates. Each objective needs a distinct destination input.
When crossings are enabled, sharing a wire position requires a free, unobstructed crossing layer.
The router checks the selected paths together before changing the layout. It does not retry other crossing orders.

By default, the router enumerates all paths and uses SAT coloring. To reduce runtime, limit the number of paths
or choose a heuristic coloring engine. A false result leaves the layout unchanged. Enable `conduct_partial_routing`
to keep a feasible subset when the router cannot connect every input.

::::{tab-set}
:sync-group: language

:::{tab-item} C++
:sync: cpp

**Header:** `fiction/physical_design/color_routing.hpp`

```{doxygenstruct} fiction::physical_design::color_routing_params
:members:
```

```{doxygenstruct} fiction::physical_design::color_routing_stats
:members:
```

```{doxygenfunction} fiction::physical_design::color_routing(layouts::gate_layout<Geometry>& lyt, const std::vector<routing_objective>& objectives, color_routing_params ps = {}, color_routing_stats* pst = nullptr)

```

:::

:::{tab-item} Python
:sync: python

```{eval-rst}
.. autofunction:: mnt.pyfiction.physical_design.color_routing
```

:::

::::
