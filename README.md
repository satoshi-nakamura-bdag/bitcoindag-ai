# BitcoinDAG AI (BDAG)

<p align="center">
  <img src="ff86f653-0571-4f9f-858d-80f753d0813c.png" alt="BitcoinDAG AI (BDAG) — preliminary official logo" width="320">
</p>

<p align="center"><strong>Fast · Secure · Scalable</strong></p>
<p align="center"><strong>Power to the Network. Opportunity for Everyone.</strong></p>

An independent digital currency network project based on a proposed hybrid BlockDAG architecture.

> **Development status:** early scaffold. The protocol is under design. Consensus, networking, BDAG-256, and wallet functionality are not production-ready. This repository is not mainnet software.

## Our vision

BitcoinDAG AI aims to move beyond mining models in which access to industrial-scale computing hardware can create barriers to participation and concentrate influence among large operators.

We are designing toward a network whose security and operation depend on transparent protocol rules, broad participation, and carefully designed incentives—not an arms race in specialized mining equipment.

Rather than asking ordinary phones and personal computers to compete in conventional high-power mining, the design direction combines a hybrid BlockDAG architecture with a separate validator-based DAG-BFT finality layer and a planned BDAG-256 proof-of-work research program.

Our ambition extends beyond a digital currency: we aim to build an independent network, accessible participation infrastructure, dedicated wallets, network services, and an open ecosystem for developers and users.

**Our principles:** decentralization, accessibility, security, scarcity, transparency, and responsible off-chain AI.

Read the full [Project Vision V1](docs/PROJECT_VISION.md).
Read the [BitcoinDAG AI Technical Whitepaper (Draft V0.1)](docs/WHITEPAPER.md) for the proposed architecture, consensus model, and development status.

## Official project identity

The gold BitcoinDAG AI coin artwork selected by the project owner is the **official preliminary project logo**. The image above is the artwork asset committed to this repository.

- Project name: **BitcoinDAG AI**
- Currency ticker: **BDAG**
- Brand artwork status: **approved as the preliminary official logo**
- Brand asset status: **PNG committed to this repository**
- Taglines: **Fast · Secure · Scalable** and **Power to the Network. Opportunity for Everyone.**

See [Brand Identity V1](docs/BRAND_IDENTITY_V1.md) for usage notes.

## Current technical direction

- Independent native network with a hybrid BlockDAG architecture.
- Proposed fixed maximum supply: 21,000,000 BDAG.
- Eight decimal places; accounting uses integer base units.
- Planned BDAG-256 proof-of-work research program, prioritizing low-end mobile devices and measurable economic resistance to ASIC specialization.
- Separate validator DAG-BFT finality layer.
- Off-chain AI tooling only; AI does not control consensus or balances.
- Core implementation target: ISO C17.

These are design targets, not claims that the corresponding production features are complete. ASIC implementation cannot be guaranteed impossible; the project will evaluate and measure the economic advantage of specialized hardware.

## Repository layout

- `src/` — C17 node scaffold and experimental research modules.
- `docs/PROJECT_VISION.md` — project mission, principles, and ecosystem goals.
- `docs/WHITEPAPER.md` — technical whitepaper describing the proposed network architecture and research direction.
- `docs/PROTOCOL_V1.md` — architecture draft and open protocol decisions.
- `docs/TOKENOMICS.md` — allocation and issuance draft.
- `docs/CONSENSUS.md` — consensus safety requirements and unresolved choices.
- `docs/BRAND_IDENTITY_V1.md` — approved preliminary logo and brand usage notes.
- `docs/BDAGHASH_CUSTOM_ALGORITHM_CHARTER_V1.md` — BDAG-256 research requirements and ASIC-resistance limits.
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

## Security and status

Do not use this scaffold to store funds or connect to a production network. Consensus, cryptography, networking, wallet security, BDAG-256, and monetary rules require implementation, extensive testing, and independent security review before any testnet or mainnet launch.

The project vision describes goals and design direction. It is not a guarantee of decentralization, performance, security, financial value, exchange listing, or regulatory approval.

## License

No license has been selected yet. All rights reserved unless and until a license is added.
