#include "ledger_state.h"

#include <string.h>

static BdagLedgerAccount *find_account(BdagLedgerState *state, uint64_t account_id)
{
    size_t i;
    if (state == NULL || account_id == 0U) return NULL;
    for (i = 0U; i < BDAG_LEDGER_MAX_ACCOUNTS; ++i) {
        if (state->accounts[i].occupied &&
            state->accounts[i].account_id == account_id) {
            return &state->accounts[i];
        }
    }
    return NULL;
}

static const BdagLedgerAccount *find_account_const(const BdagLedgerState *state,
                                                    uint64_t account_id)
{
    size_t i;
    if (state == NULL || account_id == 0U) return NULL;
    for (i = 0U; i < BDAG_LEDGER_MAX_ACCOUNTS; ++i) {
        if (state->accounts[i].occupied &&
            state->accounts[i].account_id == account_id) {
            return &state->accounts[i];
        }
    }
    return NULL;
}

void bdag_ledger_init(BdagLedgerState *state)
{
    if (state == NULL) return;
    (void)memset(state, 0, sizeof(*state));
}

bool bdag_ledger_add_genesis_account(BdagLedgerState *state,
                                     uint64_t account_id,
                                     uint64_t initial_balance,
                                     bool voting_eligible)
{
    size_t i;
    uint64_t total = 0U;
    if (state == NULL || state->genesis_sealed || account_id == 0U ||
        find_account(state, account_id) != NULL ||
        state->account_count >= BDAG_LEDGER_MAX_ACCOUNTS) {
        return false;
    }
    /* Enforce the fixed supply at the state transition boundary, not only
     * when serializing the ledger to disk. */
    for (i = 0U; i < BDAG_LEDGER_MAX_ACCOUNTS; ++i) {
        if (state->accounts[i].occupied) {
            if (UINT64_MAX - total < state->accounts[i].balance) return false;
            total += state->accounts[i].balance;
        }
    }
    if (initial_balance > BDAG_LEDGER_MAX_SUPPLY_BASE_UNITS ||
        total > BDAG_LEDGER_MAX_SUPPLY_BASE_UNITS - initial_balance) {
        return false;
    }
    for (i = 0U; i < BDAG_LEDGER_MAX_ACCOUNTS; ++i) {
        if (!state->accounts[i].occupied) {
            state->accounts[i].account_id = account_id;
            state->accounts[i].balance = initial_balance;
            state->accounts[i].voting_eligible = voting_eligible;
            state->accounts[i].occupied = true;
            ++state->account_count;
            return true;
        }
    }
    return false;
}

bool bdag_ledger_seal_genesis(BdagLedgerState *state)
{
    if (state == NULL || state->genesis_sealed || state->account_count == 0U) {
        return false;
    }
    state->genesis_sealed = true;
    return true;
}

bool bdag_ledger_get_balance(const BdagLedgerState *state,
                             uint64_t account_id,
                             uint64_t *balance)
{
    const BdagLedgerAccount *account;
    if (balance == NULL) return false;
    account = find_account_const(state, account_id);
    if (account == NULL) return false;
    *balance = account->balance;
    return true;
}

bool bdag_ledger_is_voting_eligible(const BdagLedgerState *state,
                                    uint64_t account_id,
                                    bool *eligible)
{
    const BdagLedgerAccount *account;
    if (eligible == NULL) return false;
    account = find_account_const(state, account_id);
    if (account == NULL) return false;
    *eligible = account->voting_eligible;
    return true;
}

bool bdag_ledger_transfer(BdagLedgerState *state,
                          uint64_t from_account_id,
                          uint64_t to_account_id,
                          uint64_t amount)
{
    BdagLedgerAccount *from;
    BdagLedgerAccount *to;
    if (state == NULL || !state->genesis_sealed || amount == 0U ||
        from_account_id == to_account_id) {
        return false;
    }
    from = find_account(state, from_account_id);
    to = find_account(state, to_account_id);
    if (from == NULL || to == NULL || from->balance < amount ||
        UINT64_MAX - to->balance < amount) {
        return false;
    }
    from->balance -= amount;
    to->balance += amount;
    return true;
}
