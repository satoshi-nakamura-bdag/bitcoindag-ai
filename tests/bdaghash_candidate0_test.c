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
    BdagHashC0Builder builder;
    const uint32_t blocks = 4096U;
    const size_t bytes = (size_t)blocks * BDAGHASH_C0_BLOCK_BYTES;
    uint8_t *table = (uint8_t *)malloc(bytes);
    uint8_t *reference_table = (uint8_t *)malloc(bytes);
    CHECK(table != NULL);
    CHECK(reference_table != NULL);
    (void)memset(&context, 0x42, sizeof(context));
    (void)memset(payout, 0x19, sizeof(payout));

    CHECK(!bdaghash_c0_build_table(&context, 0U, table, bytes));
    CHECK(!bdaghash_c0_build_table(&context, blocks, table, bytes - 1U));
    CHECK(bdaghash_c0_builder_init(&context, blocks, table, bytes, &builder));
    CHECK(!bdaghash_c0_builder_is_complete(&builder));
    CHECK(bdaghash_c0_builder_step(&builder, table, bytes, 0U));
    CHECK(!bdaghash_c0_builder_is_complete(&builder));
    CHECK(bdaghash_c0_builder_step(&builder, table, bytes, 17U));
    CHECK(!bdaghash_c0_builder_is_complete(&builder));
    while (!bdaghash_c0_builder_is_complete(&builder)) {
        CHECK(bdaghash_c0_builder_step(&builder, table, bytes, 113U));
    }
    CHECK(bdaghash_c0_builder_is_complete(&builder));
    CHECK(bdaghash_c0_build_table(&context, blocks, reference_table, bytes));
    CHECK(memcmp(table, reference_table, bytes) == 0);
    CHECK(bdaghash_c0_digest(&context, payout, 7U, table, blocks, digest_a));
    CHECK(bdaghash_c0_digest(&context, payout, 7U, table, blocks, digest_b));
    CHECK(memcmp(digest_a, digest_b, sizeof(digest_a)) == 0);
    CHECK(bdaghash_c0_digest(&context, payout, 8U, table, blocks, digest_b));
    CHECK(memcmp(digest_a, digest_b, sizeof(digest_a)) != 0);

    free(reference_table);
    free(table);
    (void)puts("BDAGHASH Candidate-0 incremental equivalence tests passed.");
    return 0;
}
