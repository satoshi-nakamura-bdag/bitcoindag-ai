#include "bdag_utxo_storage.h"

#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

#define CHECK(expr) do { \
    if (!(expr)) { \
        fprintf(stderr, "FAIL: %s:%d: %s\n", __FILE__, __LINE__, #expr); \
        return 1; \
    } \
} while (0)

static BdagUtxo make_utxo(
    uint8_t txid_byte,
    uint32_t index,
    uint64_t amount)
{
    BdagUtxo utxo;

    (void)memset(&utxo, 0, sizeof(utxo));
    (void)memset(
        utxo.outpoint.txid,
        txid_byte,
        BDAG_UTXO_TXID_BYTES);

    utxo.outpoint.output_index = index;
    utxo.amount = amount;
    utxo.lock_type = 1U;
    (void)memset(utxo.lock_data, (int)txid_byte, sizeof(utxo.lock_data));

    return utxo;
}

static int sets_equal(
    const BdagUtxoSet *left,
    const BdagUtxoSet *right)
{
    size_t i;

    if (left == NULL || right == NULL ||
        left->count != right->count) {
        return 0;
    }

    for (i = 0U; i < left->count; ++i) {
        const BdagUtxo *a = &left->entries[i];
        const BdagUtxo *b = &right->entries[i];

        if (!bdag_outpoint_equal(&a->outpoint, &b->outpoint) ||
            a->amount != b->amount ||
            a->lock_type != b->lock_type ||
            memcmp(a->lock_data, b->lock_data,
                   BDAG_UTXO_LOCK_DATA_BYTES) != 0) {
            return 0;
        }
    }

    return 1;
}

static int test_roundtrip_and_deterministic_encoding(void)
{
    BdagUtxoSet source = {0};
    BdagUtxoSet decoded = {0};
    BdagUtxo first = make_utxo(0x20U, 0U, 100U);
    BdagUtxo second = make_utxo(0x10U, 1U, 200U);
    BdagUtxo third = make_utxo(0x30U, 2U, 300U);
    uint8_t *first_buffer = NULL;
    uint8_t *second_buffer = NULL;
    size_t encoded_size = 0U;
    size_t first_written = 0U;
    size_t second_written = 0U;
    int result = 1;

    CHECK(bdag_utxo_set_init(&source, 0U));
    CHECK(bdag_utxo_set_init(&decoded, 0U));

    CHECK(bdag_utxo_set_add(&source, &first));
    CHECK(bdag_utxo_set_add(&source, &second));
    CHECK(bdag_utxo_set_add(&source, &third));

    CHECK(bdag_utxo_storage_encoded_size(&source, &encoded_size));
    CHECK(encoded_size ==
          BDAG_UTXO_STORAGE_HEADER_SIZE +
          source.count * BDAG_UTXO_STORAGE_RECORD_SIZE);

    first_buffer = malloc(encoded_size);
    second_buffer = malloc(encoded_size);
    CHECK(first_buffer != NULL);
    CHECK(second_buffer != NULL);

    CHECK(bdag_utxo_storage_encode(
        &source, first_buffer, encoded_size, &first_written));
    CHECK(bdag_utxo_storage_encode(
        &source, second_buffer, encoded_size, &second_written));

    CHECK(first_written == encoded_size);
    CHECK(second_written == encoded_size);
    CHECK(memcmp(first_buffer, second_buffer, encoded_size) == 0);

    CHECK(bdag_utxo_storage_decode(
        first_buffer, first_written, &decoded));
    CHECK(sets_equal(&source, &decoded));

    result = 0;

    free(first_buffer);
    free(second_buffer);
    bdag_utxo_set_free(&source);
    bdag_utxo_set_free(&decoded);

    return result;
}

static int test_invalid_decode_preserves_state(void)
{
    BdagUtxoSet source = {0};
    BdagUtxoSet destination = {0};
    BdagUtxo funding = make_utxo(0x41U, 0U, 700U);
    BdagUtxo existing = make_utxo(0x51U, 1U, 900U);
    uint8_t *buffer = NULL;
    size_t encoded_size = 0U;
    size_t written = 0U;
    size_t i;

    CHECK(bdag_utxo_set_init(&source, 0U));
    CHECK(bdag_utxo_set_init(&destination, 0U));
    CHECK(bdag_utxo_set_add(&source, &funding));
    CHECK(bdag_utxo_set_add(&destination, &existing));

    CHECK(bdag_utxo_storage_encoded_size(&source, &encoded_size));
    buffer = malloc(encoded_size + 1U);
    CHECK(buffer != NULL);

    CHECK(bdag_utxo_storage_encode(
        &source, buffer, encoded_size, &written));

    for (i = 0U; i < written; ++i) {
        CHECK(!bdag_utxo_storage_decode(buffer, i, &destination));
        CHECK(destination.count == 1U);
        CHECK(destination.entries[0].amount == existing.amount);
        CHECK(bdag_outpoint_equal(
            &destination.entries[0].outpoint,
            &existing.outpoint));
    }

    buffer[BDAG_UTXO_STORAGE_HEADER_SIZE] ^= 0x01U;
    CHECK(!bdag_utxo_storage_decode(buffer, written, &destination));
    CHECK(destination.count == 1U);
    CHECK(destination.entries[0].amount == existing.amount);

    buffer[BDAG_UTXO_STORAGE_HEADER_SIZE] ^= 0x01U;
    buffer[written] = 0U;
    CHECK(!bdag_utxo_storage_decode(
        buffer, written + 1U, &destination));
    CHECK(destination.count == 1U);
    CHECK(destination.entries[0].amount == existing.amount);

    free(buffer);
    bdag_utxo_set_free(&source);
    bdag_utxo_set_free(&destination);

    return 0;
}

static int test_invalid_set_rejected(void)
{
    BdagUtxoSet set = {0};
    BdagUtxo entry = make_utxo(0x61U, 0U, 500U);
    uint8_t buffer[BDAG_UTXO_STORAGE_HEADER_SIZE +
                   BDAG_UTXO_STORAGE_RECORD_SIZE];
    size_t written = 0U;
    size_t encoded_size = 0U;

    CHECK(bdag_utxo_set_init(&set, 0U));
    CHECK(bdag_utxo_set_add(&set, &entry));

    set.entries[0].lock_type = 2U;

    CHECK(!bdag_utxo_storage_encoded_size(&set, &encoded_size));
    CHECK(!bdag_utxo_storage_encode(
        &set, buffer, sizeof(buffer), &written));

    set.entries[0].lock_type = 1U;
    set.entries[0].amount = 0U;

    CHECK(!bdag_utxo_storage_encoded_size(&set, &encoded_size));

    bdag_utxo_set_free(&set);
    return 0;
}

static int test_file_save_load_and_permissions(void)
{
    BdagUtxoSet source = {0};
    BdagUtxoSet loaded = {0};
    BdagUtxo first = make_utxo(0x71U, 0U, 1200U);
    BdagUtxo second = make_utxo(0x72U, 1U, 3400U);
    char path[] = "./bdag-utxo-storage-XXXXXX";
    int fd;
    struct stat st;

    CHECK(bdag_utxo_set_init(&source, 0U));
    CHECK(bdag_utxo_set_init(&loaded, 0U));
    CHECK(bdag_utxo_set_add(&source, &first));
    CHECK(bdag_utxo_set_add(&source, &second));

    fd = mkstemp(path);
    CHECK(fd >= 0);
    CHECK(close(fd) == 0);
    CHECK(unlink(path) == 0);

    CHECK(bdag_utxo_storage_save_file(path, &source));
    CHECK(stat(path, &st) == 0);
    CHECK((st.st_mode & 0777) == 0600);

    CHECK(bdag_utxo_storage_load_file(path, &loaded));
    CHECK(sets_equal(&source, &loaded));

    CHECK(unlink(path) == 0);
    bdag_utxo_set_free(&source);
    bdag_utxo_set_free(&loaded);

    return 0;
}

static int test_symlink_rejected(void)
{
#ifdef O_NOFOLLOW
    BdagUtxoSet set = {0};
    char target[] = "./bdag-utxo-target-XXXXXX";
    char link_path[] = "./bdag-utxo-link-XXXXXX";
    int target_fd;
    int link_fd;
    int result;

    CHECK(bdag_utxo_set_init(&set, 0U));

    target_fd = mkstemp(target);
    CHECK(target_fd >= 0);
    CHECK(close(target_fd) == 0);

    link_fd = mkstemp(link_path);
    CHECK(link_fd >= 0);
    CHECK(close(link_fd) == 0);
    CHECK(unlink(link_path) == 0);
    CHECK(symlink(target, link_path) == 0);

    result = bdag_utxo_storage_load_file(link_path, &set) ? 1 : 0;

    CHECK(unlink(link_path) == 0);
    CHECK(unlink(target) == 0);
    bdag_utxo_set_free(&set);

    CHECK(result == 0);
#endif

    return 0;
}

int main(void)
{
    CHECK(test_roundtrip_and_deterministic_encoding() == 0);
    CHECK(test_invalid_decode_preserves_state() == 0);
    CHECK(test_invalid_set_rejected() == 0);
    CHECK(test_file_save_load_and_permissions() == 0);
    CHECK(test_symlink_rejected() == 0);

    printf("BDAG UTXO storage tests: PASS\n");
    return 0;
}
