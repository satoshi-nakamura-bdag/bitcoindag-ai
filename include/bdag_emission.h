#ifndef BDAG_EMISSION_H
#define BDAG_EMISSION_H

#include <stdbool.h>
#include <stdint.h>

#define BDAG_EMISSION_BASE_UNITS_PER_COIN UINT64_C(100000000)

#define BDAG_EMISSION_MAX_SUPPLY \
    UINT64_C(2100000000000000)

#define BDAG_EMISSION_MINING_ALLOCATION \
    UINT64_C(661500000000000)

#define BDAG_EMISSION_VALIDATOR_ALLOCATION \
    UINT64_C(283500000000000)

#define BDAG_EMISSION_INITIAL_MINING_REWARD \
    UINT64_C(66150000000000)

#define BDAG_EMISSION_INITIAL_VALIDATOR_REWARD \
    UINT64_C(28350000000000)

#define BDAG_EMISSION_REDUCTION_NUMERATOR UINT64_C(9)
#define BDAG_EMISSION_REDUCTION_DENOMINATOR UINT64_C(10)

typedef struct {
    uint64_t mining_base_units;
    uint64_t validator_base_units;
    uint64_t total_base_units;
} BdagEmissionReward;

bool bdag_emission_get_year(
    uint32_t year,
    BdagEmissionReward *reward
);

bool bdag_emission_get_cumulative(
    uint32_t year,
    BdagEmissionReward *reward
);

#endif
