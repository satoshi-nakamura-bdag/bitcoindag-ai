#include "bdag_block.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define CHECK(condition) do { \
    if (!(condition)) { \
        (void)fprintf(stderr, "CHECK failed at %s:%d: %s\n", \
                      __FILE__, __LINE__, #condition); \
        return 1; \
    } \
} while (0)

static bool initialize_transaction(BdagTransaction *transaction,
                                   const uint8_t chain_id[32])
{
    (void)memset(transaction, 0, sizeof(*transaction));
    transaction->version = BDAG_TRANSACTION_VERSION;
    (void)memcpy(transaction->chain_id, chain_id, 32U);
    transaction->inputs = calloc(1U, sizeof(*transaction->inputs));
    transaction->outputs = calloc(1U, sizeof(*transaction->outputs));
    if (transaction->inputs == NULL || transaction->outputs == NULL) {
        free(transaction->inputs);
        free(transaction->outputs);
        (void)memset(transaction, 0, sizeof(*transaction));
        return false;
    }
    transaction->input_count = 1U;
    transaction->output_count = 1U;
    transaction->inputs[0].previous_output.output_index = 3U;
    transaction->outputs[0].amount = 7U;
    transaction->outputs[0].lock_type = 1U;
    (void)memset(transaction->outputs[0].lock_data, 0xA5,
                 sizeof(transaction->outputs[0].lock_data));
    return true;
}

int main(void)
{
    static const uint8_t expected_hash[BDAG_BLOCK_HASH_BYTES] = {
        0x57U, 0x30U, 0x82U, 0x32U, 0x46U, 0x2FU, 0xB9U, 0x77U,
        0x99U, 0x07U, 0xD8U, 0xE9U, 0xD9U, 0xB9U, 0xCEU, 0x77U,
        0x97U, 0x14U, 0xBEU, 0x24U, 0xE8U, 0xA4U, 0xADU, 0x19U,
        0x59U, 0x54U, 0x6BU, 0x5C, 0xD4U, 0xF0U, 0x00U, 0x8FU
    };
    uint8_t chain_id[32];
    uint8_t wrong_chain_id[32];
    uint8_t encoded[BDAG_BLOCK_MAX_BYTES];
    uint8_t original_hash[BDAG_BLOCK_HASH_BYTES];
    uint8_t decoded_hash[BDAG_BLOCK_HASH_BYTES];
    size_t encoded_size = 0U;
    size_t written = 0U;
    BdagTransaction transaction = {0};
    BdagTransaction duplicate = {0};
    BdagTransaction transactions[2];
    BdagBlock block = {0};
    BdagBlock decoded = {0};
    BdagBlock invalid;

    (void)memset(chain_id, 0x11, sizeof(chain_id));
    (void)memset(wrong_chain_id, 0x22, sizeof(wrong_chain_id));
    CHECK(initialize_transaction(&transaction, chain_id));

    block.version = BDAG_BLOCK_VERSION;
    (void)memcpy(block.chain_id, chain_id, sizeof(chain_id));
    block.slot = 42U;
    block.timestamp_hint = 1700000000U;
    block.parent_count = 1U;
    (void)memset(block.parent_hashes[0], 0x01, BDAG_BLOCK_HASH_BYTES);
    block.transactions = &transaction;
    block.transaction_count = 1U;

    CHECK(bdag_block_serialized_size(&block, chain_id, &encoded_size));
    CHECK(encoded_size == 301U);
    CHECK(encoded_size <= sizeof(encoded));
    CHECK(bdag_block_serialize(&block, chain_id, encoded,
                               sizeof(encoded), &written));
    CHECK(written == encoded_size);
    CHECK(bdag_block_compute_hash(&block, chain_id, original_hash));
    CHECK(memcmp(original_hash, expected_hash, sizeof(expected_hash)) == 0);

    CHECK(bdag_block_deserialize(encoded, written, chain_id, &decoded));
    CHECK(decoded.version == BDAG_BLOCK_VERSION);
    CHECK(decoded.slot == block.slot);
    CHECK(decoded.timestamp_hint == block.timestamp_hint);
    CHECK(decoded.parent_count == 1U);
    CHECK(decoded.transaction_count == 1U);
    CHECK(bdag_block_compute_hash(&decoded, chain_id, decoded_hash));
    CHECK(memcmp(original_hash, decoded_hash, sizeof(original_hash)) == 0);
    bdag_block_free(&decoded);

    CHECK(!bdag_block_deserialize(encoded, written, wrong_chain_id, &decoded));
    CHECK(!bdag_block_deserialize(encoded, written + 1U, chain_id, &decoded));
    CHECK(!bdag_block_deserialize(encoded, written - 1U, chain_id, &decoded));

    invalid = block;
    invalid.parent_count = 2U;
    (void)memcpy(invalid.parent_hashes[1], invalid.parent_hashes[0],
                 BDAG_BLOCK_HASH_BYTES);
    CHECK(!bdag_block_validate_structure(&invalid, chain_id));

    invalid = block;
    invalid.parent_count = 2U;
    (void)memset(invalid.parent_hashes[0], 0x02, BDAG_BLOCK_HASH_BYTES);
    (void)memset(invalid.parent_hashes[1], 0x01, BDAG_BLOCK_HASH_BYTES);
    CHECK(!bdag_block_validate_structure(&invalid, chain_id));

    CHECK(initialize_transaction(&duplicate, chain_id));
    transactions[0] = transaction;
    transactions[1] = duplicate;
    invalid = block;
    invalid.transactions = transactions;
    invalid.transaction_count = 2U;
    CHECK(!bdag_block_validate_structure(&invalid, chain_id));

    /* Serialization must fail without writing into an undersized buffer. */
    written = 123U;
    CHECK(!bdag_block_serialize(&block, chain_id, encoded,
                                encoded_size - 1U, &written));
    CHECK(written == 123U);

    /* Reject malformed fixed fields and every currently defined count bound. */
    invalid = block;
    invalid.version = (uint16_t)(BDAG_BLOCK_VERSION + 1U);
    CHECK(!bdag_block_validate_structure(&invalid, chain_id));

    invalid = block;
    invalid.parent_count = 0U;
    CHECK(!bdag_block_validate_structure(&invalid, chain_id));

    invalid = block;
    invalid.parent_count = (uint16_t)(BDAG_BLOCK_MAX_PARENTS + 1U);
    CHECK(!bdag_block_validate_structure(&invalid, chain_id));

    invalid = block;
    invalid.transaction_count = (size_t)BDAG_BLOCK_MAX_TRANSACTIONS + 1U;
    CHECK(!bdag_block_validate_structure(&invalid, chain_id));

    /* Reject a zero transaction length before attempting transaction parsing. */
    (void)memcpy(encoded, encoded, written == 123U ? encoded_size : encoded_size);
    encoded[88] = 0U;
    encoded[89] = 0U;
    encoded[90] = 0U;
    encoded[91] = 0U;
    CHECK(!bdag_block_deserialize(encoded, encoded_size, chain_id, &decoded));

    /* Reject an oversized transaction length and an unsupported wire version. */
    CHECK(bdag_block_serialize(&block, chain_id, encoded,
                               sizeof(encoded), &written));
    encoded[88] = 0xFFU;
    encoded[89] = 0xFFU;
    encoded[90] = 0xFFU;
    encoded[91] = 0xFFU;
    CHECK(!bdag_block_deserialize(encoded, written, chain_id, &decoded));
    CHECK(bdag_block_serialize(&block, chain_id, encoded,
                               sizeof(encoded), &written));
    encoded[0] = 0U;
    encoded[1] = 2U;
    CHECK(!bdag_block_deserialize(encoded, written, chain_id, &decoded));

    /* Hashing and sizing reject missing required arguments. */
    CHECK(!bdag_block_serialized_size(&block, chain_id, NULL));
    CHECK(!bdag_block_compute_hash(&block, chain_id, NULL));
    CHECK(!bdag_block_serialize(&block, chain_id, NULL, 0U, &written));

    free(transaction.inputs);
    free(transaction.outputs);
    free(duplicate.inputs);
    free(duplicate.outputs);

    (void)printf("Block V1 tests passed\n");
    return 0;
}
