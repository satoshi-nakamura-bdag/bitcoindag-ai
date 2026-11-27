# BDAGHASH Candidate-0 — Mathematical Work Function V1

**Status:** experimental candidate specification for a non-production prototype. Not a selected consensus algorithm and not security-reviewed.
**Parent design:** `BDAGHASH_ORIGINAL_CONSTRUCTION_SPEC_V1.md`
**Primitive:** SHA-256, used as a standardized primitive; the composition below is still novel and requires cryptanalysis.
**Purpose:** make the first candidate precise enough to implement and attack.

## 1. Design hypothesis

Candidate-0 uses:
1. A challenge-specific, sequentially generated memory table.
2. A nonce-specific sequence of dependent pseudorandom table reads.
3. A final digest checked against a target.

The table is shared by all miners for one epoch challenge and can be cached by a verifier. It is not bound to a miner's nonce, allowing a miner to amortize table construction over many nonce attempts. The nonce walk is bound to the miner's payout identifier.

**Important:** this construction is a testable hypothesis, not proven memory-hardness or ASIC resistance. In particular, sequential table generation, checkpointing, table compression, partial storage, and external-memory ASIC designs must be attacked.

## 2. Constants for the first experiment

These are prototype parameters only. Do not place them in consensus or mainnet configuration.

| Symbol | Candidate-0 value | Meaning |
|---|---:|---|
| B | 32 bytes | table block size |
| N | 1,048,576 | number of table blocks |
| W = B × N | 32 MiB | table payload size |
| R | 1,024 | dependent reads per nonce attempt |
| index width | 64 bits | little-endian integer reduced modulo N |
| digest | 32 bytes | SHA-256 output |
| nonce | 64 bits | little-endian unsigned integer |

The 32 MiB table payload leaves nominal headroom under the 48 MiB incremental Lite target for state, buffers, and runtime overhead. Actual resident memory must be measured; the payload size alone does not prove the target is met.

## 3. Canonical encodings

All fixed-width integers are unsigned little-endian. Hash inputs are concatenations of exact byte strings; no implicit text encoding, NUL termination, variable-width integer, or platform-native struct layout is permitted.

Domain labels are the exact ASCII bytes shown below, without a trailing NUL.

Define the public epoch context:

`C = chain_id[32] || protocol_version[u32] || epoch[u64] || challenge_id[32] || checkpoint_hash[32]`

where:
- `chain_id` is the fixed 32-byte network identifier;
- `protocol_version` is the BDAG protocol version;
- `epoch` is the consensus-defined work epoch;
- `challenge_id` is a fresh 32-byte value derived by consensus, not chosen privately by an individual miner;
- `checkpoint_hash` is the canonical finalized checkpoint context.

Define `payout_id[32]` as the canonical reward destination identifier. Its exact address-to-identifier mapping must be specified by the wallet/address specification before consensus use.

## 4. Challenge seed and table construction

First derive:

`seed = SHA256("BDAGHASH/SEED/V1" || C)`

Initialize the table:

`T[0] = SHA256("BDAGHASH/TABLE0/V1" || seed || LE64(0))`

For each `i = 1 ... N-1`:

`T[i] = SHA256("BDAGHASH/TABLE/V1" || seed || LE64(i) || T[i-1])`

The table is a sequential hash chain expanded into N fixed-size blocks. The exact table is deterministic for C and is identical for every miner and verifier in the same epoch context.

A client may build the table incrementally and pause between bounded slices. It must not submit a proof until the table is complete and the current epoch context remains valid.

## 5. Nonce-specific dependent walk

For a candidate nonce, initialize:

`state[0] = SHA256("BDAGHASH/START/V1" || seed || payout_id || LE64(nonce))`

For each step `j = 0 ... R-1`:

1. Compute:
   `q = SHA256("BDAGHASH/INDEX/V1" || state[j] || LE64(j))`
2. Interpret the first 8 bytes of q as unsigned little-endian integer `x`.
3. Set:
   `index = x mod N`
4. Read `word = T[index]`.
5. Update:
   `state[j+1] = SHA256("BDAGHASH/STEP/V1" || state[j] || word || LE64(j))`

The next index depends on the prior state, so the walk is sequentially dependent. This does not prevent all parallelism: independent nonce attempts can still run in parallel and must be benchmarked.

## 6. Final digest and proof

Compute:

`digest = SHA256("BDAGHASH/FINAL/V1" || seed || payout_id || LE64(nonce) || state[R])`

Candidate proof encoding:

`proof = version[u32] || epoch[u64] || challenge_id[32] || payout_id[32] || nonce[u64] || digest[32]`

The proof contains no miner-supplied table, index list, or arbitrary allocation length. The verifier derives the context from the block/consensus state, checks the proof fields match that context, obtains or builds the epoch table, recomputes the walk, and checks the recomputed digest equals the supplied digest.

The consensus target check is:

`OS2IP_BE(digest) <= target`

where `OS2IP_BE` interprets the 32-byte digest as an unsigned big-endian integer. The target encoding, retarget rules, timestamp rules, and work/reward accounting are not defined here.

## 7. Verification and caching

A verifier:
1. Rejects malformed or non-canonical proof lengths immediately.
2. Checks version, epoch, challenge ID, payout ID format, and checkpoint context.
3. Retrieves the deterministic table for the current epoch from a bounded cache, or builds it once.
4. Recomputes all R dependent reads and the final digest.
5. Checks digest equality and the consensus target.

A verifier must never trust a miner-provided table or digest without recomputation. Cache entries are keyed by the full canonical C and discarded when no longer needed under the epoch retention policy.

**Cost concern:** the first proof for an epoch can require building N sequential SHA-256 blocks. This may be expensive for low-resource full nodes. Measure epoch-table build time and define a safe cache lifecycle before considering consensus integration. A malicious stream of distinct contexts must not force unbounded cache growth.

## 8. Required adversarial implementations

Build and benchmark all of the following against the honest full-table miner:

A. **Full-table miner:** stores all N blocks and performs the R-step walk.

B. **Checkpoint miner:** stores every k-th table block and recomputes intermediate chain blocks when a requested index is needed.

C. **Low-memory recomputation miner:** stores a small number of checkpoints and recomputes table segments on demand.

D. **Compressed-table miner:** tests lossless compression and any practical structured representation.

E. **External-memory miner:** models DRAM/HBM bandwidth, latency, and energy.

F. **Parallel miner:** runs independent nonce walks concurrently and pipelines table reads.

The critical metric is not just peak RAM. Compare valid attempts per second and joules per valid attempt at equal hardware cost, while recording memory capacity, bandwidth, latency, and area assumptions. If a low-memory attacker gets a modest slowdown, the construction may fail its memory-hardness objective.

## 9. Mobile and verifier acceptance tests

- Measure actual incremental RSS, not only allocated table bytes.
- Test on a physical low-end Android device before raising R or N.
- Measure table build time, walk time, CPU, battery/energy, and thermal behavior separately.
- Verify pause/resume never changes table bytes or proof results.
- Confirm two independent implementations produce byte-identical table blocks and digests.
- Fuzz proof parsing and test stale, replayed, cross-chain, wrong-payout, wrong-epoch, and target-boundary cases.
- Measure worst-case verifier cost for a new epoch and for cached proofs.
- Keep the Lite incremental memory target <= 48 MiB as a hard experimental gate.

## 10. Known weaknesses and open questions

1. **Sequential table generation is not a security proof.** Checkpointing may reduce memory at a time penalty that is economically acceptable.
2. **ASICs can use external memory.** The real question is cost and energy per valid proof, not whether a chip contains the full table on-die.
3. **R=1,024 is arbitrary.** It is a starting benchmark parameter, not a secure or optimal value.
4. **N=1,048,576 is arbitrary.** A 32 MiB table may be too small to constrain specialized hardware.
5. **SHA-256 composition needs review.** Using a standardized primitive does not automatically make the overall construction secure.
6. **Epoch context lifecycle is unresolved.** Challenge changes must prevent precomputation while allowing practical table generation and cache reuse.
7. **Nonce search economics are unresolved.** Difficulty and block timing must be designed independently and tested against grinding and timestamp manipulation.
8. **Mobile miners may still be economically uncompetitive.** Low resource caps reduce the rate of attempts; no equal reward promise is made.

Reject Candidate-0 if a reduced-memory strategy achieves an unacceptable cost/energy advantage, if verifier epoch setup is too expensive, or if low-end devices cannot build and use the table within the product limits.

## 11. Status and next gate

**Specified:** a deterministic candidate work function, initial parameter values, canonical proof fields, and a reference verification procedure.

**Not established:** cryptographic security, meaningful ASIC resistance, fairness, acceptable mobile performance, or safe consensus economics.

**Next gate:** implement Candidate-0 and its checkpoint/recomputation attackers as isolated C17 benchmarks with test vectors. Do not integrate it into block validation, mining rewards, testnet, or mainnet until the benchmark and independent-review gates pass.
