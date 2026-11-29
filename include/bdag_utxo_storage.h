#ifndef BDAG_UTXO_STORAGE_H
#define BDAG_UTXO_STORAGE_H

#include "bdag_utxo.h"

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#define BDAG_UTXO_STORAGE_VERSION 1U
#define BDAG_UTXO_STORAGE_HEADER_SIZE 72U
#define BDAG_UTXO_STORAGE_RECORD_SIZE 77U
#define BDAG_UTXO_STORAGE_MAX_ENTRIES 262144U

#define BDAG_UTXO_STORAGE_MAX_FILE_SIZE \
    (BDAG_UTXO_STORAGE_HEADER_SIZE + \
     (BDAG_UTXO_STORAGE_MAX_ENTRIES * \
      BDAG_UTXO_STORAGE_RECORD_SIZE))

bool bdag_utxo_storage_encoded_size(
    const BdagUtxoSet *set,
    size_t *size);

bool bdag_utxo_storage_encode(
    const BdagUtxoSet *set,
    uint8_t *buffer,
    size_t capacity,
    size_t *written);

/*
 * set_out must point to a zero-initialized or initialized BdagUtxoSet.
 * On success, the previous set is freed and replaced with the decoded set.
 * On failure, the previous set remains unchanged.
 */
bool bdag_utxo_storage_decode(
    const uint8_t *buffer,
    size_t length,
    BdagUtxoSet *set_out);

bool bdag_utxo_storage_save_file(
    const char *path,
    const BdagUtxoSet *set);

/*
 * set_out must point to a zero-initialized or initialized BdagUtxoSet.
 * On success, the previous set is freed and replaced with the loaded set.
 * On failure, the previous set remains unchanged.
 */
bool bdag_utxo_storage_load_file(
    const char *path,
    BdagUtxoSet *set_out);

#endif
