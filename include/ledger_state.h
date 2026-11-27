#ifndef BDAG_LEDGER_STATE_H
#define BDAG_LEDGER_STATE_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#define BDAG_LEDGER_MAX_ACCOUNTS 1024U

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

/* In-memory C17 prototype only: no persistence, signatures, consensus proof or state root. */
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
bool bdag_ledger_transfer(BdagLedgerState *state,
                          uint64_t from_account_id,
                          uint64_t to_account_id,
                          uint64_t amount);

#endif
