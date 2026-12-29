---
file_format: mystnb
kernelspec:
  name: python3
---

# Simulation and Random Generation

```{eval-rst}
.. autofunction:: mnt.pyfiction.networks.simulate

.. autofunction:: mnt.pyfiction.networks.simulate_outputs

.. autofunction:: mnt.pyfiction.networks.random_network

```

Random network generation accepts a keyword-only `network_type` class.
The default is `technology_network`; `aig_network`, `xag_network`, and `mig_network` select
their native representations. Pass the exact registered class; subclasses are not supported.

Generate an AIG from a fixed seed and simulate its outputs. The truth table for each
output lists one bit per input assignment, from the highest assignment to the lowest.
Reuse the seed to reproduce the experiment.

```{code-cell} ipython3
from mnt.pyfiction.networks import aig_network, random_network, simulate_outputs

network = random_network(3, 4, 42, network_type=aig_network)
assert isinstance(network, aig_network)
tables = simulate_outputs(network)
assert len(tables) == network.num_pos() > 0
repeated = random_network(3, 4, 42, network_type=aig_network)
assert tables == simulate_outputs(repeated)

for output, bits in tables:
    assert len(bits) == 2 ** network.num_pis()
    print(f"{output}: {''.join(str(int(bit)) for bit in bits)}")
```
