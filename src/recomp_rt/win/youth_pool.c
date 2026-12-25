/* The youth pool of every nation (0.6.2 slice 20, open item 52). */
#include "win.h"
#include "youth_pool.h"
#include "season_records.h"
#include "regen_rules.h"
#include "regen_rules_game.h"
#include "real_players.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define STAFF_TABLE 0xae23bcu       /* the staff table, 0x6e bytes a staff */
#define STAFF_COUNT 0xae2364u
#define STAFF_SIZE 0x6eu
#define NATION_TABLE 0xae23a8u      /* the nation table, 0x122 bytes a nation (the nation id is its row) */
#define NATION_COUNT 0xae2350u
#define NATION_SIZE 0x122u
#define GAME_DATE 0xae2c90u         /* s16 day of the year from 0, then the u16 year */
#define MAX_NATIONS 1024

static int counted;                 /* the counts hold for this call of 0x7a65d0 */
static int players[MAX_NATIONS], under_20[MAX_NATIONS], under_21[MAX_NATIONS], under_22[MAX_NATIONS],
    under_23[MAX_NATIONS];

void o_007a65d0(void);
void o_007abac0(void);

typedef struct {
    uint32_t nations;               /* the nation table */
    int count;                      /* nations, at most MAX_NATIONS */
    int day, year;                  /* the game date */
} Now;

static Now now(void)
{
    Now t = {rd32(g_mem, NATION_TABLE), (int)rd32(g_mem, NATION_COUNT), (int16_t)rd16(g_mem, GAME_DATE),
             (int)rd16(g_mem, GAME_DATE + 2)};
    if (t.count > MAX_NATIONS) t.count = MAX_NATIONS;
    return t;
}

/* One staff: its nation row and its age, or -1 for a staff with no player data or no nation. */
static int staff_nation(const Now *t, uint32_t s, int *age)
{
    uint32_t n = rd32(g_mem, s + 0x1a);
    if (!rd32(g_mem, s + 0x61) || !n || n < t->nations || (n - t->nations) % NATION_SIZE) return -1;
    int row = (int)((n - t->nations) / NATION_SIZE);
    if (row >= t->count) return -1;
    *age = youth_pool_age(t->year, t->day, (int16_t)rd16(g_mem, s + 0x12), (int16_t)rd16(g_mem, s + 0x10));
    return row;
}

static void add(const Now *t, uint32_t s, int step)
{
    int age, row = staff_nation(t, s, &age);
    if (row < 0) return;
    players[row] += step;
    under_20[row] += step * (age < 20);
    under_21[row] += step * (age < 21);
    under_22[row] += step * (age < 22);
    under_23[row] += step * (age < 23);
}

static void count_all(const Now *t)
{
    memset(players, 0, sizeof players);
    memset(under_20, 0, sizeof under_20);
    memset(under_21, 0, sizeof under_21);
    memset(under_22, 0, sizeof under_22);
    memset(under_23, 0, sizeof under_23);
    uint32_t staff = rd32(g_mem, STAFF_TABLE);
    int n = (int)rd32(g_mem, STAFF_COUNT);
    for (int i = 0; staff && i < n; i++) add(t, staff + (uint32_t)i * STAFF_SIZE, 1);
    counted = 1;
}

/* The nation with a continent that runs out first: the most players, then the lowest row. -1 for none. */
static int runs_out(const Now *t, int except)
{
    int best = -1;
    for (int n = 0; n < t->count; n++) {
        if (n == except || !rd32(g_mem, t->nations + (uint32_t)n * NATION_SIZE + 0x71)) continue;
        if (youth_pool_runs_out(players[n], under_20[n], under_22[n]) && (best < 0 || players[n] > players[best]))
            best = n;
    }
    return best;
}

static void log_act(const Now *t, const char *what, int nation)
{
    if (!getenv("RECOMP_YOUTH_LOG")) return;
    char name[52];
    memcpy(name, g_mem + t->nations + (uint32_t)nation * NATION_SIZE + 4, 51);
    name[51] = 0;
    fprintf(stderr, "recomp: youth pool: %d/%d %s %s: %d players, %d under 21, %d under 23, %d under 20, "
            "%d under 22\n", t->day, t->year, what, name,
            players[nation], under_21[nation], under_23[nation], under_20[nation], under_22[nation]);
}

/* RECOMP_YOUTH_LOG: a new player who gets a club of another nation (staff +0x39 club, club +0x53 nation), as the
 * Welsh and Irish new players of Guiseley (youth_club_lists.c, open item 262). */
static void log_club(const Now *t, uint32_t slot)
{
    if (rt_unwinding || !getenv("RECOMP_YOUTH_LOG")) return;
    uint32_t club = rd32(g_mem, slot + 0x39), nation = rd32(g_mem, slot + 0x1a);
    if (!club || !nation) return;
    uint32_t home = rd32(g_mem, club + 0x53);
    if (!home || home == nation) return;
    fprintf(stderr, "recomp: youth pool: %d/%d new player of %.30s joins %.40s of %.30s\n", t->day, t->year,
            win_str(nation + 4), win_str(club + 4), win_str(home + 4));
}

/* PLAYER_REGEN::process_regen_queue 0x7a65d0, thiscall, no arguments. */
RT_WRAP(007a65d0, youth_pool_regen_queue)
{
    counted = 0;
    uint32_t self = cpu.ecx;
    o_007a65d0();
    real_players_test_day(self);                    /* nothing without the test aid RECOMP_REAL_PLAYERS_NOW */
    season_records_top_up();                        /* nothing with the rule option fill_small_squads off */
    officials_renew_day();
    counted = 0;
}

/* PLAYER_REGEN::regenerate_as_youth_player 0x7abac0, thiscall (ret 4), the staff slot on the stack. */
RT_WRAP(007abac0, youth_pool_new_player)
{
    Now t = now();
    uint32_t self = cpu.ecx, slot = rt_arg(0);
    uint32_t pool = rd32(g_mem, self + 0x3c), pool_count = rd32(g_mem, self + 0x40);
    int nation = pool && pool_count && t.nations ? (int)rd32(g_mem, pool + 4) : -1;
    if (nation < 0 || nation >= t.count) {
        o_007abac0();
        return;
    }
    if (!counted) count_all(&t);
    add(&t, slot, -1);                              /* the old player of the slot leaves the counts */
    uint32_t rec = t.nations + (uint32_t)nation * NATION_SIZE;
    int needs = youth_pool_short(players[nation], under_21[nation], under_23[nation]) ||
                youth_pool_runs_out(players[nation], under_20[nation], under_22[nation]);
    int target = nation, young = needs && youth_pool_older_rule(g_mem[rec + 0x11c], (int)rd32(g_mem, rec + 0x88));
    if (young) log_act(&t, "young", nation);
    else if (!needs && (target = runs_out(&t, nation)) >= 0) {   /* a nation in need keeps its new player */
        young = 1;
        log_act(&t, "new player for", target);
    } else target = nation;
    /* 0.8.0 slice 33: a real new player, unless this one keeps a nation from an empty youth pool. */
    RealNew real = {.list = -1};
    if (!young && !needs) real = real_players_pick();
    if (real.list >= 0) target = real.nation;
    int strong = real.list >= 0 || needs || target != nation ? -1 : regen_strong_nation(pool, rec);  /* before any change */
    if (rt_unwinding) return;
    if (strong >= 0) target = strong;
    uint32_t id = rd32(g_mem, pool), old_nation = rd32(g_mem, pool + 4), old_second = rd32(g_mem, pool + 8);
    uint32_t trec = t.nations + (uint32_t)target * NATION_SIZE, start_players = rd32(g_mem, trec + 0x88);
    if (target != nation) {
        wr32(g_mem, pool + 4, (uint32_t)target);
        wr32(g_mem, pool + 8, 0);
    }
    if (real.list >= 0) wr32(g_mem, pool + 8, real.nation2 ? rd32(g_mem, real.nation2) : 0);
    if ((young || real.list >= 0) && (int)start_players <= YOUTH_POOL_OLDER_MAX)    /* he keeps the nation (0x7abcd7) */
        wr32(g_mem, trec + 0x88, YOUTH_POOL_OLDER_MAX + 1);
    regen_set_age_nation(strong >= 0 ? rec : 0);
    char replaced[60] = "";
    if (real.list >= 0) {      /* the record still holds the retired player */
        uint32_t common = rd32(g_mem, slot + 0xc), first = rd32(g_mem, slot + 4), second = rd32(g_mem, slot + 8);
        if (common && g_mem[common]) snprintf(replaced, sizeof replaced, "%s", (const char *)(g_mem + common));
        else snprintf(replaced, sizeof replaced, "%s %s", first ? (const char *)(g_mem + first) : "",
                      second ? (const char *)(g_mem + second) : "");
        real_players_in_call(1);
    }
    o_007abac0();
    real_players_in_call(0);
    regen_set_age_nation(0);
    if (!rt_unwinding) regen_new_player(slot, id);  /* 0.8.0: the regen fixes */
    if (!rt_unwinding && real.list >= 0 && rd32(g_mem, self + 0x40) + 1 == pool_count)     /* it made the new player */
        real_players_enter(self, slot, &real, replaced);
    log_club(&t, slot);
    /* No return on rt_unwinding here: +0x88 and the pool entry must go back in every case. */
    add(&t, slot, 1);
    wr32(g_mem, trec + 0x88, start_players);
    if ((target != nation || real.list >= 0) && rd32(g_mem, self + 0x3c) == pool && rd32(g_mem, self + 0x40) == pool_count &&
        rd32(g_mem, pool) == id) {                  /* it returned before it took the entry (0x7abae6, 0x7abaf1) */
        wr32(g_mem, pool + 4, old_nation);
        wr32(g_mem, pool + 8, old_second);
    }
}
