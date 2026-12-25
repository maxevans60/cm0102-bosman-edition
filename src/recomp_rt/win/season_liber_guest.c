/* A Copa Libertadores winner from outside CONMEBOL (item 219, lead decision of 11 November 2026). */
#include "win.h"
#include "season.h"
#include "season_liber_guest.h"
#include "season_names.h"

#include <stdio.h>

#define CONT_SOUTH_AMERICA 0x9cfa1cu    /* the continent id of South America (0x4c41c2) */
#define CLUB_NATION 0x53u
#define NATION_CONTINENT 0x71u
#define FIX_HOME 0x1cu
#define FIX_AWAY 0x20u
#define TODAY_YEAR 0xae2c92u
#define HISTORY 0xae23d4u               /* rows of 0x1a: +4 record, +8 year, +0xa winner, +0xe runner-up */
#define HISTORY_COUNT 0xae237cu
#define HISTORY_ROW 0x1au

static int in_game(uint32_t p) { return p >= 0x10000u && p < 0xfff00000u; }

/* 1: of a CONMEBOL nation, 0: of another continent, -1: no nation or continent. */
static int conmebol_side(uint32_t club)
{
    uint32_t nat = in_game(club) ? rd32(g_mem, club + CLUB_NATION) : 0;
    uint32_t cont = in_game(nat) ? rd32(g_mem, nat + NATION_CONTINENT) : 0;
    if (!in_game(cont)) return -1;
    return rd32(g_mem, cont) == rd32(g_mem, CONT_SOUTH_AMERICA);
}

int season_liber_conmebol(uint32_t club) { return conmebol_side(club) == 1; }

int season_liber_rule_on(void) { return season_code_on() && season_changing_rules(); }

int season_liber_guest(uint32_t club) { return season_liber_rule_on() && conmebol_side(club) == 0; }

uint32_t season_liber_latest(uint32_t rec, int place)
{
    uint32_t rows = rd32(g_mem, HISTORY), best = 0;
    int32_t count = (int32_t)rd32(g_mem, HISTORY_COUNT);
    int best_year = -100000;
    for (int32_t i = 0; rec && in_game(rows) && i < count && i < 1000000; i++) {
        uint32_t row = rows + (uint32_t)i * HISTORY_ROW;
        int year = (int16_t)rd16(g_mem, row + 8u);
        if (rd32(g_mem, row + 4u) != rec || year < best_year) continue;
        best = rd32(g_mem, row + 0xau + 4u * (uint32_t)place);
        best_year = year;
    }
    return in_game(best) ? best : 0;
}

void season_liber_guest_log(const char *cup, int year, uint32_t guest, uint32_t club)
{
    /* A picker can run more than once for an edition (season_club_cups.c, the day before the first draw): one line
     * for each cup, year, guest and club. */
    static struct { const char *cup; int year; uint32_t guest, club; } seen[16];
    static int next;
    for (int i = 0; i < 16; i++)
        if (seen[i].cup == cup && seen[i].year == year && seen[i].guest == guest && seen[i].club == club) return;
    seen[next].cup = cup, seen[next].year = year, seen[next].guest = guest, seen[next].club = club;
    next = (next + 1) % 16;
    uint32_t nat = rd32(g_mem, guest + CLUB_NATION);
    fprintf(stderr, "recomp: libertadores guest: %s %d: the winner %.40s (%.30s) is not a CONMEBOL club, so %.40s "
                    "takes CONMEBOL's place\n", cup, year, win_str(guest + 4u), in_game(nat) ? win_str(nat + 4u) : "?",
            in_game(club) ? win_str(club + 4u) : "no club");
}

/* The Intercontinental Cup. 0x86a800. */
void o_0086a800(void);

RT_WRAP(0086a800, liber_final_winner)
{
    uint32_t ret = rd32(g_mem, cpu.esp), club = rt_arg(0), fixture = rt_arg(1);
    o_0086a800();
    if (rt_unwinding || ret != 0x004c41a0u || cpu.edi != club || !in_game(fixture) || !season_liber_guest(club))
        return;
    uint32_t home = rd32(g_mem, fixture + FIX_HOME), away = rd32(g_mem, fixture + FIX_AWAY);
    uint32_t other = home == club ? away : away == club ? home : 0;
    int year = (int16_t)rd16(g_mem, TODAY_YEAR);
    if (!season_liber_conmebol(other)) {
        season_liber_guest_log("Intercontinental Cup", year, club, 0);
        return;
    }
    cpu.edi = other;
    season_liber_guest_log("Intercontinental Cup", year, club, other);
}
