# BitcoinDAG AI — Consensus Specification V1.1 (Design Draft)

**Status:** proposed protocol design; not implemented, audited, or approved for mainnet.
**Version:** 1.1
**Core language:** ISO C17

This document turns the project's hybrid BlockDAG + BDAGHASH + validator-finality direction into a reviewable design. It deliberately does not claim that a new consensus algorithm has been proven safe.

## 1. Design decision

Use a **DAG data plane with BFT checkpoint finality**:

- The BlockDAG is the data-availability and candidate-block layer. Multiple valid blocks may be produced concurrently.
- BDAGHASH is a bounded, verifiable work-contribution mechanism used for mining accounting and rewards. A work proof alone does not finalize transactions and does not give its holder validator voting power.
- A deterministic ordering function converts eligible DAG blocks into an ordered checkpoint proposal.
- A bonded validator set runs a well-studied, Tendermint/CometBFT-style propose, prevote, and precommit protocol over checkpoint proposals. The implementation must follow a reviewed specification and test vectors; this project must not improvise a new BFT state machine.
- A checkpoint becomes final only with a valid commit certificate representing more than two-thirds of the active validator voting power, subject to the selected BFT protocol's locking and round-change rules.

This is a design direction, not a claim that CometBFT code or its security properties have already been integrated.

## 2. Roles and authority

### 2.1 BDAGHASH miners

Miners construct and submit candidate DAG blocks and/or work receipts according to the eventual block format; provide independently verifiable proofs against the epoch's published work target and domain; and receive mining rewards only after work and reward eligibility are validated.

A mining proof must bind the chain ID, protocol version, epoch, miner payout identifier, parent references, and exact work challenge. It must use canonical byte encoding and a domain-separated hash. It cannot create BDAG beyond monetary issuance rules, and grants no BFT vote or authority to override a finalized checkpoint.

The exact BDAGHASH construction, target adjustment, energy profile, ASIC-resistance claims, and work-receipt format remain open. No claim of zero CPU use is permitted.

#### Mobile-first mining requirement (priority)

BDAGHASH must be designed and benchmarked for low-end mobile devices as a first-class requirement, not as an optional optimization.

- **Lite is the default mode** on supported mobile clients. It must use a conservative, configurable CPU and memory budget.
- Background mining may run only with explicit user opt-in and only within operating-system background-execution rules. The client must not attempt to bypass platform power or thermal controls.
- Mining must automatically pause when the device exceeds a configured thermal limit, enters a critical battery state, or reaches the user's battery threshold. It must resume only when conditions are safe and the user's settings permit it.
- Balanced and Performance modes may be offered as opt-in choices, but must never silently override Lite or the user's limits.
- The client must expose mining status, estimated resource use, pause reason, and controls to stop mining immediately.
- Work difficulty and reward accounting must remain protocol-verifiable and deterministic. Device class must not create an unbounded reward advantage; any normalization or participation policy must be specified before launch.
- Acceptance requires repeatable benchmarks on representative low-end Android and iPhone devices, including CPU, peak memory, battery drain, thermal behavior, background suspension, and recovery after interruption.
- No promise of zero CPU use, zero battery use, or support for every old phone is permitted. Minimum supported device profiles and measurable resource budgets must be published after testing.

This mobile-first requirement is a design priority; it is not yet implemented or benchmarked.


### 2.2 DAG peers and block producers

Any peer may relay valid blocks. A candidate block is not trusted because its producer is known or popular. Every node independently checks canonical encoding and size limits; parent references and ancestry rules; transaction syntax, signatures, input availability, duplicate-spend constraints against the applicable branch context; work proof validity and epoch rules; and protocol resource limits.

Invalid blocks are rejected and never enter a checkpoint proposal.

### 2.3 Validators

Validators bond stake and participate in an epoch-based active set. Their voting power is derived only from the protocol's bonded-stake rules, not from BDAGHASH work.

The protocol must define minimum bond, voting-power concentration limits, delegation limits, activation and unbonding delays, deterministic validator-set snapshots, key rotation and proof-of-possession, evidence rules, narrowly defined slashable offenses, and recovery procedures.

Open participation means anyone meeting the same published requirements may apply; it does not mean anonymous identities receive votes without economic or operational controls.

## 3. Logical data structures

All integers use fixed-width, explicitly sized encodings. All hashes and signatures are domain-separated and bind the network identifier.

### 3.1 Candidate DAG block

A candidate block contains at minimum: protocol version and chain ID; epoch and slot/sequence metadata; unique block hash; one or more parent block hashes subject to bounded parent-count rules; transaction list or transaction commitments; BDAGHASH work receipt or reference; producer payout identifier; timestamp hint (never the sole ordering authority); payload commitment and encoding version.

Exact field widths, byte order, maximum sizes, and hash/signature algorithms must be fixed in a separate serialization and cryptography specification before interoperability testing.

### 3.2 Checkpoint proposal

A checkpoint proposal contains chain ID, protocol version, checkpoint height and BFT round; previous finalized checkpoint hash; validator-set identifier; ordered list/root of DAG blocks selected for this checkpoint; deterministic ordered transaction commitment; resulting state root and UTXO commitment; reward/fee accounting commitment; proposer identity and signature.

The checkpoint must be reproducible by every validating node from the finalized parent state and referenced valid DAG data.

### 3.3 Votes and certificate

Every vote binds at least the chain ID, protocol version, checkpoint height, round, step, validator-set ID, and proposal/checkpoint hash.

A commit certificate contains validator identities, signatures, and voting power needed to verify a greater-than-two-thirds quorum under the exact active-set snapshot. Duplicate or conflicting votes are retained as evidence.

## 4. Deterministic DAG selection and transaction ordering

The V1 design uses **checkpoint batches** to prevent different nodes from independently finalizing incompatible DAG histories.

1. A node accepts candidate blocks only after full local validation.
2. A checkpoint proposal may reference only blocks whose required parents are known and valid, and whose ancestry is compatible with the previous finalized checkpoint.
3. The proposal builder selects eligible blocks using a deterministic eligibility window and deterministic tie-break rule. Wall-clock timestamps are not sufficient.
4. The proposal builder derives a deterministic topological order. Among simultaneously eligible blocks, ties are resolved by lexicographic block hash (or another single rule fixed in the serialization spec).
5. Transactions are traversed in that block order. A transaction already included earlier in the batch is ignored as a duplicate. Conflicting spends are resolved by the first valid transaction in the deterministic order; later conflicts are rejected from that checkpoint and may be resubmitted only if still valid.
6. Every node independently recomputes the selected block set, order, transaction order, and state root. A mismatch invalidates the proposal.

The precise eligibility window, parent-closure rule, orphan handling, and tie-break algorithm are consensus-critical and must be frozen with test vectors before implementation. This draft establishes the required determinism, not final parameter values.

## 5. BFT checkpoint finality

Use a reviewed Tendermint/CometBFT-style state machine for each checkpoint:

1. **PROPOSE:** the round proposer broadcasts one valid checkpoint proposal.
2. **PREVOTE:** validators independently validate the proposal and vote for it or nil, following the protocol's lock rules.
3. **PRECOMMIT:** validators precommit only according to the selected BFT protocol's rules and any valid two-thirds prevote certificate.
4. **COMMIT:** a checkpoint is final only after a valid greater-than-two-thirds precommit certificate for the same checkpoint under the same validator-set snapshot.

The implementation must include round/height locking and unlock conditions exactly as specified by the selected protocol; signed nil votes and timeouts; proposer rotation and deterministic round changes; duplicate-vote/equivocation evidence; validator-set changes activated only at defined checkpoint/epoch boundaries; persistent safety-critical signing state to prevent conflicting votes after restart; and replay protection and chain-ID separation.

A simple greater-than-two-thirds signature check without the full BFT locking, timeout, and round-change state machine is insufficient.

## 6. Safety and liveness assumptions

### Safety target

Assuming fewer than one-third of active voting power is Byzantine, cryptographic signatures are secure, validator signing state is correctly persisted, and the selected BFT protocol is implemented correctly, two conflicting checkpoints at the same height must not both become final.

### Liveness target

Progress requires the network and validator set to eventually satisfy the synchrony and participation assumptions of the selected BFT protocol. During a severe partition or prolonged validator outage, the network may halt finalization rather than finalize conflicting histories.

The network must prefer safety over availability when quorum cannot be established.

## 7. Monetary and reward boundary

- Consensus accounting uses integer base units only: 100,000,000 base units per BDAG.
- The total of genesis balances plus all future mintable rewards must never exceed 2,100,000,000,000,000 base units.
- BDAGHASH rewards and validator/delegation rewards are separate accounting categories.
- No reward is paid for an invalid block, invalid work receipt, duplicate work, or work outside the applicable epoch.
- Reward issuance must be deterministic and included in the checkpoint state transition.
- The existing 21,000,000 BDAG allocation table is an allocation plan, not yet a complete genesis distribution or emission schedule. Genesis issuance, vesting, annual reduction arithmetic, reserve authority, and unclaimed rewards remain unresolved.

## 8. Failure and adversarial cases to test

The simulator and test suite must cover network partitions and delayed/reordered messages; proposer and validator crashes/restarts; Byzantine proposers sending different proposals to different peers; equivocation and duplicate votes; less-than-one-third and at-least-one-third Byzantine voting-power scenarios; stale, missing, duplicated, and incompatible DAG parents; conflicting transactions and double-spend attempts across parallel blocks; malformed and oversized messages, invalid signatures, replayed messages; validator-set changes at epoch boundaries; state-root disagreement and corrupted snapshots; and work-proof replay, duplicate work, and difficulty-boundary attacks.

## 9. Implementation sequence

1. Freeze canonical serialization, hash domains, and cryptographic primitives.
2. Build a deterministic DAG/checkpoint simulator with no networking.
3. Add a reference BFT state-machine model and adversarial message scheduler.
4. Generate golden test vectors for block selection, ordering, state roots, votes, and certificates.
5. Implement narrow C17 interfaces only after the model passes safety tests.
6. Add fuzzing, sanitizers, static analysis, reproducible builds, and independent review.
7. Only then integrate P2P networking and a public testnet.

## 10. Explicitly not approved yet

This draft does not finalize the exact BDAGHASH hash construction or work difficulty; whether miners submit full blocks or separate work receipts; block/slot cadence, payload limits, and DAG parent limits; the exact DAG eligibility window and conflict policy parameters; cryptographic algorithms and address formats; validator bond amounts, delegation limits, unbonding, and slashing parameters; exact BFT implementation/library and version; genesis balances, vesting, and issuance schedule.

No mainnet launch, security guarantee, throughput target, or energy claim follows from this design draft.
