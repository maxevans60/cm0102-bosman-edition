/* The K League of two stages and a championship, 2004 to 2006 (0.7.4 slice 4, item S02; rows aus-jap-kor-327 to -329,
 * seasons 2003/04 to 2005/06 of the rules table).
 *
 * Real life (en.wikipedia.org 2004, 2005 and 2006 K League and their Championship pages): 13, 13 and 14 clubs. Each
 * stage is one round robin (12, 12 and 13 rounds). The overall table holds both stages. The championship takes the two
 * stage winners and the best two clubs of the overall table that are not stage winners (2004: Suwon won stage 2 and was
 * top overall, so the 3rd, Jeonnam, played; 2006: the 4th, FC Seoul). Semi-finals of one match at the stage winners'
 * grounds: the stage winner with the better overall place plays the lower of the two others (2004 Pohang v Ulsan, Suwon
 * v Jeonnam; 2005 Busan v Incheon, Seongnam v Ulsan; 2006 Seongnam v FC Seoul, Suwon v Pohang). A final of two legs,
 * the first at the winner of the first stage winner's semi-final (Pohang, Incheon, Seongnam). The final's winner is the
 * champion (Suwon on penalties after 0-0 and 0-0, Ulsan 6-3, Seongnam 3-1).
 *
 * The original. KorLeague (vtable 0x96cdd0) is a plain league: add_result +0x04 League::add_result 0x685d30,
 * advance_stage +0x28 the empty 0x5a8f60, honours +0x30 0x684640, result handler +0x44 0x686940, final places +0xa4
 * 0x68aa30. KorLeague::set_up_rules 0x66bcc0 does not write the rule flags +0xd9, so they keep League::League's 3
 * (0x6822a7). 0.7.2 plays these rows as one table of the same matches (twice the row's meetings, season_sizes_asia.c).
 *
 * How (the model is JapJ1: create_half_season_stage 0x663c20, add_result 0x663940, the result handler 0x663db0):
 * - set_up_rules (season_kor_stages_rules): the stage count +0x2c 3 (two stage tables and the championship), no stage
 *   yet (+0x30 -1), the rule flags +0xd9 with 0x40 and without 0x1. 0x40: league_next_schedule_round 0x68a030 takes the
 *   dates in order (0x68a081..0x68a08f), so fixture round r of League::create_fixtures 0x6835c0 is on date r - 1, and
 *   the first n' - 1 rounds play each pair once (the grid round is r mod (n' - 1), 0x683b14..0x683b26; the home side
 *   turns in the second half, 0x683b56..0x683b71). Without 0x1 update_positions_and_status 0x684cd0 gives the top row no
 *   champion status and code 5 (0x684dc0), as JapJ1's flags 8 (0x6636b2). A season of one table that follows takes
 *   0x1 back and loses 0x40 (a K League object has 0x40 only from here).
 * - Each league result (the wrap of 0x685d30): the stage table of its half takes it too (season_po_table_add), the half
 *   by the match's date index +0x34 below n' - 1 (as JapJ1 0x66395a with its 15). Each stage table is made at the
 *   first result of its half, of the clubs of the table then, each club with n - 1 matches (season_po_table_make).
 * - The day the table and both stage tables are complete, advance_stage makes the championship in stages[2]
 *   (season_po_stage_four, season_po_knockout_make): semi-finals of one match on day 4, the final's legs on days 8
 *   and 12. Its winner (result code 1) gets the champion status 5 in the table and the title record (Staff_Records::
 *   add_league_champions_record 0x868c50, as the base handler's code 5, 0x686948..0x686957); the finalist (code 2) the
 *   record of JapJ1's finalist (0x86c000, as 0x664077..0x66408f). The stage tables' codes move nothing.
 * - The honours (0x684640) and the final places (0x68aa30, the AFC places) take the winner first and the finalist
 *   second.
 * - No time for the championship before the season change (its update day): the overall table's top club is the
 *   champion (status 5 and the record), the nearest form (Q247).
 * Save and load: the stages and +0x2c, +0x30 and +0xd9 are in the League save 0x6891c0 and load 0x687b10. A save of an
 * earlier build in such a season has +0x2c 0 and plays its season as one table.
 *
 * The championship play-off of the top six, 2007 to 2011 (0.7.4 slice 19, item S03; rows aus-jap-kor-330 to -334,
 * seasons 2006/07 to 2010/11). Real life (en.wikipedia.org 2007 to 2011 K League Championship pages): 3rd v 6th and 4th v 5th,
 * the two winners, then the 2nd, one match each at the better place with extra time and penalties; a final of two legs
 * against the 1st, who has the second leg (2008 Suwon, 2009 and 2011 Jeonbuk). The final's winner is the champion
 * (2007 Pohang, 5th). One table of the row's meetings, then the ties of season_finals_plan.h fin_plan_kor_six, each a
 * knockout of 2 (season_finals.c) in stages 0 to 4: set_up_rules gives the stage count +0x2c 5 and drops the champion
 * flag 0x1 of +0xd9 (as the stage seasons); advance_stage builds each batch when the stages before it are complete;
 * the final's winner gets the champion status and the title record, the finalist the finalist record; the honours and
 * the final places take them first and second. With fewer days to the season change than the ties need, the top of
 * the table is the champion (the nearest form, as the stage seasons).
 *
 * The base game and RECOMP_KOR_STAGES=off (tests): nothing here acts (season_game_changes). */
#include "win.h"
#include "season_change.h"
#include "season_cups.h"
#include "season_finals.h"
#include "season_jap_vision.h"
#include "season_kor_stages.h"
#include "season_den_groups.h"
#include "season_names.h"
#include "season_po_plan.h"
#include "season_po_shapes.h"
#include "season_arg_po.h"
#include "season_rules.h"
#include "season_shape.h"
#include "season_sizes.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define VT_KOR_LEAGUE 0x0096cdd0u
#define F_ADD_RESULT 0x00685d30u
#define F_CHAMPIONS_RECORD 0x00868c50u  /* Staff_Records::add_league_champions_record, thiscall (club, record) */
#define F_FINALIST_RECORD 0x0086c000u   /* Staff_Records, thiscall (club, record, 0, 0x96, 0x50): JapJ1's finalist */
#define STAFF_RECORDS 0x00dd7f00u

#define COMP_RECORD 4u
#define COMP_STAGES 0xcu
#define COMP_STAGE_COUNT 0x2cu
#define COMP_STAGE_LAST 0x30u
#define COMP_CLUBS 0x3eu
#define COMP_YEAR 0x40u
#define COMP_TABLE 0xb1u
#define RULE_FLAGS 0xd9u                /* u16: 0x1 a champion row (0x684dc0), 0x40 the dates in order (0x68a081) */
#define FLAG_CHAMPION 0x1u
#define FLAG_IN_ORDER 0x40u
#define MATCH_STAGE 0x42u
#define MATCH_DATE_INDEX 0x34u          /* s16: the template date of the match (League::create_fixtures 0x68372d) */
#define ROW_SIZE 0x3bu
#define ROW_PLAYED 0x11u                /* s16: matches played (League::check_complete 0x689ad0 at 0x689b47..0x689b58) */
#define ROW_STATUS 0x37u
#define ST_CHAMPION 5

#define KOR_STAGES 3                    /* the two stage tables and the championship */
#define CHAMPIONSHIP 2
#define TABLE_MAX 64
#define KOR_TITLE_STAGES 5              /* the five ties of the championship play-off of six (fin_plan_kor_six) */

static int readable(uint32_t p) { return p >= 0x10000u && p < 0xfff00000u; }

static int on(void)
{
    static int off = -1;
    if (off < 0) off = getenv("RECOMP_KOR_STAGES") && !strcmp(getenv("RECOMP_KOR_STAGES"), "off");
    return !off && season_game_changes() && season_rules_count();
}

static uint32_t call_this(uint32_t fn, uint32_t self, int nargs, const uint32_t *args)
{
    Cpu saved = cpu;
    cpu.ecx = self;
    uint32_t r = rt_callback(fn, nargs, args);
    if (!rt_unwinding) cpu = saved;
    return r;
}

/* A season of two stages and a championship: the rows whose texts say so (aus-jap-kor-327 to -329). */
static int stage_row(int season)
{
    const SeasonRule *r = season_rules_row_of("kor_league", season);
    return r && r->season == season && r->split_text && !strcmp(r->split_text, "two stages") && r->playoffs_text &&
           strstr(r->playoffs_text, "the two stage winners and the two best other clubs of the overall table") != NULL;
}

/* A season of the championship play-off of the top six (aus-jap-kor-330 to -334). */
static int title_row(int season)
{
    const SeasonRule *r = season_rules_row_of("kor_league", season);
    return r && r->season == season && r->split_text && !strcmp(r->split_text, "single table") && r->playoffs_text &&
           strstr(r->playoffs_text, "championship play-off of the top six") != NULL;
}

/* The K League of a title play-off season made here: stage count 5, no dates in order, no champion row. */
static int title_live(uint32_t obj)
{
    return readable(obj) && rd32(g_mem, obj) == VT_KOR_LEAGUE &&
           (int32_t)rd32(g_mem, obj + COMP_STAGE_COUNT) == KOR_TITLE_STAGES &&
           !(rd16(g_mem, obj + RULE_FLAGS) & (FLAG_IN_ORDER | FLAG_CHAMPION));
}

/* The K League of a stage season made here: the cheap tests first (every league result comes through the wrap). */
static int live(uint32_t obj)
{
    return readable(obj) && rd32(g_mem, obj) == VT_KOR_LEAGUE &&
           (int32_t)rd32(g_mem, obj + COMP_STAGE_COUNT) == KOR_STAGES && (rd16(g_mem, obj + RULE_FLAGS) & FLAG_IN_ORDER);
}

static const char *club_name(uint32_t club) { return readable(club) ? win_str(club + 4) : "?"; }

/* The stage array of at least `count` slots, all empty. */
static int stage_slots(uint32_t obj, int count)
{
    uint32_t arr = rd32(g_mem, obj + COMP_STAGES);
    if (!readable(arr) || (int32_t)rd32(g_mem, obj + COMP_STAGE_COUNT) < count) {
        arr = season_sizes_game_malloc(4u * (uint32_t)count);
        if (!arr) return 0;
        wr32(g_mem, obj + COMP_STAGES, arr);
    }
    for (int i = 0; i < count; i++) wr32(g_mem, arr + 4u * (uint32_t)i, 0);
    return 1;
}

/* set_up_rules of a title play-off season: one table with no champion row, then five ties. A season after a stage
 * season takes off the dates in order. The note: the table's `table title`. */
static void title_rules(uint32_t obj, int season, uint16_t flags)
{
    if (!stage_slots(obj, KOR_TITLE_STAGES)) return;
    wr32(g_mem, obj + COMP_STAGE_COUNT, KOR_TITLE_STAGES);
    wr32(g_mem, obj + COMP_STAGE_LAST, 0xffffffffu);
    wr16(g_mem, obj + RULE_FLAGS, (uint16_t)(flags & ~(FLAG_IN_ORDER | FLAG_CHAMPION)));
    season_shape_title(obj, season, 6);
    FinPlan p;
    fin_plan_kor_six(&p);
    season_finals_form(obj, season, &p);
    fprintf(stderr, "recomp: kor title: row %d (edition %d): one table and the championship play-off of six\n", season,
            (int16_t)rd16(g_mem, obj + COMP_YEAR));
}

/* 1 when a club of the league's table has played a match. */
static int played(uint32_t obj)
{
    uint32_t table = rd32(g_mem, obj + COMP_TABLE);
    int n = (int16_t)rd16(g_mem, obj + COMP_CLUBS);
    for (int i = 0; readable(table) && i < n && i < TABLE_MAX; i++)
        if ((int16_t)rd16(g_mem, table + (uint32_t)i * ROW_SIZE + ROW_PLAYED) > 0) return 1;
    return 0;
}

/* The form note of a stage season (play_off_forms.tsv), from season_po_stage_four for both orders of the stage winners
 * in the overall table (the end line of the rules report comes before the championship is drawn): A the first stage's
 * winner and B the other at home, each with its rank of the two, v the better (X1) or the lower (X2) of the others. */
static void stage_form(uint32_t obj, int season)
{
    char form[80] = "";
    int at = 0;
    for (int first = 0; first < 2; first++) {
        int order[6] = {0, 1, 2, 3, 4, 5}, tree[4];
        if (!season_po_stage_four(order, 6, first ? 3 : 1, first ? 1 : 3, tree)) return;
        at += snprintf(form + at, sizeof form - (size_t)at, "%sA%dvX%d.1a,B%dvX%d.1a,W1vW2.2f", first ? "|" : "",
                       tree[0] < tree[2] ? 1 : 2, tree[1] < tree[3] ? 1 : 2, tree[2] < tree[0] ? 1 : 2,
                       tree[3] < tree[1] ? 1 : 2);
    }
    season_shape_form(obj, season, form);
}

void season_kor_stages_rules(uint32_t obj)
{
    if (!readable(obj) || rd32(g_mem, obj) != VT_KOR_LEAGUE) return;
    /* set_up_rules in the middle of a season: a start whose K League season is under way (the September 2005 database)
     * plays the start season up to the game's date, and then the new_game pass of season_sizes.c (sizes_new_game) runs
     * the rules again. The stages made for this edition stay: a reset made the first stage table again from that day,
     * with fewer matches than it counts, so the season never ended (0.7.4 slice 19, run a-kor05: the K League stayed
     * in its 2005 edition). At a season change KorLeague::start_new_season 0x66bd60 frees the table (League::free_table
     * 0x687970 at 0x66bd7a) before set_up_rules (0x66bdae), so no row has a match there; it does not reset +0x30. */
    if ((int32_t)rd32(g_mem, obj + COMP_STAGE_LAST) >= 0 && played(obj)) return;
    int season = season_sizes_row_season(obj, "kor_league");
    uint16_t flags = rd16(g_mem, obj + RULE_FLAGS);
    if (on() && title_row(season)) {
        title_rules(obj, season, flags);
        return;
    }
    /* A season after a title play-off season (no champion row and no dates in order: only title_rules leaves a K
     * League so; the class keeps League::League's 3): the champion row again, and no stages. */
    if (!(flags & (FLAG_IN_ORDER | FLAG_CHAMPION))) {
        wr16(g_mem, obj + RULE_FLAGS, (uint16_t)(flags | FLAG_CHAMPION));
        wr32(g_mem, obj + COMP_STAGE_COUNT, 0);
        wr32(g_mem, obj + COMP_STAGE_LAST, 0xffffffffu);
        flags = rd16(g_mem, obj + RULE_FLAGS);
        fprintf(stderr, "recomp: kor title: row %d has no title play-off\n", season);
    }
    /* Off (a later load with the test switch, or no season game): a league that a stage season left takes its one
     * table back too. */
    if (!on() || !stage_row(season)) {
        if (flags & FLAG_IN_ORDER) {
            /* The season after a stage season: one table again, with its champion row. The stages of last season
             * stay in the heap (as season_playoffs.c drop_stage); the save reads none of them now. */
            wr16(g_mem, obj + RULE_FLAGS, (uint16_t)((flags & ~FLAG_IN_ORDER) | FLAG_CHAMPION));
            wr32(g_mem, obj + COMP_STAGE_COUNT, 0);
            wr32(g_mem, obj + COMP_STAGE_LAST, 0xffffffffu);
            fprintf(stderr, "recomp: kor stages: row %d is one table\n", season);
        }
        return;
    }
    uint32_t arr = rd32(g_mem, obj + COMP_STAGES);
    if (!readable(arr) || (int32_t)rd32(g_mem, obj + COMP_STAGE_COUNT) < KOR_STAGES) {
        arr = season_sizes_game_malloc(4u * KOR_STAGES);
        if (!arr) return;
        wr32(g_mem, obj + COMP_STAGES, arr);
    }
    for (int i = 0; i < KOR_STAGES; i++) wr32(g_mem, arr + 4u * (uint32_t)i, 0);
    wr32(g_mem, obj + COMP_STAGE_COUNT, KOR_STAGES);
    wr32(g_mem, obj + COMP_STAGE_LAST, 0xffffffffu);
    wr16(g_mem, obj + RULE_FLAGS, (uint16_t)((flags | FLAG_IN_ORDER) & ~FLAG_CHAMPION));
    season_shape_structure(obj, season, "stages");
    season_shape_title(obj, season, 4);
    stage_form(obj, season);
    fprintf(stderr, "recomp: kor stages: row %d (edition %d): two stages and a championship of 4\n", season,
            (int16_t)rd16(g_mem, obj + COMP_YEAR));
}

/* The rounds of a stage: n' - 1, n' the clubs rounded up to even. */
static int stage_rounds(uint32_t obj)
{
    int n = (int16_t)rd16(g_mem, obj + COMP_CLUBS);
    return n + (n & 1) - 1;
}

void o_00685d30(void);
RT_WRAP(00685d30, league_add_result)
{
    uint32_t self = cpu.ecx, match = rt_arg(0);
    if (readable(self) && rd32(g_mem, self) == 0x009673d8u) {   /* 0.7.4 slice 20: ArgSecond (0x406e5e), its halves */
        o_00685d30();
        if (!rt_unwinding) season_arg_halves_result(self, match);
        return;
    }
    if (!live(self) || !readable(match) || g_mem[match + MATCH_STAGE] != 0xff) {
        o_00685d30();
        if (!rt_unwinding) season_jap_vision_result(self, match);   /* 0.7.4 slice 22: the shoot-outs of Japan 2026 */
        if (!rt_unwinding) season_cup_groups_result(self, match);  /* 0.7.4 slice 24: the bonus point of a cup group */
        if (!rt_unwinding) season_den2_result(self, match);     /* 0.7.4 slice 15b: the Danish 2nd Divisions */
        return;
    }
    o_00685d30();
    if (rt_unwinding) return;
    Cpu saved = cpu;
    int half = (int16_t)rd16(g_mem, match + MATCH_DATE_INDEX) >= stage_rounds(self) ? 1 : 0;
    int last = (int32_t)rd32(g_mem, self + COMP_STAGE_LAST);
    /* Each stage table at the first result of its half (the first stage's at the latest then too). */
    for (int i = last + 1; i <= half && !rt_unwinding; i++) {
        int n = (int16_t)rd16(g_mem, self + COMP_CLUBS);
        if (!season_po_table_make(self, i, i ? SEASON_PO_NAME_SECOND : SEASON_PO_NAME_FIRST, n - 1)) {
            if (!rt_unwinding)
                fprintf(stderr, "recomp: kor stages: %d: stage table %d not made\n", (int16_t)rd16(g_mem, self + COMP_YEAR),
                        i + 1);
            break;
        }
        fprintf(stderr, "recomp: kor stages: %d: stage %d begins on day %d (%d clubs, %d matches each)\n",
                (int16_t)rd16(g_mem, self + COMP_YEAR), i + 1, (int16_t)rd16(g_mem, 0x00ae2c90u), n, n - 1);
    }
    if (!rt_unwinding) season_po_table_add(self, match, half);
    if (!rt_unwinding) cpu = saved;
}

/* The champion status and the title record of a club (the base handler's code 5). */
static void champion(uint32_t obj, uint32_t club)
{
    int at = season_po_row_of(obj, club);
    if (at >= 0) g_mem[rd32(g_mem, obj + COMP_TABLE) + (uint32_t)at * ROW_SIZE + ROW_STATUS] = ST_CHAMPION;
    uint32_t a[2] = {club, rd32(g_mem, obj + COMP_RECORD)};
    call_this(F_CHAMPIONS_RECORD, rd32(g_mem, STAFF_RECORDS), 2, a);
}

/* No championship: the overall table's top club is the champion, and the season closes. */
static void no_championship(uint32_t obj, const char *why)
{
    uint32_t top[TABLE_MAX];
    /* The format-row check sees the nearest form: no championship of 4. */
    season_shape_title(obj, season_sizes_row_season(obj, "kor_league"), 0);
    season_shape_form(obj, season_sizes_row_season(obj, "kor_league"), NULL);
    int n = season_po_order(obj, top, TABLE_MAX);
    wr32(g_mem, obj + COMP_STAGE_COUNT, (uint32_t)((int32_t)rd32(g_mem, obj + COMP_STAGE_LAST) + 1));
    if (rt_unwinding || !n) return;
    champion(obj, top[0]);
    fprintf(stderr, "recomp: kor stages: %d: no championship (%s); %.40s, top of the table, is the champion\n",
            (int16_t)rd16(g_mem, obj + COMP_YEAR), why, club_name(top[0]));
}

/* ---- The championship play-off of six (S03) ---- */

static int title_advance(uint32_t obj)
{
    FinPlan p;
    fin_plan_kor_six(&p);
    int last = (int32_t)rd32(g_mem, obj + COMP_STAGE_LAST), next = last + 1;
    if (next >= p.n) return 1;
    uint32_t club[TABLE_MAX];
    int n = season_po_order(obj, club, TABLE_MAX), win[FIN_TIES_MAX], lose[FIN_TIES_MAX];
    if (rt_unwinding) return 1;
    if (n < p.clubs) {
        no_championship(obj, "fewer clubs than the play-off");
        return 1;
    }
    if (next == 0) {
        int left = season_po_days_to_change(obj), need = season_finals_days(&p, 0);
        if (left <= need) {                     /* -1: no entry, no update day (as build_group) */
            no_championship(obj, "no days before the season change");
            return 1;
        }
        fprintf(stderr, "recomp: kor title: %d: the table is complete on day %d, %d days to the season change (%d "
                        "needed)\n", (int16_t)rd16(g_mem, obj + COMP_YEAR), (int16_t)rd16(g_mem, 0x00ae2c90u), left,
                need);
    }
    if (!season_finals_results(obj, &p, next, 0, club, n, win, lose)) {
        if (!rt_unwinding) no_championship(obj, "a tie has no result");
        return 1;
    }
    if (season_finals_build(obj, &p, next, 0, club, n, win, lose, SEASON_PO_NAME_CHAMPIONSHIP, "kor title") < 0 &&
        !rt_unwinding)
        no_championship(obj, "a tie was not made");
    return 1;
}

static int title_finalists(uint32_t obj, uint32_t *win, uint32_t *second)
{
    FinPlan p;
    *win = *second = 0;
    if (!title_live(obj)) return 0;
    fin_plan_kor_six(&p);
    return season_finals_final(obj, &p, 0, win, second);
}

int season_kor_stages_advance(uint32_t obj)
{
    if (season_jap_vision_advance(obj)) return 1;   /* 0.7.4 slice 22: J2's ties of 2026 (its advance_stage is empty) */
    if (title_live(obj)) return title_advance(obj);
    if (!live(obj)) return 0;
    int last = (int32_t)rd32(g_mem, obj + COMP_STAGE_LAST), year = (int16_t)rd16(g_mem, obj + COMP_YEAR);
    if (last >= CHAMPIONSHIP) return 1;
    if (last != 1) {
        no_championship(obj, "a stage table is missing");
        return 1;
    }
    int left = season_po_days_to_change(obj);
    if (left <= SEASON_PO_KNOCKOUT_DAYS) {         /* -1: no entry, no update day (as build_group) */
        no_championship(obj, "no days before the season change");
        return 1;
    }
    uint32_t order[TABLE_MAX], s1[TABLE_MAX], s2[TABLE_MAX];
    int n = season_po_order(obj, order, TABLE_MAX);
    int n1 = season_po_order(season_po_stage_at(obj, 0), s1, TABLE_MAX);
    int n2 = season_po_order(season_po_stage_at(obj, 1), s2, TABLE_MAX);
    if (rt_unwinding) return 1;
    int ids[TABLE_MAX], w1 = -1, w2 = -1, tree[4];
    for (int i = 0; i < n; i++) {
        ids[i] = i;
        if (n1 && order[i] == s1[0]) w1 = i;
        if (n2 && order[i] == s2[0]) w2 = i;
    }
    if (w1 < 0 || w2 < 0 || !season_po_stage_four(ids, n, w1, w2, tree)) {
        no_championship(obj, "no stage winners in the table");
        return 1;
    }
    uint32_t club[4] = {order[tree[0]], order[tree[1]], order[tree[2]], order[tree[3]]};
    if (!season_po_knockout_make(obj, CHAMPIONSHIP, club, 4, 1, 2, SEASON_PO_NAME_CHAMPIONSHIP)) {
        if (!rt_unwinding) no_championship(obj, "the knockout was not made");
        return 1;
    }
    fprintf(stderr, "recomp: kor stages: %d: stage winners %.40s and %.40s; championship drawn on day %d: %.40s v %.40s, "
                    "%.40s v %.40s (%d days to the season change)\n", year, club_name(s1[0]), club_name(s2[0]),
            (int16_t)rd16(g_mem, 0x00ae2c90u), club_name(club[0]), club_name(club[1]), club_name(club[2]),
            club_name(club[3]), left);
    return 1;
}

int season_kor_stages_result(uint32_t obj, int stage, int code, uint32_t club)
{
    if (stage < 0 || stage == 0xff) return 0;
    if (season_jap_vision_status(obj, stage, code, club)) return 1;     /* 0.7.4 slice 22 */
    if (title_live(obj)) {
        /* Only the final gives a title; the ties before it move nothing. */
        if (stage == KOR_TITLE_STAGES - 1 && code == 1 && readable(club)) {
            champion(obj, club);
            if (!rt_unwinding)
                fprintf(stderr, "recomp: kor title: %d: %.40s win the championship play-off\n",
                        (int16_t)rd16(g_mem, obj + COMP_YEAR), club_name(club));
        } else if (stage == KOR_TITLE_STAGES - 1 && code == 2 && readable(club)) {
            uint32_t a[5] = {club, rd32(g_mem, obj + COMP_RECORD), 0, 0x96, 0x50};
            call_this(F_FINALIST_RECORD, rd32(g_mem, STAFF_RECORDS), 5, a);
        }
        return 1;
    }
    if (!live(obj)) return 0;
    if (stage == CHAMPIONSHIP && code == 1 && readable(club)) {
        champion(obj, club);
        if (!rt_unwinding)
            fprintf(stderr, "recomp: kor stages: %d: %.40s win the championship\n", (int16_t)rd16(g_mem, obj + COMP_YEAR),
                    club_name(club));
    } else if (stage == CHAMPIONSHIP && code == 2 && readable(club)) {
        uint32_t a[5] = {club, rd32(g_mem, obj + COMP_RECORD), 0, 0x96, 0x50};
        call_this(F_FINALIST_RECORD, rd32(g_mem, STAFF_RECORDS), 5, a);
    }
    return 1;
}

static int finalists(uint32_t obj, uint32_t *win, uint32_t *second)
{
    *win = *second = 0;
    if (title_live(obj)) return title_finalists(obj, win, second);
    return live(obj) && season_po_knockout_winners(season_po_stage_at(obj, CHAMPIONSHIP), win, second);
}

int season_kor_stages_honours(uint32_t obj, uint32_t *saved, int max)
{
    uint32_t win, second;
    int vision = season_jap_vision_rows(obj, saved, max);       /* 0.7.4 slice 22: J2's final of 2026 */
    if (vision) return vision;
    if (!finalists(obj, &win, &second)) return 0;
    return season_po_rows_swap(obj, win, second, saved, max);
}

void season_kor_stages_final_places(uint32_t obj)
{
    uint32_t win, second;
    season_jap_vision_places(obj);                              /* 0.7.4 slice 22: the ties of Japan 2026 */
    if (finalists(obj, &win, &second)) season_po_final_places(obj, win, second);
}
