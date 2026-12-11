/* The Belgian third tier in its real structure (0.7.4 slice 13b, issue 180: P65, X01, X12 and the 2008/09 round). The seasons
 * are in season_bel_third_plan.c.
 *
 * The original. BelThird (vtable 0x967b48, record [0x9cf7c4]) always plays two groups of 16: the league object is group A
 * (fill_league_table 0x4224e0: 16 at 0x4224f2, the clubs whose +0x60 is Third Division A [0x9cf5a4]) and stage 0 is group B
 * (create_group_b_stage 0x422970, +0x60 Third Division B [0x9cf5a8], the count of A). Stages 1 to 6 are the period tables
 * (add_result 0x422c50, 10 rounds each), 7 the title decider, 8 the promotion round and 9 the relegation round
 * (advance_stage 0x423640), ten in all (+0x2c at 0x42175d, the array of 0x28 bytes at 0x421764). The season change is
 * BelFirst's: the chain 0x41ee80 moves the clubs between the First, Second and Third Divisions, 0x41ec90 exchanges clubs
 * with the Fourth Divisions (it reads stage 9 and the rows of both groups by A's count), 0x41ef70 deals 32 clubs into
 * the two groups by longitude (with fewer clubs it writes +0x60 through stale stack words, 0x41f009..0x41f01d), and then
 * each division makes its new table (0x41ec4b, 0x41ec5e).
 *
 * Here, in a season of a structure of its own (changing rules or not, the league sizes on):
 * - set_up_rules 0x4226f0 runs first in the constructor and in start_new_season, so the clubs are dealt there (deal): the
 *   division takes its best clubs from the Fourth Divisions or sends its worst there (with changing rules on the size step
 *   has done it already: season_bel_third_want), and each club gets its group. Then the places, the stage count and an
 *   array of that size (a load makes an array of +0x2c slots, 0x688e53).
 * - fill_league_table and create_group_b_stage take the clubs of their group, as many as there are.
 * - create_schedule 0x421a00 gives the rounds of the group.
 * - There are no period tables, so add_result and update_positions_and_status are the base League's.
 * - The stages of the season come after group B (season_po_shapes.h): advance_stage, or for the ACFF groups the day's
 *   update once that division's 22 rounds are over.
 * - Before the chain the rows get the statuses that the stages decided (season_bel_third_settle).
 * The saved state is the stage array and +0x2c, so the save format does not change. A save of an older build holds +0x2c
 * 10 and plays its season on as it began.
 *
 * 2008/09: the class's structure with the stages 8 (preliminary tie), 10 to 13 (the four ties) and 14 (semi-finals and
 * final), 15 in all.
 *
 * The pairs of 0x689c80 take the rows of status 3 of the Second Division from the top (0x689d1a), so with more of them
 * than clubs that go up only the lowest keep it (season_bel_third_share); the size step sends the others.
 *
 * RECOMP_BEL_THIRD=off (test switch) keeps the class. */
#include "win.h"
#include "season_english.h"
#include "season.h"
#include "season_bel_playoffs.h"
#include "season_bel_second.h"
#include "season_bel_third.h"
#include "season_bel_third_plan.h"
#include "season_change.h"
#include "season_clubs.h"
#include "season_league.h"
#include "season_names.h"
#include "season_po_shapes.h"
#include "season_second_teams.h"
#include "season_shape.h"
#include "season_sizes.h"
#include "season_template.h"
#include "season_rules.h"

#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define FILE_THIRD "bel_third"
#define VT_THIRD 0x00967b48u
#define KEY_BELGIUM 0x9cf244u
#define KEY_FIRST 0x9cf59cu
#define KEY_SECOND 0x9cf5a0u
#define KEY_THIRD 0x9cf7c4u
#define KEY_THIRD_A 0x9cf5a4u
#define KEY_THIRD_B 0x9cf5a8u
#define KEY_FOURTH 0x9cf7d4u            /* Fourth A to D, 0x9cf7d4..0x9cf7e0 */
#define FOURTHS 4

#define NATION_COUNT 0xae2350u
#define CLUB_STADIUM 0x69u              /* 0x53fd76 */
#define STADIUM_CITY 0x38u              /* 0x53fd7d */
#define CITY_LATITUDE 0x23u             /* a double, 0x53fd98 */
#define CITY_LONGITUDE 0x2bu            /* a double, 0x53fea8 */
#define CLUB_ZONE 0x60u

#define COMP_RECORD 4u
#define COMP_STATS 8u
#define COMP_STAGES 0xcu
#define COMP_STAGE_COUNT 0x2cu
#define COMP_STAGE_LAST 0x30u
#define COMP_MEETINGS 0x3cu
#define COMP_CLUBS 0x3eu
#define COMP_YEAR 0x40u
#define COMP_MATCHES 0xa7u
#define COMP_TABLE 0xb1u
#define COMP_COMPLETE 0xddu
#define UP 0xbeu
#define UP_PLAYOFF 0xbfu
#define DOWN_PLAYOFF 0xc0u
#define DOWN 0xc1u
#define VT_FINISH 0xa4u
#define STAGE_TYPE 0x43u                /* 1 Cup_Stage, 2 League_Stage */
#define DATE_SIZE 0x41u
#define ST_DOWN_PLAYOFF 2
#define ST_STAYS 0xfe

#define CLASS_STAGES 10
#define X24_STAGES 15                   /* the class's ten, four ties and a knockout of four */
#define X24_FIRST_TIE 10
#define X24_FORM "B3vA3.2,T16vA1.2,T15vB1.2,T17vW.2,B2vA2.2,sf2.f2"
#define X24_LAST 14
#define CLASS_LAST 9
#define MAX_CLUBS 64
#define GROUP_MAX 8                     /* SEASON_PO_GROUP_MAX */
#define NAME_VV 0x7f14                  /* stage names of our own (season_round_names_game.c) */
#define NAME_ACFF 0x7f15
#define NAME_GROUP_A 0x41f

#define F_ADD_ROW 0x00687430u           /* League::init_table_row, thiscall (row, club, 0, 0), ret 0x10 (0x422642) */
#define F_ADD_RESULT 0x00685d30u        /* League::add_result, thiscall (match, stats), as 0x422c5f */
#define F_STATUS 0x00684cd0u            /* League::update_positions_and_status (0x422f79) */
#define F_NEWS 0x0048c6d0u              /* Comp::build_fate_news_text */
#define F_CHAIN 0x00689c80u             /* league_promote_and_relegate, thiscall here (upper, lower, 1, 1, -1, -1) */
#define F_UP 0x006830b0u                /* thiscall (club, record, 1), 0x41ecde */
#define F_DOWN 0x006831a0u              /* thiscall (club, record, 1), 0x41ed3d */
#define F_NEW 0x00944cf1u
#define F_LEAGUE_STAGE 0x0068b100u      /* League_Stage::League_Stage, thiscall, 22 arguments (0x422b92) */
#define F_PREDICTED 0x004a2540u         /* Comp_Stats, thiscall (club, value), 0x42416f */
#define F_QSORT 0x00945333u
#define F_STRENGTH 0x004b07d0u          /* the comparator of 0x424143 */

static uint32_t call_cdecl(uint32_t fn, int nargs, const uint32_t *args)
{
    Cpu saved = cpu;
    uint32_t r = rt_callback(fn, nargs, args);
    if (!rt_unwinding) cpu = saved;
    return r;
}

static int on(void)
{
    static int off = -1;
    if (off < 0) off = st_env_is("RECOMP_BEL_THIRD", "off");
    return !off && season_sizes_on() && season_game_changes() && season_rules_count();
}

static void say(uint32_t third, const char *fmt, ...)
{
    va_list ap;
    fprintf(stderr, "recomp: bel third: %d: ", (int16_t)rd16(g_mem, third + COMP_YEAR));
    va_start(ap, fmt);
    vfprintf(stderr, fmt, ap);
    va_end(ap);
}

static const char *name_of(uint32_t club) { return st_readable(club) ? season_english_field(club, ST_CLUB_NAME) : "?"; }

static uint32_t third_league(void)
{
    uint32_t third = st_league_of(KEY_THIRD);
    return st_readable(third) && rd32(g_mem, third) == VT_THIRD ? third : 0;
}

static int season_of(uint32_t third) { return season_sizes_row_season(third, FILE_THIRD); }

/* The season of the rules row of the edition `year` (a game with changing rules off keeps its start season's). */
static int edition_season(uint32_t third, int year)
{
    return season_changing_rules() ? season_sizes_edition(FILE_THIRD, year) : season_of(third);
}

/* The form by the season alone. In the constructor the object is not in the table of the competitions yet, so the vtable
 * tells. */
static int form_made(uint32_t third, SeasonBelThird *f)
{
    memset(f, 0, sizeof *f);
    if (!on() || !st_readable(third) || rd32(g_mem, third) != VT_THIRD) return SEASON_BEL3_CLASS;
    int season = season_of(third);
    return season >= 0 ? season_bel_third_form(season, f) : SEASON_BEL3_CLASS;
}

static int base_stage(const SeasonBelThird *f) { return f->groups == 2 ? 1 : 0; }

/* The form of an edition that has its stages (the count of set_up_rules tells it from a save of an older build). */
static int own(uint32_t third, SeasonBelThird *f)
{
    SeasonBelThird x;
    if (!f) f = &x;
    if (form_made(third, f) == SEASON_BEL3_CLASS) return 0;
    int count = (int32_t)rd32(g_mem, third + COMP_STAGE_COUNT), full = base_stage(f) + f->stages;
    /* A round that could not be made takes its stage off the count (no_more). */
    return count >= 0 && count <= full;
}

static int x24(uint32_t third)
{
    return on() && st_readable(third) && rd32(g_mem, third) == VT_THIRD && season_bel_third_x24(season_of(third)) &&
           (int32_t)rd32(g_mem, third + COMP_STAGE_COUNT) == X24_STAGES;
}

int season_bel_third_own(uint32_t third) { return own(third, NULL); }

int season_bel_third_holds(uint32_t third) { return own(third, NULL) || x24(third); }

int season_bel_third_has_b(uint32_t third)
{
    SeasonBelThird f;
    return !own(third, &f) || f.groups == 2;
}

const char *season_bel_third_name(int id) { return id == NAME_VV ? "VV" : id == NAME_ACFF ? "ACFF" : NULL; }

/* ---- Clubs ---- */

static uint32_t club_table(int *count)
{
    uint32_t t = st_clubs(count);
    *count -= 2 * (int)rd32(g_mem, NATION_COUNT);
    return t;
}

static uint32_t division_of(uint32_t club) { return rd32(g_mem, club + ST_CLUB_DIVISION); }

static int is_fourth(uint32_t division)
{
    for (int k = 0; st_readable(division) && k < FOURTHS; k++)
        if (division == st_comp_of(KEY_FOURTH + 4u * (uint32_t)k)) return 1;
    return 0;
}

static double city_number(uint32_t club, uint32_t at)
{
    uint32_t stadium = rd32(g_mem, club + CLUB_STADIUM), city = st_readable(stadium) ? rd32(g_mem, stadium + STADIUM_CITY) : 0;
    double v = 0;
    if (st_readable(city)) memcpy(&v, g_mem + city + at, sizeof v);
    return v;
}

/* 1 ACFF, 0 VV. */
static int wing_of(uint32_t club)
{
    int w = season_bel_third_wing(name_of(club));
    if (w >= 0) return w;
    double lat = city_number(club, CITY_LATITUDE);
    return lat > 0 && season_bel_third_wing_of(lat);
}

/* The clubs of the division of one group (0 A, 1 B), in the club table's order. */
static int group_clubs(int group, uint32_t *out, int max)
{
    int count, n = 0;
    uint32_t t = club_table(&count), rec = st_comp_of(KEY_THIRD), zone = st_comp_of(group ? KEY_THIRD_B : KEY_THIRD_A);
    for (int i = 0; t && i < count && n < max; i++) {
        uint32_t c = t + (uint32_t)i * ST_CLUB_SIZE;
        if (division_of(c) == rec && rd32(g_mem, c + CLUB_ZONE) == zone) out[n++] = c;
    }
    return n;
}

/* The clubs that went down to the Fourth Divisions at this season change: they do not come back in the same change. */
static uint32_t went[MAX_CLUBS];
static int nwent;

static int just_down(uint32_t club)
{
    for (int i = 0; i < nwent; i++)
        if (went[i] == club) return 1;
    return 0;
}

/* The best Fourth Division club by reputation (of a wing, or -1 any), not in skip. */
static uint32_t best_fourth(int wing, const uint32_t *skip, int nskip)
{
    int count;
    uint32_t t = club_table(&count), best = 0, rec = st_comp_of(KEY_THIRD);
    for (int i = 0; t && i < count; i++) {
        uint32_t c = t + (uint32_t)i * ST_CLUB_SIZE;
        if (!is_fourth(division_of(c)) || !st_nation_is(c, KEY_BELGIUM) || just_down(c) || season_bel_barred(c, rec) ||
            season_clubs_reserve_name(name_of(c)) || (wing >= 0 && wing_of(c) != wing))
            continue;
        int no = 0;
        for (int k = 0; k < nskip; k++) no |= skip[k] == c;
        if (!no && (!best || (int16_t)rd16(g_mem, c + ST_CLUB_REPUTATION) > (int16_t)rd16(g_mem, best + ST_CLUB_REPUTATION)))
            best = c;
    }
    return best;
}

/* The Fourth Division of a wing that holds the fewest clubs: A and B for VV, C and D for ACFF (A to D by longitude in
 * the databases; the game plays none of them). */
static uint32_t fourth_for(uint32_t club)
{
    int count, have[FOURTHS] = {0}, first = wing_of(club) ? 2 : 0;
    uint32_t t = club_table(&count);
    for (int i = 0; t && i < count; i++)
        for (int k = first; k < first + 2; k++)
            have[k] += division_of(t + (uint32_t)i * ST_CLUB_SIZE) == st_comp_of(KEY_FOURTH + 4u * (uint32_t)k);
    return st_comp_of(KEY_FOURTH + 4u * (uint32_t)(have[first] <= have[first + 1] ? first : first + 1));
}

static void move(uint32_t club, uint32_t rec, int up, int creating)
{
    uint32_t first = st_league_of(KEY_FIRST), a[3] = {club, rec, 1};
    if (creating || !st_readable(first)) {
        wr32(g_mem, club + ST_CLUB_DIVISION, rec);
        return;
    }
    st_call_this(up ? F_UP : F_DOWN, first, 3, a);
}

typedef struct { uint32_t club; double key; } Placed;

static int by_key(const void *x, const void *y)
{
    const Placed *a = x, *b = y;
    if (a->key != b->key) return a->key < b->key ? -1 : 1;
    return a->club < b->club ? -1 : a->club > b->club;
}

/* Brings the division to the clubs of the form, each in its group. */
static void deal(uint32_t third, const SeasonBelThird *f, int creating)
{
    int count, n = 0, wings[2] = {0, 0}, want = f->size[0] + (f->groups == 2 ? f->size[1] : 0), came = 0, left = 0;
    uint32_t t = club_table(&count), rec = st_comp_of(KEY_THIRD), za = st_comp_of(KEY_THIRD_A), zb = st_comp_of(KEY_THIRD_B);
    uint32_t list[MAX_CLUBS];
    int merged = 0;
    if (!t || !st_readable(rec) || !st_readable(za) || !st_readable(zb)) return;
    /* A new game: the clubs sit in the data's divisions A and B (the merge of 0x4224fa..0x422554). In a season of one
     * division the clubs of B go to the Fourth Divisions. */
    for (int i = 0; creating && i < count; i++) {
        uint32_t c = t + (uint32_t)i * ST_CLUB_SIZE, d = division_of(c);
        if (d != za && d != zb) continue;
        if (d == zb && f->groups == 1) {
            move(c, fourth_for(c), 0, 1);
            continue;
        }
        wr32(g_mem, c + CLUB_ZONE, d);
        wr32(g_mem, c + ST_CLUB_DIVISION, rec);
        merged = 1;
    }
    for (int i = 0; i < count && n < MAX_CLUBS; i++) {
        uint32_t c = t + (uint32_t)i * ST_CLUB_SIZE;
        if (division_of(c) != rec) continue;
        list[n++] = c;
        if (f->acff) wings[wing_of(c)]++;
    }
    for (; n > want && !rt_unwinding; n--, left++) {
        int worst = -1, g = f->acff && wings[1] > f->size[1] ? 1 : 0;
        for (int pass = 0; pass < 2 && worst < 0; pass++)
            for (int i = 0; i < n; i++) {
                if (!creating && season_sizes_is_human(list[i])) continue;
                if (f->acff && !pass && wing_of(list[i]) != g) continue;
                if (worst < 0 || (int16_t)rd16(g_mem, list[i] + ST_CLUB_REPUTATION) <
                                     (int16_t)rd16(g_mem, list[worst] + ST_CLUB_REPUTATION))
                    worst = i;
            }
        if (worst < 0) break;
        if (f->acff) wings[wing_of(list[worst])]--;
        if (nwent < MAX_CLUBS) went[nwent++] = list[worst];
        move(list[worst], fourth_for(list[worst]), 0, creating);
        list[worst] = list[n - 1];
    }
    /* With changing rules on the size step has filled the division. A new game plays with the clubs of the real season
     * that the database holds (L28), and never with another in the place of a missing club. */
    for (; !creating && n < want && n < MAX_CLUBS && !rt_unwinding; came++) {
        uint32_t c = best_fourth(f->acff ? wings[1] < f->size[1] : -1, NULL, 0);
        if (!c) c = best_fourth(-1, NULL, 0);
        if (!c) break;
        if (f->acff) wings[wing_of(c)]++;
        move(c, rec, 1, 0);
        list[n++] = c;
    }
    /* Each wing keeps its count: a club too many of one goes down, the best club of the other comes up. */
    for (int g = 0; f->acff && !creating && g < 2 && !rt_unwinding; g++)
        while (n == want && wings[g] > f->size[g] && !rt_unwinding) {
            uint32_t c = best_fourth(!g, NULL, 0);
            int worst = -1;
            for (int i = 0; i < n; i++)
                if (wing_of(list[i]) == g && !season_sizes_is_human(list[i]) &&
                    (worst < 0 || (int16_t)rd16(g_mem, list[i] + ST_CLUB_REPUTATION) <
                                      (int16_t)rd16(g_mem, list[worst] + ST_CLUB_REPUTATION)))
                    worst = i;
            if (!c || worst < 0 || rt_unwinding) break;
            if (nwent < MAX_CLUBS) went[nwent++] = list[worst];
            move(list[worst], fourth_for(list[worst]), 0, 0);
            if (rt_unwinding) break;
            move(c, rec, 1, 0);
            list[worst] = c;
            wings[g]--;
            wings[!g]++;
            came++, left++;
        }
    nwent = 0;
    if (rt_unwinding) return;
    if (f->groups == 1) {
        for (int i = 0; i < n; i++) wr32(g_mem, list[i] + CLUB_ZONE, za);
    } else if (!creating || !merged) {
        /* 2015/16: by longitude, the west in A, as 0x41ef70 deals. From 2024/25 the ACFF clubs, the southern ones first. */
        Placed p[MAX_CLUBS];
        for (int i = 0; i < n; i++) {
            p[i].club = list[i];
            p[i].key = f->acff ? city_number(list[i], CITY_LATITUDE) + (wing_of(list[i]) ? 0 : 1000)
                               : city_number(list[i], CITY_LONGITUDE);
        }
        qsort(p, (size_t)n, sizeof p[0], by_key);
        int first = f->acff ? (n == want ? f->size[1] : n * f->size[1] / want) : (n == want ? f->size[0] : n / 2);
        for (int i = 0; i < n; i++) wr32(g_mem, p[i].club + CLUB_ZONE, (i < first) == !f->acff ? za : zb);
    }
    uint32_t tmp[MAX_CLUBS];
    int na = group_clubs(0, tmp, MAX_CLUBS), nb = group_clubs(1, tmp, MAX_CLUBS);
    say(third, "%d and %d clubs (the row %d and %d), %d came up, %d went down\n", na, nb, f->size[0],
        f->groups == 2 ? f->size[1] : 0, came, left);
}

/* ---- The edition ---- */

static void set_stages(uint32_t third, int count)
{
    uint32_t old = rd32(g_mem, third + COMP_STAGES);
    int slots = count > CLASS_STAGES ? count : CLASS_STAGES;
    uint32_t arr = season_sizes_game_malloc(4u * (uint32_t)slots);
    if (!arr) return;
    for (int i = 0; i < slots; i++) wr32(g_mem, arr + 4u * (uint32_t)i, 0);
    wr32(g_mem, third + COMP_STAGES, arr);
    if (st_readable(old)) season_sizes_game_free(old);
    wr32(g_mem, third + COMP_STAGE_COUNT, (uint32_t)count);
}

/* BelThird::set_up_rules 0x4226f0, thiscall, no arguments: before the first stage of an edition (+0x30 is -1 at
 * 0x42175a and 0x422816). */
void o_004226f0(void);
RT_WRAP(004226f0, bel_third_rules)
{
    uint32_t self = cpu.ecx;
    SeasonBelThird f;
    if (!on() || !st_readable(self) || (int32_t)rd32(g_mem, self + COMP_STAGE_LAST) >= 0) {
        o_004226f0();
        return;
    }
    Cpu saved = cpu;
    int kind = form_made(self, &f), season = season_of(self);
    int count = kind == SEASON_BEL3_OWN ? base_stage(&f) + f.stages : season_bel_third_x24(season) ? X24_STAGES : CLASS_STAGES;
    /* A new array each edition: the constructor's has ten slots, one that a load made has the +0x2c of the save. */
    if (kind == SEASON_BEL3_OWN || count != CLASS_STAGES || (int32_t)rd32(g_mem, self + COMP_STAGE_COUNT) != CLASS_STAGES)
        set_stages(self, count);
    if (kind == SEASON_BEL3_OWN) deal(self, &f, season_change_is_creating());
    if (rt_unwinding) return;
    cpu = saved;
    o_004226f0();
    if (rt_unwinding) return;
    if (count == X24_STAGES) season_shape_form(self, season, X24_FORM);
    if (kind != SEASON_BEL3_OWN) return;
    saved = cpu;
    wr16(g_mem, self + COMP_MEETINGS, (uint16_t)f.meetings);
    g_mem[self + UP] = (uint8_t)f.up[0];
    g_mem[self + UP_PLAYOFF] = (uint8_t)f.mini;
    g_mem[self + DOWN_PLAYOFF] = 0;
    g_mem[self + DOWN] = (uint8_t)f.down[0];
    if (f.mini) season_shape_ladder(self, season, f.mini);
    if (f.reform) season_shape_ladder(self, season, 8);
    if (f.round) season_shape_playout(self, season, 4);
    if (f.acff) {
        season_shape_ladder(self, season, 6);
        season_shape_playout(self, season, 6);
    }
    season_shape_form(self, season, f.form);
    cpu = saved;
}

/* The first date of the class on the weeks of the season: `rounds` dates over `weeks` weeks. */
static uint32_t weekly(uint32_t self, uint32_t old, int have, int rounds, int weeks)
{
    int base = (int16_t)rd16(g_mem, self + COMP_YEAR);
    int first = season_template_day(base, (int16_t)rd16(g_mem, old + 2), (int16_t)rd16(g_mem, old));
    uint32_t t = season_sizes_game_malloc((uint32_t)rounds * DATE_SIZE);
    for (int k = 0; t && k < rounds; k++) {
        uint32_t to = t + (uint32_t)k * DATE_SIZE;
        int y, d;
        memcpy(g_mem + to, g_mem + old + (uint32_t)(k < have ? k : have - 1) * DATE_SIZE, DATE_SIZE);
        season_template_split(base, first + 7 * season_bel_third_week(k, rounds, weeks), &y, &d);
        wr16(g_mem, to, (uint16_t)d);
        wr16(g_mem, to + 2, (uint16_t)y);
    }
    return t;
}

/* BelThird::create_schedule 0x421a00, thiscall (stage, &count, &name, &flag), ret 0x10. Stage -1 is group A, 0 B. */
void o_00421a00(void);
RT_WRAP(00421a00, bel_third_schedule)
{
    uint32_t self = cpu.ecx, count_at = rt_arg(1), name_at = rt_arg(2), club[MAX_CLUBS];
    int stage = (int8_t)(rt_arg(0) & 0xff);
    SeasonBelThird f;
    int kind = stage < 1 ? form_made(self, &f) : SEASON_BEL3_CLASS;
    o_00421a00();
    if (rt_unwinding || kind != SEASON_BEL3_OWN || !st_readable(cpu.eax) || !st_readable(count_at)) return;
    int g = stage == 0, have = (int16_t)rd16(g_mem, count_at), n = group_clubs(g, club, MAX_CLUBS);
    int rounds = season_bel_third_rounds(n, g ? 2 : f.meetings);
    uint32_t old = cpu.eax, dates = 0;
    if (have < 1 || rounds < 1) return;
    if (f.weeks[g] >= rounds - 1) dates = weekly(self, old, have, rounds, f.weeks[g]);
    else if (rounds != have) dates = season_sizes_build_template(self, FILE_THIRD, old, have, rounds, SEASON_TEMPLATE_SHUFFLED);
    if (rt_unwinding) return;
    if (dates) {
        season_sizes_game_free(old);
        wr16(g_mem, count_at, (uint16_t)rounds);
    }
    cpu.eax = dates ? dates : old;
    if (st_readable(name_at))
        wr16(g_mem, name_at, (uint16_t)(f.acff ? (g ? NAME_ACFF : NAME_VV) : f.groups == 1 ? 0 : NAME_GROUP_A + g));
}

/* BelThird::fill_league_table 0x4224e0, thiscall, no arguments, 1 on success: the clubs of group A. */
void o_004224e0(void);
RT_WRAP(004224e0, bel_third_table)
{
    uint32_t self = cpu.ecx, club[MAX_CLUBS];
    SeasonBelThird f;
    if (form_made(self, &f) != SEASON_BEL3_OWN) {
        o_004224e0();
        return;
    }
    int n = group_clubs(0, club, MAX_CLUBS);
    uint32_t rows = n > 1 ? season_sizes_game_malloc((uint32_t)n * ST_ROW_SIZE) : 0;
    if (!rows) {
        rt_ret_stdcall(0, 0);
        return;
    }
    wr16(g_mem, self + COMP_CLUBS, (uint16_t)n);
    wr16(g_mem, self + COMP_MATCHES, 0xffff);       /* 0x687453 counts it again for the new count */
    wr32(g_mem, self + COMP_TABLE, rows);
    for (int i = 0; i < n && !rt_unwinding; i++) {
        uint32_t a[4] = {(uint32_t)i, club[i], 0, 0};
        st_call_this(F_ADD_ROW, self, 4, a);
    }
    if (!rt_unwinding) rt_ret_stdcall(1, 0);
}

/* BelThird::create_group_b_stage 0x422970, thiscall, no arguments. */
void o_00422970(void);
RT_WRAP(00422970, bel_third_group_b)
{
    uint32_t self = cpu.ecx, club[MAX_CLUBS];
    SeasonBelThird f;
    if (form_made(self, &f) != SEASON_BEL3_OWN) {
        o_00422970();
        return;
    }
    if (f.groups == 1) {
        rt_ret_cdecl(0);
        return;
    }
    Cpu saved = cpu;
    int n = group_clubs(1, club, MAX_CLUBS);
    uint32_t block = season_sizes_game_malloc(0x20), list = season_sizes_game_malloc(4u * MAX_CLUBS);
    if (n > 1 && block && list) {
        uint32_t count_at = block, name_at = block + 4, flag_at = block + 8, places = block + 0xc;
        uint32_t s[4] = {0, count_at, name_at, flag_at};
        uint32_t tmpl = st_call_this(rd32(g_mem, rd32(g_mem, self) + 0x3cu), self, 4, s);
        if (rt_unwinding) return;
        g_mem[places] = (uint8_t)f.up[1];
        g_mem[places + 1] = 0;
        g_mem[places + 2] = 0;
        g_mem[places + 3] = (uint8_t)f.down[1];
        for (int i = 0; i < n; i++) wr32(g_mem, list + 4u * (uint32_t)i, club[i]);
        uint32_t sz[1] = {0xee}, stage = call_cdecl(F_NEW, 1, sz);
        if (rt_unwinding) return;
        /* The arguments of 0x422b33..0x422b92 with B's own count and places. */
        uint32_t a[22] = {self, (uint32_t)n, list, 2, rd32(g_mem, self + COMP_RECORD), tmpl, (uint32_t)(int16_t)rd16(g_mem, count_at),
                          g_mem[self + 0xc2u], g_mem[self + 0xc3u], g_mem[self + 0xc4u], self + 0xc5u, places,
                          (uint32_t)(int16_t)rd16(g_mem, self + COMP_YEAR), 0, rd16(g_mem, name_at), g_mem[self + 0x51u], 1, 0,
                          rd16(g_mem, self + 0xd9u), 0xffffffffu, 0, 2};
        if (st_readable(stage) && st_readable(tmpl)) stage = st_call_this(F_LEAGUE_STAGE, stage, 22, a);
        if (rt_unwinding) return;
        if (st_readable(tmpl)) season_sizes_game_free(tmpl);
        if (st_readable(stage)) {
            wr32(g_mem, rd32(g_mem, self + COMP_STAGES), stage);
            wr32(g_mem, self + COMP_STAGE_LAST, 0);
        }
    }
    if (block) season_sizes_game_free(block);
    if (list) season_sizes_game_free(list);
    cpu = saved;
    rt_ret_cdecl(0);
}

/* BelThird::add_result 0x422c50, thiscall (match, stats), ret 8: no period tables in a structure of its own. */
void o_00422c50(void);
RT_WRAP(00422c50, bel_third_result)
{
    uint32_t self = cpu.ecx, a[2] = {rt_arg(0), rt_arg(1)};
    if (!own(self, NULL)) {
        o_00422c50();
        return;
    }
    st_call_this(F_ADD_RESULT, self, 2, a);
    if (!rt_unwinding) rt_ret_stdcall(1, 2);
}

int season_bel_third_status(uint32_t third)
{
    if (!own(third, NULL)) return 0;
    st_call_this(F_STATUS, third, 0, NULL);
    return 1;
}

static uint32_t group_b(uint32_t third)
{
    SeasonBelThird f;
    return own(third, &f) && f.groups == 2 ? season_po_stage_at(third, 0) : 0;
}

/* BelThird::get_club_array 0x423f00, thiscall (&clubs, &count), ret 8. */
void o_00423f00(void);
RT_WRAP(00423f00, bel_third_clubs)
{
    uint32_t self = cpu.ecx, out = rt_arg(0), count_at = rt_arg(1), b = group_b(self);
    if (!own(self, NULL)) {
        o_00423f00();
        return;
    }
    int na, nb;
    uint32_t ta = st_table_of(self, &na), tb = st_table_of(b, &nb);
    uint32_t list = season_sizes_game_malloc(4u * (uint32_t)(na + nb + 1));
    wr32(g_mem, out, list);
    wr16(g_mem, count_at, (uint16_t)(list ? na + nb : 0));
    for (int i = 0; list && i < na + nb; i++)
        wr32(g_mem, list + 4u * (uint32_t)i,
             rd32(g_mem, i < na ? ta + (uint32_t)i * ST_ROW_SIZE : tb + (uint32_t)(i - na) * ST_ROW_SIZE));
    rt_ret_stdcall(0, 2);
}

/* BelThird::set_predicted_positions 0x424030, thiscall, no arguments: each group by strength (0x424143..0x42416f). */
void o_00424030(void);
RT_WRAP(00424030, bel_third_predicted)
{
    uint32_t self = cpu.ecx, stats = rd32(g_mem, self + COMP_STATS), groups[2] = {self, 0};
    if (!own(self, NULL) || !st_readable(stats)) {
        o_00424030();
        return;
    }
    groups[1] = group_b(self);
    for (int g = 0; g < 2 && !rt_unwinding; g++) {
        int n;
        uint32_t t = st_table_of(groups[g], &n), list = n > 0 ? season_sizes_game_malloc(4u * (uint32_t)n) : 0;
        if (!list) continue;
        for (int i = 0; i < n; i++) wr32(g_mem, list + 4u * (uint32_t)i, rd32(g_mem, t + (uint32_t)i * ST_ROW_SIZE));
        uint32_t q[4] = {list, (uint32_t)n, 4, F_STRENGTH};
        call_cdecl(F_QSORT, 4, q);
        for (int i = 0; i < n && !rt_unwinding; i++) {
            uint32_t a[2] = {rd32(g_mem, list + 4u * (uint32_t)i), (uint32_t)(3 * i + 1)};     /* the scale of 0x4241b0 */
            st_call_this(F_PREDICTED, stats, 2, a);
        }
        if (!rt_unwinding) season_sizes_game_free(list);
    }
    if (!rt_unwinding) rt_ret_stdcall(0, 0);
}

/* ---- The stages ---- */

static int rows_of(uint32_t league)
{
    int n;
    return st_table_of(league, &n) ? n : 0;
}

static uint32_t row_at(uint32_t league, int i) { return rd32(g_mem, league + COMP_TABLE) + (uint32_t)i * ST_ROW_SIZE; }
static uint32_t club_at(uint32_t league, int i) { return rd32(g_mem, row_at(league, i)); }
static uint8_t *status_at(uint32_t league, int i) { return &g_mem[row_at(league, i) + ST_ROW_STATUS]; }

static void set_row(uint32_t league, uint32_t club, int status)
{
    int at = st_readable(league) ? season_po_row_of(league, club) : -1;
    if (at >= 0) *status_at(league, at) = (uint8_t)status;
}

static void no_more(uint32_t third, const char *why)
{
    int last = (int32_t)rd32(g_mem, third + COMP_STAGE_LAST);
    wr32(g_mem, third + COMP_STAGE_COUNT, (uint32_t)(last + 1));
    season_shape_form(third, season_of(third), NULL);
    say(third, "fault: no more stages: %s\n", why);
}

/* A group of rows first .. first + n - 1 of a table with half their points, rounded up, at the stage index. */
static int make_group(uint32_t third, uint32_t league, int first, int n, int index, const char *what)
{
    uint32_t club[GROUP_MAX];
    int start[GROUP_MAX], days, k = 0, rows = rows_of(league);
    if (n > GROUP_MAX) return 0;
    for (int i = first; i < rows && k < n; i++) {
        int pts = season_po_points(league, club_at(league, i));
        club[k] = club_at(league, i);
        start[k++] = (pts + 1) / 2;
    }
    if (k < 2) return 0;
    if (!season_po_group_make(third, index, club, k, start, &days)) return 0;
    say(third, "%s:", what);
    for (int i = 0; i < k; i++) fprintf(stderr, "%s%.40s (%d points)", i ? ", " : " ", name_of(club[i]), start[i]);
    fprintf(stderr, ", %d days\n", days);
    return 1;
}

/* The round with the fourth tier: the third-tier club at home first against a VV club, the other VV club at home first
 * against the ACFF club. 2022/23: single matches, the ACFF club at home to it, the final at a neutral ground. */
static int make_round(uint32_t third, const SeasonBelThird *f, int index)
{
    int n = rows_of(third), place = n - f->down[0];
    uint32_t own_club = place >= 1 ? club_at(third, place - 1) : 0, club[4], pick[3];
    int two = f->round == SEASON_BEL3_TWO_LEGS;
    if (!st_readable(own_club)) return 0;
    for (int k = 0; k < 3; k++) {
        pick[k] = best_fourth(k == 2, pick, k);
        if (!pick[k]) pick[k] = best_fourth(-1, pick, k);
        if (!pick[k]) return 0;
    }
    club[0] = two ? own_club : pick[2];
    club[1] = two ? pick[0] : own_club;
    club[2] = two ? pick[1] : pick[0];
    club[3] = two ? pick[2] : pick[1];
    if (!season_po_knockout_make_at(third, index, club, 4, two ? 2 : 1, two ? 2 : 1, SEASON_PO_NAME_PLAYOFF,
                                    two ? SEASON_PO_VENUE_HOME : SEASON_PO_VENUE_NEUTRAL))
        return 0;
    set_row(third, own_club, ST_DOWN_PLAYOFF);
    say(third, "round with the fourth tier: %.40s v %.40s, %.40s v %.40s, %s\n", name_of(club[0]), name_of(club[1]),
        name_of(club[2]), name_of(club[3]), two ? "two legs" : "one match");
    return 1;
}

/* 2015/16: the 3rd to 6th of a group, drawn. The draw is the same for the same clubs and season. */
static int make_bracket(uint32_t third, uint32_t league, int index, const char *group)
{
    uint32_t club[4], seed = (uint32_t)(int16_t)rd16(g_mem, third + COMP_YEAR);
    if (rows_of(league) < 6) return 0;
    for (int i = 0; i < 4; i++) {
        club[i] = club_at(league, i + 2);
        seed = seed * 69069u + rd32(g_mem, club[i]);
    }
    for (int i = 3; i > 0; i--) {
        seed = seed * 69069u + 1u;
        int j = (int)((seed >> 16) % (uint32_t)(i + 1));
        uint32_t x = club[i];
        club[i] = club[j];
        club[j] = x;
    }
    if (!season_po_knockout_make(third, index, club, 4, 2, 2, SEASON_PO_NAME_PLAYOFF)) return 0;
    for (int i = 0; i < 4; i++) set_row(league, club[i], ST_PLAYOFF);
    say(third, "promotion round %s: %.40s v %.40s, %.40s v %.40s\n", group, name_of(club[0]), name_of(club[1]),
        name_of(club[2]), name_of(club[3]));
    return 1;
}

/* A day with the table and every stage so far complete (League::update_for_date 0x6849dc). */
static void advance(uint32_t third, const SeasonBelThird *f)
{
    int index = (int32_t)rd32(g_mem, third + COMP_STAGE_LAST) + 1, base = base_stage(f);
    if (f->acff) {                                  /* season_bel_third_update */
        if (!group_b(third)) no_more(third, "no ACFF division");
        return;
    }
    if (f->reform) {
        uint32_t w, l[2];
        if (index == base) {
            if (!make_bracket(third, third, base, "A") || !make_bracket(third, group_b(third), base + 1, "B"))
                if (!rt_unwinding) no_more(third, "a promotion round was not made");
        } else if (index == base + 2) {
            if (!season_po_knockout_winners(season_po_stage_at(third, base), &w, &l[0]) ||
                !season_po_knockout_winners(season_po_stage_at(third, base + 1), &w, &l[1]) ||
                !season_po_knockout_make(third, index, l, 2, 1, 2, SEASON_PO_NAME_PLAYOFF)) {
                if (!rt_unwinding) no_more(third, "the tie for the last place was not made");
            } else {
                say(third, "the last place: %.40s v %.40s\n", name_of(l[0]), name_of(l[1]));
            }
        }
        return;
    }
    if (index != base) return;
    if (f->mini && !make_group(third, third, 0, f->mini, index++, "promotion play-off")) {
        if (!rt_unwinding) no_more(third, "the mini league was not made");
        return;
    }
    if (rt_unwinding) return;
    if (f->round && !make_round(third, f, index) && !rt_unwinding) no_more(third, "the round with the fourth tier was not made");
}

/* The second-division clubs of the 2008/09 round: place 15, 16 and 17 of 19. */
static int x24_second(uint32_t club[3])
{
    uint32_t second = st_league_of(KEY_SECOND);
    int n = rows_of(second);
    if (n < 8) return 0;
    for (int k = 0; k < 3; k++) club[k] = club_at(second, n - 5 + k);
    return 1;
}

/* The first three of a group with the status of a period winner (1), then those of 0xff, in the order of the table. */
static int x24_group(uint32_t league, uint32_t out[3])
{
    int n = rows_of(league), have = 0, k = 0;
    for (int i = 0; i < n; i++) have += *status_at(league, i) == ST_PLAYOFF;
    for (int i = 0; i < n && have < 3; i++)
        if (*status_at(league, i) == ST_NONE) {
            *status_at(league, i) = ST_PLAYOFF;
            have++;
        }
    for (int i = 0; i < n && k < 3; i++)
        if (*status_at(league, i) == ST_PLAYOFF) out[k++] = club_at(league, i);
    return k == 3;
}

static uint32_t class_b(uint32_t third)
{
    uint32_t arr = rd32(g_mem, third + COMP_STAGES), b = st_readable(arr) ? rd32(g_mem, arr) : 0;
    return st_readable(b) ? b : 0;
}

int season_bel_third_round(uint32_t third)
{
    uint32_t a[3], b[3], s[3], second = st_league_of(KEY_SECOND);
    if (!x24(third) || !x24_group(third, a) || !x24_group(class_b(third), b) || !x24_second(s)) return 0;
    uint32_t pair[2] = {b[2], a[2]};
    if (!season_po_knockout_make(third, 8, pair, 2, 1, 2, SEASON_PO_NAME_PLAYOFF)) return 0;
    int n = rows_of(second);
    for (int i = n - 5; i < n; i++) *status_at(second, i) = i < n - 2 ? ST_DOWN_PLAYOFF : ST_DOWN;
    say(third, "promotion round: %.40s v %.40s first\n", name_of(pair[0]), name_of(pair[1]));
    return 1;
}

static void x24_advance(uint32_t third)
{
    int index = (int32_t)rd32(g_mem, third + COMP_STAGE_LAST) + 1;
    uint32_t a[3], b[3], s[3], w[4], l;
    if (index == X24_FIRST_TIE) {
        if (!season_po_knockout_winners(season_po_stage_at(third, 8), &w[0], &l) || !x24_group(third, a) ||
            !x24_group(class_b(third), b) || !x24_second(s)) {
            no_more(third, "the round of 2008/09 does not fill");
            return;
        }
        uint32_t tie[4][2] = {{s[1], a[0]}, {s[0], b[0]}, {s[2], w[0]}, {b[1], a[1]}};
        for (int k = 0; k < 4 && !rt_unwinding; k++) {
            if (!season_po_knockout_make(third, X24_FIRST_TIE + k, tie[k], 2, 1, 2, SEASON_PO_NAME_PLAYOFF)) {
                if (!rt_unwinding) no_more(third, "a tie of 2008/09 was not made");
                return;
            }
            say(third, "promotion round: %.40s v %.40s\n", name_of(tie[k][0]), name_of(tie[k][1]));
        }
    } else if (index == X24_LAST) {
        int ok = 1;
        for (int k = 0; k < 4; k++) ok &= season_po_knockout_winners(season_po_stage_at(third, X24_FIRST_TIE + k), &w[k], &l);
        if (!ok || !season_po_knockout_make(third, X24_LAST, w, 4, 2, 2, SEASON_PO_NAME_PLAYOFF))
            if (!rt_unwinding) no_more(third, "the semi-finals of 2008/09 were not made");
    }
}

/* BelThird::advance_stage 0x423640, thiscall, no arguments. */
void o_00423640(void);
RT_WRAP(00423640, bel_third_advance)
{
    uint32_t self = cpu.ecx;
    SeasonBelThird f;
    Cpu saved = cpu;
    if (own(self, &f)) advance(self, &f);
    else if (x24(self) && (int32_t)rd32(g_mem, self + COMP_STAGE_LAST) >= CLASS_LAST) x24_advance(self);
    else {
        o_00423640();
        return;
    }
    if (rt_unwinding) return;
    cpu = saved;
    rt_ret_cdecl(0);
}

void season_bel_third_update(uint32_t obj)
{
    SeasonBelThird f;
    if (!on() || obj != third_league() || !own(obj, &f) || !f.acff || (int32_t)rd32(g_mem, obj + COMP_STAGE_LAST) != 0 ||
        (int32_t)rd32(g_mem, obj + COMP_STAGE_COUNT) < 3)
        return;
    uint32_t b = group_b(obj);
    if (!b || !season_po_stage_done(b) || rt_unwinding) return;
    int half = rows_of(b) / 2;
    if (!make_group(obj, b, 0, half, 1, "ACFF promotion play-off") ||
        !make_group(obj, b, half, rows_of(b) - half, 2, "ACFF relegation play-off"))
        if (!rt_unwinding) no_more(obj, "a play-off group of the ACFF was not made");
}

/* 1 for a stage that this file made. */
static int own_stage(uint32_t third, int stage)
{
    SeasonBelThird f;
    if (own(third, &f)) return stage >= base_stage(&f);
    return x24(third) && (stage == 8 || stage >= X24_FIRST_TIE);
}

/* BelThird +0x44, a result of a club (club, code, stage, ...), thiscall, ret 0x18: the stages of this file decide at
 * the season change. */
void o_004230d0(void);
RT_WRAP(004230d0, bel_third_fate)
{
    int stage = (int8_t)g_mem[cpu.esp + 0xc];
    if (stage >= 0 && own_stage(cpu.ecx, stage)) rt_ret_stdcall(0, 6);
    else o_004230d0();
}

/* BelThird +0x48, the news of a match (thiscall, 10 arguments, the stage the third): the base function for them. */
void o_00423310(void);
RT_WRAP(00423310, bel_third_news)
{
    int stage = (int8_t)g_mem[cpu.esp + 0xc];
    if (season_bel_third_own(cpu.ecx) || (stage >= 0 && own_stage(cpu.ecx, stage))) rt_jump(F_NEWS);
    else o_00423310();
}

/* BelThird +0x68 0x4241b0, the progress of a club (club, stage, three codes), thiscall, ret 0x14: it scales the codes by
 * three in the stages 0 and 1 (0x4241c4), which are groups in the class and stages of this file here. */
void o_004241b0(void);
RT_WRAP(004241b0, bel_third_progress)
{
    uint32_t at = cpu.esp + 8;
    int stage = (int8_t)g_mem[at];
    if (stage >= 0 && stage < 2 && st_readable(cpu.ecx) && rd32(g_mem, cpu.ecx) == VT_THIRD && own_stage(cpu.ecx, stage))
        wr32(g_mem, at, 2);
    o_004241b0();
}

/* ---- The season change ---- */

/* The group's winner that may go up: more points, then no rounding, then the group's order. */
static uint32_t group_winner(uint32_t league, uint32_t stage, uint32_t *second)
{
    uint32_t order[MAX_CLUBS];
    int n = stage ? season_po_order(stage, order, MAX_CLUBS) : 0, pts[MAX_CLUBS], half[MAX_CLUBS], skip[MAX_CLUBS];
    if (second) *second = 0;
    if (rt_unwinding) return 0;
    for (int i = 0; i < n; i++) {
        pts[i] = season_po_points(stage, order[i]);
        half[i] = season_po_points(league, order[i]) & 1;
        skip[i] = season_bel_barred(order[i], st_comp_of(KEY_SECOND));
    }
    int best = season_bel_third_best(pts, half, skip, n);
    if (best < 0) return 0;
    if (second) {
        skip[best] = 1;
        int next = season_bel_third_best(pts, half, skip, n);
        *second = next >= 0 ? order[next] : 0;
    }
    return order[best];
}

/* The second-division club that won the round of 2008/09: it stays up (the size step does not send it down). */
static uint32_t stays_club;

static void settle_x24(uint32_t third)
{
    uint32_t s[3], win = 0, lose = 0, second = st_league_of(KEY_SECOND), b = class_b(third);
    int down[3];
    stays_club = 0;
    if (!x24_second(s)) return;
    if (!season_po_knockout_winners(season_po_stage_at(third, X24_LAST), &win, &lose)) {
        say(third, "fault: the round of 2008/09 has no winner\n");
        return;
    }
    for (int k = 0; k < 3; k++) {
        down[k] = s[k] != win;
        if (!down[k]) stays_club = s[k];
        set_row(second, s[k], down[k] ? ST_DOWN : ST_NONE);
    }
    set_row(third, win, ST_UP);
    set_row(b, win, ST_UP);
    say(third, "the promotion round is won by %.40s\n", name_of(win));
}

void season_bel_third_settle(void)
{
    uint32_t third = third_league(), win = 0, lose = 0;
    SeasonBelThird f;
    stays_club = 0;
    if (!third || !on()) return;
    if (x24(third)) {
        settle_x24(third);
        return;
    }
    if (!own(third, &f)) return;
    int base = base_stage(&f), n = rows_of(third);
    if (f.mini) {
        win = group_winner(third, season_po_stage_at(third, base), NULL);
        for (int i = 0; i < n; i++)
            if (*status_at(third, i) == ST_PLAYOFF || *status_at(third, i) == ST_TITLE || *status_at(third, i) == ST_UP)
                *status_at(third, i) = club_at(third, i) == win ? ST_TITLE : ST_NONE;
        say(third, win ? "%.40s goes up as the winner of the mini league\n" : "fault: %.40s: no winner of the mini league\n",
            name_of(win));
    }
    if (f.round) {
        uint32_t s = season_po_stage_at(third, base + (f.mini ? 1 : 0));
        int known = season_po_knockout_winners(s, &win, &lose);
        for (int i = 0; i < n; i++)
            if (*status_at(third, i) == ST_DOWN_PLAYOFF) {
                int stays = !known || club_at(third, i) == win;
                *status_at(third, i) = stays ? ST_NONE : ST_DOWN;
                say(third, "%.40s %s\n", name_of(club_at(third, i)), stays ? "stays in the third tier" : "goes down from the round");
            }
    }
    if (f.by_wing)
        for (int w = 0; w < 2; w++) {
            int low = -1;
            for (int i = 0; i < n; i++)
                if (wing_of(club_at(third, i)) == w) low = i;
            if (low >= 0 && season_bel_third_wing_down(w, low + 1, n)) *status_at(third, low) = ST_DOWN;
        }
    if (f.acff) {
        uint32_t b = group_b(third), up = season_po_stage_at(third, 1), down = season_po_stage_at(third, 2), order[MAX_CLUBS];
        uint32_t champion = up && g_mem[up + STAGE_TYPE] == 2 ? group_winner(b, up, NULL) : 0;
        for (int i = 0; i < rows_of(b); i++) *status_at(b, i) = club_at(b, i) == champion ? ST_TITLE : ST_NONE;
        int k = down ? season_po_order(down, order, MAX_CLUBS) : 0, pts[MAX_CLUBS], skip[MAX_CLUBS] = {0}, half[MAX_CLUBS];
        if (rt_unwinding) return;
        for (int i = 0; i < k; i++) {
            pts[i] = -season_po_points(down, order[i]);             /* the worst first, the rounded one of equals */
            half[i] = !(season_po_points(b, order[i]) & 1);
        }
        for (int d = 0; d < f.acff_down && k; d++) {
            int low = -1;
            for (int i = 0; i < k; i++)
                if (!skip[i] && (low < 0 || pts[i] > pts[low] || (pts[i] == pts[low] && half[i] <= half[low]))) low = i;
            if (low < 0) break;
            skip[low] = 1;
            set_row(b, order[low], ST_DOWN);
            say(third, "%.40s goes down from the ACFF play-off\n", name_of(order[low]));
        }
        say(third, champion ? "%.40s is the ACFF champion\n" : "fault: %.40s: no ACFF champion\n", name_of(champion));
    }
    if (f.reform) {
        uint32_t b = group_b(third), keep[3] = {0, 0, 0};
        season_po_knockout_winners(season_po_stage_at(third, base), &keep[0], &lose);
        season_po_knockout_winners(season_po_stage_at(third, base + 1), &keep[1], &lose);
        season_po_knockout_winners(season_po_stage_at(third, base + 2), &keep[2], &lose);
        for (int g = 0; g < 2; g++) {
            uint32_t league = g ? b : third;
            for (int i = 0; st_readable(league) && i < rows_of(league); i++) {
                uint32_t c = club_at(league, i);
                *status_at(league, i) = i < 2 || c == keep[0] || c == keep[1] || c == keep[2] ? ST_NONE : ST_DOWN;
            }
        }
        say(third, "%.40s, %.40s and %.40s keep their place\n", name_of(keep[0]), name_of(keep[1]), name_of(keep[2]));
    }
}

int season_bel_third_stays(uint32_t club) { return club && club == stays_club; }

void season_bel_third_share(void)
{
    uint32_t third = third_league(), second = st_league_of(KEY_SECOND);
    SeasonBelThird f;
    if (!third || !st_readable(second) || !(own(third, &f) || x24(third))) return;
    uint32_t tables[2] = {third, x24(third) ? class_b(third) : group_b(third)};
    int ups = 0, downs = 0, n = rows_of(second);
    for (int g = 0; g < 2; g++)
        for (int i = 0; st_readable(tables[g]) && i < rows_of(tables[g]); i++) {
            int st = *status_at(tables[g], i);
            ups += st == ST_UP || st == ST_TITLE;
        }
    for (int i = 0; i < n; i++) downs += *status_at(second, i) == ST_DOWN;
    for (int i = 0; i < n && downs > ups; i++)
        if (*status_at(second, i) == ST_DOWN) {
            *status_at(second, i) = ST_NONE;
            downs--;
        }
}

int season_bel_third_chain(uint32_t first)
{
    uint32_t third = third_league(), second = st_league_of(KEY_SECOND);
    SeasonBelThird f;
    if (!third || !st_readable(second) || !own(third, &f) || group_b(third)) return 0;
    /* 0x41ee80 without group B. */
    uint32_t finish[3] = {first, second, third}, pair[2][2] = {{first, second}, {second, third}};
    for (int i = 0; i < 3 && !rt_unwinding; i++)
        st_call_this(rd32(g_mem, rd32(g_mem, finish[i]) + VT_FINISH), finish[i], 0, NULL);
    for (int i = 0; i < 2 && !rt_unwinding; i++) {
        uint32_t a[6] = {pair[i][0], pair[i][1], 1, 1, 0xffffffffu, 0xffffffffu};
        st_call_this(F_CHAIN, first, 6, a);
    }
    return 1;
}

static int form_next(uint32_t third, SeasonBelThird *f)
{
    int season = on() && third ? edition_season(third, (int16_t)rd16(g_mem, third + COMP_YEAR) + 1) : -1;
    memset(f, 0, sizeof *f);
    return season >= 0 ? season_bel_third_form(season, f) : SEASON_BEL3_CLASS;
}

/* bel_first_move_third_division_clubs 0x41ec90, thiscall (BelFirst), no arguments: the exchange with the Fourth
 * Divisions. The clubs that come up follow in the size step or the deal, but the fourth-tier winner of the round is one
 * of them here. */
void o_0041ec90(void);
RT_WRAP(0041ec90, bel_third_exchange)
{
    uint32_t third = third_league(), win = 0, lose = 0;
    SeasonBelThird f;
    nwent = 0;
    if (!third || !own(third, &f)) {
        o_0041ec90();
        return;
    }
    Cpu saved = cpu;
    uint32_t tables[2] = {third, group_b(third)}, rec = st_comp_of(KEY_THIRD);
    for (int g = 0; g < 2 && !rt_unwinding; g++)
        for (int i = 0; st_readable(tables[g]) && i < rows_of(tables[g]) && !rt_unwinding; i++) {
            uint32_t c = club_at(tables[g], i);
            if (*status_at(tables[g], i) != ST_DOWN || division_of(c) != rec) continue;
            if (nwent < MAX_CLUBS) went[nwent++] = c;
            season_sizes_step_bar(c);
            move(c, fourth_for(c), 0, 0);
        }
    if (!rt_unwinding && f.round &&
        season_po_knockout_winners(season_po_stage_at(third, base_stage(&f) + (f.mini ? 1 : 0)), &win, &lose) &&
        is_fourth(division_of(win)) && !just_down(win))
        move(win, rec, 1, 0);
    if (rt_unwinding) return;
    cpu = saved;
    rt_ret_cdecl(0);
}

/* 0x41ef70, thiscall (BelFirst), no arguments: the deal of 32 clubs into the two groups. In a next season of a structure
 * of its own set_up_rules deals the clubs. */
void o_0041ef70(void);
RT_WRAP(0041ef70, bel_third_deal)
{
    SeasonBelThird f;
    if (form_next(third_league(), &f) == SEASON_BEL3_OWN) rt_ret_cdecl(0);
    else o_0041ef70();
}

/* record_season_honours (vtable +0x30 of BelThird, 0x637750: a jump to slot +0x30 of stage 7, the title decider; IreLgeCup
 * and ItaCup use it too and keep it). A structure of its own has no stage 7: the base League's honours by the table
 * (League 0x684640), with the rows of season_bel_third_honours below. */
void o_00637750(void);
RT_WRAP(00637750, bel_third_record_honours)
{
    if (own(cpu.ecx, NULL)) rt_jump(0x00684640u);
    else o_00637750();
}

int season_bel_third_honours(uint32_t obj, uint32_t *saved, int max)
{
    SeasonBelThird f;
    if (!on() || obj != third_league() || !own(obj, &f) || !f.mini) return 0;
    uint32_t second, win = group_winner(obj, season_po_stage_at(obj, 0), &second);
    return !rt_unwinding && win && second ? season_po_rows_swap(obj, win, second, saved, max) : 0;
}

void season_bel_third_final_places(uint32_t obj)
{
    SeasonBelThird f;
    if (!on() || obj != third_league() || !own(obj, &f) || !f.mini) return;
    uint32_t second, win = group_winner(obj, season_po_stage_at(obj, 0), &second);
    if (!rt_unwinding && win && second) season_po_final_places(obj, win, second);
}

/* ---- The size step and the new game ---- */

int season_bel_third_want(uint32_t rec, int year)
{
    uint32_t third = third_league();
    SeasonBelThird f;
    if (!on() || !third || rec != st_comp_of(KEY_THIRD)) return -1;
    int season = edition_season(third, year);
    if (season < 0 || season_bel_third_form(season, &f) == SEASON_BEL3_CLASS) return -1;
    return f.size[0] + (f.groups == 2 ? f.size[1] : 0);
}

int season_bel_third_pool(uint32_t division)
{
    SeasonBelThird f;
    return on() && is_fourth(division) && form_next(third_league(), &f) == SEASON_BEL3_OWN;
}

int season_bel_third_takes(uint32_t club, uint32_t rec)
{
    SeasonBelThird f;
    if (!on() || rec != st_comp_of(KEY_THIRD) || form_next(third_league(), &f) != SEASON_BEL3_OWN) return 1;
    if (division_of(club) == rec) return 1;
    if (!is_fourth(division_of(club)) || just_down(club)) return 0;
    if (!f.acff) return 1;
    /* From 2024/25 each wing takes as many as it lacks: the club is one of the best of its wing. */
    int count, w = wing_of(club), room = f.size[w], better = 0;
    uint32_t t = club_table(&count);
    for (int i = 0; t && i < count; i++) {
        uint32_t c = t + (uint32_t)i * ST_CLUB_SIZE;
        if (division_of(c) == rec) room -= wing_of(c) == w;
        else if (c != club && is_fourth(division_of(c)) && st_nation_is(c, KEY_BELGIUM) && !just_down(c) && wing_of(c) == w &&
                 !season_clubs_reserve_name(name_of(c)) && !season_bel_barred(c, rec)) {
            int a = (int16_t)rd16(g_mem, c + ST_CLUB_REPUTATION), b = (int16_t)rd16(g_mem, club + ST_CLUB_REPUTATION);
            better += a > b || (a == b && c < club);
        }
    }
    return better < room;
}

uint32_t season_bel_third_below(const char *file)
{
    SeasonBelThird f;
    if (strcmp(file, FILE_THIRD) || !on() || form_next(third_league(), &f) != SEASON_BEL3_OWN) return 0;
    return st_comp_of(KEY_FOURTH);
}

int season_bel_third_class_size(const char *division, int season)
{
    SeasonBelThird f;
    if (!season_sizes_on() || st_env_is("RECOMP_BEL_THIRD", "off")) return -1;
    int b = !strncmp(division, "Belgian Third Division B", 52);
    if (!b && strncmp(division, "Belgian Third Division A", 52)) return -1;
    if (season_bel_third_form(season, &f) == SEASON_BEL3_CLASS) return -1;
    return !b ? f.size[0] : f.groups == 2 ? f.size[1] : -1;
}
