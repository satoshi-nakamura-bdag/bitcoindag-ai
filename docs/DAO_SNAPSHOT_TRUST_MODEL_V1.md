# DAO Snapshot Trust Model V1

**Status:** Design specification; not production implementation.

## 1. Security objective

DAO voting power MUST be derived from an authenticated, deterministic ledger snapshot. A vote submission MUST NOT accept a caller-supplied voting-power amount. The current prototype API, `dao_vote_cast(..., snapshot_power, ...)`, is therefore explicitly considered unsafe for production and must not be exposed through a network or wallet API.

## 2. Snapshot identity

A snapshot is identified by all of the following fields:

- chain/network identifier;
- finalized checkpoint height;
- ledger state root at that checkpoint;
- snapshot algorithm/version;
- snapshot commitment/root;
- total eligible voting power.

The snapshot height must be at or before proposal creation and must be fixed for the proposal lifetime. Nodes must reject a proposal if they cannot verify that the snapshot commitment is derived from the canonical finalized ledger state.

## 3. Eligible voting power

The snapshot builder derives eligible power from consensus ledger state, not from user-provided values. The V1 policy must specify, before implementation:

- which BDAG balances qualify;
- treatment of locked, vesting, treasury, exchange-custody and protocol-controlled balances;
- delegation semantics and undelegation timing;
- treatment of validator/operator-controlled balances;
- integer units and overflow behavior.

All calculations use integer base units. Floating-point arithmetic is prohibited.

## 4. Delegation and double-counting

For each snapshot, every eligible base unit may contribute to at most one voting identity. The snapshot builder must resolve delegation deterministically, reject cycles or define a deterministic cycle rule, and ensure that delegating power does not also leave that power counted to the delegator. The chosen policy must be versioned and committed into the snapshot algorithm identifier.

## 5. Deterministic construction

Every validating node must obtain the same result from the same finalized ledger state and algorithm version. The builder must:

1. enumerate eligible accounts from canonical ledger state;
2. resolve delegation using the specified deterministic rules;
3. aggregate voting power with checked integer arithmetic;
4. sort entries by canonical account identifier;
5. reject duplicate identities and zero/invalid entries;
6. calculate the total and a cryptographic commitment over a canonical encoding;
7. compare the resulting commitment with the value committed by the node's authenticated state.

The concrete hash, encoding, account identifier format and proof strategy must be selected alongside the ledger design. They are not silently assumed by this document.

## 6. Vote API requirements

The production vote API should accept a proposal identifier, voter identity, choice and transaction context only. It must resolve the voter's power internally from the proposal's immutable snapshot reference. It must reject:

- unknown or unverified snapshot references;
- voters absent from the snapshot;
- duplicate votes;
- votes outside the proposal's voting window;
- inconsistent snapshot height/root/version;
- arithmetic overflow or totals exceeding snapshot total power.

A node must never trust a `snapshot_power` field supplied by a remote peer, wallet or API caller.

## 7. Snapshot availability and pruning

Snapshot data must remain available for at least the full voting, challenge, audit and dispute-retention period. Pruning rules must preserve enough authenticated data to reproduce and audit every finalized DAO decision.

## 8. Required tests before integration

- forged caller-supplied voting power is impossible through the public vote API;
- account absent from snapshot cannot vote;
- snapshot root mismatch is rejected;
- non-finalized or wrong-height snapshot is rejected;
- duplicate vote is rejected;
- delegation cannot double-count power;
- delegation cycle handling is deterministic;
- locked/ineligible balances are excluded according to the adopted policy;
- integer overflow and total-power mismatch are rejected;
- all nodes produce byte-identical snapshot commitments from the same state.

## 9. Integration gate

This specification does not create an authenticated snapshot by itself. The current repository does not yet provide the production ledger/state-root interface required to authenticate snapshots. Implementation must therefore wait until the canonical ledger state, finalized checkpoint interface, cryptographic hashing/encoding rules and delegation policy exist.

Until that gate is met, the current DAO treasury remains a local prototype only. It must not be described as secure on-chain governance or used to authorize real BDAG transfers.
