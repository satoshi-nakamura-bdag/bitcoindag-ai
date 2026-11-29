#ifndef BDAG_CRYPTO_H
#define BDAG_CRYPTO_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#define BDAG_CRYPTO_SHA256_BYTES 32U
#define BDAG_CRYPTO_ED25519_PRIVATE_KEY_BYTES 32U
#define BDAG_CRYPTO_ED25519_PUBLIC_KEY_BYTES 32U
#define BDAG_CRYPTO_ED25519_SIGNATURE_BYTES 64U
#define BDAG_CRYPTO_KEY_COMMITMENT_BYTES 32U

typedef struct {
    const uint8_t *data;
    size_t length;
} BdagCryptoSha256Part;

bool bdag_crypto_sha256(
    const uint8_t *data,
    size_t data_length,
    uint8_t digest[BDAG_CRYPTO_SHA256_BYTES]
);

bool bdag_crypto_sha256_parts(
    const BdagCryptoSha256Part *parts,
    size_t part_count,
    uint8_t digest[BDAG_CRYPTO_SHA256_BYTES]
);

bool bdag_crypto_ed25519_public_key(
    const uint8_t private_key[BDAG_CRYPTO_ED25519_PRIVATE_KEY_BYTES],
    uint8_t public_key[BDAG_CRYPTO_ED25519_PUBLIC_KEY_BYTES]
);

bool bdag_crypto_ed25519_sign(
    const uint8_t private_key[BDAG_CRYPTO_ED25519_PRIVATE_KEY_BYTES],
    const uint8_t *message,
    size_t message_length,
    uint8_t signature[BDAG_CRYPTO_ED25519_SIGNATURE_BYTES]
);

bool bdag_crypto_ed25519_verify(
    const uint8_t public_key[BDAG_CRYPTO_ED25519_PUBLIC_KEY_BYTES],
    const uint8_t *message,
    size_t message_length,
    const uint8_t signature[BDAG_CRYPTO_ED25519_SIGNATURE_BYTES]
);

bool bdag_crypto_ed25519_key_commitment(
    const uint8_t public_key[BDAG_CRYPTO_ED25519_PUBLIC_KEY_BYTES],
    uint8_t commitment[BDAG_CRYPTO_KEY_COMMITMENT_BYTES]
);

#endif
