/* The OFC Nations Cup of 8 teams (0.6.2 open item 45). */
#include "win.h"
#include "season_intl.h"
#include "season_nat_qual.h"          /* 0.7.4 slice 28c: the qualifying rounds */
#include "season_shape.h"
#include "season_uefa_days.h"         /* season_day_of_year */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define OFC_VTABLE 0x96e0ccu
#define NATIONS 0xae23a8u               /* nation records, 0x122 bytes */
#define NATION_COUNT 0xae2350u
#define NATION_SIZE 0x122u
#define NATION_NAME 0x4u
#define NATION_CONTINENT 0x71u          /* continent record, its +0 the continent id */
#define NATION_REPUTATION 0x8eu         /* s16 (season_intl.c ofc_australia) */
#define CONTINENT_OCEANIA 0x9cfa18u     /* 0x799ef9 */
#define CLUB_REPUTATION 0x80u           /* s16: the field of the sort compare 0x4b07d0 (0x4b07f0) */

#define GAME_MALLOC 0x00944e46u         /* malloc, cdecl (size) */
#define GAME_FREE 0x009452cau           /* free, cdecl (block) */
#define GAME_QSORT 0x00945333u          /* qsort, cdecl (base, count, size, compare) */
#define CLUB_COMPARE 0x004b07d0u        /* compare of club pointers (0x79a3ff) */
#define ROUND_SLOT 0x0068a1c0u          /* league_round_set_match_slot, cdecl (rounds, round, slot 0 to 7, weekday,
                                         * kind, option, flag): flag at round
                                         * * 0x41 + slot * 7 + 5, weekday +9,
                                         * kind +0xa, option +0xb
                                         * (0x68a382..0x68a3c9). */
#define ROUND_SIZE 0x41u
#define GROUP_DAYS 3                    /* 0x798bc8 */
#define NATIONAL_TEAM 0x0053b3d0u       /* national team club of a nation record, cdecl (nation) */
#define SET_FINAL_POSITION 0x004a2540u  /* Comp_Stats::set_club_final_position, thiscall (club, position) */

#define TEAMS_OF 0xeeu                  /* team pointers, 4 bytes each */
#define TEAM_COUNT 0xf2u                /* word (0x799e42) */
#define GROUP_ROWS 0x3eu                /* word: the rows of group A's table (0x7995ae) */
#define GROUP_A_ROUNDS 0xbau            /* group A's template (set_up_rules 0x799747, freed at 0x7998ff) */

#define STAGES 0xcu                     /* the stage array (8 bytes at 0x798987) */
#define STAGE_COUNT 0x2cu               /* 2 at 0x798980 */
#define MEETINGS 0x3cu                  /* s16: the times each pair meets (1 at 0x7996d2); the League scheduler makes
                                         * rows - 1 rounds that many times
                                         * (0x683ac9..0x683ad3). */
#define DRAW_DAY 0xb6u                  /* s16 day of the year (0x79971e) */
#define DRAW_OFFSET 0xb8u               /* s16 year offset from +0x40 (0x799739) */
#define TEAM_MATCHES 0xa7u              /* s16: the matches of each team, -1 until worked out (League ctor 0x682263) */
#define ROUNDS 0xa9u                    /* s16: the days of group A's template (set_up_rules 0x799740) */
#define GAME_DATE 0xae2c90u             /* s16 day of the year, s16 year */
#define KEY_NEW_ZEALAND 0x9cf3f4u       /* key nation id (0x799fc1) */
#define LEAGUE_HONOURS 0x00684640u      /* League::record_season_honours, thiscall () */

#define GAME_NEW 0x00944cf1u            /* operator new, cdecl (size) (0x799d0c) */
#define CUP_STAGE_NEW 0x00522e00u       /* Cup_Stage ctor, thiscall, 15 arguments (ret 0x3c at 0x5230b9) */
#define CUP_START 0x0051c800u           /* Cup::set_up_round, thiscall (0) (0x799e09) */
#define TABLE_ROW 0x006826d0u           /* League::get_table_row, thiscall (row): the row, +0 the club (0x799cb7) */
#define CUP_FIRST_DATE 0x00521e60u      /* cdecl (rec, round, day, month0, year offset, weekday, year) */
#define CUP_LAST_DATE 0x00521eb0u       /* cdecl (rec, round, day, month0, year offset, weekday, x, year, y) */
#define CUP_ROUND_SIZE 0x68u            /* knockout round record (season_cups.h) */
#define CURRENT_STAGE 0x30u             /* the last stage in play, -1 before group B (0x799c1d, 0x799947) */

#define TEAMS 8
#define GROUP 4
#define ONE_GROUP 4                     /* the edition of one group, home and away (2008) */
#define ONE_GROUP_DAYS 6
#define SIX 6                           /* the edition of one group of 6 and a final of two legs (2004) */
#define SIX_DAYS 5

static int logging(void)
{
    static int on = -1;
    if (on < 0) {
        const char *v = getenv("RECOMP_SEASON_INTL_LOG");
        on = v && *v == '1';
    }
    return on;
}

static int readable(uint32_t p) { return p >= 0x10000u && p < 0xfff00000u; }

static uint32_t call_cdecl(uint32_t fn, int nargs, const uint32_t *args)
{
    Cpu saved = cpu;
    uint32_t r = rt_callback(fn, nargs, args);
    if (!rt_unwinding) cpu = saved;
    return r;
}

static uint32_t call_this(uint32_t fn, uint32_t self, int nargs, const uint32_t *args)
{
    Cpu saved = cpu;
    cpu.ecx = self;
    uint32_t r = rt_callback(fn, nargs, args);
    if (!rt_unwinding) cpu = saved;
    return r;
}

static uint32_t game_malloc(uint32_t size)
{
    uint32_t a[1] = {size};
    uint32_t p = call_cdecl(GAME_MALLOC, 1, a);
    if (readable(p)) memset(g_mem + p, 0, size);
    return readable(p) ? p : 0;
}

static void game_free(uint32_t p)
{
    uint32_t a[1] = {p};
    if (p) call_cdecl(GAME_FREE, 1, a);
}

static int year_of(uint32_t self) { return (int16_t)rd16(g_mem, self + 0x40u); }

static int is_ofc(uint32_t self) { return readable(self) && rd32(g_mem, self) == OFC_VTABLE; }

/* 1 when the class holds a drawn edition of 8 teams (the count that season_intl_ofc_draw wrote). */
static int drawn8(uint32_t self) { return is_ofc(self) && (int16_t)rd16(g_mem, self + TEAM_COUNT) == TEAMS; }

/* 1 when the class holds a drawn edition of one group of 4 (the count that season_intl_ofc_draw wrote). */
static int drawn4(uint32_t self) { return is_ofc(self) && (int16_t)rd16(g_mem, self + TEAM_COUNT) == ONE_GROUP; }

/* 1 for the edition of one group, home and away, in a season game (the table's 2008). */
static int one_group(uint32_t self)
{
    if (!season_intl_on() || !is_ofc(self)) return 0;
    const SeasonIntlEdition *e = season_intl_rule_edition("oceania_nations", year_of(self));
    return e && e->teams == ONE_GROUP;
}

/* Test switch RECOMP_TEST_OFC_OLD_SETUP=1. */
static int test_old_setup(void)
{
    static int on = -1;
    if (on < 0) {
        const char *v = getenv("RECOMP_TEST_OFC_OLD_SETUP");
        on = v && *v == '1';
        if (on) fprintf(stderr, "recomp: season intl: test: the OFC Nations Cup of one group is set up as before 0.7.0\n");
    }
    return on;
}

/* 1 when set_up_rules sets up the edition of one group (the table's 2008 in a season game). */
static int one_group_setup(uint32_t self) { return one_group(self) && !test_old_setup(); }

/* 1 when the class holds the edition of one group as this build sets it up (+0x2c 0, season_intl_ofc_rules). */
static int one_staged(uint32_t self) { return one_group(self) && rd32(g_mem, self + STAGE_COUNT) == 0; }

/* 1 for the edition of one group of 6 and a final of two legs, in a season game (the table's 2004). */
static int six_group(uint32_t self)
{
    if (!season_intl_on() || !is_ofc(self)) return 0;
    const SeasonIntlEdition *e = season_intl_rule_edition("oceania_nations", year_of(self));
    return e && e->teams == SIX;
}

/* 1 when the class holds that edition as this build sets it up (+0x2c 1, season_intl_ofc_rules). */
static int six_staged(uint32_t self) { return six_group(self) && rd32(g_mem, self + STAGE_COUNT) == 1; }

/* 1 on the draw day of that edition, while +0xf2 holds the 6 drawn teams. */
static int drawn6(uint32_t self) { return six_staged(self) && (int16_t)rd16(g_mem, self + TEAM_COUNT) == SIX; }

/* ---- The draw ---- */

static int nation_count(void) { return (int)rd32(g_mem, NATION_COUNT); }
static uint32_t nation_at(int id) { return rd32(g_mem, NATIONS) + (uint32_t)id * NATION_SIZE; }

static uint32_t continent_of(uint32_t nation)
{
    uint32_t c = rd32(g_mem, nation + NATION_CONTINENT);
    return readable(c) ? rd32(g_mem, c) : 0xffffffffu;
}

static uint32_t team_nation(uint32_t club) { return readable(club) ? rd32(g_mem, club + 0x53u) : 0; }

static int nation_in(const uint32_t *teams, int n, uint32_t nation)
{
    for (int k = 0; k < n; k++)
        if (team_nation(teams[k]) == nation) return 1;
    return 0;
}

/* The national team of the Oceania nation with the highest reputation that is not in yet, or 0. */
static uint32_t strongest(const uint32_t *teams, int n)
{
    uint32_t best = 0, oceania = rd32(g_mem, CONTINENT_OCEANIA);
    int best_rep = -100000;
    for (int id = 0; id < nation_count(); id++) {
        uint32_t nation = nation_at(id);
        int rep = (int16_t)rd16(g_mem, nation + NATION_REPUTATION);
        if (rep <= best_rep || continent_of(nation) != oceania || nation_in(teams, n, nation)) continue;
        uint32_t a[1] = {nation};
        uint32_t club = call_cdecl(NATIONAL_TEAM, 1, a);
        if (rt_unwinding) return 0;
        if (team_nation(club) != nation) continue;
        best = club;
        best_rep = rep;
    }
    return best;
}

static void second_slots(uint32_t rounds);
static int split_draw(uint32_t self, uint32_t teams[TEAMS], uint32_t *first, uint32_t *second);
static uint32_t kept[2];                /* the teams of the qualifying places of the draw (ofc_hosts keeps them) */
static int n_kept;

static int club_reputation(uint32_t club) { return readable(club) ? (int16_t)rd16(g_mem, club + CLUB_REPUTATION) : 0; }

/* After the original's draw of 6 (and the Australia swap of season_intl.c), before the hosts come in: for an edition
 * of 8 the block at +0xee becomes 8 teams, group A in places 0 to 3 and group B in 4 to 7. */
static void draw_one_group(uint32_t self, uint32_t six);

/* The edition of 2016 has no third-place match (int-continental-164 and the edition's page, whose box has no third
 * place; the others have one). */
#define NO_THIRD_PLACE 2016

/* The form that the draw made, for the format-row check. */
static void note_form(uint32_t self)
{
    int n = (int16_t)rd16(g_mem, self + TEAM_COUNT), y = year_of(self);
    const char *form = n == TEAMS ? (y == NO_THIRD_PLACE ? "G2x4m1|K2x1|K1x1" : "G2x4m1|K2x1|K1x1l&K1x1")
                       : n == ONE_GROUP && (int16_t)rd16(g_mem, self + MEETINGS) == 2 ? "G1x4m2"
                       : n == SIX && six_staged(self) ? "G1x6m1|K1x2" : "G2x3m1|K2x1|K1x1l&K1x1";
    char qual[96], text[160];
    season_nat_qual_form(0, y, qual, sizeof qual);          /* slice 28c: the qualifying that this game played */
    if (rt_unwinding) return;
    snprintf(text, sizeof text, "%s%s", qual, form);
    season_shape_form(self, y - 1, text);
    season_shape_form(self, y, text);
}

/* 0.7.4 slice 28c (C35): the first two of each group of the first round (2004) with Australia and New Zealand, which
 * the original's six hold. */
static void draw_six(uint32_t self, uint32_t six)
{
    uint32_t won[4], team[SIX];
    int n = 0;
    if (season_nat_qual_winners(0, year_of(self), won, 4) != 4 || rt_unwinding) return;
    for (int k = 0; k < SIX; k++) {
        uint32_t t = rd32(g_mem, six + 4u * (uint32_t)k), nation = team_nation(t);
        int32_t id = readable(nation) ? (int32_t)rd32(g_mem, nation) : -1;
        if (readable(t) && (id == (int32_t)rd32(g_mem, 0x9cf224u) || id == (int32_t)rd32(g_mem, KEY_NEW_ZEALAND))) team[n++] = t;
    }
    if (n != 2) return;
    for (int k = 0; k < 4; k++) team[n++] = won[k];
    for (int k = 0; k < SIX; k++) wr32(g_mem, six + 4u * (uint32_t)k, team[k]);
    if (logging())
        fprintf(stderr, "recomp: season intl: oceania_nations %d: the group of 6 holds the qualifying winners %s, %s, %s, %s\n",
                year_of(self), win_str(team_nation(won[0]) + NATION_NAME), win_str(team_nation(won[1]) + NATION_NAME),
                win_str(team_nation(won[2]) + NATION_NAME), win_str(team_nation(won[3]) + NATION_NAME));
}

static void ofc_draw(uint32_t self);

void season_intl_ofc_draw(uint32_t self)
{
    ofc_draw(self);
    if (!rt_unwinding && season_intl_on() && is_ofc(self)) note_form(self);
}

static void ofc_draw(uint32_t self)
{
    if (!season_intl_on() || !is_ofc(self)) return;
    const SeasonIntlEdition *e = season_intl_rule_edition("oceania_nations", year_of(self));
    uint32_t six = rd32(g_mem, self + TEAMS_OF);
    n_kept = 0;
    if (one_staged(self) && readable(six) && (int16_t)rd16(g_mem, self + TEAM_COUNT) == 6) {
        draw_one_group(self, six);
        return;
    }
    if (six_staged(self) && readable(six) && (int16_t)rd16(g_mem, self + TEAM_COUNT) == SIX) {
        draw_six(self, six);
        return;
    }
    if (!e || e->teams != TEAMS || !readable(six) || (int16_t)rd16(g_mem, self + TEAM_COUNT) != 6) return;
    uint32_t teams[TEAMS] = {0};
    for (int k = 0; k < 6; k++) teams[k < 3 ? k : k + 1] = rd32(g_mem, six + 4u * (uint32_t)k);
    uint32_t first = 0, second = 0;
    if (!split_draw(self, teams, &first, &second)) {
        if (rt_unwinding) return;
        first = strongest(teams, TEAMS);
        if (rt_unwinding) return;
        teams[3] = first;                               /* so that the second pick leaves it out */
        second = first ? strongest(teams, TEAMS) : 0;
    }
    if (rt_unwinding) return;
    if (!second) {
        fprintf(stderr, "recomp: season intl: oceania_nations %d: no two more Oceania nations, 6 teams play\n",
                year_of(self));
        return;
    }
    int a_weaker = club_reputation(teams[0]) <= club_reputation(teams[4]);
    teams[3] = a_weaker ? first : second;
    teams[7] = a_weaker ? second : first;
    uint32_t list = game_malloc(4u * TEAMS);
    if (rt_unwinding || !list) return;
    for (int k = 0; k < TEAMS; k++) wr32(g_mem, list + 4u * (uint32_t)k, teams[k]);
    game_free(six);
    if (rt_unwinding) return;
    wr32(g_mem, self + TEAMS_OF, list);
    wr16(g_mem, self + TEAM_COUNT, TEAMS);
    second_slots(rd32(g_mem, self + GROUP_A_ROUNDS));
    if (rt_unwinding) return;
    if (logging())
        fprintf(stderr, "recomp: season intl: oceania_nations %d: 8 teams, %s and %s added\n", year_of(self),
                win_str(team_nation(first) + NATION_NAME), win_str(team_nation(second) + NATION_NAME));
}

/* The edition of one group. */
static void draw_one_group(uint32_t self, uint32_t six)
{
    uint32_t teams[ONE_GROUP] = {0}, nz = 0;
    int nz_id = (int)rd32(g_mem, KEY_NEW_ZEALAND);
    for (int k = 0; k < 6; k++) {
        uint32_t t = rd32(g_mem, six + 4u * (uint32_t)k);
        if (nz_id >= 0 && nz_id < nation_count() && readable(t) && team_nation(t) == nation_at(nz_id)) nz = t;
    }
    for (int k = 0; k < ONE_GROUP; k++) {
        teams[k] = k == 0 && nz ? nz : strongest(teams, ONE_GROUP);
        if (rt_unwinding) return;
        if (!teams[k]) {
            fprintf(stderr, "recomp: season intl: oceania_nations %d: fewer than 4 Oceania nations, 6 teams play\n",
                    year_of(self));
            return;
        }
    }
    uint32_t list = game_malloc(4u * ONE_GROUP);
    if (rt_unwinding || !list) return;
    for (int k = 0; k < ONE_GROUP; k++) wr32(g_mem, list + 4u * (uint32_t)k, teams[k]);
    game_free(six);
    if (rt_unwinding) return;
    wr32(g_mem, self + TEAMS_OF, list);
    wr16(g_mem, self + TEAM_COUNT, ONE_GROUP);
    if (logging())
        fprintf(stderr, "recomp: season intl: oceania_nations %d: one group of 4: %s, %s, %s, %s\n", year_of(self),
                win_str(team_nation(teams[0]) + NATION_NAME), win_str(team_nation(teams[1]) + NATION_NAME),
                win_str(team_nation(teams[2]) + NATION_NAME), win_str(team_nation(teams[3]) + NATION_NAME));
}

/* ---- The direct and qualifying places of an edition of 8. */

#define FIFA_HOLDER 0xb74318u           /* +0x1c: FIFA_RANKINGS * (0x49c248, 0x49c253) */
#define FIFA_RECORD 0x2cu               /* a record a nation id (0x58e1a6..0x58e1ae) */
#define FIFA_POSITION 0x10u             /* s16, 1 the best (0x58de73) */
#define NO_POSITION 30000

static const struct {
    int year, places;
} splits[] = {{2002, 2}, {2012, 1}, {2016, 1}, {2024, 1}};

/* The qualifying places of the finals of `year`. */
static int split_of(int year)
{
    const SeasonIntlEdition *e = season_intl_rule_edition("oceania_nations", year);
    int places = 0, from = 0;
    if (!e || e->teams != TEAMS) return 0;
    for (size_t i = 0; i < sizeof splits / sizeof splits[0]; i++)
        if (splits[i].year <= e->year && splits[i].year > from) from = splits[i].year, places = splits[i].places;
    return places;
}

static int fifa_position(int id)
{
    uint32_t holder = rd32(g_mem, FIFA_HOLDER), rankings = readable(holder) ? rd32(g_mem, holder + 0x1cu) : 0;
    uint32_t table = readable(rankings) ? rd32(g_mem, rankings) : 0;
    uint32_t at = readable(table) ? table + (uint32_t)id * FIFA_RECORD + FIFA_POSITION : 0;
    if (!readable(at)) return NO_POSITION;
    int pos = (int16_t)rd16(g_mem, at);
    return pos > 0 ? pos : NO_POSITION;
}

typedef struct {
    uint32_t team;
    int position, rep, id, host;
} Ranked;

static int ranked_compare(const void *a, const void *b)
{
    const Ranked *x = a, *y = b;
    if (x->position != y->position) return x->position - y->position;
    if (x->rep != y->rep) return y->rep - x->rep;
    return x->id - y->id;
}

static int team_in(const uint32_t *list, int n, uint32_t team)
{
    for (int k = 0; k < n; k++)
        if (list[k] && team_nation(list[k]) == team_nation(team)) return 1;
    return 0;
}

/* See above. Gives 0 for an edition with no split, or when the data has fewer than 8 Oceania nations. */
static int split_draw(uint32_t self, uint32_t teams[TEAMS], uint32_t *first, uint32_t *second)
{
    int year = year_of(self), places = split_of(year);
    if (!places) return 0;
    /* The hosts, as ofc_hosts finds them. */
    const SeasonIntlEdition *e = season_intl_edition("oceania_nations", year);
    uint32_t hosts[6], oceania = rd32(g_mem, CONTINENT_OCEANIA);
    int nh = 0;
    char one[128];
    for (const char *p = e && e->hosts ? e->hosts : ""; *p && nh < 6;) {
        size_t len = strcspn(p, ";");
        snprintf(one, sizeof one, "%.*s", (int)len, p);
        p += len;
        if (*p == ';') p++;
        uint32_t t = season_intl_team_named(one);
        if (rt_unwinding) return 0;
        if (t && continent_of(team_nation(t)) == oceania) hosts[nh++] = team_nation(t);
    }
    Ranked list[64];
    int n = 0;
    for (int id = 0; id < nation_count() && n < 64; id++) {
        uint32_t nation = nation_at(id);
        if (continent_of(nation) != oceania) continue;
        uint32_t a[1] = {nation};
        uint32_t club = call_cdecl(NATIONAL_TEAM, 1, a);
        if (rt_unwinding) return 0;
        if (team_nation(club) != nation) continue;
        int host = 0;
        for (int h = 0; h < nh; h++) host |= hosts[h] == nation;
        list[n++] = (Ranked){club, fifa_position(id), (int16_t)rd16(g_mem, nation + NATION_REPUTATION), id, host};
    }
    qsort(list, (size_t)n, sizeof list[0], ranked_compare);
    uint32_t direct[TEAMS], qual[2];
    int nd = 0, nq = 0;
    /* 0.7.4 slice 28c (C35): the qualifying that the game played gives its places, and the nations that did not enter
     * it go straight. */
    uint32_t won[2];
    int nw = season_nat_qual_winners(0, year, won, places);
    if (rt_unwinding) return 0;
    if (nw != places) nw = 0;
    for (int k = 0; k < nw; k++) qual[nq++] = won[k];
    for (int i = 0; i < n; i++)
        if (list[i].host && !team_in(qual, nq, list[i].team)) direct[nd++] = list[i].team;
    for (int pass = nw ? 0 : 1; pass < 2; pass++)
    for (int i = 0; i < n; i++) {
        if (list[i].host || team_in(qual, nw, list[i].team) || (pass && nw && team_in(direct, nd, list[i].team))) continue;
        if (!pass && season_nat_qual_enters(0, year, team_nation(list[i].team))) continue;
        if (nd < TEAMS - places) direct[nd++] = list[i].team;
        else if (nq < places) qual[nq++] = list[i].team;
    }
    if (nd + nq < TEAMS) {
        fprintf(stderr, "recomp: season intl: oceania_nations %d: %d Oceania nations for 8 places\n", year, n);
        return 0;
    }
    /* A team of the six that does not go straight gives its place to the best of those that do. */
    for (int k = 0; k < TEAMS; k++) {
        if (!teams[k] || team_in(direct, nd, teams[k])) continue;
        uint32_t t = 0;
        for (int d = 0; d < nd && !t; d++)
            if (!team_in(teams, TEAMS, direct[d])) t = direct[d];
        if (!t) continue;
        if (logging())
            fprintf(stderr, "recomp: season intl: oceania_nations %d: %s does not go straight, %s does\n", year,
                    win_str(team_nation(teams[k]) + NATION_NAME), win_str(team_nation(t) + NATION_NAME));
        teams[k] = t;
    }
    uint32_t rest = 0;
    for (int d = 0; d < nd && !rest; d++)
        if (!team_in(teams, TEAMS, direct[d])) rest = direct[d];
    *first = places == 2 ? qual[0] : rest;
    *second = places == 2 ? qual[1] : qual[0];
    if (!*first || !*second) return 0;
    for (int k = 0; k < nq; k++) kept[k] = qual[k];
    n_kept = nq;
    if (logging()) {
        fprintf(stderr, "recomp: season intl: oceania_nations %d: straight:", year);
        for (int d = 0; d < nd; d++)
            fprintf(stderr, "%s %s", d ? "," : "", win_str(team_nation(direct[d]) + NATION_NAME));
        fprintf(stderr, "; qualifying places:");
        for (int k = 0; k < nq; k++)
            fprintf(stderr, "%s %s", k ? "," : "", win_str(team_nation(qual[k]) + NATION_NAME));
        fprintf(stderr, "\n");
    }
    return 1;
}

int season_intl_ofc_kept(uint32_t team)
{
    for (int k = 0; k < n_kept; k++)
        if (kept[k] && team_nation(kept[k]) == team_nation(team)) return 1;
    return 0;
}

/* ---- The edition of one group: rules, template, group B, honours ---- */

/* After set_up_rules 0x799690 (the wrap in season_intl.c, inside its date shift, before its late draw): the stage
 * count and the draw date of the edition of one group; the stage count of 2 back for the next edition. */
void season_intl_ofc_rules(uint32_t self)
{
    if (!season_intl_on() || !is_ofc(self)) return;
    /* +0xa7, the matches of each team of the group table. */
    wr16(g_mem, self + TEAM_MATCHES, 0xffffu);
    /* 0.7.4 slice 28c (C35): the draw comes the day after the last match of the qualifying, when that is later than the
     * original's 5 March. */
    long last = season_nat_qual_last_day(0, year_of(self));
    long now = season_intl_abs_day(year_of(self) + (int16_t)rd16(g_mem, self + DRAW_OFFSET), (int16_t)rd16(g_mem, self + DRAW_DAY));
    int qy, qm, qd;
    season_from_abs_day(last + 1, &qy, &qm, &qd);
    if (last && qy == year_of(self) && season_intl_abs_day(qy, season_day_of_year(qy, qm, qd)) > now) {
        wr16(g_mem, self + DRAW_DAY, (uint16_t)season_day_of_year(qy, qm, qd));
        wr16(g_mem, self + DRAW_OFFSET, 0);
    }
    if (one_group_setup(self)) {
        int year = year_of(self);
        wr32(g_mem, self + STAGE_COUNT, 0);
        if ((int16_t)rd16(g_mem, self + ROUNDS) == ONE_GROUP_DAYS) wr16(g_mem, self + MEETINGS, 2);
        wr16(g_mem, self + DRAW_DAY, (uint16_t)season_day_of_year(year - 1, 10, 1));
        wr16(g_mem, self + DRAW_OFFSET, (uint16_t)-1);
        if (logging()) fprintf(stderr, "recomp: season intl: oceania_nations %d: one group, draw 1 October %d\n", year,
                               year - 1);
        return;
    }
    if (six_group(self)) {
        /* One stage, the final, in stage[0] (ofc_advance); the draw date stays the original's. */
        wr32(g_mem, self + STAGE_COUNT, 1);
        if (logging()) fprintf(stderr, "recomp: season intl: oceania_nations %d: one group of 6 and a final\n",
                               year_of(self));
        return;
    }
    if (rd32(g_mem, self + STAGE_COUNT) == 2) return;
    /* After the edition of one group or of the group of 6 (or a load of its save, whose stage array has the saved
     * count, 0 or 1: 0x688e44..0x688e5b). */
    uint32_t stages = game_malloc(8);
    if (rt_unwinding || !stages) return;
    game_free(rd32(g_mem, self + STAGES));
    if (rt_unwinding) return;
    wr32(g_mem, self + STAGES, stages);
    wr32(g_mem, self + STAGE_COUNT, 2);
}

/* A load (intl_loaded, season_intl.c): a save made after such a draw (see one_staged) holds group A's table of 4 rows
 * (+0x3e), +0x2c 2, +0x30 -1 and an empty stage[0]. */
void season_intl_ofc_loaded(uint32_t self)
{
    if (!season_intl_on() || !is_ofc(self) || !one_group(self) || rd32(g_mem, self + STAGE_COUNT) != 2 ||
        (int16_t)rd16(g_mem, self + GROUP_ROWS) != ONE_GROUP || (int32_t)rd32(g_mem, self + CURRENT_STAGE) != -1)
        return;
    uint32_t stages = rd32(g_mem, self + STAGES);
    if (readable(stages) && rd32(g_mem, stages)) return;            /* group B was built: the original's groups */
    wr32(g_mem, self + STAGE_COUNT, 0);
    fprintf(stderr, "recomp: season intl: oceania_nations %d: a group of 4 drawn on the set-up of two groups of 3 (a "
                    "game begun before 0.7.0), now the edition of one group\n", year_of(self));
}

/* The real match days of the edition of one group, the year as an offset from the edition year. */
static const SeasonNlDate one_group_days[] = {
    {17, 11, -1}, {21, 11, -1}, {14, 6, 0}, {21, 6, 0}, {6, 9, 0}, {10, 9, 0}, {15, 10, 0}, {19, 11, 0},
};

/* The template of group A for the edition of one group. */
static int one_group_template(uint32_t self)
{
    uint32_t sp = cpu.esp;
    int stage = (int8_t)rd8(g_mem, sp + 4u);
    if (stage != -1 || !one_group_setup(self)) return 0;
    int year = year_of(self), ty = (int16_t)rd16(g_mem, GAME_DATE + 2), td = (int16_t)rd16(g_mem, GAME_DATE);
    long from = season_intl_abs_day(year - 1, season_day_of_year(year - 1, 10, 1));
    if (ty >= 1900 && season_intl_abs_day(ty, td) > from) from = season_intl_abs_day(ty, td);
    SeasonNlDate days[ONE_GROUP_DAYS];
    int n = 0;
    for (size_t i = 0; i < sizeof one_group_days / sizeof one_group_days[0] && n < ONE_GROUP_DAYS; i++) {
        SeasonNlDate d = one_group_days[i];
        int y = year + d.year;
        if (season_intl_abs_day(y, season_day_of_year(y, d.month, d.day)) >= from + 7) days[n++] = d;
    }
    if (n < ONE_GROUP_DAYS) {
        fprintf(stderr, "recomp: season intl: oceania_nations %d: %d match days to come, the original's template\n",
                year, n);
        return 0;
    }
    uint32_t rec = game_malloc(ONE_GROUP_DAYS * ROUND_SIZE);
    if (rt_unwinding || !rec) return 0;
    uint32_t rounds = rd32(g_mem, sp + 8u), id = rd32(g_mem, sp + 0xcu), flag = rd32(g_mem, sp + 0x10u);
    if (readable(flag)) wr32(g_mem, flag, 1);
    if (readable(rounds)) wr16(g_mem, rounds, ONE_GROUP_DAYS);
    if (readable(id)) wr16(g_mem, id, (uint16_t)(0x3e9 + stage));
    for (int i = 0; i < ONE_GROUP_DAYS && !rt_unwinding; i++) season_nl_league_round(rec, i, days[i], year);
    if (rt_unwinding) return 1;
    if (logging())
        fprintf(stderr, "recomp: season intl: oceania_nations %d: one group, home and away, from %d/%d/%d\n", year,
                days[0].day, days[0].month, year + days[0].year);
    rt_ret_stdcall(rec, 4);
    return 1;
}

/* ---- The edition of one group of 6 and a final of two legs (2004, 0.6.2 open item 136) ---- */

/* The real match days of the group of 6 (Adelaide) and the first leg of the final (Honiara), offsets from the edition
 * year; the second leg (Sydney, 12 October) comes SECOND_LEG days after the first. */
static const SeasonNlDate six_days[SIX_DAYS] = {{29, 5, 0}, {31, 5, 0}, {2, 6, 0}, {4, 6, 0}, {6, 6, 0}};
static const SeasonNlDate first_leg = {9, 10, 0};
#define SECOND_LEG 3
#define LEAD_DAYS 7                     /* a day of the edition at least this many days after the game's day */

static long today_abs(void)
{
    int ty = (int16_t)rd16(g_mem, GAME_DATE + 2), td = (int16_t)rd16(g_mem, GAME_DATE);
    return ty >= 1900 ? season_intl_abs_day(ty, td) : 0;
}

static long abs_of(SeasonNlDate d, int year)
{
    return season_intl_abs_day(year + d.year, season_day_of_year(year + d.year, d.month, d.day));
}

/* The date of a day number, as an offset from `year`. */
static SeasonNlDate date_of(long day, int year)
{
    int y = year - 1;
    while (season_intl_abs_day(y + 1, 0) <= day) y++;
    int doy = (int)(day - season_intl_abs_day(y, 0)), m = 1;
    while (m < 12 && season_day_of_year(y, m + 1, 1) <= doy) m++;
    return (SeasonNlDate){doy - season_day_of_year(y, m, 1) + 1, m, y - year};
}

/* The group template (stage -1, kept at +0xba): the 5 real days, each pair once, 3 fixtures a day (the League
 * scheduler makes rows - 1 rounds and rows / 2 fixtures a day, 0x683ac9..0x683ad3, 0x6838d6..0x6838e5). */
static int six_template(uint32_t self)
{
    uint32_t sp = cpu.esp;
    int stage = (int8_t)rd8(g_mem, sp + 4u);
    if (stage != -1 || !six_group(self)) return 0;
    int year = year_of(self);
    long move = today_abs() + LEAD_DAYS - abs_of(six_days[0], year);
    if (move < 0) move = 0;
    uint32_t rec = game_malloc(SIX_DAYS * ROUND_SIZE);
    if (rt_unwinding || !rec) return 0;
    uint32_t rounds = rd32(g_mem, sp + 8u), id = rd32(g_mem, sp + 0xcu), flag = rd32(g_mem, sp + 0x10u);
    if (readable(flag)) wr32(g_mem, flag, 1);
    if (readable(rounds)) wr16(g_mem, rounds, SIX_DAYS);
    if (readable(id)) wr16(g_mem, id, (uint16_t)(0x3e9 + stage));
    int shift = season_intl_shift_now();
    season_intl_shift_more(-shift);
    for (int i = 0; i < SIX_DAYS && !rt_unwinding; i++)
        season_nl_league_round(rec, i, date_of(abs_of(six_days[i], year) + move, year), year);
    season_intl_shift_more(shift);
    if (rt_unwinding) return 1;
    if (logging())
        fprintf(stderr, "recomp: season intl: oceania_nations %d: one group of 6, %ld days later than the real days\n",
                year, move);
    rt_ret_stdcall(rec, 4);
    return 1;
}

/* The final's round record. */
static uint32_t final_round(int year, SeasonNlDate leg)
{
    uint32_t rec = game_malloc(CUP_ROUND_SIZE);
    if (rt_unwinding || !rec) return 0;
    uint32_t f[7] = {rec, 0, 1, (uint32_t)(leg.month - 1), (uint32_t)leg.year, 0xffffffffu, (uint32_t)year};
    call_cdecl(CUP_FIRST_DATE, 7, f);
    if (rt_unwinding) return rec;
    uint32_t l[9] = {rec, 0, (uint32_t)leg.day, (uint32_t)(leg.month - 1), (uint32_t)leg.year, 0xffffffffu, 1,
                     (uint32_t)year, 0};
    call_cdecl(CUP_LAST_DATE, 9, l);
    if (rt_unwinding) return rec;
    wr16(g_mem, rec + 7u, 0x96);
    wr16(g_mem, rec + 9u, 0);
    wr16(g_mem, rec + 0xbu, 0);
    wr16(g_mem, rec + 0xdu, 0x200);
    wr16(g_mem, rec + 0xfu, 3);
    wr8(g_mem, rec + 0x17u, 0xa);
    wr16(g_mem, rec + 0x18u, 2);
    wr16(g_mem, rec + 0x1au, 1);
    wr16(g_mem, rec + 0x1cu, 2);
    wr16(g_mem, rec + 0x1eu, 0);
    wr8(g_mem, rec + 0x20u, 0);
    wr8(g_mem, rec + 0x21u, 2);
    wr8(g_mem, rec + 0x22u, SECOND_LEG);
    wr32(g_mem, rec + 0x5cu, 0);
    wr32(g_mem, rec + 0x60u, 0);
    wr32(g_mem, rec + 0x64u, 0);
    return rec;
}

static uint32_t table_club(uint32_t self, int row)
{
    uint32_t a[1] = {(uint32_t)row};
    uint32_t r = call_this(TABLE_ROW, self, 1, a);
    return !rt_unwinding && readable(r) ? rd32(g_mem, r) : 0;
}

void o_007999d0(void);

/* advance_stage 0x7999d0 (vtable +0x28), thiscall (), ret 0. */
RT_WRAP(007999d0, ofc_advance)
{
    uint32_t self = cpu.ecx;
    if (!six_staged(self) || (int32_t)rd32(g_mem, self + CURRENT_STAGE) != -1) {
        o_007999d0();
        return;
    }
    int year = year_of(self);
    SeasonNlDate leg = first_leg;
    if (abs_of(leg, year) < today_abs() + LEAD_DAYS) leg = date_of(today_abs() + LEAD_DAYS, year);
    uint32_t teams = game_malloc(8), rec = 0, cup = 0, second = 0, first = 0;
    if (rt_unwinding) return;
    if (teams) {
        second = table_club(self, 1);
        if (!rt_unwinding) first = table_club(self, 0);
        if (rt_unwinding) return;
        wr32(g_mem, teams, second);
        wr32(g_mem, teams + 4u, first);
        if (!rt_unwinding) rec = final_round(year, leg);
    }
    if (rt_unwinding) return;
    if (rec) {
        uint32_t na[1] = {0xb2};
        cup = call_cdecl(GAME_NEW, 1, na);
        if (rt_unwinding) return;
    }
    if (readable(cup)) {
        /* The arguments of 0x799d2f..0x799d4c: the rounds, the stage number, 4, the template id (0 for the original's
         * knockout template, 0x798d4e), 0x14. */
        uint32_t ca[15] = {self, 2, teams, 1, rd32(g_mem, self + 4u), rec, (uint32_t)year, 0, 4, 0, 0x14, 0, 0, 0, 0};
        cup = call_this(CUP_STAGE_NEW, cup, 15, ca);
        if (rt_unwinding) return;
    } else {
        cup = 0;
    }
    game_free(teams);
    if (!rt_unwinding) game_free(rec);
    if (rt_unwinding) return;
    if (!readable(cup)) {
        fprintf(stderr, "recomp: season intl: oceania_nations %d: no final stage\n", year);
        rt_ret_cdecl(0);
        return;
    }
    wr32(g_mem, rd32(g_mem, self + STAGES), cup);
    uint32_t zero[1] = {0};
    call_this(CUP_START, cup, 1, zero);
    if (rt_unwinding) return;
    wr32(g_mem, self + CURRENT_STAGE, 0);
    if (logging())
        fprintf(stderr, "recomp: season intl: oceania_nations %d: final of two legs from %d/%d/%d, club %d (second, "
                        "home first) v club %d (first)\n", year, leg.day, leg.month, year + leg.year,
                readable(second) ? (int)rd32(g_mem, second) : -1, readable(first) ? (int)rd32(g_mem, first) : -1);
    rt_ret_cdecl(0);
}

void o_00799300(void);
void o_00799760(void);

/* build_fate_news_text 0x799300. */
static void final_stage_byte(uint32_t self)
{
    if (six_staged(self) && (int8_t)rd8(g_mem, cpu.esp + 0xcu) == 0) wr8(g_mem, cpu.esp + 0xcu, 1);
}

RT_WRAP(00799300, ofc_fate_news)
{
    final_stage_byte(cpu.ecx);
    o_00799300();
}

RT_WRAP(00799760, ofc_staff_records)
{
    final_stage_byte(cpu.ecx);
    o_00799760();
}

void o_00799a60(void);

/* create_group_stage 0x799a60, thiscall (group), ret 4 (0x799c43): group B. None in the edition of one group, of 4
 * or of 6. */
RT_WRAP(00799a60, ofc_group_b)
{
    if (season_intl_on() && (drawn4(cpu.ecx) || drawn6(cpu.ecx))) {
        rt_ret_stdcall(1, 1);
        return;
    }
    o_00799a60();
}

/* Slot +0x30 0x595160 (the wrap in season_cup_groups.c), thiscall () ret 0: 1 when the class is the edition of one
 * group with no stage (+0x2c 0). */
int season_intl_ofc_honours(uint32_t self)
{
    /* The log of the matches of each team at the edition's end (tests/seasons/ofc_team_matches_run.py). */
    if (logging() && season_intl_on() && is_ofc(self))
        fprintf(stderr, "recomp: season intl: oceania_nations %d: group A %d rows, %d meetings, %d matches each "
                        "(+0xa7)\n", year_of(self), (int16_t)rd16(g_mem, self + GROUP_ROWS),
                (int16_t)rd16(g_mem, self + MEETINGS), (int16_t)rd16(g_mem, self + TEAM_MATCHES));
    if (six_staged(self)) {
        /* The final in stage[0] (ofc_advance): the original jumps to slot +0x30 of stage 1 (0x595160..0x595168). */
        uint32_t cup = rd32(g_mem, rd32(g_mem, self + STAGES));
        if (!readable(cup)) {               /* the original's jump would read stage[1], past the array of 1 */
            fprintf(stderr, "recomp: season intl: oceania_nations %d: no final, no honours\n", year_of(self));
            rt_ret_cdecl(0);
            return 1;
        }
        uint32_t r = call_this(rd32(g_mem, rd32(g_mem, cup) + 0x30u), cup, 0, NULL);
        if (!rt_unwinding) rt_ret_cdecl(r);
        return 1;
    }
    if (!season_intl_on() || !is_ofc(self) || rd32(g_mem, self + STAGE_COUNT) != 0) return 0;
    call_this(LEAGUE_HONOURS, self, 0, NULL);
    if (!rt_unwinding) rt_ret_cdecl(0);
    return 1;
}

/* ---- Sites of seasons.py ---- */

/* The size of a group. */
uint32_t rt_intl_ofc_group(uint32_t self, uint32_t original)
{
    return drawn8(self) || drawn4(self) ? (uint32_t)GROUP : drawn6(self) ? (uint32_t)SIX : original;
}

/* ---- Predicted positions (vtable +0x5c, 0x79a320) ---- */

void o_0079a320(void);

/* The original sorts the teams with 0x4b07d0 (0x79a414) and gives 6 places 1, 2, 3, 3, 5, 5 (0x79a425..0x79a46b). */
RT_WRAP(0079a320, ofc_predicted)
{
    static const int pos8[TEAMS] = {1, 2, 3, 3, 5, 5, 7, 7}, pos4[ONE_GROUP] = {1, 2, 3, 4},
                     pos6[SIX] = {1, 2, 3, 4, 5, 6};
    uint32_t self = cpu.ecx, stats = readable(self) ? rd32(g_mem, self + 8u) : 0;
    uint32_t teams = readable(self) ? rd32(g_mem, self + TEAMS_OF) : 0;
    int n = drawn8(self) ? TEAMS : drawn4(self) ? ONE_GROUP : drawn6(self) ? SIX : 0;
    const int *pos = n == TEAMS ? pos8 : n == SIX ? pos6 : pos4;
    if (!n || !readable(stats) || !readable(teams)) {
        o_0079a320();
        return;
    }
    uint32_t list = game_malloc(4u * (uint32_t)n);
    if (rt_unwinding) return;
    if (list) {
        memcpy(g_mem + list, g_mem + teams, 4u * (uint32_t)n);
        uint32_t qa[4] = {list, (uint32_t)n, 4, CLUB_COMPARE};
        call_cdecl(GAME_QSORT, 4, qa);
        if (rt_unwinding) return;
        for (int k = 0; k < n; k++) {
            uint32_t club = rd32(g_mem, list + 4u * (uint32_t)k);
            if (!club) continue;
            uint32_t pa[2] = {club, (uint32_t)pos[k]};
            call_this(SET_FINAL_POSITION, stats, 2, pa);
            if (rt_unwinding) return;
        }
        game_free(list);
        if (rt_unwinding) return;
    }
    rt_ret_stdcall(cpu.eax, 0);
}

/* ---- Group stage codes (vtable +0x68, 0x79a490) ---- */

void o_0079a490(void);

/* thiscall (club, stage as a byte, a, b, c), ret 0x14. */
RT_WRAP(0079a490, ofc_progress)
{
    uint32_t self = cpu.ecx, sp = cpu.esp;
    /* The edition of one group (+0x2c 0, no knockout) and the group of 6: the stage byte 1 takes the original's path
     * of a knockout stage (0x79a49e..0x79a4a3), so the codes are the group's places. */
    if (season_intl_on() && is_ofc(self) && (rd32(g_mem, self + STAGE_COUNT) == 0 || six_staged(self)) &&
        (int8_t)rd8(g_mem, sp + 8u) < 1) {
        wr8(g_mem, sp + 8u, 1);
        o_0079a490();
        return;
    }
    if (season_intl_on() && is_ofc(self) && (int16_t)rd16(g_mem, self + GROUP_ROWS) == GROUP &&
        (int8_t)rd8(g_mem, sp + 8u) < 1)
        for (uint32_t at = 0xcu; at <= 0x14u; at += 4u)
            if (rd8(g_mem, sp + at) == GROUP) wr8(g_mem, sp + at, 3);
    o_0079a490();
}

/* ---- The group template (create_schedule 0x798b60) ---- */

/* The original's group templates (stage -1 group A, 0 group B; 0x798b90, 0x798eec) give each of the 3 days slot 0
 * only. */
static void second_slots(uint32_t rounds)
{
    if (!readable(rounds)) return;
    for (int r = 0; r < GROUP_DAYS; r++) {
        uint32_t s0 = rounds + (uint32_t)r * ROUND_SIZE + 5u;
        uint32_t one[7] = {rounds, (uint32_t)r, 1, (uint32_t)(int8_t)rd8(g_mem, s0 + 4u),
                           (uint32_t)(int8_t)rd8(g_mem, s0 + 5u), (uint32_t)(int8_t)rd8(g_mem, s0 + 6u),
                           rd32(g_mem, s0)};
        uint32_t end[7] = {rounds, (uint32_t)r, 2, 0xffffffffu, 0xffffffffu, 0xffffffffu, 0};
        call_cdecl(ROUND_SLOT, 7, one);
        if (!rt_unwinding) call_cdecl(ROUND_SLOT, 7, end);
        if (rt_unwinding) return;
    }
}

/* thiscall (stage as a byte, short *rounds, short *id, int *flag), ret 0x10. */
void season_intl_ofc_template(void (*original)(void))
{
    uint32_t self = cpu.ecx;
    int stage = (int8_t)rd8(g_mem, cpu.esp + 4u);
    if (one_group_template(self) || six_template(self)) return;
    uint32_t rounds = rt_arg(1);
    original();
    /* The knockout's rounds: the semi-finals, the final and the third place (0x8c at 0x79927a), the last record. */
    if (!rt_unwinding && stage == 1 && season_intl_on() && is_ofc(self) && year_of(self) == NO_THIRD_PLACE &&
        readable(rounds) && rd16(g_mem, rounds) == 3)
        wr16(g_mem, rounds, 2);
    if (rt_unwinding || stage > 0 || !drawn8(self)) return;
    second_slots(cpu.eax);
}
