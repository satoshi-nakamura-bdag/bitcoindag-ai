#include "bdaghash_candidate0.h"

#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#define LITE_BATCH_BLOCKS 4096U
#define LITE_PAUSE_MS 250L

static double elapsed_seconds(struct timespec start,
                              struct timespec end)
{
    return (double)(end.tv_sec - start.tv_sec) +
           (double)(end.tv_nsec - start.tv_nsec) / 1000000000.0;
}

static int pause_ms(long milliseconds)
{
    struct timespec request;
    request.tv_sec = milliseconds / 1000L;
    request.tv_nsec = (milliseconds % 1000L) * 1000000L;

    while (nanosleep(&request, &request) != 0) {
        if (errno != EINTR) {
            return 0;
        }
    }

    return 1;
}

int main(void)
{
    BdagHashC0Context context;
    BdagHashC0Builder builder;
    struct timespec start, end;
    uint8_t *table;
    uint32_t batches = 0U;
    double work_seconds = 0.0;
    double pause_seconds = 0.0;

    (void)memset(&context, 0x42, sizeof(context));

    table = malloc(BDAGHASH_C0_TABLE_BYTES);
    if (table == NULL) {
        (void)fprintf(stderr, "Table allocation failed\n");
        return 1;
    }

    if (!bdaghash_c0_builder_init(
            &context,
            BDAGHASH_C0_BLOCK_COUNT,
            table,
            BDAGHASH_C0_TABLE_BYTES,
            &builder)) {
        free(table);
        return 1;
    }

    (void)puts("BDAG-256 Candidate-0 Lite scheduler test");
    (void)printf("Total blocks: %u\n", BDAGHASH_C0_BLOCK_COUNT);
    (void)printf("Batch blocks: %u\n", LITE_BATCH_BLOCKS);
    (void)printf("Pause between batches: %ld ms\n", LITE_PAUSE_MS);

    (void)clock_gettime(CLOCK_MONOTONIC, &start);

    while (!bdaghash_c0_builder_is_complete(&builder)) {
        struct timespec work_start, work_end;
        struct timespec pause_start, pause_end;

        (void)clock_gettime(CLOCK_MONOTONIC, &work_start);

        if (!bdaghash_c0_builder_step(
                &builder,
                table,
                BDAGHASH_C0_TABLE_BYTES,
                LITE_BATCH_BLOCKS)) {
            free(table);
            return 1;
        }

        (void)clock_gettime(CLOCK_MONOTONIC, &work_end);
        work_seconds += elapsed_seconds(work_start, work_end);
        ++batches;

        if (!bdaghash_c0_builder_is_complete(&builder)) {
            (void)clock_gettime(CLOCK_MONOTONIC, &pause_start);

            if (!pause_ms(LITE_PAUSE_MS)) {
                free(table);
                return 1;
            }

            (void)clock_gettime(CLOCK_MONOTONIC, &pause_end);
            pause_seconds += elapsed_seconds(pause_start, pause_end);
        }
    }

    (void)clock_gettime(CLOCK_MONOTONIC, &end);

    (void)printf("Completed: %s\n",
        bdaghash_c0_builder_is_complete(&builder) ? "yes" : "no");
    (void)printf("Batches: %u\n", batches);
    (void)printf("Work time: %.3f s\n", work_seconds);
    (void)printf("Pause time: %.3f s\n", pause_seconds);
    (void)printf("Total elapsed: %.3f s\n",
        elapsed_seconds(start, end));

    free(table);
    return 0;
}
