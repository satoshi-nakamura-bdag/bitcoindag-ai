# BitcoinDAG AI (BDAG)

<p align="center">
  <img src="ff86f653-0571-4f9f-858d-80f753d0813c.png" alt="BitcoinDAG AI (BDAG) — preliminary official logo" width="320">
</p>

<p align="center"><strong>Fast · Secure · Scalable</strong></p>

An independent hybrid BlockDAG cryptocurrency protocol project, targeting a C17 core.

> **Development status:** early scaffold. The protocol is under design. Mining, networking, wallet functionality, and consensus are not implemented. This repository is not mainnet software.

## Official project identity

The gold BitcoinDAG AI coin artwork selected by the project owner is the **official preliminary project logo**. The image above is the artwork asset currently committed to this repository. It is the lead visual identity for the project and is intended for the website, documentation, wallet, and BDAGHASH applications.

- Project name: **BitcoinDAG AI**
- Currency ticker: **BDAG**
- Brand artwork status: **approved as the preliminary official logo**
- Brand asset status: **PNG committed to this repository**
- Tagline shown in the artwork: **BlockDAG · AI · Decentralized** / **Fast · Secure · Scalable**

See [Brand Identity V1](docs/BRAND_IDENTITY_V1.md) for usage notes.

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
- `docs/BRAND_IDENTITY_V1.md` — approved preliminary logo and brand usage notes.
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
