#define _POSIX_C_SOURCE 200809L
#include <fcntl.h>
#include <unistd.h>
#include "bdaghash_candidate0.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <openssl/evp.h>

#define SNAPSHOT_PATH "build-android-termux/bdaghash-c0-snapshot.bin"
#define TEMP_PATH     "build-android-termux/bdaghash-c0-snapshot.tmp"
#define RESUME_BATCH  4096U
#define HALF_BLOCKS   (BDAGHASH_C0_BLOCK_COUNT / 2U)

static const unsigned char magic[16] = {
    'B','D','A','G','C','0','S','N',
    'A','P','S','H','O','T','2','\0'
};

static void make_context(BdagHashC0Context *context)
{
    memset(context, 0x42, sizeof(*context));
}

static int snapshot_checksum(
    const BdagHashC0Context *context,
    const BdagHashC0Builder *builder,
    const uint8_t *table,
    uint8_t checksum[32])
{
    EVP_MD_CTX *mdctx = EVP_MD_CTX_new();
    unsigned int digest_len = 0;
    int ok = 0;

    if (mdctx == NULL) {
        return 0;
    }

    if (EVP_DigestInit_ex(mdctx, EVP_sha256(), NULL) == 1 &&
        EVP_DigestUpdate(mdctx, magic, sizeof(magic)) == 1 &&
        EVP_DigestUpdate(mdctx, context, sizeof(*context)) == 1 &&
        EVP_DigestUpdate(mdctx, builder, sizeof(*builder)) == 1 &&
        EVP_DigestUpdate(mdctx, table, BDAGHASH_C0_TABLE_BYTES) == 1 &&
        EVP_DigestFinal_ex(mdctx, checksum, &digest_len) == 1 &&
        digest_len == 32U) {
        ok = 1;
    }

    EVP_MD_CTX_free(mdctx);
    return ok;
}

static int sync_snapshot_directory(void)
{
    int dir_fd = open("build-android-termux", O_RDONLY);
    if (dir_fd < 0) {
        perror("Cannot open snapshot directory");
        return 0;
    }

    if (fsync(dir_fd) != 0) {
        perror("Snapshot directory fsync failed");
        close(dir_fd);
        return 0;
    }

    if (close(dir_fd) != 0) {
        perror("Snapshot directory close failed");
        return 0;
    }

    return 1;
}

static int save_snapshot(void)
{
    BdagHashC0Context context;
    BdagHashC0Builder builder;
    uint8_t *table = NULL;
    uint8_t checksum[32];
    FILE *file = NULL;

    make_context(&context);
    table = malloc(BDAGHASH_C0_TABLE_BYTES);
    if (table == NULL) {
        fprintf(stderr, "Memory allocation failed.\n");
        return 1;
    }

    if (!bdaghash_c0_builder_init(
            &context, BDAGHASH_C0_BLOCK_COUNT,
            table, BDAGHASH_C0_TABLE_BYTES, &builder)) {
        fprintf(stderr, "Builder initialization failed.\n");
        free(table);
        return 1;
    }

    while (builder.next_index < HALF_BLOCKS) {
        if (!bdaghash_c0_builder_step(
                &builder, table, BDAGHASH_C0_TABLE_BYTES,
                RESUME_BATCH)) {
            fprintf(stderr, "Partial table construction failed.\n");
            free(table);
            return 1;
        }
    }

    printf("Built blocks: %u\n", builder.next_index);

    if (!snapshot_checksum(&context, &builder, table, checksum)) {
        fprintf(stderr, "Snapshot SHA-256 calculation failed.\\n");
        free(table);
        return 1;
    }

    printf("Snapshot SHA-256 calculated.\\n");
    printf("Saving snapshot to temporary file...\\n");

    file = fopen(TEMP_PATH, "wb");
    if (file == NULL) {
        perror("Cannot open temporary snapshot file");
        free(table);
        return 1;
    }

    if (fwrite(magic, 1, sizeof(magic), file) != sizeof(magic) ||
        fwrite(&context, 1, sizeof(context), file) != sizeof(context) ||
        fwrite(&builder, 1, sizeof(builder), file) != sizeof(builder) ||
        fwrite(table, 1, BDAGHASH_C0_TABLE_BYTES, file)
            != BDAGHASH_C0_TABLE_BYTES ||
        fwrite(checksum, 1, sizeof(checksum), file)
            != sizeof(checksum)) {
        fprintf(stderr, "Snapshot write failed.\n");
        fclose(file);
        remove(TEMP_PATH);
        free(table);
        return 1;
    }

    if (fflush(file) != 0) {
        perror("Snapshot flush failed");
        fclose(file);
        remove(TEMP_PATH);
        free(table);
        return 1;
    }

    if (fsync(fileno(file)) != 0) {
        perror("Snapshot file fsync failed");
        fclose(file);
        remove(TEMP_PATH);
        free(table);
        return 1;
    }

    if (fclose(file) != 0) {
        fprintf(stderr, "Snapshot close failed.\n");
        remove(TEMP_PATH);
        free(table);
        return 1;
    }
    file = NULL;

    if (rename(TEMP_PATH, SNAPSHOT_PATH) != 0) {
        perror("Snapshot rename failed");
        remove(TEMP_PATH);
        free(table);
        return 1;
    }

    if (!sync_snapshot_directory()) {
        fprintf(stderr,
                "Snapshot was renamed, but directory durability is uncertain.\n");
        free(table);
        return 1;
    }

    printf("Snapshot saved and synchronization completed.\n");
    printf("The program will now exit.\n");

    free(table);
    return 0;
}

static int resume_snapshot(void)
{
    BdagHashC0Context context, expected_context;
    BdagHashC0Builder builder;
    uint8_t *table = NULL;
    uint8_t *reference = NULL;
    unsigned char file_magic[16];
    uint8_t stored_checksum[32];
    uint8_t computed_checksum[32];
    FILE *file = NULL;
    int extra;
    int result = 1;

    make_context(&expected_context);

    table = malloc(BDAGHASH_C0_TABLE_BYTES);
    reference = malloc(BDAGHASH_C0_TABLE_BYTES);
    if (table == NULL || reference == NULL) {
        fprintf(stderr, "Memory allocation failed.\n");
        goto cleanup;
    }

    file = fopen(SNAPSHOT_PATH, "rb");
    if (file == NULL) {
        perror("Cannot open saved snapshot");
        goto cleanup;
    }

    if (fread(file_magic, 1, sizeof(file_magic), file)
            != sizeof(file_magic) ||
        memcmp(file_magic, magic, sizeof(magic)) != 0 ||
        fread(&context, 1, sizeof(context), file) != sizeof(context) ||
        fread(&builder, 1, sizeof(builder), file) != sizeof(builder) ||
        fread(table, 1, BDAGHASH_C0_TABLE_BYTES, file)
            != BDAGHASH_C0_TABLE_BYTES ||
        fread(stored_checksum, 1, sizeof(stored_checksum), file)
            != sizeof(stored_checksum)) {
        fprintf(stderr, "Snapshot is incomplete or invalid.\n");
        goto cleanup;
    }

    extra = fgetc(file);
    if (extra != EOF || ferror(file)) {
        fprintf(stderr, "Snapshot has unexpected trailing data or read error.\n");
        goto cleanup;
    }

    fclose(file);
    file = NULL;

    if (!snapshot_checksum(
            &context, &builder, table, computed_checksum)) {
        fprintf(stderr, "Snapshot SHA-256 calculation failed.\\n");
        goto cleanup;
    }

    if (memcmp(stored_checksum, computed_checksum,
               sizeof(stored_checksum)) != 0) {
        fprintf(stderr, "Snapshot SHA-256 checksum mismatch.\\n");
        goto cleanup;
    }

    printf("Snapshot SHA-256 verification: passed\\n");

    if (memcmp(&context, &expected_context, sizeof(context)) != 0) {
        fprintf(stderr, "Snapshot context mismatch.\n");
        goto cleanup;
    }

    printf("Snapshot loaded in a new process.\n");
    printf("Saved block index: %u\n", builder.next_index);
    printf("Validating saved state...\n");

    if (!bdaghash_c0_builder_validate(
            &context, &builder, table, BDAGHASH_C0_TABLE_BYTES)) {
        fprintf(stderr, "Saved state validation failed.\n");
        goto cleanup;
    }

    printf("Saved state validation: passed\n");
    printf("Resuming table construction...\n");

    while (!bdaghash_c0_builder_is_complete(&builder)) {
        if (!bdaghash_c0_builder_step(
                &builder, table, BDAGHASH_C0_TABLE_BYTES,
                RESUME_BATCH)) {
            fprintf(stderr, "Resume operation failed.\n");
            goto cleanup;
        }
    }

    printf("Resumed build: completed\n");
    printf("Building independent reference table...\n");

    if (!bdaghash_c0_build_table(
            &context, BDAGHASH_C0_BLOCK_COUNT,
            reference, BDAGHASH_C0_TABLE_BYTES)) {
        fprintf(stderr, "Reference build failed.\n");
        goto cleanup;
    }

    if (memcmp(table, reference, BDAGHASH_C0_TABLE_BYTES) != 0) {
        fprintf(stderr, "Full-table comparison: FAILED\n");
        goto cleanup;
    }

    printf("Full-table comparison: passed\n");
    printf("BDAG-256 disk persistence test passed.\n");
    result = 0;

cleanup:
    if (file != NULL) {
        fclose(file);
    }
    free(reference);
    free(table);
    return result;
}

static int simulate_interrupted_save(void)
{
    FILE *file = fopen(TEMP_PATH, "wb");
    if (file == NULL) {
        perror("Cannot open temporary snapshot file");
        return 1;
    }

    if (fwrite(magic, 1, sizeof(magic), file) != sizeof(magic) ||
        fflush(file) != 0) {
        fprintf(stderr, "Interrupted snapshot preparation failed.\n");
        fclose(file);
        return 1;
    }

    printf("Partial temporary snapshot written.\n");
    printf("Simulating abrupt process termination before rename.\n");
    fflush(stdout);

    _exit(99);
}

int main(int argc, char **argv)
{
    if (argc != 2) {
        fprintf(stderr, "Usage: %s save|resume|save-interrupt\n", argv[0]);
        return 2;
    }

    if (strcmp(argv[1], "save") == 0) {
        return save_snapshot();
    }

    if (strcmp(argv[1], "resume") == 0) {
        return resume_snapshot();
    }

    if (strcmp(argv[1], "save-interrupt") == 0) {
        return simulate_interrupted_save();
    }

    fprintf(stderr, "Unknown mode. Use save, resume, or save-interrupt.\n");
    return 2;
}
