(what-is-this-about)=

# About _fiction_

The name _fiction_ stands for **fi**eld-**c**oupled **t**echnology-**i**ndependent **o**pen **n**anocomputing.

_fiction_ is a C++20 framework for logic synthesis, placement, routing, clocking, and verification of emerging
nanotechnologies. [Field-coupled Nanocomputing (FCN)](https://www.springer.com/de/book/9783662437216) is a promising
class of post-CMOS technologies that includes quantum-dot cellular automata (QCA) in atomic and molecular forms,
nanomagnet logic (NML), and silicon dangling bonds (SiDBs). These devices can offer high computing performance
with very low power consumption without relying on electric current to carry signals.

Research is ongoing, and it remains unclear which technology will eventually compete with CMOS.
_fiction_ performs physical design on FCN circuit layouts using data structures that abstract from the underlying
technology and cell design. Its extensible set of gate libraries, technologies, and cell types lets you map those
layouts to a target FCN technology for physical simulation.

The _fiction_ framework is academic software for FCN researchers and developers who want to obtain cell-accurate
circuit layouts from logical specifications or implement their own physical design algorithms {cite:p}`fiction`.

Consider a circuit described in Verilog. {doc}`Read it as a logic network <networks/io/read_network>`,
then use {doc}`physical design <physical_design/physical_design>` to place its gates and wires on a clocked grid.
At this stage, a tile represents a gate or wire. You can {doc}`check the circuit's behavior <verification/equivalence_checking>`
against the original network before choosing a cell implementation.

To see where the individual cells go, {ref}`apply a gate library <apply-gate-library>` compatible with the layout's
geometry, gates, and clocking. For example, the {doc}`QCA ONE library <technology/qca/qca_one_library>` supplies
patterns of quantum-dot cellular automata cells. Other libraries target molecular QCA, in-plane nanomagnet logic,
and silicon dangling bonds. For a silicon dangling-bond layout, you can also
{doc}`simulate its charge distributions <technology/sidb/simulation/engines/example>` directly.

_fiction_ uses [mockturtle](https://github.com/lsils/mockturtle) from the
[EPFL Logic Synthesis Libraries](https://github.com/lsils/lstools-showcase) to represent logic networks.

Use the {ref}`header-only C++ library <header-only>` in a CMake project, the {ref}`Python bindings <python-bindings>`
in a notebook, or the {ref}`CLI <cli>` to run a design interactively.
