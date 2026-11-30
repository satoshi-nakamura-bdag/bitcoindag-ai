# BitcoinDAG AI Block V1 — Serialization Design Draft

**Status:** draft; a first C17 serializer/deserializer implementation exists, but consensus rules are not frozen and this is not approved for mainnet.  
**Implementation target:** ISO C17.  
**Hash algorithm:** SHA-256 using a block-specific domain separator.

This document defines a minimal canonical block envelope that can be implemented and tested independently of DAG ordering and BFT finality. Any item marked **PROPOSED** requires review before it becomes consensus-critical.

## 1. Design constraints

- A block belongs to exactly one network and binds the 32-byte chain ID already used by Transaction V1.
- All integers are unsigned fixed-width big-endian values.
- Hashes are 32-byte values.
- A block hash is deterministic: identical canonical bytes on every platform produce the same hash.
- Parent references and transaction encodings are validated before a block is accepted.
- A block is only a candidate data object. Its existence does not mean that its transactions are finalized.
- Timestamps are metadata hints only. They must not decide DAG order or checkpoint finality.
- Block V1 must not silently invent BDAGHASH proof rules or validator consensus rules.

## 2. Proposed canonical byte layout

The proposed serialized block is:

| Field | Size | Encoding |
|---|---:|---|
| Version | 2 bytes | u16 big-endian |
| Chain ID | 32 bytes | Fixed bytes |
| Slot | 8 bytes | u64 big-endian |
| Timestamp hint | 8 bytes | u64 big-endian Unix seconds |
| Parent count | 2 bytes | u16 big-endian |
| Parent hashes | 32 bytes each | Lexicographically sorted |
| Transaction count | 2 bytes | u16 big-endian |
| Transactions | Variable | Repeated u32 length + canonical Transaction V1 bytes |

No native C structure may be serialized directly. Implementations must encode each field explicitly; padding, host endianness, and compiler layout are never part of the wire format.

### 2.1 Version and network

- **PROPOSED:** block version is 1.
- Chain ID is exactly 32 bytes and must equal the locally configured network ID.
- A block with an unknown version or a different chain ID is rejected.

### 2.2 Slot and timestamp

- Slot is a protocol sequence number, not a wall-clock timestamp.
- The slot duration and slot assignment rule are **OPEN** and must be specified with the block-proposal and BDAGHASH rules.
- Timestamp hint is an unsigned Unix-seconds value supplied by the producer.
- Timestamp hint is not used as a tie-breaker, ordering authority, or proof of eligibility. Clock-drift acceptance bounds remain **OPEN**.

### 2.3 Parents

- **PROPOSED:** a non-genesis candidate has between 1 and 16 distinct parent hashes.
- Parent hashes are sorted in ascending lexicographic byte order before serialization.
- Duplicate parent hashes and non-canonical parent ordering are rejected.
- Every referenced parent must be known and independently valid before the candidate can enter the eligible DAG set.
- Genesis representation and the rule for selecting required parents are **OPEN**.
- The maximum parent count is a provisional engineering value, not a frozen consensus parameter.

### 2.4 Transactions

- Transactions are embedded as complete canonical Transaction V1 serialized byte strings, including their witnesses.
- Each transaction is prefixed by its exact serialized byte length as u32 big-endian.
- **PROPOSED:** transaction count is limited to 4,096 per block.
- A transaction length must be non-zero, within the Transaction V1 maximum, and fully contained in the block buffer.
- Each embedded transaction must pass strict Transaction V1 deserialization and structural validation.
- Duplicate transaction IDs within one block are rejected.
- The order of transactions in the serialized block is preserved and therefore affects the block hash. Cross-block conflict resolution belongs to the deterministic checkpoint-ordering specification, not this block serializer.

### 2.5 Provisional resource bound

- **PROPOSED:** maximum serialized block size is 1,048,576 bytes (1 MiB).
- The implementation must check arithmetic overflow and all count/length bounds before allocation or copying.
- This limit must be revisited against mobile bandwidth, memory, propagation latency, and measured throughput before protocol freeze.

## 3. Block hash

Proposed domain separator:

BDAG-BLOCK-V1

Proposed hash preimage:

ASCII("BDAG-BLOCK-V1") || canonical_serialized_block

The block hash is SHA-256 of that preimage. The hash is not serialized inside the block bytes being hashed. Parent hashes refer to these 32-byte block hashes.

The domain separator is distinct from the existing transaction domains BDAG-TXID-V1 and BDAG-TX-SIG-V1.

## 4. Validation order

The C17 structural implementation performs bounded parsing and validation in this order:

1. Reject null input, undersized input, and input larger than the proposed block limit.
2. Parse fixed-width fields without unaligned native-structure casts.
3. Check version and configured chain ID.
4. Check parent count, parent ordering, and duplicate parents.
5. Check transaction count and every length prefix using bounded arithmetic.
6. Deserialize each transaction with the existing Transaction V1 decoder and reject invalid or duplicate transaction IDs.
7. Require exact end-of-buffer consumption; trailing bytes are invalid.
8. Compute the block hash only after canonical structural validation.

Contextual checks (parent availability, slot rules, work proof, and ancestry) belong in a separate DAG validation layer and are not implemented here.

Structural validity alone does not establish work eligibility, transaction validity against a particular checkpoint state, or finality.

## 5. Deliberately excluded pending decisions

The following must not be guessed by the serializer implementation:

- BDAGHASH proof bytes, proof version, target, epoch binding, and miner eligibility.
- Producer identity and payout commitment format.
- Whether a miner submits a complete block or a separate work receipt.
- Slot duration, slot-to-time mapping, and timestamp drift policy.
- Genesis block encoding and genesis parent rules.
- Final parent-count and block-size limits.
- Whether the transaction-count limit should be lower than the provisional value.
- DAG parent-closure and eligibility-window rules.
- Global topological ordering and cross-block double-spend conflict policy.
- Checkpoint contents, state root, and BFT certificate encoding.

These are protocol decisions and must be coordinated with the BDAGHASH, DAG, transaction, and BFT specifications.

## 6. Implementation and test status

Implemented in the current C17 branch:

- include/bdag_block.h and src/bdag_block.c provide bounded size calculation, canonical serialization, strict deserialization, structural validation, ownership cleanup, and domain-separated block hashing.
- Parent hashes must be strictly ascending and unique.
- Embedded transactions must match the block chain ID, pass Transaction V1 structural validation, and have unique transaction IDs.
- The parser rejects unsupported versions, wrong chain IDs, malformed parent lists, invalid transaction lengths, truncated data, and trailing bytes.
- tests/bdag_block_test.c covers round trips, a deterministic block-hash golden vector, wrong chain IDs, truncated/trailing input, duplicate and unsorted parents, and duplicate transactions.
- CMake builds the block library and registers its test with CTest.

Still required before protocol freeze or production use:

1. Expand adversarial tests for every count/length boundary, allocation failure, maximum-size blocks, and cross-platform golden serialization bytes.
2. Review provisional limits and field semantics.
3. Specify genesis encoding, slot rules, BDAGHASH proof binding, DAG parent selection, and checkpoint integration.
4. Add the separate DAG storage and parent/context validation module.
5. Run broader fuzzing, sanitizers, and independent implementations to verify byte-for-byte compatibility.

## 7. Security status

This is a serialization implementation and design draft only. It is not a complete block consensus specification, does not implement mining, does not implement DAG ordering or BFT, and does not establish security or production readiness. All **PROPOSED** values require explicit protocol review and golden test vectors before they are frozen.
