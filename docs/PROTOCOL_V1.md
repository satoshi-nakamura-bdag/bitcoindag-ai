# BitcoinDAG AI Protocol V1 — Working Draft

**Status:** design draft; not production-ready.  
**Ticker:** BDAG  
**Native asset:** BDAG on an independent network.  
**Implementation target:** C17.

## 1. Goals

BitcoinDAG AI is intended to be an independent hybrid BlockDAG network. The design explores parallel block creation with a separate validator-based Byzantine fault tolerant (BFT) finality layer. This document records the current direction; it does not claim that the protocol is implemented, audited, or safe for mainnet.

## 2. Confirmed design direction

- Native independent network; not an ERC-20/BEP-20 token.
- Hybrid BlockDAG architecture.
- Fixed maximum supply: 21,000,000 BDAG.
- Amount precision: 8 decimal places (100,000,000 base units per BDAG).
- Open validator participation subject to protocol-defined security and bonding requirements.
- BDAGHASH is the proposed mining/work-contribution mechanism. Its exact construction and anti-abuse properties are not yet specified.
- AI components are off-chain advisory/monitoring services only. They cannot authorize transactions, change balances, finalize blocks, or impose consensus penalties.
- Core implementation language: ISO C17.

## 3. Proposed high-level architecture

1. **Transaction layer:** validates canonical transaction encoding, signatures, inputs, outputs, and fees.
2. **Mining/work layer:** BDAGHASH participants submit verifiable work contributions. The work target, epoch accounting, anti-Sybil rules, and block-proposal rights remain to be specified.
3. **DAG layer:** stores blocks and parent references, supports concurrent block arrivals, and defines deterministic conflict handling.
4. **Validator/finality layer:** validators check candidate data and participate in a BFT protocol that establishes a single finalized history/state.
5. **State layer:** initially planned as a UTXO model; state transitions must be deterministic.
6. **P2P layer:** peer discovery, authenticated messages, synchronization, DoS controls, and peer scoring.
7. **Light-client layer:** verifies inclusion/finality proofs without maintaining full state.
8. **Off-chain AI tools:** optional anomaly detection and telemetry; never consensus-critical.

## 4. Consensus safety requirements

The mining/work layer and validator layer must be connected by an explicit, reviewable security design. Before implementation, the protocol must specify:
- who may propose blocks and under what eligibility rule;
- how BDAGHASH work is measured and prevents cheap Sybil identities;
- how validators select DAG tips and resolve conflicting histories;
- the exact BFT protocol, validator-set changes, quorum certificates, locking rules, view changes, and recovery;
- how the network behaves during partitions and validator downtime;
- how finality certificates bind the finalized state and transaction order.

A quorum threshold such as greater than two-thirds is only a high-level requirement, not a complete consensus protocol. No custom BFT algorithm should be treated as secure without formal analysis and adversarial testing.

## 5. Transaction and state direction

The current direction is a UTXO transaction model with fixed-point integer amounts in base units. Floating-point arithmetic is prohibited for consensus-critical values. Signature algorithms, address encoding, transaction serialization, fee rules, dust policy, and script capabilities remain open decisions.

## 6. Networking

The P2P protocol will require version negotiation, peer discovery, inventory announcements, block/transaction requests, block and transaction propagation, votes/certificates, and synchronization. Message schemas, authentication, limits, and compatibility rules must be specified before implementation.

## 7. Security and testing gates

No mainnet launch should occur until the project has:
- deterministic serialization and state-transition tests;
- cryptographic test vectors and dependency review;
- DAG and BFT simulation under partitions, latency, equivocation, and Byzantine behavior;
- fuzzing, sanitizers, static analysis, and reproducible builds;
- independent security review and a documented upgrade/recovery process.

## 8. Open decisions

Block cadence and size, DAG ordering rule, precise BDAGHASH algorithm, work difficulty adjustment, miner proposal rights, validator bond/minimums, unbonding period, validator-set epoch, exact BFT protocol, fees, address/signature formats, network parameters, and issuance timing are **not yet finalized**.

## 9. Disclaimer

This is an engineering planning document, not a claim of a functioning cryptocurrency, an audit, investment advice, or a mainnet specification.
