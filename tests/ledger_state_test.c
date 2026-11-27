#include "ledger_state.h"

#include <stdio.h>
#include <stdint.h>
#include <string.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/stat.h>
#include <fcntl.h>

#define CHECK(expr) do { if (!(expr)) { \
    (void)fprintf(stderr, "FAIL %s:%d: %s\\n", __FILE__, __LINE__, #expr); \
    return 1; \
} } while (0)

static int test_genesis_and_transfer(void)
{
    BdagLedgerState state;
    uint64_t balance = 0U;
    bool eligible = false;
    bdag_ledger_init(&state);
    CHECK(bdag_ledger_add_genesis_account(&state, 1U, 1000U, true));
    CHECK(bdag_ledger_add_genesis_account(&state, 2U, 50U, false));
    CHECK(!bdag_ledger_add_genesis_account(&state, 1U, 1U, true));
    CHECK(bdag_ledger_seal_genesis(&state));
    CHECK(!bdag_ledger_add_genesis_account(&state, 3U, 1U, true));
    CHECK(bdag_ledger_transfer(&state, 1U, 2U, 250U));
    CHECK(bdag_ledger_get_balance(&state, 1U, &balance));
    CHECK(balance == 750U);
    CHECK(bdag_ledger_get_balance(&state, 2U, &balance));
    CHECK(balance == 300U);
    CHECK(bdag_ledger_is_voting_eligible(&state, 1U, &eligible));
    CHECK(eligible);
    CHECK(bdag_ledger_is_voting_eligible(&state, 2U, &eligible));
    CHECK(!eligible);
    return 0;
}

static int test_rejected_transfers(void)
{
    BdagLedgerState state;
    uint64_t balance = 0U;
    bdag_ledger_init(&state);
    CHECK(bdag_ledger_add_genesis_account(&state, 10U, 5U, true));
    CHECK(bdag_ledger_add_genesis_account(&state, 11U, 10U, true));
    CHECK(bdag_ledger_seal_genesis(&state));
    CHECK(bdag_ledger_transfer(&state, 10U, 11U, 1U));
    CHECK(bdag_ledger_transfer(&state, 11U, 10U, 1U));
    CHECK(!bdag_ledger_transfer(&state, 10U, 10U, 1U));
    CHECK(!bdag_ledger_transfer(&state, 10U, 11U, 0U));
    CHECK(!bdag_ledger_transfer(&state, 10U, 99U, 1U));
    CHECK(!bdag_ledger_transfer(&state, 99U, 10U, 1U));
    CHECK(!bdag_ledger_transfer(&state, 10U, 11U, 6U));
    CHECK(bdag_ledger_get_balance(&state, 10U, &balance));
    CHECK(balance == 5U);
    return 0;
}

static int test_canonical_storage_round_trip(void)
{
    BdagLedgerState original, restored;
    uint8_t bytes[BDAG_LEDGER_STORAGE_HEADER_SIZE +
                  (BDAG_LEDGER_MAX_ACCOUNTS * BDAG_LEDGER_STORAGE_RECORD_SIZE)];
    size_t needed = 0U, written = 0U;
    uint64_t balance = 0U;
    bool eligible = true;
    bdag_ledger_init(&original);
    CHECK(bdag_ledger_add_genesis_account(&original, 9U, 300U, true));
    CHECK(bdag_ledger_add_genesis_account(&original, 2U, 700U, false));
    CHECK(bdag_ledger_seal_genesis(&original));
    CHECK(bdag_ledger_encoded_size(&original, &needed));
    CHECK(needed == BDAG_LEDGER_STORAGE_HEADER_SIZE + (2U * BDAG_LEDGER_STORAGE_RECORD_SIZE));
    CHECK(bdag_ledger_encode(&original, bytes, sizeof(bytes), &written));
    CHECK(written == needed);
    CHECK(bdag_ledger_decode(bytes, written, &restored));
    CHECK(restored.account_count == 2U);
    CHECK(restored.genesis_sealed);
    CHECK(bdag_ledger_get_balance(&restored, 2U, &balance));
    CHECK(balance == 700U);
    CHECK(bdag_ledger_get_balance(&restored, 9U, &balance));
    CHECK(balance == 300U);
    CHECK(bdag_ledger_is_voting_eligible(&restored, 9U, &eligible));
    CHECK(!eligible); /* legacy eligibility is deliberately not persisted */
    {
        uint8_t second[BDAG_LEDGER_STORAGE_HEADER_SIZE +
                       (BDAG_LEDGER_MAX_ACCOUNTS * BDAG_LEDGER_STORAGE_RECORD_SIZE)];
        size_t second_written = 0U;
        CHECK(bdag_ledger_encode(&restored, second, sizeof(second), &second_written));
        CHECK(second_written == written);
        CHECK(memcmp(bytes, second, written) == 0);
    }
    return 0;
}

static int test_storage_rejects_malformed_data(void)
{
    BdagLedgerState state, before;
    uint8_t bytes[BDAG_LEDGER_STORAGE_HEADER_SIZE +
                  (BDAG_LEDGER_MAX_ACCOUNTS * BDAG_LEDGER_STORAGE_RECORD_SIZE)];
    size_t written = 0U;
    bdag_ledger_init(&state);
    CHECK(bdag_ledger_add_genesis_account(&state, 1U, 100U, true));
    CHECK(bdag_ledger_seal_genesis(&state));
    CHECK(bdag_ledger_encode(&state, bytes, sizeof(bytes), &written));
    bdag_ledger_init(&before);
    CHECK(bdag_ledger_add_genesis_account(&before, 77U, 55U, false));
    state = before;
    CHECK(!bdag_ledger_decode(bytes, written - 1U, &state));
    CHECK(state.account_count == 1U);
    CHECK(state.accounts[0].account_id == 77U);
    bytes[0] ^= 0x01U;
    CHECK(!bdag_ledger_decode(bytes, written, &state));
    bytes[0] ^= 0x01U;
    bytes[23U] = 0U; /* payload length no longer matches */
    CHECK(!bdag_ledger_decode(bytes, written, &state));
    CHECK(state.account_count == 1U);
    CHECK(state.accounts[0].account_id == 77U);
    return 0;
}

static int test_storage_rejects_invalid_supply_and_duplicate_ids(void)
{
    BdagLedgerState state, restored;
    uint8_t bytes[BDAG_LEDGER_STORAGE_HEADER_SIZE +
                  (BDAG_LEDGER_MAX_ACCOUNTS * BDAG_LEDGER_STORAGE_RECORD_SIZE)];
    size_t written = 0U;
    bdag_ledger_init(&state);
    CHECK(!bdag_ledger_add_genesis_account(&state, 1U,
          BDAG_LEDGER_MAX_SUPPLY_BASE_UNITS + 1U, false));
    CHECK(state.account_count == 0U);
    /* An empty, unsealed ledger is a valid initial storage state. */
    CHECK(bdag_ledger_encoded_size(&state, &written));
    CHECK(written == BDAG_LEDGER_STORAGE_HEADER_SIZE);

    /* Genesis allocations must not exceed the fixed supply in aggregate. */
    CHECK(bdag_ledger_add_genesis_account(
        &state, 1U, BDAG_LEDGER_MAX_SUPPLY_BASE_UNITS - 10U, false));
    CHECK(!bdag_ledger_add_genesis_account(&state, 2U, 11U, false));
    CHECK(state.account_count == 1U);
    CHECK(bdag_ledger_add_genesis_account(&state, 2U, 10U, false));
    CHECK(bdag_ledger_encoded_size(&state, &written));
    bdag_ledger_init(&state);
    CHECK(bdag_ledger_add_genesis_account(&state, 1U, 10U, false));
    CHECK(bdag_ledger_add_genesis_account(&state, 2U, 20U, false));
    CHECK(bdag_ledger_encode(&state, bytes, sizeof(bytes), &written));
    /* Force the second record's ID to equal the first record's ID. */
    memcpy(bytes + BDAG_LEDGER_STORAGE_HEADER_SIZE + BDAG_LEDGER_STORAGE_RECORD_SIZE,
           bytes + BDAG_LEDGER_STORAGE_HEADER_SIZE, 8U);
    bdag_ledger_init(&restored);
    CHECK(!bdag_ledger_decode(bytes, written, &restored));
    return 0;
}

static int test_posix_file_persistence(void)
{
    BdagLedgerState original, restored, invalid;
    uint64_t balance = 0U;
    char path[] = "/tmp/bdag-ledger-test-XXXXXX";
    int fd = mkstemp(path);
    CHECK(fd >= 0);
    CHECK(close(fd) == 0);
    CHECK(unlink(path) == 0);

    bdag_ledger_init(&original);
    CHECK(bdag_ledger_add_genesis_account(&original, 42U, 123456U, true));
    CHECK(bdag_ledger_add_genesis_account(&original, 7U, 654321U, false));
    CHECK(bdag_ledger_seal_genesis(&original));
    CHECK(bdag_ledger_save_file(path, &original));

    bdag_ledger_init(&restored);
    CHECK(bdag_ledger_add_genesis_account(&restored, 99U, 9U, false));
    CHECK(bdag_ledger_load_file(path, &restored));
    CHECK(restored.account_count == 2U);
    CHECK(restored.genesis_sealed);
    CHECK(bdag_ledger_get_balance(&restored, 42U, &balance));
    CHECK(balance == 123456U);

    /* Existing destination is atomically replaced by a second valid state. */
    {
        BdagLedgerState replacement;
        bdag_ledger_init(&replacement);
        CHECK(bdag_ledger_add_genesis_account(&replacement, 42U, 777U, true));
        CHECK(bdag_ledger_seal_genesis(&replacement));
        CHECK(bdag_ledger_save_file(path, &replacement));
        bdag_ledger_init(&restored);
        CHECK(bdag_ledger_load_file(path, &restored));
        CHECK(restored.account_count == 1U);
        CHECK(bdag_ledger_get_balance(&restored, 42U, &balance));
        CHECK(balance == 777U);
    }

    /* Simulate corrupted in-memory state: public Genesis APIs correctly refuse this supply. */
    bdag_ledger_init(&invalid);
    invalid.accounts[0].account_id = 1U;
    invalid.accounts[0].balance = BDAG_LEDGER_MAX_SUPPLY_BASE_UNITS + 1U;
    invalid.accounts[0].occupied = true;
    invalid.account_count = 1U;
    CHECK(!bdag_ledger_save_file(path, &invalid));
    bdag_ledger_init(&restored);
    CHECK(bdag_ledger_load_file(path, &restored));
    CHECK(restored.account_count == 1U);
    CHECK(bdag_ledger_get_balance(&restored, 42U, &balance));
    CHECK(balance == 777U);

    /* Persisted file must not grant group/other permissions. */
    {
        struct stat st;
        CHECK(stat(path, &st) == 0);
        CHECK((st.st_mode & 0777) == 0600);
    }

    /* Truncated/corrupt file load must fail without modifying caller state. */
    {
        int corrupt_fd = open(path, O_WRONLY | O_TRUNC);
        uint8_t broken[3] = { 1U, 2U, 3U };
        CHECK(corrupt_fd >= 0);
        CHECK(write(corrupt_fd, broken, sizeof(broken)) == (ssize_t)sizeof(broken));
        CHECK(close(corrupt_fd) == 0);
        bdag_ledger_init(&restored);
        CHECK(bdag_ledger_add_genesis_account(&restored, 88U, 321U, false));
        CHECK(!bdag_ledger_load_file(path, &restored));
        CHECK(restored.account_count == 1U);
        CHECK(bdag_ledger_get_balance(&restored, 88U, &balance));
        CHECK(balance == 321U);
    }

    CHECK(unlink(path) == 0);
    return 0;
}

static int test_posix_rejects_oversized_and_symlink_inputs(void)
{
    BdagLedgerState state, restored;
    uint64_t balance = 0U;
    char oversized_path[] = "/tmp/bdag-ledger-oversized-XXXXXX";
    char target_path[] = "/tmp/bdag-ledger-target-XXXXXX";
    char link_path[] = "/tmp/bdag-ledger-link-XXXXXX";
    int fd;

    bdag_ledger_init(&state);
    CHECK(bdag_ledger_add_genesis_account(&state, 5U, 500U, false));
    CHECK(bdag_ledger_seal_genesis(&state));

    fd = mkstemp(oversized_path);
    CHECK(fd >= 0);
    CHECK(ftruncate(fd, (off_t)(BDAG_LEDGER_STORAGE_HEADER_SIZE +
          (BDAG_LEDGER_MAX_ACCOUNTS * BDAG_LEDGER_STORAGE_RECORD_SIZE) + 1U)) == 0);
    CHECK(close(fd) == 0);
    bdag_ledger_init(&restored);
    CHECK(bdag_ledger_add_genesis_account(&restored, 88U, 321U, false));
    CHECK(!bdag_ledger_load_file(oversized_path, &restored));
    CHECK(restored.account_count == 1U);
    CHECK(bdag_ledger_get_balance(&restored, 88U, &balance));
    CHECK(balance == 321U);
    CHECK(unlink(oversized_path) == 0);

    fd = mkstemp(target_path);
    CHECK(fd >= 0);
    CHECK(close(fd) == 0);
    CHECK(unlink(target_path) == 0);
    CHECK(bdag_ledger_save_file(target_path, &state));

    fd = mkstemp(link_path);
    CHECK(fd >= 0);
    CHECK(close(fd) == 0);
    CHECK(unlink(link_path) == 0);
    CHECK(symlink(target_path, link_path) == 0);

    bdag_ledger_init(&restored);
    CHECK(bdag_ledger_add_genesis_account(&restored, 88U, 321U, false));
    CHECK(!bdag_ledger_load_file(link_path, &restored));
    CHECK(restored.account_count == 1U);
    CHECK(bdag_ledger_get_balance(&restored, 88U, &balance));
    CHECK(balance == 321U);

    /* Saving to a symlink path must replace the link, not its target. */
    {
        BdagLedgerState replacement_state, target_state, link_state;
        struct stat link_stat;
        bdag_ledger_init(&replacement_state);
        CHECK(bdag_ledger_add_genesis_account(&replacement_state, 6U, 600U, false));
        CHECK(bdag_ledger_seal_genesis(&replacement_state));
        CHECK(bdag_ledger_save_file(link_path, &replacement_state));
        CHECK(lstat(link_path, &link_stat) == 0);
        CHECK(S_ISREG(link_stat.st_mode));

        bdag_ledger_init(&target_state);
        CHECK(bdag_ledger_load_file(target_path, &target_state));
        CHECK(bdag_ledger_get_balance(&target_state, 5U, &balance));
        CHECK(balance == 500U);

        bdag_ledger_init(&link_state);
        CHECK(bdag_ledger_load_file(link_path, &link_state));
        CHECK(bdag_ledger_get_balance(&link_state, 6U, &balance));
        CHECK(balance == 600U);
    }

    CHECK(unlink(link_path) == 0);
    CHECK(unlink(target_path) == 0);
    return 0;
}

int main(void)
{
    CHECK(test_genesis_and_transfer() == 0);
    CHECK(test_rejected_transfers() == 0);
    CHECK(test_canonical_storage_round_trip() == 0);
    CHECK(test_storage_rejects_malformed_data() == 0);
    CHECK(test_storage_rejects_invalid_supply_and_duplicate_ids() == 0);
    CHECK(test_posix_file_persistence() == 0);
    CHECK(test_posix_rejects_oversized_and_symlink_inputs() == 0);
    (void)puts("BDAG ledger state prototype tests: PASS");
    return 0;
}
