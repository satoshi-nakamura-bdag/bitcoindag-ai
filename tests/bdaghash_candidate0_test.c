#include "bdaghash_candidate0.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define CHECK(x) do { if (!(x)) { \
    (void)fprintf(stderr, "FAIL %s:%d: %s\\n", __FILE__, __LINE__, #x); \
    return 1; \
} } while (0)

int main(void)
{
    BdagHashC0Context context;
    uint8_t payout[32], digest_a[32], digest_b[32];
    BdagHashC0Builder builder, resumed_builder;
    uint32_t resume_slice = 0U;
    const uint32_t blocks = 4096U;
    const size_t bytes = (size_t)blocks * BDAGHASH_C0_BLOCK_BYTES;
    uint8_t *table = (uint8_t *)malloc(bytes);
    uint8_t *reference_table = (uint8_t *)malloc(bytes);
    uint8_t *resumed_table = (uint8_t *)malloc(bytes);
    CHECK(table != NULL);
    CHECK(reference_table != NULL);
    CHECK(resumed_table != NULL);
    (void)memset(table, 0, bytes);
    (void)memset(&context, 0x42, sizeof(context));
    (void)memset(payout, 0x19, sizeof(payout));

    CHECK(!bdaghash_c0_build_table(&context, 0U, table, bytes));
    CHECK(!bdaghash_c0_build_table(&context, blocks, table, bytes - 1U));
    CHECK(!bdaghash_c0_builder_init(
        &context, BDAGHASH_C0_BLOCK_COUNT + 1U, table, bytes, &builder));
    CHECK(!bdaghash_c0_digest(
        &context, payout, 7U, table, BDAGHASH_C0_BLOCK_COUNT + 1U, digest_a));
    CHECK(bdaghash_c0_builder_init(&context, blocks, table, bytes, &builder));
    CHECK(!bdaghash_c0_builder_is_complete(&builder));
    CHECK(bdaghash_c0_builder_step(&builder, table, bytes, 0U));
    CHECK(!bdaghash_c0_builder_is_complete(&builder));
    CHECK(bdaghash_c0_builder_step(&builder, table, bytes, 17U));
    CHECK(!bdaghash_c0_builder_is_complete(&builder));

    /* Simulate a trusted local pause by snapshotting both caller-owned values. */
    (void)memcpy(resumed_table, table, bytes);
    (void)memcpy(&resumed_builder, &builder, sizeof(builder));
    CHECK(bdaghash_c0_builder_validate(&context, &resumed_builder,
                                       resumed_table, bytes));

    /* Reject corruption in the table, builder state, and resume index. */
    resumed_table[7U] ^= 0x01U;
    CHECK(!bdaghash_c0_builder_validate(&context, &resumed_builder,
                                        resumed_table, bytes));
    resumed_table[7U] ^= 0x01U;
    resumed_builder.last_block[0] ^= 0x01U;
    CHECK(!bdaghash_c0_builder_validate(&context, &resumed_builder,
                                        resumed_table, bytes));
    resumed_builder.last_block[0] ^= 0x01U;
    ++resumed_builder.next_index;
    CHECK(!bdaghash_c0_builder_validate(&context, &resumed_builder,
                                        resumed_table, bytes));
    --resumed_builder.next_index;
    CHECK(bdaghash_c0_builder_validate(&context, &resumed_builder,
                                       resumed_table, bytes));

    while (!bdaghash_c0_builder_is_complete(&builder)) {
        CHECK(bdaghash_c0_builder_step(&builder, table, bytes, 113U));
    }
    CHECK(bdaghash_c0_builder_is_complete(&builder));
    CHECK(bdaghash_c0_build_table(&context, blocks, reference_table, bytes));
    CHECK(memcmp(table, reference_table, bytes) == 0);

    /* Resume the snapshot with changing slice sizes and compare every byte. */
    while (!bdaghash_c0_builder_is_complete(&resumed_builder)) {
        static const uint32_t slices[] = { 1U, 29U, 257U, 13U };
        const uint32_t slice = slices[resume_slice % 4U];
        CHECK(bdaghash_c0_builder_step(&resumed_builder, resumed_table,
                                       bytes, slice));
        ++resume_slice;
    }
    CHECK(bdaghash_c0_builder_is_complete(&resumed_builder));
    CHECK(memcmp(resumed_table, reference_table, bytes) == 0);
    CHECK(bdaghash_c0_digest(&context, payout, 7U, table, blocks, digest_a));
    CHECK(bdaghash_c0_digest(&context, payout, 7U, table, blocks, digest_b));
    CHECK(memcmp(digest_a, digest_b, sizeof(digest_a)) == 0);
    CHECK(bdaghash_c0_digest(&context, payout, 8U, table, blocks, digest_b));
    CHECK(memcmp(digest_a, digest_b, sizeof(digest_a)) != 0);

    free(resumed_table);
    free(reference_table);
    free(table);
    (void)puts("BDAGHASH Candidate-0 incremental equivalence tests passed.");
    return 0;
}
