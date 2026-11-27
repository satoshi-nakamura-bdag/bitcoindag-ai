# BitcoinDAG AI Ledger Storage and Voting Eligibility Design V1

Status: design proposal only. This document does not implement persistence, authenticated state roots, consensus finality, or DAO voting integration.

## 1. Goals

- Define a deterministic, versioned on-disk representation for the C17 ledger prototype.
- Make interrupted writes recoverable without silently accepting partial state.
- Reject malformed, truncated, oversized, duplicate, or semantically invalid state files.
- Separate spendable balances from voting eligibility. An account-level boolean must never grant voting power independently of its balance.
- Keep cryptographic commitments and consensus authentication out of scope until a reviewed cryptographic provider and finalized-checkpoint interface exist.

## 2. Storage file format

Use a binary format with explicit byte order and fixed-width integers. Do not serialize C structs directly: padding, alignment, and host endianness are not stable.

Proposed header fields, in this order:
1. 8-byte magic: ASCII `BDAGLEDG`.
2.  uint32 format_version (currently 1), big-endian.
3.  uint32 header_length, big-endian.
4.  uint64 payload_length, big-endian.
5.  uint64 account_count, big-endian.
6.  uint8 genesis_sealed (0 or 1), followed by 7 reserved zero bytes.
7.  uint32 checksum_algorithm (0 = none in the initial prototype; future assigned identifiers require an approved implementation).
8.  uint32 reserved, zero.

Each account record is fixed-width and sorted by ascending account_id:
- uint64 account_id, big-endian; nonzero.
- uint64 balance in base units, big-endian.
- uint8 account_flags; only defined bits may be set.
- 7 reserved zero bytes.

Version 1 account flags must not contain a voting-eligibility bit. Voting eligibility is derived from snapshot policy, not persisted as an account privilege. Any legacy in-memory voting_eligible field must be treated as transitional and removed from authoritative voting calculations.

The initial implementation may append a non-cryptographic corruption-detection checksum only after choosing and documenting a standard checksum implementation. A checksum detects accidental corruption; it is not authentication and does not prevent malicious file replacement. Never label a checksum a state root or cryptographic proof.

## 3. Validation on load

A loader must:
- Check magic, supported version, exact header length, reserved zero fields, and valid flag values.
- Enforce a configured maximum file size before allocation.
- Check that payload_length exactly matches the file length and record count.
- Enforce account_count <= BDAG_LEDGER_MAX_ACCOUNTS for the current prototype.
- Reject zero IDs, duplicate IDs, unsorted IDs, invalid flags, truncated records, trailing bytes, and arithmetic overflow.
- Build a temporary state and publish it to the caller only after every validation succeeds. On failure, leave the caller's existing state unchanged.
- Verify any checksum only after bounds and lengths are validated.
- Never silently repair, skip, or partially load invalid records.

## 4. Atomic save and crash consistency

The save procedure should:
1. Validate the in-memory state and construct canonical bytes in deterministic account-ID order.
2. Create a uniquely named temporary file in the same directory as the destination, using restrictive permissions.
3. Write all bytes, handling short writes and interruptions.
4. Flush userspace buffers and call the platform durability primitive (for POSIX, fsync the file descriptor).
5. Close and check errors.
6. Atomically rename the temporary file over the destination.
7. On POSIX, fsync the containing directory so the rename is durable.
8. Remove the temporary file on failure where possible; never replace the last known-good file unless the complete write and required sync steps succeeded.

A later implementation must define platform-specific behavior for Windows and Android. Atomic rename guarantees and durability differ by filesystem and platform; tests must run on each supported target. Consider a backup or dual-slot strategy only after crash-recovery semantics are specified.

## 5. Voting eligibility policy boundary

The ledger stores balances and account classifications needed for accounting. It does not decide DAO voting power through a caller-provided boolean or caller-supplied power value.

For a proposal snapshot, the DAO layer must derive power from a finalized, authenticated ledger snapshot and an explicit policy version. At minimum:
- Power is computed in integer base units only.
- A balance can be counted at most once.
- Locked or unvested amounts are excluded until their unlock condition is met at the snapshot checkpoint.
- Delegated power is assigned exactly once; cycles and duplicate delegation paths are rejected.
- Protocol-controlled, treasury, validator-bond, exchange-custody, and other special balances require explicit policy decisions. They are not automatically eligible or ineligible merely because of account type.
- The snapshot is immutable for the proposal lifetime.
- The vote API must not accept voting power or total voting power from the caller.

This V1 design deliberately does not finalize the policy for treasury balances, validator bonds, exchange custody, delegation, or lockups. Those decisions require a separate governance decision before DAO voting can rely on the policy.

## 6. Supply and accounting invariants

- Balances are unsigned integer base units; floating point is forbidden.
- Transfers must conserve total supply.
- Any future mint or burn operation must be an explicit, separately authorized ledger transition and must enforce the protocol's fixed maximum supply of 2,100,000,000,000,000 base units.
- Loading a file must recompute the total balance with overflow checks. A total above the fixed cap is invalid.
- The genesis allocation and future issuance schedule must be reconciled before mint/burn APIs are implemented.

## 7. Test plan

Required tests include:
- Round-trip save/load with deterministic byte-for-byte output.
- Empty, maximum-account, and boundary-value states.
- Truncated header and payload; incorrect lengths; extra trailing bytes.
- Unsupported version, bad magic, nonzero reserved bytes, invalid flags.
- Duplicate, zero, and unsorted account IDs.
- File-size limit and account-count limit.
- Corruption/checksum mismatch (once checksum is implemented).
- Simulated short write, sync failure, close failure, and rename failure.
- Crash at each save step; previous valid file remains loadable.
- Load failure leaves caller state unchanged.
- Total-supply overflow and cap violation.
- Eligibility tests proving that voting power follows eligible snapshot balance, not a static account boolean; locked amounts excluded; delegation never double-counted.

## 8. Implementation sequence

1. Approve the exact format and platform support matrix.
2. Implement canonical encode/decode without disk I/O and test determinism.
3. Implement bounded load into a temporary state.
4. Implement atomic save with injectable I/O failure points.
5. Add corruption detection using an approved standard checksum; clearly distinguish it from authentication.
6. Remove the account-level voting flag from authoritative ledger semantics.
7. Define a separately versioned eligibility policy and finalized snapshot interface.
8. Integrate DAO voting only after authenticated state commitments and consensus finality are implemented and tested.

## 9. Security statement

This design is not a production storage format yet. A local file, even with a checksum, is not authenticated against an attacker who can replace it. A valid ledger snapshot must eventually be bound to a deterministic cryptographic state commitment and a finalized DAG-BFT checkpoint, verified under the network's consensus rules.
