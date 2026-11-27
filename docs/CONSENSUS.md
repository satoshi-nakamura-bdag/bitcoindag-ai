# Consensus Design — BDAG Working Notes

**Status:** architecture direction only; no consensus algorithm selected or implemented.

## Intended separation of roles

- **BDAGHASH participants:** provide verifiable work contributions and may be eligible for mining rewards. Whether they directly propose blocks or only submit work proofs is unresolved.
- **BlockDAG:** represents concurrent candidate blocks and their parent relationships.
- **Validators:** independently verify blocks and transactions, then run the finality protocol.
- **Finality:** must ensure that honest nodes do not finalize conflicting state histories under the stated fault assumptions.

## Required design decisions

1. Choose a published, well-studied BFT protocol or provide a rigorous justification for any new design.
2. Define validator membership, stake/bond rules, validator-set snapshots, and set transitions.
3. Specify proposal selection and how mining work affects eligibility or rewards.
4. Define prepare/commit or equivalent phases, quorum certificates, locking, view changes, and timeout rules.
5. Define deterministic ordering of transactions across parallel DAG blocks.
6. Specify equivocation evidence, slashing (if any), appeal/recovery, and unbonding.
7. Define checkpointing, snapshots, state sync, and long-range attack mitigation.
8. State safety and liveness assumptions, including network synchrony assumptions and Byzantine fault bounds.

## Non-negotiable safety properties

- No two conflicting state roots may both be finalized for the same consensus position.
- Every finalized block/state transition must be deterministic and independently verifiable.
- A validator vote must be bound to the chain/network identifier, height or round, block/state hash, and protocol version.
- AI services must have no authority over votes, finality, balances, or penalties.

## Implementation gate

Do not implement a bespoke consensus state machine until the protocol choice and its message/state diagrams have been reviewed. Start with simulation and test vectors; then implement the selected protocol behind a narrow C17 interface.
