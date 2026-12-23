/* See file_tools.h. */
#include "file_tools.h"
#include "dbfolders.h"
#include "host.h"
#include "save_order.h"

#include <ctype.h>
#include <fcntl.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#define READ_MOST (512u << 20)

char *file_read_all(const char *path, size_t *n)
{
    HostStat st;
    if (host_stat(path, &st) || st.is_dir || st.size > READ_MOST) return NULL;
    FILE *f = host_fopen(path, "rb");
    if (!f) return NULL;
    char *b = malloc((size_t)st.size + 1);
    size_t got = b ? fread(b, 1, (size_t)st.size, f) : 0;
    fclose(f);
    if (!b || got != st.size) { free(b); return NULL; }
    b[got] = 0;
    *n = got;
    return b;
}

/* ---- zip ---- */

typedef struct { char name[128]; uint32_t crc, packed, size, offset; uint16_t method; } Entry;
struct Zip { FILE *f; Entry e[16]; int n, bad; uint32_t offset; uint16_t time, date; };

static uint32_t crc32_of(const uint8_t *p, size_t n)
{
    uint32_t table[256], c = 0xffffffffu;
    for (uint32_t i = 0; i < 256; i++) {
        uint32_t v = i;
        for (int k = 0; k < 8; k++) v = v & 1 ? 0xedb88320u ^ (v >> 1) : v >> 1;
        table[i] = v;
    }
    for (size_t i = 0; i < n; i++) c = table[(c ^ p[i]) & 0xff] ^ (c >> 8);
    return c ^ 0xffffffffu;
}

typedef struct { uint8_t *out; size_t len; uint32_t bits; int count; } Bits;

static void put(Bits *b, uint32_t v, int n)
{
    b->bits |= v << b->count;
    b->count += n;
    while (b->count >= 8) { b->out[b->len++] = (uint8_t)b->bits; b->bits >>= 8; b->count -= 8; }
}

/* A Huffman code goes in from its highest bit. */
static void put_code(Bits *b, uint32_t code, int n)
{
    uint32_t r = 0;
    for (int i = 0; i < n; i++) r |= ((code >> i) & 1u) << (n - 1 - i);
    put(b, r, n);
}

/* The fixed literal/length code of RFC 1951, 3.2.6. */
static void symbol(Bits *b, int s)
{
    if (s < 144) put_code(b, 0x30u + (uint32_t)s, 8);
    else if (s < 256) put_code(b, 0x190u + (uint32_t)(s - 144), 9);
    else if (s < 280) put_code(b, (uint32_t)(s - 256), 7);
    else put_code(b, 0xc0u + (uint32_t)(s - 280), 8);
}

static const uint16_t len_base[29] = {3, 4, 5, 6, 7, 8, 9, 10, 11, 13, 15, 17, 19, 23, 27, 31, 35, 43, 51, 59,
                                      67, 83, 99, 115, 131, 163, 195, 227, 258};
static const uint8_t len_bits[29] = {0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 1, 1, 2, 2, 2, 2, 3, 3, 3, 3,
                                     4, 4, 4, 4, 5, 5, 5, 5, 0};
static const uint16_t dist_base[30] = {1, 2, 3, 4, 5, 7, 9, 13, 17, 25, 33, 49, 65, 97, 129, 193, 257, 385,
                                       513, 769, 1025, 1537, 2049, 3073, 4097, 6145, 8193, 12289, 16385, 24577};
static const uint8_t dist_bits[30] = {0, 0, 0, 0, 1, 1, 2, 2, 3, 3, 4, 4, 5, 5, 6, 6, 7, 7, 8, 8,
                                      9, 9, 10, 10, 11, 11, 12, 12, 13, 13};

#define HASH 32768
#define CHAIN 32

/* One final block with the fixed codes. out has room for n + n / 8 + 16 bytes. */
static size_t deflate_fixed(const uint8_t *in, size_t n, uint8_t *out)
{
    static int32_t head[HASH], prev[HASH];
    memset(head, 0xff, sizeof head);
    Bits b = {out, 0, 0, 0};
    put(&b, 3, 3);                      /* last block, fixed codes */
    size_t i = 0;
    while (i < n) {
        size_t best = 0, dist = 0;
        if (i + 3 <= n) {
            uint32_t h = ((uint32_t)in[i] << 10 ^ (uint32_t)in[i + 1] << 5 ^ in[i + 2]) % HASH;
            int32_t j = head[h];
            size_t most = n - i < 258 ? n - i : 258;
            for (int k = 0; k < CHAIN && j >= 0 && i - (size_t)j <= HASH - 1; k++) {
                size_t l = 0;
                while (l < most && in[(size_t)j + l] == in[i + l]) l++;
                if (l > best) { best = l; dist = i - (size_t)j; }
                int32_t next = prev[j % HASH];
                if (next >= j) break;
                j = next;
            }
            prev[i % HASH] = head[h];
            head[h] = (int32_t)i;
        }
        if (best < 3) { symbol(&b, in[i++]); continue; }
        int c = 28;
        while (len_base[c] > best) c--;
        symbol(&b, 257 + c);
        put(&b, (uint32_t)(best - len_base[c]), len_bits[c]);
        int d = 29;
        while (dist_base[d] > dist) d--;
        put_code(&b, (uint32_t)d, 5);
        put(&b, (uint32_t)(dist - dist_base[d]), dist_bits[d]);
        for (size_t k = i + 1; k < i + best && k + 3 <= n; k++) {
            uint32_t h = ((uint32_t)in[k] << 10 ^ (uint32_t)in[k + 1] << 5 ^ in[k + 2]) % HASH;
            prev[k % HASH] = head[h];
            head[h] = (int32_t)k;
        }
        i += best;
    }
    symbol(&b, 256);
    put(&b, 0, 7);                      /* the last bits of the last byte */
    return b.len;
}

static void w16(Zip *z, uint32_t v) { if (fputc(v & 0xff, z->f) < 0 || fputc(v >> 8 & 0xff, z->f) < 0) z->bad = 1; z->offset += 2; }
static void w32(Zip *z, uint32_t v) { w16(z, v & 0xffff); w16(z, v >> 16); }
static void wn(Zip *z, const void *p, size_t n) { if (n && fwrite(p, 1, n, z->f) != n) z->bad = 1; z->offset += (uint32_t)n; }

Zip *zip_create(const char *path)
{
    Zip *z = calloc(1, sizeof *z);
    if (!z || !(z->f = host_fopen(path, "wb"))) { free(z); return NULL; }
    struct tm tm;
    host_localtime(time(NULL), &tm);
    z->time = (uint16_t)(tm.tm_hour << 11 | tm.tm_min << 5 | tm.tm_sec / 2);
    z->date = (uint16_t)((tm.tm_year - 80) << 9 | (tm.tm_mon + 1) << 5 | tm.tm_mday);
    return z;
}

/* The fields that the local header and the directory share. Flag 0x800: the name is UTF-8. */
static void common(Zip *z, const Entry *e)
{
    w16(z, 20); w16(z, 0x800); w16(z, e->method); w16(z, z->time); w16(z, z->date);
    w32(z, e->crc); w32(z, e->packed); w32(z, e->size);
    w16(z, (uint32_t)strlen(e->name)); w16(z, 0);
}

int zip_add(Zip *z, const char *name, const void *data, size_t n)
{
    if (z->n >= (int)(sizeof z->e / sizeof z->e[0]) || n > READ_MOST) return 0;
    Entry *e = &z->e[z->n];
    uint8_t *packed = malloc(n + n / 8 + 16);
    if (!packed) return 0;
    size_t len = deflate_fixed(data, n, packed);
    snprintf(e->name, sizeof e->name, "%s", name);
    e->method = len < n ? 8 : 0;
    e->packed = (uint32_t)(len < n ? len : n);
    e->size = (uint32_t)n;
    e->crc = crc32_of(data, n);
    e->offset = z->offset;
    z->n++;
    w32(z, 0x04034b50u);
    common(z, e);
    wn(z, e->name, strlen(e->name));
    wn(z, e->method ? packed : data, e->packed);
    free(packed);
    return !z->bad;
}

int zip_close(Zip *z)
{
    uint32_t start = z->offset;
    for (int i = 0; i < z->n; i++) {
        const Entry *e = &z->e[i];
        w32(z, 0x02014b50u);
        w16(z, 20);
        common(z, e);
        w16(z, 0); w16(z, 0); w16(z, 0); w32(z, 0); w32(z, e->offset);
        wn(z, e->name, strlen(e->name));
    }
    uint32_t size = z->offset - start;
    w32(z, 0x06054b50u);
    w16(z, 0); w16(z, 0); w16(z, (uint32_t)z->n); w16(z, (uint32_t)z->n);
    w32(z, size); w32(z, start); w16(z, 0);
    int ok = !fclose(z->f) && !z->bad;
    free(z);
    return ok;
}

/* ---- text ---- */

static int same_fold(const char *a, const char *b, size_t n)
{
    for (size_t i = 0; i < n; i++)
        if (tolower((unsigned char)a[i]) != tolower((unsigned char)b[i])) return 0;
    return 1;
}

/* The last part of the home folder: its start and length (0 when there is none). */
static size_t home_name(const char *home, const char **name)
{
    const char *end = home ? home + strlen(home) : NULL;
    while (end && end > home && (end[-1] == '/' || end[-1] == '\\')) end--;
    *name = end;
    while (*name && *name > home && (*name)[-1] != '/' && (*name)[-1] != '\\') (*name)--;
    return *name ? (size_t)(end - *name) : 0;
}

void bytes_scrub(char *b, size_t n, const char *home)
{
    const char *name;
    size_t nl = home_name(home, &name);
    if (!nl) return;
    for (size_t i = 1; i + nl < n; i++)
        if ((b[i - 1] == '/' || b[i - 1] == '\\') && (b[i + nl] == '/' || b[i + nl] == '\\' || !b[i + nl]) &&
            same_fold(b + i, name, nl)) {
            memset(b + i, 'x', nl);
            i += nl;
        }
}

char *text_scrub(const char *text, const char *home)
{
    const char *name;
    size_t nl = home_name(home, &name), n = strlen(text);
    char *out = malloc(n * 6 + 1);
    if (!out) return NULL;
    size_t k = 0;
    for (size_t i = 0; i < n;) {
        /* The key as options.c read_line takes it: any case, after spaces. */
        if (i == 0 || text[i - 1] == '\n') {
            size_t at = i;
            while (text[at] == ' ' || text[at] == '\t') at++;
            const char *eq = text + at + 13;
            if (n - at >= 13 && same_fold(text + at, "game_password", 13) && !isalnum((unsigned char)*eq) && *eq != '_') {
                while (*eq == ' ' || *eq == '\t') eq++;
                if (*eq == '=') {
                    k += (size_t)sprintf(out + k, "game_password =");
                    i += strcspn(text + i, "\r\n");
                    continue;
                }
            }
        }
        if (nl && i && (text[i - 1] == '/' || text[i - 1] == '\\') && n - i >= nl && same_fold(text + i, name, nl) &&
            !isalnum((unsigned char)text[i + nl]) && text[i + nl] != '_') {
            memcpy(out + k, "<user>", 6);
            k += 6;
            i += nl;
            continue;
        }
        out[k++] = text[i++];
    }
    out[k] = 0;
    return out;
}

/* ---- import ---- */

#define DEPTH 4
#define ENTRIES 20000       /* a player who picks a whole drive or home folder waits seconds, not hours */

static int has_ending(const char *name, const char *ending)
{
    size_t n = strlen(name), e = strlen(ending);
    return n > e && same_fold(name + n - e, ending, e);
}

static int is_name(const char *a, const char *b) { return strlen(a) == strlen(b) && same_fold(a, b, strlen(a)); }

static const char *base_of(const char *path)
{
    const char *s = strrchr(path, '/'), *b = strrchr(path, '\\');
    if (b > s) s = b;
    return s ? s + 1 : path;
}

/* 1 for a saved game of CM 01/02: a .sav of another game is left out (the header test of the load list). */
static int game_save(const char *path)
{
    unsigned char h[12];
    FILE *f = host_fopen(path, "rb");
    size_t got = f ? fread(h, 1, sizeof h, f) : 0;
    if (f) fclose(f);
    return save_header_ok(h, got);
}

static int same_bytes(const char *a, const char *b)
{
    HostStat sa, sb;
    if (host_stat(a, &sa) || host_stat(b, &sb) || sa.is_dir || sb.is_dir || sa.size != sb.size) return 0;
    FILE *x = host_fopen(a, "rb"), *y = host_fopen(b, "rb");
    int same = x && y;
    char p[65536], q[65536];
    while (same) {
        size_t i = fread(p, 1, sizeof p, x), j = fread(q, 1, sizeof q, y);
        if (i != j || memcmp(p, q, i)) same = 0;
        if (!i) break;
    }
    if (x) fclose(x);
    if (y) fclose(y);
    return same;
}

/* Writes a new file through a .part file, so that a copy that stops leaves no broken save. */
static int copy_to(const char *from, const char *to)
{
    char part[2200];
    snprintf(part, sizeof part, "%s.part", to);
    FILE *in = host_fopen(from, "rb"), *out = in ? host_fopen(part, "wb") : NULL;
    int ok = in && out;
    char buf[65536];
    size_t r;
    while (ok && (r = fread(buf, 1, sizeof buf, in)) > 0)
        if (fwrite(buf, 1, r, out) != r) ok = 0;
    if (in && ferror(in)) ok = 0;
    if (in) fclose(in);
    if (out && fclose(out)) ok = 0;
    if (ok && host_rename_new(part, to)) ok = 0;
    if (!ok && out) host_unlink(part);
    return ok;
}

static void make_dirs(const char *path)
{
    char p[2200];
    snprintf(p, sizeof p, "%s", path);
    for (char *c = p + 1; *c; c++)
        if (*c == '/') { *c = 0; host_mkdir(p); *c = '/'; }
    host_mkdir(p);
}

/* The name number i: "name.sav", "name (2).sav". */
static void numbered(char *out, size_t room, const char *dir, const char *name, int i, int folder)
{
    const char *dot = folder ? NULL : strrchr(name, '.');
    int stem = dot ? (int)(dot - name) : (int)strlen(name);
    if (i == 1) snprintf(out, room, "%s/%s", dir, name);
    else snprintf(out, room, "%s/%.*s (%d)%s", dir, stem, name, i, dot ? dot : "");
}

int file_copy_new(const char *from, const char *dir, const char *name)
{
    make_dirs(dir);
    for (int i = 1; i < 10; i++) {
        char to[2200];
        HostStat st;
        numbered(to, sizeof to, dir, name, i, 0);
        if (host_stat(to, &st)) return !copy_to(from, to) ? -1 : i == 1 ? 1 : 2;
        if (same_bytes(from, to)) return 0;
    }
    return -1;
}

typedef struct {
    const char *save_dir, *tactics_dir, *own_data;
    char databases[1200];
    void (*pump)(void);
    Import *out;
    int entries;
} Walk;

static void named(Walk *w, const char *what)
{
    size_t n = strlen(w->out->names);
    int lines = 0;
    for (const char *c = w->out->names; *c; c++) lines += *c == '\n';
    if (lines < 8 && n + strlen(what) + 2 < sizeof w->out->names)
        snprintf(w->out->names + n, sizeof w->out->names - n, "%s\n", what);
}

static void take_file(Walk *w, const char *path, const char *name, const char *dir, int *count)
{
    int r = file_copy_new(path, dir, name);
    if (r < 0) w->out->failed++;
    else if (!r) w->out->there++;
    else {
        ++*count;
        w->out->renamed += r == 2;
        named(w, name);
    }
    if (w->pump) w->pump();
}

/* A file of a database: every file but the pictures (the game reads pictures from its own Data, Q205). A Data
 * folder of a game gives only its database and configuration files. */
static int database_file(const char *name, int of_data)
{
    if (of_data) return has_ending(name, ".dat") || has_ending(name, ".cfg");
    return !has_ending(name, ".rgn") && !has_ending(name, ".sav") && !has_ending(name, ".tct");
}

/* 1 when every database file of the folder dir has the same bytes in other. of_data: a file that other does not
 * have does not count, as a game's Data folder can hold more than the 20 database files. */
static int same_database(const char *dir, const char *other, int of_data)
{
    HostDir *d = host_opendir(dir);
    if (!d) return 0;
    const char *name;
    int same = 1;
    while (same && (name = host_readdir(d))) {
        char a[2200], b[2200];
        HostStat st;
        snprintf(a, sizeof a, "%s/%s", dir, name);
        if (!has_ending(name, ".dat") || host_stat(a, &st) || st.is_dir) continue;
        snprintf(b, sizeof b, "%s/%s", other, name);
        if (of_data && host_stat(b, &st)) continue;
        same = same_bytes(a, b);
    }
    host_closedir(d);
    return same;
}

/* Removes a .part folder of an import: the copy writes files only. */
static void remove_part(const char *part)
{
    HostDir *d = host_opendir(part);
    if (!d) return;
    const char *file;
    while ((file = host_readdir(d))) {
        char p[2200];
        HostStat st;
        snprintf(p, sizeof p, "%s/%s", part, file);
        if (!host_stat(p, &st) && !st.is_dir) host_unlink(p);
    }
    host_closedir(d);
    host_rmdir(part);
}

static void take_database(Walk *w, const char *dir, const char *parent_name)
{
    int of_data = is_name(base_of(dir), "Data");
    if (of_data && w->own_data && same_database(dir, w->own_data, 1)) return;   /* the plain game */
    const char *name = of_data ? parent_name : base_of(dir);
    /* "C:" is the folder above a Data folder at a Windows drive root. */
    if (!*name || name[0] == '.' || (strlen(name) == 2 && name[1] == ':')) name = "Old game";
    /* Databases/<name>.part is the folder of a copy that is not complete, so no database takes that ending. */
    char plain[300];
    if (has_ending(name, ".part") && strlen(name) > 5) {
        snprintf(plain, sizeof plain, "%.*s", (int)strlen(name) - 5, name);
        name = plain;
    }
    make_dirs(w->databases);
    char to[1600];
    HostStat st;
    int i = 1;
    char part[1700];
    for (; i < 10; i++) {
        numbered(to, sizeof to, w->databases, name, i, 1);
        snprintf(part, sizeof part, "%s.part", to);
        char inner[1600];
        int taken = !host_stat(to, &st);
        const char *held = taken ? to : part;
        /* A .part folder that holds a whole database is listed on Setup Game: it stays, as any database. */
        if (dbfolders_find(held, inner, sizeof inner)) {
            if (same_database(dir, inner, of_data)) {
                w->out->there++;
                return;
            }
        } else if (!taken) {
            break;
        }
    }
    /* Into a .part folder first: a copy that stops must not look like a database. */
    if (i < 10) remove_part(part);      /* left by an earlier try */
    host_mkdir(part);
    HostDir *d = i < 10 ? host_opendir(dir) : NULL;
    int ok = d != NULL;
    const char *file;
    while (ok && (file = host_readdir(d))) {
        char a[2200], b[2200];
        snprintf(a, sizeof a, "%s/%s", dir, file);
        if (!database_file(file, of_data) || host_stat(a, &st) || st.is_dir) continue;
        snprintf(b, sizeof b, "%s/%s", part, file);
        ok = copy_to(a, b);
        if (w->pump) w->pump();
    }
    if (d) host_closedir(d);
    if (ok && !host_rename(part, to)) {
        char line[300];
        snprintf(line, sizeof line, "Databases/%s", base_of(to));
        w->out->databases++;
        w->out->renamed += i > 1;
        named(w, line);
    } else {
        w->out->failed++;
        if (i < 10) remove_part(part);
    }
}

static void walk(Walk *w, const char *dir, const char *parent_name, int depth)
{
    char real[2200];
    if (host_realpath(dir, real, sizeof real)) {
        size_t n = strlen(w->databases);
        if (!strncmp(real, w->databases, n) && (!real[n] || real[n] == '/')) return;     /* the game's own */
        if (w->own_data && !strcmp(real, w->own_data)) return;
    }
    if (dbfolders_valid(dir)) {
        take_database(w, dir, parent_name);
        return;
    }
    HostDir *d = host_opendir(dir);
    if (!d) return;
    const char *name;
    while (w->entries < ENTRIES && (name = host_readdir(d))) {
        if (name[0] == '.') continue;
        w->entries++;
        char path[2200];
        HostStat st;
        if (snprintf(path, sizeof path, "%s/%s", dir, name) >= (int)sizeof path || host_stat(path, &st)) continue;
        if (st.is_dir) {
            /* backups: old copies of saves. Data-3.9.6x: data sets that the download holds already. */
            /* Library: a Mac asks the player for leave to read the data of other apps there. */
            if (depth < DEPTH && !is_name(name, "backups") && strncmp(name, "Data-3.9.", 9) && !has_ending(name, ".part") &&
                !is_name(name, "Library"))
                walk(w, path, base_of(dir), depth + 1);
        } else if (is_name(base_of(dir), "training") && has_ending(name, ".tsh")) {
            char to[1400];
            const char *cut = base_of(w->tactics_dir);
            snprintf(to, sizeof to, "%.*straining", (int)(cut - w->tactics_dir), w->tactics_dir);
            make_dirs(to);
            take_file(w, path, name, to, &w->out->training);
        } else if (has_ending(name, ".sav") && !is_name(name, "temp_save_file.sav") && game_save(path)) {
            take_file(w, path, name, w->save_dir, &w->out->saves);
        } else if (has_ending(name, ".tct")) {
            take_file(w, path, name, w->tactics_dir, &w->out->tactics);
        }
    }
    host_closedir(d);
}

void import_old(const char *from, const char *save_dir, const char *tactics_dir, const char *databases_dir,
                const char *own_data, void (*pump)(void), Import *out)
{
    memset(out, 0, sizeof *out);
    Walk w = {save_dir, tactics_dir, own_data, "", pump, out, 0};
    make_dirs(databases_dir);
    char real[1100], data[1100];
    if (!host_realpath(databases_dir, real, sizeof real)) snprintf(real, sizeof real, "%s", databases_dir);
    snprintf(w.databases, sizeof w.databases, "%s/Databases", real);
    if (own_data && host_realpath(own_data, data, sizeof data)) w.own_data = data;
    /* The name of the folder above from: a picked Data folder takes the name of its game folder. */
    char top[1100], above[1100];
    snprintf(top, sizeof top, "%s", from);
    for (size_t n = strlen(top); n > 1 && (top[n - 1] == '/' || top[n - 1] == '\\'); n--) top[n - 1] = 0;
    snprintf(above, sizeof above, "%s", top);
    char *cut = (char *)base_of(above);
    if (cut > above) cut[-1] = 0;
    walk(&w, top, cut > above ? base_of(above) : "", 0);
}

/* ---- the player's folder (issue 286) ---- */

#define MARK_FILE "Bosman Edition files.txt"

/* The files of dir that end in ending (any ending when NULL), copied into to. With to NULL, only counts them. */
static int each_file(const char *dir, const char *ending, const char *to, int *count, void (*pump)(void), Import *out)
{
    HostDir *d = host_opendir(dir);
    if (!d) return 0;
    const char *name;
    int n = 0;
    while ((name = host_readdir(d))) {
        char path[2200];
        HostStat st;
        if (name[0] == '.' || is_name(name, "temp_save_file.sav") || (ending && !has_ending(name, ending))) continue;
        if (snprintf(path, sizeof path, "%s/%s", dir, name) >= (int)sizeof path || host_stat(path, &st) || st.is_dir)
            continue;
        n++;
        if (!to) continue;
        make_dirs(to);
        int r = file_copy_new(path, to, name);
        if (r < 0) out->failed++;
        else if (!r) out->there++;
        else {
            if (count) ++*count;
            out->renamed += r == 2;
        }
        if (pump) pump();
    }
    host_closedir(d);
    return n;
}

int folder_has_saves(const char *dir) { return each_file(dir, ".sav", NULL, NULL, NULL, NULL) != 0; }

int folder_has_library(const char *dir)
{
    char sub[1400];
    snprintf(sub, sizeof sub, "%s/tactics", dir);
    if (each_file(sub, NULL, NULL, NULL, NULL, NULL)) return 1;
    snprintf(sub, sizeof sub, "%s/training", dir);
    if (each_file(sub, NULL, NULL, NULL, NULL, NULL)) return 1;
    snprintf(sub, sizeof sub, "%s/Databases", dir);
    HostDir *d = host_opendir(sub);
    if (!d) return 0;
    const char *name;
    int any = 0;
    while (!any && (name = host_readdir(d))) any = name[0] != '.';
    host_closedir(d);
    return any;
}

int folder_has_files(const char *dir) { return folder_has_saves(dir) || folder_has_library(dir); }

int folder_same(const char *a, const char *b)
{
    char pa[1400], pb[1400], name[64];
    HostStat st;
    snprintf(name, sizeof name, "bosman-same-%ld.tmp", (long)time(NULL));
    snprintf(pa, sizeof pa, "%s/%s", a, name);
    snprintf(pb, sizeof pb, "%s/%s", b, name);
    if (!host_stat(pb, &st)) return 0;
    int fd = host_open(pa, O_WRONLY | O_CREAT | O_TRUNC, 0644);
    if (fd < 0) return 0;
    host_close(fd);
    int same = !host_stat(pb, &st);
    host_unlink(pa);
    return same;
}

#define LINK_FILE "Bosman Edition files are in.txt"

int folder_link_write(const char *dir, const char *tactics_root, const char *databases_root)
{
    char path[1400], text[2400];
    make_dirs(dir);
    snprintf(path, sizeof path, "%s/" LINK_FILE, dir);
    int n = snprintf(text, sizeof text, "%s\n%s\n", tactics_root, databases_root);
    if (n < 0 || n >= (int)sizeof text) return 0;
    int fd = host_open(path, O_WRONLY | O_CREAT | O_TRUNC, 0644);
    if (fd < 0) return 0;
    int ok = host_write(fd, text, (size_t)n) == n;
    host_close(fd);
    return ok;
}

int folder_link_read(const char *dir, char *tactics_root, char *databases_root, size_t room)
{
    char path[1400];
    size_t n;
    snprintf(path, sizeof path, "%s/" LINK_FILE, dir);
    char *text = file_read_all(path, &n);
    if (!text) return 0;
    char *second = strchr(text, '\n');
    if (second) *second++ = 0;
    if (second) second[strcspn(second, "\r\n")] = 0;
    text[strcspn(text, "\r")] = 0;
    char *out[2] = {tactics_root, databases_root};
    const char *line[2] = {text, second ? second : ""};
    for (int i = 0; i < 2; i++) {
        HostStat st;
        int there = *line[i] && !host_stat(line[i], &st) && st.is_dir;
        snprintf(out[i], room, "%s", there ? line[i] : "");
    }
    free(text);
    return 1;
}

void folder_link_remove(const char *dir)
{
    char path[1400];
    snprintf(path, sizeof path, "%s/" LINK_FILE, dir);
    host_unlink(path);
}

void folder_copy_saves(const char *from, const char *to, void (*pump)(void), Import *out)
{
    char sub[1400], into[1400];
    each_file(from, ".sav", to, &out->saves, pump, out);
    snprintf(sub, sizeof sub, "%s/backups", from);
    snprintf(into, sizeof into, "%s/backups", to);
    each_file(sub, ".sav", into, NULL, pump, out);
    snprintf(sub, sizeof sub, "%s/Prints", from);
    snprintf(into, sizeof into, "%s/Prints", to);
    each_file(sub, NULL, into, NULL, pump, out);
}

int folder_usable(const char *dir)
{
    char probe[1400];
    make_dirs(dir);
    snprintf(probe, sizeof probe, "%s/bosman-write-test.tmp", dir);
    int fd = host_open(probe, O_WRONLY | O_CREAT | O_TRUNC, 0644);
    if (fd < 0) return 0;
    int ok = host_write(fd, "ok", 2) == 2;
    host_close(fd);
    HostDir *d = host_opendir(dir);
    if (d) host_closedir(d);
    host_unlink(probe);
    return ok && d != NULL;
}

int folder_marked(const char *dir)
{
    char path[1400];
    HostStat st;
    snprintf(path, sizeof path, "%s/" MARK_FILE, dir);
    return host_stat(path, &st) == 0;
}

int folder_mark(const char *dir)
{
    static const char text[] =
        "CM 01/02 Bosman Edition keeps your saved games, tactics, training files and databases in this folder.\n"
        "Keep this file here.\n";
    char path[1400];
    make_dirs(dir);
    snprintf(path, sizeof path, "%s/tactics", dir);
    host_mkdir(path);
    snprintf(path, sizeof path, "%s/training", dir);
    host_mkdir(path);
    snprintf(path, sizeof path, "%s/" MARK_FILE, dir);
    int fd = host_open(path, O_WRONLY | O_CREAT | O_TRUNC, 0644);
    if (fd < 0) return 0;
    int ok = host_write(fd, text, sizeof text - 1) == (long)(sizeof text - 1);
    host_close(fd);
    return ok;
}

void folder_copy(const char *saves, const char *tactics, const char *training, const char *databases_root,
                 const char *to, void (*pump)(void), Import *out)
{
    char from[1400], into[1400], a[1100], b[1100];
    memset(out, 0, sizeof *out);
    make_dirs(to);
    if (host_realpath(saves, a, sizeof a) && host_realpath(to, b, sizeof b) && !strcmp(a, b)) return;
    /* Databases first: import_old clears out. */
    snprintf(from, sizeof from, "%s/Databases", databases_root);
    HostStat st;
    if (!host_stat(from, &st) && st.is_dir) {
        snprintf(into, sizeof into, "%s/tactics", to);
        import_old(from, to, into, to, NULL, pump, out);
    }
    folder_copy_saves(saves, to, pump, out);
    snprintf(into, sizeof into, "%s/tactics", to);
    each_file(tactics, NULL, into, &out->tactics, pump, out);
    snprintf(into, sizeof into, "%s/training", to);
    each_file(training, NULL, into, NULL, pump, out);
}
