# DAO Treasury Native Module V1 — Architecture & State-Machine Specification

Status: Design draft only. Not executable code, deployed contracts, a security audit, or mainnet approval.
Network: BitcoinDAG AI (BDAG)
Core implementation language: ISO C17
Execution model: deterministic native state-transition module; no EVM/Solidity assumption in V1.

## 1. Architectural decision

BitcoinDAG AI is designed as an independent BlockDAG network with C17 core software. An EVM-compatible virtual machine has not been selected or specified. Therefore V1 should model treasury governance as a narrowly scoped native protocol module, not pretend that Solidity contracts can run on the network.

The module processes explicitly defined, signed BDAG transactions and deterministic state transitions. Every validating node must compute the same result from the same finalized pre-state and ordered transaction input.

This is an architecture proposal. Integration with the actual transaction format, account model, storage engine, and consensus execution pipeline remains future engineering work.

## 2. Authority boundaries

The module may:
- hold and account for a separately funded DAO treasury balance;
- register proposals and immutable proposal payload hashes;
- record snapshot-based votes and delegation state;
- determine proposal outcomes from published parameters;
- enforce timelocks and proposal-specific spending limits;
- authorize bounded treasury transfers to specified recipients;
- record grant milestones and payment identifiers if those records are included in the adopted transaction model;
- pause new treasury outflows under a narrowly scoped emergency procedure.

The module must not:
- mint BDAG or change the 21,000,000 BDAG supply cap;
- draw funds from community or other allocations without an explicit authorized funding transaction;
- change DAG-BFT validator membership, voting power, locks, rounds, or finalized checkpoints;
- halt consensus or ordinary transfers;
- freeze, confiscate, or reverse ordinary user balances;
- rewrite finalized history;
- execute arbitrary native code, scripts, or external contract calls;
- treat AI recommendations, validator signatures, or off-chain reviewer opinions as DAO votes.

## 3. Funding and accounting model

The only proposed funding source is a separately approved sub-allocation from the existing 3,150,000 BDAG Community allocation. The treasury amount, funding schedule, and custodian/account model remain undecided.

The module must maintain distinct values:
- treasury balance: actual spendable BDAG held by the treasury account;
- committed total: approved but unpaid liabilities;
- reserved total: amounts explicitly reserved under an approved policy;
- paid total: cumulative finalized outgoing transfers;
- available balance: checked result of balance less commitments and reserves.

All values use integer base units (1 BDAG = 100,000,000 base units). Floating-point arithmetic is prohibited. Every addition, subtraction, multiplication, percentage calculation, and conversion must use checked arithmetic and reject overflow/underflow.

Budget category ratios are provisional: grants 30%, protocol/ecosystem 25%, security 20%, community/education 15%, emergency reserve 10%. The ratios do not create funds. Rounding policy and the handling of any remainder must be deterministic and specified before activation.

## 4. Logical module components

1. Treasury ledger: tracks deposits, commitments, finalized payments, reserves, and available balance.
2. Proposal registry: stores proposal ID, immutable payload hash, author, recipient, asset, amount, category, review window, snapshot checkpoint, and lifecycle status.
3. Voting engine: applies the adopted snapshot, eligible voting power, delegation, quorum, approval, and tie rules.
4. Timelock queue: schedules approved actions for execution no earlier than the required delay.
5. Execution gate: validates proposal status, payload hash, destination, amount, category budget, available balance, pause state, and one-time execution marker.
6. Grant milestone registry: tracks approved deliverables, reviewer attestations, acceptance state, and tranche payment references.
7. Emergency spending pause: blocks new treasury outflows only, subject to the approved guardian threshold, expiry, and renewal rules.
8. Audit event log: emits deterministic records for every state-changing operation.

These are logical components; they may be implemented as one C17 module with separated functions and state structures.

## 5. Core state objects

The eventual implementation should define fixed-width, versioned structures for at least:

### TreasuryState
- module version;
- treasury account identifier;
- actual balance;
- total committed amount;
- total reserved amount;
- cumulative paid amount;
- category budgets and category commitments;
- emergency pause status and expiry;
- monotonically increasing event/sequence number.

### Proposal
- unique proposal ID;
- immutable payload hash;
- proposer identifier;
- recipient;
- requested amount in base units;
- category;
- proposal class;
- creation checkpoint;
- review start/end;
- snapshot checkpoint;
- voting start/end;
- quorum and approval parameters version;
- vote totals;
- timelock unlock checkpoint/time rule;
- lifecycle status;
- execution/payment identifier.

### VoteRecord
- proposal ID;
- voter or delegate identifier;
- snapshot voting power;
- choice (for, against, abstain);
- unique nullifier or equivalent one-vote marker.

### GrantRecord
- grant ID and proposal ID;
- approved ceiling;
- milestone IDs and acceptance criteria hashes;
- milestone states;
- paid amount and remaining commitment;
- evidence references;
- closeout status.

The exact serialization, hash algorithm, identifiers, and account representation must be selected consistently with the network protocol before implementation.

## 6. Proposal lifecycle state machine

Allowed high-level transitions:

SUBMITTED -> REVIEW -> VOTING -> APPROVED -> TIMELOCKED -> EXECUTABLE -> EXECUTED

Terminal or alternative states:
- REJECTED
- EXPIRED
- CANCELLED
- DISPUTED

Rules:
- A proposal payload becomes immutable once the review period starts.
- Material edits require a new proposal ID and fresh review/voting.
- Only a proposal that meets its published quorum and approval conditions can become APPROVED.
- A failed or expired proposal can never enter the execution queue.
- An approved proposal enters TIMELOCKED until the exact delay rule is satisfied.
- The execution gate rechecks all invariants immediately before transfer.
- EXECUTED is final for that proposal ID; replay attempts are rejected.
- Cancellation after approval follows an explicit rule and must not permit arbitrary destruction of valid commitments.

## 7. Voting and snapshot rules

The module must consume a finalized snapshot checkpoint selected before voting opens. It must not use unfinalized DAG state to calculate voting power.

V1 baseline from the voting design draft:
- one eligible BDAG equals one voting unit at the snapshot;
- direct voting or delegation, never both for the same voting units;
- delegation is non-recursive;
- delegation changes after the snapshot do not affect the active proposal;
- one vote per voting unit, enforced by deterministic accounting or cryptographic nullifier design.

Before implementation, specify treatment of exchange, treasury, vesting, locked, protocol-owned, and inaccessible balances. Do not silently infer eligibility.

Quorum denominator, abstention treatment, tie behavior, concentration limits, and exact approval calculations must be fixed in a versioned parameter set. Values in earlier documents are test proposals, not final consensus constants.

## 8. Treasury execution invariants

Every outgoing transfer must satisfy all of the following:
1. The proposal is approved and its timelock has expired.
2. The executed payload hash matches the proposal payload hash.
3. The recipient and amount match the approved payload exactly.
4. The proposal has not already been executed or cancelled.
5. The treasury is not paused for outflows.
6. The category has sufficient uncommitted budget.
7. The treasury has sufficient available balance.
8. Arithmetic checks pass without overflow or underflow.
9. The transfer is authorized by the protocol's adopted execution policy.
10. A unique payment identifier is recorded atomically with the transfer.

No arbitrary call target, arbitrary bytecode, or unrestricted treasury script is permitted in V1. Treasury transfers are limited to the native BDAG asset until any additional asset model is explicitly specified and audited.

## 9. Multi-signature execution model

The prior governance design proposes independent multi-signature or threshold-signature authorization, but the exact cryptographic scheme and signer threshold remain undecided.

The native module must not invent cryptographic verification. It must call a reviewed, protocol-approved signature-verification interface with canonical message encoding and domain separation.

Signer keys must be separate from DAG-BFT validator keys. Validator status alone must not authorize treasury spending. Key rotation, signer recovery, threshold changes, and signer compromise handling require explicit state transitions and tests.

If the eventual chain execution model verifies transaction signatures before module execution, the treasury authorization must still be cryptographically bound to the proposal ID, payload hash, amount, recipient, chain ID, and module version to prevent replay across proposals or networks.

## 10. Timelock and emergency pause

Timelock:
- execution cannot occur before the approved delay has elapsed;
- the delay class and start reference are committed to the proposal;
- no administrator may shorten a live timelock;
- any extension follows a published rule and is recorded.

Emergency pause:
- pauses treasury outflows only;
- cannot pause consensus, ordinary transfers, or user balances;
- has a maximum duration and expires automatically unless renewed;
- requires a distributed guardian threshold and a public reason code;
- cannot change votes or proposal results;
- resume follows a documented recovery procedure.

Guardian membership, threshold, maximum duration, and renewal rules remain unresolved parameters.

## 11. Determinism and C17 implementation requirements

- No floating-point operations in consensus-critical state transitions.
- No dependence on local wall-clock time; use finalized chain height/checkpoint or a deterministic consensus time rule.
- No nondeterministic iteration order, locale, environment variable, or external API result.
- Fixed-width integer types and checked arithmetic.
- Canonical serialization and domain-separated hashing.
- Explicit bounds on proposal text, arrays, milestones, and event payload sizes.
- Validate all indices, enum values, lengths, and state transitions.
- Reject malformed or unknown module versions safely.
- State updates must be atomic: either all related ledger and audit changes commit, or none do.
- No hidden mutable global state.
- No network, filesystem, or AI inference inside deterministic transition functions.

## 12. Required test plan

### Unit and property tests
- every legal and illegal proposal-state transition;
- snapshot consistency and vote duplication;
- delegation direct/delegate double-counting;
- quorum and approval boundaries;
- overflow and underflow on all accounting paths;
- percentage rounding and category-budget conservation;
- payload mutation and proposal-ID replay;
- timelock boundary conditions;
- insufficient balance and over-commit prevention;
- duplicate payment identifier rejection;
- pause, expiry, renewal, and resume edge cases;
- malformed serialization and oversized inputs.

### Adversarial and integration tests
- whale concentration and Sybil splitting simulations;
- malicious proposal and recipient substitution attempts;
- compromised signer and threshold-signature failure;
- inconsistent node-state detection;
- deterministic replay across architectures and compiler settings;
- crash/restart around atomic treasury transfer;
- indexer/dashboard reconciliation with canonical state;
- fuzzing, sanitizers, static analysis, and independent security review.

A passing CI suite is necessary but does not prove economic resistance, cryptographic security, or protocol safety.

## 13. Implementation phases

Phase 0 — Protocol decisions: finalize account model, transaction format, snapshot semantics, cryptography, deterministic time, and module versioning.

Phase 1 — Pure C17 state-machine prototype: implement isolated deterministic transitions and tests, without connecting to live funds.

Phase 2 — Testnet integration: integrate signed transaction types and persistent state; test reorg/finality boundaries and node-to-node deterministic agreement.

Phase 3 — Independent audit: review state machine, cryptography, accounting, storage atomicity, and adversarial governance assumptions.

Phase 4 — Limited treasury pilot: only after a separate treasury amount and funding transaction are approved; use strict spending caps and monitored operations.

Phase 5 — Production activation: only after audits, testnet evidence, operational recovery drills, and explicit governance approval.

## 14. Open decisions before coding

1. Exact DAO treasury amount, source transaction, and funding schedule.
2. Native account model and whether the treasury is a dedicated protocol account.
3. Canonical transaction types and serialization.
4. Snapshot eligibility and lock-up policy.
5. Final voting thresholds, quorum denominator, and concentration controls.
6. Signature scheme, signer threshold, rotation, and recovery.
7. Deterministic timelock clock and pause guardian policy.
8. Category rounding and commitment accounting rules.
9. Whether grants and milestone attestations are on-chain fields or references to signed off-chain evidence.
10. Whether the module is consensus-critical from genesis or activated by a versioned protocol upgrade.

## 15. Assurance and regulatory note

This is a design draft, not an implementation, deployed smart contract, audit, legal opinion, or regulatory certification. It does not establish MiCA or US compliance. Legal classification and obligations depend on actual entities, services, custody, governance, distribution, and jurisdictions. Obtain specialist legal review and independent security audits before production use.

---
End of design draft.
