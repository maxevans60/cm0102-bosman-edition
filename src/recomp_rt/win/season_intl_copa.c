/* The Copa America of 16 teams (0.6.0 slice 27): the Copa America Centenario of 2016 (int-continental-165) and
 * the 2024 Copa America (int-continental-253) have 4 groups of 4, the top two to the quarter-finals, then
 * semi-finals, a third-place match and the final. Entry: the 10 CONMEBOL nations and 6 CONCACAF guests. The
 * edition table (season_intl_table.c) gives the team count. The base game (season_intl_on() 0) and every
 * edition of 12 teams take the original path: each site and wrap here gives the original's value or calls the
 * original then.
 *
 * The class copa_america (goldcup.cpp, ctor 0x5e0660, vtable 0x96b400). The League object is group A,
 * stage[0..1] (+0xc, count +0x2c = 3 at 0x5e0729) are groups B and C, stage[2] the Cup_Stage of 8 (0x5e18a0, with
 * the two best thirds). The entrants (0x5e1cd0) write 12 team pointers to +0xee (+0xf2 the count as a dword,
 * 0x5e1cde), sorted by strength (0x5e20fe). There is no random draw: group g takes the teams g, g + 3, g + 6,
 * g + 9 (group A 0x5e128e, groups B and C 0x5e1721..0x5e1735). With 16 teams stage[0..2] are groups B to D and
 * stage[3] the Cup_Stage of 8 from the top two of each group, and group g takes g, g + 4, g + 8, g + 12.
 *
 * Sources (read 2026-10-18): https://en.wikipedia.org/wiki/Copa_Am%C3%A9rica_Centenario (guests United States,
 * Mexico, Costa Rica, Jamaica, Haiti, Panama; quarter-finals A1-B2, B1-A2, C1-D2, D1-C2, semi-finals B1/A2 side
 * against C1/D2 side and A1/B2 side against D1/C2 side) and https://en.wikipedia.org/wiki/2024_Copa_Am%C3%A9rica
 * (guests Canada, Costa Rica, Jamaica, Mexico, Panama, United States; quarter-finals A1-B2, B1-A2, C1-D2, D1-C2,
 * semi-finals QF1-QF2 and QF3-QF4, read from the matches Argentina-Canada and Uruguay-Colombia). The rows of
 * int-continental.tsv give "10 CONMEBOL and 6 CONCACAF teams" without names. The names are those of the 3.9.68
 * nation.dat.
 *
 * The planned 2020 Copa America (int-continental-209, Q277; 0.7.4 slice 29, item C35): two zones of 6, the top four
 * to the quarter-finals. The League object is the South Zone (group A), stage[0] the North Zone (group B), stage[1]
 * the Cup_Stage of 8. The sites of seasons.py give groups of 6: the table of group A (0x3b bytes a row, 0x5e11e9) and
 * its count (0x5e11ee), the copy of the group builder (0x5e16d0, 0x5e171c) and its League_Stage (0x5e17c5). The
 * template has the 5 matchdays of the page (copa_zone_template), the rule byte +0xbe is 4 (0x5e133c writes 2), and
 * +0xa7, the matches of each team, is worked out again (only the League constructor sets it to -1, 0x682263).
 * Sources: https://en.wikipedia.org/wiki/2021_Copa_Am%C3%A9rica, revision 944012462 of 5 March 2020 (zones, draw
 * positions, matchdays, "top four"), and https://en.wikipedia.org/wiki/2021_Copa_Am%C3%A9rica_knockout_stage,
 * revision 943988557 of 5 March 2020 (the bracket; quarter-finals straight to penalties, later rounds with extra
 * time), both read 2 December 2026. A save of 0.7.3 or older that holds the 2020 edition keeps its 3 stages and the
 * shape of 12. */
#include "win.h"
#include "season_english.h"
#include "season_change.h"
#include "season_club_chain_game.h"         /* season_chain_row_score */
#include "season_intl.h"
#include "season_nat_qual.h"               /* slice 28c: the brackets of three groups */
#include "season_nl.h"                     /* slice 28: the Gold Cup; season_nl_league_round */
#include "season_shape.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define COPA_VTABLE 0x96b400u
#define COPA_KEY 0x9cf7a8u              /* key global of the Copa America (0x5e1f55) */
#define HOSTS 0xb5e134u                 /* HostCountry */
#define NATIONS 0xae23a8u               /* nation records, 0x122 bytes */
#define NATION_COUNT 0xae2350u
#define NATION_SIZE 0x122u
#define NATION_NAME 0x4u
#define NATION_CONTINENT 0x71u          /* continent record, its +0 the continent id */
#define NATION_REPUTATION 0x8eu         /* s16 (season_intl.c) */
#define CONTINENT_SOUTH_AMERICA 0x9cfa1cu /* 0x5e1fd7 */
#define CONTINENT_NORTH_AMERICA 0x9cfa14u /* sweep section 8, 0x91633e */

#define GAME_NEW 0x00944cf1u            /* operator new, cdecl (size) */
#define GAME_MALLOC 0x00944e46u         /* malloc, cdecl (size) */
#define GAME_FREE 0x009452cau           /* free, cdecl (block) */
#define GAME_QSORT 0x00945333u          /* qsort, cdecl (base, count, size, compare) */
#define CLUB_COMPARE 0x004b07d0u        /* compare of club pointers (0x5e20f5, 0x5e2416) */
#define NATIONAL_TEAM 0x0053b3d0u       /* national team club of a nation record, cdecl (nation) */
#define FIND_HOSTS 0x005fa730u          /* HostCountry::find_hosts, thiscall (key, year, &host1, &host2, 1) */
#define SET_FINAL_POSITION 0x004a2540u  /* Comp_Stats::set_club_final_position, thiscall (club, position) */
#define CUP_STAGE_NEW 0x00522e00u       /* Cup_Stage ctor, thiscall, 15 arguments (ret 0x3c at 0x5230b9) */
#define CUP_START 0x0051c800u           /* thiscall (0): 0x5e1c9c */

#define TABLE 0xb1u                     /* League table: rows of 0x3b bytes, +0 the club (0x6826d0) */
#define ROW_SIZE 0x3bu
#define TEAMS_OF 0xeeu                  /* team pointers, 4 bytes each */
#define TEAM_COUNT 0xf2u                /* dword (0x5e1cde) */

#define TEAMS 16
#define GROUPS 4
#define KO 3                            /* knockout stage index with 16 teams (2 with 12) */
#define ZONE_YEAR 2020                  /* the edition of two zones of 6 */
#define ZONE_TEAMS 12
#define ZONE_SIZE 6
#define ZONE_KO 1                       /* its knockout stage index */
#define ZONE_DAYS 5
#define LEAGUE_ROUND 0x41u              /* a round of a group template (0x5e094b: 0xc3 for 3) */
#define TEAM_MATCHES 0xa7u              /* word: the matches of each team, -1 until worked out */
#define GROUP_PLACES 0xbeu              /* rule byte: the places of a group that go through */

/* The CONCACAF guests and the quarter-finals of each edition of 16. Bracket: the 8 teams in pair order ("1A"
 * winner of A, "2A" runner-up of A); the Cup_Stage pairs 0-1, 2-3 and so on and the winners in the same order
 * (inference, see season_intl_euro.c). */
static const struct {
    int year;
    const char *guests[6];
    const char *bracket[8];
} editions[] = {
    {2016, {"United States", "Mexico", "Costa Rica", "Jamaica", "Haiti", "Panama"},
     {"1B", "2A", "1C", "2D", "1A", "2B", "1D", "2C"}},
    {2024, {"United States", "Mexico", "Canada", "Jamaica", "Panama", "Costa Rica"},
     {"1A", "2B", "1B", "2A", "1C", "2D", "1D", "2C"}},
};
#define EDITIONS ((int)(sizeof editions / sizeof editions[0]))

/* 0.7.4 slice 28b (C33): the quarter-finals of the Gold Cups of four groups, from the year on (W 2002 and 2003 CONCACAF
 * Gold Cup, W 2019, 2021, 2023 and 2025 CONCACAF Gold Cup knockout stage: the matches and the winners and runners-up of
 * the groups; the three last have one bracket, and later editions keep it). */
static const struct { int from; const char *bracket[8]; } gold_brackets[] = {
    {2002, {"1C", "2D", "1A", "2B", "1D", "2C", "1B", "2A"}},
    {2003, {"1C", "2D", "1B", "2A", "1A", "2B", "1D", "2C"}},
    {2019, {"1B", "2A", "1A", "2B", "1C", "2D", "1D", "2C"}},
    {2021, {"1D", "2A", "1B", "2C", "1A", "2D", "1C", "2B"}},
};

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

static uint32_t vcall(uint32_t self, uint32_t slot, int nargs, const uint32_t *args)
{
    return call_this(rd32(g_mem, rd32(g_mem, self) + slot), self, nargs, args);
}

static int year_of(uint32_t self) { return (int16_t)rd16(g_mem, self + 0x40u); }

/* The index into editions[] when the object is a Copa America of 16 teams in a season game, else -1. */
static int copa16(uint32_t self)
{
    /* Slice 28 part b: the CONCACAF Gold Cup object (season_gold_cup.c, by its record) with four groups takes the
     * shape of the 2024 edition, with its own bracket (bracket_of). */
    if (season_gold_cup_of(self)) return season_gold_cup_groups(self) == GROUPS ? EDITIONS - 1 : -1;
    if (!season_intl_on() || !readable(self) || rd32(g_mem, self) != COPA_VTABLE) return -1;
    const SeasonIntlEdition *e = season_intl_edition("goldcup", year_of(self));
    if (!e || e->teams != TEAMS) return -1;
    for (int i = 0; i < EDITIONS; i++)
        if (editions[i].year == year_of(self)) return i;
    /* An edition after the table continues the last one: its guests and bracket (0.6.2 decision A). */
    if (!season_intl_table_edition("goldcup", year_of(self))) return EDITIONS - 1;
    return -1;
}

/* 1 when the edition at +0x40 is one of two zones of 6 in a season game. */
static int zones_edition(uint32_t self)
{
    if (!season_intl_on() || !readable(self) || rd32(g_mem, self) != COPA_VTABLE || season_gold_cup_of(self)) return 0;
    const SeasonIntlEdition *e = season_intl_rule_edition("goldcup", year_of(self));
    return e && e->year == ZONE_YEAR && e->teams == ZONE_TEAMS;
}

/* An object of that edition with its array of two stages. */
static int zones(uint32_t self) { return zones_edition(self) && rd32(g_mem, self + 0x2cu) == ZONE_KO + 1u; }

/* ---- Sites of seasons.py ---- */

/* The ctor 0x5e0660 (0x5E0710, 0x5E0729): the stage array is made there, so the edition decides. */
uint32_t rt_intl_copa_ko_ctor(uint32_t self, uint32_t original)
{
    return zones_edition(self) ? (uint32_t)ZONE_KO : copa16(self) >= 0 ? (uint32_t)KO : original;
}

/* The teams of a group: 4 in the original. */
uint32_t rt_intl_copa_size(uint32_t self) { return zones(self) ? (uint32_t)ZONE_SIZE : 4u; }

/* The knockout stage index: 2 in the original (0x5e0f56, 0x5e13b5, 0x5e169f, 0x5e22eb, and 4 times it at
 * 0x5e1437). The stage count is one more (0x5e0710, 0x5e0729). */
uint32_t rt_intl_copa_ko(uint32_t self, uint32_t original)
{
    return zones(self) ? (uint32_t)ZONE_KO : copa16(self) >= 0 ? (uint32_t)KO : original;
}

/* The group count, which is also the step between the teams of a group in +0xee: 3 in the original (group A
 * 0x5e128e, groups B and C 0x5e172e and 0x5e1735). */
uint32_t rt_intl_copa_groups(uint32_t self, uint32_t original)
{
    return zones(self) ? 2u : copa16(self) >= 0 ? (uint32_t)GROUPS : original;
}

/* C33: the teams of group `group` (0 is A): 4, or for the Gold Cup the places of its list that hold a team (the groups
 * take every Gth place from their own on, the empty ones last). Both readers run on the draw day, after the entrants. */
uint32_t rt_intl_copa_group_size(uint32_t self, uint32_t group)
{
    if (!season_gold_cup_of(self)) return rt_intl_copa_size(self);      /* 6 in a zone of 2020 (slice 29), else 4 */
    uint32_t groups = rt_intl_copa_groups(self, 3u), n = rd32(g_mem, self + TEAM_COUNT), list = rd32(g_mem, self + TEAMS_OF), held = 0;
    if (!readable(list) || n < groups * 2u || group >= groups || n > TEAMS) return 4u;
    for (uint32_t k = group; k < n; k += groups) held += rd32(g_mem, list + 4u * k) != 0;
    return held;
}

static const char *bracket_of(int e, uint32_t self, int k)
{
    const char *b = editions[e].bracket[k];
    for (size_t i = 0; season_gold_cup_of(self) && i < sizeof gold_brackets / sizeof gold_brackets[0]; i++)
        if (gold_brackets[i].from <= year_of(self)) b = gold_brackets[i].bracket[k];
    return b;
}

/* start_new_season 0x5e1530 keeps the stage array of the ctor. After the step of the year (0x5e1590) an
 * edition of another size gets a new array (0x5e1595). A save keeps the count: the League load makes the array
 * from it (0x688e11, 0x688e53). */
void rt_intl_copa_stages(uint32_t self)
{
    if (!season_intl_on() || !readable(self) || (rd32(g_mem, self) != COPA_VTABLE && !season_gold_cup_of(self))) return;
    uint32_t want = rt_intl_copa_ko_ctor(self, 2u) + 1u, have = rd32(g_mem, self + 0x2cu);
    if (have == want) return;
    uint32_t stages = game_malloc(4u * want);
    if (rt_unwinding || !stages) return;
    game_free(rd32(g_mem, self + 0xcu));
    if (rt_unwinding) return;
    wr32(g_mem, self + 0xcu, stages);
    wr32(g_mem, self + 0x2cu, want);
    if (logging()) fprintf(stderr, "recomp: season intl: goldcup %d has %u stages\n", year_of(self), want);
}

/* ---- The template function (0x5e0900) ---- */

/* The quarter-finals of the zones: A1-B4 and A2-B3 in one half, B2-A3 and B1-A4 in the other (the page: winners of
 * matches 33 and 34, and of 32 and 31, meet in the semi-finals). */
static const char *const zone_bracket[8] = {"1A", "4B", "2A", "3B", "2B", "3A", "1B", "4A"};

/* The form for the format-row check, when the draw of the zones is made (February: the report's end line of the season
 * comes on 1 June, before the first match): the teams of zone A and of the zone that is built now, the days, the
 * places that go through and the bracket; then the level rules of the knockout's template (index ZONE_KO, the one that
 * knockout16 asks for in July), quarter-final, semi-final, third place and final: e extra time (bit 2 of +0xd), p
 * penalties (bit 1). */
static void level_rules(uint32_t self, char *out, size_t room)
{
    static const uint16_t value[4] = {0x78, 0x82, 0x8c, 0x96};      /* the round ids of the template */
    size_t at = (size_t)snprintf(out, room, "|k:");
    uint32_t words = game_malloc(16);
    if (rt_unwinding || !words) return;
    uint32_t a[4] = {ZONE_KO, words, words + 4u, words + 8u};
    uint32_t rec = vcall(self, 0x3cu, 4, a);
    if (rt_unwinding) return;
    int rounds = (int16_t)rd16(g_mem, words);
    for (int v = 0; v < 4 && readable(rec); v++)
        for (int k = 0; k < rounds && k < 4; k++) {
            uint32_t r = rec + (uint32_t)k * 0x68u;     /* a knockout round record */
            if (rd16(g_mem, r + 7u) != value[v] || at >= room) continue;
            uint32_t f = rd16(g_mem, r + 0xdu);
            at += (size_t)snprintf(out + at, room - at, "%s%s%s", v ? "," : "", f & 2u ? "e" : "", f & 1u ? "p" : "");
        }
    if (readable(rec)) game_free(rec);
    if (!rt_unwinding) game_free(words);
}

static void note_zones(uint32_t self)
{
    const SeasonIntlEdition *e = season_intl_rule_edition("goldcup", year_of(self));
    char form[120], level[40] = "";
    level_rules(self, level, sizeof level);
    if (rt_unwinding) return;
    int at = snprintf(form, sizeof form, "g%d+%u|d%d|top%d|", (int16_t)rd16(g_mem, self + 0x3eu), rt_intl_copa_size(self),
                      ZONE_DAYS, (int8_t)rd8(g_mem, self + GROUP_PLACES));
    for (int k = 0; k < 8 && at < (int)sizeof form; k++)
        at += snprintf(form + at, sizeof form - (size_t)at, "%s%s", k && !(k & 1) ? "," : "", zone_bracket[k]);
    if (at < (int)sizeof form) snprintf(form + at, sizeof form - (size_t)at, "%s", level);
    if (e) season_shape_form(self, e->season, form);
}

/* The group template of a zone: the first day of each of the five matchdays of the page, each pair once (the League
 * scheduler makes rows - 1 rounds of rows / 2 fixtures, 0x683ac9..0x683ad3), id and flag as the original's group
 * template (0x5e0928..0x5e0950). The days are the real ones, so the date shift of the builder is undone here. For
 * group A (index -1), which set_up_rules 0x5e12d0 makes at 0x5e1386, the rule byte of the top four too: 0x5e133c has
 * written 2 before. The League saves and loads it (0x6886d7), and the group builder passes it on (0x5e1795). */
static uint32_t zone_template(uint32_t self, int idx)
{
    static const SeasonNlDate days[ZONE_DAYS] = {{12, 6, 0}, {16, 6, 0}, {20, 6, 0}, {25, 6, 0}, {30, 6, 0}};
    uint32_t sp = cpu.esp, rounds = rd32(g_mem, sp + 8u), id = rd32(g_mem, sp + 0xcu), flag = rd32(g_mem, sp + 0x10u);
    if (readable(flag)) wr32(g_mem, flag, 1);
    if (readable(rounds)) wr16(g_mem, rounds, ZONE_DAYS);
    if (readable(id)) wr16(g_mem, id, (uint32_t)(0x420 + idx));
    uint32_t rec = game_malloc(ZONE_DAYS * LEAGUE_ROUND);
    if (rt_unwinding) return 0;
    int shift = season_intl_shift_now();
    season_intl_shift_more(-shift);
    for (int i = 0; rec && i < ZONE_DAYS && !rt_unwinding; i++) season_nl_league_round(rec, i, days[i], year_of(self));
    season_intl_shift_more(shift);
    if (idx == -1) {
        wr8(g_mem, self + GROUP_PLACES, 4);
        wr16(g_mem, self + TEAM_MATCHES, 0xffffu);
    }
    if (idx == 0 && rec) note_zones(self);
    return rec;
}

/* thiscall (index as a byte, short *rounds, short *id, int *flag), ret 0x10. Called by the wrap of 0x5e0900 in
 * season_intl.c inside its date shift, at the entry state (cpu.esp at the return address, this in cpu.ecx). It
 * always completes the call and gives the result.
 *
 * 16 teams: index -1 to 2 are the groups A to D, 3 the knockout. The original has 3 group templates (index -1
 * to 1, 0x5e0a1b..0x5e0a2b) and its knockout at index 2 (0x5e0912): quarter-finals, semi-finals, third place
 * and final for 8 teams (0x5e0be0..0x5e0f38). So group D takes the template of group A (inference: then its
 * kick-off flags are those of group A) with the id 0x420 + index (0x5e0940, the text of 0x422 is unknown), and
 * the knockout is the original's with index 2. */
#define CUP_ROUND 0x68u                 /* a knockout round record; +0xd the rule flags of its first match, 2 extra time */
static void no_extra_time(uint32_t self, uint32_t tmpl)
{
    for (uint32_t r = 0; r < 2 && season_gold_cup_pens(self) && readable(tmpl); r++)
        wr16(g_mem, tmpl + r * CUP_ROUND + 0xdu, rd16(g_mem, tmpl + r * CUP_ROUND + 0xdu) & ~2u);
}

uint32_t season_intl_copa_template(void (*original)(void))
{
    uint32_t self = cpu.ecx, sp = cpu.esp;
    int idx = (int8_t)rd8(g_mem, sp + 4u);
    if (zones(self) && (idx == -1 || idx == 0)) {
        uint32_t rec = zone_template(self, idx);
        if (rt_unwinding) return 0;
        rt_ret_stdcall(rec, 4);
        return rec;
    }
    if (zones(self) && idx == ZONE_KO) {
        /* The original's knockout (index 2): its quarter-finals have extra time and penalties (+0xd 0x103 at
         * 0x5e0cfd), the planned ones of 2020 penalties only. The knockout moves by whole weeks to its groups' end:
         * from the shift of the first day (6 July to 12 June) and two weeks, the real days 5, 8 and 12 July. */
        wr8(g_mem, sp + 4u, 2);
        int delay = season_intl_rest_delay("goldcup", year_of(self), 15, 6, 5);
        season_intl_shift_more(delay);
        original();
        season_intl_shift_more(-delay);
        if (!rt_unwinding && readable(cpu.eax)) wr16(g_mem, cpu.eax + 0xdu, rd16(g_mem, cpu.eax + 0xdu) & ~2u);
        return cpu.eax;
    }
    /* The edition after one of zones: the matches of each team are worked out again for groups of 4. */
    if (idx == -1 && season_intl_on() && readable(self) && rd32(g_mem, self) == COPA_VTABLE &&
        rd16(g_mem, self + TEAM_MATCHES) == ZONE_SIZE - 1)
        wr16(g_mem, self + TEAM_MATCHES, 0xffffu);
    /* F383: group A is the League object itself, which start_new_season 0x5e1530 keeps from one edition to the next, and
     * +0xa7 (the matches of each team, -1 until worked out) is set only by the League constructor (0x682263). A Gold Cup
     * whose group A has another size than in the edition before (3 teams when a place stays empty: a nation that the
     * data cannot field, a qualifier not decided by the draw) kept the old count: in a 2016 game the 2023 group A of 3
     * teams played 2 matches each and waited for 3, League::check_complete never ended it, the knockout was never
     * drawn and the Gold Cup kept edition 2023 to 2027/28. The groups B to D are new League_Stages each edition. */
    if (idx == -1 && season_intl_on() && season_gold_cup_of(self)) wr16(g_mem, self + TEAM_MATCHES, 0xffffu);
    if (copa16(self) < 0 || idx < -1 || idx > KO) {
        uint32_t rounds = rd32(g_mem, sp + 8u);
        original();
        if (!rt_unwinding && idx == 2 && season_gold_cup_of(self) && !season_gold_cup_third(self) && readable(rounds))
            wr16(g_mem, rounds, 3);             /* C33: the third place match is the last of the 4 records */
        if (!rt_unwinding && idx == 2) no_extra_time(self, cpu.eax);
        return cpu.eax;
    }
    int mapped = idx == KO ? 2 : (idx + 1) % 3 - 1;
    uint32_t out_id = rd32(g_mem, sp + 0xcu);
    wr8(g_mem, sp + 4u, (uint32_t)mapped);
    /* Group D plays in the kick-off slots of group A, so the game moves some group matches a week (find_fixture_
     * clashes 0x5ad780, severity 10: the Copa America 2100 of a 2098 date jump, run-logs/0.6.2-s4a/c2100u) and
     * the groups end late: the knockout, made at the stage step 0x5e1620 when the groups end (site 0x5E169F), then
     * moves by whole weeks, as that of the Asian Cup of 16 (season_intl_rest_delay; the original's quarter-finals
     * from 15 July, weekday flag 5, at 0x5e0c74). Group D keeps group A's slots: the original has three group
     * templates (0x5e0a1b..0x5e0a2b), and a fourth set of slots would change every edition of 16 in the table. */
    int delay = idx == KO ? season_intl_rest_delay(season_gold_cup_of(self) ? "gold_cup" : "goldcup", year_of(self),
                                                   15, 6, 5)
                          : 0;
    season_intl_shift_more(delay);
    original();
    season_intl_shift_more(-delay);
    if (rt_unwinding) return cpu.eax;
    if (idx == KO && season_gold_cup_of(self) && !season_gold_cup_third(self) && readable(rd32(g_mem, sp + 8u)))
        wr16(g_mem, rd32(g_mem, sp + 8u), 3);
    if (idx == KO) no_extra_time(self, cpu.eax);
    if (idx < KO && mapped != idx && readable(out_id)) wr16(g_mem, out_id, (uint32_t)(idx + 0x420));
    if (idx < KO && mapped != idx) season_intl_twin_venues(cpu.eax, rd32(g_mem, sp + 8u));
    return cpu.eax;
}

/* ---- Entrants (0x5e1cd0) ---- */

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

/* The national team of a nation when its club names the nation (season_intl.c fill_slots: a season database
 * can give an empty row), else 0. */
static uint32_t team_of(uint32_t nation)
{
    uint32_t a[1] = {nation};
    uint32_t club = call_cdecl(NATIONAL_TEAM, 1, a);
    return !rt_unwinding && team_nation(club) == nation ? club : 0;
}

/* The nation of the continent with the highest reputation that is not in yet, or 0. */
static uint32_t strongest(uint32_t continent, const uint32_t *teams, int n)
{
    uint32_t best = 0;
    int best_rep = -100000;
    for (int id = 0; id < nation_count(); id++) {
        uint32_t nation = nation_at(id);
        int rep = (int16_t)rd16(g_mem, nation + NATION_REPUTATION);
        if (rep <= best_rep || continent_of(nation) != rd32(g_mem, continent) || nation_in(teams, n, nation)) continue;
        if (!team_of(nation)) continue;
        best = nation;
        best_rep = rep;
    }
    return best;
}

static int add_team(uint32_t *teams, int n, uint32_t nation)
{
    if (!nation || n >= TEAMS || nation_in(teams, n, nation)) return n;
    uint32_t club = team_of(nation);
    if (rt_unwinding || !club) return n;
    teams[n] = club;
    return n + 1;
}

/* The original takes the hosts (find_hosts 0x5e1f5b), then the South American nations and the guests of its
 * year (0x5e1fbd..0x5e206c), must find exactly 12 (0x5e207c) and sorts all by strength (0x5e20fe). Here: the
 * hosts first and kept in front (so the first host is the first seed and plays in group A, as the United
 * States in 2016 and 2024), then the CONMEBOL nations, then the guests by name. A guest that the data lacks is
 * replaced by the CONCACAF nation with the highest reputation that is not in, and a missing CONMEBOL nation
 * by the next CONMEBOL nation, then CONCACAF. The rest is sorted by strength as the original.
 * The replacement is only a logged net (O259 row A29): the seven guest names and the ten CONMEBOL nations are
 * key nations of match_nation_key_id 0x60d810, so a database without one stops at load in the original's own
 * check (box "index.cpp 5809", 0x60d7f0; a copy of October 2015 with Haiti renamed). The 51 databases of the
 * season tiles and the 3.9.68 data hold all of them (the O188 nation sweep, 2026-10-22). Only a database that
 * moves a CONMEBOL nation to another continent reaches the CONMEBOL fill. */
static uint32_t entrants16(int e, uint32_t self)
{
    uint32_t teams[TEAMS] = {0};
    int n = 0, hosts = 0;
    uint32_t out = game_malloc(8);
    if (rt_unwinding) return 0;
    if (out) {
        wr32(g_mem, out, 0xffffffffu);
        wr32(g_mem, out + 4u, 0xffffffffu);
        uint32_t fa[5] = {rd32(g_mem, COPA_KEY), (uint32_t)year_of(self), out, out + 4u, 1};
        int count = (int8_t)call_this(FIND_HOSTS, rd32(g_mem, HOSTS), 5, fa);
        if (rt_unwinding) return 0;
        for (int h = 0; h < count && h < 2; h++) {
            int id = (int32_t)rd32(g_mem, out + 4u * (uint32_t)h);
            if (id >= 0 && id < nation_count()) n = add_team(teams, n, nation_at(id));
        }
        game_free(out);
        if (rt_unwinding) return 0;
    }
    hosts = n;
    uint32_t south = rd32(g_mem, CONTINENT_SOUTH_AMERICA);
    int conmebol = 0;
    for (int k = 0; k < n; k++) conmebol += continent_of(team_nation(teams[k])) == south;
    for (int id = 0; id < nation_count() && n < TEAMS && conmebol < 10; id++) {
        uint32_t nation = nation_at(id);
        if (continent_of(nation) != south) continue;
        int before = n;
        n = add_team(teams, n, nation);
        if (rt_unwinding) return 0;
        conmebol += n > before;
    }
    for (int g = 0; g < 6 && n < TEAMS; g++) {
        int found = 0;
        for (int id = 0; id < nation_count() && !found; id++)
            if (!strcmp(season_english_field(nation_at(id), NATION_NAME), editions[e].guests[g])) {
                found = 1;
                n = add_team(teams, n, nation_at(id));
            }
        if (rt_unwinding) return 0;
        if (!found && logging())
            fprintf(stderr, "recomp: season intl: copa %d: no nation %s, a CONCACAF nation plays\n", year_of(self),
                    editions[e].guests[g]);
    }
    if (conmebol < 10 && logging())
        fprintf(stderr, "recomp: season intl: copa %d: %d CONMEBOL nations in the data, the strongest others play\n",
                year_of(self), conmebol);
    for (int k = conmebol; k < 10 && n < TEAMS; k++) {
        n = add_team(teams, n, strongest(CONTINENT_SOUTH_AMERICA, teams, n));
        if (rt_unwinding) return 0;
    }
    while (n < TEAMS) {
        int before = n;
        n = add_team(teams, n, strongest(CONTINENT_NORTH_AMERICA, teams, n));
        if (rt_unwinding) return 0;
        if (n == before) break;
    }
    if (rt_unwinding) return 0;

    uint32_t list = game_malloc(4u * TEAMS);
    if (rt_unwinding || !list) return 0;
    for (int k = 0; k < n; k++) wr32(g_mem, list + 4u * (uint32_t)k, teams[k]);
    if (n - hosts > 1) {
        uint32_t qa[4] = {list + 4u * (uint32_t)hosts, (uint32_t)(n - hosts), 4, CLUB_COMPARE};
        call_cdecl(GAME_QSORT, 4, qa);
        if (rt_unwinding) return 0;
    }
    wr32(g_mem, self + TEAMS_OF, list);
    wr32(g_mem, self + TEAM_COUNT, TEAMS);
    if (logging())
        fprintf(stderr, "recomp: season intl: goldcup %d: %d teams (%d hosts)\n", year_of(self), n, hosts);
    if (n != TEAMS) {
        fprintf(stderr, "recomp: season intl: goldcup %d: only %d teams of %d\n", year_of(self), n, TEAMS);
        return 0;
    }
    return 1;
}

/* The two zones of 2020 in the draw's positions (the page's groups A1 to A6 and B1 to B6); group g takes the teams g,
 * g + 2, ... of the list. The names are those of the 3.9.68 nation.dat. A nation that the data lacks is replaced by
 * the strongest CONMEBOL nation, then CONCACAF nation, that is not in (logged; the CONMEBOL nations, Australia and
 * Qatar are key nations, see entrants16). */
static uint32_t entrants_zones(uint32_t self)
{
    static const char *const zone[2][ZONE_SIZE] = {
        {"Argentina", "Australia", "Bolivia", "Uruguay", "Chile", "Paraguay"},
        {"Colombia", "Brazil", "Qatar", "Venezuela", "Ecuador", "Peru"},
    };
    uint32_t teams[ZONE_TEAMS] = {0};
    for (int k = 0; k < ZONE_TEAMS; k++)
        for (int id = 0; id < nation_count() && !teams[k]; id++)
            if (!strcmp(season_english_field(nation_at(id), NATION_NAME), zone[k % 2][k / 2])) {
                teams[k] = team_of(nation_at(id));
                if (rt_unwinding) return 0;
            }
    for (int k = 0; k < ZONE_TEAMS; k++) {
        if (teams[k]) continue;
        uint32_t n = strongest(CONTINENT_SOUTH_AMERICA, teams, ZONE_TEAMS);
        if (rt_unwinding) return 0;
        if (!n) n = strongest(CONTINENT_NORTH_AMERICA, teams, ZONE_TEAMS);
        if (rt_unwinding) return 0;
        teams[k] = n ? team_of(n) : 0;
        if (rt_unwinding) return 0;
        fprintf(stderr, "recomp: season intl: goldcup %d: no team of %s, %s plays\n", year_of(self), zone[k % 2][k / 2],
                n ? win_str(n + NATION_NAME) : "none");
        if (!teams[k]) return 0;
    }
    uint32_t list = game_malloc(4u * ZONE_TEAMS);
    if (rt_unwinding || !list) return 0;
    for (int k = 0; k < ZONE_TEAMS; k++) wr32(g_mem, list + 4u * (uint32_t)k, teams[k]);
    wr32(g_mem, self + TEAMS_OF, list);
    wr32(g_mem, self + TEAM_COUNT, ZONE_TEAMS);
    if (logging()) fprintf(stderr, "recomp: season intl: goldcup %d: 12 teams in two zones\n", year_of(self));
    return 1;
}

/* The guests of a Copa America of 12 that the real edition took from outside CONCACAF (rules table row
 * int-continental-198: the 2019 Copa America in Brazil, 14 June to 7 July, guests Japan and Qatar). The original's
 * guests are CONCACAF nations (Mexico and others, 0x5e1fbd..0x5e206c). In 2019 the CONCACAF Gold Cup (season_gold_cup.c,
 * 15 June to 7 July) plays on the same days, so its nations then played both finals: find_fixture_clashes 0x5ad780
 * gave their matches severities 10 and 22, add_fixture moved them, and both finals stalled with no final (0.6.2 open
 * item 54: Uruguay v Mexico and Mexico v Puerto Rico in June 2019 of a 2018 start, run-logs/0.6.2-s4a/c2019t). */
static const struct { int year; const char *guests[2]; } guests12[] = {
    {2019, {"Japan", "Qatar"}},
};

/* After the original's entrants (12 at +0xee, sorted by strength at 0x5e20fe): the guests of guests12 replace the
 * teams that are not from CONMEBOL (a host outside CONMEBOL would be replaced too; no such edition is in guests12:
 * Brazil hosts 2019), and the list is sorted again by strength. A guest that the data lacks is skipped; with
 * neither guest the original's teams stay. */
static void guests_of_year(uint32_t self)
{
    int g = -1;
    for (int i = 0; i < (int)(sizeof guests12 / sizeof guests12[0]); i++)
        if (guests12[i].year == year_of(self)) g = i;
    uint32_t list = rd32(g_mem, self + TEAMS_OF);
    int n = (int)rd32(g_mem, self + TEAM_COUNT), next = 0, changed = 0;
    if (g < 0 || !season_intl_on() || !readable(list) || n <= 0 || n > TEAMS) return;
    uint32_t south = rd32(g_mem, CONTINENT_SOUTH_AMERICA);
    for (int k = 0; k < n && next < 2; k++) {
        uint32_t club = rd32(g_mem, list + 4u * (uint32_t)k), nation = team_nation(club);
        if (!nation || continent_of(nation) == south) continue;
        uint32_t guest = 0;
        while (next < 2 && !guest) {
            for (int id = 0; id < nation_count() && !guest; id++)
                if (!strcmp(season_english_field(nation_at(id), NATION_NAME), guests12[g].guests[next])) guest = team_of(nation_at(id));
            if (rt_unwinding) return;
            next++;
        }
        if (!guest) break;
        if (logging())
            fprintf(stderr, "recomp: season intl: copa %d: guest %s in place of %s\n", year_of(self),
                    win_str(team_nation(guest) + NATION_NAME), win_str(nation + NATION_NAME));
        wr32(g_mem, list + 4u * (uint32_t)k, guest);
        changed = 1;
    }
    if (!changed) return;
    uint32_t qa[4] = {list, (uint32_t)n, 4, CLUB_COMPARE};
    call_cdecl(GAME_QSORT, 4, qa);
}

void o_005e1cd0(void);

/* copa_america entrants, thiscall (), returns 1 or 0 (0x5e21f2). */
RT_WRAP(005e1cd0, copa_entrants)
{
    uint32_t self = cpu.ecx;
    if (season_gold_cup_of(self)) {             /* slice 28 part b: the Gold Cup's own entrants */
        uint32_t r = season_gold_cup_entrants(self);
        if (rt_unwinding) return;
        rt_ret_stdcall(r, 0);
        return;
    }
    if (zones(self)) {
        uint32_t r = entrants_zones(self);
        if (rt_unwinding) return;
        rt_ret_stdcall(r, 0);
        return;
    }
    int e = copa16(self);
    if (e < 0 && !zones(self)) {
        o_005e1cd0();
        if (!rt_unwinding && cpu.eax) guests_of_year(self);
        return;
    }
    uint32_t r = entrants16(e, self);
    if (rt_unwinding) return;
    rt_ret_stdcall(r, 0);
}

/* ---- Predicted positions (vtable +0x5c, 0x5e2340) ---- */

void o_005e2340(void);

/* The original sorts the teams with 0x4b07d0 (0x5e2431) and gives 12 positions 1, 2, 3, 3, 5 x 4, 9, 10, 10, 10
 * (0x5e243f..0x5e24dc). With 16 teams: 1, 2, 3, 3, 5 x 4, 9 x 8. */
RT_WRAP(005e2340, copa_predicted)
{
    static const int pos12[12] = {1, 2, 3, 3, 5, 5, 5, 5, 9, 10, 10, 10};
    static const int pos16[TEAMS] = {1, 2, 3, 3, 5, 5, 5, 5, 9, 9, 9, 9, 9, 9, 9, 9};
    uint32_t self = cpu.ecx, stats = readable(self) ? rd32(g_mem, self + 8u) : 0;
    uint32_t teams = readable(self) ? rd32(g_mem, self + TEAMS_OF) : 0;
    int n = readable(self) ? (int)rd32(g_mem, self + TEAM_COUNT) : 0;
    int gold = season_gold_cup_of(self);
    if ((copa16(self) < 0 && !gold) || !stats || !readable(teams) || n <= 0) {
        o_005e2340();
        return;
    }
    if (n > TEAMS) n = TEAMS;
    uint32_t list = game_malloc((uint32_t)n * 4u);
    if (rt_unwinding) return;
    if (list) {
        int held = 0;                       /* an empty place of a Gold Cup (L28) is not sorted */
        for (int k = 0; k < n; k++) {
            uint32_t club = rd32(g_mem, teams + 4u * (uint32_t)k);
            if (club) wr32(g_mem, list + 4u * (uint32_t)held++, club);
        }
        n = held;
        uint32_t qa[4] = {list, (uint32_t)n, 4, CLUB_COMPARE};
        call_cdecl(GAME_QSORT, 4, qa);
        if (rt_unwinding) return;
        for (int k = 0; k < n; k++) {
            uint32_t club = rd32(g_mem, list + 4u * (uint32_t)k);
            if (!club) continue;
            uint32_t pa[2] = {club, (uint32_t)(gold && season_gold_cup_teams(self) == 12 && k < 12 ? pos12[k] : pos16[k])};
            call_this(SET_FINAL_POSITION, stats, 2, pa);
            if (rt_unwinding) return;
        }
        game_free(list);
        if (rt_unwinding) return;
    }
    rt_ret_stdcall(cpu.eax, 0);
}

/* ---- Final positions (vtable +0x68, 0x5e2500) ---- */

void o_005e2500(void);

/* thiscall (club, stage as a byte, a, b, c), ret 0x14. The original maps the places of a group stage (stage
 * below 2, 0x5e2516) and passes the knockout's on. It loses this at 0x5e2504, so the test cannot be a site.
 * With 16 teams group D (stage 2) takes the group branch and the knockout 3 the knockout branch. */
RT_WRAP(005e2500, copa_positions)
{
    /* Zones of 6: a place of a zone gives the overall place (current +0x73, best +0x74, worst +0x75 of the record):
     * 5 for the top four and 9 for the others, the best 1 and 9. The knockout branch (stage 2) writes them as they
     * come. A place of 0 stays. */
    if (zones(cpu.ecx)) {
        int stage = (int8_t)rd8(g_mem, cpu.esp + 8u);
        for (uint32_t at = 0xc; stage < ZONE_KO && at <= 0x14; at += 4) {
            int p = rd8(g_mem, cpu.esp + at);
            if (p) wr8(g_mem, cpu.esp + at, p > 4 ? 9u : at == 0x10 ? 1u : 5u);
        }
        wr8(g_mem, cpu.esp + 8u, 2);
    }
    if (copa16(cpu.ecx) >= 0) {
        int stage = (int8_t)rd8(g_mem, cpu.esp + 8u);
        if (stage == 2) wr8(g_mem, cpu.esp + 8u, 0);
        else if (stage == KO) wr8(g_mem, cpu.esp + 8u, 2);
    }
    o_005e2500();
}

/* ---- The knockout stage (vtable +0x30 0x40f590, builder 0x5e18a0) ---- */

void o_0040f590(void);

/* vtable +0x30 of the Copa America and the Asian Cup (0x96b430, 0x967644): a jump to vtable +0x30 of stage[2]
 * (0x40f590..0x40f598). The Asian Cup's stage index is a site of season_intl_cups.c (0x40f593). For a Copa
 * America of 16 the jump goes to stage[3]. */
/* One wrap of 0x40f590 serves every slice. Slice 26's season_club_world_history_thunk() (season_change.h,
 * season_kind_club_world.c: the Club World Championship's knockout of Form K and Form G) runs first and gives 1
 * when it handled the call. */

RT_WRAP(0040f590, copa_asian_final_stage)
{
    uint32_t self = cpu.ecx;
    if (season_club_world_history_thunk() || rt_unwinding) return;
    cpu.ecx = self;
    int ko = zones(self) ? ZONE_KO : KO;
    if (copa16(self) < 0 && ko == KO) {
        o_0040f590();
        return;
    }
    uint32_t stage = rd32(g_mem, rd32(g_mem, self + 0xcu) + 4u * (uint32_t)ko);
    cpu.ecx = stage;
    rt_call(rd32(g_mem, rd32(g_mem, stage) + 0x30u));
}

static uint32_t table_club(uint32_t stage, int pos)
{
    uint32_t table = readable(stage) ? rd32(g_mem, stage + TABLE) : 0;
    return readable(table) ? rd32(g_mem, table + (uint32_t)pos * ROW_SIZE) : 0;
}

/* The knockout of 16 teams: the top two of 4 groups in the bracket of the edition. The original (0x5e18a0)
 * ranks the thirds of 3 groups, draws the 8 at random (0x4afb40 at 0x5e1b94), makes the template (index 2,
 * 0x5e1bab) and the Cup_Stage of 8 at stage[2] (0x5e1bfc, argument 11 is 0) and starts it (0x5e1c9c). */
static void knockout_stage(uint32_t self, uint32_t ko, const uint32_t club[8])
{
    uint32_t stages = rd32(g_mem, self + 0xcu);
    if ((int)rd32(g_mem, self + 0x2cu) <= (int)ko || !readable(stages)) {
        fprintf(stderr, "recomp: season intl: goldcup %d: %d stages, no room for the knockout\n", year_of(self),
                (int)rd32(g_mem, self + 0x2cu));
        return;
    }
    uint32_t teams = game_malloc(8u * 4u), out = game_malloc(8);
    if (rt_unwinding) return;
    if (!teams || !out) {                               /* no leak when only one block came */
        if (teams) game_free(teams);
        if (out) game_free(out);
        return;
    }
    for (int k = 0; k < 8; k++) wr32(g_mem, teams + 4u * (uint32_t)k, club[k]);
    uint32_t xa[4] = {ko, out, out + 4u, 0};
    uint32_t tmpl = vcall(self, 0x3cu, 4, xa);
    if (rt_unwinding) return;
    uint32_t ba[1] = {0xb2}, zero[1] = {0};
    uint32_t cup = call_cdecl(GAME_NEW, 1, ba);
    if (rt_unwinding) return;
    if (readable(cup)) {
        uint32_t ca[15] = {self, 8, teams, (uint32_t)(int16_t)rd16(g_mem, out), rd32(g_mem, self + 4u), tmpl,
                           (uint32_t)year_of(self), ko, 4, (uint32_t)(int16_t)rd16(g_mem, out + 4u), 0x14, 0, 0, 0, 0};
        cup = call_this(CUP_STAGE_NEW, cup, 15, ca);
        if (rt_unwinding) return;
    } else {
        cup = 0;
    }
    wr32(g_mem, stages + 4u * ko, cup);
    game_free(teams);
    game_free(tmpl);
    game_free(out);
    if (rt_unwinding) return;
    if (!cup) {
        fprintf(stderr, "recomp: season intl: goldcup %d: no knockout stage\n", year_of(self));
        return;
    }
    call_this(CUP_START, cup, 1, zero);
    if (rt_unwinding) return;
    wr32(g_mem, self + 0x30u, ko);
    if (logging()) fprintf(stderr, "recomp: season intl: goldcup %d quarter-finals\n", year_of(self));
}

static void knockout16(int e, uint32_t self)
{
    /* e < 0: the two zones of the Copa of 2020 (slice 29). */
    int groups = e >= 0 ? GROUPS : 2;
    uint32_t stages = rd32(g_mem, self + 0xcu), g[GROUPS] = {self}, club[8];
    for (int i = 1; i < groups; i++) g[i] = readable(stages) ? rd32(g_mem, stages + 4u * (uint32_t)(i - 1)) : 0;
    for (int k = 0; k < 8; k++) {
        const char *b = e >= 0 ? bracket_of(e, self, k) : zone_bracket[k];
        club[k] = table_club(g[b[1] - 'A'], b[0] - '1');
    }
    knockout_stage(self, (uint32_t)(e >= 0 ? KO : ZONE_KO), club);
}

/* 0.7.4 slice 28c (C33): the quarter-finals of a Gold Cup of three groups in the bracket of its edition, in place of the
 * class's draw by chance (0x4afb40 at 0x5e1b94). The two best thirds by points, goal difference and goals, per match, as a
 * group can be a team short (L28); level: the first group (the pages name no case). Returns 0 when a place has no team. */
static int knockout12(uint32_t self)
{
    uint32_t stages = rd32(g_mem, self + 0xcu), g[3] = {self, 0, 0}, club[8];
    double score[3];
    for (int i = 0; i < 2 && readable(stages); i++) g[i + 1] = rd32(g_mem, stages + 4u * (uint32_t)i);
    for (int i = 0; i < 3; i++) {
        uint32_t table = readable(g[i]) ? rd32(g_mem, g[i] + TABLE) : 0;
        if (!readable(table) || (int16_t)rd16(g_mem, g[i] + 0x3eu) < 2) return 0;
        score[i] = (int16_t)rd16(g_mem, g[i] + 0x3eu) < 3 ? -1e9 : season_chain_row_score(g[i], table + 2u * ROW_SIZE);
    }
    int worst = 0;
    for (int i = 1; i < 3; i++)
        if (score[i] <= score[worst]) worst = i;
    char thirds[2] = {(char)(worst == 0 ? 'B' : 'A'), (char)(worst == 2 ? 'B' : 'C')}, place[8][3];
    if (!season_gold_bracket12(year_of(self), thirds, place)) return 0;
    for (int k = 0; k < 8; k++) {
        int row = place[k][0] - '1', group = place[k][1] - 'A';
        club[k] = row < (int16_t)rd16(g_mem, g[group] + 0x3eu) ? table_club(g[group], row) : 0;
        if (!readable(club[k])) return 0;
    }
    knockout_stage(self, 2u, club);
    return 1;
}

void o_005e18a0(void);

/* copa_america::create_knockout_stage, thiscall (), from the stage step 0x5e1620 (0x5e16a4) when the stage index
 * reaches ko (site 0x5e169f). */
RT_WRAP(005e18a0, copa_knockout)
{
    uint32_t self = cpu.ecx;
    int e = copa16(self);
    if (e < 0 && !zones(self)) {
        int made = season_gold_cup_of(self) && knockout12(self);
        if (rt_unwinding) return;
        if (made) {
            rt_ret_stdcall(cpu.eax, 0);
            return;
        }
        if (season_gold_cup_of(self))
            fprintf(stderr, "recomp: season gold cup %d: no bracket, the class draws the quarter-finals\n", year_of(self));
    }
    if (e < 0 && !zones(self)) {
        o_005e18a0();
        return;
    }
    knockout16(e, self);
    if (rt_unwinding) return;
    rt_ret_stdcall(cpu.eax, 0);
}
