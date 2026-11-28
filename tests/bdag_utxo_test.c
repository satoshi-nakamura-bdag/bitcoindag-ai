#include "bdag_utxo.h"

#include <stdio.h>
#include <string.h>

#define CHECK(expr) do { \
    if (!(expr)) { \
        fprintf(stderr, "FAIL: %s:%d: %s\n", __FILE__, __LINE__, #expr); \
        return 1; \
    } \
} while (0)

static BdagUtxo make_utxo(uint8_t txid_byte, uint32_t index, uint64_t amount)
{
    BdagUtxo utxo;

    (void)memset(&utxo, 0, sizeof(utxo));
    (void)memset(utxo.outpoint.txid, txid_byte, BDAG_UTXO_TXID_BYTES);
    utxo.outpoint.output_index = index;
    utxo.amount = amount;
    utxo.lock_type = 1U;

    return utxo;
}

int main(void)
{
    BdagUtxoSet set = {0};
    BdagUtxo first = make_utxo(0x20U, 0U, 100U);
    BdagUtxo second = make_utxo(0x10U, 1U, 200U);
    BdagUtxo third = make_utxo(0x20U, 1U, 300U);
    BdagUtxo invalid = make_utxo(0x30U, 0U, 0U);
    BdagUtxo result;
    BdagOutpoint missing = {{0}, 99U};
    uint64_t total = 0U;
    size_t i;

    CHECK(bdag_utxo_set_init(&set, 1U));
    CHECK(set.count == 0U);
    CHECK(set.capacity == 1U);
    CHECK(!bdag_utxo_set_init(&set, 2U));
    CHECK(set.entries != NULL);
    CHECK(set.count == 0U);
    CHECK(set.capacity == 1U);

    CHECK(bdag_utxo_set_add(&set, &first));
    CHECK(!bdag_utxo_set_add(&set, &set.entries[0]));
    CHECK(set.count == 1U);
    CHECK(bdag_outpoint_equal(
        &set.entries[0].outpoint,
        &first.outpoint
    ));
    CHECK(bdag_utxo_set_add(&set, &second));
    CHECK(bdag_utxo_set_add(&set, &third));
    CHECK(set.count == 3U);
    CHECK(set.capacity >= 3U);

    CHECK(bdag_outpoint_compare(
        &set.entries[0].outpoint,
        &set.entries[1].outpoint) < 0);
    CHECK(bdag_outpoint_compare(
        &set.entries[1].outpoint,
        &set.entries[2].outpoint) < 0);

    for (i = 1U; i < set.count; ++i) {
        CHECK(bdag_outpoint_compare(
            &set.entries[i - 1U].outpoint,
            &set.entries[i].outpoint) < 0);
    }

    CHECK(!bdag_utxo_set_add(&set, &first));
    CHECK(!bdag_utxo_set_add(&set, &invalid));
    CHECK(set.count == 3U);

    CHECK(bdag_utxo_set_get(&set, &first.outpoint, &result));
    CHECK(result.amount == first.amount);
    CHECK(result.lock_type == first.lock_type);

    CHECK(!bdag_utxo_set_get(&set, &missing, &result));

    CHECK(bdag_utxo_set_total(&set, &total));
    CHECK(total == 600U);

    CHECK(bdag_utxo_set_remove(&set, &second.outpoint));
    CHECK(set.count == 2U);
    CHECK(!bdag_utxo_set_get(&set, &second.outpoint, &result));
    CHECK(!bdag_utxo_set_remove(&set, &second.outpoint));

    CHECK(bdag_utxo_set_total(&set, &total));
    CHECK(total == 400U);

    CHECK(bdag_utxo_set_remove(&set, &first.outpoint));
    CHECK(set.count == 1U);
    CHECK(bdag_utxo_set_remove(&set, &third.outpoint));
    CHECK(set.count == 0U);
    CHECK(bdag_utxo_set_total(&set, &total));
    CHECK(total == 0U);

    bdag_utxo_set_free(&set);
    CHECK(set.entries == NULL);
    CHECK(set.count == 0U);
    CHECK(set.capacity == 0U);

    bdag_utxo_set_free(&set);
    CHECK(set.entries == NULL);
    CHECK(set.count == 0U);
    CHECK(set.capacity == 0U);

    CHECK(bdag_utxo_set_init(&set, 0U));
    CHECK(bdag_utxo_set_add(&set, &first));
    CHECK(set.count == 1U);
    bdag_utxo_set_free(&set);

    {
        BdagUtxo maximum = make_utxo(
            0x40U, 0U, BDAG_UTXO_MAX_SUPPLY_BASE_UNITS);
        BdagUtxo excess = make_utxo(0x41U, 0U, 1U);

        CHECK(bdag_utxo_set_init(&set, 0U));
        CHECK(bdag_utxo_set_add(&set, &maximum));
        CHECK(!bdag_utxo_set_add(&set, &excess));
        CHECK(set.count == 1U);
        CHECK(bdag_utxo_set_total(&set, &total));
        CHECK(total == BDAG_UTXO_MAX_SUPPLY_BASE_UNITS);
        bdag_utxo_set_free(&set);
    }

    {
        BdagUtxoSet middle_set = {0};
        BdagUtxo left = make_utxo(0x51U, 0U, 100U);
        BdagUtxo middle = make_utxo(0x52U, 0U, 200U);
        BdagUtxo right = make_utxo(0x53U, 0U, 300U);

        CHECK(bdag_utxo_set_init(&middle_set, 3U));
        CHECK(bdag_utxo_set_add(&middle_set, &right));
        CHECK(bdag_utxo_set_add(&middle_set, &left));
        CHECK(bdag_utxo_set_add(&middle_set, &middle));
        CHECK(bdag_utxo_set_remove(&middle_set, &middle.outpoint));
        CHECK(middle_set.count == 2U);
        CHECK(bdag_outpoint_equal(&middle_set.entries[0].outpoint, &left.outpoint));
        CHECK(bdag_outpoint_equal(&middle_set.entries[1].outpoint, &right.outpoint));
        bdag_utxo_set_free(&middle_set);
    }

    {
        BdagUtxoSet overflow_set = {0};

        CHECK(!bdag_utxo_set_init(&overflow_set, SIZE_MAX));
        CHECK(overflow_set.entries == NULL);
        CHECK(overflow_set.count == 0U);
        CHECK(overflow_set.capacity == 0U);
    }

    {
        BdagUtxoSet invalid_set = {0};
        BdagUtxo invalid_entry = make_utxo(0x61U, 0U, 100U);
        BdagUtxo invalid_result;
        uint64_t invalid_total = 0U;

        invalid_set.count = 1U;
        CHECK(!bdag_utxo_set_get(&invalid_set, &invalid_entry.outpoint, &invalid_result));
        CHECK(!bdag_utxo_set_add(&invalid_set, &invalid_entry));
        CHECK(!bdag_utxo_set_remove(&invalid_set, &invalid_entry.outpoint));
        CHECK(!bdag_utxo_set_total(&invalid_set, &invalid_total));
        CHECK(invalid_set.entries == NULL);
        CHECK(invalid_set.count == 1U);
        CHECK(invalid_set.capacity == 0U);
        invalid_set.count = 0U;

        invalid_set.entries = &invalid_entry;
        CHECK(!bdag_utxo_set_total(&invalid_set, &invalid_total));

        invalid_set.entries = NULL;
        invalid_set.capacity = 1U;
        CHECK(!bdag_utxo_set_total(&invalid_set, &invalid_total));

        invalid_set.capacity = 0U;
    }

    printf("BDAG UTXO tests: PASS\n");
    return 0;
}
