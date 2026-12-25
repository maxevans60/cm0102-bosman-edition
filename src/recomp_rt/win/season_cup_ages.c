/* The last tie-break of the Taça da Liga groups: the lowest average age of the players a club fielded in its group
 * matches (0.8.3, issue 173, decision 5 of the research notes). */
#include "win.h"
#include "season.h"
#include "season_change.h"
#include "season_comps.h"
#include "save_part.h"
#include "season_cup_forms_game.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define FILE_TACA "new_por_lge_cup"
#define FIRST_EDITION 2015              /* the first season of the rule on the pages read (2015/16) */
#define GAME_DATE 0xae2c90u
#define COMP_TABLE 0xadadfcu
#define COMP_SLOTS 0xadadf8u
#define STAFF 0xae23bcu
#define STAFF_COUNT 0xae2364u
#define STAFF_SIZE 0x6eu
#define CUP_STAGES 0xcu
#define CUP_STAGE_NOW 0x30u
#define CUP_YEAR 0x40u
#define LEAGUE_STAGE_VTABLE 0x0096d0f0u
#define STAGE_ORDER 0xa3u
#define SORTED_LEAGUE 0xb679fcu
#define F_SORT_TABLE 0x006827d0u       /* League::sort_table, thiscall (rows or 0) */
#define PART_NAME "bosman_cup_ages.dat"
#define PART_VERSION 1u
#define HEAD 12u
#define ROW 12u
#define ROWS_MAX 4096u

typedef struct {
    uint32_t club;                      /* the club id */
    uint32_t days;                      /* the sum of the ages in days of the players it fielded */
    uint16_t edition, count;            /* the edition (start year), the players counted */
} AgeRow;

static AgeRow *rows;
static uint32_t row_n, row_room;

static int rd(uint32_t p) { return p >= 0x10000u && p < 0xfff00000u; }

void season_cup_ages_reset(void)
{
    free(rows);
    rows = NULL;
    row_n = row_room = 0;
}

int season_cup_ages_needed(void) { return row_n > 0; }

static int is_taca(uint32_t cup)
{
    const char *f = rd(cup) ? season_change_file(cup) : NULL;
    return f && !strcmp(f, FILE_TACA);
}

static uint32_t comp_of(int32_t id)
{
    uint32_t objs = rd32(g_mem, COMP_TABLE);
    return id >= 0 && id < (int32_t)rd32(g_mem, COMP_SLOTS) && rd(objs) ? rd32(g_mem, objs + 4u * (uint32_t)id) : 0;
}

/* The Taça object of a group stage of an edition of the rule, or 0. */
static uint32_t taca_of_stage(uint32_t stage)
{
    if (!rd(stage) || rd32(g_mem, stage) != LEAGUE_STAGE_VTABLE) return 0;
    uint32_t rec = rd32(g_mem, stage + 4);
    uint32_t cup = rd(rec) ? comp_of((int32_t)rd32(g_mem, rec)) : 0;
    return is_taca(cup) && (int16_t)rd16(g_mem, cup + CUP_YEAR) >= FIRST_EDITION ? cup : 0;
}

static AgeRow *row_of(int edition, uint32_t club, int make)
{
    for (uint32_t i = 0; i < row_n; i++)
        if (rows[i].edition == edition && rows[i].club == club) return &rows[i];
    if (!make || row_n >= ROWS_MAX) return NULL;
    if (row_n == row_room) {
        uint32_t want = row_room ? row_room * 2 : 64;
        AgeRow *p = realloc(rows, want * sizeof *p);
        if (!p) return NULL;
        rows = p, row_room = want;
    }
    AgeRow *r = &rows[row_n++];
    memset(r, 0, sizeof *r);
    r->edition = (uint16_t)edition, r->club = club;
    return r;
}

/* Days from 1 January of year 0 at 365.25 days a year: an age to the day. */
static long day_count(int year, int day0) { return (long)year * 36525 / 100 + day0; }

void season_cup_ages_match(uint32_t fixture, uint32_t md)
{
    if (!season_comps_on() || !rd(fixture) || !rd(md)) return;
    uint32_t cup = comp_of((int32_t)rd32(g_mem, fixture));
    if (!is_taca(cup)) return;
    int edition = (int16_t)rd16(g_mem, cup + CUP_YEAR), slot = (int8_t)g_mem[fixture + 0x42];
    uint32_t arr = rd32(g_mem, cup + CUP_STAGES);
    uint32_t stage = slot >= 0 && slot <= (int32_t)rd32(g_mem, cup + CUP_STAGE_NOW) && rd(arr) ? rd32(g_mem, arr + 4u * (uint32_t)slot) : 0;
    if (taca_of_stage(stage) != cup) return;
    /* An edition after the one of the rows: the rows of the editions before go. */
    uint32_t keep = 0;
    for (uint32_t i = 0; i < row_n; i++)
        if (rows[i].edition >= edition) rows[keep++] = rows[i];
    row_n = keep;
    uint32_t staff = rd32(g_mem, STAFF), staff_n = rd32(g_mem, STAFF_COUNT);
    long today = day_count((int16_t)rd16(g_mem, GAME_DATE + 2), (int16_t)rd16(g_mem, GAME_DATE));
    for (int s = 0; s < 2 && rd(staff); s++) {
        uint32_t club = rd32(g_mem, fixture + (s ? 0x20u : 0x1cu));
        AgeRow *r = rd(club) ? row_of(edition, rd32(g_mem, club), 1) : NULL;
        for (int k = 0; r && k < 20; k++) {
            uint32_t e = md + 0x190u + 1573u * (uint32_t)s + 0x49u * (uint32_t)k;
            int32_t si = (int32_t)rd32(g_mem, e), pi = (int32_t)rd32(g_mem, e + 4);
            if (k > 10 && g_mem[e + 0x32] == 0xff) continue;
            if (si < 0 || pi < 0 || (uint32_t)si >= staff_n) continue;
            uint32_t sp = staff + STAFF_SIZE * (uint32_t)si;
            long age = today - day_count((int16_t)rd16(g_mem, sp + 0x12), (int16_t)rd16(g_mem, sp + 0x10));
            if (age <= 0 || age > 60L * 366) continue;
            r->days += (uint32_t)age;
            r->count++;
        }
    }
}

/* The mean age of a club in the edition: sign of a - b by the cross product, 0 when either is not known. */
static int younger(int edition, uint32_t a, uint32_t b)
{
    AgeRow *x = row_of(edition, a, 0), *y = row_of(edition, b, 0);
    if (!x || !y || !x->count || !y->count) return 0;
    uint64_t l = (uint64_t)x->days * y->count, r = (uint64_t)y->days * x->count;
    return l < r ? -1 : l > r;
}

/* The order (+0xa3, cdecl (row a, row b)): below 0 when row a goes first. */
static void order_body(void)
{
    uint32_t a = rt_arg(0), b = rt_arg(1), st = rd32(g_mem, SORTED_LEAGUE), cup = taca_of_stage(st);
    int r = 0;
    if (cup && rd(a) && rd(b)) {
        uint32_t sec = 0xeu * (uint32_t)(int32_t)rd32(g_mem, st + 0xad);
        int pa = (int16_t)rd16(g_mem, a + sec + 0x19), pb = (int16_t)rd16(g_mem, b + sec + 0x19);
        int fa = (int16_t)rd16(g_mem, a + sec + 0x15), fb = (int16_t)rd16(g_mem, b + sec + 0x15);
        int ga = (int16_t)rd16(g_mem, a + sec + 0x17), gb = (int16_t)rd16(g_mem, b + sec + 0x17);
        uint32_t ca = rd32(g_mem, a), cb = rd32(g_mem, b);
        if (pa == pb && fa - ga == fb - gb && fa == fb && rd(ca) && rd(cb))
            r = younger((int16_t)rd16(g_mem, cup + CUP_YEAR), rd32(g_mem, ca), rd32(g_mem, cb));
    }
    rt_ret_cdecl((uint32_t)r);
}

static uint32_t order_addr;

void season_cup_ages_sort(uint32_t stage)
{
    if (!season_comps_on() || !taca_of_stage(stage)) return;
    if (!order_addr) order_addr = rt_host_fn("cup_ages_order", order_body);
    wr32(g_mem, stage + STAGE_ORDER, order_addr);
    Cpu saved = cpu;
    cpu.ecx = stage;
    uint32_t a[1] = {0};
    rt_callback(F_SORT_TABLE, 1, a);
    if (rt_unwinding) return;
    cpu = saved;
    /* The log: the clubs of the group (table rows, +0xb1) with their mean ages, once a stage and edition. */
    static uint32_t logged_stage;
    static int logged_edition;
    int edition = (int16_t)rd16(g_mem, taca_of_stage(stage) + CUP_YEAR);
    if (logged_stage == stage && logged_edition == edition) return;
    logged_stage = stage, logged_edition = edition;
    uint32_t table = rd32(g_mem, stage + 0xb1);
    int n = (int16_t)rd16(g_mem, stage + 0x3e);
    char line[600];
    size_t at = (size_t)snprintf(line, sizeof line, "recomp: cup ages: %s %d group of stage %u:", FILE_TACA, edition,
                                 (unsigned)g_mem[stage + 0x44]);
    for (int i = 0; rd(table) && i < n && i < 10 && at + 80 < sizeof line; i++) {
        uint32_t club = rd32(g_mem, table + 0x3bu * (uint32_t)i);
        AgeRow *r = rd(club) ? row_of(edition, rd32(g_mem, club), 0) : NULL;
        at += (size_t)snprintf(line + at, sizeof line - at, " %.30s (%d players, %.2f)", rd(club) ? win_str(club + 4) : "-",
                               r ? r->count : 0, r && r->count ? r->days / 365.25 / r->count : 0.0);
    }
    fprintf(stderr, "%s\n", line);
}

/* The mean age in days of a club in the edition of the stage's cup, or 0 when not known (row_score of the forms). */
double season_cup_ages_mean(uint32_t stage, uint32_t club)
{
    uint32_t cup = taca_of_stage(stage);
    AgeRow *r = cup && rd(club) ? row_of((int16_t)rd16(g_mem, cup + CUP_YEAR), rd32(g_mem, club), 0) : NULL;
    return r && r->count ? (double)r->days / r->count : 0;
}

static void put32(uint8_t *p, uint32_t v) { memcpy(p, &v, 4); }
static uint32_t get32(const uint8_t *p) { uint32_t v; memcpy(&v, p, 4); return v; }

int season_cup_ages_write(const char *host)
{
    uint32_t length = HEAD + ROW * row_n;
    uint8_t *data = calloc(1, length);
    if (!data) return 1;
    put32(data, PART_VERSION);
    put32(data + 4, length);
    put32(data + 8, row_n);
    for (uint32_t i = 0; i < row_n; i++) {
        uint8_t *p = data + HEAD + ROW * i;
        put32(p, rows[i].club);
        put32(p + 4, rows[i].days);
        put32(p + 8, (uint32_t)rows[i].edition | (uint32_t)rows[i].count << 16);
    }
    int bad = save_part_add(host, PART_NAME, data, length);
    free(data);
    return bad;
}

/* 1 read, 0 no part, -1 damaged (the rows stay empty: only a tie-break, so the game loads). */
int season_cup_ages_read(const char *host)
{
    uint8_t *data = NULL;
    uint32_t size = 0;
    season_cup_ages_reset();
    int result = save_part_read(host, PART_NAME, HEAD, HEAD + ROW * ROWS_MAX, &data, &size);
    if (result != 1) return result;
    uint32_t n = get32(data + 8);
    if (get32(data) != PART_VERSION || n > ROWS_MAX || get32(data + 4) != HEAD + ROW * n || size < HEAD + ROW * n) {
        free(data);
        return -1;
    }
    rows = calloc(n ? n : 1, sizeof *rows);
    if (!rows) {
        free(data);
        return -1;
    }
    row_room = n ? n : 1;
    for (uint32_t i = 0; i < n; i++) {
        const uint8_t *p = data + HEAD + ROW * i;
        uint32_t w = get32(p + 8);
        rows[i] = (AgeRow){get32(p), get32(p + 4), (uint16_t)w, (uint16_t)(w >> 16)};
    }
    row_n = n;
    free(data);
    return 1;
}
