#include "ledger_state.h"

#include <stdio.h>
#include <stdint.h>
#include <string.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <sys/wait.h>

#include <errno.h>
typedef enum { FAIL_NONE, FAIL_WRITE, FAIL_FILE_FSYNC, FAIL_RENAME, FAIL_DIR_FSYNC } FailureMode;
static FailureMode failure_mode = FAIL_NONE;
static unsigned int fsync_call_count = 0U;
extern ssize_t __real_write(int fd, const void *buffer, size_t count);
extern int __real_fsync(int fd);
extern int __real_rename(const char *old_path, const char *new_path);
ssize_t __wrap_write(int fd, const void *buffer, size_t count)
{
    if (failure_mode == FAIL_WRITE) { errno = EIO; return -1; }
    return __real_write(fd, buffer, count);
}
int __wrap_fsync(int fd)
{
    ++fsync_call_count;
    if ((failure_mode == FAIL_FILE_FSYNC && fsync_call_count == 1U) ||
        (failure_mode == FAIL_DIR_FSYNC && fsync_call_count == 2U)) {
        errno = EIO;
        return -1;
    }
    return __real_fsync(fd);
}
int __wrap_rename(const char *old_path, const char *new_path)
{
    if (failure_mode == FAIL_RENAME) { errno = EIO; return -1; }
    return __real_rename(old_path, new_path);
}
static void arm_failure(FailureMode mode)
{
    failure_mode = mode;
    fsync_call_count = 0U;
}
static void clear_failure(void)
{
    failure_mode = FAIL_NONE;
    fsync_call_count = 0U;
}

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

static int test_storage_rejects_every_truncated_prefix(void)
{
    BdagLedgerState source, destination;
    uint8_t bytes[BDAG_LEDGER_STORAGE_HEADER_SIZE +
                  (BDAG_LEDGER_MAX_ACCOUNTS * BDAG_LEDGER_STORAGE_RECORD_SIZE)];
    size_t written = 0U, length;
    uint64_t balance = 0U;

    bdag_ledger_init(&source);
    CHECK(bdag_ledger_add_genesis_account(&source, 10U, 100U, false));
    CHECK(bdag_ledger_add_genesis_account(&source, 20U, 200U, true));
    CHECK(bdag_ledger_seal_genesis(&source));
    CHECK(bdag_ledger_encode(&source, bytes, sizeof(bytes), &written));

    for (length = 0U; length < written; ++length) {
        bdag_ledger_init(&destination);
        CHECK(bdag_ledger_add_genesis_account(&destination, 77U, 55U, false));
        CHECK(!bdag_ledger_decode(bytes, length, &destination));
        CHECK(destination.account_count == 1U);
        CHECK(destination.accounts[0].account_id == 77U);
        CHECK(bdag_ledger_get_balance(&destination, 77U, &balance));
        CHECK(balance == 55U);
    }

    bdag_ledger_init(&destination);
    CHECK(bdag_ledger_add_genesis_account(&destination, 77U, 55U, false));
    CHECK(!bdag_ledger_decode(bytes, written + 1U, &destination));
    CHECK(destination.account_count == 1U);
    CHECK(destination.accounts[0].account_id == 77U);
    return 0;
}

static int test_posix_file_persistence(void)
{
    BdagLedgerState original, restored, invalid;
    uint64_t balance = 0U;
    char path[4096];
    const char *tmpdir = getenv("TMPDIR");
    int path_length;
    int fd;

    if (tmpdir == NULL || tmpdir[0] == '\0') {
        tmpdir = "/tmp";
    }

    path_length = snprintf(path, sizeof(path),
                           "%s/bdag-ledger-test-XXXXXX", tmpdir);
    CHECK(path_length > 0);
    CHECK((size_t)path_length < sizeof(path));

    fd = mkstemp(path);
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
    char oversized_path[4096];
    char target_path[4096];
    char link_path[4096];
    const char *tmpdir = getenv("TMPDIR");
    int path_length;
    int fd;

    if (tmpdir == NULL || tmpdir[0] == '\0') {
        tmpdir = "/tmp";
    }

    path_length = snprintf(oversized_path, sizeof(oversized_path),
                           "%s/bdag-ledger-oversized-XXXXXX", tmpdir);
    CHECK(path_length > 0 && (size_t)path_length < sizeof(oversized_path));

    path_length = snprintf(target_path, sizeof(target_path),
                           "%s/bdag-ledger-target-XXXXXX", tmpdir);
    CHECK(path_length > 0 && (size_t)path_length < sizeof(target_path));

    path_length = snprintf(link_path, sizeof(link_path),
                           "%s/bdag-ledger-link-XXXXXX", tmpdir);
    CHECK(path_length > 0 && (size_t)path_length < sizeof(link_path));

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


static int test_posix_save_failure_injection(void)
{
    BdagLedgerState baseline, replacement, restored;
    uint64_t balance = 0U;
    char path[4096];
    const char *tmpdir = getenv("TMPDIR");
    int path_length;
    int fd;

    if (tmpdir == NULL || tmpdir[0] == '\0') {
        tmpdir = "/tmp";
    }

    path_length = snprintf(path, sizeof(path),
                           "%s/bdag-ledger-failure-XXXXXX", tmpdir);
    CHECK(path_length > 0 && (size_t)path_length < sizeof(path));

    fd = mkstemp(path);
    CHECK(fd >= 0);
    CHECK(close(fd) == 0);
    CHECK(unlink(path) == 0);
    bdag_ledger_init(&baseline);
    CHECK(bdag_ledger_add_genesis_account(&baseline, 1U, 111U, false));
    CHECK(bdag_ledger_seal_genesis(&baseline));
    CHECK(bdag_ledger_save_file(path, &baseline));
    bdag_ledger_init(&replacement);
    CHECK(bdag_ledger_add_genesis_account(&replacement, 1U, 222U, false));
    CHECK(bdag_ledger_seal_genesis(&replacement));

    arm_failure(FAIL_WRITE);
    CHECK(!bdag_ledger_save_file(path, &replacement));
    clear_failure();
    bdag_ledger_init(&restored);
    CHECK(bdag_ledger_load_file(path, &restored));
    CHECK(bdag_ledger_get_balance(&restored, 1U, &balance));
    CHECK(balance == 111U);

    arm_failure(FAIL_FILE_FSYNC);
    CHECK(!bdag_ledger_save_file(path, &replacement));
    clear_failure();
    bdag_ledger_init(&restored);
    CHECK(bdag_ledger_load_file(path, &restored));
    CHECK(bdag_ledger_get_balance(&restored, 1U, &balance));
    CHECK(balance == 111U);

    arm_failure(FAIL_RENAME);
    CHECK(!bdag_ledger_save_file(path, &replacement));
    clear_failure();
    bdag_ledger_init(&restored);
    CHECK(bdag_ledger_load_file(path, &restored));
    CHECK(bdag_ledger_get_balance(&restored, 1U, &balance));
    CHECK(balance == 111U);

    /* Rename succeeded but directory fsync failed: replacement is visible, durability uncertain. */
    arm_failure(FAIL_DIR_FSYNC);
    CHECK(!bdag_ledger_save_file(path, &replacement));
    clear_failure();
    bdag_ledger_init(&restored);
    CHECK(bdag_ledger_load_file(path, &restored));
    CHECK(bdag_ledger_get_balance(&restored, 1U, &balance));
    CHECK(balance == 222U);
    CHECK(unlink(path) == 0);
    return 0;
}


static int restart_child_write(const char *path)
{
    BdagLedgerState state;
    bdag_ledger_init(&state);
    if (!bdag_ledger_add_genesis_account(&state, 101U, 123456789U, true) ||
        !bdag_ledger_add_genesis_account(&state, 202U, 987654321U, false) ||
        !bdag_ledger_seal_genesis(&state) ||
        !bdag_ledger_save_file(path, &state)) return 1;
    return 0;
}

static int restart_child_read(const char *path)
{
    BdagLedgerState restored;
    uint8_t encoded[BDAG_LEDGER_STORAGE_HEADER_SIZE +
                    (BDAG_LEDGER_MAX_ACCOUNTS * BDAG_LEDGER_STORAGE_RECORD_SIZE)];
    uint8_t disk[BDAG_LEDGER_STORAGE_HEADER_SIZE +
                 (BDAG_LEDGER_MAX_ACCOUNTS * BDAG_LEDGER_STORAGE_RECORD_SIZE)];
    size_t written = 0U;
    uint64_t balance = 0U;
    ssize_t n;
    int fd;

    bdag_ledger_init(&restored);
    if (!bdag_ledger_load_file(path, &restored) ||
        restored.account_count != 2U || !restored.genesis_sealed ||
        !bdag_ledger_get_balance(&restored, 101U, &balance) ||
        balance != 123456789U ||
        !bdag_ledger_get_balance(&restored, 202U, &balance) ||
        balance != 987654321U ||
        !bdag_ledger_encode(&restored, encoded, sizeof(encoded), &written)) return 1;

    fd = open(path, O_RDONLY);
    if (fd < 0) return 1;
    n = read(fd, disk, sizeof(disk));
    if (n < 0 || (size_t)n != written) {
        (void)close(fd);
        return 1;
    }
    {
        uint8_t extra;
        ssize_t extra_n = read(fd, &extra, 1U);
        if (extra_n != 0) {
            (void)close(fd);
            return 1;
        }
    }
    if (close(fd) != 0 || memcmp(encoded, disk, written) != 0) return 1;
    return 0;
}

static int run_restart_child(const char *executable, const char *mode,
                             const char *path)
{
    pid_t child = fork();
    int status;
    if (child < 0) return 1;
    if (child == 0) {
        execl(executable, executable, mode, path, (char *)NULL);
        _exit(127);
    }
    if (waitpid(child, &status, 0) != child) return 1;
    return !WIFEXITED(status) || WEXITSTATUS(status) != 0;
}

static int test_posix_process_restart(const char *executable)
{
    char path[4096];
    const char *tmpdir = getenv("TMPDIR");
    int path_length;
    int fd;
    int result = 1;

    if (tmpdir == NULL || tmpdir[0] == '\0') {
        tmpdir = "/tmp";
    }

    path_length = snprintf(path, sizeof(path),
                           "%s/bdag-ledger-restart-XXXXXX", tmpdir);
    if (path_length <= 0 || (size_t)path_length >= sizeof(path)) {
        return 1;
    }

    fd = mkstemp(path);
    if (fd < 0) return 1;
    if (close(fd) != 0 || unlink(path) != 0) {
        (void)unlink(path);
        return 1;
    }

    /* One fresh process writes the ledger; another independently reloads it. */
    if (run_restart_child(executable, "--restart-write", path) == 0 &&
        run_restart_child(executable, "--restart-read", path) == 0) {
        result = 0;
    }
    (void)unlink(path);
    return result;
}

int main(int argc, char **argv)
{
    if (argc == 3 && strcmp(argv[1], "--restart-write") == 0)
        return restart_child_write(argv[2]);
    if (argc == 3 && strcmp(argv[1], "--restart-read") == 0)
        return restart_child_read(argv[2]);
    CHECK(test_genesis_and_transfer() == 0);
    CHECK(test_rejected_transfers() == 0);
    CHECK(test_canonical_storage_round_trip() == 0);
    CHECK(test_storage_rejects_malformed_data() == 0);
    CHECK(test_storage_rejects_every_truncated_prefix() == 0);
    CHECK(test_storage_rejects_invalid_supply_and_duplicate_ids() == 0);
    CHECK(test_posix_file_persistence() == 0);
    CHECK(test_posix_rejects_oversized_and_symlink_inputs() == 0);
    CHECK(test_posix_save_failure_injection() == 0);
    CHECK(test_posix_process_restart(argv[0]) == 0);
    (void)puts("BDAG ledger state prototype tests: PASS");
    return 0;
}
