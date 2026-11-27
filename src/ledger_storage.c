#include "ledger_state.h"

#include <string.h>

#define BDAG_STORAGE_VERSION 1U
#define BDAG_STORAGE_CHECKSUM_NONE 0U

static const uint8_t storage_magic[8] = {
    (uint8_t)'B', (uint8_t)'D', (uint8_t)'A', (uint8_t)'G',
    (uint8_t)'L', (uint8_t)'E', (uint8_t)'D', (uint8_t)'G'
};

static void put_u32_be(uint8_t *p, uint32_t v)
{
    p[0] = (uint8_t)(v >> 24);
    p[1] = (uint8_t)(v >> 16);
    p[2] = (uint8_t)(v >> 8);
    p[3] = (uint8_t)v;
}

static void put_u64_be(uint8_t *p, uint64_t v)
{
    unsigned int i;
    for (i = 0U; i < 8U; ++i) p[i] = (uint8_t)(v >> (56U - (i * 8U)));
}

static uint32_t get_u32_be(const uint8_t *p)
{
    return ((uint32_t)p[0] << 24) | ((uint32_t)p[1] << 16) |
           ((uint32_t)p[2] << 8) | (uint32_t)p[3];
}

static uint64_t get_u64_be(const uint8_t *p)
{
    uint64_t v = 0U;
    unsigned int i;
    for (i = 0U; i < 8U; ++i) v = (v << 8) | (uint64_t)p[i];
    return v;
}

static BdagLedgerAccount *find_account(BdagLedgerState *state, uint64_t account_id)
{
    size_t i;
    if (state == NULL || account_id == 0U) return NULL;
    for (i = 0U; i < BDAG_LEDGER_MAX_ACCOUNTS; ++i) {
        if (state->accounts[i].occupied &&
            state->accounts[i].account_id == account_id) return &state->accounts[i];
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
            state->accounts[i].account_id == account_id) return &state->accounts[i];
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
    if (state == NULL || state->genesis_sealed || account_id == 0U ||
        find_account(state, account_id) != NULL ||
        state->account_count >= BDAG_LEDGER_MAX_ACCOUNTS) return false;
    for (i = 0U; i < BDAG_LEDGER_MAX_ACCOUNTS; ++i) {
        if (!state->accounts[i].occupied) {
            state->accounts[i].account_id = account_id;
            state->accounts[i].balance = initial_balance;
            /* Legacy compatibility only; never serialized or trusted for DAO power. */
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
    if (state == NULL || state->genesis_sealed || state->account_count == 0U) return false;
    state->genesis_sealed = true;
    return true;
}

bool bdag_ledger_get_balance(const BdagLedgerState *state,
                             uint64_t account_id, uint64_t *balance)
{
    const BdagLedgerAccount *account;
    if (balance == NULL) return false;
    account = find_account_const(state, account_id);
    if (account == NULL) return false;
    *balance = account->balance;
    return true;
}

bool bdag_ledger_is_voting_eligible(const BdagLedgerState *state,
                                    uint64_t account_id, bool *eligible)
{
    const BdagLedgerAccount *account;
    if (eligible == NULL) return false;
    account = find_account_const(state, account_id);
    if (account == NULL) return false;
    /* Transitional API only. DAO voting must use a finalized policy snapshot. */
    *eligible = account->voting_eligible;
    return true;
}

bool bdag_ledger_encoded_size(const BdagLedgerState *state, size_t *size_out)
{
    size_t i, count = 0U;
    uint64_t total = 0U;
    if (state == NULL || size_out == NULL ||
        state->account_count > BDAG_LEDGER_MAX_ACCOUNTS) return false;
    for (i = 0U; i < BDAG_LEDGER_MAX_ACCOUNTS; ++i) {
        const BdagLedgerAccount *a = &state->accounts[i];
        if (!a->occupied) continue;
        if (a->account_id == 0U || UINT64_MAX - total < a->balance) return false;
        total += a->balance;
        if (total > BDAG_LEDGER_MAX_SUPPLY_BASE_UNITS) return false;
        ++count;
    }
    if (count != state->account_count) return false;
    if (count > (SIZE_MAX - BDAG_LEDGER_STORAGE_HEADER_SIZE) /
                BDAG_LEDGER_STORAGE_RECORD_SIZE) return false;
    *size_out = BDAG_LEDGER_STORAGE_HEADER_SIZE +
                (count * BDAG_LEDGER_STORAGE_RECORD_SIZE);
    return true;
}

bool bdag_ledger_encode(const BdagLedgerState *state, uint8_t *buffer,
                        size_t capacity, size_t *written_out)
{
    size_t required, i, j, count = 0U;
    const BdagLedgerAccount *ordered[BDAG_LEDGER_MAX_ACCOUNTS];
    if (buffer == NULL || written_out == NULL ||
        !bdag_ledger_encoded_size(state, &required) || capacity < required) return false;
    for (i = 0U; i < BDAG_LEDGER_MAX_ACCOUNTS; ++i) {
        if (state->accounts[i].occupied) ordered[count++] = &state->accounts[i];
    }
    for (i = 1U; i < count; ++i) {
        const BdagLedgerAccount *item = ordered[i];
        j = i;
        while (j > 0U && ordered[j - 1U]->account_id > item->account_id) {
            ordered[j] = ordered[j - 1U];
            --j;
        }
        ordered[j] = item;
    }
    (void)memset(buffer, 0, required);
    (void)memcpy(buffer, storage_magic, sizeof(storage_magic));
    put_u32_be(buffer + 8U, BDAG_STORAGE_VERSION);
    put_u32_be(buffer + 12U, BDAG_LEDGER_STORAGE_HEADER_SIZE);
    put_u64_be(buffer + 16U, (uint64_t)(required - BDAG_LEDGER_STORAGE_HEADER_SIZE));
    put_u64_be(buffer + 24U, (uint64_t)count);
    buffer[32U] = state->genesis_sealed ? 1U : 0U;
    put_u32_be(buffer + 40U, BDAG_STORAGE_CHECKSUM_NONE);
    put_u32_be(buffer + 44U, 0U);
    for (i = 0U; i < count; ++i) {
        uint8_t *record = buffer + BDAG_LEDGER_STORAGE_HEADER_SIZE +
                          (i * BDAG_LEDGER_STORAGE_RECORD_SIZE);
        put_u64_be(record, ordered[i]->account_id);
        put_u64_be(record + 8U, ordered[i]->balance);
        record[16U] = 0U; /* no account-level voting eligibility flag */
    }
    *written_out = required;
    return true;
}

bool bdag_ledger_decode(const uint8_t *buffer, size_t length,
                        BdagLedgerState *state_out)
{
    BdagLedgerState temporary;
    uint64_t payload_length, account_count, total = 0U, previous_id = 0U;
    size_t expected, i;
    if (buffer == NULL || state_out == NULL ||
        length < BDAG_LEDGER_STORAGE_HEADER_SIZE) return false;
    if (memcmp(buffer, storage_magic, sizeof(storage_magic)) != 0 ||
        get_u32_be(buffer + 8U) != BDAG_STORAGE_VERSION ||
        get_u32_be(buffer + 12U) != BDAG_LEDGER_STORAGE_HEADER_SIZE ||
        buffer[32U] > 1U || buffer[33U] != 0U || buffer[34U] != 0U ||
        buffer[35U] != 0U || buffer[36U] != 0U || buffer[37U] != 0U ||
        buffer[38U] != 0U || buffer[39U] != 0U ||
        get_u32_be(buffer + 40U) != BDAG_STORAGE_CHECKSUM_NONE ||
        get_u32_be(buffer + 44U) != 0U) return false;
    payload_length = get_u64_be(buffer + 16U);
    account_count = get_u64_be(buffer + 24U);
    if (account_count > BDAG_LEDGER_MAX_ACCOUNTS ||
        account_count > (SIZE_MAX - BDAG_LEDGER_STORAGE_HEADER_SIZE) /
                        BDAG_LEDGER_STORAGE_RECORD_SIZE) return false;
    expected = BDAG_LEDGER_STORAGE_HEADER_SIZE +
               ((size_t)account_count * BDAG_LEDGER_STORAGE_RECORD_SIZE);
    if (payload_length != (uint64_t)(expected - BDAG_LEDGER_STORAGE_HEADER_SIZE) ||
        length != expected) return false;
    bdag_ledger_init(&temporary);
    temporary.genesis_sealed = buffer[32U] == 1U;
    if (account_count == 0U && temporary.genesis_sealed) return false;
    for (i = 0U; i < (size_t)account_count; ++i) {
        const uint8_t *record = buffer + BDAG_LEDGER_STORAGE_HEADER_SIZE +
                                (i * BDAG_LEDGER_STORAGE_RECORD_SIZE);
        uint64_t id = get_u64_be(record);
        uint64_t balance = get_u64_be(record + 8U);
        if (id == 0U || id <= previous_id || record[16U] != 0U ||
            record[17U] != 0U || record[18U] != 0U || record[19U] != 0U ||
            record[20U] != 0U || record[21U] != 0U ||
            record[22U] != 0U || record[23U] != 0U ||
            UINT64_MAX - total < balance) return false;
        total += balance;
        if (total > BDAG_LEDGER_MAX_SUPPLY_BASE_UNITS) return false;
        temporary.accounts[i].account_id = id;
        temporary.accounts[i].balance = balance;
        temporary.accounts[i].voting_eligible = false;
        temporary.accounts[i].occupied = true;
        previous_id = id;
    }
    temporary.account_count = (size_t)account_count;
    *state_out = temporary;
    return true;
}

bool bdag_ledger_transfer(BdagLedgerState *state,
                          uint64_t from_account_id,
                          uint64_t to_account_id,
                          uint64_t amount)
{
    BdagLedgerAccount *from, *to;
    if (state == NULL || !state->genesis_sealed || amount == 0U ||
        from_account_id == to_account_id) return false;
    from = find_account(state, from_account_id);
    to = find_account(state, to_account_id);
    if (from == NULL || to == NULL || from->balance < amount ||
        UINT64_MAX - to->balance < amount) return false;
    from->balance -= amount;
    to->balance += amount;
    return true;
}
