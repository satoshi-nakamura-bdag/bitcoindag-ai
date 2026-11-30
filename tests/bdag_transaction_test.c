#include "bdag_transaction.h"
#include "bdag_crypto.h"

#include <stdio.h>
#include <string.h>

#define CHECK(condition) \
    do { \
        if (!(condition)) { \
            fprintf(stderr, "FAIL: %s:%d: %s\n", __FILE__, __LINE__, #condition); \
            return 1; \
        } \
    } while (0)

static int test_serialization(void)
{
    BdagTransactionInput input;
    BdagTransactionOutput output;
    BdagTransaction transaction;
    uint8_t buffer[256];
    size_t written = 0U;
    size_t body_size = 0U;
    size_t serialized_size = 0U;

    memset(&input, 0, sizeof(input));
    memset(&output, 0, sizeof(output));
    memset(&transaction, 0, sizeof(transaction));

    input.previous_output.txid[0] = 0x10U;
    input.previous_output.output_index = UINT32_C(0x01020304);

    output.amount = UINT64_C(0x0102030405060708);
    output.lock_type = 1U;

    transaction.version = BDAG_TRANSACTION_VERSION;
    transaction.inputs = &input;
    transaction.input_count = 1U;
    transaction.outputs = &output;
    transaction.output_count = 1U;

    CHECK(bdag_transaction_validate_structure(&transaction));
    CHECK(bdag_transaction_body_size(&transaction, &body_size));
    CHECK(body_size == 115U);
    CHECK(bdag_transaction_serialized_size(&transaction, &serialized_size));
    CHECK(serialized_size == 211U);

    CHECK(bdag_transaction_serialize_body(
        &transaction, buffer, sizeof(buffer), &written));
    CHECK(written == 115U);

    CHECK(buffer[0] == 0U);
    CHECK(buffer[1] == 1U);
    CHECK(buffer[34] == 0U);
    CHECK(buffer[35] == 1U);
    CHECK(buffer[68] == 1U);
    CHECK(buffer[69] == 2U);
    CHECK(buffer[70] == 3U);
    CHECK(buffer[71] == 4U);
    CHECK(buffer[72] == 0U);
    CHECK(buffer[73] == 1U);
    CHECK(buffer[74] == 1U);
    CHECK(buffer[75] == 2U);
    CHECK(buffer[76] == 3U);
    CHECK(buffer[77] == 4U);
    CHECK(buffer[78] == 5U);
    CHECK(buffer[79] == 6U);
    CHECK(buffer[80] == 7U);
    CHECK(buffer[81] == 8U);
    CHECK(buffer[82] == 1U);

    return 0;
}

static int test_canonical_inputs(void)
{
    BdagTransactionInput inputs[2];
    BdagTransactionOutput output;
    BdagTransaction transaction;

    memset(inputs, 0, sizeof(inputs));
    memset(&output, 0, sizeof(output));
    memset(&transaction, 0, sizeof(transaction));

    inputs[0].previous_output.txid[0] = 2U;
    inputs[1].previous_output.txid[0] = 1U;
    output.amount = 1U;
    output.lock_type = 1U;

    transaction.version = BDAG_TRANSACTION_VERSION;
    transaction.inputs = inputs;
    transaction.input_count = 2U;
    transaction.outputs = &output;
    transaction.output_count = 1U;

    CHECK(!bdag_transaction_validate_structure(&transaction));
    CHECK(bdag_transaction_canonicalize_inputs(&transaction));
    CHECK(bdag_transaction_validate_structure(&transaction));
    CHECK(inputs[0].previous_output.txid[0] == 1U);
    CHECK(inputs[1].previous_output.txid[0] == 2U);

    return 0;
}

static int test_txid_and_signature_message(void)
{
    BdagTransactionInput input;
    BdagTransactionOutput output;
    BdagTransaction transaction;
    uint8_t txid[32];
    uint8_t message[256];
    size_t written = 0U;

    memset(&input, 0, sizeof(input));
    memset(&output, 0, sizeof(output));
    memset(&transaction, 0, sizeof(transaction));

    input.previous_output.txid[0] = 1U;
    output.amount = 100U;
    output.lock_type = 1U;

    transaction.version = BDAG_TRANSACTION_VERSION;
    transaction.inputs = &input;
    transaction.input_count = 1U;
    transaction.outputs = &output;
    transaction.output_count = 1U;

    CHECK(bdag_transaction_compute_txid(&transaction, txid));
    CHECK(bdag_transaction_signature_message(
        &transaction, 0U, message, sizeof(message), &written));

    CHECK(written == 133U);
    CHECK(memcmp(message, "BDAG-TX-SIG-V1", 14U) == 0);
    CHECK(message[129] == 0U);
    CHECK(message[130] == 0U);
    CHECK(message[131] == 0U);
    CHECK(message[132] == 0U);

    CHECK(!bdag_transaction_signature_message(
        &transaction, 1U, message, sizeof(message), &written));

    return 0;
}


static int test_atomic_transaction_apply(void)
{
    uint8_t private_key[BDAG_CRYPTO_ED25519_PRIVATE_KEY_BYTES];
    uint8_t public_key[BDAG_CRYPTO_ED25519_PUBLIC_KEY_BYTES];
    uint8_t commitment[BDAG_CRYPTO_KEY_COMMITMENT_BYTES];
    uint8_t chain_id[32];
    uint8_t wrong_chain_id[32];
    uint8_t message[BDAG_TRANSACTION_MAX_BODY_BYTES + 32U];
    uint8_t txid[BDAG_CRYPTO_SHA256_BYTES];
    size_t message_size = 0U;
    size_t i;
    uint64_t fee = 77U;
    uint64_t total = 0U;
    BdagUtxoSet set = {0};
    BdagUtxo funding = {0};
    BdagUtxo result;
    BdagOutpoint created_outpoint;
    BdagTransactionInput input = {0};
    BdagTransactionOutput output = {0};
    BdagTransaction transaction = {0};

    memset(private_key, 0x11, sizeof(private_key));
    memset(chain_id, 0x42, sizeof(chain_id));

    for (i = 0U; i < sizeof(wrong_chain_id); ++i) {
        wrong_chain_id[i] = chain_id[i];
    }
    wrong_chain_id[0] ^= 0x01U;

    CHECK(bdag_crypto_ed25519_public_key(private_key, public_key));
    CHECK(bdag_crypto_ed25519_key_commitment(public_key, commitment));

    funding.outpoint.txid[0] = 0xA1U;
    funding.outpoint.output_index = 3U;
    funding.amount = 1000U;
    funding.lock_type = 1U;
    memcpy(funding.lock_data, commitment, sizeof(commitment));

    input.previous_output = funding.outpoint;
    memcpy(input.public_key, public_key, sizeof(public_key));

    output.amount = 900U;
    output.lock_type = 1U;
    memset(output.lock_data, 0x77, sizeof(output.lock_data));

    transaction.version = BDAG_TRANSACTION_VERSION;
    memcpy(transaction.chain_id, chain_id, sizeof(chain_id));
    transaction.inputs = &input;
    transaction.input_count = 1U;
    transaction.outputs = &output;
    transaction.output_count = 1U;

    CHECK(bdag_transaction_validate_structure(&transaction));
    CHECK(bdag_transaction_signature_message(
        &transaction,
        0U,
        message,
        sizeof(message),
        &message_size));
    CHECK(bdag_crypto_ed25519_sign(
        private_key,
        message,
        message_size,
        input.signature));
    CHECK(bdag_transaction_compute_txid(&transaction, txid));

    CHECK(bdag_utxo_set_init(&set, 1U));
    CHECK(bdag_utxo_set_add(&set, &funding));

    CHECK(!bdag_transaction_apply(
        &set,
        &transaction,
        wrong_chain_id,
        &fee));
    CHECK(fee == 77U);
    CHECK(bdag_utxo_set_get(&set, &funding.outpoint, &result));
    CHECK(result.amount == 1000U);

    input.signature[0] ^= 0x01U;

    CHECK(!bdag_transaction_apply(
        &set,
        &transaction,
        chain_id,
        &fee));
    CHECK(fee == 77U);
    CHECK(bdag_utxo_set_get(&set, &funding.outpoint, &result));
    CHECK(result.amount == 1000U);
    CHECK(bdag_utxo_set_total(&set, &total));
    CHECK(total == 1000U);

    input.signature[0] ^= 0x01U;

    CHECK(bdag_transaction_apply(
        &set,
        &transaction,
        chain_id,
        &fee));
    CHECK(fee == 100U);
    CHECK(!bdag_utxo_set_get(&set, &funding.outpoint, &result));

    memcpy(created_outpoint.txid, txid, sizeof(txid));
    created_outpoint.output_index = 0U;

    CHECK(bdag_utxo_set_get(&set, &created_outpoint, &result));
    CHECK(result.amount == 900U);
    CHECK(result.lock_type == 1U);
    CHECK(memcmp(
        result.lock_data,
        output.lock_data,
        sizeof(output.lock_data)) == 0);

    CHECK(bdag_utxo_set_total(&set, &total));
    CHECK(total == 900U);

    bdag_utxo_set_free(&set);
    return 0;
}

static int test_full_serialization_roundtrip(void)
{
    BdagTransactionInput inputs[2] = {0};
    BdagTransactionOutput output = {0};
    BdagTransaction transaction = {0};
    BdagTransaction decoded = {0};
    uint8_t buffer[512];
    uint8_t extended[513];
    uint8_t swapped_input[36];
    uint8_t original_txid[BDAG_CRYPTO_SHA256_BYTES];
    uint8_t decoded_txid[BDAG_CRYPTO_SHA256_BYTES];
    size_t written = 0U;
    size_t i;

    inputs[0].previous_output.txid[0] = 1U;
    inputs[0].previous_output.output_index = 7U;
    inputs[1].previous_output.txid[0] = 2U;
    inputs[1].previous_output.output_index = 9U;

    for (i = 0U; i < sizeof(inputs[0].public_key); ++i) {
        inputs[0].public_key[i] = (uint8_t)(i + 1U);
        inputs[1].public_key[i] = (uint8_t)(i + 33U);
    }

    for (i = 0U; i < sizeof(inputs[0].signature); ++i) {
        inputs[0].signature[i] = (uint8_t)(i + 3U);
        inputs[1].signature[i] = (uint8_t)(i + 67U);
    }

    output.amount = 1234U;
    output.lock_type = 1U;
    memset(output.lock_data, 0x5AU, sizeof(output.lock_data));

    transaction.version = BDAG_TRANSACTION_VERSION;
    memset(transaction.chain_id, 0x42, sizeof(transaction.chain_id));
    transaction.inputs = inputs;
    transaction.input_count = 2U;
    transaction.outputs = &output;
    transaction.output_count = 1U;

    CHECK(bdag_transaction_validate_structure(&transaction));
    CHECK(bdag_transaction_compute_txid(&transaction, original_txid));
    CHECK(bdag_transaction_serialize(
        &transaction, buffer, sizeof(buffer), &written));
    CHECK(written == 343U);
    CHECK(bdag_transaction_deserialize(buffer, written, &decoded));

    CHECK(decoded.version == transaction.version);
    CHECK(memcmp(decoded.chain_id, transaction.chain_id, 32U) == 0);
    CHECK(decoded.input_count == transaction.input_count);
    CHECK(decoded.output_count == transaction.output_count);

    for (i = 0U; i < transaction.input_count; ++i) {
        CHECK(memcmp(&decoded.inputs[i].previous_output,
                     &inputs[i].previous_output,
                     sizeof(inputs[i].previous_output)) == 0);
        CHECK(memcmp(decoded.inputs[i].public_key, inputs[i].public_key,
                     sizeof(inputs[i].public_key)) == 0);
        CHECK(memcmp(decoded.inputs[i].signature, inputs[i].signature,
                     sizeof(inputs[i].signature)) == 0);
    }

    CHECK(decoded.outputs[0].amount == output.amount);
    CHECK(decoded.outputs[0].lock_type == output.lock_type);
    CHECK(memcmp(decoded.outputs[0].lock_data, output.lock_data, 32U) == 0);
    CHECK(bdag_transaction_compute_txid(&decoded, decoded_txid));
    CHECK(memcmp(original_txid, decoded_txid, sizeof(original_txid)) == 0);

    bdag_transaction_free(&decoded);

    decoded.chain_id[0] = 1U;
    CHECK(!bdag_transaction_deserialize(buffer, written, &decoded));
    CHECK(decoded.chain_id[0] == 1U);
    CHECK(decoded.inputs == NULL);
    CHECK(decoded.outputs == NULL);
    memset(&decoded, 0, sizeof(decoded));

    CHECK(!bdag_transaction_deserialize(buffer, written - 1U, &decoded));
    CHECK(decoded.version == 0U);
    CHECK(decoded.inputs == NULL);
    CHECK(decoded.outputs == NULL);
    CHECK(decoded.input_count == 0U);
    CHECK(decoded.output_count == 0U);

    memcpy(extended, buffer, written);
    extended[written] = 0U;
    CHECK(!bdag_transaction_deserialize(extended, written + 1U, &decoded));
    CHECK(decoded.version == 0U);
    CHECK(decoded.inputs == NULL);
    CHECK(decoded.outputs == NULL);

    memcpy(extended, buffer, written);
    memcpy(swapped_input, extended + 36U, sizeof(swapped_input));
    memcpy(extended + 36U, extended + 72U, sizeof(swapped_input));
    memcpy(extended + 72U, swapped_input, sizeof(swapped_input));

    CHECK(!bdag_transaction_deserialize(extended, written, &decoded));
    CHECK(decoded.version == 0U);
    CHECK(decoded.inputs == NULL);
    CHECK(decoded.outputs == NULL);

    return 0;
}

int main(void)
{
    CHECK(test_serialization() == 0);
    CHECK(test_full_serialization_roundtrip() == 0);
    CHECK(test_atomic_transaction_apply() == 0);
    CHECK(test_canonical_inputs() == 0);
    CHECK(test_txid_and_signature_message() == 0);

    puts("PASS: transaction body serialization");
    puts("PASS: full transaction serialization and deserialization");
    puts("PASS: canonical input ordering");
    puts("PASS: transaction ID and signature message");
    puts("PASS: atomic transaction validation and application");
    return 0;
}
