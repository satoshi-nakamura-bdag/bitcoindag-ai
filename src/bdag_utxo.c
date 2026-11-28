#include "bdag_utxo.h"

#include <stdlib.h>
#include <string.h>

static bool valid_set(const BdagUtxoSet *set)
{
    if (set == NULL) {
        return false;
    }

    if (set->count > set->capacity) {
        return false;
    }

    if ((set->capacity == 0U) != (set->entries == NULL)) {
        return false;
    }

    return true;
}

bool bdag_utxo_set_init(BdagUtxoSet *set, size_t initial_capacity)
{
    BdagUtxo *entries = NULL;

    if (set == NULL) {
        return false;
    }
    if (set->entries != NULL || set->count != 0U || set->capacity != 0U) {
        return false;
    }
    if (initial_capacity == 0U) {
        return true;
    }
    if (initial_capacity > SIZE_MAX / sizeof(*entries)) {
        return false;
    }

    entries = calloc(initial_capacity, sizeof(*entries));
    if (entries == NULL) {
        return false;
    }

    set->entries = entries;
    set->capacity = initial_capacity;
    return true;
}

void bdag_utxo_set_free(BdagUtxoSet *set)
{
    if (set == NULL) {
        return;
    }

    free(set->entries);
    set->entries = NULL;
    set->count = 0U;
    set->capacity = 0U;
}

bool bdag_outpoint_equal(
    const BdagOutpoint *a,
    const BdagOutpoint *b)
{
    if (a == NULL || b == NULL) {
        return false;
    }

    return a->output_index == b->output_index &&
           memcmp(a->txid, b->txid, BDAG_UTXO_TXID_BYTES) == 0;
}

int bdag_outpoint_compare(
    const BdagOutpoint *a,
    const BdagOutpoint *b)
{
    int result;

    if (a == NULL || b == NULL) {
        return 0;
    }

    result = memcmp(a->txid, b->txid, BDAG_UTXO_TXID_BYTES);
    if (result != 0) {
        return result;
    }

    if (a->output_index < b->output_index) {
        return -1;
    }

    if (a->output_index > b->output_index) {
        return 1;
    }

    return 0;
}

static size_t find_position(
    const BdagUtxoSet *set,
    const BdagOutpoint *outpoint,
    bool *found)
{
    size_t low = 0U;
    size_t high = set->count;

    while (low < high) {
        size_t middle = low + (high - low) / 2U;
        int comparison = bdag_outpoint_compare(
            &set->entries[middle].outpoint,
            outpoint
        );

        if (comparison < 0) {
            low = middle + 1U;
        } else {
            high = middle;
        }
    }

    *found = low < set->count &&
             bdag_outpoint_equal(
                 &set->entries[low].outpoint,
                 outpoint
             );

    return low;
}

bool bdag_utxo_set_get(
    const BdagUtxoSet *set,
    const BdagOutpoint *outpoint,
    BdagUtxo *result)
{
    bool found;
    size_t position;

    if (!valid_set(set) || outpoint == NULL || result == NULL) {
        return false;
    }

    position = find_position(set, outpoint, &found);
    if (!found) {
        return false;
    }

    *result = set->entries[position];
    return true;
}

static bool reserve_entries(BdagUtxoSet *set, size_t required)
{
    size_t new_capacity;
    BdagUtxo *new_entries;

    if (required <= set->capacity) {
        return true;
    }

    new_capacity = set->capacity == 0U ? 8U : set->capacity;

    while (new_capacity < required) {
        if (new_capacity > SIZE_MAX / 2U) {
            new_capacity = required;
            break;
        }

        new_capacity *= 2U;
    }

    if (new_capacity > SIZE_MAX / sizeof(*new_entries)) {
        return false;
    }

    new_entries = realloc(
        set->entries,
        new_capacity * sizeof(*new_entries)
    );

    if (new_entries == NULL) {
        return false;
    }

    set->entries = new_entries;
    set->capacity = new_capacity;
    return true;
}

bool bdag_utxo_set_add(
    BdagUtxoSet *set,
    const BdagUtxo *utxo)
{
    BdagUtxo candidate;
    bool found;
    size_t position;
    uint64_t current_total;

    if (!valid_set(set) || utxo == NULL) {
        return false;
    }

    candidate = *utxo;

    if (candidate.amount == 0U ||
        candidate.amount > BDAG_UTXO_MAX_SUPPLY_BASE_UNITS ||
        set->count == SIZE_MAX ||
        !bdag_utxo_set_total(set, &current_total) ||
        candidate.amount > BDAG_UTXO_MAX_SUPPLY_BASE_UNITS - current_total) {
        return false;
    }

    position = find_position(set, &candidate.outpoint, &found);
    if (found) {
        return false;
    }

    if (!reserve_entries(set, set->count + 1U)) {
        return false;
    }

    if (position < set->count) {
        memmove(
            &set->entries[position + 1U],
            &set->entries[position],
            (set->count - position) * sizeof(*set->entries)
        );
    }

    set->entries[position] = candidate;
    ++set->count;

    return true;
}

bool bdag_utxo_set_remove(
    BdagUtxoSet *set,
    const BdagOutpoint *outpoint)
{
    bool found;
    size_t position;

    if (!valid_set(set) || outpoint == NULL) {
        return false;
    }

    position = find_position(set, outpoint, &found);
    if (!found) {
        return false;
    }

    if (position + 1U < set->count) {
        memmove(
            &set->entries[position],
            &set->entries[position + 1U],
            (set->count - position - 1U) * sizeof(*set->entries)
        );
    }

    --set->count;
    (void)memset(
        &set->entries[set->count],
        0,
        sizeof(*set->entries)
    );

    return true;
}

bool bdag_utxo_set_total(
    const BdagUtxoSet *set,
    uint64_t *total)
{
    uint64_t sum = 0U;
    size_t i;

    if (!valid_set(set) || total == NULL) {
        return false;
    }

    for (i = 0U; i < set->count; ++i) {
        uint64_t amount = set->entries[i].amount;

        if (amount == 0U ||
            amount > BDAG_UTXO_MAX_SUPPLY_BASE_UNITS ||
            UINT64_MAX - sum < amount) {
            return false;
        }

        sum += amount;

        if (sum > BDAG_UTXO_MAX_SUPPLY_BASE_UNITS) {
            return false;
        }
    }

    *total = sum;
    return true;
}
