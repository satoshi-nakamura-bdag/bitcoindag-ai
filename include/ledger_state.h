#ifndef BDAG_LEDGER_STATE_H
#define BDAG_LEDGER_STATE_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#define BDAG_LEDGER_MAX_ACCOUNTS 1024U
#define BDAG_LEDGER_MAX_SUPPLY_BASE_UNITS UINT64_C(2100000000000000)
#define BDAG_LEDGER_STORAGE_HEADER_SIZE 48U
#define BDAG_LEDGER_STORAGE_RECORD_SIZE 24U

typedef struct {
    uint64_t account_id;
    uint64_t balance;
    bool voting_eligible;
    bool occupied;
} BdagLedgerAccount;

typedef struct {
    BdagLedgerAccount accounts[BDAG_LEDGER_MAX_ACCOUNTS];
    size_t account_count;
    bool genesis_sealed;
} BdagLedgerState;

/* C17 prototype: canonical memory encoding only; no disk persistence or authentication. */
void bdag_ledger_init(BdagLedgerState *state);
bool bdag_ledger_add_genesis_account(BdagLedgerState *state,
                                     uint64_t account_id,
                                     uint64_t initial_balance,
                                     bool voting_eligible);
bool bdag_ledger_seal_genesis(BdagLedgerState *state);
bool bdag_ledger_get_balance(const BdagLedgerState *state,
                             uint64_t account_id,
                             uint64_t *balance);
bool bdag_ledger_is_voting_eligible(const BdagLedgerState *state,
                                    uint64_t account_id,
                                    bool *eligible);
/* Canonical v1 encoding. Encoded bytes are not authenticated; checksum is disabled. */
bool bdag_ledger_encoded_size(const BdagLedgerState *state, size_t *size_out);
bool bdag_ledger_encode(const BdagLedgerState *state, uint8_t *buffer,
                        size_t capacity, size_t *written_out);
bool bdag_ledger_decode(const uint8_t *buffer, size_t length,
                        BdagLedgerState *state_out);

/* POSIX/Linux/Android file persistence. Files are private (0600) and atomically replaced.
 * save_file returns false on any durability error. If rename succeeded but the
 * subsequent directory fsync failed, the new file may already be visible even
 * though false is returned; after that point crash durability is uncertain.
 */
bool bdag_ledger_save_file(const char *path, const BdagLedgerState *state);
bool bdag_ledger_load_file(const char *path, BdagLedgerState *state_out);

bool bdag_ledger_transfer(BdagLedgerState *state,
                          uint64_t from_account_id,
                          uint64_t to_account_id,
                          uint64_t amount);

#endif
