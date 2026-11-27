# BDAG DAO Voting System V1 — Design Draft

**Status:** proposed voting design for review; parameter values below are recommendations for testnet simulation, not approved mainnet settings.  
**Network:** BitcoinDAG AI (BDAG)  
**Scope:** community treasury decisions only.  
**Supply cap:** 21,000,000 BDAG; no new allocation or issuance is created.

## 1. Governance boundary

This voting system authorizes only spending decisions within a separately funded DAO treasury and its approved budget. It cannot:
- change DAG-BFT validator membership, votes, locks, or finalized checkpoints;
- freeze, confiscate, or reverse ordinary user balances;
- alter consensus rules, monetary issuance, or the 21,000,000 BDAG cap;
- direct an exchange or service provider to bypass applicable law;
- treat an off-chain AI score as a vote or binding decision.

Protocol upgrades, monetary changes, validator constitutional rules, and legal-entity decisions are outside this treasury-voting V1.

## 2. Voting power model

### 2.1 Proposed baseline

Use **snapshot-based delegated BDAG voting power**:
- 1 eligible BDAG equals 1 voting unit at the snapshot checkpoint;
- a holder may vote directly or delegate voting power to one delegate;
- delegation is revocable before the snapshot, not during an active vote;
- delegated power is counted once only, either by the holder or the delegate;
- no recursive delegation in V1;
- the snapshot is taken from a finalized checkpoint before the proposal voting period begins.

This is understandable and auditable, but it does not eliminate wealth concentration. Large holders can have large influence. Delegation improves participation, not equality.

### 2.2 Eligible balances

Before activation, define exact consensus/accounting treatment for:
- balances in personal self-custody;
- bonded validator balances;
- delegated/staked balances;
- exchange and custodial omnibus balances;
- treasury and unissued reserve balances;
- locked, vesting, disputed, or contract-controlled balances.

Recommended default for review: exclude DAO treasury funds, unissued reserves, and exchange/custodian omnibus balances unless the beneficial owners can cast verifiable, non-duplicated votes. Never allow an exchange operator to vote customer assets as its own voting power.

### 2.3 No quadratic voting in V1

Quadratic voting is not adopted. A square-root or quadratic formula applied per wallet is vulnerable to Sybil splitting unless there is a robust, privacy-preserving uniqueness mechanism. A universal identity registry would create privacy and centralization risks. Reconsider only after a separate threat model and independent review.

## 3. Snapshot and ballot integrity

Every proposal ballot is bound to:
- chain/network ID;
- proposal ID and immutable proposal version;
- finalized snapshot checkpoint and height;
- voting start and end times;
- eligible voting-power root or reproducible snapshot data;
- ballot choice and unique vote nonce.

Requirements:
- one effective ballot per voting unit per proposal;
- changing a ballot, if allowed, replaces the prior ballot rather than adding another;
- delegation state is frozen at the snapshot;
- votes after the deadline are rejected;
- replay across networks, proposals, or proposal versions is rejected;
- all tally inputs and rules are publicly reproducible;
- a reorganization cannot silently change a finalized snapshot.

## 4. Proposal classes and recommended thresholds

The following are **testnet starting values for simulation only**. They require explicit approval before mainnet.

| Proposal class | Examples | Suggested quorum | Suggested approval |
|---|---|---:|---:|
| Routine grant or budgeted payment | Milestone grant within approved category limits | 10% of eligible voting power | More than 50% of votes cast FOR or AGAINST |
| Material treasury decision | Large grant, new recurring program, material category reallocation | 15% | At least 60% FOR |
| Governance constitution change | Change voting rules, quorum, treasury control policy, or signer policy | 20% | At least 2/3 FOR |

Quorum is measured against total eligible voting power at the snapshot, not only participants. Abstentions count toward quorum only if the final governance rules explicitly say so; recommended default is that abstentions do **not** count as votes cast FOR/AGAINST and do not increase the approval numerator.

A proposal fails if quorum is not reached or the approval threshold is not met. A tie fails. Thresholds cannot be changed for a proposal after its snapshot.

## 5. Recommended schedule

For testnet simulation:
- public review: 5 days minimum;
- voting period: 7 days;
- execution timelock after passage: 72 hours;
- emergency pause: treasury execution only, with public reason and a fixed review deadline.

A material edit to recipient, amount, purpose, or milestone creates a new proposal version and restarts review and voting. Routine typo corrections may be logged without changing the voted terms.

## 6. Proposal submission safeguards

A proposal must include:
- unique ID and version;
- purpose, public benefit, measurable deliverables;
- requested amount in integer base units;
- budget category and remaining category balance;
- recipient address and recipient-control verification;
- milestones and payment schedule;
- conflict-of-interest and related-party disclosures;
- risk assessment and supporting evidence.

A refundable proposal deposit may deter spam, but its amount and forfeiture rules are unresolved. Do not set a deposit until usability, accessibility, and anti-spam tradeoffs are tested. No deposit may be burned or diverted without an explicit rule.

## 7. Delegation safeguards

- delegation is opt-in and visible through a public pseudonymous delegate address;
- delegation does not transfer ownership or custody of BDAG;
- a delegate cannot redelegate in V1;
- a holder may revoke or change delegation before a future snapshot;
- delegates must publish conflicts and may publish voting rationales;
- unused delegated power follows the holder's configured default: direct vote remains available, or abstain;
- delegation cannot be counted simultaneously by holder and delegate.

## 8. Concentration, capture, and Sybil risk

Token-weighted voting is Sybil-resistant only in the limited sense that splitting the same token balance among addresses does not increase total voting power when the snapshot sums balances correctly. It is **not** resistant to wealth concentration, borrowed voting power, bribery, coercion, or custodian capture.

Required mitigations and monitoring:
- publish concentration metrics for voting power without exposing personal identity;
- disclose large delegates and material related-party interests;
- monitor sudden borrowing, delegation, and concentration changes before snapshots;
- use a snapshot delay and finalized checkpoint;
- prohibit treasury funds and unissued reserves from voting;
- simulate whale capture, vote buying, validator/delegate collusion, and exchange custody attacks;
- allow public challenges to eligibility calculations before voting opens.

Do not claim that these controls eliminate bribery, coercion, Sybil attacks, or governance capture.

## 9. Emergency handling and appeals

An emergency pause can stop pending treasury transactions if there is credible evidence of an exploit, compromised signer, recipient-key compromise, or material proposal fraud. It cannot reverse a finalized payment or freeze user funds.

The emergency policy must define who can trigger a pause, the evidence required, maximum pause duration, public notice, independent review, and how execution resumes. The pause must expire automatically unless renewed under the published rule.

Eligibility or tally challenges must be submitted within a defined challenge window and resolved using deterministic, publicly verifiable evidence. Disputes do not grant authority to alter finalized consensus history.

## 10. Security and test plan

Before mainnet:
- test snapshot correctness and finalized-checkpoint handling;
- test direct voting versus delegation double-counting;
- test delegation changes at snapshot boundaries;
- test duplicate ballots, replay, late votes, and proposal-version substitution;
- test exact quorum and approval-threshold boundaries;
- test rounding and integer overflow/underflow;
- simulate whale concentration, borrowed stake, bribery, coercion, and custodian capture;
- test emergency pause expiry and signer compromise;
- ensure independent clients reproduce the same tally.

Use integer base units and deterministic arithmetic only. Any unsupported or malformed ballot must be rejected consistently by all clients.

## 11. Decisions still required

The project owner/community must separately approve:
1. whether the 1 BDAG = 1 voting unit baseline is accepted;
2. which balances are eligible, especially bonded and custodial balances;
3. the three proposal classes and their thresholds;
4. review, voting, challenge, and timelock durations;
5. whether proposal deposits are needed;
6. delegate disclosure and emergency pause authority.

No mainnet voting parameters are approved by this draft. Start with testnet simulations and independent security review.

## 12. Limitations

This is an engineering design draft, not implemented voting software, a security audit, a legal opinion, regulatory approval, or a guarantee against governance capture.
