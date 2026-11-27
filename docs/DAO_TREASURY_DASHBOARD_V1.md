# DAO Treasury Dashboard V1 — Transparency & Monitoring Specification

Status: Product/technical design draft. This document does not implement or deploy a dashboard, connect to a live chain, establish a treasury balance, or authorize any transfer.

## 1. Purpose

DAO Treasury Dashboard V1 is a public read-only interface for monitoring the BitcoinDAG AI (BDAG) community treasury and its governance lifecycle. It should let community members independently inspect treasury balances, commitments, proposals, votes, grants, disbursements, and audit records.

The dashboard is an observability layer. It is not a wallet, custody service, voting authority, treasury signer, or consensus component.

## 2. Scope and boundaries

- Read-only in V1. No connect-wallet signing, proposal submission, voting, or transfer execution from the dashboard.
- Treasury funding must come only from a separately approved allocation within the existing 21,000,000 BDAG cap.
- The community allocation is currently documented as 3,150,000 BDAG; the actual DAO treasury amount and funding schedule remain undecided.
- Budget percentages approved provisionally are: community grants 30%, protocol/ecosystem development 25%, security/audits/bug bounties 20%, community/education 15%, emergency reserve 10%. Percentages apply only to a future approved treasury budget, not automatically to the full community allocation.
- The dashboard must never imply that planned allocations are actual funds held.
- It cannot modify consensus, finalized checkpoints, user balances, token supply, validator status, or DAO voting outcomes.

## 3. Primary dashboard overview

The landing page should show clearly separated figures:

1. **On-chain treasury balance:** verified spendable balance at a specified finalized checkpoint.
2. **Committed funds:** approved grant and expenditure amounts not yet fully paid.
3. **Paid to date:** confirmed outgoing treasury transfers.
4. **Uncommitted available balance:** spendable balance less outstanding commitments and any explicitly reserved liabilities.
5. **Pending proposals:** proposals under discussion or voting, shown separately from approved commitments.
6. **Emergency reserve:** actual reserved balance, only after the treasury and reserve policy are formally funded and configured.

Every figure must show its source, timestamp/checkpoint, asset denomination, and verification status. If chain data is unavailable or stale, show “data unavailable” or “last updated” rather than inventing a live balance.

## 4. Budget allocation view

Display the provisional budget percentages as a planned allocation view:
- Community grants: 30%
- Protocol and ecosystem development: 25%
- Security, audits, and bug bounties: 20%
- Community and education: 15%
- Emergency reserve: 10%

The UI must label these as provisional percentages until the treasury amount, funding schedule, and governance approval are finalized. Do not calculate BDAG amounts from an unspecified treasury balance.

When funded, display for each category:
- approved budget;
- committed amount;
- paid amount;
- remaining available amount;
- variance from budget;
- linked proposals and transactions.

Totals must reconcile. Unallocated and reserved amounts must be visible rather than hidden.

## 5. Proposal and voting explorer

Each proposal page should include:
- immutable proposal ID and payload hash;
- title, description, category, author address or organization label;
- requested amount and asset;
- recipient address, with privacy-safe display rules;
- proposal status: draft, review, voting, approved, rejected, expired, timelocked, executing, completed, cancelled, or disputed;
- discussion and review period;
- snapshot checkpoint and voting-power rule version;
- quorum and approval thresholds applicable to that proposal;
- for/against/abstain totals and participation;
- result calculation and verifiable vote references;
- timelock expiry and execution status.

Do not expose private identity documents, KYC records, or sensitive off-chain compliance information.

## 6. Grants and milestone tracker

For each grant, display:
- grant ID and approved proposal;
- recipient or public organization name where appropriate;
- total approved amount and payment asset;
- milestone names, acceptance criteria, due dates, and status;
- reviewer decision and evidence links;
- paid and remaining amounts;
- amendments, delays, disputes, cancellations, and closeout report.

Milestone states should be explicit: planned, in progress, submitted, under review, accepted, rejected, overdue, or cancelled. A milestone marked “accepted” must link to evidence and the authorized reviewer decision.

## 7. Treasury transaction explorer

Each transfer record should show:
- transaction hash or canonical transfer reference;
- finalized checkpoint and timestamp;
- sending treasury account;
- destination address or privacy-safe recipient reference;
- asset and amount;
- linked proposal ID and milestone ID;
- execution signers or threshold authorization proof, where safely publishable;
- confirmation/finality status.

The interface must distinguish proposed, signed, broadcast, and finalized transfers. A submitted transaction is not a completed payment until the required finality condition is met.

Prevent duplicate display and double counting by using canonical transaction identifiers and event indexing rules.

## 8. Audit, attestations, and data provenance

Provide an audit area for:
- treasury accounting reports;
- independent smart-contract, protocol, and operational audits;
- grant closeout reports;
- signer/key-management attestations;
- incident and emergency-pause reports;
- reconciliation statements between on-chain balances and accounting records.

Every displayed metric must identify whether it is:
1. verified directly from on-chain data;
2. derived from indexed on-chain events;
3. reported off-chain by an authorized party;
4. independently attested;
5. unavailable or not yet verified.

Never label an off-chain assertion as on-chain verified.

## 9. Data architecture

Recommended logical components:
- **Read-only chain adapter:** obtains finalized blocks/checkpoints, treasury account state, and transfer events from independently operated sources.
- **Indexer:** parses canonical events, deduplicates by transaction/event identity, and maintains queryable read models.
- **Governance adapter:** reads proposal, snapshot, vote, timelock, and execution records.
- **Grants registry:** reads grant metadata and milestone attestations, with public/private field separation.
- **Reconciliation service:** cross-checks indexed totals against canonical chain state and published accounting records.
- **Public API:** serves versioned, read-only data to the dashboard.
- **Web client:** presents metrics, filters, proposal detail, grants, and audit history.

No private signing keys or treasury credentials belong in the dashboard, indexer, public API, or browser client.

## 10. Reliability and trust minimization

- Support at least two independently operated read sources where practical.
- Show source disagreement and indexing lag rather than silently choosing a value.
- Verify block/checkpoint finality before marking transfers final.
- Reconcile indexer balances against canonical account state.
- Make API responses versioned and timestamped.
- Publish indexer software and data schemas where feasible.
- Maintain reproducible calculations for every aggregate metric.
- Provide downloadable machine-readable data and a documented API.
- Use monitoring, backups, rate limits, and incident response procedures.

The dashboard must not be the sole source of truth for signing or authorizing treasury transactions.

## 11. Privacy and security

- Do not publish KYC/AML or Travel Rule personal data.
- Avoid exposing personal contact details or private grant application materials.
- Apply role-based access to off-chain reviewer tools, not to public chain facts.
- Sanitize untrusted proposal text and links.
- Protect against XSS, malicious uploads, phishing links, API abuse, and dependency compromise.
- Clearly label external links and verify their destinations.
- Apply content security controls and security testing before public release.
- Keep administrative write functions out of the public dashboard in V1.

## 12. Accessibility and usability

- Mobile-first responsive design.
- Clear distinction between BDAG and base units.
- Consistent date/time and locale formatting.
- Accessible color contrast and keyboard navigation.
- Charts must include equivalent tabular data.
- Explain technical terms such as finalized checkpoint, committed funds, quorum, and timelock.
- Offer filters by date, category, proposal status, recipient, and transaction ID.
- Provide a clear “last updated” indicator and stale-data warning.

## 13. Suggested dashboard navigation

1. Overview
2. Budget allocation
3. Proposals and voting
4. Grants and milestones
5. Transactions
6. Audit and reports
7. Data/API documentation

## 14. Acceptance criteria for implementation

A first implementation is acceptable only when:
- every displayed balance is traceable to a source and checkpoint;
- committed, paid, reserved, and available amounts are not conflated;
- totals reconcile with canonical treasury state;
- proposals and votes link to verifiable records;
- grant milestones link to acceptance evidence;
- transaction status distinguishes pending from finalized;
- stale or unavailable data is visibly disclosed;
- no signing keys or treasury execution actions are exposed;
- privacy and security reviews pass;
- mobile accessibility and basic usability tests pass.

## 15. Implementation phases

**Phase 1 — Static prototype:** build responsive read-only screens with clearly labeled sample data. Sample data must be visibly marked and must never look like live treasury figures.

**Phase 2 — Testnet integration:** connect read-only adapters to testnet, validate event schemas, indexing, finality handling, and reconciliation.

**Phase 3 — Security and public beta:** complete security review, privacy review, load testing, independent data-source comparison, and public beta.

**Phase 4 — Mainnet read-only launch:** enable live data only after the treasury is actually created and funded through approved procedures. Continue to keep execution and signing outside the dashboard.

## 16. Open decisions before implementation

1. Actual DAO treasury amount and funding schedule.
2. Treasury account/address model and custody architecture.
3. Canonical on-chain event schemas for proposals, votes, grants, and transfers.
4. Which independent data sources and node operators will be supported.
5. Public API hosting, availability, and maintenance ownership.
6. Privacy rules for recipient labels and grant evidence.
7. Whether the dashboard will be open source and under which license.
8. Localization and initial supported languages.

## 17. Assurance note

This document is a design specification, not deployed software, a live balance report, a security audit, or legal compliance certification. Dashboard transparency does not itself establish MiCA or US regulatory compliance. Production release requires working chain interfaces, reliable indexing, independent security review, privacy review, and operational controls.

---
End of design draft.
