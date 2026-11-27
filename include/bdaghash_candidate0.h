#ifndef BDAGHASH_CANDIDATE0_H
#define BDAGHASH_CANDIDATE0_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#define BDAGHASH_C0_BLOCK_BYTES 32U
#define BDAGHASH_C0_BLOCK_COUNT 1048576U
#define BDAGHASH_C0_TABLE_BYTES ((size_t)BDAGHASH_C0_BLOCK_BYTES * (size_t)BDAGHASH_C0_BLOCK_COUNT)
#define BDAGHASH_C0_WALK_STEPS 1024U
#define BDAGHASH_C0_CONTEXT_BYTES 108U

typedef struct {
    uint8_t chain_id[32];
    uint32_t protocol_version;
    uint64_t epoch;
    uint8_t challenge_id[32];
    uint8_t checkpoint_hash[32];
} BdagHashC0Context;

/* Caller-owned incremental builder state. Persist only as trusted local
 * process state together with the matching table; not a consensus proof. */
typedef struct {
    uint8_t seed[32];
    uint8_t last_block[32];
    uint32_t next_index;
    uint32_t block_count;
    bool initialized;
} BdagHashC0Builder;

/* Research-only API. A smaller block_count is permitted for unit tests and
 * benchmarks; consensus parameters remain fixed by the specification. */
bool bdaghash_c0_builder_init(const BdagHashC0Context *context,
                              uint32_t block_count,
                              uint8_t *table,
                              size_t table_size,
                              BdagHashC0Builder *builder);
bool bdaghash_c0_builder_step(BdagHashC0Builder *builder,
                              uint8_t *table,
                              size_t table_size,
                              uint32_t max_blocks);
bool bdaghash_c0_builder_validate(const BdagHashC0Context *context,
                                const BdagHashC0Builder *builder,
                                const uint8_t *table,
                                size_t table_size);
bool bdaghash_c0_builder_is_complete(const BdagHashC0Builder *builder);
bool bdaghash_c0_build_table(const BdagHashC0Context *context,
                             uint32_t block_count,
                             uint8_t *table,
                             size_t table_size);
bool bdaghash_c0_digest(const BdagHashC0Context *context,
                        const uint8_t payout_id[32],
                        uint64_t nonce,
                        const uint8_t *table,
                        uint32_t block_count,
                        uint8_t digest[32]);

#endif
