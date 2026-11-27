# DAO Grants V1 — Milestone-Based Community Funding

Status: Design draft for review. This document does not create a treasury, reserve funds, approve a grant, or deploy executable contracts.

## 1. Purpose

DAO Grants V1 defines a transparent process for funding developers, researchers, security contributors, educators, infrastructure operators, and ecosystem projects that provide measurable value to BitcoinDAG AI (BDAG).

The program is funded only from a DAO treasury amount separately approved within the existing community allocation. It does not create new BDAG, change the 21,000,000 BDAG supply cap, or assume that the full 3,150,000 BDAG community allocation is available to the treasury.

## 2. Core principles

- Merit-based, open, and documented applications.
- Milestone-based payments rather than unconditional upfront transfers.
- Equal published criteria for comparable applicants.
- Conflict-of-interest disclosure and reviewer recusal.
- Public grant decisions, budgets, milestones, and payment records.
- Privacy protection for personal and commercially sensitive information.
- No grant can buy consensus influence, validator privileges, or protocol control.
- Grant awards are subject to applicable law, sanctions, tax, and compliance requirements; the DAO process is not a substitute for legal review.

## 3. Eligible grant tracks

1. **Core protocol and developer tooling:** node implementation, SDKs, APIs, test frameworks, documentation, developer experience.
2. **Security and research:** independent audits, cryptographic review, fuzzing, adversarial testing, vulnerability research under a coordinated disclosure policy.
3. **Network infrastructure:** explorers, monitoring, archival services, public endpoints, testnet infrastructure, indexing and data availability tools.
4. **Wallet and user experience:** open-source wallet integrations, accessibility, localization, safe signing flows, hardware-wallet support.
5. **Education and community:** tutorials, translations, workshops, developer programs, technical learning resources.
6. **Ecosystem experiments:** interoperable applications and services that meet security, transparency, and user-protection requirements.

A grant must not be used to fund unlawful activity, deceptive promotion, undisclosed paid endorsements, market manipulation, wash trading, or guaranteed token-price/liquidity outcomes.

## 4. Application requirements

Each application should include:
- applicant or organization contact and a public project identity;
- problem statement and expected benefit to BDAG;
- scope, deliverables, milestones, and estimated timeline;
- itemized budget, requested amount, and payment asset;
- technical architecture and dependencies, where relevant;
- security, privacy, and operational risk assessment;
- maintenance and handover plan;
- measurable acceptance criteria and evidence for each milestone;
- disclosures of conflicts, related parties, and other funding;
- licensing and intellectual-property plan;
- jurisdiction and compliance information where legally necessary, collected off-chain and handled with appropriate privacy controls.

Applicants should not publish passwords, private keys, identity documents, or sensitive personal data in public proposals or on-chain metadata.

## 5. Review process

### Stage A — Intake and completeness

A grants administrator or rotating intake group checks that required fields are present. This is an administrative check, not an approval of merit.

### Stage B — Technical and budget review

At least two independent reviewers assess:
- technical feasibility and quality;
- relevance to the ecosystem;
- cost realism and value for money;
- security and privacy risks;
- deliverability and maintainability;
- measurable outcomes and milestone quality.

Reviewers disclose conflicts and recuse themselves where appropriate. Review comments and scores should be published, subject to narrowly defined privacy and security redactions.

### Stage C — Community discussion

The applicant answers questions in a public discussion period. Material changes to scope, budget, or recipients require a revised proposal and, where material, a new vote.

### Stage D — DAO decision

Eligible proposals are submitted to DAO voting under the separately adopted DAO Voting and Anti-Capture rules. The proposal payload must identify the recipient, amount, asset, milestone schedule, conditions, and expiry date.

### Stage E — Agreement and execution

After approval and the applicable timelock, the recipient accepts a written grant agreement. Treasury signers verify the approved proposal hash and payment details before execution.

## 6. Milestone-based disbursement

- Divide each grant into objectively verifiable milestones.
- Define acceptance tests and evidence before voting.
- Pay only after independent milestone review and acceptance.
- Keep a small final tranche until documentation, source code, handover, and agreed deliverables are complete, where appropriate.
- Do not change a milestone or recipient informally after approval.
- Material scope or budget changes require a new DAO approval.
- Every payment must be linked to the grant ID and approved milestone; duplicate payment attempts must be rejected.

No universal upfront percentage is mandated in V1. Any advance payment must be justified by a documented need, capped in the proposal, and approved explicitly by the DAO.

## 7. Reviewer independence and integrity

- Use a published reviewer roster and selection process.
- Require conflict-of-interest declarations before reviewing.
- Recuse reviewers with financial, family, employment, or other material ties to an applicant.
- No applicant may pay, reward, or privately compensate a reviewer for an outcome.
- Rotate reviewers and record review assignments.
- For high-value or high-risk grants, obtain an additional independent technical or financial review.
- Reviewers advise; only the authorized DAO process approves treasury expenditure.

## 8. Grant agreement and recipient duties

A grant agreement should specify:
- approved scope, budget, milestones, dates, and acceptance criteria;
- recipient and payment destination;
- permitted and prohibited use of funds;
- reporting and evidence requirements;
- intellectual-property and open-source licensing terms, if applicable;
- security disclosure and incident reporting obligations;
- treatment of unused or misused funds;
- termination, dispute, and recovery provisions;
- applicable legal and tax responsibilities.

Terms must be proportionate to the grant and reviewed for enforceability in relevant jurisdictions.

## 9. Monitoring, reporting, and closeout

Recipients submit progress reports at each milestone. The DAO publishes:
- grant ID, approved amount, recipient or organization name where appropriate;
- proposal and agreement references;
- milestone status and acceptance evidence;
- payment transaction references and dates;
- budget changes and reasons;
- completion, cancellation, or recovery status.

Sensitive personal, security, and commercially confidential information may be redacted under a published policy. Redactions must not conceal the amount, authorization, or existence of treasury payments without a documented legal or security reason.

After completion, publish a closeout report comparing planned and actual deliverables, expenditure, and outcomes.

## 10. Underperformance, fraud, and recovery

If a recipient misses a milestone:
1. record the missed deliverable and notify the recipient;
2. allow a defined cure period where appropriate;
3. pause future milestone payments while the issue is reviewed;
4. accept a revised schedule only through the authorized process;
5. terminate the grant for material breach, fraud, misuse, or persistent non-performance;
6. pursue return of unused or misused funds where legally and practically possible.

A grant dispute must not permit arbitrary seizure of unrelated user balances or interference with consensus. Recovery applies only to grant funds and contractual remedies.

Fraud allegations require evidence, a documented process, and an opportunity to respond, except for narrowly tailored temporary safeguards needed to protect remaining grant funds.

## 11. Security-specific grants

Security grants and bug bounties require a separate coordinated vulnerability disclosure policy:
- safe reporting channel;
- severity classification and response targets;
- no public exploit details before remediation or agreed disclosure;
- clear scope and exclusions;
- reward criteria and approval limits;
- independent validation;
- no promise of immunity from applicable law.

Security reviewers must not be asked to conceal critical findings to protect project reputation.

## 12. Treasury and accounting controls

- Grants are paid only from the approved DAO treasury.
- No grant can exceed the amount approved by its proposal.
- Treasury execution uses the separate multi-signature/threshold-signature policy.
- Payment payloads are bound to the approved proposal and milestone.
- Enforce replay protection and one-time payment identifiers.
- Maintain a public ledger of allocations, commitments, payments, and remaining balances.
- Do not count unspent grant commitments as available funds.
- Treasury balance and committed liabilities must be reported separately.
- The grants program cannot alter token supply, tokenomics, or the treasury's funding source.

## 13. Suggested evaluation rubric

The following weights are proposed for reviewer consistency and must be calibrated through a pilot:

| Criterion | Weight |
| --- | ---: |
| Ecosystem impact and strategic relevance | 25% |
| Technical quality and feasibility | 25% |
| Security, privacy, and reliability | 20% |
| Budget realism and value for money | 15% |
| Team capability, delivery plan, and maintenance | 15% |
| **Total** | **100%** |

Scores guide review and do not replace DAO approval. Reviewers must provide written reasons for unusually high or low scores.

## 14. Pilot program

Before a full program:
- run a small, capped pilot only after the treasury amount and available balance are approved;
- publish the application template and reviewer rubric;
- test milestone verification and payment replay protection;
- conduct a conflict-of-interest and reviewer-rotation drill;
- publish pilot results, disputes, and lessons learned;
- revise the policy before scaling.

No pilot cap or grant budget is set by this document.

## 15. Open decisions before implementation

1. Exact DAO treasury amount and available grant budget.
2. Grant size bands and whether separate approval thresholds are needed.
3. Application windows and review-period length.
4. Reviewer appointment, rotation, and compensation policy.
5. Whether applications are accepted from individuals, companies, DAOs, or all of them.
6. Payment asset, custody model, and recipient eligibility checks.
7. Standard agreement, jurisdiction, tax, sanctions, and dispute provisions.
8. Milestone acceptance authority and appeal procedure.
9. Pilot scope and duration.

## 16. Assurance and legal note

This is a governance and operational design draft, not an implemented grants platform, audit, legal opinion, or certification. It does not establish MiCA or US regulatory compliance. Legal obligations depend on the activities, entities, recipients, jurisdictions, and actual operation of the program. Obtain qualified legal, tax, and security review before accepting applications or distributing funds.

---
End of design draft.
