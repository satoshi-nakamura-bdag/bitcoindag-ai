# BDAGHASH Algorithm Evaluation V1

**Status:** engineering evaluation and provisional direction only. No production PoW algorithm or parameters are finalized.
**Primary product priority:** low-end mobile participation.

## 1. Decision criteria

The candidate must support:
- Low incremental memory use on low-end phones.
- Bounded, interruptible work slices for the Lite scheduler.
- Simple and independent verification by full nodes.
- Canonical challenge encoding and replay resistance.
- Well-studied cryptographic primitives and public test vectors.
- Honest disclosure of hardware-acceleration and ASIC trade-offs.

Mobile Lite resource budgets are defined separately in `BDAGHASH_MOBILE_PROFILE_V1.md`.

## 2. Candidate comparison

### Candidate A — SHA-256 proof-of-work (baseline candidate)

A miner hashes a canonical, domain-separated work header with a nonce and searches for an output below the epoch target.

Advantages:
- Small memory footprint and straightforward implementation on constrained devices.
- Cheap independent verification: a node recomputes the hash and checks the target.
- Mature, widely studied hash primitive and broad implementation availability.
- Work can be split into short nonce ranges and interrupted safely.

Limitations:
- Specialized hardware can outperform general-purpose CPUs substantially.
- Low memory use does not provide ASIC resistance.
- A phone may contribute valid work but cannot be promised equal rewards or equal competitiveness with specialized hardware.
- Target adjustment, block timing, and pool/centralization risks require separate design.

### Candidate B — Argon2d-style memory-hard proof-of-work

Advantages:
- Designed to impose memory costs and has an established specification.
- RFC 9106 discusses Argon2d for cryptocurrency mining.

Limitations for this project:
- RFC 9106's illustrative cryptocurrency-mining recommendation uses Argon2d with 2 lanes and 250 MB RAM for a roughly 0.1-second operation on one 2 GHz CPU core. This is inconsistent with the current 48 MiB incremental Lite memory target.
- Lowering memory substantially would require a separate security and hardware-economics analysis; the RFC recommendation cannot be assumed to apply.
- Memory-hard work may increase thermal and battery pressure on low-end devices.

Conclusion: do not adopt the RFC's illustrative mining parameters for mobile Lite.

### Candidate C — custom or hybrid memory-hard hash

Advantages:
- Parameters could be tailored to a chosen device profile.

Limitations:
- A new construction or parameterization creates cryptographic and consensus risk.
- Device-specific parameter variants can fragment consensus and create verification complexity.
- No custom construction should be invented merely to claim ASIC resistance.

Conclusion: reject a bespoke hash for V1 unless independent cryptanalysis and a compelling, reproducible benefit justify it.

## 3. Provisional recommendation

Use **standard SHA-256 proof-of-work as the V1 reference candidate**, subject to prototype benchmarks and security review. This is a provisional direction, not a final protocol freeze.

The candidate work digest should be computed over an unambiguous canonical encoding that binds at least:
- chain ID and protocol version;
- epoch and work-challenge identifier;
- parent/checkpoint context as specified by consensus;
- miner payout identifier;
- nonce and any required work sequence fields.

Use explicit domain separation and a fixed byte order. The exact encoding and whether the construction uses one or two SHA-256 applications must be frozen with test vectors before implementation.

The verifier must independently validate the canonical header, challenge freshness, epoch, target, and digest. The client scheduler's CPU, battery, thermal, and device information must never affect proof validity.

## 4. Mobile participation and fairness

The goal is to make participation possible on weak phones, not to claim that all devices have equal hash rate.

- Lite mode limits resource use and therefore may find fewer valid proofs than faster hardware.
- Do not introduce device-model reward multipliers; they are easy to spoof and undermine deterministic verification.
- Do not promise ASIC resistance or equal mining rewards across phones and specialized hardware.
- Evaluate whether mining rewards remain meaningfully accessible to mobile participants under realistic network hash-rate distributions.
- Keep validator/delegation and network-service rewards separate from BDAGHASH work rewards as already specified in the project design.
- If specialized hardware makes mobile mining economically meaningless, revisit the incentive model rather than making unsupported fairness claims.

## 5. Required prototype and gates

Before freezing the algorithm:
1. Implement a small standalone SHA-256 PoW reference prototype with canonical test vectors.
2. Test deterministic outputs and target-boundary cases.
3. Test nonce-range partitioning, interruption, stale challenge rejection, and duplicate/replay rejection.
4. Benchmark CPU, incremental memory, battery, and thermal behavior on low-end Android and supported iPhones.
5. Compare general-purpose CPU performance with available GPU/ASIC performance evidence; document the limits of the comparison.
6. Review difficulty adjustment, timestamp manipulation, pool centralization, and work-replay risks.
7. Obtain independent cryptographic and consensus review.

No mainnet use until all consensus-critical encoding, target rules, test vectors, implementation, and independent review gates pass.

## 6. Sources

- IETF RFC 9106, *Argon2 Memory-Hard Function for Password Hashing and Proof-of-Work Applications*: https://www.rfc-editor.org/rfc/rfc9106
