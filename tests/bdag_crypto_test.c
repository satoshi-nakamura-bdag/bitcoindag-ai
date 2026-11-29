#include "bdag_crypto.h"

#include <stdio.h>
#include <string.h>

static bool decode_hex(const char *hex, uint8_t *output, size_t output_length)
{
    size_t i;

    for (i = 0U; i < output_length; ++i) {
        unsigned int value = 0U;

        if (sscanf(hex + (i * 2U), "%2x", &value) != 1) {
            return false;
        }
        output[i] = (uint8_t)value;
    }

    return hex[output_length * 2U] == '\0';
}

static bool test_sha256(void)
{
    static const char expected_hex[] =
        "ba7816bf8f01cfea414140de5dae2223"
        "b00361a396177a9cb410ff61f20015ad";
    static const uint8_t message[] = {'a', 'b', 'c'};
    static const uint8_t first[] = {'a'};
    static const uint8_t second[] = {'b'};
    static const uint8_t third[] = {'c'};
    const BdagCryptoSha256Part parts[] = {
        {first, sizeof(first)},
        {second, sizeof(second)},
        {third, sizeof(third)}
    };
    uint8_t expected[BDAG_CRYPTO_SHA256_BYTES];
    uint8_t actual[BDAG_CRYPTO_SHA256_BYTES];

    return decode_hex(expected_hex, expected, sizeof(expected)) &&
           bdag_crypto_sha256(message, sizeof(message), actual) &&
           memcmp(actual, expected, sizeof(actual)) == 0 &&
           bdag_crypto_sha256_parts(
               parts,
               sizeof(parts) / sizeof(parts[0]),
               actual) &&
           memcmp(actual, expected, sizeof(actual)) == 0;
}

static bool test_ed25519_rfc8032(void)
{
    static const char private_hex[] =
        "9d61b19deffd5a60ba844af492ec2cc4"
        "4449c5697b326919703bac031cae7f60";
    static const char public_hex[] =
        "d75a980182b10ab7d54bfed3c964073a"
        "0ee172f3daa62325af021a68f707511a";
    static const char signature_hex[] =
        "e5564300c360ac729086e2cc806e828a"
        "84877f1eb8e5d974d873e06522490155"
        "5fb8821590a33bacc61e39701cf9b46b"
        "d25bf5f0595bbe24655141438e7a100b";
    uint8_t private_key[BDAG_CRYPTO_ED25519_PRIVATE_KEY_BYTES];
    uint8_t expected_public[BDAG_CRYPTO_ED25519_PUBLIC_KEY_BYTES];
    uint8_t expected_signature[BDAG_CRYPTO_ED25519_SIGNATURE_BYTES];
    uint8_t public_key[BDAG_CRYPTO_ED25519_PUBLIC_KEY_BYTES];
    uint8_t signature[BDAG_CRYPTO_ED25519_SIGNATURE_BYTES];
    uint8_t changed_message = 0x01U;

    if (!decode_hex(private_hex, private_key, sizeof(private_key)) ||
        !decode_hex(public_hex, expected_public, sizeof(expected_public)) ||
        !decode_hex(signature_hex, expected_signature, sizeof(expected_signature))) {
        return false;
    }

    if (!bdag_crypto_ed25519_public_key(private_key, public_key) ||
        memcmp(public_key, expected_public, sizeof(public_key)) != 0) {
        return false;
    }

    if (!bdag_crypto_ed25519_sign(private_key, NULL, 0U, signature) ||
        memcmp(signature, expected_signature, sizeof(signature)) != 0) {
        return false;
    }

    if (!bdag_crypto_ed25519_verify(
            public_key, NULL, 0U, signature)) {
        return false;
    }

    return !bdag_crypto_ed25519_verify(
        public_key, &changed_message, sizeof(changed_message), signature
    );
}

static bool test_key_commitment(void)
{
    static const uint8_t domain[] = "BDAG-ED25519-KEY-V1";
    uint8_t public_key[BDAG_CRYPTO_ED25519_PUBLIC_KEY_BYTES] = {0};
    uint8_t input[(sizeof(domain) - 1U) + BDAG_CRYPTO_ED25519_PUBLIC_KEY_BYTES];
    uint8_t commitment[BDAG_CRYPTO_KEY_COMMITMENT_BYTES];
    uint8_t expected[BDAG_CRYPTO_KEY_COMMITMENT_BYTES];

    (void)memcpy(input, domain, sizeof(domain) - 1U);
    (void)memcpy(input + sizeof(domain) - 1U, public_key, sizeof(public_key));

    return bdag_crypto_ed25519_key_commitment(public_key, commitment) &&
           bdag_crypto_sha256(input, sizeof(input), expected) &&
           memcmp(commitment, expected, sizeof(commitment)) == 0;
}

int main(void)
{
    if (!test_sha256()) {
        (void)fprintf(stderr, "FAIL: SHA-256 test\n");
        return 1;
    }

    if (!test_ed25519_rfc8032()) {
        (void)fprintf(stderr, "FAIL: Ed25519 RFC 8032 test\n");
        return 1;
    }

    if (!test_key_commitment()) {
        (void)fprintf(stderr, "FAIL: key commitment test\n");
        return 1;
    }

    (void)puts("BDAG crypto tests: PASS");
    return 0;
}
