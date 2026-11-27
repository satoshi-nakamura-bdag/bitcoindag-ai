# BDAGHASH — Custom Algorithm Research Charter V1

**Status:** research charter and requirements; no algorithm has been cryptographically specified, implemented, benchmarked, or approved.
**Decision:** BDAGHASH is to be developed as a BitcoinDAG AI-specific proof-of-work design. Existing algorithms are research references and comparison baselines only; they are not to be adopted or renamed as BDAGHASH.

## 1. Mission

Design a proof-of-work mechanism that fits BitcoinDAG AI's hybrid BlockDAG + BFT architecture and makes meaningful participation possible on low-end Android phones and supported iPhones.

The design must balance:
- low-end device CPU, memory, battery, and thermal constraints;
- cheap, bounded, independently verifiable proofs for network nodes;
- deterministic consensus behavior across all platforms;
- resistance to replay, duplicate work, challenge manipulation, and denial-of-service;
- transparent trade-offs between ordinary devices and specialized hardware.

The project must not promise zero CPU/battery use, equal hash rate across devices, or permanent ASIC resistance.

## 2. Non-negotiable architecture boundaries

1. BDAGHASH work is a mining/reward contribution only. It does not grant validator voting power and does not finalize transactions.
2. Validators remain responsible for BFT checkpoint finality.
3. Every node independently verifies every submitted work proof using consensus-defined rules.
4. Android/iOS battery, temperature, CPU, memory, model, and scheduler telemetry are local scheduling inputs only; they must never affect proof validity or consensus state.
5. Lite is the default mobile scheduling mode, with bounded interruptible work slices and OS-compliant background behavior.
6. Work proofs bind the chain ID, protocol version, epoch/challenge, payout identity, and canonical work context to prevent cross-chain and stale-work replay.

## 3. Algorithm requirements

### Miner-side requirements
- Must operate within the proposed Lite profile (48 MiB incremental memory target; CPU and energy targets in `BDAGHASH_MOBILE_PROFILE_V1.md`).
- Must support cooperative cancellation and short bounded work slices.
- Must avoid requiring persistent high-bandwidth storage or large precomputed datasets for Lite.
- Must allow a low-end phone to contribute valid work without requiring it to run a validator or full node.
- Must expose no incomplete attempt as a valid proof.

### Verifier-side requirements
- Verification cost and memory must be bounded independently of the claimant's device.
- Proof size must be small and strictly bounded.
- Verification must be deterministic, canonical, and test-vector driven.
- Invalid, stale, duplicated, malformed, and cross-chain proofs must be rejected.
- Verification must not require trusting a miner's claimed device class or resource usage.

### Security requirements
- Use established cryptographic primitives unless a new primitive is independently designed and reviewed.
- Domain-separate all work hashes and bind all consensus-critical context.
- Define target/difficulty adjustment and its manipulation resistance before implementation.
- Analyze pool centralization, botnets, device farms, GPU/ASIC acceleration, time-memory trade-offs, and energy-per-proof.
- Do not call a design ASIC-resistant without reproducible comparative hardware evidence and a precise threat model.

## 4. Research approach

Do not start by inventing a new cryptographic hash permutation. Instead, research a **custom PoW construction** assembled from established, reviewed primitives and a clearly specified work relation. The novelty should initially be in the construction, challenge lifecycle, resource profile, and verification economics—not in an unaudited hash primitive.

Study candidate families as references:
- compact asymmetric proof-of-work designs;
- bounded memory/latency-oriented puzzles;
- CPU-friendly and mobile-compatible work functions;
- conventional hashcash-style work as a control baseline.

For each candidate, document miner cost, verifier cost, memory footprint, proof size, mobile thermal behavior, acceleration gap, implementation complexity, and known attacks. Existing work is evidence for comparison, not proof that it can be copied unchanged into BDAGHASH.

## 5. Required deliverables before algorithm freeze

1. Threat model and adversary capabilities.
2. Formal work relation: public challenge, witness/solution, verification predicate, and target rule.
3. Canonical binary encoding and domain separation.
4. Security analysis, including replay, grinding, precomputation, parallelism, time-memory trade-offs, and specialized hardware.
5. Reference implementation and independent test vectors.
6. Differential implementations or cross-platform conformance tests.
7. Fuzzing, malformed-input tests, and verifier DoS limits.
8. Benchmarks on low-end Android, mid-range Android, older supported iPhone, and current iPhone.
9. Independent cryptographic review before testnet activation.

## 6. Explicit non-goals

- No claim that custom means secure.
- No claim that phones will earn the same rewards as specialized mining hardware.
- No device-specific proof validity or device-class reward multiplier.
- No custom hash primitive without a separate cryptographic design and external review.
- No mainnet deployment based only on simulation or CI success.

## 7. Current project decision

The previous SHA-256 evaluation remains a baseline comparison only. It is **not** the selected final BDAGHASH algorithm. The Argon2 discussion is also comparative research, not a selection.

The next engineering step is to write a threat model and candidate scoring matrix, then choose a construction to prototype only after the security and mobile constraints have been evaluated together.
