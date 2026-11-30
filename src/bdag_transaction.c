#include "bdag_transaction.h"

#include "bdag_crypto.h"

#include <stdlib.h>
#include <string.h>

static const uint8_t TXID_DOMAIN[] = "BDAG-TXID-V1";
static const uint8_t SIGNATURE_DOMAIN[] = "BDAG-TX-SIG-V1";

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

static int compare_inputs(const void *left, const void *right)
{
    const BdagTransactionInput *a = left;
    const BdagTransactionInput *b = right;

    return bdag_outpoint_compare(&a->previous_output, &b->previous_output);
}

bool bdag_transaction_canonicalize_inputs(BdagTransaction *transaction)
{
    if (transaction == NULL ||
        transaction->input_count == 0U ||
        transaction->input_count > BDAG_TRANSACTION_MAX_INPUTS ||
        transaction->inputs == NULL) {
        return false;
    }

    qsort(transaction->inputs,
          transaction->input_count,
          sizeof(transaction->inputs[0]),
          compare_inputs);

    return true;
}

bool bdag_transaction_body_size(const BdagTransaction *transaction, size_t *size)
{
    size_t result;

    if (transaction == NULL || size == NULL ||
        transaction->input_count == 0U ||
        transaction->input_count > BDAG_TRANSACTION_MAX_INPUTS ||
        transaction->output_count == 0U ||
        transaction->output_count > BDAG_TRANSACTION_MAX_OUTPUTS) {
        return false;
    }

    result = 38U + transaction->input_count * 36U +
             transaction->output_count * 41U;

    if (result > BDAG_TRANSACTION_MAX_BODY_BYTES) {
        return false;
    }

    *size = result;
    return true;
}

bool bdag_transaction_serialized_size(const BdagTransaction *transaction, size_t *size)
{
    size_t body_size;
    size_t witness_size;

    if (size == NULL ||
        !bdag_transaction_body_size(transaction, &body_size)) {
        return false;
    }

    witness_size = transaction->input_count * 96U;

    if (body_size > BDAG_TRANSACTION_MAX_BYTES - witness_size) {
        return false;
    }

    *size = body_size + witness_size;
    return *size <= BDAG_TRANSACTION_MAX_BYTES;
}

bool bdag_transaction_validate_structure(const BdagTransaction *transaction)
{
    size_t i;
    size_t body_size;
    size_t serialized_size;

    if (transaction == NULL ||
        transaction->version != BDAG_TRANSACTION_VERSION ||
        transaction->inputs == NULL ||
        transaction->outputs == NULL ||
        !bdag_transaction_body_size(transaction, &body_size) ||
        !bdag_transaction_serialized_size(transaction, &serialized_size)) {
        return false;
    }

    (void)body_size;
    (void)serialized_size;

    for (i = 1U; i < transaction->input_count; ++i) {
        if (bdag_outpoint_compare(
                &transaction->inputs[i - 1U].previous_output,
                &transaction->inputs[i].previous_output) >= 0) {
            return false;
        }
    }

    for (i = 0U; i < transaction->output_count; ++i) {
        if (transaction->outputs[i].amount == 0U ||
            transaction->outputs[i].lock_type != 1U) {
            return false;
        }
    }

    return true;
}

bool bdag_transaction_serialize_body(
    const BdagTransaction *transaction,
    uint8_t *buffer,
    size_t capacity,
    size_t *written)
{
    size_t required;
    size_t offset = 0U;
    size_t i;

    if (written == NULL ||
        !bdag_transaction_validate_structure(transaction) ||
        !bdag_transaction_body_size(transaction, &required) ||
        buffer == NULL || capacity < required) {
        return false;
    }

    write_u16_be(buffer + offset, transaction->version);
    offset += 2U;

    memcpy(buffer + offset, transaction->chain_id, 32U);
    offset += 32U;

    write_u16_be(buffer + offset, (uint16_t)transaction->input_count);
    offset += 2U;

    for (i = 0U; i < transaction->input_count; ++i) {
        memcpy(buffer + offset,
               transaction->inputs[i].previous_output.txid,
               BDAG_UTXO_TXID_BYTES);
        offset += BDAG_UTXO_TXID_BYTES;

        write_u32_be(buffer + offset,
                     transaction->inputs[i].previous_output.output_index);
        offset += 4U;
    }

    write_u16_be(buffer + offset, (uint16_t)transaction->output_count);
    offset += 2U;

    for (i = 0U; i < transaction->output_count; ++i) {
        write_u64_be(buffer + offset, transaction->outputs[i].amount);
        offset += 8U;

        buffer[offset] = transaction->outputs[i].lock_type;
        offset += 1U;

        memcpy(buffer + offset,
               transaction->outputs[i].lock_data,
               BDAG_UTXO_LOCK_DATA_BYTES);
        offset += BDAG_UTXO_LOCK_DATA_BYTES;
    }

    *written = offset;
    return offset == required;
}

bool bdag_transaction_compute_txid(
    const BdagTransaction *transaction,
    uint8_t txid[32])
{
    uint8_t body[BDAG_TRANSACTION_MAX_BODY_BYTES];
    uint8_t data[sizeof(TXID_DOMAIN) - 1U +
                 BDAG_TRANSACTION_MAX_BODY_BYTES];
    size_t body_size = 0U;
    size_t written = 0U;
    size_t domain_size = sizeof(TXID_DOMAIN) - 1U;

    if (txid == NULL ||
        !bdag_transaction_serialize_body(
            transaction, body, sizeof(body), &written)) {
        return false;
    }

    body_size = written;
    memcpy(data, TXID_DOMAIN, domain_size);
    memcpy(data + domain_size, body, body_size);

    return bdag_crypto_sha256(data, domain_size + body_size, txid);
}

bool bdag_transaction_signature_message(
    const BdagTransaction *transaction,
    uint32_t input_index,
    uint8_t *buffer,
    size_t capacity,
    size_t *written)
{
    uint8_t body[BDAG_TRANSACTION_MAX_BODY_BYTES];
    size_t body_size = 0U;
    size_t domain_size = sizeof(SIGNATURE_DOMAIN) - 1U;
    size_t required;
    size_t body_written = 0U;

    if (transaction == NULL || buffer == NULL || written == NULL ||
        input_index >= transaction->input_count ||
        !bdag_transaction_serialize_body(
            transaction, body, sizeof(body), &body_written)) {
        return false;
    }

    body_size = body_written;
    required = domain_size + body_size + 4U;

    if (capacity < required) {
        return false;
    }

    memcpy(buffer, SIGNATURE_DOMAIN, domain_size);
    memcpy(buffer + domain_size, body, body_size);
    write_u32_be(buffer + domain_size + body_size, input_index);

    *written = required;
    return true;
}


static bool equal_bytes_constant_time(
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

bool bdag_transaction_apply(
    BdagUtxoSet *set,
    const BdagTransaction *transaction,
    const uint8_t expected_chain_id[32],
    uint64_t *fee_out)
{
    BdagUtxoSet working = {0};
    BdagUtxoSet previous;
    BdagUtxo previous_output;
    BdagUtxo new_output;
    uint8_t commitment[BDAG_CRYPTO_KEY_COMMITMENT_BYTES];
    uint8_t txid[BDAG_CRYPTO_SHA256_BYTES];
    uint8_t signature_message[
        sizeof(SIGNATURE_DOMAIN) - 1U +
        BDAG_TRANSACTION_MAX_BODY_BYTES + 4U];
    uint64_t current_total = 0U;
    uint64_t input_total = 0U;
    uint64_t output_total = 0U;
    uint64_t fee;
    size_t message_size;
    size_t capacity;
    size_t i;

    if (set == NULL ||
        transaction == NULL ||
        expected_chain_id == NULL ||
        !bdag_transaction_validate_structure(transaction) ||
        memcmp(transaction->chain_id, expected_chain_id, 32U) != 0 ||
        !bdag_utxo_set_total(set, &current_total) ||
        set->count > SIZE_MAX - transaction->output_count) {
        return false;
    }

    for (i = 0U; i < transaction->input_count; ++i) {
        const BdagTransactionInput *input = &transaction->inputs[i];

        if (!bdag_utxo_set_get(
                set,
                &input->previous_output,
                &previous_output)) {
            return false;
        }

        if (previous_output.lock_type != 1U ||
            !bdag_crypto_ed25519_key_commitment(
                input->public_key,
                commitment) ||
            !equal_bytes_constant_time(
                commitment,
                previous_output.lock_data,
                BDAG_CRYPTO_KEY_COMMITMENT_BYTES)) {
            return false;
        }

        if (UINT64_MAX - input_total < previous_output.amount) {
            return false;
        }

        input_total += previous_output.amount;

        if (input_total > BDAG_UTXO_MAX_SUPPLY_BASE_UNITS ||
            !bdag_transaction_signature_message(
                transaction,
                (uint32_t)i,
                signature_message,
                sizeof(signature_message),
                &message_size) ||
            !bdag_crypto_ed25519_verify(
                input->public_key,
                signature_message,
                message_size,
                input->signature)) {
            return false;
        }
    }

    for (i = 0U; i < transaction->output_count; ++i) {
        uint64_t amount = transaction->outputs[i].amount;

        if (UINT64_MAX - output_total < amount) {
            return false;
        }

        output_total += amount;

        if (output_total > input_total) {
            return false;
        }
    }

    if (output_total > input_total ||
        !bdag_transaction_compute_txid(transaction, txid)) {
        return false;
    }

    fee = input_total - output_total;
    capacity = set->count + transaction->output_count;

    if (!bdag_utxo_set_init(&working, capacity)) {
        return false;
    }

    for (i = 0U; i < set->count; ++i) {
        if (!bdag_utxo_set_add(&working, &set->entries[i])) {
            bdag_utxo_set_free(&working);
            return false;
        }
    }

    for (i = 0U; i < transaction->input_count; ++i) {
        if (!bdag_utxo_set_remove(
                &working,
                &transaction->inputs[i].previous_output)) {
            bdag_utxo_set_free(&working);
            return false;
        }
    }

    for (i = 0U; i < transaction->output_count; ++i) {
        (void)memset(&new_output, 0, sizeof(new_output));
        memcpy(
            new_output.outpoint.txid,
            txid,
            BDAG_UTXO_TXID_BYTES);
        new_output.outpoint.output_index = (uint32_t)i;
        new_output.amount = transaction->outputs[i].amount;
        new_output.lock_type = transaction->outputs[i].lock_type;
        memcpy(
            new_output.lock_data,
            transaction->outputs[i].lock_data,
            BDAG_UTXO_LOCK_DATA_BYTES);

        if (!bdag_utxo_set_add(&working, &new_output)) {
            bdag_utxo_set_free(&working);
            return false;
        }
    }

    if (!bdag_utxo_set_total(&working, &current_total)) {
        bdag_utxo_set_free(&working);
        return false;
    }

    previous = *set;
    *set = working;
    bdag_utxo_set_free(&previous);

    if (fee_out != NULL) {
        *fee_out = fee;
    }

    return true;
}


static uint16_t read_u16_be(const uint8_t *buffer)
{
    return (uint16_t)(((uint16_t)buffer[0] << 8) |
                      (uint16_t)buffer[1]);
}

static uint32_t read_u32_be(const uint8_t *buffer)
{
    return ((uint32_t)buffer[0] << 24) |
           ((uint32_t)buffer[1] << 16) |
           ((uint32_t)buffer[2] << 8) |
           (uint32_t)buffer[3];
}

static uint64_t read_u64_be(const uint8_t *buffer)
{
    uint64_t value = 0U;
    size_t i;

    for (i = 0U; i < 8U; ++i) {
        value = (value << 8) | (uint64_t)buffer[i];
    }

    return value;
}

bool bdag_transaction_serialize(
    const BdagTransaction *transaction,
    uint8_t *buffer,
    size_t capacity,
    size_t *written)
{
    size_t required;
    size_t body_written = 0U;
    size_t offset;
    size_t i;

    if (written == NULL ||
        buffer == NULL ||
        !bdag_transaction_serialized_size(transaction, &required) ||
        capacity < required ||
        !bdag_transaction_serialize_body(
            transaction, buffer, capacity, &body_written)) {
        return false;
    }

    offset = body_written;

    for (i = 0U; i < transaction->input_count; ++i) {
        memcpy(
            buffer + offset,
            transaction->inputs[i].public_key,
            BDAG_TRANSACTION_PUBLIC_KEY_BYTES);
        offset += BDAG_TRANSACTION_PUBLIC_KEY_BYTES;

        memcpy(
            buffer + offset,
            transaction->inputs[i].signature,
            BDAG_TRANSACTION_SIGNATURE_BYTES);
        offset += BDAG_TRANSACTION_SIGNATURE_BYTES;
    }

    if (offset != required) {
        return false;
    }

    *written = offset;
    return true;
}

bool bdag_transaction_deserialize(
    const uint8_t *buffer,
    size_t length,
    BdagTransaction *transaction_out)
{
    BdagTransaction temporary = {0};
    size_t offset = 0U;
    size_t body_size;
    size_t witness_size;
    size_t expected_size;
    size_t i;
    uint16_t input_count;
    uint16_t output_count;

    if (buffer == NULL ||
        transaction_out == NULL ||
        length > BDAG_TRANSACTION_MAX_BYTES ||
        transaction_out->version != 0U ||
        transaction_out->inputs != NULL ||
        transaction_out->input_count != 0U ||
        transaction_out->outputs != NULL ||
        transaction_out->output_count != 0U ||
        length < 38U) {
        return false;
    }

    for (i = 0U; i < sizeof(transaction_out->chain_id); ++i) {
        if (transaction_out->chain_id[i] != 0U) {
            return false;
        }
    }

    temporary.version = read_u16_be(buffer + offset);
    offset += 2U;

    memcpy(temporary.chain_id, buffer + offset, 32U);
    offset += 32U;

    input_count = read_u16_be(buffer + offset);
    offset += 2U;

    if (input_count == 0U ||
        input_count > BDAG_TRANSACTION_MAX_INPUTS ||
        length < offset + (size_t)input_count * 36U + 2U) {
        return false;
    }

    temporary.input_count = (size_t)input_count;

    offset += temporary.input_count * 36U;
    output_count = read_u16_be(buffer + offset);
    offset += 2U;

    if (output_count == 0U ||
        output_count > BDAG_TRANSACTION_MAX_OUTPUTS) {
        return false;
    }

    temporary.output_count = (size_t)output_count;

    body_size = 38U +
                temporary.input_count * 36U +
                temporary.output_count * 41U;
    witness_size = temporary.input_count *
                   (BDAG_TRANSACTION_PUBLIC_KEY_BYTES +
                    BDAG_TRANSACTION_SIGNATURE_BYTES);

    expected_size = body_size + witness_size;

    if (body_size > BDAG_TRANSACTION_MAX_BODY_BYTES ||
        expected_size > BDAG_TRANSACTION_MAX_BYTES ||
        length != expected_size) {
        return false;
    }

    temporary.inputs = calloc(
        temporary.input_count, sizeof(*temporary.inputs));
    temporary.outputs = calloc(
        temporary.output_count, sizeof(*temporary.outputs));

    if (temporary.inputs == NULL || temporary.outputs == NULL) {
        free(temporary.inputs);
        free(temporary.outputs);
        return false;
    }

    offset = 36U;

    for (i = 0U; i < temporary.input_count; ++i) {
        memcpy(
            temporary.inputs[i].previous_output.txid,
            buffer + offset,
            BDAG_UTXO_TXID_BYTES);
        offset += BDAG_UTXO_TXID_BYTES;

        temporary.inputs[i].previous_output.output_index =
            read_u32_be(buffer + offset);
        offset += 4U;
    }

    offset += 2U;

    for (i = 0U; i < temporary.output_count; ++i) {
        temporary.outputs[i].amount = read_u64_be(buffer + offset);
        offset += 8U;

        temporary.outputs[i].lock_type = buffer[offset];
        offset += 1U;

        memcpy(
            temporary.outputs[i].lock_data,
            buffer + offset,
            BDAG_UTXO_LOCK_DATA_BYTES);
        offset += BDAG_UTXO_LOCK_DATA_BYTES;
    }

    offset = body_size;

    for (i = 0U; i < temporary.input_count; ++i) {
        memcpy(
            temporary.inputs[i].public_key,
            buffer + offset,
            BDAG_TRANSACTION_PUBLIC_KEY_BYTES);
        offset += BDAG_TRANSACTION_PUBLIC_KEY_BYTES;

        memcpy(
            temporary.inputs[i].signature,
            buffer + offset,
            BDAG_TRANSACTION_SIGNATURE_BYTES);
        offset += BDAG_TRANSACTION_SIGNATURE_BYTES;
    }

    if (offset != length ||
        !bdag_transaction_validate_structure(&temporary)) {
        free(temporary.inputs);
        free(temporary.outputs);
        return false;
    }

    *transaction_out = temporary;
    return true;
}

/*
 * Only call this for transactions whose input and output arrays
 * are owned by the transaction, such as successful deserialization.
 */
void bdag_transaction_free(BdagTransaction *transaction)
{
    if (transaction == NULL) {
        return;
    }

    free(transaction->inputs);
    free(transaction->outputs);
    (void)memset(transaction, 0, sizeof(*transaction));
}
