# BDAGHASH Original Construction — Design Specification V1 (Research Draft)

**Status:** research draft only. This is not a finalized PoW algorithm, consensus specification, or security claim.
**Project:** BitcoinDAG AI (BDAG)
**Design objective:** develop an original BDAG-specific proof-of-work construction for optional low-end mobile participation while materially limiting specialized-hardware advantage.

## 1. Non-negotiable requirements

1. Lite mode is the default mobile profile.
2. Proposed incremental mining-worker memory ceiling: 48 MiB. This is a target to validate on physical low-end devices, not a measured guarantee.
3. Work is split into bounded, interruptible slices. Android/iOS operating-system policies always take precedence.
4. Proof validity is identical on every device class. CPU model, device identity, battery, temperature, and scheduler telemetry are never consensus inputs.
5. Full-node verification has a strict upper bound on input size, memory, and computation.
6. Every proof is bound to chain ID, protocol version, fresh challenge/epoch, and canonical work context.
7. The design must be evaluated against optimized CPU, GPU, FPGA, ASIC, and off-chip-memory attackers.
8. No claim of absolute ASIC prevention, zero energy use, or equal reward rate across devices.
9. No new cryptographic hash primitive is to be invented in this draft. Use established, reviewed primitives with explicit domain separation.
10. No production consensus integration before independent cryptographic and consensus review.

## 2. Proposed research direction: bounded challenge-dependent memory-work

The first construction family to investigate is a **bounded, challenge-dependent memory-access puzzle**. The working idea is to make a miner perform a sequence of dependent memory operations over a small, deterministically generated working set, with each operation cryptographically bound to the challenge and prior state.

This is a research hypothesis, not a claim that such a puzzle is already ASIC-resistant or efficiently verifiable.

### 2.1 High-level candidate pipeline

1. **Canonical challenge:** encode chain ID, protocol version, epoch/challenge identifier, finalized checkpoint context, miner payout identifier, and the candidate header fields using a fixed byte order and canonical lengths.
2. **Domain-separated seed:** derive a per-challenge seed using a standardized cryptographic hash with a BDAGHASH-specific domain label.
3. **Working-set generation:** investigate deterministic generation of a bounded working set whose maximum memory is parameterized and never exceeds the Lite budget in the mobile profile.
4. **Dependent access sequence:** investigate a sequence in which later addresses depend on earlier cryptographic state, reducing trivial parallel precomputation. The exact address function must be specified and analyzed; no ad hoc PRNG is accepted without review.
5. **Work accumulation:** update a state using an established compression/hash primitive and the selected memory words.
6. **Candidate proof:** serialize only canonical, bounded proof fields. The proof must demonstrate valid work without allowing the miner to choose an easier verification path.
7. **Target check:** apply a precisely specified integer comparison against the consensus target. The target and difficulty adjustment remain separate consensus design work.
8. **Independent verification:** every node verifies the canonical proof and challenge context under fixed resource limits.

### 2.2 Critical unresolved issue: verifier asymmetry

A memory-hard miner function is not automatically a good cryptocurrency PoW. If a verifier must regenerate the entire working set for every submitted proof, verification may be too expensive. If the miner supplies a commitment or Merkle root, the protocol must prove that the committed dataset was generated correctly and was not chosen to make sampled checks easy.

Therefore, the construction is **not acceptable** until it demonstrates all three:
- a miner cannot cheaply avoid the intended memory cost through time-memory trade-offs;
- the verifier remains cheap and strictly bounded;
- a miner cannot fabricate a commitment or selectively answer samples without doing the required work.

Potential commitment/challenge approaches must be analyzed for grinding, precomputation, interaction requirements, proof size, and challenge freshness. No commitment scheme is selected in this draft.

## 3. Primitive policy

- Prefer standardized, independently analyzed hash/compression primitives.
- Use explicit domain separation for seed derivation, memory-block generation, state updates, and final digest.
- Specify output lengths, byte order, integer overflow behavior, and all serialization exactly.
- Do not rely on secret parameters, device fingerprints, hidden server challenges, or trusted hardware.
- Do not combine primitives in an ad hoc way and call the result secure. The composition itself requires analysis.

The first prototype may compare a SHA-256 baseline with a candidate using a standardized hash such as BLAKE2b. These are comparison implementations, not a decision that either primitive or construction is final.

## 4. Initial parameter envelope for experiments

These values are experimental boundaries, not consensus constants:

| Parameter | Initial research envelope | Notes |
|---|---:|---|
| Lite incremental memory | <= 48 MiB | Hard product target; measure actual RSS |
| Candidate working-set sizes | 8, 16, 24, 32 MiB | Compare mobile feasibility and hardware economics |
| Work-slice duration | benchmark-selected | Must be interruptible; do not freeze a timing constant yet |
| Proof size | strict fixed maximum to be selected | Must be small enough for network propagation |
| Verifier memory/time | strict bound to be established | Must not scale with attacker-controlled input |
| Challenge freshness | epoch/checkpoint-bound | Exact lifecycle must be specified by consensus |

Do not assume that a 32 MiB working set creates meaningful ASIC resistance. It may be too small to impose a significant cost on specialized hardware. Measure memory capacity, bandwidth, latency, area, and energy, and test time-memory trade-offs.

## 5. Threats the candidate must survive

- Reduced-memory recomputation and time-memory trade-offs.
- Precomputation across epochs or challenges.
- Challenge grinding and miner-controlled input grinding.
- Parallel execution and pipelining.
- GPU/FPGA/ASIC specialization, including external memory.
- Commitment grinding or selective proof generation.
- Replay, stale challenge, duplicate proof, and cross-chain reuse.
- Malformed proof and verifier denial-of-service.
- Cross-platform integer, encoding, and endianness divergence.
- Pool centralization and reward concentration.

## 6. Prototype stages

### Stage A — Reference model (no consensus integration)
- Write a language-independent mathematical description of the candidate.
- Define exact challenge encoding and domain labels.
- Build a simple C17 reference implementation behind a non-production interface.
- Include deterministic known-answer vectors and target-boundary tests.
- Keep the SHA-256 nonce-search baseline as a control.

### Stage B — Adversarial prototype
- Implement a reduced-memory attacker that recomputes omitted blocks.
- Test precomputation, batching, parallelism, compression, and memory scheduling.
- Model ASICs with on-chip SRAM, external DRAM, and high-bandwidth memory.
- Measure proof generation versus independent verification cost.

### Stage C — Device and hardware benchmarks
- Test physical low-end Android first, then mid-range Android, older supported iPhone, and current iPhone.
- Record model, OS, compiler, CPU, incremental RSS, CPU time, energy, thermal state, and valid work per joule.
- Compare optimized CPU/GPU implementations and credible FPGA/ASIC cost models.
- Publish scripts, raw results, and uncertainty.

### Stage D — Security gate
- Independent cryptographic review.
- Fuzzing and malformed-input testing.
- Replay/grinding/DoS analysis.
- Consensus integration review and test vectors.
- Only after passing these gates may a separate consensus specification be proposed.

## 7. Stop conditions

Reject or redesign the candidate if:
- it exceeds the 48 MiB Lite target on the declared minimum supported device;
- a miner can obtain a large advantage by using materially less memory with a modest time penalty;
- verification is expensive, unbounded, or vulnerable to attacker-controlled allocations;
- optimized ASIC/FPGA designs have a dominant economic advantage under the published threat model;
- platform differences produce different proof-validity results;
- independent reviewers identify unresolved critical cryptographic flaws.

If no design satisfies both mobile and ASIC-resistance gates, report the conflict honestly and revisit incentives or the product requirements. Do not claim success by relaxing security silently.

## 8. Current decision

**Decision:** investigate the bounded challenge-dependent memory-work family as the first original BDAGHASH research direction.

**Not decided:** exact primitive, memory layout, address-generation function, number of dependent steps, commitment/proof system, difficulty adjustment, target, epoch lifecycle, or reward rules.

**Not implemented:** production miner, production verifier, consensus integration, testnet, or mainnet.

The next deliverable is a formal candidate construction with equations, byte-level encoding, verifier algorithm, and explicit attack analysis. This draft deliberately does not invent those missing details before they can be justified.
