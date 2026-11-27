# DAO Anti-Capture & Governance Security V1 — Design Draft

Status: Design draft for review; not a deployed mechanism, audit, or legal compliance certification.

## 1. Purpose and scope

This document defines defensive controls for BitcoinDAG AI (BDAG) DAO governance and its community treasury. It aims to reduce whale capture, vote buying, validator collusion, proposal manipulation, and unauthorized treasury execution.

These controls govern DAO proposals and treasury spending only. They do not grant the DAO authority over DAG-BFT consensus, finalized checkpoints, protocol safety rules, user balances, or the fixed 21,000,000 BDAG supply cap.

## 2. Non-negotiable boundaries

- No treasury allocation is created by this document. Any DAO treasury must be funded only from an already-approved allocation within the 21,000,000 BDAG cap.
- The community allocation currently recorded in project tokenomics is 3,150,000 BDAG. The actual treasury amount remains undecided.
- Validator status alone grants no additional DAO voting power and no special right to treasury funds.
- DAO emergency controls may pause treasury execution only. They cannot halt consensus, reverse finality, freeze ordinary user balances, or confiscate funds.
- Identity/KYC data must not be placed on the public ledger. Any legal identity checks, where required, belong in appropriately governed off-chain systems.

## 3. Threat model

The design considers:
1. A large holder accumulating enough voting power to dominate proposals.
2. Vote buying, coercion, or side payments to delegates.
3. Borrowed or temporarily acquired tokens used to influence a snapshot.
4. Sybil identities used to evade per-participant limits.
5. Coordinated delegates or validators attempting to capture governance.
6. Compromised proposal authors, signers, treasury keys, or governance interfaces.
7. Malicious or erroneous proposals, duplicate execution, and rushed emergency actions.

No on-chain voting design can fully prevent coercion, private side deals, or Sybil identities when voting rights are purely token-weighted. Mitigations reduce risk; they do not eliminate it.

## 4. Voting power and concentration safeguards

### 4.1 Snapshot and eligibility

- Each proposal uses a deterministic finalized checkpoint as its voting snapshot.
- Voting power is computed from eligible balances at that checkpoint, according to a published and versioned rule.
- Transfers after the snapshot do not change that proposal's voting power.
- The system must prevent the same voting units from being counted more than once, including through self-voting and delegation.
- Eligibility, exclusions, and treatment of exchange, treasury, vesting, locked, or protocol-owned balances must be explicit before mainnet activation. No category is silently included or excluded.

A snapshot reduces last-minute transfers but does not stop flash borrowing or pre-snapshot accumulation by itself. Any anti-borrowing lock-up must be specified, disclosed, and tested before adoption.

### 4.2 Delegation

- Delegation is explicit, revocable for future snapshots, and publicly auditable by voting address.
- A voting unit may be delegated to only one delegate for a given snapshot.
- Delegates cannot redelegate unless a later governance version explicitly permits it.
- Delegation does not transfer token custody or ownership.
- Delegates should disclose material conflicts of interest and any compensation arrangements relevant to a proposal.

### 4.3 Concentration limits — proposed, not yet parameterized

For ordinary treasury proposals, publish both raw token-weighted results and concentration-adjusted analysis. For high-impact proposals, evaluate a capped voting-power model or a two-chamber approval model (token-holder approval plus a separately defined community review body).

Do not silently impose a cap after voting begins. Any cap, per-address limit, or chamber composition must be specified in advance, tested against Sybil splitting, and approved through a constitutional upgrade process.

A per-address cap alone is not Sybil-resistant: one controller can split balances across many addresses. Identity-based one-person-one-vote also introduces privacy, access, and jurisdictional issues and must not be assumed.

## 5. Proposal and voting protections

- Require a minimum proposal deposit or other anti-spam mechanism only after its amount, refund rules, and accessibility impact are reviewed.
- Publish a complete proposal: requested amount, recipient, purpose, milestones, risk assessment, conflicts of interest, delivery dates, and cancellation/refund terms.
- Use a public review period before voting. Material changes create a new proposal or restart the review period.
- Use a fixed voting window and deterministic snapshot.
- Publish quorum, approval threshold, abstention treatment, and tie handling before the vote opens.
- A proposal author cannot change its payload after voting starts.
- The execution payload must be cryptographically bound to the approved proposal identifier and content hash.
- Failed, expired, or rejected proposals cannot be executed.

## 6. Vote-buying and coercion mitigations

- Do not claim that public token voting can make vote buying impossible.
- Publish delegate histories and voting records, while avoiding unnecessary disclosure of personal data.
- Prohibit treasury-funded payments conditional on a delegate's vote.
- Require conflict-of-interest disclosures from proposal authors, delegates in formal roles, reviewers, and treasury signers.
- Provide a documented process to report coercion, bribery, compromised keys, or suspicious vote concentration.
- Investigate reports under transparent rules; do not let an informal committee arbitrarily erase valid votes.

Secret ballots may reduce coercion but make public verification and delegation more complex. They are a future research option, not assumed in V1.

## 7. Validator and governance separation

- DAG-BFT validator voting power is used for consensus only.
- Validator status, uptime, or block production does not automatically confer treasury authority.
- Validators may participate as ordinary BDAG holders if the adopted governance rules permit, but their consensus role must not multiply their DAO voting weight.
- A validator quorum certificate is not a DAO treasury authorization.
- DAO votes cannot alter finalized checkpoints or override consensus safety.

## 8. Treasury execution security

- Treasury funds are held behind a dedicated multi-signature or threshold-signature policy, separate from validator keys.
- No single signer can unilaterally transfer treasury funds.
- Signers verify the proposal ID, approved payload hash, destination, amount, and milestone before signing.
- Use a timelock between successful approval and execution. Proposed baseline: at least 72 hours for ordinary spending; longer review for high-impact constitutional or treasury changes.
- Enforce replay protection and one-time execution per proposal ID.
- Where practical, release grants in milestones with evidence of delivery.
- Publish transaction references and periodic treasury accounting.
- Signer rotation and key recovery must be governed, tested, and documented before funds are deposited.

Multi-signature execution is an operational safeguard, not a substitute for correct governance rules or secure key management.

## 9. Emergency pause

An emergency pause may temporarily stop new treasury transfers when there is credible evidence of key compromise, exploit, or unauthorized execution.

- The pause authority must be distributed among independent security guardians, with a defined threshold and public reason.
- The pause is time-limited and automatically expires unless renewed under the published procedure.
- A pause cannot change proposal outcomes, seize funds, freeze user balances, stop network consensus, or reverse finalized transactions.
- Resumption requires a documented incident report and the prescribed authorization.
- Emergency powers must be narrowly scoped and reviewed after every use.

The guardian set, threshold, maximum pause duration, and renewal procedure remain parameters to be selected and tested.

## 10. Proposed review and approval tiers

The following are provisional design targets, not approved mainnet constants:

| Proposal class | Quorum target | Approval target | Execution delay |
| --- | ---: | ---: | ---: |
| Ordinary grants | 10% | More than 50% | At least 72 hours |
| Large treasury expenditure | 15% | 60% | At least 7 days |
| Governance/constitutional change | 20% | At least 2/3 | At least 14 days |

The denominator for quorum, treatment of abstentions, eligible supply, and whether approval is measured against votes cast or total eligible voting power must be formally specified before implementation.

## 11. Monitoring and transparency

Publish:
- proposal history and immutable payload hashes;
- snapshot checkpoint and voting-power calculation;
- participation, quorum, and result calculations;
- delegation changes relevant to the snapshot;
- treasury balances, transfers, recipients, and milestone status;
- signer and emergency-pause events;
- periodic independent reviews of treasury accounting and governance security.

Monitoring must not expose private identity information or sensitive off-chain compliance records.

## 12. Testing required before mainnet

At minimum:
- whale concentration and cap-evasion simulations;
- Sybil address-splitting simulations;
- delegation duplication and redelegation tests;
- snapshot boundary and reorganization/finality tests;
- borrowed-token and short-term acquisition scenarios;
- proposal payload mutation and replay tests;
- compromised signer and threshold-signature recovery drills;
- emergency pause abuse and expiry tests;
- quorum boundary, abstention, tie, and overflow tests;
- independent security review and public adversarial review.

Passing unit tests alone is not evidence of economic resistance or protocol security.

## 13. Open decisions before implementation

The following remain unresolved and must not be inferred as user-approved:
1. Exact DAO treasury amount and funding schedule within the existing community allocation.
2. Whether voting is purely token-weighted, capped, or uses two-chamber approval for high-impact decisions.
3. Snapshot eligibility, lock-up policy, and treatment of exchange/vesting/treasury balances.
4. Proposal deposit amount and refund rules.
5. Final quorum and approval definitions.
6. Multi-signature threshold, signer selection, rotation, and recovery.
7. Emergency guardian set, threshold, and maximum pause duration.
8. Whether secret-ballot research is warranted.

## 14. Regulatory and assurance note

These technical controls may improve transparency, accountability, and operational risk management. They do not establish MiCA compliance, US regulatory compliance, legal classification, licensing, or approval. Those questions require jurisdiction-specific legal analysis. Independent protocol, smart-contract, cryptographic, and operational security audits are also required before production use.

---
End of design draft.
