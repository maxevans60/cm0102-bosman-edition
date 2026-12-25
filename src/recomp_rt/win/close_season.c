/* A club rests from its nation's end although it still plays (GitHub issue 225, original-faults group close_season,
 * tools/recomp/original_faults.py). */
#include "win.h"
#include "close_season.h"
#include "season_uefa_days.h"
#include "../rt.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int win_close_season_fix_on(void);

#define FIXTURES 0xae2a58u
#define TYPE_COUNT 0xb64738u            /* s8: the fixture types of a day */
#define GAME_DATE 0xae2c90u             /* s16 day of the year from 0, s16 year */
#define CLUBS 0xae23b4u
#define CLUB_COUNT 0xae235cu
#define NATION_COUNT 0xae2350u
#define CLUB_SIZE 0x245u
#define FRIENDLY_OBJ 0xae2c74u          /* the Friendly object: +4 its competition record (0x5c6710) */
#define COMP_COUNT 0xae2378u            /* an id from the count - 0x7f on is a friendly (0x5c6710) */
#define FITNESS_CLUB 0xb63d2cu          /* 0x62c680: the club of the kept answer */
#define FITNESS_END 0xb63d20u           /* 0x62c680: its nation's end (Date: s16 day of the year, s16 year) */

static int readable(uint32_t p) { return p >= 0x10000u && p < 0xfff00000u; }

static int leap(int y) { return (y % 4 == 0 && y % 100 != 0) || y % 400 == 0; }

/* Days from 1 January of year 1 to day doy (from 0) of year y. */
static long serial(int doy, int y)
{
    long p = (long)y - 1;
    return p * 365 + p / 4 - p / 100 + p / 400 + doy;
}

static void from_serial(long s, int *doy, int *y)
{
    int year = (int)(s / 366) + 1;
    while (serial(0, year + 1) <= s) year++;
    *y = year;
    *doy = (int)(s - serial(0, year));
}

static uint64_t (*index_days)[2];
static long *logged;                    /* per club: the nation's end of its last log line */
static int index_clubs;
static long index_today = -1;

static int club_index(uint32_t club)
{
    uint32_t clubs = rd32(g_mem, CLUBS);
    int count = (int32_t)rd32(g_mem, CLUB_COUNT);
    if (!readable(club) || !readable(clubs) || club < clubs || (club - clubs) % CLUB_SIZE) return -1;
    uint32_t i = (club - clubs) / CLUB_SIZE;
    return i < (uint32_t)count ? (int)i : -1;
}

static int national_side(int i)
{
    int count = (int32_t)rd32(g_mem, CLUB_COUNT), nations = (int32_t)rd32(g_mem, NATION_COUNT);
    return i >= count - 2 * nations;
}

static int friendly_fixture(uint32_t f)
{
    uint32_t rec = rd32(g_mem, f + 0x14);
    if (!readable(rec)) return 1;
    uint32_t fo = rd32(g_mem, FRIENDLY_OBJ);
    if (readable(fo) && rec == rd32(g_mem, fo + 4)) return 1;
    return (int32_t)rd32(g_mem, rec) >= (int32_t)rd32(g_mem, COMP_COUNT) - 0x7f;
}

static uint32_t year_block(int y)
{
    uint32_t b = rd32(g_mem, FIXTURES);
    for (int n = 0; readable(b) && n < 400; b = rd32(g_mem, b + 0x112c), n++)
        if ((int16_t)rd16(g_mem, b + 0x1130) == y) return b;
    return 0;
}

static void mark(uint32_t club, int k)
{
    int i = club_index(club);
    if (i >= 0 && i < index_clubs) index_days[i][k >> 6] |= (uint64_t)1 << (k & 63);
}

static void build_index(long today)
{
    int count = (int32_t)rd32(g_mem, CLUB_COUNT);
    if (count <= 0 || count > 1000000) count = 0;
    if (count != index_clubs) {
        free(index_days);
        free(logged);
        index_days = calloc((size_t)count + 1, sizeof *index_days);
        logged = calloc((size_t)count + 1, sizeof *logged);
        index_clubs = index_days && logged ? count : 0;
    } else if (index_days) {
        memset(index_days, 0, (size_t)count * sizeof *index_days);
    }
    index_today = today;
    int types = (int8_t)g_mem[TYPE_COUNT];
    if (types < 1 || types > 64) types = 2;
    int y = 0, doy = 0, block_year = -1;
    uint32_t block = 0;
    for (int k = 0; k < CLOSE_SEASON_DAYS; k++) {
        from_serial(today - CLOSE_SEASON_TODAY + k, &doy, &y);
        if (y != block_year) { block = year_block(y); block_year = y; }
        if (!block || doy < 0 || doy > 365) continue;
        for (int slice = 0; slice < 3; slice++) {
            uint32_t day = rd32(g_mem, block + (uint32_t)(doy * 3 + slice) * 4u);
            if (!readable(day)) continue;
            for (int t = 0; t < types; t++) {
                uint32_t list = rd32(g_mem, day + 4u * (uint32_t)t);
                uint32_t node = readable(list) ? rd32(g_mem, list + 2) : 0;
                for (int n = 0; readable(node) && n < 20000; node = rd32(g_mem, node + 6), n++) {
                    uint32_t f = rd32(g_mem, node);
                    if (!readable(f) || friendly_fixture(f)) continue;
                    mark(rd32(g_mem, f + 0x1c), k);
                    mark(rd32(g_mem, f + 0x20), k);
                }
            }
        }
    }
}

static void date_text(long s, char *out, size_t n)
{
    int doy, y, m, d;
    from_serial(s, &doy, &y);
    season_from_day_of_year(y, doy, &m, &d);
    snprintf(out, n, "%d-%02d-%02d", y, m, d);
}

/* 1 when the club, out of season by its nation's end at the Date end_at, still plays its season today. */
static uint32_t club_in_season(uint32_t club, uint32_t end_at)
{
    if (!win_close_season_fix_on()) return 0;
    int i = club_index(club);
    if (i < 0 || national_side(i) || !readable(end_at)) return 0;
    long today = serial((int16_t)rd16(g_mem, GAME_DATE), (int16_t)rd16(g_mem, GAME_DATE + 2));
    long end = serial((int16_t)rd16(g_mem, end_at), (int16_t)rd16(g_mem, end_at + 2));
    int k_end = (int)(end - today) + CLOSE_SEASON_TODAY;
    if (end >= today || k_end - CLOSE_SEASON_GAP < 0) return 0;
    if (today != index_today || index_clubs != (int32_t)rd32(g_mem, CLUB_COUNT)) build_index(today);
    if (i >= index_clubs) return 0;
    if (!close_season_in_season(index_days[i], k_end, CLOSE_SEASON_TODAY)) return 0;
    if (logged[i] != end) {
        logged[i] = end;
        int last = CLOSE_SEASON_TODAY;
        for (int k = CLOSE_SEASON_TODAY; k < CLOSE_SEASON_DAYS && k - last <= CLOSE_SEASON_GAP; k++)
            if (index_days[i][k >> 6] >> (k & 63) & 1u) last = k;
        char a[16], b[16], name[44];
        size_t n = 0;
        for (const char *c = win_str(club + 4); *c && n < sizeof name - 1; c++)      /* Latin-1 to ASCII for the log */
            name[n++] = (unsigned char)*c > 0x7e ? '?' : *c;
        name[n] = 0;
        date_text(end, a, sizeof a);
        date_text(today - CLOSE_SEASON_TODAY + last, b, sizeof b);
        fprintf(stderr, "recomp: close season: %s stays in season after its nation's end %s, to its match of %s\n",
                name, a, b);
    }
    return 1;
}

/* Injury::update_player_fitness 0x62c680 at 0x62c9ab: 1 takes the path of a club in season (0x62cb35). */
uint32_t rt_close_season_fitness(void)
{
    return club_in_season(rd32(g_mem, FITNESS_CLUB), FITNESS_END);
}

/* injury_player_in_close_season 0x62ce30 at 0x62cf1e: club esi, its nation's end at [esp+8]. 1 takes the path of a
 * club in season (0x62cf52, return 0). */
uint32_t rt_close_season_injury(uint32_t club, uint32_t end_at)
{
    return club_in_season(club, end_at);
}
