#include "bdaghash_candidate0.h"

#include <openssl/evp.h>
#include <string.h>

static void store_le32(uint8_t out[4], uint32_t value)
{
    out[0] = (uint8_t)value;
    out[1] = (uint8_t)(value >> 8);
    out[2] = (uint8_t)(value >> 16);
    out[3] = (uint8_t)(value >> 24);
}

static void store_le64(uint8_t out[8], uint64_t value)
{
    size_t i;
    for (i = 0U; i < 8U; ++i) out[i] = (uint8_t)(value >> (8U * i));
}

static bool table_bytes_for_blocks(uint32_t block_count, size_t *required_size)
{
    const size_t count = (size_t)block_count;

    if (required_size == NULL || count == 0U ||
        block_count > BDAGHASH_C0_BLOCK_COUNT ||
        (size_t)BDAGHASH_C0_BLOCK_BYTES > SIZE_MAX / count)
        return false;

    *required_size = count * (size_t)BDAGHASH_C0_BLOCK_BYTES;
    return true;
}

/* Reuse one EVP context across a whole table/walk: allocating a context for
 * each of the million table blocks would be wasteful on low-end devices. */
static bool sha256_parts(EVP_MD_CTX *ctx,
                         const uint8_t *const parts[],
                         const size_t lengths[],
                         size_t count,
                         uint8_t out[32])
{
    unsigned int out_len = 0U;
    size_t i;
    if (ctx == NULL || EVP_DigestInit_ex(ctx, EVP_sha256(), NULL) != 1) return false;
    for (i = 0U; i < count; ++i) {
        if (lengths[i] != 0U && parts[i] == NULL) return false;
        if (EVP_DigestUpdate(ctx, parts[i], lengths[i]) != 1) return false;
    }
    return EVP_DigestFinal_ex(ctx, out, &out_len) == 1 && out_len == 32U;
}

static bool make_seed(EVP_MD_CTX *ctx,
                      const BdagHashC0Context *context,
                      uint8_t seed[32])
{
    static const uint8_t label[] = "BDAGHASH/SEED/V1";
    uint8_t encoded[BDAGHASH_C0_CONTEXT_BYTES];
    const uint8_t *parts[2];
    size_t lengths[2];
    size_t offset = 0U;

    if (context == NULL) return false;
    (void)memcpy(encoded + offset, context->chain_id, 32U); offset += 32U;
    store_le32(encoded + offset, context->protocol_version); offset += 4U;
    store_le64(encoded + offset, context->epoch); offset += 8U;
    (void)memcpy(encoded + offset, context->challenge_id, 32U); offset += 32U;
    (void)memcpy(encoded + offset, context->checkpoint_hash, 32U); offset += 32U;
    if (offset != sizeof(encoded)) return false;
    parts[0] = label; lengths[0] = sizeof(label) - 1U;
    parts[1] = encoded; lengths[1] = sizeof(encoded);
    return sha256_parts(ctx, parts, lengths, 2U, seed);
}

bool bdaghash_c0_builder_init(const BdagHashC0Context *context,
                              uint32_t block_count,
                              uint8_t *table,
                              size_t table_size,
                              BdagHashC0Builder *builder)
{
    static const uint8_t label0[] = "BDAGHASH/TABLE0/V1";
    const uint8_t *parts[3];
    size_t lengths[3];
    size_t required_size;
    uint8_t index_le[8];
    EVP_MD_CTX *ctx;
    bool ok = false;

    if (context == NULL || table == NULL || builder == NULL ||
        !table_bytes_for_blocks(block_count, &required_size) ||
        table_size < required_size) return false;

    (void)memset(builder, 0, sizeof(*builder));
    ctx = EVP_MD_CTX_new();
    if (ctx == NULL) return false;
    if (!make_seed(ctx, context, builder->seed)) goto done;

    store_le64(index_le, 0U);
    parts[0] = label0; lengths[0] = sizeof(label0) - 1U;
    parts[1] = builder->seed; lengths[1] = sizeof(builder->seed);
    parts[2] = index_le; lengths[2] = sizeof(index_le);
    if (!sha256_parts(ctx, parts, lengths, 3U, table)) goto done;

    (void)memcpy(builder->last_block, table, BDAGHASH_C0_BLOCK_BYTES);
    builder->block_count = block_count;
    builder->next_index = 1U;
    builder->initialized = true;
    ok = true;
done:
    EVP_MD_CTX_free(ctx);
    return ok;
}

bool bdaghash_c0_builder_step(BdagHashC0Builder *builder,
                              uint8_t *table,
                              size_t table_size,
                              uint32_t max_blocks)
{
    static const uint8_t labeln[] = "BDAGHASH/TABLE/V1";
    const uint8_t *parts[4];
    size_t lengths[4];
    size_t required_size;
    uint8_t index_le[8], next_block[32];
    uint32_t completed = 0U;
    EVP_MD_CTX *ctx;
    bool ok = false;

    if (builder == NULL || table == NULL || !builder->initialized ||
        !table_bytes_for_blocks(builder->block_count, &required_size) ||
        table_size < required_size ||
        builder->next_index == 0U ||
        builder->next_index > builder->block_count) return false;
    if (max_blocks == 0U || builder->next_index == builder->block_count) return true;

    ctx = EVP_MD_CTX_new();
    if (ctx == NULL) return false;
    parts[0] = labeln; lengths[0] = sizeof(labeln) - 1U;
    parts[1] = builder->seed; lengths[1] = sizeof(builder->seed);

    while (completed < max_blocks && builder->next_index < builder->block_count) {
        const size_t offset = (size_t)builder->next_index * BDAGHASH_C0_BLOCK_BYTES;
        store_le64(index_le, (uint64_t)builder->next_index);
        parts[2] = index_le; lengths[2] = sizeof(index_le);
        parts[3] = builder->last_block; lengths[3] = sizeof(builder->last_block);
        if (!sha256_parts(ctx, parts, lengths, 4U, next_block)) goto done;
        (void)memcpy(table + offset, next_block, sizeof(next_block));
        (void)memcpy(builder->last_block, next_block, sizeof(next_block));
        ++builder->next_index;
        ++completed;
    }
    ok = true;
done:
    EVP_MD_CTX_free(ctx);
    return ok;
}


/* Validate a trusted-resume snapshot before continuing. This deliberately
 * replays the built prefix: it detects corruption anywhere in that prefix,
 * not only a mismatch in the final block. Call on resume, not every slice. */
bool bdaghash_c0_builder_validate(const BdagHashC0Context *context,
                                  const BdagHashC0Builder *builder,
                                  const uint8_t *table,
                                  size_t table_size)
{
    static const uint8_t label0[] = "BDAGHASH/TABLE0/V1";
    static const uint8_t labeln[] = "BDAGHASH/TABLE/V1";
    const uint8_t *parts[4];
    size_t lengths[4];
    size_t required_size;
    uint8_t seed[32], index_le[8], expected[32];
    uint32_t i;
    EVP_MD_CTX *ctx;
    bool ok = false;

    if (context == NULL || builder == NULL || table == NULL ||
        !builder->initialized || builder->block_count == 0U ||
        builder->next_index == 0U ||
        builder->next_index > builder->block_count ||
        !table_bytes_for_blocks(builder->block_count, &required_size) ||
        table_size < required_size)
        return false;

    ctx = EVP_MD_CTX_new();
    if (ctx == NULL) return false;
    if (!make_seed(ctx, context, seed) ||
        memcmp(seed, builder->seed, sizeof(seed)) != 0)
        goto done;

    store_le64(index_le, 0U);
    parts[0] = label0; lengths[0] = sizeof(label0) - 1U;
    parts[1] = seed; lengths[1] = sizeof(seed);
    parts[2] = index_le; lengths[2] = sizeof(index_le);
    if (!sha256_parts(ctx, parts, lengths, 3U, expected) ||
        memcmp(expected, table, sizeof(expected)) != 0)
        goto done;

    for (i = 1U; i < builder->next_index; ++i) {
        store_le64(index_le, (uint64_t)i);
        parts[0] = labeln; lengths[0] = sizeof(labeln) - 1U;
        parts[1] = seed; lengths[1] = sizeof(seed);
        parts[2] = index_le; lengths[2] = sizeof(index_le);
        parts[3] = table + (size_t)(i - 1U) * BDAGHASH_C0_BLOCK_BYTES;
        lengths[3] = BDAGHASH_C0_BLOCK_BYTES;
        if (!sha256_parts(ctx, parts, lengths, 4U, expected) ||
            memcmp(expected, table + (size_t)i * BDAGHASH_C0_BLOCK_BYTES,
                   sizeof(expected)) != 0)
            goto done;
    }

    if (memcmp(expected, builder->last_block, sizeof(expected)) != 0)
        goto done;
    ok = true;
done:
    EVP_MD_CTX_free(ctx);
    return ok;
}

bool bdaghash_c0_builder_is_complete(const BdagHashC0Builder *builder)
{
    return builder != NULL && builder->initialized &&
           builder->block_count != 0U &&
           builder->next_index == builder->block_count;
}

bool bdaghash_c0_build_table(const BdagHashC0Context *context,
                             uint32_t block_count,
                             uint8_t *table,
                             size_t table_size)
{
    BdagHashC0Builder builder;
    if (!bdaghash_c0_builder_init(context, block_count, table, table_size, &builder))
        return false;
    while (!bdaghash_c0_builder_is_complete(&builder)) {
        if (!bdaghash_c0_builder_step(&builder, table, table_size, 4096U))
            return false;
    }
    return true;
}

bool bdaghash_c0_digest(const BdagHashC0Context *context,
                        const uint8_t payout_id[32],
                        uint64_t nonce,
                        const uint8_t *table,
                        uint32_t block_count,
                        uint8_t digest[32])
{
    static const uint8_t start_label[] = "BDAGHASH/START/V1";
    static const uint8_t index_label[] = "BDAGHASH/INDEX/V1";
    static const uint8_t step_label[] = "BDAGHASH/STEP/V1";
    static const uint8_t final_label[] = "BDAGHASH/FINAL/V1";
    uint8_t seed[32], nonce_le[8], step_le[8], state[32], q[32];
    uint8_t final_digest[32];
    const uint8_t *parts[5];
    size_t lengths[5];
    size_t required_size;
    uint32_t j;
    EVP_MD_CTX *ctx;
    bool ok = false;

    if (context == NULL || payout_id == NULL || table == NULL ||
        digest == NULL ||
        !table_bytes_for_blocks(block_count, &required_size)) return false;
    ctx = EVP_MD_CTX_new();
    if (ctx == NULL) return false;
    if (!make_seed(ctx, context, seed)) goto done;

    store_le64(nonce_le, nonce);
    parts[0] = start_label; lengths[0] = sizeof(start_label) - 1U;
    parts[1] = seed; lengths[1] = sizeof(seed);
    parts[2] = payout_id; lengths[2] = 32U;
    parts[3] = nonce_le; lengths[3] = sizeof(nonce_le);
    if (!sha256_parts(ctx, parts, lengths, 4U, state)) goto done;

    for (j = 0U; j < BDAGHASH_C0_WALK_STEPS; ++j) {
        uint64_t x;
        uint32_t index;
        const uint8_t *word;
        store_le64(step_le, (uint64_t)j);
        parts[0] = index_label; lengths[0] = sizeof(index_label) - 1U;
        parts[1] = state; lengths[1] = sizeof(state);
        parts[2] = step_le; lengths[2] = sizeof(step_le);
        if (!sha256_parts(ctx, parts, lengths, 3U, q)) goto done;
        x = (uint64_t)q[0] | ((uint64_t)q[1] << 8) |
            ((uint64_t)q[2] << 16) | ((uint64_t)q[3] << 24) |
            ((uint64_t)q[4] << 32) | ((uint64_t)q[5] << 40) |
            ((uint64_t)q[6] << 48) | ((uint64_t)q[7] << 56);
        index = (uint32_t)(x % (uint64_t)block_count);
        word = table + (size_t)index * BDAGHASH_C0_BLOCK_BYTES;
        parts[0] = step_label; lengths[0] = sizeof(step_label) - 1U;
        parts[1] = state; lengths[1] = sizeof(state);
        parts[2] = word; lengths[2] = BDAGHASH_C0_BLOCK_BYTES;
        parts[3] = step_le; lengths[3] = sizeof(step_le);
        if (!sha256_parts(ctx, parts, lengths, 4U, state)) goto done;
    }

    parts[0] = final_label; lengths[0] = sizeof(final_label) - 1U;
    parts[1] = seed; lengths[1] = sizeof(seed);
    parts[2] = payout_id; lengths[2] = 32U;
    parts[3] = nonce_le; lengths[3] = sizeof(nonce_le);
    parts[4] = state; lengths[4] = sizeof(state);
    if (!sha256_parts(ctx, parts, lengths, 5U, final_digest)) goto done;
    (void)memcpy(digest, final_digest, sizeof(final_digest));
    ok = true;
done:
    EVP_MD_CTX_free(ctx);
    return ok;
}
