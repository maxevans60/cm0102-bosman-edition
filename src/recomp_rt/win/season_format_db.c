/* The facts of a database folder for the format check of a created competition (season_format_db.h). */
#include "season_format_db.h"
#include "../host.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define INDEX_HEAD 8
#define INDEX_ENTRY 67
#define NATION_SIZE 290
#define COMP_SIZE 107
#define CLUB_SIZE 581
#define MAX_ROWS 1000000

enum { TABLE_CLUB = 0, TABLE_NATION = 4, TABLE_CLUB_COMP = 12, TABLE_NATION_COMP = 16 };

static uint32_t get32(const uint8_t *p) { return (uint32_t)p[0] | (uint32_t)p[1] << 8 | (uint32_t)p[2] << 16 | (uint32_t)p[3] << 24; }

/* The whole file, or NULL. */
static uint8_t *read_file(const char *path, size_t *len)
{
    FILE *f = host_fopen(path, "rb");
    if (!f) return NULL;
    uint8_t *buf = NULL;
    size_t size = 0, room = 0;
    for (;;) {
        if (size + 65536 > room) {
            room = room ? room * 2 : 1u << 20;
            if (room > (256u << 20)) { free(buf); fclose(f); return NULL; }
            uint8_t *b = realloc(buf, room);
            if (!b) { free(buf); fclose(f); return NULL; }
            buf = b;
        }
        size_t got = fread(buf + size, 1, 65536, f);
        size += got;
        if (got < 65536) break;
    }
    int bad = ferror(f);
    fclose(f);
    if (bad) { free(buf); return NULL; }
    *len = size;
    return buf ? buf : malloc(1);
}

typedef struct {
    char file[52];
    int count, offset;
} Entry;

/* The entry of a table id in index.dat, or 0 when it has none. */
static int entry_of(const uint8_t *index, size_t len, int table, Entry *e)
{
    for (size_t at = INDEX_HEAD; at + INDEX_ENTRY <= len; at += INDEX_ENTRY) {
        if ((int32_t)get32(index + at + 51) != table) continue;
        memcpy(e->file, index + at, 51);
        e->file[51] = 0;
        e->count = (int32_t)get32(index + at + 55);
        e->offset = (int32_t)get32(index + at + 59);
        return 1;
    }
    return 0;
}

/* The records of a table: its file read whole, with the first record at *rows. NULL with why. */
static uint8_t *table_rows(const char *folder, const uint8_t *index, size_t len, int table, int size,
                           const uint8_t **rows, int *count, char *why, size_t room)
{
    Entry e;
    if (!entry_of(index, len, table, &e)) {
        snprintf(why, room, "index.dat has no table %d", table);
        return NULL;
    }
    char path[1400];
    snprintf(path, sizeof path, "%s/%s", folder, e.file);
    size_t flen = 0;
    uint8_t *data = read_file(path, &flen);
    if (!data) {
        snprintf(why, room, "cannot read %s", e.file);
        return NULL;
    }
    if (e.count < 0 || e.count > MAX_ROWS || e.offset < 0 || (size_t)e.offset > flen ||
        (size_t)e.count * (size_t)size > flen - (size_t)e.offset) {
        snprintf(why, room, "%s is shorter than index.dat says", e.file);
        free(data);
        return NULL;
    }
    *rows = data + e.offset;
    *count = e.count;
    return data;
}

static void name_of(char *out, const uint8_t *p)
{
    memcpy(out, p, 51);
    out[51] = 0;
}

int season_format_db_read(const char *folder, SeasonFormatDb *db, char *why, size_t room)
{
    memset(db, 0, sizeof *db);
    char path[1400];
    snprintf(path, sizeof path, "%s/index.dat", folder);
    size_t len = 0;
    uint8_t *index = read_file(path, &len), *data = NULL;
    const uint8_t *rows;
    int count;
    if (!index || len < INDEX_HEAD) {
        snprintf(why, room, "cannot read index.dat of the database folder %s", folder);
        goto bad;
    }
    if (!(data = table_rows(folder, index, len, TABLE_NATION, NATION_SIZE, &rows, &count, why, room))) goto bad;
    if (!(db->nations = calloc((size_t)count + 1, sizeof *db->nations))) goto memory;
    for (int i = 0; i < count; i++) name_of(db->nations[i], rows + (size_t)i * NATION_SIZE + 4);
    db->nnations = count;
    free(data);
    if (!(data = table_rows(folder, index, len, TABLE_CLUB_COMP, COMP_SIZE, &rows, &count, why, room))) goto bad;
    db->club_comps = count;
    free(data);
    if (!(data = table_rows(folder, index, len, TABLE_NATION_COMP, COMP_SIZE, &rows, &count, why, room))) goto bad;
    if (!(db->records = calloc((size_t)count + 1, sizeof *db->records))) goto memory;
    for (int i = 0; i < count; i++) {
        const uint8_t *r = rows + (size_t)i * COMP_SIZE;
        db->records[i].place = db->club_comps + i;
        db->records[i].nation = (int32_t)get32(r + 0x5d);
        name_of(db->records[i].name, r + 4);
    }
    db->nrecords = count;
    free(data);
    if (!(data = table_rows(folder, index, len, TABLE_CLUB, CLUB_SIZE, &rows, &count, why, room))) goto bad;
    if (!(db->club_division = malloc(((size_t)count + 1) * sizeof *db->club_division)) ||
        !(db->club_tag = malloc(((size_t)count + 1) * sizeof *db->club_tag)) ||
        !(db->club_names = calloc((size_t)count + 1, sizeof *db->club_names)))
        goto memory;
    for (int i = 0; i < count; i++) {
        const uint8_t *r = rows + (size_t)i * CLUB_SIZE;
        db->club_division[i] = (int32_t)get32(r + 0x57);
        db->club_tag[i] = (int32_t)get32(r + 0x60);
        name_of(db->club_names[i], r + 4);
    }
    db->nclubs = count;
    free(data);
    free(index);
    return 0;
memory:
    snprintf(why, room, "no memory");
bad:
    free(data);
    free(index);
    season_format_db_free(db);
    return -1;
}

void season_format_db_free(SeasonFormatDb *db)
{
    free(db->records);
    free(db->nations);
    free(db->club_division);
    free(db->club_tag);
    free(db->club_names);
    free(db->refused);
    memset(db, 0, sizeof *db);
}

int season_format_db_refuse(SeasonFormatDb *db, const char *cp1252)
{
    if (db->nrefused == db->refused_room) {
        int more = db->refused_room ? 2 * db->refused_room : 256;
        void *p = realloc(db->refused, (size_t)more * sizeof *db->refused);
        if (!p) return 0;
        db->refused = p;
        db->refused_room = more;
    }
    snprintf(db->refused[db->nrefused++], SEASON_FORMAT_DB_NAME, "%s", cp1252);
    return 1;
}

static int fold(int c) { return c >= 'A' && c <= 'Z' ? c - 'A' + 'a' : c; }

static int same_folded(const char *a, const char *b)
{
    for (; *a && *b; a++, b++)
        if (fold((unsigned char)*a) != fold((unsigned char)*b)) return 0;
    return !*a && !*b;
}

int season_format_db_refused(const SeasonFormatDb *db, const char *cp1252)
{
    for (int i = 0; db && i < db->nrefused; i++)
        if (same_folded(db->refused[i], cp1252)) return 1;
    return 0;
}

int season_format_db_nation(const SeasonFormatDb *db, const char *cp1252)
{
    for (int i = 0; db && i < db->nnations; i++)
        if (!strcmp(db->nations[i], cp1252)) return i;
    return -1;
}

/* The code points of the bytes 0x80 to 0x9f in code page 1252; 0 for the five that it does not define. */
static const unsigned short high[32] = {
    0x20ac, 0, 0x201a, 0x0192, 0x201e, 0x2026, 0x2020, 0x2021, 0x02c6, 0x2030, 0x0160, 0x2039, 0x0152, 0, 0x017d, 0,
    0, 0x2018, 0x2019, 0x201c, 0x201d, 0x2022, 0x2013, 0x2014, 0x02dc, 0x2122, 0x0161, 0x203a, 0x0153, 0, 0x017e, 0x0178};

int season_format_cp1252(const char *utf8, char *out, size_t room)
{
    size_t n = 0;
    for (const unsigned char *p = (const unsigned char *)utf8; *p;) {
        unsigned cp, c = *p;
        int len = c < 0x80 ? 1 : c >= 0xc2 && c <= 0xdf ? 2 : c >= 0xe0 && c <= 0xef ? 3 : 0;
        if (!len) return 0;                     /* not UTF-8, or a 4-byte character (not in the code page) */
        cp = len == 1 ? c : c & (len == 2 ? 0x1f : 0x0f);
        for (int i = 1; i < len; i++) {
            if ((p[i] & 0xc0) != 0x80) return 0;
            cp = cp << 6 | (p[i] & 0x3f);
        }
        if ((len == 2 && cp < 0x80) || (len == 3 && cp < 0x800) || (cp >= 0xd800 && cp <= 0xdfff)) return 0;
        int b = -1;
        if (cp < 0x80 || (cp >= 0xa0 && cp <= 0xff)) b = (int)cp;
        for (int i = 0; b < 0 && i < 32; i++)
            if (high[i] && high[i] == cp) b = 0x80 + i;
        if (b < 0 || n + 1 >= room) return 0;
        out[n++] = (char)b;
        p += len;
    }
    if (!room) return 0;
    out[n] = 0;
    return 1;
}
