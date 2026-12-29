# Physical Design

Physical design maps logic networks to FCN layouts through placement, routing,
and clock assignment. Gate libraries map gate-level layouts to technology cells;
layout transformations and optimization refine the resulting designs.

Physical design consumes `fiction::networks::named_technology_network`, a named `technology_network`. Convert other network types before
placement; the conversion preserves network, primary-input, and primary-output names.

```cpp
const auto specification = fiction::synthesis::convert_network<fiction::networks::named_technology_network>(source);
const auto layout = fiction::physical_design::orthogonal<fiction::layouts::cartesian_layout>(specification);
```

Use {ref}`orthogonal <ortho>` to generate layouts quickly, especially for large networks. Choose
{ref}`exact <exact>` when you need a provably minimum-area layout under your constraints and can allow
more runtime. {ref}`GOLD <graph_oriented_layout_design>` lets you trade runtime for layout quality.
Use {ref}`PLANE <plane>` to produce layouts without wire crossings.

```{toctree}
:maxdepth: 1

apply_gate_library
color_routing
determine_clocking
exact
graph_oriented_layout_design
hexagonalization
orthogonal
plane
post_layout_optimization
surface_analysis
wiring_reduction
path_finding/path_finding
generate_edge_intersection_graph
aspect_ratio_iterator
placement_utils
routing_utils
```
