# BitcoinDAG AI
## A Peer-to-Peer Hybrid BlockDAG Payment System

**Technical Whitepaper — Version 0.1 (Draft)**
**November 2026**
**Ticker:** BDAG
**Status:** Research and development draft

---

## Abstract

BitcoinDAG AI is a proposed independent digital currency network designed around a hybrid BlockDAG architecture and validator-based Byzantine fault tolerant (BFT) checkpoint finality.

The design separates the creation and propagation of candidate blocks from the finalization of the ledger. Multiple valid blocks may be produced concurrently and organized into a directed acyclic graph (DAG). A deterministic ordering process converts eligible DAG data into checkpoint proposals. A bonded validator set then participates in a BFT protocol to establish a single finalized history.

The project also explores BDAG-256, a proof-of-work research program intended to make mining participation practical on supported commodity devices, including mobile phones, while limiting the economic advantage of specialized hardware. Mining work does not grant validator voting power and does not independently finalize transactions.

The native asset, BDAG, has a proposed maximum supply of 21,000,000 units, with eight decimal places. The transaction model uses integer accounting and a proposed UTXO structure.

This paper describes the project's architecture, design objectives, and current research direction. It does not claim that the complete protocol is implemented, formally proven, independently audited, or ready for production deployment.

## 1. Introduction

Digital payments over a peer-to-peer network require participants to agree on the order and validity of transactions without relying on a central settlement authority.

A distributed ledger must address several related problems: conflicting transactions, network delays, malicious participants, double spending, and the possibility that different parts of the network temporarily observe different data.

Bitcoin demonstrated how proof-of-work and a public chain of blocks can provide a decentralized transaction history. BitcoinDAG AI investigates a different architectural direction: allowing multiple candidate blocks to exist concurrently while using a separate validator protocol to finalize an agreed checkpoint.

The objective is not to remove the need for security assumptions. It is to separate network data propagation, work contribution, deterministic transaction ordering, and finality into explicit components whose rules can be independently examined.

## 2. System Overview

BitcoinDAG AI is designed as an independent network with the following logical components:

1. **Transaction layer:** defines canonical transactions, authorization, validation, and state transitions.
2. **Work layer:** evaluates verifiable BDAGHASH work contributions under network-defined challenges and targets.
3. **DAG layer:** stores candidate blocks and their parent references, allowing concurrent block production.
4. **Ordering layer:** selects eligible DAG data and derives a deterministic transaction order.
5. **Finality layer:** uses validator voting and BFT checkpoint certificates to finalize the ordered state.
6. **State layer:** maintains the ledger, initially using the UTXO model.
7. **Peer-to-peer layer:** propagates blocks, transactions, votes, certificates, and synchronization data.
8. **Optional AI services:** provide off-chain monitoring and advisory analysis without authority over consensus or balances.

These components are a proposed architecture. Their complete integration and production behavior remain development objectives.

## 3. Hybrid BlockDAG Architecture

In a conventional linear blockchain, each accepted block extends one principal chain. A BlockDAG instead permits a block to reference multiple parent blocks, creating a directed acyclic graph of candidate data.

BitcoinDAG AI proposes using the DAG as a candidate-block data layer. Multiple valid blocks may be created and propagated concurrently rather than requiring every producer to extend the same immediate predecessor.

A candidate block is not final merely because it has been received, propagated, or contains valid work. Nodes must independently validate its encoding, parent references, transactions, signatures, work evidence, and applicable protocol limits.

The network must also define how eligible DAG blocks are selected for each checkpoint. Every validating node must derive the same selected block set and deterministic order from the same finalized parent state and protocol rules.

The exact DAG eligibility window, parent-closure rules, orphan handling, and tie-breaking parameters remain open protocol decisions.

## 4. Deterministic Transaction Ordering

Concurrent block production creates the possibility that different blocks contain conflicting transactions.

For example, two candidate blocks may contain transactions attempting to spend the same unspent output. Accepting both would violate ledger consistency.

The proposed design resolves this through deterministic checkpoint batches:

1. Nodes validate candidate blocks independently.
2. A checkpoint proposal references eligible blocks compatible with the previous finalized checkpoint.
3. A deterministic selection rule chooses the eligible block set.
4. A deterministic topological ordering establishes the order of those blocks.
5. Transactions are processed in that order.
6. A valid earlier spend consumes its inputs; later conflicting spends are rejected.
7. Every node recomputes the resulting state and commitment before voting.

Local arrival time and local mempool order must not determine consensus results.

The final selection and ordering rules must be frozen through specifications and test vectors before interoperability or public testnet activation.

## 5. Validator-Based BFT Finality

The design separates mining work from validator authority.

Miners contribute verifiable work and may participate in candidate-block production according to rules that remain to be finalized. Validators are a separate bonded participant set whose voting power is determined by protocol-defined stake rules.

For checkpoint finality, the current design direction is a Tendermint/CometBFT-inspired propose, prevote, and precommit state machine.

A checkpoint becomes final only after a valid commit certificate representing more than two-thirds of the active validator voting power, under the applicable validator-set snapshot and the complete locking and round-change rules.

A threshold check alone is not a complete BFT protocol. Safety depends on correct implementation of proposal validation, locking, timeouts, round changes, validator-set transitions, persistent signing state, and equivocation handling.

The project does not claim to have proven a new consensus algorithm. The exact BFT implementation and version require selection, review, and conformance testing.

Under the selected protocol's assumptions, including fewer than one-third Byzantine voting power, correct cryptographic operation, and correct persistence of validator signing state, the safety objective is that two conflicting checkpoints at the same height cannot both become final.

During partitions or insufficient validator participation, finalization may halt rather than produce conflicting histories. The design prioritizes safety over availability when a valid quorum cannot be established.

## 6. BDAG-256 Work Research

BitcoinDAG AI includes a proof-of-work research program named **BDAG-256**.

Its objective is to investigate a work function that can be used on supported commodity hardware, with low-end mobile devices treated as a first-class design constraint. The research evaluates CPU use, memory consumption, energy per valid proof, thermal behavior, verification cost, and the economic advantage of specialized hardware.

BDAG-256 work is intended as a mining and reward contribution. It does not grant BFT voting power and does not finalize transactions.

The project does not claim that ASIC implementation can be made impossible. The engineering objective is measurable economic resistance to excessive specialization, not absolute ASIC prevention.

### 6.1 Mobile-first requirements

The proposed mobile profile uses a conservative Lite mode by default. Mining must respect operating-system execution rules and user-selected resource limits.

A mobile client must be able to pause work when configured thermal or battery limits are reached. Background execution must not bypass operating-system restrictions. Resource use and pause reasons should be visible to the user.

Support for particular phones, performance levels, battery consumption, and reward competitiveness must be established through repeatable physical-device benchmarks. No promise of zero CPU use, zero battery use, or universal phone compatibility is made.

### 6.2 Candidate research

Candidate-0 is an experimental work-function hypothesis using a challenge-specific sequential memory table, nonce-dependent reads, and a final SHA-256 digest checked against a target.

Its parameters are experimental. Its security, memory-hardness, ASIC economics, verifier cost, and mobile performance have not been established.

Candidate-0 is not the finalized BDAG-256 algorithm and must not be treated as an approved consensus mining rule. It must be evaluated against reduced-memory, checkpointing, recomputation, compression, external-memory, and parallel-hardware strategies.

## 7. Transaction Model and Ledger State

The proposed transaction model uses Unspent Transaction Outputs (UTXOs).

A transaction consumes existing outputs and creates new outputs. Each input identifies a previous transaction and output index. Each output specifies an integer amount and a locking condition.

The initial transaction draft proposes Ed25519 public-key authorization and SHA-256-based key commitments. Transaction identifiers and signature messages use explicit domain separation and canonical byte encoding.

All monetary values are represented as unsigned integer base units. Floating-point arithmetic is not permitted for consensus-critical accounting.

One BDAG is divided into 100,000,000 base units. A transaction must not create value by producing outputs greater than its inputs, except through a separately specified and validated issuance mechanism.

Transaction validation must be atomic: an invalid transaction must not consume, reserve, or otherwise modify any referenced UTXO.

The proposed transaction format remains a draft. Serialization test vectors, complete witness handling, replay protection, fee policy, authenticated state commitments, and integration with finalized checkpoints require further work and review.

## 8. Monetary Parameters

The proposed maximum supply is:

**21,000,000 BDAG**

The accounting precision is eight decimal places:

**1 BDAG = 100,000,000 base units**

The maximum supply in base units is:

**2,100,000,000,000,000 base units**

The current allocation plan is:

| Allocation | BDAG | Share |
|---|---:|---:|
| BDAGHASH mining | 6,615,000 | 31.500% |
| Validators and delegation | 2,835,000 | 13.500% |
| Network services | 4,200,000 | 20.000% |
| Community | 3,150,000 | 15.000% |
| Protocol development | 2,100,000 | 10.000% |
| Ecosystem reserve | 1,100,000 | 5.238% |
| Official exchange platform | 1,000,000 | 4.762% |
| **Total** | **21,000,000** | **100%** |

The official exchange-platform allocation is included within the 21,000,000 BDAG maximum supply.

An allocation table is not an issuance schedule. Genesis balances, vesting, reward timing, annual reduction arithmetic, reserve authority, unclaimed rewards, and complete monetary transition rules remain unresolved. No monetary rule may permit genesis balances plus future mintable rewards to exceed the maximum supply.

## 9. AI and Network Governance Boundaries

The term "AI" in BitcoinDAG AI refers to optional off-chain monitoring, analysis, and advisory services.

AI components must not authorize transactions, alter balances, finalize checkpoints, determine validator votes, or impose consensus penalties.

Consensus decisions must remain reproducible through explicit protocol rules and independently verifiable data. No participant should need to trust an AI service to verify the ledger.

Governance and treasury mechanisms require transparent rules, bounded authority, and security review. Their existence does not remove the need for deterministic monetary and consensus rules.

## 10. Security Model and Development Requirements

The security of the network depends on multiple assumptions and implementation properties:

- cryptographic signatures and hash functions remain secure;
- transaction and block encodings are canonical;
- every node independently validates consensus-critical data;
- deterministic ordering produces identical state transitions;
- validator voting power and validator-set changes follow fixed rules;
- safety-critical validator signing state survives restarts;
- work proofs cannot be replayed across chains, epochs, or challenges;
- networking and storage resist malformed input and denial-of-service attempts.

Before production consideration, the project requires adversarial DAG and BFT simulation, deterministic test vectors, fuzzing, sanitizers, static analysis, reproducible builds, dependency review, and independent security assessment.

No simulation result or local unit-test result alone establishes production security.

## 11. Development Roadmap

The development sequence is intended to proceed through the following gates:

1. Complete and review transaction encoding, cryptographic interfaces, and monetary rules.
2. Specify deterministic DAG selection, checkpoint construction, and state commitments.
3. Select and integrate a reviewed BFT state machine with safety-critical persistence.
4. Complete BDAG-256 research, adversarial hardware comparisons, and mobile benchmarks.
5. Build persistent node storage and deterministic recovery.
6. Implement peer-to-peer networking and synchronization.
7. Conduct multi-node testnet trials under failures, partitions, and adversarial conditions.
8. Obtain independent security review before any production deployment.
9. Develop dedicated user applications, including mining and wallet software, against the stabilized protocol.

The roadmap is conditional on successful testing. Dates and performance targets should not be treated as guarantees.

## 12. Current Status and Limitations

BitcoinDAG AI is an active research and development project.

Prototype work has been undertaken in areas including UTXO state management, cryptographic reference functions, transaction processing, ledger storage tests, and consensus simulation.

However, the complete hybrid BlockDAG and BFT network is not established as production software. The final consensus state machine, deterministic DAG integration, networking, monetary issuance rules, finalized BDAG-256 algorithm, mobile hardware benchmarks, and independent security review remain necessary development gates.

This paper records a proposed architecture and current engineering direction. It is not a claim of a functioning mainnet, an independent audit, guaranteed security, guaranteed ASIC resistance, guaranteed mobile profitability, or financial return.

## Conclusion

BitcoinDAG AI explores a peer-to-peer payment architecture in which concurrent DAG data production is separated from deterministic transaction ordering and validator-based finality.

Its central design principle is separation of responsibilities: work contribution does not equal voting authority, candidate data does not equal finality, and optional AI analysis does not control consensus.

The project will be judged by the clarity of its protocol, the reproducibility of its implementations, the quality of its adversarial testing, and the ability of independent participants to verify its operation.

---

**BitcoinDAG AI (BDAG)**
*Power to the Network. Opportunity for Everyone.*
