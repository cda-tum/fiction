(what-is-this-about)=

# About _fiction_

_fiction_ is a design automation library for field-coupled nanocomputing (FCN).
It helps researchers turn a logic network into a physical layout and build new
placement and routing algorithms {cite:p}`fiction`.

Consider a circuit described in Verilog. {doc}`Read it as a logic network <networks/io/read_network>`,
then use {doc}`physical design <physical_design/physical_design>` to place its gates and wires on a clocked grid.
At this stage, a tile represents a gate or wire. You can {doc}`check the circuit's behavior <verification/equivalence_checking>`
against the original network before choosing a cell implementation.

To see where the individual cells go, {ref}`apply a gate library <apply-gate-library>` compatible with the layout's
geometry, gates, and clocking. For example, the {doc}`QCA ONE library <technology/qca/qca_one_library>` supplies
patterns of quantum-dot cellular automata cells. Other libraries target molecular QCA, in-plane nanomagnet logic,
and silicon dangling bonds. For a silicon dangling-bond layout, you can also
{doc}`simulate its charge distributions <technology/sidb/simulation/engines/example>` directly.

See {doc}`getting_started` to choose between C++, Python, and the command-line interface.
