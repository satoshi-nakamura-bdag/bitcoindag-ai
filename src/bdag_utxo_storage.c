#include "bdag_utxo_storage.h"

#include "bdag_crypto.h"

#include <stdlib.h>
#include <string.h>

static const uint8_t STORAGE_MAGIC[8] = {
    'B', 'D', 'A', 'G', 'U', 'T', 'X', 'O'
};

static const uint8_t STORAGE_DOMAIN[] = "BDAG-UTXO-STORAGE-V1";

#define CHECKSUM_OFFSET 40U
#define CHECKSUM_SIZE 32U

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

static bool equal_bytes(
    const uint8_t *left,
    const uint8_t *right,
    size_t length)
{
    uint8_t difference = 0U;
    size_t i;

    for (i = 0U; i < length; ++i) {
        difference |= (uint8_t)(left[i] ^ right[i]);
    }

    return difference == 0U;
}

static bool valid_set(
    const BdagUtxoSet *set,
    uint64_t *total_out)
{
    uint64_t total = 0U;
    size_t i;

    if (set == NULL ||
        set->count > set->capacity ||
        set->count > BDAG_UTXO_STORAGE_MAX_ENTRIES ||
        ((set->capacity == 0U) != (set->entries == NULL))) {
        return false;
    }

    for (i = 0U; i < set->count; ++i) {
        const BdagUtxo *entry = &set->entries[i];

        if (entry->amount == 0U ||
            entry->amount > BDAG_UTXO_MAX_SUPPLY_BASE_UNITS ||
            entry->lock_type != 1U ||
            UINT64_MAX - total < entry->amount) {
            return false;
        }

        if (i > 0U &&
            bdag_outpoint_compare(
                &set->entries[i - 1U].outpoint,
                &entry->outpoint) >= 0) {
            return false;
        }

        total += entry->amount;

        if (total > BDAG_UTXO_MAX_SUPPLY_BASE_UNITS) {
            return false;
        }
    }

    if (total_out != NULL) {
        *total_out = total;
    }

    return true;
}

static bool calculate_checksum(
    const uint8_t *encoded,
    size_t length,
    uint8_t checksum[CHECKSUM_SIZE])
{
    static const uint8_t zero_checksum[CHECKSUM_SIZE] = {0};
    size_t domain_size = sizeof(STORAGE_DOMAIN) - 1U;
    BdagCryptoSha256Part parts[4];

    if (encoded == NULL || checksum == NULL ||
        length < BDAG_UTXO_STORAGE_HEADER_SIZE ||
        length > BDAG_UTXO_STORAGE_MAX_FILE_SIZE) {
        return false;
    }

    parts[0].data = STORAGE_DOMAIN;
    parts[0].length = domain_size;

    parts[1].data = encoded;
    parts[1].length = CHECKSUM_OFFSET;

    parts[2].data = zero_checksum;
    parts[2].length = CHECKSUM_SIZE;

    parts[3].data = encoded + CHECKSUM_OFFSET + CHECKSUM_SIZE;
    parts[3].length = length - CHECKSUM_OFFSET - CHECKSUM_SIZE;

    return bdag_crypto_sha256_parts(
        parts,
        sizeof(parts) / sizeof(parts[0]),
        checksum);
}

bool bdag_utxo_storage_encoded_size(
    const BdagUtxoSet *set,
    size_t *size)
{
    size_t payload_size;
    uint64_t total;

    if (size == NULL || !valid_set(set, &total)) {
        return false;
    }

    (void)total;

    if (set->count >
        (SIZE_MAX - BDAG_UTXO_STORAGE_HEADER_SIZE) /
        BDAG_UTXO_STORAGE_RECORD_SIZE) {
        return false;
    }

    payload_size = set->count * BDAG_UTXO_STORAGE_RECORD_SIZE;
    *size = BDAG_UTXO_STORAGE_HEADER_SIZE + payload_size;

    return *size <= BDAG_UTXO_STORAGE_MAX_FILE_SIZE;
}

bool bdag_utxo_storage_encode(
    const BdagUtxoSet *set,
    uint8_t *buffer,
    size_t capacity,
    size_t *written)
{
    size_t required;
    size_t offset = BDAG_UTXO_STORAGE_HEADER_SIZE;
    size_t i;
    uint64_t total;
    uint8_t checksum[CHECKSUM_SIZE];

    if (written == NULL || buffer == NULL ||
        !valid_set(set, &total) ||
        !bdag_utxo_storage_encoded_size(set, &required) ||
        capacity < required) {
        return false;
    }

    memset(buffer, 0, required);

    memcpy(buffer, STORAGE_MAGIC, sizeof(STORAGE_MAGIC));
    write_u16_be(buffer + 8U, BDAG_UTXO_STORAGE_VERSION);
    write_u16_be(buffer + 10U, BDAG_UTXO_STORAGE_HEADER_SIZE);
    write_u16_be(buffer + 12U, BDAG_UTXO_STORAGE_RECORD_SIZE);
    write_u16_be(buffer + 14U, 0U);
    write_u64_be(buffer + 16U, (uint64_t)set->count);
    write_u64_be(buffer + 24U, total);
    write_u64_be(
        buffer + 32U,
        (uint64_t)(required - BDAG_UTXO_STORAGE_HEADER_SIZE));

    for (i = 0U; i < set->count; ++i) {
        const BdagUtxo *entry = &set->entries[i];

        memcpy(
            buffer + offset,
            entry->outpoint.txid,
            BDAG_UTXO_TXID_BYTES);
        offset += BDAG_UTXO_TXID_BYTES;

        write_u32_be(
            buffer + offset,
            entry->outpoint.output_index);
        offset += 4U;

        write_u64_be(buffer + offset, entry->amount);
        offset += 8U;

        buffer[offset] = entry->lock_type;
        offset += 1U;

        memcpy(
            buffer + offset,
            entry->lock_data,
            BDAG_UTXO_LOCK_DATA_BYTES);
        offset += BDAG_UTXO_LOCK_DATA_BYTES;
    }

    if (offset != required ||
        !calculate_checksum(buffer, required, checksum)) {
        return false;
    }

    memcpy(buffer + CHECKSUM_OFFSET, checksum, CHECKSUM_SIZE);
    *written = required;

    return true;
}

bool bdag_utxo_storage_decode(
    const uint8_t *buffer,
    size_t length,
    BdagUtxoSet *set_out)
{
    BdagUtxoSet decoded = {0};
    BdagUtxoSet previous;
    uint8_t checksum[CHECKSUM_SIZE];
    uint64_t count64;
    uint64_t expected_total;
    uint64_t actual_total = 0U;
    uint64_t validated_total = 0U;
    uint64_t payload64;
    size_t count;
    size_t expected_length;
    size_t offset = BDAG_UTXO_STORAGE_HEADER_SIZE;
    size_t i;
    bool ok = false;

    if (buffer == NULL || set_out == NULL ||
        length < BDAG_UTXO_STORAGE_HEADER_SIZE ||
        length > BDAG_UTXO_STORAGE_MAX_FILE_SIZE) {
        return false;
    }

    if (!equal_bytes(buffer, STORAGE_MAGIC, sizeof(STORAGE_MAGIC)) ||
        read_u16_be(buffer + 8U) != BDAG_UTXO_STORAGE_VERSION ||
        read_u16_be(buffer + 10U) != BDAG_UTXO_STORAGE_HEADER_SIZE ||
        read_u16_be(buffer + 12U) != BDAG_UTXO_STORAGE_RECORD_SIZE ||
        read_u16_be(buffer + 14U) != 0U) {
        return false;
    }

    count64 = read_u64_be(buffer + 16U);
    expected_total = read_u64_be(buffer + 24U);
    payload64 = read_u64_be(buffer + 32U);

    if (count64 > BDAG_UTXO_STORAGE_MAX_ENTRIES ||
        count64 > (uint64_t)SIZE_MAX ||
        payload64 > (uint64_t)SIZE_MAX) {
        return false;
    }

    count = (size_t)count64;

    if (count >
        (SIZE_MAX - BDAG_UTXO_STORAGE_HEADER_SIZE) /
        BDAG_UTXO_STORAGE_RECORD_SIZE) {
        return false;
    }

    expected_length = BDAG_UTXO_STORAGE_HEADER_SIZE +
                      count * BDAG_UTXO_STORAGE_RECORD_SIZE;

    if (payload64 !=
            (uint64_t)(count * BDAG_UTXO_STORAGE_RECORD_SIZE) ||
        length != expected_length ||
        expected_total > BDAG_UTXO_MAX_SUPPLY_BASE_UNITS) {
        return false;
    }

    if (!calculate_checksum(buffer, length, checksum) ||
        !equal_bytes(
            checksum,
            buffer + CHECKSUM_OFFSET,
            CHECKSUM_SIZE)) {
        return false;
    }

    if (!bdag_utxo_set_init(&decoded, count)) {
        return false;
    }

    for (i = 0U; i < count; ++i) {
        BdagUtxo entry;

        memset(&entry, 0, sizeof(entry));

        memcpy(
            entry.outpoint.txid,
            buffer + offset,
            BDAG_UTXO_TXID_BYTES);
        offset += BDAG_UTXO_TXID_BYTES;

        entry.outpoint.output_index = read_u32_be(buffer + offset);
        offset += 4U;

        entry.amount = read_u64_be(buffer + offset);
        offset += 8U;

        entry.lock_type = buffer[offset];
        offset += 1U;

        memcpy(
            entry.lock_data,
            buffer + offset,
            BDAG_UTXO_LOCK_DATA_BYTES);
        offset += BDAG_UTXO_LOCK_DATA_BYTES;

        if (entry.amount == 0U ||
            entry.amount > BDAG_UTXO_MAX_SUPPLY_BASE_UNITS ||
            entry.lock_type != 1U ||
            (i > 0U &&
             bdag_outpoint_compare(
                 &decoded.entries[i - 1U].outpoint,
                 &entry.outpoint) >= 0) ||
            UINT64_MAX - actual_total < entry.amount) {
            goto cleanup;
        }

        actual_total += entry.amount;
        if (actual_total > BDAG_UTXO_MAX_SUPPLY_BASE_UNITS) {
            goto cleanup;
        }

        decoded.entries[i] = entry;
        decoded.count = i + 1U;
    }

    if (offset != length ||
        actual_total != expected_total ||
        !valid_set(&decoded, &validated_total) ||
        validated_total != expected_total) {
        goto cleanup;
    }

    previous = *set_out;
    *set_out = decoded;
    decoded = (BdagUtxoSet){0};
    bdag_utxo_set_free(&previous);
    ok = true;

cleanup:
    bdag_utxo_set_free(&decoded);
    return ok;
}
