# Garbled Circuit

[TODO]

### Build
```bash
cmake -S . -B build
cmake --build build
```

### Run

```bash
Usage:
  ./build/src/garbled_circuits visualize <circuit_file> <output_dot_file>
  ./build/src/garbled_circuits evaluate <circuit_file> <sample_file>
  ./build/src/garbled_circuits garble <circuit_file> <sample_file> <algorithm>
    Available algorithms: yao, pnp, grr3_pnp
  ./build/src/garbled_circuits test <circuit_file> <sample_file>
```

- visualize: generate a .dot file for a plain circuit in .bf format.
- evaluate: evaluate a plain circuit in .bf format.
- garble: run a specific garbled circuit implementation, available algorithms: `yao`, `pnp`, `grr3_pnp`.
- run: run all testes.

Example:
```bash
./build/src/garbled_circuits visualize data/toys/toy1.bf toy1.dot
./build/src/garbled_circuits evaluate data/toys/toy1.bf data/toys/toy1.csv
./build/src/garbled_circuits garble data/toys/toy1.bf data/toys/toy1.csv grr3_pnp
./build/src/garbled_circuits test data/toys/toy1.bf data/toys/toy1.csv
```