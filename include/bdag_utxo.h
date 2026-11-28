#ifndef BDAG_UTXO_H
#define BDAG_UTXO_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#define BDAG_UTXO_TXID_BYTES 32U
#define BDAG_UTXO_LOCK_DATA_BYTES 32U
#define BDAG_UTXO_MAX_SUPPLY_BASE_UNITS UINT64_C(2100000000000000)

typedef struct {
    uint8_t txid[BDAG_UTXO_TXID_BYTES];
    uint32_t output_index;
} BdagOutpoint;

typedef struct {
    BdagOutpoint outpoint;
    uint64_t amount;
    uint8_t lock_type;
    uint8_t lock_data[BDAG_UTXO_LOCK_DATA_BYTES];
} BdagUtxo;

typedef struct {
    BdagUtxo *entries;
    size_t count;
    size_t capacity;
} BdagUtxoSet;

/* Initialize only a zero-initialized set: BdagUtxoSet set = {0}. */
bool bdag_utxo_set_init(BdagUtxoSet *set, size_t initial_capacity);

/* Accepts NULL; otherwise set must be zero-initialized or initialized. */
void bdag_utxo_set_free(BdagUtxoSet *set);

bool bdag_outpoint_equal(
    const BdagOutpoint *a,
    const BdagOutpoint *b
);

/* Both arguments must be non-NULL; returns negative, zero, or positive. */
int bdag_outpoint_compare(
    const BdagOutpoint *a,
    const BdagOutpoint *b
);

bool bdag_utxo_set_get(
    const BdagUtxoSet *set,
    const BdagOutpoint *outpoint,
    BdagUtxo *result
);

bool bdag_utxo_set_add(
    BdagUtxoSet *set,
    const BdagUtxo *utxo
);

bool bdag_utxo_set_remove(
    BdagUtxoSet *set,
    const BdagOutpoint *outpoint
);

bool bdag_utxo_set_total(
    const BdagUtxoSet *set,
    uint64_t *total
);

#endif
