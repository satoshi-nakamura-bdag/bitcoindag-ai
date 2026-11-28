#include "bdaghash_candidate0.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

static double seconds(struct timespec a, struct timespec b)
{
    return (double)(b.tv_sec - a.tv_sec) +
           (double)(b.tv_nsec - a.tv_nsec) / 1000000000.0;
}

static int run_test(uint32_t batch_size)
{
    BdagHashC0Context context;
    BdagHashC0Builder builder;
    struct timespec start, end, a, b;
    uint8_t *table = malloc(BDAGHASH_C0_TABLE_BYTES);
    uint32_t batches = 0U;
    double work_time = 0.0;

    if (table == NULL) {
        return 0;
    }

    memset(&context, 0x42, sizeof(context));

    if (!bdaghash_c0_builder_init(
            &context, BDAGHASH_C0_BLOCK_COUNT,
            table, BDAGHASH_C0_TABLE_BYTES, &builder)) {
        free(table);
        return 0;
    }

    clock_gettime(CLOCK_MONOTONIC, &start);

    while (!bdaghash_c0_builder_is_complete(&builder)) {
        clock_gettime(CLOCK_MONOTONIC, &a);

        if (!bdaghash_c0_builder_step(
                &builder, table,
                BDAGHASH_C0_TABLE_BYTES, batch_size)) {
            free(table);
            return 0;
        }

        clock_gettime(CLOCK_MONOTONIC, &b);
        work_time += seconds(a, b);
        ++batches;
    }

    clock_gettime(CLOCK_MONOTONIC, &end);

    printf("\nBatch size: %u\n", batch_size);
    printf("Batches: %u\n", batches);
    printf("Active work: %.3f seconds\n", work_time);
    printf("Total time: %.3f seconds\n", seconds(start, end));

    free(table);
    return 1;
}

int main(void)
{
    puts("BDAG-256 batch-size comparison");

    if (!run_test(1024U)) return 1;
    if (!run_test(2048U)) return 1;
    if (!run_test(4096U)) return 1;

    puts("\nAll comparisons completed.");
    return 0;
}
