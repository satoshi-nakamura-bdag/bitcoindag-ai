#ifndef BDAG_BLOCK_H
#define BDAG_BLOCK_H

#include "bdag_transaction.h"

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#define BDAG_BLOCK_VERSION 1U
#define BDAG_BLOCK_HASH_BYTES 32U
#define BDAG_BLOCK_MAX_PARENTS 16U
#define BDAG_BLOCK_MAX_TRANSACTIONS 4096U
#define BDAG_BLOCK_MAX_BYTES 1048576U

typedef struct {
    uint16_t version;
    uint8_t chain_id[32];
    uint64_t slot;
    uint64_t timestamp_hint;
    uint16_t parent_count;
    uint8_t parent_hashes[BDAG_BLOCK_MAX_PARENTS][BDAG_BLOCK_HASH_BYTES];
    BdagTransaction *transactions;
    size_t transaction_count;
} BdagBlock;

bool bdag_block_validate_structure(
    const BdagBlock *block,
    const uint8_t expected_chain_id[32]);

bool bdag_block_serialized_size(
    const BdagBlock *block,
    const uint8_t expected_chain_id[32],
    size_t *size_out);

bool bdag_block_serialize(
    const BdagBlock *block,
    const uint8_t expected_chain_id[32],
    uint8_t *buffer,
    size_t capacity,
    size_t *written);

/*
 * block_out must be zero-initialized and must not own allocated memory.
 * On failure, block_out remains unchanged.
 */
bool bdag_block_deserialize(
    const uint8_t *buffer,
    size_t length,
    const uint8_t expected_chain_id[32],
    BdagBlock *block_out);

bool bdag_block_compute_hash(
    const BdagBlock *block,
    const uint8_t expected_chain_id[32],
    uint8_t hash_out[BDAG_BLOCK_HASH_BYTES]);

/* Frees transaction arrays owned by a successfully deserialized block. */
void bdag_block_free(BdagBlock *block);

#endif
