# BDAG Transaction Protocol V1

**Status:** Draft — design proposal, not a frozen consensus specification.

## 1. Scope

This document proposes the first native transaction format for BitcoinDAG AI (BDAG).

The transaction layer is designed around the UTXO model and must integrate with the Hybrid BlockDAG + BFT architecture.

This specification is not production-ready. All consensus-critical rules require test vectors, independent review, and interoperability testing before activation.

## 2. Design Principles

- Deterministic transaction encoding.
- Integer-only monetary arithmetic.
- Explicit network separation.
- Ed25519 transaction authorization as the proposed V1 signature scheme.
- SHA-256 with domain separation for transaction identifiers and key commitments.
- Deterministic UTXO validation.
- No floating-point arithmetic.
- No dependence on local wallet state for consensus validation.

## 3. Monetary Units

- Asset: BDAG.
- Maximum supply: 21,000,000 BDAG.
- Decimal precision: 8 places.
- One BDAG: 100,000,000 base units.
- Maximum supply in base units: 2,100,000,000,000,000.

All amounts MUST use unsigned integer base units.

Overflow MUST cause transaction rejection.

## 4. Transaction Model

V1 uses the Unspent Transaction Output (UTXO) model.

A transaction consumes previously created outputs and creates new outputs.

Each input references an existing output using:

- Previous transaction ID: 32 bytes.
- Previous output index: unsigned 32-bit integer.

The pair is called an outpoint.

An outpoint MUST NOT appear more than once in the same transaction.

An output MUST be consumed at most once in the finalized ledger state.

## 5. Proposed Output Locking Model

The initial V1 payment model proposes Ed25519 public-key ownership.

Each standard payment output contains:

- Amount: unsigned 64-bit integer.
- Lock type: unsigned 8-bit identifier; value 1 is the standard Ed25519 public-key commitment lock.
- Lock data: 32-byte public-key commitment.

The proposed commitment is:

SHA256(ASCII("BDAG-ED25519-KEY-V1") || public_key), with no terminating NUL byte.

The public key is 32 bytes.

The corresponding Ed25519 signature is 64 bytes.

A spending input supplies the public key and signature required to unlock the referenced output.

The validator MUST recompute the public-key commitment and compare it with the referenced output's lock data before accepting the signature.

This initial model does not define multisignature, scripts, or smart-contract execution.

## 6. Proposed Canonical Encoding

All integers use fixed-width big-endian encoding.

The proposed domain-separation strings are encoded as exact ASCII bytes without a terminating NUL byte:
- BDAG-ED25519-KEY-V1
- BDAG-TXID-V1
- BDAG-TX-SIG-V1

These byte strings are part of the proposed V1 draft and require independent review and test-vector confirmation.

The proposed transaction body contains:

1. Transaction version: unsigned 16-bit integer.
2. Chain ID: 32 bytes.
3. Input count: unsigned 16-bit integer.
4. Inputs, sorted in strictly ascending order by:
   - Previous transaction ID, compared lexicographically as 32 bytes.
   - Previous output index, compared as an unsigned 32-bit integer.

The encoded previous output index uses unsigned 32-bit big-endian representation.
5. Output count: unsigned 16-bit integer.
6. Outputs, preserving their exact transaction order:
   - Amount: unsigned 64-bit integer.
   - Lock type: unsigned 8-bit integer.
   - Lock data: 32 bytes.

The proposed witness section MUST contain exactly one witness per input, in the same order as the canonically sorted inputs:

- Public key: 32 bytes.
- Signature: 64 bytes.

The witness section is excluded from the transaction body hash.

No implicit padding, alternative integer encodings, or trailing bytes are permitted.

V1 protocol limits:
- Maximum serialized transaction size: 100 KiB (102,400 bytes), including the complete transaction body and witness section.
- Maximum input count: 256.
- Maximum output count: 256.
- Standard Ed25519 public-key commitment lock type: 1.

Transactions exceeding any of these limits MUST be rejected.

## 7. Transaction Identifier

The proposed transaction ID is:

SHA256(ASCII("BDAG-TXID-V1") || canonical_transaction_body), with no terminating NUL byte.

The transaction ID excludes witness data.

This separates transaction identity from witness serialization.

The proposed TXID domain-separation bytes are defined in Section 6. Their interoperability MUST be confirmed by published test vectors.

## 8. Signature Message

Each input signature MUST bind to:

- The transaction protocol version.
- The chain ID.
- All transaction inputs.
- All transaction outputs.
- The input index being authorized.

The input_index is zero-based and identifies the input's position after canonical sorting in Section 6. It MUST NOT refer to the input's original pre-sorting position.

The proposed signing message is:

ASCII("BDAG-TX-SIG-V1") || canonical_transaction_body || input_index, where input_index is an unsigned 32-bit big-endian integer and the domain string has no terminating NUL byte.

The signature is verified using Ed25519.

A signature from another chain MUST NOT authorize a transaction on this chain.

The proposed signature domain-separation encoding is defined in Section 6 and MUST be confirmed by published test vectors.

## 9. Validation Rules

A valid transaction MUST satisfy all applicable rules:

1. Canonical encoding is valid.
2. Transaction version is supported.
3. Chain ID matches the active network.
4. Input count does not exceed 256, and output count does not exceed 256.
5. The complete serialized transaction, including its witness section, does not exceed 100 KiB (102,400 bytes).
6. Every referenced UTXO exists in the applicable validation context.
7. No input is duplicated, and inputs follow the strict canonical ordering defined in Section 6.
8. No input has already been spent.
9. Every input has a valid Ed25519 signature.
10. Every public-key commitment matches the referenced output.
11. Every output amount is nonzero.
12. Input and output sums do not overflow.
13. Total output value does not exceed total input value.
14. The fee is calculated deterministically as input value minus output value.
15. All monetary limits are respected.

Invalid transactions MUST NOT modify ledger state.

## 10. Fees

For an ordinary payment transaction:

fee = total_input_value - total_output_value

The fee is implicit and MUST NOT be independently trusted from a user-supplied field.

Fee-rate policy, minimum fees, dust thresholds, and fee distribution remain unresolved.

## 11. UTXO State Transition

Transaction validation MUST be atomic.

The validator first checks all inputs, signatures, outputs, monetary sums, and applicable policy rules.

Only after every check succeeds may the state transition:

1. Mark all referenced inputs as spent.
2. Create all new outputs.
3. Record the transaction in the accepted state transition.

A failed transaction MUST leave the UTXO state unchanged.

## 12. DAG and BFT Integration

Transactions may be received through multiple DAG blocks.

The consensus layer MUST determine a deterministic transaction order before applying state transitions.

For V1, DAG conflict resolution MUST follow the deterministic ordering rules in CONSENSUS_V1_1.md. Nodes MUST NOT use local transaction arrival time or local mempool order to resolve conflicts.

Conflicting transactions spending the same UTXO MUST NOT both be accepted.

Transactions MUST be processed in the deterministic order defined by CONSENSUS_V1_1.md. Each transaction MUST be validated against the UTXO state resulting from previously accepted transactions in that order.

An invalid transaction MUST NOT reserve, consume, or otherwise lock any referenced UTXO. A later transaction spending the same UTXO MAY be accepted if it is valid against the unchanged state at its position in the deterministic order.

When an earlier transaction is valid and consumes an input, a later conflicting transaction MUST be rejected.

Every node MUST independently derive the same ordered transaction set and resulting UTXO state.

A transaction included in an unfinalized DAG block MUST NOT be described as finalized.

Finalized transaction state is bound to the applicable BFT checkpoint.

## 13. Replay Protection

The chain ID is included in the signed transaction body.

Signatures MUST bind to the complete canonical transaction body and the specific input index.

A transaction valid on one network MUST NOT become valid on another network merely by copying its bytes.

## 14. Wallet Security Requirements

Wallet implementations SHOULD:

- Generate private keys using a cryptographically secure random source.
- Keep private keys outside transaction logs and debug output.
- Never transmit private keys to network peers.
- Verify transaction details before signing.
- Protect backups and recovery material.
- Avoid storing production private keys in plaintext.
- Use Android Keystore integration where compatible with the selected key format and security requirements.

The OpenSSL Termux test is an initial compatibility check, not a production wallet security assessment.

## 15. Required Test Vectors

Before protocol activation, publish deterministic vectors covering:

- Ed25519 key generation and public-key serialization.
- Valid signature verification.
- Modified-message signature rejection.
- Public-key commitment calculation.
- Canonical transaction body encoding.
- Transaction ID calculation.
- Signature-message construction.
- Input sorting by transaction ID and output index.
- Output order preservation.
- Unsigned 32-bit big-endian input-index encoding.
- Exact ASCII domain-separation bytes without terminating NUL bytes.
- Witness-to-input ordering and witness count validation.
- Valid single-input payment.
- Valid multi-input payment.
- Duplicate input rejection.
- Missing UTXO rejection.
- Already-spent output rejection.
- Invalid signature rejection.
- Wrong chain ID rejection.
- Integer overflow rejection.
- Insufficient input value rejection.
- Zero-value output rejection.
- Deterministic fee calculation.
- Atomic state-transition failure.
- Conflicting DAG transaction handling.

## 16. Open Decisions

The following parameters are not finalized:

- Exact chain ID values for mainnet and test networks.
- Independent review and test-vector confirmation of the proposed domain-separation byte strings.
- Dust and minimum-output policy.
- Minimum fee and fee-rate policy.
- Wallet address format and checksums.
- UTXO database and authenticated state commitment.
- Coinbase and block-reward transaction format.
- Genesis issuance and monetary accounting integration.
- Multisignature and future script capabilities.
- Exact cryptographic library versions and Android production backend.

## 17. Implementation Gates

Implementation must proceed in stages:

1. Review and freeze the transaction encoding.
2. Freeze cryptographic algorithms and domain separation.
3. Publish independent test vectors.
4. Implement standalone transaction serialization.
5. Implement Ed25519 signing and verification.
6. Implement UTXO validation and atomic state transitions.
7. Add adversarial, fuzz, and sanitizer tests.
8. Integrate deterministic transaction ordering with DAG checkpoints.
9. Obtain independent cryptographic and consensus review.

Passing local tests does not establish production security or mainnet readiness.
