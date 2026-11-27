# BitcoinDAG AI (BDAG)

An independent hybrid BlockDAG cryptocurrency protocol project, targeting a C17 core.

> **Development status:** early scaffold. The protocol is under design. Mining, networking, wallet functionality, and consensus are not implemented. This repository is not mainnet software.

## Current direction

- Independent native network with a hybrid BlockDAG architecture.
- Fixed maximum supply target: 21,000,000 BDAG.
- Eight decimal places; accounting uses integer base units.
- Proposed BDAGHASH work-contribution layer and a separate validator BFT finality layer.
- Off-chain AI tooling only; AI does not control consensus or balances.
- Core implementation target: ISO C17.

## Repository layout

- `src/` — C17 node scaffold and future core modules.
- `docs/PROTOCOL_V1.md` — architecture draft and open protocol decisions.
- `docs/TOKENOMICS.md` — allocation and issuance draft.
- `docs/CONSENSUS.md` — consensus safety requirements and unresolved choices.
- `tests/` — automated tests (to be expanded).

## Build

Requirements: CMake 3.16+ and a C17 compiler.

```sh
cmake -S . -B build
cmake --build build
ctest --test-dir build --output-on-failure
```

Run the scaffold:

```sh
./build/bdag-node --version
```

## Security

Do not use this scaffold to store funds or connect to a production network. Consensus, cryptography, networking, and monetary rules require implementation, extensive testing, and independent security review before any testnet or mainnet launch.

## License

No license has been selected yet. All rights reserved unless and until a license is added.
