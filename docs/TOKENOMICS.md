# BDAG Tokenomics

**Status:** Experimental tokenomics model. Allocation targets are recorded, but monetary consensus integration, genesis balances, vesting, and governance rules are not finalized.

## 1. Asset Parameters

- Name: BitcoinDAG AI
- Ticker: BDAG
- Maximum supply: 21,000,000 BDAG
- Precision: 8 decimal places
- Base units per BDAG: 100,000,000
- Maximum base units: 2,100,000,000,000,000

All consensus accounting must use integer base units.

## 2. Current Allocation Plan

| Allocation | BDAG | Share of 21M |
|---|---:|---:|
| BDAGHASH mining | 6,615,000 | 31.500% |
| Validators and delegation | 2,835,000 | 13.500% |
| Network services | 4,200,000 | 20.000% |
| Community | 3,150,000 | 15.000% |
| Protocol development | 2,100,000 | 10.000% |
| Ecosystem reserve | 1,100,000 | 5.238% |
| Official exchange platform | 1,000,000 | 4.762% |
| **Total** | **21,000,000** | **100%** |

The official exchange allocation is included within the 21,000,000 BDAG cap, not added on top of it.

## 3. Proposed Exchange-Platform Sub-Allocation

| Purpose | BDAG |
|---|---:|
| Token inventory for sale | 500,000 |
| Development and security | 150,000 |
| Market-maker incentives | 150,000 |
| User rewards | 100,000 |
| Emergency reserve | 100,000 |
| **Total** | **1,000,000** |

The 500,000 BDAG inventory is an asset inventory, not cash or stablecoin liquidity. A functioning exchange also requires separately funded quote-asset reserves, custody controls, operational security, and applicable legal and compliance review.

## 4. Experimental Mining and Validator Emission Model

The current implementation models the combined 9,450,000 BDAG reward allocation:

- Mining allocation: 6,615,000 BDAG (70%).
- Validator and delegation allocation: 2,835,000 BDAG (30%).

The proposed first-year emission is 945,000 BDAG:

- Mining rewards: 661,500 BDAG.
- Validator and delegation rewards: 283,500 BDAG.

Each reward stream is reduced by 10% annually. The next year's reward is calculated using integer base units and rounded down:

`next_reward = floor(current_reward * 9 / 10)`

Mining and validator rewards are reduced independently. Their yearly values are then added to obtain the total annual emission.

### 4.1 Reference Calculations

Under the current implementation:

| Metric | Amount |
|---|---:|
| First-year total emission | 945,000 BDAG |
| Twentieth-year total emission | 127,655.48732003 BDAG |
| Cumulative emission through year 20 | 8,301,100.61411873 BDAG |

Rewards continue beyond year 20 at progressively lower amounts. Because calculations use integer base units and round down, each stream eventually reaches zero. The model does not promise perpetual emissions.

The cumulative reward calculation checks that mining rewards do not exceed the mining allocation and validator rewards do not exceed the validator allocation.

These figures describe the experimental emission module. They are not proof that rewards are currently minted, distributed, or enforced by network consensus.

## 5. Monetary Supply Invariant

The maximum supply is 21,000,000 BDAG. The sum of all genesis balances, future mintable rewards, and any other authorized issuance must never exceed this cap.

The current emission module checks the two reward allocations independently. It does not yet enforce the complete network-wide supply invariant or account for genesis balances and all other allocations.

Before monetary consensus integration, the protocol must define and enforce:

- Genesis issuance and initial balances.
- Whether reward allocations are reserved at genesis or issued over time.
- Vesting and unlock schedules for every allocation.
- Authorization and governance of unissued reserves.
- Exact epoch and annual reward arithmetic.
- Treatment of unclaimed rewards and validator penalties.
- A global issued-supply and remaining-supply check.

No reward may be issued twice, and no state transition may exceed the maximum supply.

## 6. Exchange and Reserve Controls

The exchange-platform allocation must have transparent accounting and independent custody controls. Market-maker incentives, user rewards, development spending, and emergency reserves must be separately tracked.

No exchange price, liquidity, listing, or financial return is promised.

## 7. Remaining Protocol Decisions

The following remain unspecified or require further implementation and review:

- Transaction fee policy.
- Validator bond requirements and delegation limits.
- Reward eligibility and distribution rules.
- Service-provider performance measurements.
- Slashing conditions and appeal procedures.
- Governance authority over treasury and reserves.
- Complete vesting and release schedules.
- Monetary consensus integration and independent security review.

The emission module is currently an isolated, tested software component. It is not yet connected to block finality, transaction validation, or production minting.
