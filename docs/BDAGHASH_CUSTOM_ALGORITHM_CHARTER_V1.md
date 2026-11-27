# BDAG-256 — Custom Algorithm Research Charter V1

**Name decision:** The project owner has selected **BDAG-256** as the working name for the BitcoinDAG AI proof-of-work research program.
**Status:** research charter and requirements; no algorithm has been cryptographically specified, implemented, benchmarked, or approved under the BDAG-256 name.
**ASIC requirement:** BDAG-256 must target strong economic resistance to specialized ASIC advantage. Absolute impossibility of ASIC implementation cannot be guaranteed.

## 1. Mission

Design a BitcoinDAG AI-specific proof-of-work construction that makes meaningful participation possible on low-end Android phones and supported iPhones, while preserving deterministic consensus and bounded verification.

The design must balance:
- low-end device CPU, memory, battery, and thermal constraints;
- cheap, bounded, independently verifiable proofs for network nodes;
- deterministic consensus behavior across all platforms;
- resistance to replay, duplicate work, challenge manipulation, and denial-of-service;
- transparent trade-offs between ordinary devices and specialized hardware.

The project must not promise zero CPU/battery use, equal hash rate across devices, or permanent/impossible-to-break ASIC resistance.

## 2. Non-negotiable architecture boundaries

1. BDAG-256 work is a mining/reward contribution only. It does not grant validator voting power and does not finalize transactions.
2. Validators remain responsible for BFT checkpoint finality.
3. Every node independently verifies every submitted work proof using consensus-defined rules.
4. Android/iOS battery, temperature, CPU, memory, model, and scheduler telemetry are local scheduling inputs only; they must never affect proof validity or consensus state.
5. Lite is the default mobile scheduling mode, with bounded interruptible work slices and OS-compliant background behavior.
6. Work proofs bind the chain ID, protocol version, epoch/challenge, payout identity, and canonical work context to prevent cross-chain and stale-work replay.

## 3. Algorithm requirements

### Miner-side requirements
- Target the proposed Lite profile (48 MiB incremental memory ceiling/target as specified by the mobile profile; actual RSS must be measured).
- Support cooperative cancellation and short bounded work slices.
- Avoid requiring persistent high-bandwidth storage or large precomputed datasets for Lite.
- Allow a low-end phone to contribute valid work without requiring it to run a validator or full node.
- Never expose an incomplete attempt as a valid proof.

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
- Analyze pool centralization, botnets, device farms, GPU/FPGA/ASIC acceleration, time-memory trade-offs, and energy-per-proof.
- Do not call a design ASIC-resistant without reproducible comparative hardware evidence and a precise threat model.

## 3A. ASIC-resistance requirement (first-class)

**Project requirement:** BDAG-256 must be designed so that purpose-built ASIC miners do not gain an overwhelming economic advantage over commodity devices. An algorithm deliberately optimized for ASIC acceleration is not acceptable.

Research and testing must:
- Prefer constructions whose cost is tied to commodity-device resources that are difficult to specialize away, such as carefully bounded memory capacity/bandwidth and irregular access patterns, while remaining within the low-end mobile profile.
- Measure performance and energy per valid proof across low-end CPUs, mid-range CPUs, GPUs, FPGAs, and available ASIC implementations or credible hardware estimates.
- Evaluate removal of general-purpose overhead, compression, precomputation, time-memory trade-offs, external DRAM/HBM, and custom silicon.
- Never assume a memory-hard label alone proves ASIC resistance; quantify memory size, bandwidth, latency, energy, and time-memory trade-offs.
- Keep identical consensus proof rules and target semantics across devices. Do not use device identity or unverifiable device-class claims to decide proof validity or rewards.
- Publish the ASIC-resistance threat model and measurable acceptance threshold before choosing a final construction.

**Technical limitation:** No proof-of-work design can honestly be guaranteed impossible to implement in ASIC hardware. The achievable engineering goal is to make specialization insufficiently advantageous to undermine broad participation—not to promise that ASICs can never be built.

## 4. Research approach

Do not invent a new cryptographic hash primitive. Research a custom proof-of-work construction assembled from established, reviewed primitives and a precisely specified work relation. Novelty should initially be in the construction, challenge lifecycle, resource profile, and verification economics—not in an unaudited hash primitive.

Candidate families are research references only:
- compact asymmetric proof-of-work designs;
- bounded memory/latency-oriented puzzles;
- CPU-friendly and mobile-compatible work functions;
- conventional hashcash-style work as a control baseline.

## 5. Required deliverables before algorithm freeze

1. Threat model and adversary capabilities.
2. Formal work relation: public challenge, witness/solution, verification predicate, and target rule.
3. Canonical binary encoding and domain separation.
4. Security analysis: replay, grinding, precomputation, parallelism, time-memory trade-offs, and specialized hardware.
5. Reference implementation and independent test vectors.
6. Differential implementations or cross-platform conformance tests.
7. Fuzzing, malformed-input tests, and verifier DoS limits.
8. Benchmarks on physical low-end Android, mid-range Android, older supported iPhone, and current iPhone.
9. Independent cryptographic review before testnet activation.

## 6. Explicit non-goals

- No claim that custom means secure.
- No promise that phones earn the same rewards as specialized mining hardware.
- No device-specific proof validity or device-class reward multiplier.
- No custom hash primitive without independent cryptographic review.
- No mainnet deployment based only on simulation or CI success.

## 7. Current implementation status and next gate

The existing **BDAGHASH Candidate-0** code and its SHA-256 domain labels are a legacy experimental prototype used to investigate one memory-table construction. They are **not** the finalized BDAG-256 algorithm, and they have not established ASIC resistance.

The next gate is to:
1. preserve Candidate-0 as an isolated comparison prototype;
2. implement incremental, cancellable table construction and independent test vectors;
3. build checkpoint/recomputation and compressed/external-memory attacker benchmarks;
4. benchmark low-end Android performance, memory, energy, and thermal behavior;
5. reject or redesign Candidate-0 if it fails the mobile or ASIC-economic-resistance gates.

No Candidate-0 or BDAG-256 code is to be integrated into consensus, mining rewards, testnet, or mainnet until formal specification, adversarial benchmarking, independent review, and cross-platform tests pass.
