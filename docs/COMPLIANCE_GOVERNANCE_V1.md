# BDAG Compliance & Governance V1 — Design Draft

**Status:** proposed architecture; not implemented, audited, or a certification of legal compliance.  
**Network:** BitcoinDAG AI (BDAG)  
**Implementation target:** C17 core; off-chain service interfaces are implementation-neutral.

## 1. Purpose and design principles

This document defines a compliance-readiness and community-governance architecture for BDAG. It is informed by useful concepts observed in the SILVR project, but is an independent design and does not copy or depend on SILVR code.

The architecture has five principles:

1. **Consensus independence:** KYC, AML screening, Travel Rule exchange, and exchange policy are not inputs to DAG-BFT consensus.
2. **Data minimization:** identity documents and personal KYC data must never be written to public blocks, transactions, DAG metadata, or public logs.
3. **Role-based obligations:** compliance checks are performed by the exchange or other service provider where legally required, not imposed indiscriminately on every self-hosted wallet, miner, validator, or peer.
4. **Fixed-supply integrity:** compliance and treasury operations cannot mint beyond the 21,000,000 BDAG maximum or alter balances outside valid consensus state transitions.
5. **Auditable governance:** treasury proposals, votes, execution conditions, and payments are publicly auditable without exposing private identity data.

## 2. System boundaries

### 2.1 On-chain protocol

The C17 protocol validates transactions, signatures, UTXO/state transitions, block/DAG validity, validator certificates, and deterministic monetary accounting. It does not:
- request or store passports, names, addresses, or KYC files;
- call an AML screening provider;
- decide whether a user is legally eligible to use an exchange;
- freeze or reverse valid user funds at the instruction of an off-chain compliance service;
- accept an AI score as a consensus decision.

### 2.2 Off-chain compliance gateway

A separately operated service for regulated or otherwise obligated service providers. It may provide:
- customer due diligence workflow integrations;
- sanctions/PEP and risk-screening provider adapters;
- Travel Rule message exchange with counterpart VASPs where applicable;
- case management, audit trails, retention/deletion workflows, and regulatory reporting support;
- signed, minimal attestations to a service provider that a required check has been completed.

The gateway is not a network-wide identity registry and has no consensus privileges. Each operator is responsible for its legal basis, jurisdictional scope, vendor due diligence, security, and retention policy.

### 2.3 Exchange and hosted services

The official exchange and any hosted custody, brokerage, or transfer service must have their own legal classification and compliance program for each jurisdiction in which they operate. The protocol does not certify an exchange or service provider.

## 3. Privacy-preserving compliance data model

### 3.1 Prohibited public data

Never place the following in public transactions, blocks, validator votes, or treasury events:
- legal names, dates of birth, residential addresses, phone numbers, or email addresses;
- passport, national ID, selfie, biometric, or proof-of-address images;
- raw KYC/AML provider reports or sanctions-screening results;
- Travel Rule originator/beneficiary personal data;
- reusable KYC document links, encryption keys, or personal-data hashes that enable correlation or guessing.

A hash of personal data is not automatically anonymous and must not be treated as safe for public publication.

### 3.2 Off-chain record

A regulated service provider may maintain an encrypted customer record in its controlled environment. Minimum logical fields:
- random internal customer reference;
- jurisdiction and service-provider identifier;
- verification status and timestamp;
- policy/version identifier and check types performed;
- review/expiry date where applicable;
- restricted evidence pointers held in the provider's secure storage;
- access log and lawful retention/deletion status.

Identity evidence remains encrypted off-chain. Access must be least-privilege, logged, and protected by key rotation and incident-response controls.

### 3.3 Minimal attestations

Where a service needs a reusable verification result, the gateway may issue a signed, scoped attestation containing only:
- issuer/service-provider identifier;
- random subject reference or user-controlled pseudonymous identifier;
- permitted purpose and relying party;
- claim type (for example, a required check completed), not raw identity data;
- issue and expiry timestamps;
- policy version and revocation/status endpoint;
- signature and schema version.

Attestations must be audience-bound and purpose-bound to reduce cross-service tracking. A relying service must not infer that an attestation establishes universal legal eligibility. Selective disclosure or zero-knowledge proofs may be evaluated later; they are not assumed to exist in V1.

## 4. FATF Travel Rule interface

The gateway may implement an adapter for Travel Rule messaging between obligated service providers when the relevant law, thresholds, and transaction context require it.

Requirements:
- exchange originator/beneficiary information off-chain over authenticated, encrypted channels;
- authenticate counterpart service providers and validate message schemas;
- bind each message to the relevant transfer using a non-sensitive transfer reference;
- support delivery receipts, retries, error handling, and auditable timestamps;
- minimize data fields to those legally required in the relevant jurisdiction;
- apply retention, access, correction, deletion, and disclosure controls according to applicable law;
- never place Travel Rule payloads or personal data on the public BDAG ledger.

A self-hosted wallet-to-wallet protocol transfer is not automatically a Travel Rule messaging event merely because it occurs on BDAG. Applicability depends on the parties, service-provider roles, jurisdiction, and transaction facts. Legal review is required before launch.

## 5. Exchange compliance interface

The exchange adapter is separate from consensus and should expose versioned interfaces for:
- customer onboarding and risk classification;
- sanctions/PEP screening and ongoing rescreening where required;
- transaction monitoring and case escalation;
- Travel Rule message exchange where applicable;
- deposit/withdrawal policy checks;
- suspicious activity reporting workflows where legally required;
- audit export and regulator/law-enforcement request handling under lawful process.

The exchange must document supported assets and networks, custody model, key controls, reconciliation, incident response, complaints handling, and jurisdictional restrictions. No universal "KYC-compliant BDAG address" is created by the base protocol.

## 6. Community treasury governance

### 6.1 Funding boundary

The existing tokenomics allocation is fixed at 21,000,000 BDAG. This specification creates no additional allocation and no new issuance. A community treasury may only be funded from a clearly identified, already-approved existing allocation or by explicitly approved transfers under the published allocation plan. The exact funding source and amount remain undecided and must be recorded in TOKENOMICS.md before implementation.

### 6.2 Proposal lifecycle

A treasury proposal follows:
1. **Draft:** proposer publishes purpose, amount in base units, recipient, milestones, budget, conflicts of interest, and supporting evidence.
2. **Review:** a public review window allows questions, risk review, and disclosure of conflicts.
3. **Vote:** eligible governance participants vote under a published snapshot and voting rule.
4. **Timelock:** approved proposal waits through a public execution delay.
5. **Execute:** a deterministic treasury controller executes only the exact approved payment or milestone.
6. **Report:** recipient publishes evidence of delivery and expenditure; unused funds return according to the proposal terms.

Every proposal and execution has a unique ID. Duplicate execution must be impossible.

### 6.3 Governance safeguards

Before implementation, specify and test:
- who may propose and vote, including delegation rules;
- snapshot height, voting-power calculation, quorum, and approval threshold;
- vote-change and delegation cutoff rules;
- anti-double-voting and replay protection;
- proposal deposits or rate limits to mitigate spam;
- conflict-of-interest disclosure;
- timelock duration and emergency pause scope;
- treasury multisignature or threshold authorization;
- spending limits, milestone releases, and independent review;
- appeal and dispute procedures.

A quadratic voting model, as described in SILVR materials, is only an option for evaluation. It is not adopted by this document. Any voting method must be tested for Sybil resistance, wealth concentration, bribery, delegation abuse, and governance capture.

### 6.4 Separation from consensus

DAO votes may allocate treasury funds and make explicitly authorized non-consensus governance decisions. They cannot:
- rewrite finalized checkpoints;
- reverse valid finalized transactions;
- alter validator votes or consensus locks;
- bypass the 21M supply cap;
- unilaterally seize user funds;
- change consensus rules without the separately specified protocol-upgrade process.

## 7. Transparency and audit framework

Publish machine-readable and human-readable reports for:
- total supply, issued supply, and remaining mintable amount;
- allocation balances and vesting/unlock schedules once finalized;
- mining and validator reward flows;
- treasury inflows, proposals, votes, payments, and remaining balance;
- exchange-platform allocation movements;
- software releases, protocol changes, security advisories, and audit findings.

Reports must distinguish on-chain facts from off-chain estimates and must never expose customer personal data. Independent financial, security, and legal reviews are separate workstreams.

## 8. AI and automated monitoring

AI tools may flag anomalies, summarize public data, prioritize manual review, and generate alerts for operators. AI outputs are advisory only:
- no AI model may finalize or reject a consensus block;
- no model may change balances, slash validators, or freeze funds;
- no automated risk score alone may establish wrongdoing;
- consequential service-provider actions require documented policy, human review where appropriate, and an appeal/escalation path.

## 9. Security and operational controls

The gateway and treasury services require threat models and tests for:
- unauthorized access, insider abuse, key compromise, and data exfiltration;
- replay, forged attestations, expired/revoked attestations, and audience confusion;
- Travel Rule message spoofing, tampering, misdelivery, and duplicate processing;
- proposal spam, vote manipulation, bribery, delegation capture, and duplicate execution;
- compromised treasury signers and emergency recovery;
- data retention failures and unlawful disclosure.

Use encryption in transit and at rest, managed key custody, least privilege, tamper-evident logs, backups, tested recovery, dependency review, penetration testing, and incident response. Specific cryptographic algorithms and interoperable message standards must be selected in a separate security/interop specification.

## 10. Regulatory mapping — readiness, not certification

The architecture is intended to support legal review against:
- EU MiCA requirements applicable to the issuer, offer/admission, and crypto-asset service providers;
- EU transfer-of-funds/crypto-asset transfer information requirements where applicable;
- applicable EU data-protection obligations;
- US federal and state requirements that may apply to the asset, offer, exchange, custody, money transmission, sanctions, and consumer protection.

No feature in this document determines whether BDAG is a financial instrument, security, commodity, payment instrument, e-money token, or another regulated category. No technical implementation alone establishes MiCA authorization, US registration, or legal compliance. Counsel in the relevant jurisdictions must review the actual token rights, distribution, marketing, governance, custody, exchange operations, and counterparties before any public offer or service launch.

## 11. Implementation phases and acceptance criteria

**Phase A — specification**
- approve data classification and prohibited on-chain fields;
- define the service-provider threat model and jurisdiction matrix;
- choose the Travel Rule interoperability profile after legal and vendor review;
- finalize treasury source, amount, governance electorate, quorum, thresholds, and timelock.

**Phase B — off-chain prototype**
- build a mock compliance gateway with no real identity data;
- test signed, scoped, expiring attestations and revocation;
- test encrypted Travel Rule message exchange using synthetic data;
- build proposal/vote/timelock/execute simulator with duplicate-execution protection.

**Phase C — integration**
- expose service-provider APIs without consensus dependencies;
- add public treasury events and accounting invariants;
- add privacy, security, and operational tests;
- conduct independent legal and security reviews.

**Acceptance gates**
- no personal KYC or Travel Rule payload can enter consensus serialization;
- compliance service outage cannot halt block validation or BFT finality;
- invalid, expired, revoked, wrong-audience, or forged attestations are rejected by the relying service;
- treasury cannot spend more than its funded balance or execute a proposal twice;
- treasury operations cannot mint beyond the fixed 21,000,000 BDAG cap;
- all governance outcomes and treasury movements are reproducible and auditable;
- privacy and access-control tests pass before real customer data is processed.

## 12. Open decisions

The following are deliberately not finalized:
- exact legal entity and issuer/service-provider roles;
- jurisdictions and launch sequence;
- legal classification and offering structure;
- Travel Rule standard/vendor and applicability matrix;
- attestation format and cryptographic suite;
- treasury funding source and amount within existing allocations;
- governance electorate, voting method, quorum, approval threshold, and timelock;
- treasury signing model and emergency controls;
- retention schedules and data-controller/processor responsibilities.

**Disclaimer:** This is an engineering design draft for regulatory readiness. It is not legal advice, legal certification, a compliance guarantee, or approval to offer BDAG or operate an exchange.
