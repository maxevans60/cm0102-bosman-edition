/* A league table with a blank row (F535, the French First Division of a reported save, 0.8.9). */
#include "win.h"
#include "league_blank_row.h"
#include "season_change.h"
#include "season_split.h"
#include "../rt.h"
#include "../rt_host.h"
#include "../host.h"

#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define COMP_TABLE 0xadadfcu            /* Comp ** by record id */
#define COMP_SLOTS 0xadadf8u
#define CLUBS 0xae23b4u
#define CLUB_COUNT 0xae235cu
#define CLUB_SIZE 0x245u
#define TODAY 0xae2c90u                 /* s16 day, s16 year (checks_core.c CHK_GAME_DATE) */
#define ROW 0x3bu
#define FIX 0x4fu
#define F_APPLY 0x685f60u               /* League::apply_result_to_table */
#define MAX_ROWS 64
#define MAX_FIX 4096

static int readable(uint32_t p) { return p >= 0x10000u && p < 0xfff00000u; }

static uint32_t club_at(int32_t id)
{
    uint32_t base = rd32(g_mem, CLUBS);
    if (id < 0 || (uint32_t)id >= rd32(g_mem, CLUB_COUNT) || !readable(base)) return 0;
    return base + CLUB_SIZE * (uint32_t)id;
}

static int club_id(uint32_t club)
{
    uint32_t base = rd32(g_mem, CLUBS), n = rd32(g_mem, CLUB_COUNT);
    if (!readable(club) || !readable(base) || club < base || (club - base) % CLUB_SIZE) return -1;
    uint32_t i = (club - base) / CLUB_SIZE;
    return i < n ? (int)i : -1;
}

typedef struct { uint8_t b[FIX]; int date; } Fix;

static int32_t i32_at(const uint8_t *p) { int32_t v; memcpy(&v, p, 4); return v; }
static int i16_at(const uint8_t *p) { int16_t v; memcpy(&v, p, 2); return v; }

/* Newest first, then by home id, away id and the bytes, so that every platform gives the same order. */
static int newest_first(const void *a, const void *b)
{
    const Fix *x = a, *y = b;
    if (x->date != y->date) return y->date < x->date ? -1 : 1;
    int32_t xh = i32_at(x->b + 0x0c), yh = i32_at(y->b + 0x0c), xa = i32_at(x->b + 0x10), ya = i32_at(y->b + 0x10);
    if (xh != yh) return xh < yh ? -1 : 1;
    if (xa != ya) return xa < ya ? -1 : 1;
    return memcmp(x->b, y->b, FIX);
}

/* One match: the same home club, away club and date. */
static int same_match(const Fix *x, const Fix *y)
{
    return x->date == y->date && i32_at(x->b + 0x0c) == i32_at(y->b + 0x0c) && i32_at(x->b + 0x10) == i32_at(y->b + 0x10);
}

/* The row of a club in the table, or -1. */
static int row_of(uint32_t table, int rows, uint32_t club)
{
    for (int i = 0; club && i < rows; i++)
        if (rd32(g_mem, table + ROW * (uint32_t)i) == club) return i;
    return -1;
}

/* A club of the table or the missing club. */
static int of_league(uint32_t table, int rows, uint32_t missing, int32_t id)
{
    uint32_t c = club_at(id);
    return c && (c == missing || row_of(table, rows, c) >= 0);
}

static int league_fixture(const uint8_t *f, uint32_t table, int rows, uint32_t missing)
{
    return (int8_t)f[0x43] >= 0 && of_league(table, rows, missing, i32_at(f + 0x0c)) &&
           of_league(table, rows, missing, i32_at(f + 0x10));
}

/* The played fixtures of the league in fixtures_<year>.tmp, added to out; the new count, or -1 when the file is there
 * but this load did not write it from the save (a file of another game) or cannot be read. */
static int file_fixtures(int year, uint32_t table, int rows, uint32_t missing, Fix *out, int n)
{
    char name[32], host[2048];
    snprintf(name, sizeof name, "fixtures_%d.tmp", year);
    int there = win_existing_file(name, host, sizeof host);
    if (!save_parts_loaded(name)) return there ? -1 : n;
    if (!there) return -1;
    int fd = host_open(host, O_RDONLY, 0);
    if (fd < 0) return -1;
    int64_t size = host_seek(fd, 0, SEEK_END);
    uint8_t *d = size > 4 && size < (1 << 28) ? malloc((size_t)size) : NULL;
    if (d && (host_seek(fd, 0, SEEK_SET) != 0 || host_read(fd, d, (uint32_t)size) != size)) {
        free(d);
        d = NULL;
    }
    host_close(fd);
    if (!d) return -1;
    uint32_t count = (uint32_t)i32_at(d);
    if ((uint64_t)count * FIX + 4u > (uint64_t)size) count = (uint32_t)((size - 4) / FIX);
    /* The record pointer that most played fixtures between clubs of the league have (the lowest of equal counts). */
    uint32_t best = 0;
    int best_n = 0;
    for (uint32_t k = 0; k < count; k++) {
        const uint8_t *f = d + 4 + FIX * k;
        uint32_t rec = (uint32_t)i32_at(f + 0x14);
        if (rec == best || !league_fixture(f, table, rows, missing)) continue;
        int c = 0;
        for (uint32_t j = 0; j < count; j++) {
            const uint8_t *g = d + 4 + FIX * j;
            c += (uint32_t)i32_at(g + 0x14) == rec && league_fixture(g, table, rows, missing);
        }
        if (c > best_n || (c == best_n && rec < best)) { best = rec; best_n = c; }
    }
    if (best_n >= rows)
        for (uint32_t k = 0; k < count; k++) {
            const uint8_t *f = d + 4 + FIX * k;
            if ((uint32_t)i32_at(f + 0x14) != best || !league_fixture(f, table, rows, missing)) continue;
            if (n >= MAX_FIX) { n = -1; break; }
            memcpy(out[n].b, f, FIX);
            out[n].date = i16_at(f + 0x28) * 400 + i16_at(f + 0x2a);
            n++;
        }
    free(d);
    return n;
}

static void refused(const char *name, int blank, uint32_t missing, const char *why)
{
    fprintf(stderr, "recomp: league table %s: row %d is blank and %.50s has no row; not repaired: %s\n", name, blank,
            missing ? win_str(missing + 4u) : "no club", why);
}

static int repair(uint32_t league)
{
    uint32_t table = rd32(g_mem, league + 0xb1u), rec = rd32(g_mem, league + 4u);
    int rows = (int16_t)rd16(g_mem, league + 0x3eu);
    if (!readable(table) || !readable(rec) || rows < 2 || rows > MAX_ROWS) return 0;
    int blank = -1, blanks = 0;
    for (int i = 0; i < rows; i++) {
        uint32_t row = table + ROW * (uint32_t)i, club = rd32(g_mem, row);
        int ours = club_id(club) >= 0 && rd32(g_mem, club + 0x57u) == rec;
        if (!ours && g_mem[row + 0x11u] == 0) { blank = i; blanks++; }
    }
    if (blanks != 1) return 0;
    /* The clubs of the division with no row. */
    uint32_t count = rd32(g_mem, CLUB_COUNT), missing = 0;
    int missings = 0;
    for (uint32_t i = 0; i < count && missings < 2; i++) {
        uint32_t club = club_at((int32_t)i);
        if (club && rd32(g_mem, club + 0x57u) == rec && row_of(table, rows, club) < 0) { missing = club; missings++; }
    }
    char name[52];
    snprintf(name, sizeof name, "%.50s", win_str(rec + 4u));
    if (missings != 1) {
        refused(name, blank, 0, missings ? "more than one club of the division has no row" : "no club of the "
                "division is without a row");
        return 0;
    }
    /* Before the first round a row can hold a club that left the division, and the fixtures prove nothing. */
    int played = 0, by3 = 1, by2 = 1;
    for (int i = 0; i < rows; i++) {
        uint32_t row = table + ROW * (uint32_t)i;
        if (rd32(g_mem, row + 5u)) { refused(name, blank, missing, "the league keeps head-to-head results"); return 0; }
        if (i == blank) continue;
        int w = g_mem[row + 0x12u], dr = g_mem[row + 0x13u], pts = (int16_t)rd16(g_mem, row + 0x19u);
        played += g_mem[row + 0x11u];
        by3 &= pts == 3 * w + dr;
        by2 &= pts == 2 * w + dr;
    }
    if (!played) { refused(name, blank, missing, "no game of the table is played"); return 0; }
    if (!by3 && !by2) { refused(name, blank, missing, "the points of the rows are not those of their results"); return 0; }
    const char *file = season_change_file(league);
    SeasonSplit sp;
    if (file && (!strcmp(file, "sco_prm") ||
                 season_split_of(league, file, rows, (int16_t)rd16(g_mem, league + 0x3cu), &sp))) {
        refused(name, blank, missing, "the league splits");
        return 0;
    }
    uint32_t vt = rd32(g_mem, league), fn = readable(vt) ? rd32(g_mem, vt + 0x94u) : 0;
    if (!readable(fn)) { refused(name, blank, missing, "no update of the positions"); return 0; }
    /* The fixtures of this edition: newest first, each match once, while the rows still have games to account for. */
    static Fix fix[MAX_FIX];
    static int mine[MAX_FIX];
    int n = 0, edition = (int16_t)rd16(g_mem, league + 0x40u), now = (int16_t)rd16(g_mem, TODAY + 2u);
    for (int y = edition - 1; y <= now && y <= edition + 1 && n >= 0; y++)
        n = file_fixtures(y, table, rows, missing, fix, n);
    if (n < 0) { refused(name, blank, missing, "a fixture file is not one that this load wrote from the save"); return 0; }
    qsort(fix, (size_t)n, sizeof *fix, newest_first);
    int left[MAX_ROWS], m = 0;
    for (int i = 0; i < rows; i++) left[i] = i == blank ? 0 : (int8_t)g_mem[table + ROW * (uint32_t)i + 0x11u];
    for (int k = 0; k < n; k++) {
        if (k && same_match(&fix[k], &fix[k - 1])) continue;
        uint32_t h = club_at(i32_at(fix[k].b + 0x0c)), a = club_at(i32_at(fix[k].b + 0x10));
        if (h == missing || a == missing) {
            int o = row_of(table, rows, h == missing ? a : h);
            if (o < 0 || o == blank || left[o] <= 0) continue;
            left[o]--;
            mine[m++] = k;
        } else {
            int x = row_of(table, rows, h), y = row_of(table, rows, a);
            if (x < 0 || y < 0 || left[x] <= 0 || left[y] <= 0) continue;
            left[x]--;
            left[y]--;
        }
    }
    int open = 0;
    for (int i = 0; i < rows; i++) open += left[i];
    int per_club = (int16_t)rd16(g_mem, league + 0xa7u);
    if (open || !m || (per_club > 0 && m > per_club)) {
        char why[160];
        snprintf(why, sizeof why, "the fixtures of the save do not match the table (%d games open, %d of the club, %d "
                 "fixtures read)", open, m, n);
        refused(name, blank, missing, why);
        return 0;
    }
    /* The table as it is, to put back on an unwind. */
    uint32_t row = table + ROW * (uint32_t)blank, was = rd32(g_mem, row);
    static uint8_t keep[MAX_ROWS * ROW];
    memcpy(keep, g_mem + table, ROW * (uint32_t)rows);
    uint32_t copy = rt_alloc_zero(FIX + 1u);
    if (!readable(copy)) { refused(name, blank, missing, "no memory"); return 0; }
    int was_id = club_id(was);
    wr32(g_mem, row, missing);
    Cpu saved = cpu;
    for (int k = m - 1; k >= 0; k--) {      /* oldest first */
        const Fix *f = &fix[mine[k]];
        memcpy(g_mem + copy, f->b, FIX);
        wr32(g_mem, copy + 0x14u, rec);
        wr32(g_mem, copy + 0x1cu, club_at(i32_at(f->b + 0x0c)));
        wr32(g_mem, copy + 0x20u, club_at(i32_at(f->b + 0x10)));
        cpu.ecx = league;
        uint32_t args[6] = {copy, row, 1, 0, 0, 0};
        rt_callback(F_APPLY, 6, args);
        if (rt_unwinding) break;
        cpu = saved;
    }
    rt_free(copy);
    if (rt_unwinding) {
        memcpy(g_mem + table, keep, ROW * (uint32_t)rows);
        return 0;
    }
    /* The row starts from the values of init_table_row 0x687430. */
    g_mem[row + 0x37u] = 0xff;
    g_mem[row + 0x38u] = 0;
    g_mem[row + 0x39u] = 1;
    g_mem[row + 0x3au] = (uint8_t)rows;
    cpu.ecx = league;
    rt_callback(fn, 0, NULL);
    if (rt_unwinding) {
        memcpy(g_mem + table, keep, ROW * (uint32_t)rows);
        return 0;
    }
    cpu = saved;
    int place = row_of(table, rows, missing);
    uint32_t hist = place >= 0 ? rd32(g_mem, table + ROW * (uint32_t)place + 9u) : 0;
    int games = place >= 0 ? (int8_t)g_mem[table + ROW * (uint32_t)place + 0x11u] : 0;
    if (readable(hist) && per_club > 0)
        for (int r = 0; r < per_club; r++) g_mem[hist + (uint32_t)r] = (uint8_t)(r < games ? place : 0);
    fprintf(stderr, "recomp: league table %s repaired: row %d of club %d (%.50s) is %.50s again, %d results counted, "
            "%d games played, place %d\n", name, blank, was_id, was_id >= 0 ? win_str(was + 4u) : "none",
            win_str(missing + 4u), m, games, place + 1);
    return 1;
}

int league_blank_row_repair(void)
{
    const char *e = getenv("RECOMP_BLANK_ROW");
    if (e && !strcmp(e, "off")) return 0;
    uint32_t comps = rd32(g_mem, COMP_TABLE), slots = rd32(g_mem, COMP_SLOTS);
    if (!readable(comps) || slots > 100000u) return 0;
    int done = 0;
    for (uint32_t id = 0; id < slots && !rt_unwinding; id++) {
        uint32_t c = rd32(g_mem, comps + 4u * id);
        if (readable(c) && g_mem[c + 0x43u] == 2) done += repair(c);
    }
    return done;
}
