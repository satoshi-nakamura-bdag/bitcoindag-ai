#include "bdaghash_candidate0.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define RESUME_BATCH 4096U

int main(void)
{
    BdagHashC0Context context;
    BdagHashC0Builder builder, resumed_builder;
    uint8_t *table = NULL;
    uint8_t *reference = NULL;
    const uint32_t blocks = BDAGHASH_C0_BLOCK_COUNT;
    const size_t bytes = BDAGHASH_C0_TABLE_BYTES;

    (void)memset(&context, 0x42, sizeof(context));

    table = (uint8_t *)malloc(bytes);
    reference = (uint8_t *)malloc(bytes);

    if (table == NULL || reference == NULL) {
        (void)fprintf(stderr, "Memory allocation failed\n");
        free(reference);
        free(table);
        return 1;
    }

    if (!bdaghash_c0_builder_init(&context, blocks, table,
                                  bytes, &builder)) {
        (void)fprintf(stderr, "Builder initialization failed\n");
        free(reference);
        free(table);
        return 1;
    }

    puts("BDAG-256 full-table pause/resume test");

    while (builder.next_index < blocks / 2U) {
        if (!bdaghash_c0_builder_step(&builder, table, bytes,
                                      RESUME_BATCH)) {
            (void)fprintf(stderr, "Initial build failed\n");
            free(reference);
            free(table);
            return 1;
        }
    }

    (void)memcpy(&resumed_builder, &builder, sizeof(builder));

    printf("Paused at block: %u\n", resumed_builder.next_index);
    puts("Validating saved state...");

    if (!bdaghash_c0_builder_validate(&context, &resumed_builder,
                                      table, bytes)) {
        (void)fprintf(stderr, "Saved state validation failed\n");
        free(reference);
        free(table);
        return 1;
    }

    puts("Saved state validation: passed");
    puts("Resuming build...");

    while (!bdaghash_c0_builder_is_complete(&resumed_builder)) {
        if (!bdaghash_c0_builder_step(&resumed_builder, table, bytes,
                                      RESUME_BATCH)) {
            (void)fprintf(stderr, "Resume failed\n");
            free(reference);
            free(table);
            return 1;
        }
    }

    puts("Resumed build: completed");

    if (!bdaghash_c0_build_table(&context, blocks, reference, bytes)) {
        (void)fprintf(stderr, "Reference build failed\n");
        free(reference);
        free(table);
        return 1;
    }

    if (memcmp(table, reference, bytes) != 0) {
        (void)fprintf(stderr, "Table comparison failed\n");
        free(reference);
        free(table);
        return 1;
    }

    puts("Full-table comparison: passed");
    puts("BDAG-256 pause/resume test passed");

    free(reference);
    free(table);
    return 0;
}
