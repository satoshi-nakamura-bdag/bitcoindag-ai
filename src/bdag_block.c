#include "bdag_block.h"

#include "bdag_crypto.h"

#include <stdlib.h>
#include <string.h>

static const uint8_t BLOCK_HASH_DOMAIN[] = "BDAG-BLOCK-V1";

static void write_u16_be(uint8_t *out, uint16_t value)
{
    out[0] = (uint8_t)(value >> 8);
    out[1] = (uint8_t)value;
}

static void write_u32_be(uint8_t *out, uint32_t value)
{
    out[0] = (uint8_t)(value >> 24);
    out[1] = (uint8_t)(value >> 16);
    out[2] = (uint8_t)(value >> 8);
    out[3] = (uint8_t)value;
}

static void write_u64_be(uint8_t *out, uint64_t value)
{
    size_t i;

    for (i = 0U; i < 8U; ++i) {
        out[i] = (uint8_t)(value >> (56U - (unsigned int)(i * 8U)));
    }
}

static uint16_t read_u16_be(const uint8_t *in)
{
    return (uint16_t)(((uint16_t)in[0] << 8) | (uint16_t)in[1]);
}

static uint32_t read_u32_be(const uint8_t *in)
{
    return ((uint32_t)in[0] << 24) |
           ((uint32_t)in[1] << 16) |
           ((uint32_t)in[2] << 8) |
           (uint32_t)in[3];
}

static uint64_t read_u64_be(const uint8_t *in)
{
    uint64_t value = 0U;
    size_t i;

    for (i = 0U; i < 8U; ++i) {
        value = (value << 8) | (uint64_t)in[i];
    }

    return value;
}

static int compare_hashes(const void *left, const void *right)
{
    return memcmp(left, right, BDAG_BLOCK_HASH_BYTES);
}

static bool block_transactions_unique(const BdagBlock *block)
{
    uint8_t *txids;
    size_t i;
    size_t bytes;

    if (block->transaction_count < 2U) {
        return true;
    }

    if (block->transaction_count > SIZE_MAX / BDAG_BLOCK_HASH_BYTES) {
        return false;
    }

    bytes = block->transaction_count * BDAG_BLOCK_HASH_BYTES;
    txids = malloc(bytes);
    if (txids == NULL) {
        return false;
    }

    for (i = 0U; i < block->transaction_count; ++i) {
        if (!bdag_transaction_compute_txid(
                &block->transactions[i],
                txids + i * BDAG_BLOCK_HASH_BYTES)) {
            free(txids);
            return false;
        }
    }

    qsort(txids, block->transaction_count, BDAG_BLOCK_HASH_BYTES,
          compare_hashes);

    for (i = 1U; i < block->transaction_count; ++i) {
        if (memcmp(txids + (i - 1U) * BDAG_BLOCK_HASH_BYTES,
                   txids + i * BDAG_BLOCK_HASH_BYTES,
                   BDAG_BLOCK_HASH_BYTES) == 0) {
            free(txids);
            return false;
        }
    }

    free(txids);
    return true;
}

bool bdag_block_validate_structure(
    const BdagBlock *block,
    const uint8_t expected_chain_id[32])
{
    size_t i;

    if (block == NULL || expected_chain_id == NULL ||
        block->version != BDAG_BLOCK_VERSION ||
        memcmp(block->chain_id, expected_chain_id, 32U) != 0 ||
        block->parent_count == 0U ||
        block->parent_count > BDAG_BLOCK_MAX_PARENTS ||
        block->transaction_count > BDAG_BLOCK_MAX_TRANSACTIONS ||
        (block->transaction_count != 0U && block->transactions == NULL)) {
        return false;
    }

    for (i = 1U; i < (size_t)block->parent_count; ++i) {
        if (memcmp(block->parent_hashes[i - 1U],
                   block->parent_hashes[i],
                   BDAG_BLOCK_HASH_BYTES) >= 0) {
            return false;
        }
    }

    for (i = 0U; i < block->transaction_count; ++i) {
        if (!bdag_transaction_validate_structure(&block->transactions[i]) ||
            memcmp(block->transactions[i].chain_id, block->chain_id, 32U) != 0) {
            return false;
        }
    }

    return block_transactions_unique(block);
}

bool bdag_block_serialized_size(
    const BdagBlock *block,
    const uint8_t expected_chain_id[32],
    size_t *size_out)
{
    size_t result = 54U;
    size_t i;

    if (size_out == NULL ||
        !bdag_block_validate_structure(block, expected_chain_id)) {
        return false;
    }

    if (result > BDAG_BLOCK_MAX_BYTES -
                 (size_t)block->parent_count * BDAG_BLOCK_HASH_BYTES) {
        return false;
    }
    result += (size_t)block->parent_count * BDAG_BLOCK_HASH_BYTES;

    for (i = 0U; i < block->transaction_count; ++i) {
        size_t tx_size;

        if (!bdag_transaction_serialized_size(
                &block->transactions[i], &tx_size) ||
            tx_size == 0U || tx_size > UINT32_MAX ||
            result > BDAG_BLOCK_MAX_BYTES - 4U ||
            tx_size > BDAG_BLOCK_MAX_BYTES - result - 4U) {
            return false;
        }

        result += 4U + tx_size;
    }

    if (result > BDAG_BLOCK_MAX_BYTES) {
        return false;
    }

    *size_out = result;
    return true;
}

bool bdag_block_serialize(
    const BdagBlock *block,
    const uint8_t expected_chain_id[32],
    uint8_t *buffer,
    size_t capacity,
    size_t *written)
{
    size_t required;
    size_t offset = 0U;
    size_t i;

    if (buffer == NULL || written == NULL ||
        !bdag_block_serialized_size(block, expected_chain_id, &required) ||
        capacity < required) {
        return false;
    }

    write_u16_be(buffer + offset, block->version);
    offset += 2U;
    memcpy(buffer + offset, block->chain_id, 32U);
    offset += 32U;
    write_u64_be(buffer + offset, block->slot);
    offset += 8U;
    write_u64_be(buffer + offset, block->timestamp_hint);
    offset += 8U;
    write_u16_be(buffer + offset, block->parent_count);
    offset += 2U;

    for (i = 0U; i < (size_t)block->parent_count; ++i) {
        memcpy(buffer + offset, block->parent_hashes[i], BDAG_BLOCK_HASH_BYTES);
        offset += BDAG_BLOCK_HASH_BYTES;
    }

    write_u16_be(buffer + offset, (uint16_t)block->transaction_count);
    offset += 2U;

    for (i = 0U; i < block->transaction_count; ++i) {
        size_t tx_size;
        size_t tx_written = 0U;

        if (!bdag_transaction_serialized_size(
                &block->transactions[i], &tx_size) ||
            tx_size > UINT32_MAX) {
            return false;
        }

        write_u32_be(buffer + offset, (uint32_t)tx_size);
        offset += 4U;

        if (!bdag_transaction_serialize(
                &block->transactions[i],
                buffer + offset,
                capacity - offset,
                &tx_written) ||
            tx_written != tx_size) {
            return false;
        }
        offset += tx_written;
    }

    if (offset != required) {
        return false;
    }

    *written = offset;
    return true;
}

bool bdag_block_deserialize(
    const uint8_t *buffer,
    size_t length,
    const uint8_t expected_chain_id[32],
    BdagBlock *block_out)
{
    BdagBlock temporary = {0};
    size_t offset = 0U;
    size_t i;
    uint16_t transaction_count;

    if (buffer == NULL || expected_chain_id == NULL || block_out == NULL ||
        length < 86U || length > BDAG_BLOCK_MAX_BYTES ||
        block_out->version != 0U || block_out->transactions != NULL ||
        block_out->transaction_count != 0U || block_out->parent_count != 0U) {
        return false;
    }

    temporary.version = read_u16_be(buffer + offset);
    offset += 2U;
    memcpy(temporary.chain_id, buffer + offset, 32U);
    offset += 32U;
    temporary.slot = read_u64_be(buffer + offset);
    offset += 8U;
    temporary.timestamp_hint = read_u64_be(buffer + offset);
    offset += 8U;
    temporary.parent_count = read_u16_be(buffer + offset);
    offset += 2U;

    if (temporary.version != BDAG_BLOCK_VERSION ||
        memcmp(temporary.chain_id, expected_chain_id, 32U) != 0 ||
        temporary.parent_count == 0U ||
        temporary.parent_count > BDAG_BLOCK_MAX_PARENTS ||
        length - offset < (size_t)temporary.parent_count *
                          BDAG_BLOCK_HASH_BYTES + 2U) {
        return false;
    }

    for (i = 0U; i < (size_t)temporary.parent_count; ++i) {
        memcpy(temporary.parent_hashes[i], buffer + offset,
               BDAG_BLOCK_HASH_BYTES);
        offset += BDAG_BLOCK_HASH_BYTES;
    }

    transaction_count = read_u16_be(buffer + offset);
    offset += 2U;

    if (transaction_count > BDAG_BLOCK_MAX_TRANSACTIONS) {
        return false;
    }

    temporary.transaction_count = (size_t)transaction_count;
    if (temporary.transaction_count != 0U) {
        temporary.transactions = calloc(
            temporary.transaction_count, sizeof(*temporary.transactions));
        if (temporary.transactions == NULL) {
            return false;
        }
    }

    for (i = 0U; i < temporary.transaction_count; ++i) {
        uint32_t tx_length;
        size_t remaining;

        if (offset > length || length - offset < 4U) {
            bdag_block_free(&temporary);
            return false;
        }

        tx_length = read_u32_be(buffer + offset);
        offset += 4U;
        remaining = length - offset;

        if (tx_length == 0U ||
            tx_length > BDAG_TRANSACTION_MAX_BYTES ||
            (size_t)tx_length > remaining ||
            !bdag_transaction_deserialize(
                buffer + offset, (size_t)tx_length,
                &temporary.transactions[i])) {
            bdag_block_free(&temporary);
            return false;
        }
        offset += (size_t)tx_length;
    }

    if (offset != length ||
        !bdag_block_validate_structure(&temporary, expected_chain_id)) {
        bdag_block_free(&temporary);
        return false;
    }

    *block_out = temporary;
    return true;
}

bool bdag_block_compute_hash(
    const BdagBlock *block,
    const uint8_t expected_chain_id[32],
    uint8_t hash_out[BDAG_BLOCK_HASH_BYTES])
{
    uint8_t *serialized;
    size_t serialized_size;
    size_t written = 0U;
    BdagCryptoSha256Part parts[2];
    bool success;

    if (hash_out == NULL ||
        !bdag_block_serialized_size(block, expected_chain_id, &serialized_size)) {
        return false;
    }

    serialized = malloc(serialized_size);
    if (serialized == NULL) {
        return false;
    }

    if (!bdag_block_serialize(
            block, expected_chain_id, serialized,
            serialized_size, &written) ||
        written != serialized_size) {
        free(serialized);
        return false;
    }

    parts[0].data = BLOCK_HASH_DOMAIN;
    parts[0].length = sizeof(BLOCK_HASH_DOMAIN) - 1U;
    parts[1].data = serialized;
    parts[1].length = serialized_size;
    success = bdag_crypto_sha256_parts(parts, 2U, hash_out);
    free(serialized);
    return success;
}

void bdag_block_free(BdagBlock *block)
{
    size_t i;

    if (block == NULL) {
        return;
    }

    for (i = 0U; i < block->transaction_count; ++i) {
        bdag_transaction_free(&block->transactions[i]);
    }
    free(block->transactions);
    (void)memset(block, 0, sizeof(*block));
}
