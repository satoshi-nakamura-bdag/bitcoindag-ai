# BDAG Tokenomics — Working Draft

**Status:** allocation direction recorded; issuance and vesting rules remain unresolved.

## 1. Asset parameters

- Name: BitcoinDAG AI
- Ticker: BDAG
- Maximum supply: 21,000,000 BDAG
- Precision: 8 decimal places
- Base units per BDAG: 100,000,000
- Maximum base units: 2,100,000,000,000,000

All consensus accounting must use integer base units.

## 2. Current allocation plan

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

## 3. Proposed exchange-platform sub-allocation

| Purpose | BDAG |
|---|---:|
| Token inventory for sale | 500,000 |
| Development and security | 150,000 |
| Market-maker incentives | 150,000 |
| User rewards | 100,000 |
| Emergency reserve | 100,000 |
| **Total** | **1,000,000** |

The 500,000 BDAG inventory is an asset inventory, not cash or stablecoin liquidity. A functioning exchange also requires separately funded quote-asset reserves, custody controls, operational security, and applicable legal/compliance review.

## 4. Reward split — provisional

The current proposal divides the 9,450,000 BDAG mining/validator reward allocation as:
- 70% mining: 6,615,000 BDAG.
- 30% validators/delegation: 2,835,000 BDAG.

A 10% annual reduction over 20 years has been discussed, but the initial annual amount, rounding, final-year adjustment, and whether these allocations are newly issued over time or reserved at genesis have not been finalized.

## 5. Critical unresolved issuance question

An allocation table is not an issuance schedule. Before coding monetary consensus rules, the project must decide for every category:
- genesis issuance versus future emissions;
- vesting/cliff and unlock schedule;
- who controls unissued reserves and under what governance;
- whether rewards are minted, transferred from a reserve, or both;
- exact annual/epoch arithmetic and rounding;
- treatment of unclaimed rewards and validator penalties.

The sum of all genesis balances plus all future mintable rewards must never exceed 21,000,000 BDAG. The implementation must enforce this invariant in integer base units.

## 6. Not yet specified

Transaction fees, validator bond amounts, delegation limits, reward eligibility, service-provider measurements, slashing conditions, governance controls, treasury disclosures, and complete vesting schedules remain open. No exchange price, liquidity, or return is promised.
