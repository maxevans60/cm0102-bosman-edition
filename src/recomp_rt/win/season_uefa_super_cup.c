/* The venue and date of the UEFA Super Cup by season (0.6.0 slice 23, change point U6. */
#include "win.h"
#include "season_english.h"
#include "season_nl.h"                     /* slice 28: the Finalissima */
#include "season.h"
#include "season_uefa.h"

#include <ctype.h>
#include <stdio.h>
#include <string.h>

#define STADIUMS 0xae23b0u
#define STADIUM_COUNT 0xae2358u
#define STADIUM_SIZE 78u
#define CITIES 0xae23acu
#define CITY_COUNT 0xae2354u
#define CITY_SIZE 56u
#define NATIONS 0xae23a8u
#define NATION_COUNT 0xae2350u
#define NATION_SIZE 290u
#define F_MATCH_DATE 0x00521eb0u        /* cdecl (table, round, day, month, year+, weekday, time, year, venue) */
#define VENUE_STADIUM 0x10u             /* the stadium record of the cup's +0x24 (0x85c5a7) */
#define VENUE_MONACO 0x8000u            /* 0x57a48d */

static int readable(uint32_t p) { return p >= 0x10000u && p < 0xfff00000u; }

static int same_name(const char *a, const char *b, size_t n)
{
    size_t i = 0;
    for (; i < n && a[i] && b[i]; i++)
        if (tolower((unsigned char)a[i]) != tolower((unsigned char)b[i])) return 0;
    return i == n && (!a[i] || i == n) && !b[i];
}

/* The record index of the stadium named name (n characters), or -1. */
static int find_stadium(const char *name, size_t n)
{
    uint32_t table = rd32(g_mem, STADIUMS);
    int32_t count = (int32_t)rd32(g_mem, STADIUM_COUNT);
    while (n && name[n - 1] == ' ') n--;
    for (int32_t i = 0; n && readable(table) && i < count && i < 100000; i++) {
        char rec[52];
        snprintf(rec, sizeof rec, "%.51s", season_english_field(table + STADIUM_SIZE * (uint32_t)i, 4));
        if (strlen(rec) == n && same_name(name, rec, n)) return i;
    }
    return -1;
}

/* A link of a record to another table. */
static int32_t record_index(uint32_t v, uint32_t table, uint32_t size, int32_t count)
{
    if (v == 0 || v == 0xffffffffu || !readable(table)) return -1;
    if (v >= table && v < table + size * (uint32_t)count && (v - table) % size == 0) return (int32_t)((v - table) / size);
    return -1;
}

/* Fallback when the database lacks the venue by every name. */
static int national_stadium_of_city(const char *city, char *nation_name, size_t n)
{
    uint32_t ct = rd32(g_mem, CITIES), nt = rd32(g_mem, NATIONS);
    int32_t cities = (int32_t)rd32(g_mem, CITY_COUNT), nations = (int32_t)rd32(g_mem, NATION_COUNT);
    int32_t stadiums = (int32_t)rd32(g_mem, STADIUM_COUNT);
    if (!readable(ct) || !readable(nt)) return -1;
    for (int32_t i = 0; i < cities && i < 100000; i++) {
        char rec[32];
        snprintf(rec, sizeof rec, "%.27s", season_english_field(ct + CITY_SIZE * (uint32_t)i, 4));
        if (strlen(rec) != strlen(city) || !same_name(city, rec, strlen(city))) continue;
        int32_t nation = record_index(rd32(g_mem, ct + CITY_SIZE * (uint32_t)i + 0x1f), nt, NATION_SIZE, nations);
        if (nation < 0) continue;
        int32_t id = record_index(rd32(g_mem, nt + NATION_SIZE * (uint32_t)nation + 0x80), rd32(g_mem, STADIUMS),
                                  STADIUM_SIZE, stadiums);
        if (id < 0) continue;
        snprintf(nation_name, n, "%.51s", season_english_field(nt + NATION_SIZE * (uint32_t)nation, 4));
        return id;
    }
    return -1;
}

static int stadium_of_row(const char *name)
{
    int id = find_stadium(name, strlen(name));
    const char *open = strchr(name, '(');
    if (id < 0 && open) id = find_stadium(name, (size_t)(open - name));
    if (id < 0 && open && strchr(open, ')')) id = find_stadium(open + 1, (size_t)(strchr(open, ')') - open - 1));
    return id;
}

/* The weekday of a date, 0 Monday to 6 Sunday (the game's weekdays: 2 Wednesday, 3 Thursday, 4 Friday, seen in
 * season_uefa_qual.c), month 0 to 11. */
static int weekday_of(int year, int month, int day)
{
    static const int t[12] = {0, 3, 2, 5, 0, 3, 5, 1, 4, 6, 2, 4};
    int y = year - (month < 2);
    int sunday0 = (y + y / 4 - y / 100 + y / 400 + t[month] + day) % 7;     /* 0 Sunday */
    return (sunday0 + 6) % 7;
}

void o_0057a3c0(void);

RT_WRAP(0057a3c0, super_cup_round_table)
{
    uint32_t cup = cpu.ecx;
    /* Slice 28 part b: the Finalissima object of this class has its own round (season_gold_cup.c). */
    if (season_finalissima_round_table(o_0057a3c0)) return;
    o_0057a3c0();
    if (rt_unwinding || !readable(cup)) return;
    uint32_t t = cpu.eax;
    uint32_t year = (uint32_t)(int16_t)rd16(g_mem, cup + 0x40);
    const SeasonUefa *r = season_uefa_row((int)year);
    if (!readable(t) || !r || !r->sc_city || r->sc_day <= 0 || rd32(g_mem, t + 0x13) != VENUE_MONACO) return;
    uint32_t venue = VENUE_MONACO;
    const char *sc_stadium = r->sc_stadium, *sc_city = r->sc_city;
    season_uefa_super_cup_venue((int)year, &sc_stadium, &sc_city);    /* after the table: a drawn venue */
    if (strcmp(sc_city, "Monaco")) {
        int id = stadium_of_row(sc_stadium);
        char nation[52] = "";
        int fallback = 0;
        if (id < 0) {
            id = national_stadium_of_city(sc_city, nation, sizeof nation);
            fallback = id >= 0;
        }
        if (id >= 0) {
            uint32_t table = rd32(g_mem, STADIUMS);
            venue = VENUE_STADIUM;
            wr32(g_mem, cup + 0x24, (uint32_t)id);
            fprintf(stderr, "recomp: uefa: Super Cup %u at %s, %s (stadium %d)\n", year,
                    fallback ? win_str(table + STADIUM_SIZE * (uint32_t)id + 4) : sc_stadium, sc_city, id);
            if (fallback)
                fprintf(stderr, "recomp: uefa: Super Cup %u: no stadium %s in the database; the national stadium of %s\n",
                        year, sc_stadium, nation);
        } else {
            fprintf(stderr, "recomp: uefa: Super Cup %u: no stadium %s in the database; the original's venue\n", year,
                    sc_stadium);
        }
    }
    /* Slice 24: no extra time from 2023 (the row's "penalties after 90 minutes"). */
    if (!r->sc_extra_time) {
        wr16(g_mem, t + 0xd, (uint16_t)((rd16(g_mem, t + 0xd) & ~0x83u) | 0x1u));
        fprintf(stderr, "recomp: uefa: Super Cup %u: penalties after 90 minutes\n", year);
    }
    /* The weekday of the real date, so the date function (0x549f70 from 0x521ed3), which moves a match to the nearest
     * day of the round's weekday, keeps the real day (the original passes 4, a Friday, at 0x57a48d). */
    Cpu saved = cpu;
    uint32_t m[9] = {t, 0, (uint32_t)r->sc_day, (uint32_t)r->sc_month, 0, (uint32_t)weekday_of((int)year, r->sc_month,
                     r->sc_day), 2, year, venue};
    rt_callback(F_MATCH_DATE, 9, m);
    if (rt_unwinding) return;
    cpu = saved;
}
