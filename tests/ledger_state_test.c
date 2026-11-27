#include "ledger_state.h"

#include <stdio.h>
#include <stdint.h>

#define CHECK(expr) do { if (!(expr)) { \
    (void)fprintf(stderr, "FAIL %s:%d: %s\n", __FILE__, __LINE__, #expr); \
    return 1; \
} } while (0)

static int test_genesis_and_transfer(void)
{
    BdagLedgerState state;
    uint64_t balance = 0U;
    bool eligible = false;
    bdag_ledger_init(&state);
    CHECK(bdag_ledger_add_genesis_account(&state, 1U, 1000U, true));
    CHECK(bdag_ledger_add_genesis_account(&state, 2U, 50U, false));
    CHECK(!bdag_ledger_add_genesis_account(&state, 1U, 1U, true));
    CHECK(bdag_ledger_seal_genesis(&state));
    CHECK(!bdag_ledger_add_genesis_account(&state, 3U, 1U, true));
    CHECK(bdag_ledger_transfer(&state, 1U, 2U, 250U));
    CHECK(bdag_ledger_get_balance(&state, 1U, &balance));
    CHECK(balance == 750U);
    CHECK(bdag_ledger_get_balance(&state, 2U, &balance));
    CHECK(balance == 300U);
    CHECK(bdag_ledger_is_voting_eligible(&state, 1U, &eligible));
    CHECK(eligible);
    CHECK(bdag_ledger_is_voting_eligible(&state, 2U, &eligible));
    CHECK(!eligible);
    return 0;
}

static int test_rejected_transfers(void)
{
    BdagLedgerState state;
    uint64_t balance = 0U;
    bdag_ledger_init(&state);
    CHECK(bdag_ledger_add_genesis_account(&state, 10U, 5U, true));
    CHECK(bdag_ledger_add_genesis_account(&state, 11U, UINT64_MAX, true));
    CHECK(bdag_ledger_seal_genesis(&state));
    CHECK(!bdag_ledger_transfer(&state, 10U, 11U, 1U));
    CHECK(!bdag_ledger_transfer(&state, 10U, 10U, 1U));
    CHECK(!bdag_ledger_transfer(&state, 10U, 11U, 0U));
    CHECK(!bdag_ledger_transfer(&state, 10U, 99U, 1U));
    CHECK(!bdag_ledger_transfer(&state, 99U, 10U, 1U));
    CHECK(!bdag_ledger_transfer(&state, 10U, 11U, 6U));
    CHECK(bdag_ledger_get_balance(&state, 10U, &balance));
    CHECK(balance == 5U);
    return 0;
}

int main(void)
{
    CHECK(test_genesis_and_transfer() == 0);
    CHECK(test_rejected_transfers() == 0);
    (void)puts("BDAG ledger state prototype tests: PASS");
    return 0;
}
