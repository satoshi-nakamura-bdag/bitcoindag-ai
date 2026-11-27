#include "bdaghash_candidate0.h"

#include <inttypes.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>

static double elapsed_seconds(struct timespec start, struct timespec end)
{
    return (double)(end.tv_sec - start.tv_sec) +
           (double)(end.tv_nsec - start.tv_nsec) / 1000000000.0;
}

int main(int argc, char **argv)
{
    uint32_t blocks = 4096U;
    if (argc > 2) {
        (void)fprintf(stderr, "usage: %s [block-count|--full]\n", argv[0]);
        return EXIT_FAILURE;
    }
    if (argc == 2) {
        if (argv[1][0] == '-' && argv[1][1] == '-') {
            if (argv[1][2] != 'f' || argv[1][3] != 'u' ||
                argv[1][4] != 'l' || argv[1][5] != 'l' ||
                argv[1][6] != '\0') {
                (void)fprintf(stderr, "unknown option: %s\n", argv[1]);
                return EXIT_FAILURE;
            }
            blocks = BDAGHASH_C0_BLOCK_COUNT;
        } else {
            char *end = NULL;
            unsigned long parsed = strtoul(argv[1], &end, 10);
            if (end == argv[1] || *end != '\0' || parsed == 0UL ||
                parsed > (unsigned long)BDAGHASH_C0_BLOCK_COUNT) {
                (void)fprintf(stderr, "block-count must be 1..%u\n",
                              BDAGHASH_C0_BLOCK_COUNT);
                return EXIT_FAILURE;
            }
            blocks = (uint32_t)parsed;
        }
    }

    size_t table_bytes = (size_t)blocks * (size_t)BDAGHASH_C0_BLOCK_BYTES;
    uint8_t *table = malloc(table_bytes);
    if (table == NULL) {
        (void)fprintf(stderr, "allocation failed for %zu bytes\n", table_bytes);
        return EXIT_FAILURE;
    }

    BdagHashC0Context context = {0};
    for (size_t i = 0U; i < sizeof(context.chain_id); ++i) {
        context.chain_id[i] = (uint8_t)i;
        context.challenge_id[i] = (uint8_t)(i + 1U);
        context.checkpoint_hash[i] = (uint8_t)(i + 2U);
    }
    context.protocol_version = 1U;
    context.epoch = 1U;

    struct timespec wall_start;
    struct timespec wall_end;
    (void)timespec_get(&wall_start, TIME_UTC);
    clock_t cpu_start = clock();
    bool ok = bdaghash_c0_build_table(&context, blocks, table, table_bytes);
    clock_t cpu_end = clock();
    (void)timespec_get(&wall_end, TIME_UTC);

    if (!ok) {
        (void)fprintf(stderr, "table construction failed\n");
        free(table);
        return EXIT_FAILURE;
    }

    double wall = elapsed_seconds(wall_start, wall_end);
    double cpu = (double)(cpu_end - cpu_start) / (double)CLOCKS_PER_SEC;
    double mib = (double)table_bytes / (1024.0 * 1024.0);
    (void)printf("BDAG-256 Candidate-0 host reference benchmark\n");
    (void)printf("blocks: %" PRIu32 "\n", blocks);
    (void)printf("table memory: %zu bytes (%.2f MiB)\n", table_bytes, mib);
    (void)printf("wall time: %.6f s\n", wall);
    (void)printf("process CPU time: %.6f s\n", cpu);
    if (wall > 0.0) {
        (void)printf("construction throughput: %.2f MiB/s\n", mib / wall);
    }
    (void)printf("note: host-only measurement; not an Android/iOS, battery, or ASIC result\n");
    free(table);
    return EXIT_SUCCESS;
}
