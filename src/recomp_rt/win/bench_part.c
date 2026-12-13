#include "bench_part.h"

#include "win.h"
#include "../host.h"

#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* The bytes of a row or run from the file at at: n bytes, or false at the end of the file. */
static int read_at(int fd, int64_t at, void *buf, uint32_t n)
{
    return host_seek(fd, at, SEEK_SET) == at && host_read(fd, buf, n) == (long)n;
}

/* The decoder of zread 0x932c30 (tools/save/savfile.py decode): n bytes out of at most room stored bytes. */
static int decode(const uint8_t *in, uint32_t room, uint8_t *out, uint32_t n)
{
    uint32_t o = 0, i = 0;
    while (o < n && i < room) {
        uint8_t b = in[i++];
        if (b < 0x81) { out[o++] = b; continue; }
        if (i >= room) return 0;
        for (uint32_t k = 0; k < (uint32_t)(b - 0x80) && o < n; k++) out[o++] = in[i];
        i++;
    }
    return o == n;
}

/* The bench part of the save at host: 1 with *data (malloc, *size bytes), 0 when the save has none, -1 when
 * the part is damaged. The container: zip.cpp of the original, as season.c reads it. */
int bench_part_read(const char *host, const char *name, uint32_t max_n, uint8_t **data, uint32_t *size)
{
    int fd = host_open(host, O_RDONLY, 0);
    if (fd < 0) return 0;
    int result = 0;
    uint8_t head[12], row[BENCH_PART_ROW], *stored = NULL;
    *data = NULL;
    if (!read_at(fd, 0, head, 12)) goto done;
    uint32_t version = bench_get32(head), count = bench_get32(head + 8);
    if (version < 1 || version > 4 || count > BENCH_PART_HEADER_ROWS) goto done;
    for (uint32_t k = 0; k < count; k++) {
        if (!read_at(fd, 12 + (int64_t)k * BENCH_PART_ROW, row, BENCH_PART_ROW)) goto done;
        if (strncmp((const char *)row + BENCH_PART_ROW_NAME, name, BENCH_PART_NAME_SIZE)) continue;
        result = -1;
        uint32_t offset = bench_get32(row), n = bench_get32(row + 4);
        if (n < BENCH_PART_HEAD || n > max_n) break;
        int64_t end = host_seek(fd, 0, SEEK_END);
        if (end <= (int64_t)offset) break;
        uint64_t most = 2ull * n + 2;   /* a run code of n bytes is at most 2n bytes */
        uint32_t room = (uint64_t)(end - offset) < most ? (uint32_t)(end - offset) : (uint32_t)most;
        stored = malloc(room);
        *data = malloc(n);
        if (!stored || !*data || !read_at(fd, offset, stored, room)) break;
        if (version == 2 || version == 4) {
            if (!decode(stored, room, *data, n)) break;
        } else {
            if (room < n) break;
            memcpy(*data, stored, n);
        }
        *size = n;
        result = 1;
        break;
    }
done:
    free(stored);
    if (result != 1) {
        free(*data);
        *data = NULL;
    }
    host_close(fd);
    return result;
}
