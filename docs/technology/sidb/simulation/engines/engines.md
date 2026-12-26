(simulation-engines)=

# Engines

Use {ref}`QuickExact <quickexact>` when you need every physically valid charge distribution.
By default, it includes positive charges wherever they can occur. {ref}`ClusterComplete <clustercomplete>`
also performs an exact search. It uses {ref}`ALGLIB <alglib-build-dependency>` to group SiDBs into a hierarchy of clusters.
{ref}`ExGS <exgs>` checks every charge assignment in the chosen base and serves as a reference for small layouts.

Use {ref}`QuickSim <quicksim>` to search for low-energy configurations of negative and neutral SiDBs.
It can miss ground states and does not support charged surface defects.

```{toctree}
:maxdepth: 1

quicksim
exhaustive
ground_state_space
example
```
