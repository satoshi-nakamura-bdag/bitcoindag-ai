#include "bdag_emission.h"

#include <stdio.h>
#include <stdlib.h>

#define CHECK(condition) do { \
    if (!(condition)) { \
        fprintf(stderr, "FAIL: %s:%d: %s\n", \
                __FILE__, __LINE__, #condition); \
        exit(EXIT_FAILURE); \
    } \
} while (0)

static void test_initial_reward(void)
{
    BdagEmissionReward reward;

    CHECK(bdag_emission_get_year(1, &reward));
    CHECK(reward.mining_base_units ==
          BDAG_EMISSION_INITIAL_MINING_REWARD);
    CHECK(reward.validator_base_units ==
          BDAG_EMISSION_INITIAL_VALIDATOR_REWARD);
    CHECK(reward.total_base_units == UINT64_C(94500000000000));
}

static void test_annual_reduction(void)
{
    BdagEmissionReward first;
    BdagEmissionReward second;

    CHECK(bdag_emission_get_year(1, &first));
    CHECK(bdag_emission_get_year(2, &second));

    CHECK(second.mining_base_units == first.mining_base_units * 9 / 10);
    CHECK(second.validator_base_units ==
          first.validator_base_units * 9 / 10);
}

static void test_twenty_year_emission(void)
{
    BdagEmissionReward cumulative;
    BdagEmissionReward year_twenty;

    CHECK(bdag_emission_get_cumulative(20, &cumulative));
    CHECK(bdag_emission_get_year(20, &year_twenty));

    CHECK(cumulative.total_base_units == UINT64_C(830110061411873));
    CHECK(cumulative.total_base_units <
          BDAG_EMISSION_MINING_ALLOCATION +
          BDAG_EMISSION_VALIDATOR_ALLOCATION);
    CHECK(year_twenty.total_base_units == UINT64_C(12765548732003));
}

static void test_long_term_tail(void)
{
    BdagEmissionReward year_twenty;
    BdagEmissionReward year_twenty_one;
    BdagEmissionReward cumulative;

    CHECK(bdag_emission_get_year(20, &year_twenty));
    CHECK(bdag_emission_get_year(21, &year_twenty_one));

    CHECK(year_twenty_one.total_base_units > 0);
    CHECK(year_twenty_one.total_base_units <
          year_twenty.total_base_units);

    CHECK(bdag_emission_get_cumulative(100, &cumulative));
    CHECK(cumulative.mining_base_units <=
          BDAG_EMISSION_MINING_ALLOCATION);
    CHECK(cumulative.validator_base_units <=
          BDAG_EMISSION_VALIDATOR_ALLOCATION);
}

static void test_invalid_arguments(void)
{
    BdagEmissionReward reward;

    CHECK(!bdag_emission_get_year(0, &reward));
    CHECK(!bdag_emission_get_year(1, NULL));
    CHECK(!bdag_emission_get_cumulative(0, &reward));
    CHECK(!bdag_emission_get_cumulative(1, NULL));
}

static void test_maximum_year_input(void)
{
    BdagEmissionReward year_result;
    BdagEmissionReward cumulative_result;
    BdagEmissionReward reference;

    CHECK(bdag_emission_get_year(UINT32_MAX, &year_result));
    CHECK(year_result.mining_base_units == 0);
    CHECK(year_result.validator_base_units == 0);
    CHECK(year_result.total_base_units == 0);

    CHECK(bdag_emission_get_cumulative(
        UINT32_MAX, &cumulative_result
    ));

    CHECK(bdag_emission_get_cumulative(1000, &reference));

    CHECK(cumulative_result.total_base_units ==
          UINT64_C(944999999997508));
    CHECK(cumulative_result.mining_base_units ==
          UINT64_C(661499999998757));
    CHECK(cumulative_result.validator_base_units ==
          UINT64_C(283499999998751));

    CHECK(cumulative_result.total_base_units ==
          reference.total_base_units);
    CHECK(cumulative_result.mining_base_units ==
          reference.mining_base_units);
    CHECK(cumulative_result.validator_base_units ==
          reference.validator_base_units);
}

int main(void)
{
    test_initial_reward();
    test_annual_reduction();
    test_twenty_year_emission();
    test_long_term_tail();
    test_invalid_arguments();
    test_maximum_year_input();

    puts("All BDAG emission tests passed.");
    return EXIT_SUCCESS;
}
