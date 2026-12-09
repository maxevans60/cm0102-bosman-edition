/* Portugal's third tier after its series (0.7.4 slices 12 and 12b, issue 173; items P22 to P24, S12 and S13 of
 * docs/research/2026-12-01-format-items.tsv; rows of docs/research/rules-0.6.0/por.tsv).
 *
 * Real life (the rows' texts and sources; the season pages of en.wikipedia.org, read 2 December 2026;
 * docs/research/2026-12-02-portugal-third-tier.md):
 * - 2001/02 to 2003/04: the 16th of each of the three zones in a play-out of three clubs, one meeting at neutral
 *   grounds; in 2001/02 the winner stays and the other two go down (row por-3), in 2002/03 and 2003/04 the last club
 *   goes down (rows por-12, -21).
 * - 2005/06, 2006/07: the four series winners play two-leg semi-finals; the winners go up and meet in a final of one
 *   match at a neutral ground (Marinha Grande 2006, Anadia 2007).
 * - 2007/08: the top 6 of each series play a promotion group (half their points, rounded up); the rest of each series
 *   two relegation groups of 4 (half points), the last two of each and the worse of the two runners-up go down; the
 *   group winners play two-leg semi-finals, the winners go up, a final at a neutral ground (Pombal, 22 June 2008).
 *   2008/09: the same with one relegation group of 6 in each series (5 in one), 4th to 6th down (final at Águeda,
 *   5 May 2009).
 * - 2009/10 to 2011/12: the three zone winners play a group, home and away (four matches each); the first two go up.
 * - 2013/14 to 2016/17: the top 2 of each of 8 series play two promotion groups of 8 (points from 0); the winners go
 *   up and meet in a final at a neutral ground (Fontelo, Viseu). The runners-up play each other over two legs for a
 *   third place (2013/14 to 2015/16), or each plays the Segunda Liga's 17th or 18th over two legs (2016/17, item
 *   P22). The other 8 of each series play a relegation group of 8 (half their points; 2016/17 a quarter): 7th and 8th
 *   down, the 6th to two-leg play-outs (one round to 2014/15, two rounds from 2015/16).
 * - 2017/18, 2018/19: a knockout of 8 (two-leg quarter-finals and semi-finals); the semi-final winners go up, a final
 *   at the Estádio Nacional. 2019/20 stopped on 8 April 2020: the two clubs with the most points went up, none down,
 *   no play-off (L22: the game plays the season in full, then these rules; row por-165).
 * - 2020/21: the 8 series winners in two promotion groups of 4, home and away; the winners go up and meet in a final
 *   (Coimbra, 6 June 2021). The 2nd to 5th of each series play eight Liga 3 qualification groups of 4; the top 2 of
 *   each and the six other promotion-group clubs form Liga 3 with the two clubs down from LigaPro.
 * - Liga 3, 2021/22 and 2022/23: the top 4 of each series play two promotion series of 4; the winners go up and meet in
 *   a final at the Estádio Nacional (14 May 2022); the runners-up play each other over two legs, and the winner plays
 *   Liga Portugal 2's 16th over two legs. The 5th to 12th play four relegation series of 4 with bonus points (5th 8 to
 *   12th 1); the last of each goes down (2022/23: the last two). From 2023/24: the top 4 of each series play one
 *   promotion series of 8 (14 matches, points from 0); the first two go up; the 3rd plays Liga Portugal 2's 16th over
 *   two legs, the first leg at the Liga 3 club. The 5th to 10th of each series play a relegation series of 6 with
 *   bonus points (5th 6 to 10th 1, from 2024/25 more by the points of the first stage); the last two go down. In
 *   2025/26 the 16th is at home first.
 *
 * The game. PorSecondB (vtable 0x96e858) holds three zones of up to 20 clubs: its own table and League_Stage objects
 * in stage slots 0 and 1 (PorSecondB::PorSecondB 0x7d1920 sets the stage count +0x2c 2 at 0x7d198d and an array of 8
 * bytes at 0x7d1994; create_zone_stage 0x7d2870). From 2021/22, with the Portuguese extra division, season_divisions.c
 * plays Liga 3 as two groups: its own table and slot 0, +0x2c 1. advance_stage +0x28 is the empty function 0x5a8f60
 * and the result handler +0x44 is the base League's 0x686940. The class has no second stage and no play-off: the
 * zone or group places +0xbe and +0xc1 send clubs up and down directly.
 *
 * How. A season whose row holds the form's text (season_por_third_plan.c) gets more stage slots after the base slots
 * (2 for the zones, 1 for the groups): season_por_third_setup sets +0x2c to the last slot + 2 after the last zone or
 * group is built, so League::update_for_date 0x6847c0 calls advance_stage when the base tables are complete, and once
 * after each phase (+0x30 < +0x2c - 1, 0x6849d1..0x6849e3). Each advance builds the next phase of the form with the
 * builders of slice 4 (season_po_shapes.h): play-off groups (one or two meetings, at the clubs' grounds or neutral,
 * with the points a club takes in) and knockouts of two or four clubs (two-leg semi-finals and a final of one match
 * at a neutral ground in one stage). The advance after the last phase settles: it writes the statuses of the base
 * tables (0 up, 3 down, 0xfe the rest; League::update_positions_and_status 0x684cd0 wrote them from the places), and
 * the stage count and the last stage go back to the base, so the season closes the next day. The second stage's
 * stages leave the array (as season_playoffs.c drop_stage): the season change and its chains (PorPrm 0x7cfbf0,
 * season_divisions.c) read only the base tables. The promotion chain league_promote_and_relegate 0x689c80 moves the
 * rows of status 0 and 5 up and 3 down; the class's refill 0x7cff70 takes as many clubs from the tier below as went
 * down (the count of status 3 rows at 0x7d00ec..0x7d0120, the pick 0x4afbd0 at 0x7d01bd).
 *
 * From 2002/03 to 2020/21 the object plays the real series (season_divisions.c, 0.7.4 slice 12c): its own table is
 * series A, slot k series k + 1, so the base slots are the series less one. Each form takes the clubs, pairs and home
 * sides of the season's page (season_por_third_plan.c; docs/research/2026-12-02-portugal-third-tier.md). Where the real
 * pairs were drawn (the knockout of 8) the seeds by points a match play 1 v 8, 4 v 5, 2 v 7 and 3 v 6.
 *
 * The tie with the Segunda Liga (P22, P23): the home side of the first leg by season (season_por_third_upper_first),
 * two legs, extra time and penalties in the second leg. It waits for the Segunda Liga's table. Its loser in the Segunda Liga keeps its place (status 2 never
 * moves); a winner of this tier takes status 0 and the Segunda Liga club status 3. The Segunda Liga's relegation
 * play-off places +0xc0 (1, or 2 in 2016/17) are set at its set_up_rules in a season of the tie, so the format line
 * shows them; a tie that is not played clears them.
 *
 * Time. The entry waits for the second stage as for a play-off (season_playoffs_hold: while the object is live, at
 * most WAIT_DAYS, 60, after its update day; entry_unfinished leaves the object to that wait). The zones of 38 rounds
 * end on 11 June (PorSecondB::create_schedule 0x7d1c40), 8 days before the update day of Portugal's entry (day 170,
 * 19 June). A form whose second stage does not fit before the end of the wait (the groups of 6 of 2007/08 and
 * 2008/09 and of 8 of 2013/14 to 2016/17) plays its zones earlier, as the real seasons played their second stage
 * from February or March: the wrap of 0x7d1c40 moves the zones' dates so that the second stage ends by the update
 * day (season_por_third_zone_dates: the class's dates before the target stay, the others become midweek dates and
 * earlier starts). A phase is built only when its last match is at least MARGIN days before the end of the wait.
 * When it does not fit, the settle plays the nearest form: the places of the class, or the stages played so far.
 *
 * Save and load. The stages, +0x2c and +0x30 are in the League save 0x6891c0 and load 0x687b10, the start points in
 * the stages' rows. The form is read from the row and +0x2c, the phase from +0x30. A load of a game of an earlier build
 * in such a season has another +0x2c and plays the class's form.
 *
 * The base game, changing rules off and RECOMP_POR_THIRD=off (tests): nothing here acts. */
#include "win.h"
#include "../rt_host.h"
#include "season.h"
#include "season_change.h"
#include "season_divisions.h"
#include "season_names.h"
#include "season_po_plan.h"
#include "season_playoffs.h"
#include "season_po_shapes.h"
#include "season_por_third.h"
#include "season_por_third_plan.h"
#include "season_rules.h"
#include "season_shape.h"
#include "season_sizes.h"
#include "season_template.h"
#include "season_tie_rules.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define VT_POR_SECOND_B 0x0096e858u
#define F_BY_POSITION 0x004b07d0u       /* the compare of set_predicted_positions (0x7d2dd9) */
#define F_QSORT 0x00945333u             /* qsort, cdecl (base, count, width, compare) */
#define F_RANDOM 0x0090cfc0u            /* utils_random, cdecl (range): 0 to range - 1 */
#define F_SET_POSITION 0x004a2540u      /* thiscall on the object's +8 (club, place), ret 8 (0x7d2e05) */
#define FILE_B "por_second_b"
#define FILE_UP "por_second"

#define COMP_STAGES 0xcu
#define COMP_ABOVE 0x1cu                /* s32: the competition id of the league above (season_playoffs.c) */
#define COMP_STAGE_COUNT 0x2cu
#define COMP_STAGE_LAST 0x30u
#define COMP_MEETINGS 0x3cu             /* s16 */
#define COMP_CLUBS 0x3eu
#define COMP_YEAR 0x40u
#define COMP_LIVE 0x45u
#define COMP_MATCHES 0xa7u              /* s16: the matches of each club, -1 for (clubs - 1) x meetings */
#define COMP_DATES 0xa9u                /* s16: the records of the date template (season_po_shapes.c) */
#define COMP_TABLE 0xb1u
#define COMP_PAUSED 0xb5u
#define COMP_TEMPLATE 0xbau             /* the date template: records of DATE_SIZE bytes, +0 the day, +2 the year offset */
#define COMP_FLAGS 0xd9u                /* s16: 0x80 mirrored, 0x40 sequential (league_next_schedule_round 0x68a030) */
#define COMP_DONE 0xddu
#define DOWN_PLAYOFF 0xc0u
#define DOWN 0xc1u
#define COMP_SLOTS 0x00adadf8u          /* the competition object table: its size and its address */
#define COMP_OBJECTS 0x00adadfcu
#define GAME_DATE 0x00ae2c90u           /* s16 day of the year (0 = 1 January), +2 s16 year */
#define ENTRIES 0x00b63d60u             /* the league table entries, 35 x 0x48; +0x15 the update day */
#define ENTRY_SIZE 0x48u
#define ENTRY_COUNT 35
#define ENTRY_UPDATE_DAY 0x15u
#define DATE_SIZE 0x41u
#define TIME_MIDWEEK 2                  /* the time byte of a midweek round (season_sizes.c, NorPrm 0x79190b) */

#define ROW_SIZE 0x3bu
#define ROW_PLAYED 0x11u                /* s8: matches played */
#define ROW_POINTS 0x19u                /* s16 */
#define ROW_STATUS 0x37u
#define ST_UP 0
#define ST_CHAMPION 5
#define ST_DOWN 3
#define ST_NONE 0xfe

#define TABLE_MAX 64
#define ENTRY_COMPS 256                 /* season_change_entry_comps: the competitions of an entry */
#define MARGIN 2                        /* the last match at least this many days before the season change */
#define GROUP_FIRST 2                   /* season_po_shapes.c: the first round at least 2 days away */
#define WEEK 7
#define LATE_DAY 273                    /* season_playoffs.c: an update day from 1 October is not held */
#define ZONES POR_SERIES_MAX            /* the most zones or series of the tier */

static int readable(uint32_t p) { return p >= 0x10000u && p < 0xfff00000u; }

static uint32_t call_this(uint32_t fn, uint32_t self, int nargs, const uint32_t *args)
{
    Cpu saved = cpu;
    cpu.ecx = self;
    uint32_t r = rt_callback(fn, nargs, args);
    if (!rt_unwinding) cpu = saved;
    return r;
}

static uint32_t call_cdecl(uint32_t fn, int nargs, const uint32_t *args)
{
    Cpu saved = cpu;
    uint32_t r = rt_callback(fn, nargs, args);
    if (!rt_unwinding) cpu = saved;
    return r;
}

void testrun_save_in(int days);    /* testrun.c */
#define TEST_SAVE_DAYS 14

/* Tests only (tests/seasons/por_third_run.py): RECOMP_TEST_POR_SAVE=group saves 14 days after the first phase of the
 * second stage is drawn, inside its groups. */
static int test_save(void)
{
    const char *v = getenv("RECOMP_TEST_POR_SAVE");
    return v && !strcmp(v, "group");
}

static int on(void)
{
    static int off = -1;
    if (off < 0) off = getenv("RECOMP_POR_THIRD") && !strcmp(getenv("RECOMP_POR_THIRD"), "off");
    return !off && season_game_changes() && season_changing_rules() && season_rules_count();
}

static const char *club_name(uint32_t club) { return readable(club) ? win_str(club + 4) : "?"; }

static int is_tier(uint32_t obj) { return readable(obj) && rd32(g_mem, obj) == VT_POR_SECOND_B; }

static int year_of(uint32_t obj) { return (int16_t)rd16(g_mem, obj + COMP_YEAR); }

/* The base slots: 1 for the two groups of the new form, the real series less the own table (season_divisions.c), 2 for
 * the class's zones. */
static int base_of(uint32_t obj)
{
    int n = season_divisions_por_layout(obj);
    return season_divisions_group_form(obj) ? 1 : n ? n - 1 : 2;
}

static int season_of(uint32_t obj) { return season_sizes_row_season(obj, FILE_B); }

/* The form of a season's row; new_form 1 when the tier plays the two groups of the new form. */
static PorForm row_form(int season, int new_form)
{
    if (!on()) return POR_NONE;
    const SeasonRule *r = season_rules_row_of(FILE_B, season);
    PorForm f = r ? season_por_third_form(season, r->playoffs_text, r->split_text, r->up_text) : POR_NONE;
    int liga3 = f == POR_LIGA3_TWO || f == POR_LIGA3_ONE;
    /* The Liga 3 forms need the two groups of the new form; the forms of the zones need the zones. */
    if (f != POR_NONE && liga3 != new_form) return POR_NONE;
    /* 2020/21: the qualification groups fill Liga 3, so they are played only when the next season has it. */
    if (f == POR_GROUPS2 && season_divisions_por_tier(season + 1) != 2) return POR_GROUPS2_NOQ;
    return f;
}

/* A season of the real series needs the object in that layout (a game of an earlier build, loaded in its season, plays
 * the class's zones out with their own places). */
static PorForm form_of(uint32_t obj)
{
    int sizes[ZONES];
    if (!is_tier(obj)) return POR_NONE;
    if (season_divisions_por_series(season_of(obj), sizes) && !season_divisions_por_layout(obj)) return POR_NONE;
    return row_form(season_of(obj), season_divisions_group_form(obj));
}

int season_por_third_live(uint32_t obj)
{
    if (!is_tier(obj)) return 0;
    int c = season_por_third_count(form_of(obj), base_of(obj));
    return c && (int32_t)rd32(g_mem, obj + COMP_STAGE_COUNT) == c;
}

int season_por_third_unfinished(int e, int year, const char **file)
{
    uint32_t buf[ENTRY_COMPS];
    int n = season_change_entry_comps(e, buf, ENTRY_COMPS), seen = 0;
    for (int i = 0; i < n && !rt_unwinding; i++) {
        if (!is_tier(buf[i]) || year_of(buf[i]) >= year || form_of(buf[i]) == POR_NONE) continue;
        if (season_por_third_live(buf[i])) {
            *file = FILE_B;
            return 2;
        }
        seen = 1;
    }
    return seen;
}

/* The stage array holds `slots` slots (grown with the slots kept). */
static int ensure_room(uint32_t obj, int slots)
{
    uint32_t arr = rd32(g_mem, obj + COMP_STAGES);
    uint32_t have = readable(arr) && rt_is_block(arr) ? rt_block_size(arr) : (readable(arr) ? 8u : 0u);
    if (have >= 4u * (uint32_t)slots) return 1;
    uint32_t grown = season_sizes_game_malloc(4u * (uint32_t)slots);
    if (!grown) return 0;
    memset(g_mem + grown, 0, 4u * (size_t)slots);
    if (readable(arr) && have) memcpy(g_mem + grown, g_mem + arr, have);
    wr32(g_mem, obj + COMP_STAGES, grown);
    if (readable(arr) && rt_is_block(arr)) season_sizes_game_free(arr);
    return !rt_unwinding;
}

/* ---- The notes of the format-row check (docs/research/2026-12-01-format-shapes.md) ---- */

static void note_form(uint32_t obj, int season, PorForm f)
{
    switch (f) {
    case POR_PLAYOUT3: season_shape_playout(obj, season, 3); break;
    case POR_KO4: season_shape_ladder(obj, season, 4); break;
    case POR_GROUP3: season_shape_group(obj, season, 3); break;
    case POR_GROUPS_KO4:
    case POR_GROUPS_KO4_ONE:
        season_shape_structure(obj, season, "groups");
        season_shape_ladder(obj, season, 4);
        break;
    case POR_GROUPS_TIE:
    case POR_GROUPS_TIE2:
    case POR_GROUPS_CROSS:
        season_shape_structure(obj, season, "groups");
        season_shape_ladder(obj, season, 2);
        season_shape_playout(obj, season, 8);        /* the eight 6ths of the play-outs */
        break;
    case POR_LIGA3_TWO:
    case POR_LIGA3_ONE: season_shape_ladder(obj, season, 1); break;
    case POR_KO8: season_shape_ladder(obj, season, 8); break;
    /* Row por-174 (2020/21) gives group:4: two promotion series of 4 (tools/seasons/encode_leagues.py
     * PROMOTION_SERIES). */
    case POR_GROUPS2:
    case POR_GROUPS2_NOQ: season_shape_group(obj, season, 4); break;
    default: break;
    }
}

/* No second stage played (no time, no clubs): a piece of 0 clubs, so that a row with a count fails the check (as
 * season_playoffs.c build_group). */
static void note_nearest(uint32_t obj, int season, PorForm f)
{
    switch (f) {
    case POR_PLAYOUT3: season_shape_playout(obj, season, 0); break;
    case POR_GROUP3:
    case POR_GROUPS2:
    case POR_GROUPS2_NOQ: season_shape_group(obj, season, 0); break;
    case POR_GROUPS_KO4:
    case POR_GROUPS_KO4_ONE:
    case POR_GROUPS_TIE:
    case POR_GROUPS_TIE2:
    case POR_GROUPS_CROSS:
        season_shape_structure(obj, season, "table");
        season_shape_ladder(obj, season, 0);
        if (f != POR_GROUPS_KO4 && f != POR_GROUPS_KO4_ONE) season_shape_playout(obj, season, 0);
        break;
    case POR_BEST2: break;
    default: season_shape_ladder(obj, season, 0); break;
    }
}

void season_por_third_setup(uint32_t obj)
{
    if (!is_tier(obj)) return;
    int season = season_of(obj), base = base_of(obj);
    PorForm f = form_of(obj);
    int total = season_por_third_count(f, base);
    if (!total) {
        /* A season after one with a second stage: the class's count again (the zones' 2; the new form's 1 is set by
         * season_divisions.c). */
        if ((int32_t)rd32(g_mem, obj + COMP_STAGE_COUNT) > base) wr32(g_mem, obj + COMP_STAGE_COUNT, (uint32_t)base);
        return;
    }
    if (!ensure_room(obj, total)) return;
    wr32(g_mem, obj + COMP_STAGE_COUNT, (uint32_t)total);
    note_form(obj, season, f);
    fprintf(stderr, "recomp: por third: %d (edition %d): form %d, stage count %d\n", season, year_of(obj), (int)f, total);
}

/* ---- Tables ---- */

static uint32_t stage_slot(uint32_t obj, int i)
{
    uint32_t arr = rd32(g_mem, obj + COMP_STAGES);
    if (!readable(arr) || i < 0 || i > (int32_t)rd32(g_mem, obj + COMP_STAGE_LAST)) return 0;
    uint32_t s = rd32(g_mem, arr + 4u * (uint32_t)i);
    return readable(s) ? s : 0;
}

/* The base tables: the own table and the slots below the base. */
static int base_tables(uint32_t obj, uint32_t *t)
{
    int n = 0, base = base_of(obj);
    t[n++] = obj;
    for (int i = 0; i < base; i++) {
        uint32_t s = stage_slot(obj, i);
        if (s) t[n++] = s;
    }
    return n;
}

static uint32_t row_addr(uint32_t table, int i) { return rd32(g_mem, table + COMP_TABLE) + (uint32_t)i * ROW_SIZE; }

/* The clubs of a table in place order and their points and matches; returns the count. */
static int table_order(uint32_t table, uint32_t *club, int *points, int *played)
{
    int n = season_po_order(table, club, TABLE_MAX);
    for (int i = 0; i < n && !rt_unwinding; i++) {
        int at = season_po_row_of(table, club[i]);
        points[i] = at < 0 ? 0 : (int16_t)rd16(g_mem, row_addr(table, at) + ROW_POINTS);
        played[i] = at < 0 ? 0 : (int8_t)g_mem[row_addr(table, at) + ROW_PLAYED];
    }
    return rt_unwinding ? 0 : n;
}

/* The same order with the clubs that may go up first: a reserve side that may not go up into the division above
 * (season_playoffs_barred, as the play-off kind's playoff_rows) moves behind the others, so the promotion places go to
 * the next clubs. */
static int promotion_order(uint32_t obj, uint32_t table, uint32_t *club, int *points, int *played)
{
    int n = table_order(table, club, points, played), k = 0;
    uint32_t bc[TABLE_MAX];
    int bp[TABLE_MAX], bm[TABLE_MAX], nb = 0;
    for (int i = 0; i < n && !rt_unwinding; i++) {
        if (season_playoffs_barred(obj, club[i])) {
            bc[nb] = club[i], bp[nb] = points[i], bm[nb] = played[i], nb++;
            fprintf(stderr, "recomp: por third: %d: %.40s is a reserve side that may not go up, the next club plays\n",
                    year_of(obj), club_name(club[i]));
            continue;
        }
        club[k] = club[i], points[k] = points[i], played[k] = played[i], k++;
    }
    for (int i = 0; i < nb; i++) club[k] = bc[i], points[k] = bp[i], played[k] = bm[i], k++;
    return rt_unwinding ? 0 : n;
}

/* The points and matches of a club in a table (0 when it has no row). */
static int club_points(uint32_t table, uint32_t club, int *played)
{
    int at = season_po_row_of(table, club);
    *played = at < 0 ? 0 : (int8_t)g_mem[row_addr(table, at) + ROW_PLAYED];
    return at < 0 ? 0 : (int16_t)rd16(g_mem, row_addr(table, at) + ROW_POINTS);
}

/* The league above (por_second), or 0. */
static uint32_t league_above(uint32_t obj)
{
    int32_t id = (int32_t)rd32(g_mem, obj + COMP_ABOVE), slots = (int32_t)rd32(g_mem, COMP_SLOTS);
    uint32_t table = rd32(g_mem, COMP_OBJECTS);
    if (id < 0 || id >= slots || !readable(table)) return 0;
    uint32_t o = rd32(g_mem, table + 4u * (uint32_t)id);
    return readable(o) && !strcmp(season_change_file(o), FILE_UP) ? o : 0;
}

/* 1 when every club of a league's own table has played its matches, as season_playoffs.c table_complete (the rows'
 * +0x11 against +0xa7, or (clubs - 1) x meetings; League::check_complete 0x689ad0). */
static int table_done(uint32_t lg)
{
    if (!readable(lg) || !readable(rd32(g_mem, lg + COMP_TABLE)) || g_mem[lg + COMP_PAUSED] || !rd32(g_mem, lg + COMP_LIVE))
        return 0;
    if (rd32(g_mem, lg + COMP_DONE)) return 1;
    int clubs = (int16_t)rd16(g_mem, lg + COMP_CLUBS), matches = (int16_t)rd16(g_mem, lg + COMP_MATCHES);
    if (matches == -1 && clubs > 0) matches = (clubs - 1) * (int16_t)rd16(g_mem, lg + COMP_MEETINGS);
    for (int i = 0; i < clubs; i++)
        if ((int8_t)g_mem[row_addr(lg, i) + ROW_PLAYED] < matches) return 0;
    return 1;
}

/* The club of the upper league `from_bottom` places above its direct relegation places (1: the place just above). */
static uint32_t upper_club(uint32_t up, int from_bottom)
{
    uint32_t club[TABLE_MAX];
    int n = season_po_order(up, club, TABLE_MAX), at = n - (int8_t)g_mem[up + DOWN] - from_bottom;
    return !rt_unwinding && at >= 0 && at < n ? club[at] : 0;
}

/* ---- Time ---- */

/* The update day (day of the year) of the entry that holds the tier, or of Portugal's league table entry when the
 * tier is in none yet (the first season of a new game: the objects are made before the entries' competition arrays
 * are filled). Portugal's is entry 26: key_nation_build_table 0x667150 writes its nation at 0xb644b0 = 0xb63d60 +
 * 26 x 0x48 and its update day at 0xb644c5 (docs/research/data-map/key_nation.cpp.md). -1 when neither gives a
 * day. */
#define PORTUGAL_ENTRY 26
static int update_day(uint32_t obj)
{
    int upd = season_playoffs_update_day(obj);
    if (upd >= 0) return upd;
    upd = (int16_t)rd16(g_mem, ENTRIES + PORTUGAL_ENTRY * ENTRY_SIZE + ENTRY_UPDATE_DAY);
    return upd > 0 && upd < 366 ? upd : -1;
}

/* The days from today to the last day of the second stage: the entry's update day and the days that the entry waits
 * for an unfinished play-off after it (season_playoffs_hold, which holds the entry while the object is live). An update
 * day from 1 October (a change of a calendar-year league) is not held. -1 when the object is in no entry. */
static int left_days(uint32_t obj)
{
    int upd = season_playoffs_update_day(obj), wait = season_playoffs_wait_days();
    if (upd < 0) return -1;
    int today = (int16_t)rd16(g_mem, GAME_DATE), year = (int16_t)rd16(g_mem, GAME_DATE + 2), left = upd - today;
    if (left < -wait) left += season_template_year_days(year);
    return left + (upd < LATE_DAY ? wait : 0);
}

/* The days from today to the last round of a play-off group of `rounds` rounds, as season_po_shapes.c group_dates
 * draws it: weekly from the first day at least GROUP_FIRST days away that has the weekday of the league's last date.
 * -1 when the league has no date template. */
static int group_days(uint32_t obj, int rounds)
{
    uint32_t tmpl = rd32(g_mem, obj + COMP_TEMPLATE);
    int have = (int16_t)rd16(g_mem, obj + COMP_DATES), base = year_of(obj);
    if (!readable(tmpl) || have < 1 || rounds < 1) return -1;
    uint32_t last = tmpl + (uint32_t)(have - 1) * DATE_SIZE;
    int ly = base + (int16_t)rd16(g_mem, last + 2), ld = (int16_t)rd16(g_mem, last);
    if (ld < 0 || ld >= season_template_year_days(ly)) return -1;
    int want = season_template_weekday(ly, ld);
    int today = (int16_t)rd16(g_mem, GAME_DATE), ty = (int16_t)rd16(g_mem, GAME_DATE + 2);
    int now = season_template_day(base, ty - base, today), first = now + GROUP_FIRST;
    for (int k = 0; k < WEEK; k++, first++) {
        int y, d;
        season_template_split(base, first, &y, &d);
        if (season_template_weekday(base + y, d) == want) break;
    }
    return first + WEEK * (rounds - 1) - now;
}

/* 1 when `days` from today end at least MARGIN days before the season change. */
static int fits(uint32_t obj, int days)
{
    int l = left_days(obj);
    return days >= 0 && l >= 0 && days + MARGIN <= l;
}

static int tie_days(int legs) { return season_po_knockout_days(2, 1, legs) + 1; }
static int ko4_days(void) { return season_po_knockout_days(4, 2, 1) + 1; }

/* The days of the phases after phase k (the ties and finals that follow a group or a round). */
static int later_days(PorForm f, int k)
{
    switch (f) {
    case POR_GROUPS_KO4:
    case POR_GROUPS_KO4_ONE:
    case POR_KO8: return k == 0 ? ko4_days() : 0;
    case POR_GROUPS_TIE: return k == 0 ? tie_days(2) : 0;
    case POR_GROUPS_TIE2:
    case POR_GROUPS_CROSS: return k == 0 ? 2 * tie_days(2) : k == 1 ? tie_days(2) : 0;
    case POR_GROUPS2:
    case POR_GROUPS2_NOQ: return k == 0 ? tie_days(1) : 0;
    case POR_LIGA3_TWO: return k == 0 ? 2 * tie_days(2) : k == 1 ? tie_days(2) : 0;
    case POR_LIGA3_ONE: return k == 0 ? tie_days(2) : 0;
    default: return 0;
    }
}

/* ---- The zones' dates (PorSecondB::create_schedule 0x7d1c40) ----
 *
 * create_schedule (thiscall: stage, &count, &code, &flag; ret 0x10) makes a template of 38 dates for the own table and
 * each zone (stage below 2: count 0x26 at 0x7d1c70, the dates through league_round_set_date 0x68a160 from 29 August
 * at 0x7d1d14 to 11 June of the next year at 0x7d23ce) and returns it in eax. In a season whose second stage does not
 * fit after them (season_por_third_need_days), the dates move so that the second stage ends by the entry's update
 * day: a new template of the same count (the class's records, each with its new day; a new midweek date gets the time
 * byte and the slot of the original's midweek rounds, as season_sizes.c does). */
static void zone_dates(uint32_t self, uint32_t count_at, int slot)
{
    int sizes[ZONES], series = season_divisions_por_built(self, sizes);
    PorForm f = row_form(season_of(self), season_divisions_group_form(self));
    int need = season_por_third_need_days(f), base = year_of(self);
    uint32_t old = cpu.eax;
    int have = readable(count_at) ? (int16_t)rd16(g_mem, count_at) : 0;
    if (!need || have < 2 || have > SEASON_TEMPLATE_MAX || !readable(old) ||
        !readable(old + (uint32_t)have * DATE_SIZE))
        return;
    int days[SEASON_TEMPLATE_MAX], last = 0;
    for (int i = 0; i < have; i++) {
        uint32_t r = old + (uint32_t)i * DATE_SIZE;
        days[i] = season_template_day(base, (int16_t)rd16(g_mem, r + 2), (int16_t)rd16(g_mem, r));
        if (days[i] > last) last = days[i];
    }
    /* A real series plays the first rounds of the template alone. */
    if (series && slot + 1 < series) {
        int n = sizes[slot + 1], rounds = 2 * (n - 1 + (n & 1));
        if (rounds >= 1 && rounds <= have) {
            last = 0;
            for (int i = 0; i < rounds; i++)
                if (days[i] > last) last = days[i];
        }
    }
    int upd = update_day(self);
    if (upd < 0 || upd >= LATE_DAY) {
        fprintf(stderr, "recomp: por third: %d: no update day, the zones keep the class's dates\n", base);
        return;
    }
    int change = season_template_day(base, 1, upd);
    if (last + need + MARGIN <= change + season_playoffs_wait_days()) return;
    int target = change - need - MARGIN, flags = rd16(g_mem, self + COMP_FLAGS);
    int mode = flags & 0x80 ? SEASON_TEMPLATE_MIRRORED : flags & 0x40 ? SEASON_TEMPLATE_SEQUENTIAL
                                                       : SEASON_TEMPLATE_SHUFFLED;
    SeasonTemplateDate plan[SEASON_TEMPLATE_MAX];
    char why[160];
    if (season_por_third_zone_dates(base, days, have, target, mode, plan, why, sizeof why) != have) {
        fprintf(stderr, "recomp: por third: %d: the zones' dates cannot end by day %d (%s); the class's dates stay\n",
                base, target, why);
        return;
    }
    uint32_t tmpl = season_sizes_game_malloc((uint32_t)have * DATE_SIZE);
    if (!tmpl) return;
    int added = 0;
    for (int k = 0; k < have; k++) {
        uint32_t to = tmpl + (uint32_t)k * DATE_SIZE, from = old + (uint32_t)plan[k].from * DATE_SIZE;
        memcpy(g_mem + to, g_mem + from, DATE_SIZE);
        int yoff, doy;
        season_template_split(base, plan[k].day, &yoff, &doy);
        wr16(g_mem, to, (uint16_t)doy);
        wr16(g_mem, to + 2, (uint16_t)yoff);
        if (plan[k].added &&
            season_template_weekday(base, plan[k].day) != season_template_weekday(base, days[plan[k].from])) {
            g_mem[to + 4] = TIME_MIDWEEK;
            /* Slot 0 as the original's midweek rounds (NorPrm 0x79191d: (round, 0, -1, -1, -1, 0) through 0x68a1c0). */
            wr32(g_mem, to + 5, 0);
            g_mem[to + 9] = g_mem[to + 0xa] = g_mem[to + 0xb] = 0xff;
        }
        added += plan[k].added;
    }
    season_sizes_game_free(old);
    cpu.eax = tmpl;
    int yoff, doy;
    season_template_split(base, plan[have - 1].day, &yoff, &doy);
    fprintf(stderr, "recomp: por third: %d: zones' dates moved: last round on day %d of %d (the class: day %d from 1 "
                    "January of %d), %d dates moved, %d days for the second stage, update day %d\n", base, doy,
            base + yoff, last, base, added, need, upd);
}

void o_007d1c40(void);
/* PorSecondB::create_schedule (vtable +0x3c of 0x96e858). */
RT_WRAP(007d1c40, por_third_schedule)
{
    uint32_t self = cpu.ecx, count_at = rt_arg(1);
    int stage = (int8_t)(rt_arg(0) & 0xff);
    uint32_t name_at = rt_arg(2);
    int sizes[ZONES], series = is_tier(self) ? season_divisions_por_series(season_of(self), sizes) : 0;
    /* A series past the class's two slots: the dates of slot 1 (the class makes none at 0x7d1c4a). */
    if (series && stage >= 2) wr32(g_mem, cpu.esp + 4u, 1);
    o_007d1c40();
    if (rt_unwinding || (stage >= 2 && !series) || !is_tier(self)) return;
    if (series > 3 && readable(name_at)) wr16(g_mem, name_at, (uint16_t)(0x41f + stage + 1));    /* "Group A" on */
    zone_dates(self, count_at, stage);
}

/* ---- The builders ---- */

static uint32_t group(uint32_t obj, int index, const uint32_t *club, int n, const int *start, int meetings,
                      int venue, const char *what)
{
    int days = -1;
    if (!ensure_room(obj, index + 1)) return 0;
    uint32_t s = season_po_group_make_at(obj, index, club, n, start, meetings, venue, &days);
    if (s && !rt_unwinding) {
        fprintf(stderr, "recomp: por third: %d: %s of %d drawn in slot %d, %d meeting%s%s, %d days (%d to the season "
                        "change):", year_of(obj), what, n, index, meetings, meetings == 2 ? "s" : "",
                venue == SEASON_PO_VENUE_NEUTRAL ? " at neutral grounds" : "", days, left_days(obj));
        for (int i = 0; i < n; i++) fprintf(stderr, "%s %.40s", i ? "," : "", club_name(club[i]));
        if (start) {
            fprintf(stderr, "; start points");
            for (int i = 0; i < n; i++) fprintf(stderr, " %d", start[i]);
        }
        fprintf(stderr, "\n");
    }
    return s;
}

/* The away goals of the season's ties, from the tie rules (tools/seasons/tie_rules.tsv, file por_second_b: a source a
 * row). season_ties.c gives the same rule to the rounds; the builder's flag makes it of the stage itself. */
static int away_goals_off(uint32_t obj)
{
    return !season_tie_rules_off() && season_rules_count() && season_tie_away(FILE_B, season_of(obj)) == SEASON_TIE_AWAY_NO;
}

static uint32_t tie(uint32_t obj, int index, uint32_t home_first, uint32_t other, int legs, int venue, const char *what)
{
    if (!readable(home_first) || !readable(other) || !ensure_room(obj, index + 1)) return 0;
    uint32_t club[2] = {home_first, other};
    uint32_t s = season_po_knockout_make_rules(obj, index, club, 2, 1, legs, SEASON_PO_NAME_PLAYOFF, venue,
                                               legs == 2 && away_goals_off(obj));
    if (s && !rt_unwinding)
        fprintf(stderr, "recomp: por third: %d: %s drawn in slot %d: %.40s v %.40s, %d leg%s%s%s\n", year_of(obj), what,
                index, club_name(home_first), club_name(other), legs, legs == 2 ? "s" : "",
                venue == SEASON_PO_VENUE_NEUTRAL ? " at a neutral ground" : "",
                legs != 2 ? "" : away_goals_off(obj) ? ", away goals off" : ", away goals on");
    return s;
}

/* A knockout of four in one stage: two-leg semi-finals (tree[0] at home to tree[1] first, tree[2] to tree[3]) and a
 * final of one match at a neutral ground (season_po_knockout_make_at; before 0.7.4 slice 12b two knockouts of two). */
static uint32_t ko4(uint32_t obj, int index, const uint32_t *tree, const char *what)
{
    for (int i = 0; i < 4; i++)
        if (!readable(tree[i])) return 0;
    if (!ensure_room(obj, index + 1)) return 0;
    uint32_t s = season_po_knockout_make_rules(obj, index, tree, 4, 2, 1, SEASON_PO_NAME_PLAYOFF,
                                               SEASON_PO_VENUE_NEUTRAL, away_goals_off(obj));
    if (s && !rt_unwinding)
        fprintf(stderr, "recomp: por third: %d: %s drawn in slot %d: semi-finals %.40s v %.40s and %.40s v %.40s, two "
                        "legs, away goals %s; final of one match at a neutral ground\n", year_of(obj), what, index,
                club_name(tree[0]), club_name(tree[1]), club_name(tree[2]), club_name(tree[3]),
                away_goals_off(obj) ? "off" : "on");
    return s;
}

/* The winner and the finalist of a knockout stage at a slot (0 when it is not complete). */
static uint32_t tie_winner(uint32_t obj, int index)
{
    uint32_t win = 0, second = 0;
    season_po_knockout_winners(stage_slot(obj, index), &win, &second);
    return win;
}

static uint32_t tie_loser(uint32_t obj, int index)
{
    uint32_t win = 0, second = 0;
    season_po_knockout_winners(stage_slot(obj, index), &win, &second);
    return second;
}

/* The clubs of a complete group at a slot in place order, or 0. */
static int ordered(uint32_t obj, int index, uint32_t *club)
{
    uint32_t s = stage_slot(obj, index);
    return s && season_po_stage_done(s) ? season_po_order(s, club, TABLE_MAX) : 0;
}

/* The zones' clubs at a place from the top (0: the winner) in promotion order, with their points and matches; returns
 * the zones found. */
static int zone_places(uint32_t obj, int place, uint32_t *club, int *points, int *played)
{
    uint32_t t[ZONES], c[TABLE_MAX];
    int pts[TABLE_MAX], pl[TABLE_MAX], k = 0, nt = base_tables(obj, t);
    for (int z = 0; z < nt; z++) {
        int n = promotion_order(obj, t[z], c, pts, pl);
        if (place >= n) continue;
        club[k] = c[place], points[k] = pts[place], played[k] = pl[place];
        k++;
    }
    return k;
}

/* The place above the direct relegation places of each zone (the zone's +0xc1). */
static int zone_playout(uint32_t obj, uint32_t *club)
{
    uint32_t t[ZONES], c[TABLE_MAX];
    int pts[TABLE_MAX], pl[TABLE_MAX], k = 0, nt = base_tables(obj, t);
    for (int z = 0; z < nt; z++) {
        int n = table_order(t[z], c, pts, pl), at = n - (int8_t)g_mem[t[z] + DOWN] - 1;
        if (at >= 1 && at < n) club[k++] = c[at];
    }
    return k;
}

/* The best clubs of the zones or series: the top `each` of each (promotion order) and the best `extra` of the next
 * place, all ranked by points a match. Returns the count (zones x each + extra), or 0. */
static int best_of(uint32_t obj, int each, int extra, uint32_t *out)
{
    uint32_t t[ZONES], all[TABLE_MAX], nx[ZONES];
    int ap[TABLE_MAX], am[TABLE_MAX], xp[ZONES], xm[ZONES], rank[TABLE_MAX], rx[ZONES], n = 0, nz = base_tables(obj, t);
    for (int p = 0; p < each; p++) {
        uint32_t c[ZONES];
        int pp[ZONES], pm[ZONES];
        if (zone_places(obj, p, c, pp, pm) != nz) return 0;
        for (int z = 0; z < nz; z++) all[n] = c[z], ap[n] = pp[z], am[n] = pm[z], n++;
    }
    if (extra) {
        if (zone_places(obj, each, nx, xp, xm) != nz || extra > nz) return 0;
        season_por_third_rank(xp, xm, nz, rx);
        for (int i = 0; i < extra; i++) all[n] = nx[rx[i]], ap[n] = xp[rx[i]], am[n] = xm[rx[i]], n++;
    }
    season_por_third_rank(ap, am, n, rank);
    for (int i = 0; i < n; i++) out[i] = all[rank[i]];
    return n;
}

/* Every club of the eight series in promotion order (count[z] of them, NULL for none wanted); returns 1 when there are
 * eight of at least `least` clubs. */
static int eight_series(uint32_t obj, int least, uint32_t (*c)[TABLE_MAX], int *count)
{
    uint32_t t[ZONES];
    int p[TABLE_MAX], m[TABLE_MAX];
    if (base_tables(obj, t) != 8) return 0;
    for (int z = 0; z < 8; z++) {
        int n = promotion_order(obj, t[z], c[z], p, m);
        if (n < least) return 0;
        if (count) count[z] = n;
    }
    return 1;
}

/* The two promotion groups, North and South (the season pages: series A to D and E to H): the top 2 of each series in
 * groups of 8 (2013/14 to 2016/17), or the winners in groups of 4 (2020/21). Returns the size, or 0. */
static int north_south(uint32_t obj, int each, uint32_t *a, uint32_t *b)
{
    uint32_t c[8][TABLE_MAX];
    if (!eight_series(obj, each, c, NULL)) return 0;
    for (int z = 0; z < 4; z++)
        for (int p = 0; p < each; p++) a[z * each + p] = c[z][p], b[z * each + p] = c[4 + z][p];
    return 4 * each;
}

/* The places and points of every zone or series, for the log (tests/seasons/por_third_run.py reads them). */
static void say_series(uint32_t obj)
{
    uint32_t t[ZONES], c[TABLE_MAX];
    int p[TABLE_MAX], m[TABLE_MAX], nt = base_tables(obj, t);
    for (int z = 0; z < nt && !rt_unwinding; z++) {
        int n = promotion_order(obj, t[z], c, p, m);
        fprintf(stderr, "recomp: por third: %d: series %c:", year_of(obj), 'A' + z);
        for (int x = 0; x < n; x++) fprintf(stderr, "%s %.40s=%d", x ? "," : "", club_name(c[x]), p[x]);
        fprintf(stderr, "\n");
    }
}

/* The four of the knockout of 2005/06 to 2008/09: the series winners, or the winners of the promotion groups (from slot
 * `groups`), A to D, in the order of the tree (season_por_third_ko4_tree). */
static int ko4_clubs(uint32_t obj, int groups, uint32_t *tree)
{
    uint32_t c[TABLE_MAX], four[ZONES];
    int p[TABLE_MAX], m[TABLE_MAX], at[4];
    if (groups < 0) {
        if (zone_places(obj, 0, four, p, m) != 4) return 0;
    } else {
        for (int g = 0; g < 4; g++) {
            if (!ordered(obj, groups + g, c)) return 0;
            four[g] = c[0];
        }
    }
    season_por_third_ko4_tree(season_of(obj), at);
    for (int i = 0; i < 4; i++) tree[i] = four[at[i]];
    return 4;
}

/* The start points of clubs in a group of a form from their points in their zone or series. */
static void carry_points(PorForm f, int rel, uint32_t obj, const uint32_t *club, int n, int *start)
{
    uint32_t t[ZONES];
    int nt = base_tables(obj, t);
    for (int i = 0; i < n; i++) {
        int pts = 0, played;
        for (int z = 0; z < nt; z++)
            if (season_po_row_of(t[z], club[i]) >= 0) pts = club_points(t[z], club[i], &played);
        start[i] = season_por_third_carry(f, rel, pts);
    }
}

static int in_list(const uint32_t *l, int n, uint32_t c)
{
    for (int i = 0; i < n; i++)
        if (l[i] == c) return 1;
    return 0;
}

/* 2007/08 and 2008/09: the promotion group of each series (the top 6), then its relegation groups (the rest: 2007/08 by
 * odd and even places, season_por_third_rel_groups), all with half points. */
static int zone_groups(uint32_t obj, PorForm f, int i)
{
    uint32_t t[ZONES], c[TABLE_MAX];
    int p[TABLE_MAX], m[TABLE_MAX], start[8], g = season_por_third_rel_groups(f);
    if (base_tables(obj, t) != 4) return 0;
    for (int z = 0; z < 4; z++) {
        if (promotion_order(obj, t[z], c, p, m) < 6) return 0;
        carry_points(f, 0, obj, c, 6, start);
        if (!group(obj, i + z, c, 6, start, 2, SEASON_PO_VENUE_HOME, "promotion group")) return 0;
    }
    for (int z = 0; z < 4; z++) {
        int n = promotion_order(obj, t[z], c, p, m);
        for (int x = 0; x < g; x++) {
            uint32_t list[SEASON_PO_GROUP_MAX];
            int size = 0;
            for (int k = 6 + x; k < n && size < SEASON_PO_GROUP_MAX; k += g) list[size++] = c[k];
            if (size < 2) return 0;
            carry_points(f, 1, obj, list, size, start);
            if (!group(obj, i + 4 + z * g + x, list, size, start, 2, SEASON_PO_VENUE_HOME, "relegation group")) return 0;
        }
    }
    return 1;
}

/* 2013/14 to 2016/17: the eight relegation groups of 8 (season_por_third_rel8), less the places of a series that lacks
 * clubs (L28). */
static int rel_eight(uint32_t obj, PorForm f, int at)
{
    uint32_t c[8][TABLE_MAX];
    int count[8];
    if (!eight_series(obj, 5, c, count)) return 0;
    for (int g = 0; g < 8; g++) {
        uint32_t list[8];
        int start[8], size = 0;
        for (int j = 0; j < 8; j++) {
            int s, place = season_por_third_rel8(season_of(obj), g, j, &s);
            if (place <= count[s]) list[size++] = c[s][place - 1];
        }
        carry_points(f, 1, obj, list, size, start);
        if (size < 3 || !group(obj, at + g, list, size, start, 2, SEASON_PO_VENUE_HOME, "relegation group")) return 0;
    }
    return 1;
}

/* The clubs of the play-outs (flag 2 of season_por_third_rel_places: the third last of each relegation group of
 * 2013/14 to 2016/17, slots first..first + n - 1, the zones from north to south), in the order of the groups. Returns
 * the count (every group complete), or 0. */
static int playout_clubs(uint32_t obj, PorForm f, int first, int n, uint32_t *out)
{
    uint32_t c[TABLE_MAX];
    int k = 0;
    for (int g = 0; g < n && g < 8; g++) {
        int size = ordered(obj, first + g, c), flags[TABLE_MAX];
        if (!size) return 0;
        season_por_third_rel_places(f, size, 0, flags);
        for (int j = 0; j < size; j++)
            if (flags[j] == 2 && k < 8) out[k++] = c[j];
    }
    return k;
}

/* 2020/21: the eight Liga 3 qualification groups of 4, the 2nd to 5th of the series (season_por_third_qualify). */
static int qualification(uint32_t obj, int i)
{
    uint32_t c[8][TABLE_MAX];
    if (!eight_series(obj, 5, c, NULL)) return 0;
    for (int g = 0; g < 8; g++) {
        uint32_t four[4];
        for (int j = 0; j < 4; j++) {
            int s, place = season_por_third_qualify(g, j, &s);
            four[j] = c[s][place - 1];
        }
        if (!group(obj, i + g, four, 4, NULL, 2, SEASON_PO_VENUE_HOME, "Liga 3 qualification group")) return 0;
    }
    return 1;
}

/* The relegation series of Liga 3: the clubs of the two series below their top 4 (c[s]: the clubs of series s in
 * promotion order, pts[s] their points, n[s] of them) with bonus points. 2021/22 and 2022/23: four series of 4
 * (season_por_third_liga3_rel); from 2023/24: each series' 5th to 10th in a series of 6. */
static int liga3_rel(uint32_t obj, PorForm f, int i, uint32_t (*c)[TABLE_MAX], int (*pts)[TABLE_MAX], const int *n)
{
    int season = season_of(obj);
    if (f == POR_LIGA3_ONE) {
        for (int s = 0; s < 2; s++) {
            int size = n[s] - 4, start[8];
            if (size < 2 || size > SEASON_PO_GROUP_MAX) return 0;
            for (int j = 0; j < size; j++) start[j] = season_por_third_liga3_bonus(f, season, 5 + j, pts[s][4 + j]);
            if (!group(obj, i + s, c[s] + 4, size, start, 2, SEASON_PO_VENUE_HOME,
                       s ? "relegation series B" : "relegation series A"))
                return 0;
        }
        return 1;
    }
    for (int g = 0; g < 4; g++) {
        uint32_t four[4];
        int start[4], size = 0;
        for (int j = 0; j < 4; j++) {
            int s, place = season_por_third_liga3_rel(g, j, &s);
            if (place > n[s]) continue;                     /* a series that lacks clubs (L28) */
            four[size] = c[s][place - 1];
            start[size++] = season_por_third_liga3_bonus(f, season, place, pts[s][place - 1]);
        }
        if (size < 2 || !group(obj, i + g, four, size, start, 2, SEASON_PO_VENUE_HOME, "relegation series")) return 0;
    }
    return 1;
}

/* The relegated clubs of each relegation series of Liga 3: the row's down count over the series (2027/28 has none
 * yet: 4, as every row from 2023/24, Q248). */
static int liga3_down_each(PorForm f, int season)
{
    const SeasonRule *r = season_rules_row_of(FILE_B, season);
    int down = r && r->down >= 0 ? r->down : 4, series = f == POR_LIGA3_ONE ? 2 : 4;
    return down / series;
}

/* The upper league's clubs of the ties (u: the 17th and 18th, or the 16th) when the Segunda Liga's table is complete
 * and the ties and `later` days fit: 1, 0 waits for the table, -1 not played. */
static int upper_ready(uint32_t obj, const uint32_t *lower, int n, int later, uint32_t *u)
{
    uint32_t up = league_above(obj);
    for (int i = 0; i < n; i++)
        if (!readable(lower[i])) return -1;
    if (!up) return -1;
    if (!table_done(up)) return fits(obj, tie_days(2) + later) ? 0 : -1;
    if (!fits(obj, tie_days(2) + later)) return -1;
    u[0] = upper_club(up, n), u[1] = upper_club(up, 1);     /* n 2: the 17th and the 18th; n 1: the 16th */
    return u[0] && u[n - 1] ? 1 : -1;
}

static int upper_ties(uint32_t obj, int index, const uint32_t *lower, int n, const uint32_t *u)
{
    uint32_t up = league_above(obj);
    g_mem[up + DOWN_PLAYOFF] = (uint8_t)n;
    season_shape_playout(up, season_sizes_row_season(up, FILE_UP), n);
    const char *what = n == 2 ? "tie with the Segunda Liga" : "tie with Liga Portugal 2's 16th";
    for (int i = 0; i < n; i++) {
        int first = season_por_third_upper_first(season_of(obj), i);
        if (!tie(obj, index + i, first ? u[i] : lower[i], first ? lower[i] : u[i], 2, SEASON_PO_VENUE_HOME, what))
            return 0;
    }
    return 1;
}

/* Builds phase k of the form. 1 built, 0 waits (the next day again), -1 not played (the settle plays the nearest
 * form). */
static int build_phase(uint32_t obj, PorForm f, int k, const int *first)
{
    int i = first[k], grp = season_po_group_rounds(4, 2);
    uint32_t c[TABLE_MAX], a[TABLE_MAX], b[TABLE_MAX], tree[4];
    if (k == 0) {
        say_series(obj);
        uint32_t t[ZONES];
        int sizes[ZONES], nt = base_tables(obj, t);
        for (int z = 0; z < nt; z++) sizes[z] = (int16_t)rd16(g_mem, t[z] + COMP_CLUBS);
        if (!season_por_third_holds(f, season_of(obj), nt, sizes)) {
            fprintf(stderr, "recomp: por third: %d: the series hold too few clubs for the second stage (L28)\n", year_of(obj));
            return -1;
        }
    }
    switch (f) {
    case POR_PLAYOUT3:
        /* One meeting at neutral grounds (rows por-3 to -21). */
        if (zone_playout(obj, c) != 3 || !fits(obj, group_days(obj, season_po_group_rounds(3, 1)))) return -1;
        return group(obj, i, c, 3, NULL, 1, SEASON_PO_VENUE_NEUTRAL, "play-out group") ? 1 : -1;
    case POR_GROUP3: {
        int p[ZONES], m[ZONES];
        if (zone_places(obj, 0, c, p, m) != 3 || !fits(obj, group_days(obj, season_po_group_rounds(3, 2)))) return -1;
        return group(obj, i, c, 3, NULL, 2, SEASON_PO_VENUE_HOME, "group of the zone winners") ? 1 : -1;
    }
    case POR_KO4:
        if (!ko4_clubs(obj, -1, tree) || !fits(obj, ko4_days())) return -1;
        return ko4(obj, i, tree, "play-off of the zone winners") ? 1 : -1;
    case POR_GROUPS_KO4:
    case POR_GROUPS_KO4_ONE:
        if (k == 0) {
            /* Groups of 6 (10 rounds): the knockout waits for all of them, as League::update_for_date 0x6847c0 calls
             * advance_stage only when every stage up to +0x30 is complete (0x6849aa..0x6849e3). */
            if (!fits(obj, group_days(obj, season_po_group_rounds(6, 2)) + later_days(f, k))) return -1;
            return zone_groups(obj, f, i) ? 1 : -1;
        }
        if (!ko4_clubs(obj, first[0], tree) || !fits(obj, ko4_days())) return -1;
        return ko4(obj, i, tree, "play-off of the group winners") ? 1 : -1;
    case POR_GROUPS_TIE:
    case POR_GROUPS_TIE2:
    case POR_GROUPS_CROSS:
        if (k == 0) {
            if (!fits(obj, group_days(obj, season_po_group_rounds(8, 2)) + later_days(f, k))) return -1;
            if (north_south(obj, 2, a, b) != 8) return -1;
            if (!group(obj, i, a, 8, NULL, 2, SEASON_PO_VENUE_HOME, "promotion group North") ||
                !group(obj, i + 1, b, 8, NULL, 2, SEASON_PO_VENUE_HOME, "promotion group South"))
                return -1;
            return rel_eight(obj, f, i + 2) ? 1 : -1;
        }
        if (k == 1) {
            uint32_t sixth[8], u[2] = {0, 0};
            if (ordered(obj, first[0], a) < 2 || ordered(obj, first[0] + 1, b) < 2 ||
                playout_clubs(obj, f, first[0] + 2, 8, sixth) != 8)
                return -1;
            uint32_t lower[2] = {a[1], b[1]};
            if (f == POR_GROUPS_CROSS) {
                int r = upper_ready(obj, lower, 2, later_days(f, k), u);
                if (r <= 0) return r;
            } else if (!fits(obj, tie_days(2) + later_days(f, k))) {
                return -1;
            }
            /* The runners-up's tie or ties, the final of the group winners (title), and the four play-out ties of the
             * eight 6ths (season_por_third_playout_ties). */
            int at = i, south = season_por_third_runner_first(season_of(obj));
            if (f == POR_GROUPS_CROSS) {
                if (!upper_ties(obj, at, lower, 2, u)) return -1;
                at += 2;
            } else if (!tie(obj, at++, south ? b[1] : a[1], south ? a[1] : b[1], 2, SEASON_PO_VENUE_HOME,
                            "runners-up play-off")) {
                return -1;
            }
            if (!tie(obj, at++, a[0], b[0], 1, SEASON_PO_VENUE_NEUTRAL, "final of the group winners")) return -1;
            int home[4], away[4], n = season_por_third_playout_ties(season_of(obj), home, away);
            for (int x = 0; x < n; x++)
                if (!tie(obj, at + x, sixth[home[x]], sixth[away[x]], 2, SEASON_PO_VENUE_HOME, "play-out")) return -1;
            return 1;
        } else {
            /* The second play-out round (2015/16, 2016/17): the winners in two ties. */
            int play = first[1] + (f == POR_GROUPS_CROSS ? 3 : 2), home[2], away[2];
            int n = season_por_third_playout_second(season_of(obj), home, away);
            if (n != 2 || !fits(obj, tie_days(2))) return -1;
            for (int x = 0; x < n; x++)
                if (!tie(obj, i + x, tie_winner(obj, play + home[x]), tie_winner(obj, play + away[x]), 2,
                         SEASON_PO_VENUE_HOME, "play-out, second round"))
                    return -1;
            return 1;
        }
    case POR_KO8:
        if (k == 0) {
            uint32_t e[8];
            /* 2017/18: the 5 winners and the best 3 runners-up; 2018/19: the top 2 of the 4 series. */
            int got = season_of(obj) == 2017 ? best_of(obj, 1, 3, e) : best_of(obj, 2, 0, e);
            if (got != 8 || !fits(obj, tie_days(2) + later_days(f, k))) return -1;
            /* 0.8.3 (issue 173, decision 6 of the research of 7 December 2026): the real quarter-finals were drawn (the
             * season pages, bracket of 2017-18 and 2018-19 Campeonato de Portugal). The game's random function
             * utils_random 0x90cfc0 (cdecl (range): 0 to range - 1) draws the eight clubs in order: the first drawn
             * of each pair at home first. The semi-finals pair the first two and the last two quarter-finals. */
            for (int x = 7; x > 0; x--) {
                uint32_t a[1] = {(uint32_t)(x + 1)};
                int r = (int)call_cdecl(F_RANDOM, 1, a);
                if (rt_unwinding) return -1;
                if (r < 0 || r > x) r = 0;
                uint32_t t = e[x];
                e[x] = e[r], e[r] = t;
            }
            for (int q = 0; q < 4; q++)
                if (!tie(obj, i + q, e[2 * q], e[2 * q + 1], 2, SEASON_PO_VENUE_HOME, "quarter-final")) return -1;
            return 1;
        }
        if (!fits(obj, ko4_days())) return -1;
        /* The winner of the 4 v 5 quarter-final at home first to the 1 v 8 winner; the 3 v 6 winner to the 2 v 7. */
        tree[0] = tie_winner(obj, i - 3), tree[1] = tie_winner(obj, i - 4);
        tree[2] = tie_winner(obj, i - 1), tree[3] = tie_winner(obj, i - 2);
        return ko4(obj, i, tree, "semi-finals and final") ? 1 : -1;
    case POR_GROUPS2:
    case POR_GROUPS2_NOQ:
        if (k == 0) {
            if (north_south(obj, 1, a, b) != 4 || !fits(obj, group_days(obj, grp) + later_days(f, k))) return -1;
            if (!group(obj, i, a, 4, NULL, 2, SEASON_PO_VENUE_HOME, "promotion group North") ||
                !group(obj, i + 1, b, 4, NULL, 2, SEASON_PO_VENUE_HOME, "promotion group South"))
                return -1;
            if (f == POR_GROUPS2_NOQ) return 1;
            return qualification(obj, i + 2) ? 1 : -1;
        }
        if (ordered(obj, first[0], a) < 1 || ordered(obj, first[0] + 1, b) < 1 || !fits(obj, tie_days(1))) return -1;
        return tie(obj, i, a[0], b[0], 1, SEASON_PO_VENUE_NEUTRAL, "final of the group winners") ? 1 : -1;
    case POR_LIGA3_TWO:
    case POR_LIGA3_ONE: {
        if (k == 0) {
            uint32_t t[2];
            int p[2][TABLE_MAX], m[TABLE_MAX];
            if (base_tables(obj, t) != 2) return -1;
            int n1 = promotion_order(obj, t[0], a, p[0], m), n2 = promotion_order(obj, t[1], b, p[1], m);
            int promo = f == POR_LIGA3_ONE ? 8 : 4, nn[2] = {n1, n2};
            if (n1 < 6 || n2 < 6) return -1;
            if (!fits(obj, group_days(obj, season_po_group_rounds(promo, 2)) + later_days(f, k))) return -1;
            if (f == POR_LIGA3_ONE) {
                uint32_t eight[8];
                for (int x = 0; x < 4; x++) eight[x] = a[x], eight[4 + x] = b[x];
                if (!group(obj, i, eight, 8, NULL, 2, SEASON_PO_VENUE_HOME, "promotion series")) return -1;
                i++;
            } else {
                uint32_t p1[4], p2[4];
                for (int x = 0; x < 4; x++) {
                    p1[x] = season_por_third_liga3_cross(0, x) ? b[x] : a[x];
                    p2[x] = season_por_third_liga3_cross(1, x) ? b[x] : a[x];
                }
                if (!group(obj, i, p1, 4, NULL, 2, SEASON_PO_VENUE_HOME, "promotion series 1") ||
                    !group(obj, i + 1, p2, 4, NULL, 2, SEASON_PO_VENUE_HOME, "promotion series 2"))
                    return -1;
                i += 2;
            }
            /* The relegation series take the clubs below the top 4 of each series in the same order (a reserve side
             * that may not go up plays them in its place's stead). */
            uint32_t lists[2][TABLE_MAX];
            memcpy(lists[0], a, sizeof lists[0]);
            memcpy(lists[1], b, sizeof lists[1]);
            return liga3_rel(obj, f, i, lists, p, nn) ? 1 : -1;
        }
        if (f == POR_LIGA3_TWO && k == 1) {
            if (ordered(obj, first[0], a) < 2 || ordered(obj, first[0] + 1, b) < 2 ||
                !fits(obj, tie_days(2) + later_days(f, k)))
                return -1;
            /* The final of the series winners at the Estádio Nacional (a neutral ground), the runners-up's tie. */
            return tie(obj, i, a[0], b[0], 1, SEASON_PO_VENUE_NEUTRAL, "final of the series winners") &&
                   tie(obj, i + 1, a[1], b[1], 2, SEASON_PO_VENUE_HOME, "runners-up play-off") ? 1 : -1;
        }
        uint32_t lower[1] = {0}, u[2] = {0, 0};
        if (f == POR_LIGA3_ONE) {
            if (ordered(obj, first[0], c) >= 3) lower[0] = c[2];
        } else {
            lower[0] = tie_winner(obj, first[1] + 1);
        }
        int r = upper_ready(obj, lower, 1, 0, u);
        if (r <= 0) return r;
        return upper_ties(obj, i, lower, 1, u) ? 1 : -1;
    }
    default: break;
    }
    return -1;
}

/* ---- The settle ---- */

typedef struct {
    uint32_t up[8], down[96], upper_down[2], stay[32];
    int nup, ndown, nupper, nstay;
    int promotion, relegation;          /* 1: the second stage decided who goes up (down); relegation 2: more
                                         * clubs than the direct places */
    int down_rest;                      /* 1: every club of the base tables not in up or stay goes down (2020/21) */
} Settle;

static void add_up(Settle *s, uint32_t c) { if (c && s->nup < 8) s->up[s->nup++] = c; }
static void add_down(Settle *s, uint32_t c) { if (c && s->ndown < 96) s->down[s->ndown++] = c; }
static void add_stay(Settle *s, uint32_t c) { if (c && s->nstay < 32) s->stay[s->nstay++] = c; }

/* A tie between a club of this tier (lower) and the upper league: a lower winner goes up, the upper club down. */
static void cross_outcome(uint32_t obj, int index, uint32_t lower, Settle *s)
{
    uint32_t st = stage_slot(obj, index), win = 0, second = 0;
    if (!st || !lower || !season_po_knockout_winners(st, &win, &second)) return;
    if (win == lower) {
        add_up(s, lower);
        if (s->nupper < 2) s->upper_down[s->nupper++] = second;
    }
    fprintf(stderr, "recomp: por third: %d: %.40s wins the tie with %.40s\n", year_of(obj), club_name(win),
            club_name(second));
}

static void say_final(uint32_t obj, int index, const char *what)
{
    uint32_t w = tie_winner(obj, index);
    if (w) fprintf(stderr, "recomp: por third: %d: %.40s win the %s\n", year_of(obj), club_name(w), what);
}

/* The relegation groups of slots from..from + n - 1: the places of each that go down (season_por_third_rel_places).
 * Returns 1 when every group is complete. */
static int rel_outcome(uint32_t obj, PorForm f, int from, int n, int down_each, Settle *s)
{
    uint32_t c[TABLE_MAX];
    int done = 1;
    for (int g = 0; g < n; g++) {
        int size = ordered(obj, from + g, c), flags[TABLE_MAX];
        if (!size) {
            done = 0;
            continue;
        }
        season_por_third_rel_places(f, size, down_each, flags);
        for (int j = 0; j < size; j++)
            if (flags[j] == 1) add_down(s, c[j]);
    }
    return done;
}

/* 2007/08: the worse of the runners-up of a series' two relegation groups goes down too (row por-57: "the worse
 * of the two sub-series runners-up"; flag 3 of season_por_third_rel_places). Groups of series z at from + z x groups. */
static void worse_second(uint32_t obj, PorForm f, int from, Settle *s)
{
    uint32_t c[TABLE_MAX], two[2];
    int g = season_por_third_rel_groups(f), pts[2], pl[2], rank[2];
    for (int z = 0; z < 4; z++) {
        int k = 0;
        for (int x = 0; x < g; x++) {
            int at = from + z * g + x, size = ordered(obj, at, c), flags[TABLE_MAX];
            season_por_third_rel_places(f, size, 0, flags);
            for (int j = 0; j < size && k < 2; j++)
                if (flags[j] == 3) {
                    two[k] = c[j];
                    pts[k] = club_points(stage_slot(obj, at), c[j], &pl[k]);
                    k++;
                }
        }
        if (k != 2) continue;
        season_por_third_rank(pts, pl, 2, rank);
        add_down(s, two[rank[1]]);
    }
}

static void read_outcome(uint32_t obj, PorForm f, const int *first, const int *last, int phases, Settle *s)
{
    uint32_t c[TABLE_MAX], d[TABLE_MAX];
    int done = (int32_t)rd32(g_mem, obj + COMP_STAGE_LAST), season = season_of(obj), p, r;
    switch (f) {
    case POR_PLAYOUT3:
        if (ordered(obj, first[0], c) == 3) {
            const SeasonRule *row = season_rules_row_of(FILE_B, season);
            if (season_por_third_playout_down(row ? row->playoffs_text : NULL) == 2) add_down(s, c[1]);
            add_down(s, c[2]);
            s->relegation = 2;      /* beside the direct places */
        }
        break;
    case POR_GROUP3: {
        const SeasonRule *row = season_rules_row_of(FILE_B, season);
        int up = row && row->up > 0 && row->up <= 3 ? row->up : 2;
        if (ordered(obj, first[0], c) == 3) {
            for (int i = 0; i < up; i++) add_up(s, c[i]);
            s->promotion = 1;
        }
        /* 2009/10, 2011/12: the direct places of each zone and the 2 worst clubs of the place above them. */
        int worst = season_por_third_worst(row ? row->down_text : NULL);
        uint32_t t[ZONES], w[ZONES];
        int wp[ZONES], wm[ZONES], rank[ZONES], nt = base_tables(obj, t), nw = zone_playout(obj, w);
        for (int z = 0; worst && nw == nt && z < nt; z++) {
            int pp[TABLE_MAX], mm[TABLE_MAX], n = table_order(t[z], d, pp, mm), direct = (int8_t)g_mem[t[z] + DOWN];
            for (int i = n - direct; i < n; i++) add_down(s, d[i]);
            wp[z] = pp[n - direct - 1], wm[z] = mm[n - direct - 1];
        }
        if (worst && nw == nt) {
            season_por_third_rank(wp, wm, nt, rank);
            for (int i = 0; i < worst && i < nt; i++) add_down(s, w[rank[nt - 1 - i]]);
            s->relegation = 1;
        }
        break;
    }
    case POR_KO4:
    case POR_GROUPS_KO4:
    case POR_GROUPS_KO4_ONE:
    case POR_KO8: {
        int k = f == POR_KO4 ? 0 : 1;
        if (f == POR_GROUPS_KO4 || f == POR_GROUPS_KO4_ONE) {
            season_por_third_phase_stages(f, 0, &p, &r);
            if (rel_outcome(obj, f, first[0] + p, r, 0, s)) {
                if (f == POR_GROUPS_KO4) worse_second(obj, f, first[0] + p, s);
                s->relegation = 1;
            } else {
                s->ndown = 0;
            }
        }
        if (phases > k && done >= last[k]) {
            uint32_t st = stage_slot(obj, first[k]), win = 0, second = 0;
            if (season_po_knockout_winners(st, &win, &second)) {
                add_up(s, win), add_up(s, second), s->promotion = 1;
                fprintf(stderr, "recomp: por third: %d: %.40s win the final\n", year_of(obj), club_name(win));
            }
        }
        break;
    }
    case POR_GROUPS_TIE:
    case POR_GROUPS_TIE2:
    case POR_GROUPS_CROSS: {
        if (ordered(obj, first[0], c) >= 2 && ordered(obj, first[0] + 1, d) >= 2) {
            add_up(s, c[0]), add_up(s, d[0]);
            s->promotion = 1;
            if (phases > 1 && done >= last[1]) {
                if (f == POR_GROUPS_CROSS) {
                    cross_outcome(obj, first[1], c[1], s), cross_outcome(obj, first[1] + 1, d[1], s);
                    say_final(obj, first[1] + 2, "final of the group winners");
                } else {
                    add_up(s, tie_winner(obj, first[1]));
                    say_final(obj, first[1] + 1, "final of the group winners");
                }
            }
        }
        season_por_third_phase_stages(f, 0, &p, &r);
        int rel_done = rel_outcome(obj, f, first[0] + p, r, 0, s);
        /* The play-outs: the loser of each tie goes down. */
        int playout = first[1] + (f == POR_GROUPS_CROSS ? 3 : 2), round2 = phases > 2 ? first[2] : -1;
        int played = phases > 1 && done >= last[1];
        for (int x = 0; played && x < 4; x++) played = tie_loser(obj, playout + x) != 0;
        for (int x = 0; played && x < 4; x++) add_down(s, tie_loser(obj, playout + x));
        int second = round2 >= 0 && done >= last[2] && tie_loser(obj, round2) && tie_loser(obj, round2 + 1);
        for (int x = 0; played && second && x < 2; x++) add_down(s, tie_loser(obj, round2 + x));
        if (rel_done && played && (round2 < 0 || second)) {
            s->relegation = 1;
        } else {
            s->ndown = 0;           /* the relegation stages not complete: the zones' places relegate */
        }
        break;
    }
    case POR_GROUPS2:
    case POR_GROUPS2_NOQ:
        if (ordered(obj, first[0], c) >= 4 && ordered(obj, first[0] + 1, d) >= 4) {
            add_up(s, c[0]), add_up(s, d[0]);
            s->promotion = 1;
            if (phases > 1 && done >= last[1]) say_final(obj, first[1], "final of the group winners");
            if (f == POR_GROUPS2) {
                /* Liga 3: the six other promotion-group clubs and the top 2 of each qualification group stay; every
                 * other club of the zones leaves the tier (status 3; season_divisions.c group_refill). */
                int groups = 0;
                for (int x = 1; x < 4; x++) add_stay(s, c[x]), add_stay(s, d[x]);
                for (int g = 0; g < 8; g++) {
                    uint32_t q[TABLE_MAX];
                    if (ordered(obj, first[0] + 2 + g, q) != 4) continue;
                    add_stay(s, q[0]), add_stay(s, q[1]);
                    groups++;
                }
                if (groups == 8) s->relegation = 1, s->down_rest = 1;
            }
        }
        break;
    case POR_BEST2: {
        /* 2019/20 (L22): the two clubs with the most points a match of all zones go up (a reserve side that may not go
         * up leaves its place to the next club; the two best are among the top 2 of the zones), none down. */
        uint32_t all[2 * ZONES];
        int ap[2 * ZONES], am[2 * ZONES], rank[2 * ZONES], n = 0;
        for (int pl = 0; pl < 2; pl++) {
            uint32_t z[ZONES];
            int zp[ZONES], zm[ZONES], nz = zone_places(obj, pl, z, zp, zm);
            for (int x = 0; x < nz; x++) all[n] = z[x], ap[n] = zp[x], am[n] = zm[x], n++;
        }
        season_por_third_rank(ap, am, n, rank);
        if (n >= 2) add_up(s, all[rank[0]]), add_up(s, all[rank[1]]), s->promotion = 1;
        s->relegation = 1;
        break;
    }
    case POR_LIGA3_TWO:
    case POR_LIGA3_ONE: {
        int promo = f == POR_LIGA3_ONE ? 1 : 2;
        if (f == POR_LIGA3_ONE && ordered(obj, first[0], c) >= 3) add_up(s, c[0]), add_up(s, c[1]), s->promotion = 1;
        if (f == POR_LIGA3_TWO && ordered(obj, first[0], c) >= 2 && ordered(obj, first[0] + 1, d) >= 2)
            add_up(s, c[0]), add_up(s, d[0]), s->promotion = 1;
        season_por_third_phase_stages(f, 0, &p, &r);
        if (rel_outcome(obj, f, first[0] + promo, r, liga3_down_each(f, season), s)) s->relegation = 1;
        else s->ndown = 0;
        if (f == POR_LIGA3_TWO && phases > 1 && done >= last[1]) say_final(obj, first[1], "final of the series winners");
        int t = phases - 1;
        if (s->promotion && done >= last[t]) {
            uint32_t lower = 0;
            if (f == POR_LIGA3_ONE && ordered(obj, first[0], c) >= 3) lower = c[2];
            if (f == POR_LIGA3_TWO) lower = tie_winner(obj, first[1] + 1);
            cross_outcome(obj, first[t], lower, s);
        }
        break;
    }
    default: break;
    }
}

static int tie_form(PorForm f) { return f == POR_GROUPS_CROSS || f == POR_LIGA3_TWO || f == POR_LIGA3_ONE; }

static void settle(uint32_t obj, PorForm f, const int *first, const int *last, int phases, const char *why)
{
    int base = base_of(obj), season = season_of(obj);
    Settle s;
    memset(&s, 0, sizeof s);
    read_outcome(obj, f, first, last, phases, &s);
    if (rt_unwinding) return;
    /* The base tables: their statuses from the second stage. */
    uint32_t t[ZONES];
    int nt = base_tables(obj, t), sizes[ZONES];
    for (int z = 0; z < nt; z++) sizes[z] = (int16_t)rd16(g_mem, t[z] + COMP_CLUBS);
    if (!s.promotion && !season_por_third_holds(f, season, nt, sizes)) {
        /* Left out (L28): the row's clubs up, the winners by points a match, then the next places. */
        const SeasonRule *r = season_rules_row_of(FILE_B, season);
        int up = f == POR_GROUPS_TIE || f == POR_GROUPS_TIE2 ? 3 : r && r->up > 0 ? r->up : 2;
        for (int pl = 0; pl < TABLE_MAX && s.nup < up; pl++) {
            uint32_t c[ZONES];
            int zp[ZONES], zm[ZONES], rank[ZONES], nz = zone_places(obj, pl, c, zp, zm);
            if (!nz) break;
            season_por_third_rank(zp, zm, nz, rank);
            for (int x = 0; x < nz && s.nup < up; x++) add_up(&s, c[rank[x]]);
        }
        s.promotion = s.nup > 0;
        note_nearest(obj, season, f);
    }
    for (int z = 0; z < nt; z++) {
        int n = (int16_t)rd16(g_mem, t[z] + COMP_CLUBS);
        for (int i = 0; i < n && i < TABLE_MAX; i++) {
            uint32_t row = row_addr(t[z], i), club = rd32(g_mem, row);
            int st = g_mem[row + ROW_STATUS];
            if (s.promotion && (st == ST_UP || st == ST_CHAMPION) && !in_list(s.up, s.nup, club)) st = ST_NONE;
            if (s.relegation == 1 && st == ST_DOWN) st = ST_NONE;
            if (in_list(s.up, s.nup, club)) st = ST_UP;
            if (in_list(s.down, s.ndown, club)) st = ST_DOWN;
            if (s.down_rest && st != ST_UP && !in_list(s.stay, s.nstay, club)) st = ST_DOWN;
            g_mem[row + ROW_STATUS] = (uint8_t)st;
        }
    }
    /* The upper league's clubs that lost a tie go down; with no tie played, it keeps no play-off place. */
    uint32_t up = league_above(obj);
    for (int i = 0; up && i < s.nupper; i++) {
        int at = season_po_row_of(up, s.upper_down[i]);
        if (at >= 0) g_mem[row_addr(up, at) + ROW_STATUS] = ST_DOWN;
    }
    if (tie_form(f) && phases && (int32_t)rd32(g_mem, obj + COMP_STAGE_LAST) < last[phases - 1]) {
        season_shape_ladder(obj, season, 0);
        if (up) {
            g_mem[up + DOWN_PLAYOFF] = 0;
            season_shape_playout(up, season_sizes_row_season(up, FILE_UP), 0);
        }
    }
    if (!s.promotion && !s.relegation) note_nearest(obj, season, f);
    int said = 0;
    fprintf(stderr, "recomp: por third: %d: settled (%s):", year_of(obj), why);
    for (int i = 0; i < s.nup; i++) fprintf(stderr, "%s %.40s up", said++ ? "," : "", club_name(s.up[i]));
    for (int i = 0; i < s.ndown; i++) fprintf(stderr, "%s %.40s down", said++ ? "," : "", club_name(s.down[i]));
    for (int i = 0; i < s.nupper; i++)
        fprintf(stderr, "%s %.40s down from the Segunda Liga", said++ ? "," : "", club_name(s.upper_down[i]));
    if (s.down_rest) fprintf(stderr, "%s %d clubs stay for Liga 3, the others leave", said++ ? "," : "", s.nstay);
    if (f == POR_BEST2) fprintf(stderr, "%s none down (L22)", said++ ? "," : "");
    fprintf(stderr, "%s\n", said ? "" : " the places of the zones or groups");
    /* The stages of the second stage leave the array (as drop_stage): the season closes the next day with the base. */
    uint32_t arr = rd32(g_mem, obj + COMP_STAGES);
    int top = phases ? last[phases - 1] : base - 1;
    for (int i = base; readable(arr) && i <= top; i++) wr32(g_mem, arr + 4u * (uint32_t)i, 0);
    wr32(g_mem, obj + COMP_STAGE_COUNT, (uint32_t)base);
    wr32(g_mem, obj + COMP_STAGE_LAST, (uint32_t)(base - 1));
}

int season_por_third_advance(uint32_t obj)
{
    if (!is_tier(obj) || !season_por_third_live(obj)) return 0;
    PorForm f = form_of(obj);
    int base = base_of(obj), first[3], last[3];
    int phases = season_por_third_phases(f, base, first, last);
    int now = (int32_t)rd32(g_mem, obj + COMP_STAGE_LAST), k = -1;
    if (now == base - 1) k = 0;
    for (int j = 0; j < phases; j++)
        if (now == last[j]) k = j + 1;
    if (k < 0) {
        settle(obj, f, first, last, phases, "a phase is not complete");
        return 1;
    }
    if (k >= phases) {
        settle(obj, f, first, last, phases, "the second stage is complete");
        return 1;
    }
    int r = build_phase(obj, f, k, first);
    if (rt_unwinding) return 1;
    if (r > 0 && k == 0 && test_save()) testrun_save_in(TEST_SAVE_DAYS);
    if (r < 0) {
        /* A phase built in part: its stages stay to +0x30 and the settle reads the complete ones. */
        fprintf(stderr, "recomp: por third: %d: phase %d not played (%d days to the season change)\n", year_of(obj), k + 1,
                left_days(obj));
        settle(obj, f, first, last, phases, "the nearest form");
    }
    return 1;
}

int season_por_third_result(uint32_t obj, int stage)
{
    return stage >= 0 && stage != 0xff && season_por_third_live(obj) && stage >= base_of(obj);
}

/* The Segunda Liga's places of a season with a tie with the tier below (planned from the tier's row and the extra
 * division; the tier's object can be missing at a new game). */
void season_por_third_upper_rules(uint32_t obj)
{
    if (!on() || !readable(obj) || strcmp(season_change_file(obj), FILE_UP)) return;
    int season = season_sizes_row_season(obj, FILE_UP), tier = season_divisions_por_tier(season);
    PorForm f = tier ? row_form(season, tier == 2) : POR_NONE;
    int n = f == POR_GROUPS_CROSS ? 2 : (f == POR_LIGA3_TWO || f == POR_LIGA3_ONE) ? 1 : 0;
    int had = (int8_t)g_mem[obj + DOWN_PLAYOFF];
    g_mem[obj + DOWN_PLAYOFF] = (uint8_t)n;
    /* The direct places are the row's count (the tie's loser goes down beside them). season_sizes.c set_places
     * reads a relegation play-off place as one of the row's places, and the class's set_up_rules does not write
     * +0xc0, so a second set_up_rules of a season of the tie, or the first one after it, read our place and kept one
     * direct place less (2016/17: 3 for the row's 4, 19th to 22nd). */
    const SeasonRule *r = (had || n) ? season_rules_row_of(FILE_UP, season) : NULL;
    if (r && r->down >= 0 && r->down <= 30) g_mem[obj + DOWN] = (uint8_t)r->down;
    if (n) {
        season_shape_playout(obj, season, n);
        fprintf(stderr, "recomp: por third: %s %d: %d place%s above the direct places play%s the tier below\n", FILE_UP,
                season, n, n == 2 ? "s" : "", n == 2 ? "" : "s");
    }
}

/* ---- The class's readers of slot 1 in the new form ----
 *
 * PorSecondB::get_club_array 0x7d2b80 and set_predicted_positions 0x7d2cd0 read the own table and slots 0 and 1 with
 * no test (the loop of 2 at 0x7d2c57..0x7d2cb2). In the new form slot 1 is empty (season_divisions.c group_build), so
 * while a stage of the second stage is there, slot 1 is emptied for the call, as the reader finds it in the rest of
 * the season. */
static void slot1_hidden(void (*original)(void))
{
    uint32_t obj = cpu.ecx, arr = is_tier(obj) ? rd32(g_mem, obj + COMP_STAGES) : 0;
    if (!readable(arr) || !season_divisions_group_form(obj) || (int32_t)rd32(g_mem, obj + COMP_STAGE_LAST) < 1) {
        original();
        return;
    }
    uint32_t saved = rd32(g_mem, arr + 4u);
    wr32(g_mem, arr + 4u, 0);
    original();
    wr32(g_mem, arr + 4u, saved);
}

void o_007d2b80(void);
RT_WRAP(007d2b80, por_third_club_array)
{
    /* The real series: the class makes 60 clubs of three tables (0x3c at 0x7d2b96); here the clubs of every series. */
    uint32_t obj = cpu.ecx, out = rt_arg(0), count_at = rt_arg(1), t[ZONES];
    if (!is_tier(obj) || !season_divisions_por_layout(obj)) {
        slot1_hidden(o_007d2b80);
        return;
    }
    int nt = base_tables(obj, t), all = 0, k = 0;
    for (int z = 0; z < nt; z++) all += (int16_t)rd16(g_mem, t[z] + COMP_CLUBS);
    uint32_t list = season_sizes_game_malloc(4u * (uint32_t)all);
    if (rt_unwinding) return;
    for (int z = 0; list && z < nt; z++)
        for (int i = 0; i < (int16_t)rd16(g_mem, t[z] + COMP_CLUBS); i++)
            wr32(g_mem, list + 4u * (uint32_t)k++, rd32(g_mem, row_addr(t[z], i)));
    wr32(g_mem, out, list);
    wr16(g_mem, count_at, (uint16_t)k);
    rt_ret_stdcall(0, 2);
}
void o_007d2cd0(void);
RT_WRAP(007d2cd0, por_third_positions)
{
    uint32_t obj = cpu.ecx, t[ZONES];
    int n = is_tier(obj) ? season_divisions_por_layout(obj) : 0;
    slot1_hidden(o_007d2cd0);
    /* The series past the class's three: place 3 x i + 1 in each, as 0x7d2df2..0x7d2e05. */
    uint32_t board = rd32(g_mem, obj + 8u);
    if (n <= 3 || rt_unwinding || !readable(board) || base_tables(obj, t) != n) return;
    uint32_t list = season_sizes_game_malloc(4u * TABLE_MAX);
    for (int z = 3; list && z < n && !rt_unwinding; z++) {
        int k = (int16_t)rd16(g_mem, t[z] + COMP_CLUBS);
        for (int i = 0; i < k; i++) wr32(g_mem, list + 4u * (uint32_t)i, rd32(g_mem, row_addr(t[z], i)));
        uint32_t q[4] = {list, (uint32_t)k, 4u, F_BY_POSITION};
        call_cdecl(F_QSORT, 4, q);
        for (int i = 0; i < k && !rt_unwinding; i++) {
            uint32_t a[2] = {rd32(g_mem, list + 4u * (uint32_t)i), (uint32_t)(3 * i + 1)};
            call_this(F_SET_POSITION, board, 2, a);
        }
    }
    season_sizes_game_free(list);
}
