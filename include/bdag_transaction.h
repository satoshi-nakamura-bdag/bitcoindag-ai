#ifndef BDAG_TRANSACTION_H
#define BDAG_TRANSACTION_H

#include "bdag_utxo.h"

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#define BDAG_TRANSACTION_VERSION 1U
#define BDAG_TRANSACTION_MAX_INPUTS 256U
#define BDAG_TRANSACTION_MAX_OUTPUTS 256U
#define BDAG_TRANSACTION_MAX_BYTES 102400U
#define BDAG_TRANSACTION_PUBLIC_KEY_BYTES 32U
#define BDAG_TRANSACTION_SIGNATURE_BYTES 64U

#define BDAG_TRANSACTION_MAX_BODY_BYTES \
    (38U + BDAG_TRANSACTION_MAX_INPUTS * 36U + \
     BDAG_TRANSACTION_MAX_OUTPUTS * 41U)

typedef struct {
    BdagOutpoint previous_output;
    uint8_t public_key[BDAG_TRANSACTION_PUBLIC_KEY_BYTES];
    uint8_t signature[BDAG_TRANSACTION_SIGNATURE_BYTES];
} BdagTransactionInput;

typedef struct {
    uint64_t amount;
    uint8_t lock_type;
    uint8_t lock_data[BDAG_UTXO_LOCK_DATA_BYTES];
} BdagTransactionOutput;

typedef struct {
    uint16_t version;
    uint8_t chain_id[32];
    BdagTransactionInput *inputs;
    size_t input_count;
    BdagTransactionOutput *outputs;
    size_t output_count;
} BdagTransaction;

bool bdag_transaction_canonicalize_inputs(BdagTransaction *transaction);
bool bdag_transaction_validate_structure(const BdagTransaction *transaction);
bool bdag_transaction_body_size(const BdagTransaction *transaction, size_t *size);
bool bdag_transaction_serialized_size(const BdagTransaction *transaction, size_t *size);
bool bdag_transaction_serialize_body(
    const BdagTransaction *transaction,
    uint8_t *buffer,
    size_t capacity,
    size_t *written);
bool bdag_transaction_compute_txid(
    const BdagTransaction *transaction,
    uint8_t txid[32]);
bool bdag_transaction_signature_message(
    const BdagTransaction *transaction,
    uint32_t input_index,
    uint8_t *buffer,
    size_t capacity,
    size_t *written);


bool bdag_transaction_apply(
    BdagUtxoSet *set,
    const BdagTransaction *transaction,
    const uint8_t expected_chain_id[32],
    uint64_t *fee_out);


bool bdag_transaction_serialize(
    const BdagTransaction *transaction,
    uint8_t *buffer,
    size_t capacity,
    size_t *written
);

/*
 * transaction_out must be fully zero-initialized.
 * On failure, transaction_out remains unchanged.
 */
bool bdag_transaction_deserialize(
    const uint8_t *buffer,
    size_t length,
    BdagTransaction *transaction_out
);

/*
 * Only use this function for transactions that own their input
 * and output arrays, such as successfully deserialized transactions.
 */
void bdag_transaction_free(BdagTransaction *transaction);

#endif
