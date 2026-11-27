# BDAG DAO Treasury Governance V1 — Design Draft

**Status:** proposed governance specification; not implemented, audited, or legally approved.  
**Network:** BitcoinDAG AI (BDAG)  
**Supply invariant:** maximum 21,000,000 BDAG; this document creates no new allocation or issuance.

## 1. Purpose

Define a transparent, auditable process for proposing, reviewing, approving, delaying, executing, and reporting community-treasury expenditures.

The treasury is a budget mechanism, not a consensus authority. DAO decisions cannot rewrite finalized checkpoints, change balances outside valid transactions, control validator votes, or bypass the fixed-supply rules.

## 2. Funding source — explicitly unresolved

The current tokenomics draft allocates 3,150,000 BDAG (15%) to Community and 1,100,000 BDAG (approximately 5.238%) to Ecosystem Reserve. It does not yet identify a separate DAO treasury allocation.

**Recommended option for review:** designate a disclosed sub-budget from the existing 3,150,000 BDAG Community allocation as the DAO treasury, rather than creating an additional allocation. This recommendation is not approved and no amount is set here.

Alternative: designate a sub-budget from the existing 1,100,000 BDAG Ecosystem Reserve, if the project decides that reserve is intended for governed ecosystem grants. Do not combine both sources without an explicit revised allocation table.

Before implementation, the project must approve:
- exact amount in integer base units;
- source allocation and custodian;
- whether funds are transferred at genesis or released by a published vesting schedule;
- permitted purposes and prohibited expenditures;
- whether unspent funds remain in the treasury or return to the source allocation.

The sum of all genesis balances and future mintable rewards must remain at or below 2,100,000,000,000,000 base units.

## 3. Roles

- **Proposer:** submits a complete, uniquely identified proposal and discloses relevant conflicts of interest.
- **Community reviewer:** may comment, request changes, and flag risks during the review window.
- **Eligible voter:** votes using the electorate and snapshot rules approved for the governance deployment.
- **Treasury controller:** enforces approved proposal parameters, spending limits, timelocks, and duplicate-execution protection.
- **Independent signers:** authorize treasury transactions under a threshold-signature or multisignature policy.
- **Auditor/reporter:** publishes reconciliation and milestone reports; must disclose independence limitations.

No role receives authority over consensus finality.

## 4. Proposal lifecycle

### 4.1 Submission

A proposal must include:
- unique proposal ID and version;
- proposer identity or public governance pseudonym;
- purpose, expected public benefit, and measurable deliverables;
- recipient address and verified recipient-control procedure;
- requested amount in BDAG base units and any non-BDAG budget;
- milestones, payment dates, and refund/return conditions;
- conflicts of interest and related-party disclosures;
- risk assessment, alternatives, and supporting documents;
- requested execution window.

Incomplete proposals are returned for revision and cannot enter voting.

### 4.2 Public review

A configurable public review period begins after validation. During review, participants may comment, challenge assumptions, identify conflicts, or request changes. A material change to recipient, amount, or purpose creates a new proposal version and restarts review.

### 4.3 Voting snapshot

Voting power is calculated from a deterministic finalized checkpoint snapshot, not a live balance that can change during voting. The exact electorate, eligible assets, delegation rules, snapshot delay, quorum, and approval threshold are **not finalized**.

Required safeguards:
- one vote per eligible voting unit per proposal version;
- replay protection by chain ID, proposal ID, snapshot height, and vote nonce;
- explicit handling of delegated and undelegated voting power;
- no counting of the same voting power for both delegator and delegate;
- clear treatment of locked, bonded, treasury-held, and exchange-custodied balances;
- public tally reproducible from the snapshot and valid votes.

Quadratic voting is not adopted. It may be evaluated separately, but must not be used until Sybil resistance and manipulation risks are demonstrated to be acceptable.

### 4.4 Decision

A proposal passes only if it satisfies both:
- the minimum quorum of eligible voting power; and
- the required approval threshold among valid votes.

Abstentions, invalid votes, abstention treatment, and tie outcomes must be specified before activation. Thresholds must not be changed retroactively for an active proposal.

### 4.5 Timelock and execution

A passed proposal enters a public timelock. During this period, execution may be halted only under narrowly defined emergency conditions such as a proven exploit, compromised recipient key, or material proposal-integrity defect.

After the timelock:
- the controller verifies the exact proposal ID, version, recipient, amount, milestone, and available treasury balance;
- independent signers authorize the transaction under the published threshold policy;
- execution is idempotent: the same proposal payment or milestone cannot be executed twice;
- partial or milestone payments cannot exceed the approved total;
- the transaction and execution status are publicly recorded.

If execution parameters change, a new proposal and vote are required.

## 5. Spending controls

The governance deployment must configure:
- per-proposal maximum;
- aggregate spending limit per epoch or calendar period;
- separate approval route for recurring grants;
- milestone escrow/release policy where appropriate;
- prohibition on undisclosed related-party payments;
- recipient verification and address-change procedure;
- unspent-fund return rules;
- treasury balance floor or reserve policy, if any.

Limits remain unresolved until the treasury funding amount, risk profile, and legal structure are approved. Do not hard-code arbitrary limits into consensus.

## 6. Treasury custody and emergency controls

Treasury keys must not be held by one person or one online service. The custody design must specify:
- independent signers and their selection/removal process;
- threshold signing or multisignature scheme supported by the chain;
- hardware-backed key storage and key rotation;
- signer recovery and succession;
- transaction simulation and independent verification;
- public signer-policy changes with a timelock.

An emergency pause may stop **new treasury executions only**. It must not freeze ordinary user balances, reverse finalized transactions, or halt DAG-BFT. Emergency authority, activation threshold, duration, evidence, review, and unpause procedure must be published and narrowly scoped.

## 7. Transparency and reporting

Publish:
- treasury opening balance and funding transactions;
- proposal text, versions, review period, snapshot checkpoint, and vote tally;
- passed, rejected, cancelled, paused, and executed statuses;
- recipient, amount, transaction ID, milestone, and remaining approved budget;
- periodic balance reconciliation and expenditure reports;
- conflict-of-interest disclosures and delivery evidence;
- independent audit reports and unresolved findings.

Never publish KYC files, private customer information, personal identity documents, or confidential Travel Rule payloads as part of treasury records.

## 8. Disputes, misconduct, and corrections

Define a documented process for:
- proposal fraud or materially misleading disclosures;
- compromised recipient keys;
- signer misconduct or collusion;
- duplicate or unauthorized execution attempts;
- milestone non-delivery;
- erroneous public accounting.

Corrections must be append-only and traceable. A correction must not erase the original proposal, vote, or transaction history.

## 9. Security and test requirements

Before mainnet use, test:
- duplicate vote and replay attempts;
- voting-power double counting and delegation cycles;
- snapshot reorganization/finality assumptions;
- vote changes after close and malformed ballots;
- quorum and threshold boundary conditions;
- proposal-version substitution and recipient changes;
- duplicate execution, partial payment overflow, and insufficient balance;
- signer compromise, lost keys, and emergency pause abuse;
- treasury accounting against the fixed 21M cap;
- deterministic reproduction of all results by independent nodes.

Use integer base units only. Reject overflow, underflow, invalid addresses, non-canonical encodings, and unknown proposal versions.

## 10. Regulatory and governance boundaries

DAO voting does not automatically remove legal obligations from an issuer, foundation, company, exchange, custodian, proposer, signer, or service provider. The actual legal analysis depends on control, rights, marketing, operations, and jurisdiction.

Governance must not be marketed as a guarantee of decentralization, regulatory approval, investment return, or protection from legal liability. Obtain EU and US legal review before public distribution or operation of regulated services.

## 11. Implementation phases

**Phase A — decisions**
- approve funding source and amount within an existing allocation;
- approve electorate, voting power, delegation, quorum, and threshold;
- approve review period, timelock, spending caps, and signer policy;
- approve treasury custody and emergency-control model.

**Phase B — simulator**
- implement proposal lifecycle and deterministic snapshot tally in a test harness;
- simulate delegation, concentration, bribery, Sybil, and governance-capture scenarios;
- test treasury accounting and duplicate-execution protection.

**Phase C — implementation**
- implement treasury transaction controller only after the chain's transaction and signature formats are frozen;
- add public event schemas and reporting;
- conduct independent security and legal reviews.

## 12. Open decisions

No treasury amount, voting threshold, quorum, timelock duration, custody threshold, or legal entity is approved by this draft. These values require explicit project decisions before implementation.

**Disclaimer:** Engineering design draft only. It is not legal advice, a security audit, a legal certification, or authorization to operate a DAO, exchange, or financial service.
