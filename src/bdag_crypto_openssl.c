#include "bdag_crypto.h"

#include <openssl/evp.h>
#include <string.h>

static const uint8_t key_commitment_domain[] = "BDAG-ED25519-KEY-V1";

bool bdag_crypto_sha256_parts(
    const BdagCryptoSha256Part *parts,
    size_t part_count,
    uint8_t digest[BDAG_CRYPTO_SHA256_BYTES]
)
{
    EVP_MD_CTX *context;
    uint8_t result[BDAG_CRYPTO_SHA256_BYTES];
    unsigned int result_length = 0U;
    size_t i;
    bool ok = false;

    if (digest == NULL || (parts == NULL && part_count != 0U)) {
        return false;
    }

    for (i = 0U; i < part_count; ++i) {
        if (parts[i].data == NULL && parts[i].length != 0U) {
            return false;
        }
    }

    context = EVP_MD_CTX_new();
    if (context == NULL) {
        return false;
    }

    if (EVP_DigestInit_ex(context, EVP_sha256(), NULL) != 1) {
        goto cleanup;
    }

    for (i = 0U; i < part_count; ++i) {
        if (parts[i].length != 0U &&
            EVP_DigestUpdate(
                context,
                parts[i].data,
                parts[i].length) != 1) {
            goto cleanup;
        }
    }

    if (EVP_DigestFinal_ex(context, result, &result_length) == 1 &&
        result_length == BDAG_CRYPTO_SHA256_BYTES) {
        (void)memcpy(digest, result, sizeof(result));
        ok = true;
    }

cleanup:
    EVP_MD_CTX_free(context);
    return ok;
}

bool bdag_crypto_sha256(
    const uint8_t *data,
    size_t data_length,
    uint8_t digest[BDAG_CRYPTO_SHA256_BYTES]
)
{
    const BdagCryptoSha256Part part = {data, data_length};

    return bdag_crypto_sha256_parts(&part, 1U, digest);
}

bool bdag_crypto_ed25519_public_key(
    const uint8_t private_key[BDAG_CRYPTO_ED25519_PRIVATE_KEY_BYTES],
    uint8_t public_key[BDAG_CRYPTO_ED25519_PUBLIC_KEY_BYTES]
)
{
    EVP_PKEY *key = NULL;
    uint8_t result[BDAG_CRYPTO_ED25519_PUBLIC_KEY_BYTES];
    size_t result_length = sizeof(result);
    bool ok = false;

    if (private_key == NULL || public_key == NULL) {
        return false;
    }

    key = EVP_PKEY_new_raw_private_key(
        EVP_PKEY_ED25519, NULL, private_key,
        BDAG_CRYPTO_ED25519_PRIVATE_KEY_BYTES
    );
    if (key == NULL) {
        return false;
    }

    if (EVP_PKEY_get_raw_public_key(key, result, &result_length) == 1 &&
        result_length == sizeof(result)) {
        (void)memcpy(public_key, result, sizeof(result));
        ok = true;
    }

    EVP_PKEY_free(key);
    return ok;
}

bool bdag_crypto_ed25519_sign(
    const uint8_t private_key[BDAG_CRYPTO_ED25519_PRIVATE_KEY_BYTES],
    const uint8_t *message,
    size_t message_length,
    uint8_t signature[BDAG_CRYPTO_ED25519_SIGNATURE_BYTES]
)
{
    EVP_PKEY *key = NULL;
    EVP_MD_CTX *context = NULL;
    uint8_t result[BDAG_CRYPTO_ED25519_SIGNATURE_BYTES];
    size_t result_length = sizeof(result);
    bool ok = false;

    if (private_key == NULL || signature == NULL ||
        (message == NULL && message_length != 0U)) {
        return false;
    }

    key = EVP_PKEY_new_raw_private_key(
        EVP_PKEY_ED25519, NULL, private_key,
        BDAG_CRYPTO_ED25519_PRIVATE_KEY_BYTES
    );
    if (key == NULL) {
        goto cleanup;
    }

    context = EVP_MD_CTX_new();
    if (context == NULL) {
        goto cleanup;
    }

    if (EVP_DigestSignInit(context, NULL, NULL, NULL, key) == 1 &&
        EVP_DigestSign(
            context, result, &result_length, message, message_length
        ) == 1 &&
        result_length == sizeof(result)) {
        (void)memcpy(signature, result, sizeof(result));
        ok = true;
    }

cleanup:
    EVP_MD_CTX_free(context);
    EVP_PKEY_free(key);
    return ok;
}

bool bdag_crypto_ed25519_verify(
    const uint8_t public_key[BDAG_CRYPTO_ED25519_PUBLIC_KEY_BYTES],
    const uint8_t *message,
    size_t message_length,
    const uint8_t signature[BDAG_CRYPTO_ED25519_SIGNATURE_BYTES]
)
{
    EVP_PKEY *key = NULL;
    EVP_MD_CTX *context = NULL;
    bool ok = false;

    if (public_key == NULL || signature == NULL ||
        (message == NULL && message_length != 0U)) {
        return false;
    }

    key = EVP_PKEY_new_raw_public_key(
        EVP_PKEY_ED25519, NULL, public_key,
        BDAG_CRYPTO_ED25519_PUBLIC_KEY_BYTES
    );
    if (key == NULL) {
        goto cleanup;
    }

    context = EVP_MD_CTX_new();
    if (context == NULL) {
        goto cleanup;
    }

    ok = EVP_DigestVerifyInit(context, NULL, NULL, NULL, key) == 1 &&
         EVP_DigestVerify(
             context, signature, BDAG_CRYPTO_ED25519_SIGNATURE_BYTES,
             message, message_length
         ) == 1;

cleanup:
    EVP_MD_CTX_free(context);
    EVP_PKEY_free(key);
    return ok;
}

bool bdag_crypto_ed25519_key_commitment(
    const uint8_t public_key[BDAG_CRYPTO_ED25519_PUBLIC_KEY_BYTES],
    uint8_t commitment[BDAG_CRYPTO_KEY_COMMITMENT_BYTES]
)
{
    EVP_MD_CTX *context;
    uint8_t result[BDAG_CRYPTO_KEY_COMMITMENT_BYTES];
    unsigned int result_length = 0U;
    bool ok = false;

    if (public_key == NULL || commitment == NULL) {
        return false;
    }

    context = EVP_MD_CTX_new();
    if (context == NULL) {
        return false;
    }

    if (EVP_DigestInit_ex(context, EVP_sha256(), NULL) == 1 &&
        EVP_DigestUpdate(
            context, key_commitment_domain,
            sizeof(key_commitment_domain) - 1U
        ) == 1 &&
        EVP_DigestUpdate(
            context, public_key, BDAG_CRYPTO_ED25519_PUBLIC_KEY_BYTES
        ) == 1 &&
        EVP_DigestFinal_ex(context, result, &result_length) == 1 &&
        result_length == sizeof(result)) {
        (void)memcpy(commitment, result, sizeof(result));
        ok = true;
    }

    EVP_MD_CTX_free(context);
    return ok;
}
