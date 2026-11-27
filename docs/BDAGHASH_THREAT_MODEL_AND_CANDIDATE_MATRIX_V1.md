# BDAGHASH V1 — Threat Model and Candidate Evaluation Matrix

**Status:** research and design gate only. No PoW construction, parameters, or consensus rules are selected by this document.
**Scope:** miner-side work generation, proof submission, and independent full-node verification.
**Primary product constraint:** low-end mobile participation with a proposed incremental memory ceiling of 48 MiB in Lite mode.
**Security objective:** materially limit specialized-hardware advantage; never claim ASIC impossibility.

## 1. Security and product goals

BDAGHASH must:
1. Permit optional, interruptible mining on supported low-end Android and iPhone devices.
2. Keep Lite-mode incremental memory at or below the proposed 48 MiB target, subject to physical-device measurement.
3. Bound verifier CPU, memory, and proof size so untrusted submissions cannot create a practical denial-of-service vector.
4. Make proof validity deterministic and identical across device classes.
5. Bind each proof to the correct chain, protocol version, fresh challenge/epoch, and canonical work context.
6. Resist replay, stale work, duplicate submissions, challenge grinding, precomputation advantages, and practical time-memory trade-offs.
7. Avoid a design where dedicated silicon obtains an overwhelming cost- or energy-per-proof advantage over commodity devices.

These goals may conflict. If no candidate meets both the mobile and ASIC-resistance gates, the project must expose the trade-off and reconsider mining economics; it must not hide the conflict by weakening verification or making unverifiable device-class claims.

## 2. Adversary model

Assume an adversary may have:
- Commodity CPUs and GPUs, including large parallel farms.
- FPGA development capability and custom memory boards.
- ASIC design resources, external DRAM/HBM, and the ability to remove general-purpose components that do not help solve the puzzle.
- Large capital and access to cheaper electricity or hardware procurement.
- Control of many identities, miners, pools, and network connections.
- Ability to precompute, cache, compress, reorder, parallelize, or trade memory for computation.
- Ability to submit malformed, oversized, stale, duplicated, or deliberately expensive proofs.
- Ability to manipulate timestamps, withhold work, mine privately, or concentrate pool hash rate.
- Ability to spoof client-reported CPU, model, battery, temperature, and device-class information.

Do not assume an adversary must use a single-chip ASIC. Off-chip memory and commodity memory modules are in scope.

## 3. Assets and trust boundaries

| Asset / boundary | Required protection |
|---|---|
| Consensus validity | Every full node applies the same canonical proof predicate and target rule |
| Chain and epoch context | Domain separation and freshness checks prevent cross-chain and stale-work replay |
| Reward accounting | Only valid, non-duplicate proofs earn the consensus-defined reward |
| Verifier availability | Strict limits on proof size, parsing, memory, and verification work |
| Mobile device | Local scheduler enforces pause, thermal, battery, and OS policies |
| Device telemetry | Never trusted by consensus and never used as proof of device identity |
| Mining pool / coordinator | Must not be able to forge proofs or alter consensus validity; centralization risks measured separately |

BDAGHASH mining is not validator voting and does not provide BFT checkpoint finality. Mobile telemetry is local policy only.

## 4. Candidate families to evaluate

These are research categories, not approved algorithms.

### A. SHA-256 nonce-search baseline
- **Mobile:** likely easiest to fit in a small memory and interruptible CPU budget.
- **Verification:** very cheap and simple.
- **ASIC risk:** high; the operation maps efficiently to specialized hardware.
- **Purpose:** control baseline to quantify the cost of adding memory-hardness.

### B. Argon2-family memory-hard work
- **Mobile:** the RFC's 64 MiB memory-constrained Argon2id recommendation already exceeds the proposed 48 MiB incremental Lite budget; lower settings need independent analysis.
- **Verification:** potentially bounded but must be benchmarked against the exact chosen parameters.
- **ASIC risk:** memory capacity/bandwidth can constrain specialization, but do not guarantee ASIC resistance.
- **Purpose:** reference point for memory-hardness and time-memory trade-off analysis, not a direct adoption decision.

### C. Equihash-like generalized-birthday work
- **Mobile:** memory and sorting behavior may be difficult for low-end phones; exact parameter choices are decisive.
- **Verification:** potentially compact/efficient depending on parameters, but proof parsing and verification must be bounded.
- **ASIC risk:** published adversarial analysis demonstrates that specialized solvers and off-chip memory can still create substantial efficiency advantages.
- **Purpose:** evaluate memory/bandwidth hardness and adversarial solver methodology, not to assume ASIC resistance.

### D. Bounded, epoch-derived memory-access construction using established primitives
- **Mobile:** may be parameterized to a small fixed working set and interruptible slices, but the 48 MiB cap may limit useful memory hardness.
- **Verification:** depends on whether the proof requires recomputation or carries a compact witness; verifier cost is a hard gate.
- **ASIC risk:** potentially better than pure hashcash if memory bandwidth/latency dominates, but must be attacked with custom-hardware models.
- **Purpose:** research candidate for a BDAG-specific construction. No custom hash primitive is permitted merely to create novelty.

## 5. Candidate scoring framework

Score each concrete construction from 1 (poor) to 5 (strong). A score is not valid until supported by implementation measurements, published analysis, or an explicit adversarial hardware estimate. Mark unknowns as **TBD**, not as neutral scores.

| Criterion | Weight | Evidence required |
|---|---:|---|
| Low-end mobile feasibility | 25% | Physical-device CPU, incremental RSS, energy, thermal, pause/resume benchmarks |
| ASIC advantage resistance | 25% | CPU/GPU/FPGA/ASIC or credible cost/area/bandwidth model; time-memory trade-off analysis |
| Verifier affordability and DoS bounds | 15% | Worst-case verification time, memory, proof size, malformed-input fuzzing |
| Cryptographic and consensus confidence | 15% | Published analysis, known primitives, independent review, canonical test vectors |
| Implementation and cross-platform portability | 10% | Reproducible C reference, Android/iOS conformance, deterministic test vectors |
| Energy and participation economics | 10% | Joules per proof and plausible reward/hash-rate distribution analysis |

**Decision rule:** no weighted total can compensate for a failed hard gate. Mobile feasibility, bounded verification, deterministic consensus, and an explicit adversarial ASIC analysis are mandatory gates.

## 6. Hard acceptance gates

A candidate cannot be frozen for V1 unless all are met:

1. **Mobile gate:** Lite prototype meets the proposed 48 MiB incremental memory ceiling and CPU/thermal/battery targets on the declared minimum supported physical-device profile.
2. **Verifier gate:** independent verification is deterministic, bounded, and materially cheaper than untrusted proof generation; malformed inputs cannot trigger unbounded allocation or work.
3. **ASIC gate:** adversarial analysis includes optimized CPU, GPU, FPGA, ASIC, and off-chip-memory strategies. The project publishes the measured or estimated advantage and the limits of the model.
4. **Replay/context gate:** proofs bind chain ID, protocol version, epoch/challenge, and canonical work context; stale and duplicate work is rejected.
5. **Consensus gate:** exact encoding, target semantics, integer widths, endianness, and difficulty adjustment are specified with test vectors.
6. **Review gate:** independent cryptographic and consensus review before testnet activation.

If the ASIC gate fails, do not label the candidate ASIC-resistant. If the mobile gate fails, do not quietly raise the Lite memory ceiling or claim support for low-end devices.

## 7. Required experiments

For each candidate and parameter set:
- Measure peak and incremental resident memory, CPU time, wall-clock time, energy, and thermal behavior on low-end Android, mid-range Android, older supported iPhone, and current iPhone.
- Measure verifier latency and memory on a low-resource full-node profile.
- Benchmark optimized CPU and GPU implementations; investigate FPGA feasibility.
- Estimate ASIC area, memory type, bandwidth, latency, energy, and cost per proof, including off-chip memory.
- Test time-memory trade-offs, compression, precomputation, batching, parallelism, and amortization.
- Test challenge grinding, nonce partitioning, stale challenges, duplicate proofs, replay, malformed inputs, and denial-of-service.
- Publish scripts, device/build details, raw measurements, assumptions, and confidence limits.

## 8. Provisional conclusion

No candidate is selected by this document. SHA-256 remains the low-memory control baseline, while Argon2-family, Equihash-like, and bounded memory-access constructions remain research references.

The likely central design tension is explicit: a very small memory footprint helps weak phones but also makes pure computation-heavy work easier to specialize; increasing memory hardness may improve resistance to some hardware optimizations but can exclude the very phones BDAGHASH is intended to support.

The next step after this threat model is to prototype comparable candidate workloads and collect measurements. Do not implement a production consensus rule, change monetary issuance, or activate mining rewards based only on this research document.

## 9. Research references

- IETF RFC 9106, *Argon2 Memory-Hard Function for Password Hashing and Proof-of-Work Applications*: https://www.rfc-editor.org/rfc/rfc9106
- NDSS, *Constructing an Adversary Solver for Equihash*: https://www.ndss-symposium.org/ndss-paper/constructing-an-adversary-solver-for-equihash/
- Alcock and Ren, *A Note on the Security of Equihash*: https://experts.illinois.edu/en/publications/a-note-on-the-security-of-equihash/
