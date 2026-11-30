#include "bdag_emission.h"

#include <stddef.h>

static uint64_t reduce_reward(uint64_t reward)
{
    return (reward * BDAG_EMISSION_REDUCTION_NUMERATOR) /
           BDAG_EMISSION_REDUCTION_DENOMINATOR;
}

bool bdag_emission_get_year(
    uint32_t year,
    BdagEmissionReward *reward
)
{
    uint32_t current_year;
    uint64_t mining;
    uint64_t validators;

    if (year == 0 || reward == NULL) {
        return false;
    }

    mining = BDAG_EMISSION_INITIAL_MINING_REWARD;
    validators = BDAG_EMISSION_INITIAL_VALIDATOR_REWARD;

    for (current_year = 1; current_year < year; ++current_year) {
        mining = reduce_reward(mining);
        validators = reduce_reward(validators);

        if (mining == 0 && validators == 0) {
            break;
        }
    }

    reward->mining_base_units = mining;
    reward->validator_base_units = validators;
    reward->total_base_units = mining + validators;

    return true;
}

bool bdag_emission_get_cumulative(
    uint32_t year,
    BdagEmissionReward *reward
)
{
    uint32_t current_year;
    uint64_t mining;
    uint64_t validators;
    uint64_t mining_total = 0;
    uint64_t validator_total = 0;

    if (year == 0 || reward == NULL) {
        return false;
    }

    mining = BDAG_EMISSION_INITIAL_MINING_REWARD;
    validators = BDAG_EMISSION_INITIAL_VALIDATOR_REWARD;

    for (current_year = 1; ; ++current_year) {
        if (mining > BDAG_EMISSION_MINING_ALLOCATION - mining_total) {
            return false;
        }

        if (validators >
            BDAG_EMISSION_VALIDATOR_ALLOCATION - validator_total) {
            return false;
        }

        mining_total += mining;
        validator_total += validators;

        if (current_year == year || (mining == 0 && validators == 0)) {
            break;
        }

        mining = reduce_reward(mining);
        validators = reduce_reward(validators);
    }

    reward->mining_base_units = mining_total;
    reward->validator_base_units = validator_total;
    reward->total_base_units = mining_total + validator_total;

    return true;
}
