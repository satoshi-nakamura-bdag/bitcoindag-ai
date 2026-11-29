#define _POSIX_C_SOURCE 200809L

#include "bdag_utxo_storage.h"

#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <unistd.h>

static bool write_all(int fd, const uint8_t *data, size_t length)
{
    size_t offset = 0U;

    while (offset < length) {
        ssize_t n = write(fd, data + offset, length - offset);

        if (n < 0) {
            if (errno == EINTR) {
                continue;
            }
            return false;
        }

        if (n == 0) {
            return false;
        }

        offset += (size_t)n;
    }

    return true;
}

static bool read_all(int fd, uint8_t *data, size_t length)
{
    size_t offset = 0U;

    while (offset < length) {
        ssize_t n = read(fd, data + offset, length - offset);

        if (n < 0) {
            if (errno == EINTR) {
                continue;
            }
            return false;
        }

        if (n == 0) {
            return false;
        }

        offset += (size_t)n;
    }

    return true;
}

static char *directory_name(const char *path)
{
    const char *slash = strrchr(path, '/');
    size_t length;
    char *directory;

    if (slash == NULL) {
        return strdup(".");
    }

    if (slash == path) {
        return strdup("/");
    }

    length = (size_t)(slash - path);
    directory = (char *)malloc(length + 1U);

    if (directory == NULL) {
        return NULL;
    }

    memcpy(directory, path, length);
    directory[length] = '\0';

    return directory;
}

bool bdag_utxo_storage_save_file(
    const char *path,
    const BdagUtxoSet *set)
{
    size_t encoded_size = 0U;
    size_t written = 0U;
    size_t path_length;
    uint8_t *encoded = NULL;
    char *temporary = NULL;
    char *directory = NULL;
    int fd = -1;
    int directory_fd = -1;
    bool renamed = false;
    bool ok = false;

    if (path == NULL || path[0] == '\0' || set == NULL ||
        !bdag_utxo_storage_encoded_size(set, &encoded_size) ||
        encoded_size > BDAG_UTXO_STORAGE_MAX_FILE_SIZE) {
        return false;
    }

    encoded = (uint8_t *)malloc(encoded_size);

    if (encoded == NULL) {
        goto cleanup;
    }

    if (!bdag_utxo_storage_encode(
            set, encoded, encoded_size, &written) ||
        written != encoded_size) {
        goto cleanup;
    }

    path_length = strlen(path);

    if (path_length > SIZE_MAX - sizeof(".tmp.XXXXXX")) {
        goto cleanup;
    }

    temporary = (char *)malloc(
        path_length + sizeof(".tmp.XXXXXX"));

    if (temporary == NULL) {
        goto cleanup;
    }

    (void)snprintf(
        temporary,
        path_length + sizeof(".tmp.XXXXXX"),
        "%s.tmp.XXXXXX",
        path);

    fd = mkstemp(temporary);

    if (fd < 0) {
        goto cleanup;
    }

    if (fchmod(fd, S_IRUSR | S_IWUSR) != 0 ||
        !write_all(fd, encoded, encoded_size) ||
        fsync(fd) != 0) {
        goto cleanup;
    }

    if (close(fd) != 0) {
        fd = -1;
        goto cleanup;
    }

    fd = -1;

    directory = directory_name(path);

    if (directory == NULL) {
        goto cleanup;
    }

    directory_fd = open(directory, O_RDONLY);

    if (directory_fd < 0) {
        goto cleanup;
    }

    if (rename(temporary, path) != 0) {
        goto cleanup;
    }

    renamed = true;

    if (fsync(directory_fd) != 0) {
        goto cleanup;
    }

    ok = true;

cleanup:
    if (fd >= 0) {
        (void)close(fd);
    }

    if (directory_fd >= 0) {
        (void)close(directory_fd);
    }

    if (!renamed && temporary != NULL) {
        (void)unlink(temporary);
    }

    free(directory);
    free(temporary);
    free(encoded);

    return ok;
}

bool bdag_utxo_storage_load_file(
    const char *path,
    BdagUtxoSet *set_out)
{
    struct stat st;
    uint8_t *encoded = NULL;
    int fd = -1;
    bool ok = false;

    if (path == NULL || path[0] == '\0' || set_out == NULL) {
        return false;
    }

#ifdef O_NOFOLLOW
    fd = open(path, O_RDONLY | O_NOFOLLOW);
#else
    fd = open(path, O_RDONLY);
#endif

    if (fd < 0) {
        goto cleanup;
    }

    if (fstat(fd, &st) != 0 ||
        !S_ISREG(st.st_mode) ||
        st.st_size < 0 ||
        (uintmax_t)st.st_size >
            (uintmax_t)BDAG_UTXO_STORAGE_MAX_FILE_SIZE ||
        (uintmax_t)st.st_size <
            (uintmax_t)BDAG_UTXO_STORAGE_HEADER_SIZE) {
        goto cleanup;
    }

    encoded = (uint8_t *)malloc((size_t)st.st_size);

    if (encoded == NULL) {
        goto cleanup;
    }

    if (!read_all(fd, encoded, (size_t)st.st_size)) {
        goto cleanup;
    }

    {
        uint8_t extra;
        ssize_t n;

        do {
            n = read(fd, &extra, 1U);
        } while (n < 0 && errno == EINTR);

        if (n != 0) {
            goto cleanup;
        }
    }

    if (!bdag_utxo_storage_decode(
            encoded, (size_t)st.st_size, set_out)) {
        goto cleanup;
    }

    ok = true;

cleanup:
    if (fd >= 0) {
        (void)close(fd);
    }

    free(encoded);

    return ok;
}
