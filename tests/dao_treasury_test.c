#include "dao_treasury.h"

#include <stdio.h>
#include <string.h>

#define CHECK(expr) do { if (!(expr)) { \
    (void)fprintf(stderr, "FAIL %s:%d: %s\n", __FILE__, __LINE__, #expr); \
    return 1; \
} } while (0)

static void make_hash(uint8_t hash[DAO_HASH_BYTES])
{
    size_t i;
    for (i = 0U; i < DAO_HASH_BYTES; ++i) hash[i] = (uint8_t)(i + 1U);
}

static int test_approved_payment_and_replay(void)
{
    DaoTreasury treasury;
    uint8_t hash[DAO_HASH_BYTES];
    uint64_t id = 0U;
    uint64_t available = 0U;
    make_hash(hash);
    dao_treasury_init(&treasury, 100000U);
    CHECK(dao_proposal_create(&treasury, 77U, 10000U, DAO_CATEGORY_GRANTS,
                              100U, 1000U, 6000U, 10U, hash, &id));
    CHECK(dao_vote_cast(&treasury, id, 1U, 70U, DAO_VOTE_FOR, 5U));
    CHECK(dao_vote_cast(&treasury, id, 2U, 10U, DAO_VOTE_AGAINST, 5U));
    CHECK(dao_proposal_finalize(&treasury, id, 11U, 3U));
    if (treasury.committed != 10000U) {
        (void)fprintf(stderr, "debug status=%d for=%llu against=%llu abstain=%llu committed=%llu\\n",
            (int)treasury.proposals[0].status,
            (unsigned long long)treasury.proposals[0].votes_for,
            (unsigned long long)treasury.proposals[0].votes_against,
            (unsigned long long)treasury.proposals[0].votes_abstain,
            (unsigned long long)treasury.committed);
    }
    (void)fprintf(stderr, "enum for=%d against=%d abstain=%d vote_count=%zu rec1_power=%llu rec1_choice=%d\\n", (int)DAO_VOTE_FOR, (int)DAO_VOTE_AGAINST, (int)DAO_VOTE_ABSTAIN, treasury.proposals[0].vote_count, (unsigned long long)treasury.proposals[0].votes[1].power, (int)treasury.proposals[0].votes[1].choice);
    CHECK(treasury.committed == 10000U);
    CHECK(!dao_treasury_execute(&treasury, id, 13U));
    CHECK(dao_treasury_execute(&treasury, id, 14U));
    CHECK(!dao_treasury_execute(&treasury, id, 15U));
    CHECK(treasury.balance == 90000U);
    CHECK(treasury.paid_total == 10000U);
    CHECK(treasury.committed == 0U);
    CHECK(dao_treasury_available(&treasury, &available));
    CHECK(available == 90000U);
    return 0;
}

static int test_duplicate_vote_and_quorum_failure(void)
{
    DaoTreasury treasury;
    uint8_t hash[DAO_HASH_BYTES];
    uint64_t id = 0U;
    make_hash(hash);
    dao_treasury_init(&treasury, 50000U);
    CHECK(dao_proposal_create(&treasury, 88U, 5000U, DAO_CATEGORY_SECURITY,
                              100U, 2000U, 5000U, 4U, hash, &id));
    CHECK(dao_vote_cast(&treasury, id, 9U, 10U, DAO_VOTE_FOR, 2U));
    CHECK(!dao_vote_cast(&treasury, id, 9U, 10U, DAO_VOTE_FOR, 2U));
    CHECK(dao_proposal_finalize(&treasury, id, 5U, 2U));
    CHECK(treasury.proposals[0].status == DAO_PROPOSAL_REJECTED);
    CHECK(treasury.committed == 0U);
    return 0;
}

static int test_pause_and_insufficient_funds(void)
{
    DaoTreasury treasury;
    uint8_t hash[DAO_HASH_BYTES];
    uint64_t id = 0U;
    make_hash(hash);
    dao_treasury_init(&treasury, 1000U);
    CHECK(!dao_proposal_create(&treasury, 99U, 1001U, DAO_CATEGORY_COMMUNITY,
                               100U, 1000U, 5000U, 2U, hash, &id));
    CHECK(dao_proposal_create(&treasury, 99U, 900U, DAO_CATEGORY_COMMUNITY,
                              100U, 1000U, 5000U, 2U, hash, &id));
    CHECK(dao_vote_cast(&treasury, id, 1U, 80U, DAO_VOTE_FOR, 1U));
    CHECK(dao_proposal_finalize(&treasury, id, 3U, 2U));
    CHECK(dao_treasury_set_pause(&treasury, true));
    CHECK(!dao_treasury_execute(&treasury, id, 5U));
    CHECK(dao_treasury_set_pause(&treasury, false));
    CHECK(dao_treasury_execute(&treasury, id, 5U));
    CHECK(treasury.balance == 100U);
    return 0;
}

static int test_vote_power_bounds_and_overflow(void)
{
    DaoTreasury treasury;
    uint8_t hash[DAO_HASH_BYTES];
    uint64_t id = 0U;
    make_hash(hash);
    dao_treasury_init(&treasury, UINT64_MAX);
    CHECK(dao_proposal_create(&treasury, 11U, UINT64_MAX, DAO_CATEGORY_PROTOCOL,
                              UINT64_MAX, 1U, 5000U, 3U, hash, &id));
    CHECK(!dao_vote_cast(&treasury, id, 1U, UINT64_MAX, DAO_VOTE_FOR, 1U));
    CHECK(dao_vote_cast(&treasury, id, 2U, UINT64_MAX - 1U, DAO_VOTE_FOR, 1U));
    CHECK(!dao_vote_cast(&treasury, id, 3U, 2U, DAO_VOTE_FOR, 1U));
    CHECK(!dao_treasury_execute(&treasury, id, 4U));
    return 0;
}

int main(void)
{
    CHECK(test_approved_payment_and_replay() == 0);
    CHECK(test_duplicate_vote_and_quorum_failure() == 0);
    CHECK(test_pause_and_insufficient_funds() == 0);
    CHECK(test_vote_power_bounds_and_overflow() == 0);
    (void)puts("DAO treasury prototype tests: PASS");
    return 0;
}
