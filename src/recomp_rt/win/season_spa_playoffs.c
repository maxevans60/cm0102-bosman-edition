/* Spain: the promotion play-offs of the third tier (0.7.4 slice 11, items P19, P20 and P21; season_spa_playoffs.h).
 *
 * Real life. Rows spa-28 to spa-212 of the rules table (docs/research/rules-0.6.0/spa.tsv) and their sources:
 * - P19, 2004/05 to 2007/08: the top 4 of each of the four Segunda B groups make four brackets of four, one club of
 *   each group; 1st v 4th and 2nd v 3rd over two legs, then the two winners over two legs; the four winners go up
 *   (en.wikipedia "2006 Segunda División B play-offs": "the 1st placed team in each group playing the 4th placed team,
 *   and the 2nd placed playing 3rd"; away goals and penalties decide level ties there).
 * - P20, 2008/09 to 2019/20: the four group winners play two ties of two legs; the two winners go up and meet in a
 *   two-legged final for the title. The 2nd to 4th play a route of three rounds of two legs: round 1 the runners-up v
 *   the 4th of another group and the 3rd v the 3rd; round 2 the six winners and the two losers of the group winners'
 *   ties; round 3 the four winners; its two winners go up (en.wikipedia "2015 Segunda División B play-offs": 2nd v 4th
 *   of groups 1-3, 2-4, 3-1 and 4-2, 3rd v 3rd 1-3 and 2-4; away goals and extra time in the results).
 * - P21, 2021/22 on (Primera División RFEF, Primera Federación): two groups of 20; each winner goes up; the 2nd to 5th
 *   of each group play cross-group semi-finals and finals for two more places. 2021/22: one match each at neutral
 *   grounds, and a one-match final of the group winners for the title. 2022/23 to 2024/25: two legs, and a two-legged
 *   title final. From 2025/26: two legs, the first at the lower place, and no title final (RFEF Bases de Primera
 *   Federación 2025/26 and 2026/27, the rows' sources). Every season: level after extra time to the better league place,
 *   penalties between two clubs of the same place (es.wikipedia "Anexo:Promoción de ascenso a Segunda División de España
 *   2022" to "2026", section Sistema de competición).
 * A reserve side whose first team plays the division above takes no part (spa-28: "Reserve teams go up only if their
 * first team is in Primera"; spa-164: "Reserve teams must stay one division below their first team"): the next place
 * plays (season_esp_barred, open items 121 and 122).
 *
 * The original (SpaSecondB, vtable 0x96fc84). advance_stage 0x857150 moves +0x30 on; at 3 it calls
 * create_promotion_playoff_groups 0x857570 (four League_Stage groups of four in slots 3 to 6, six rounds from 21 May,
 * create_schedule 0x856260 at 0x856948..; +0x30 ends at 6 at 0x8577bf) and create_relegation_playoff 0x857860 (the four
 * 16th-placed clubs, a Cup_Stage in slot 7, drawn 15 May, +0x30 7 at 0x8579e8); at 8 create_relegation_playoff_final
 * 0x857a00 (slot 8). update_for_date 0x858160 calls advance_stage when +0x30 is 7 and slot 7 is complete. The result
 * handler +0x44 0x857b70 (club, code, stage, ...) ret 0x18: for stage 3 to 6 and code 0 it finds the club's group by its
 * group key +0x60 (B1 0x9cf62c the object, B2 to B4 0x9cf630..0x9cf638 slots 0 to 2), gives its row status 0 and a
 * promotion record (0x857c53..0x857c73, Staff_Records 0x869480); any other code gives the row 0xfe (0x857dd0). The
 * relegation play-off's stages 7 and 8 are its own (0x857c81, 0x857d3d). The promotion chain SpaFirst 0x850700 moves
 * the rows of status 0 of the object and slots 0 to 2 up.
 *
 * How. A season of a form here (season games, season_playoffs_on):
 * - P19 and P20: the wrap of 0x857570 builds Cup_Stages in slots 3 to 6 in place of the four groups, and sets +0x30 6
 *   as the original; advance_stage then calls 0x857860 as before, so the relegation play-off keeps its slots and
 *   dates. P19: one bracket of four in each slot (a knockout of two rounds, tree mode 1 of Cup_Stage::map_fixture_tree
 *   0x5241e0: entrant 2i at home first to 2i + 1, the winner of tie t to tie t / 2). P20: slot 3 is the first round
 *   (the two ties of the group winners and the six ties of the route, one round); slot 4 the route's second round,
 *   slot 5 the title final, slot 6 the route's third round. Slots 4 to 6 are made the same day as slot 3 (the save
 *   walks every slot to +0x30, 0x689908..0x6899f1, and the relegation play-off must be built in slot 7 that day: its
 *   dates are fixed), but their first round is not set up (Cup::set_up_round 0x51c800, which draws the round,
 *   0x51c862..0x51c86c): they hold the clubs of slot 3 in the meantime, and their draw is WAITING days on, so that the
 *   Cup does not draw them itself (Cup_Stage's update, 0x51fb7b..0x51fbbb). The daily step (the wrap of 0x858160,
 *   before League::update_for_date 0x6847c0, which runs the stages' own updates, 0x6848ee..0x6848f8) writes its clubs
 *   once the round before is complete, dates its draw tomorrow and its first match in 3 days, and sets it up. A save
 *   in between keeps the stages; the step reads the round's built flag (tie +0x34) again after a load.
 * - P21 (the form with two groups of season_divisions.c, +0x2c 1 there): the stage count becomes 1 + the play-off's
 *   stages (season_spa_po_stage_count); when the two group tables are complete League::update_for_date 0x6847c0 calls
 *   advance_stage (0x6849d1..0x6849e0), and its wrap builds the four semi-finals in slot 1, the two finals in slot 2
 *   (clubs later, as above, each final's lower place at home first, or the better place first in one match) and the title final in slot 3. The places: 1 up,
 *   4 play-off places (season_spa_po_group_places). A tie level after extra time goes to the higher place: two legs
 *   season_spa_po_tie_result (from the wrap of 0x51f2f0 in season_uefa.c), one match the fixture's flags
 *   (season_spa_po_fixture); the same place: penalties (the wrap of 0x521d60, season_spa_po_fixture).
 * - A plan's stages are all made before any is set up; if one cannot be made, the others are deleted again.
 * - S14 (the five groups of season_spa_groups.c, the fifth in slot 3): advance_stage's wrap builds the two rounds in slots
 *   4 and 5 when the five tables are complete, in place of the original's stages.
 * - Results: every result of these stages that reaches 0x857b70 is kept from the original (its codes are those of a
 *   group). The daily step reads the stages instead: a stage's entries +0xa7 hold 6 bytes a club, +5 1 for the winner
 *   of its last round (a single round: each tie's winner, rows 2k and 2k + 1). A club that goes up gets the original's
 *   promotion (0x857b70 with stage 3 and code 0: status 0 and the record), once (its row status is 0 after); a club
 *   that is out gets 0xfe, as the original's groups give.
 * - No time: when the play-off cannot end before the season change (season_po_days_to_change), the original's groups
 *   play (P19, P20), or each group's winner and next club go up (P21, the nearest form of 0.6.2).
 * - The shape notes (season_shape.h), when the play-off is built: ladder:16 (P19, P20), title:4 (P20), ladder:8 and
 *   title:2 (P21 with a title final), and form: (season_spa_po_text, P20 and P21).
 * - The title finals (P20, P21 to 2024/25): the winner is the champion and the finalist the runner-up of the honours
 *   (season_spa_po_honours, around League::record_season_honours 0x684640, which reads the club of table rows 0 to 2,
 *   0x68464b..0x684663).
 *
 * The base game and RECOMP_SPA_PLAYOFFS=off (tests): nothing here acts. */
#include "win.h"
#include "season.h"
#include "season_change.h"
#include "season_divisions.h"
#include "season_esp_second.h"
#include "season_playoffs.h"
#include "season_po_shapes.h"
#include "season_rules.h"
#include "season_shape.h"
#include "season_sizes.h"
#include "season_spa_groups.h"
#include "season_spa_playoffs.h"
#include "season_spa_po_plan.h"
#include "season_subgroups.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define FILE_B "spa_second_b"
#define KEY_THIRD 0x009cf7b8u           /* the third tier's record id (SpaSecondB) */
#define KEY_SECOND 0x009cf628u          /* the Segunda (SpaSecondB::set_up_rules writes it to +0x1c, 0x856f46) */
#define COMPS 0x00ae23d0u               /* the club_comp table, 0x6b bytes a record */
#define COMP_SIZE 0x6bu
#define COMP_OBJECTS 0x00adadfcu
#define COMP_SLOTS 0x00adadf8u

#define F_NEW 0x00944cf1u               /* operator new, cdecl (size) */
#define F_CUP_STAGE 0x00522e00u         /* Cup_Stage::Cup_Stage, thiscall, 15 arguments */
#define F_SET_UP_ROUND 0x0051c800u      /* Cup::set_up_round, thiscall (round) */
#define F_RESULT 0x00857b70u            /* SpaSecondB +0x44 */
#define F_PROMOTED 0x00869480u          /* the promotion record and news, thiscall (club, record, code), ret 0xc */
#define STAFF_RECORDS 0x00dd7f00u
#define F_RANDOM 0x0090cfc0u            /* utils_random, cdecl (range): 0 to range - 1 */

#define OBJ_RECORD 4u
#define OBJ_STAGES 0xcu
#define OBJ_STAGE_COUNT 0x2cu
#define OBJ_STAGE_NOW 0x30u
#define OBJ_CLUBS 0x3eu
#define OBJ_YEAR 0x40u
#define OBJ_TABLE 0xb1u
#define STAGE_TYPE 0x43u                /* 1 Cup_Stage, 2 League_Stage (the League save, 0x68992f..0x6899b5) */
#define CUP_ROUND_COUNT 0x3cu
#define CUP_ROUNDS 0xa3u
#define CUP_ENTRIES 0xa7u               /* 6 bytes a club: +0 the club, +4 the seed, +5 the result */
#define CUP_TIES 0xadu                  /* one block of ties a round, 0x35 bytes a tie */
#define CUP_COMPLETE 0xb1u
#define TIE_BUILT 0x34u
#define ROW_SIZE 0x3bu
#define ROW_STATUS 0x37u
#define ROW_PLAYED 0x11u                /* s8 (0x682b0f) */
#define ROW_FOR 0x15u                   /* s16 goals for, +0x17 against, +0x19 points (0x683210) */
#define UP 0xbeu
#define UP_PLAYOFF 0xbfu
#define ROUND_SIZE 0x68u
#define ST_UP 0
#define ST_OUT 0xfe
#define ST_DOWN 3                       /* relegated: group_refill sends the club out of the tier */
#define FLAG_HIGHER 0x0800u           /* +0x11 of a round: extra time, then the higher place (season_ladder.c) */

#define NAME_PLAYOFF 0xa0               /* SEASON_PO_NAME_PLAYOFF */
#define CODE_SF 130
#define CODE_FINAL 150
#define WAITING 150                     /* days to the first draw of a stage whose clubs come later (fill sets it) */


static int readable(uint32_t p) { return p >= 0x10000u && p < 0xfff00000u; }

static int on(void)
{
    static int off = -1;
    if (off < 0) off = getenv("RECOMP_SPA_PLAYOFFS") && !strcmp(getenv("RECOMP_SPA_PLAYOFFS"), "off");
    return !off && season_playoffs_on() && season_rules_count();
}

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

static uint32_t object_of(uint32_t key)
{
    int32_t id = (int32_t)rd32(g_mem, key), slots = (int32_t)rd32(g_mem, COMP_SLOTS);
    uint32_t table = rd32(g_mem, COMP_OBJECTS);
    if (id < 0 || id >= slots || !readable(table)) return 0;
    uint32_t o = rd32(g_mem, table + 4u * (uint32_t)id);
    return readable(o) ? o : 0;
}

static uint32_t record_of(uint32_t key)
{
    int32_t id = (int32_t)rd32(g_mem, key);
    uint32_t comps = rd32(g_mem, COMPS);
    return id < 0 || !readable(comps) ? 0 : comps + (uint32_t)id * COMP_SIZE;
}

/* 1 when obj is the third tier's object. */
static int third(uint32_t obj)
{
    return readable(obj) && readable(rd32(g_mem, obj + OBJ_RECORD)) &&
           (int32_t)rd32(g_mem, rd32(g_mem, obj + OBJ_RECORD)) == (int32_t)rd32(g_mem, KEY_THIRD);
}

/* The form of a rules row. */
static SpaPoForm form_of_row(const SeasonRule *r)
{
    SpaPoForm f = season_spa_po_form(r ? r->playoffs_text : NULL);
    if (f.form == FORM_S14 &&
        !(season_subgroups_find(FILE_B, r->season) && season_subgroups_on() && season_divisions_on()))
        f = season_spa_po_form(NULL);
    return f;
}

/* The form of the season that the third tier plays now. */
static SpaPoForm form_now(uint32_t obj)
{
    SpaPoForm none = season_spa_po_form(NULL);
    if (!on() || !third(obj)) return none;
    SpaPoForm f = form_of_row(season_rules_row_of(FILE_B, season_playoffs_season_now(obj, FILE_B)));
    /* S14 only when the groups play the subgroups of this build (a save of an earlier build in 2020/21 plays the
     * class's groups and play-offs to its end). */
    return f.form == FORM_S14 && !(season_subgroups_live(obj) && season_spa_groups_stage(obj)) ? none : f;
}

int season_spa_po_s14(int season)
{
    return on() && form_of_row(season_rules_row_of(FILE_B, season)).form == FORM_S14;
}

int season_spa_po_group_places(int season, int *up, int *playoff)
{
    if (!on()) return 0;
    SpaPoForm f = form_of_row(season_rules_row_of(FILE_B, season));
    if (f.form != FORM_P21) return 0;
    *up = 1;
    *playoff = 4;
    return 1;
}


int season_spa_po_stage_count(uint32_t obj, int season)
{
    if (!on() || !third(obj)) return 1;
    SpaPoForm f = form_of_row(season_rules_row_of(FILE_B, season));
    return f.form == FORM_P21 ? 1 + season_spa_po_stages(&f) : 1;
}


/* ---- The stage slots ---- */

static uint32_t slot(uint32_t obj, int i)
{
    uint32_t stages = rd32(g_mem, obj + OBJ_STAGES);
    if (!readable(stages) || i < 0 || i > (int32_t)rd32(g_mem, obj + OBJ_STAGE_NOW)) return 0;
    uint32_t s = rd32(g_mem, stages + 4u * (uint32_t)i);
    return readable(s) ? s : 0;
}

/* Slot i of the stage array whatever +0x30 holds (a group stage just made by the class's builder), or 0. */
static uint32_t slot_any(uint32_t obj, int i)
{
    uint32_t stages = rd32(g_mem, obj + OBJ_STAGES);
    if (!readable(stages) || i < 0 || i >= 9 || (rt_is_block(stages) && 4u * (uint32_t)i >= rt_block_size(stages)))
        return 0;
    uint32_t s = rd32(g_mem, stages + 4u * (uint32_t)i);
    return readable(s) ? s : 0;
}

static int is_cup(uint32_t stage) { return readable(stage) && g_mem[stage + STAGE_TYPE] == 1; }

int season_spa_po_is_group(uint32_t stage) { return readable(stage) && g_mem[stage + STAGE_TYPE] == 2; }

void season_spa_po_hide(uint32_t obj, uint32_t saved[2])
{
    saved[0] = saved[1] = 0;
    if (!obj) obj = object_of(KEY_THIRD);
    uint32_t stages = readable(obj) ? rd32(g_mem, obj + OBJ_STAGES) : 0;
    if (!readable(stages) || !third(obj)) return;
    int count = (int32_t)rd32(g_mem, obj + OBJ_STAGE_COUNT);
    for (int i = 1; i <= 2 && i < count; i++) {
        uint32_t s = rd32(g_mem, stages + 4u * (uint32_t)i);
        if (is_cup(s)) {
            saved[i - 1] = s;
            wr32(g_mem, stages + 4u * (uint32_t)i, 0);
        }
    }
}

void season_spa_po_show(uint32_t obj, const uint32_t saved[2])
{
    if (!obj) obj = object_of(KEY_THIRD);
    uint32_t stages = readable(obj) ? rd32(g_mem, obj + OBJ_STAGES) : 0;
    for (int i = 1; i <= 2 && readable(stages); i++)
        if (saved[i - 1]) wr32(g_mem, stages + 4u * (uint32_t)i, saved[i - 1]);
}

/* The group tables of the season: the object, then slots 0 to 2 (the original's form), 0 to 3 (the five groups of S14)
 * or slot 0 (two groups). */
static int groups(uint32_t obj, const SpaPoForm *f, uint32_t *g)
{
    int n = f->form == FORM_P21 ? 2 : f->form == FORM_S14 ? SPA_GROUPS : 4;
    g[0] = obj;
    uint32_t stages = rd32(g_mem, obj + OBJ_STAGES);
    for (int i = 1; i < n; i++) {
        g[i] = readable(stages) ? rd32(g_mem, stages + 4u * (uint32_t)(i - 1)) : 0;
        if (!season_spa_po_is_group(g[i])) return 0;
    }
    return n;
}

/* The clubs of a group from place 1 on that no reserve rule bars from the division above, in place order (the table is
 * sorted first, season_po_order). Returns the count found, at most want. */
static int places(uint32_t group, uint32_t *out, int want)
{
    uint32_t club[64];
    int n = season_po_order(group, club, 64), k = 0;
    uint32_t above = record_of(KEY_SECOND);
    for (int i = 0; i < n && k < want && !rt_unwinding; i++) {
        if (above && season_esp_barred(club[i], above, NULL)) {
            fprintf(stderr, "recomp: spa playoffs: %.40s (place %d) is a reserve side of a club above, the next place "
                            "plays\n", win_str(club[i] + 4), i + 1);
            continue;
        }
        out[k++] = club[i];
    }
    return k;
}

/* The table place (1 the top) of a club in its group, 99 when not found; *group (or NULL) the group from 0, -1. */
static int place_in(uint32_t obj, const SpaPoForm *f, uint32_t club, int *group)
{
    if (group) *group = -1;
    uint32_t g[SPA_GROUPS];
    int n = groups(obj, f, g);
    for (int i = 0; i < n; i++) {
        uint32_t t = rd32(g_mem, g[i] + OBJ_TABLE);
        int rows = (int16_t)rd16(g_mem, g[i] + OBJ_CLUBS);
        for (int r = 0; readable(t) && r < rows && r < 64; r++)
            if (rd32(g_mem, t + (uint32_t)r * ROW_SIZE) == club) {
                if (group) *group = i;
                return r + 1;
            }
    }
    return 99;
}

static int place_of(uint32_t obj, const SpaPoForm *f, uint32_t club) { return place_in(obj, f, club, NULL); }

static void order_tie(uint32_t obj, const SpaPoForm *f, uint32_t a, uint32_t b, uint32_t *out);

/* n clubs (4 or 8) in ties of the better place v the worse, no two of one group where it can be helped (P20, rounds 2
 * and 3: es.wikipedia "Anexo:Promoción de ascenso a Segunda División de España" 2010, 2016, 2019 and 2020). */
static void pair_by_place(uint32_t obj, const SpaPoForm *f, const uint32_t *club, int n, uint32_t *out)
{
    int place[8], group[8], order[8];
    for (int i = 0; i < n; i++) place[i] = place_in(obj, f, club[i], &group[i]);
    season_spa_po_pair(n, place, group, order);
    for (int i = 0; i < n; i += 2) order_tie(obj, f, club[order[i]], club[order[i + 1]], out + i);
}

/* Notes the form for the format-row check. */
static void note_form(uint32_t obj, int season, const SpaPoForm *f)
{
    char text[32];
    if (*season_spa_po_text(f, text, sizeof text)) season_shape_form(obj, season, text);
}

/* A tie's two sides in tree order (season_spa_po_first): two legs the lower place first (at home in the first leg), one
 * match the better place first (the designated home club). */
static void order_tie(uint32_t obj, const SpaPoForm *f, uint32_t a, uint32_t b, uint32_t *out)
{
    int first = season_spa_po_first(f->legs, place_of(obj, f, a), place_of(obj, f, b));
    out[0] = first ? a : b;
    out[1] = first ? b : a;
}

/* ---- The stages ---- */

typedef struct {
    int index, n, rounds, legs, neutral, level, first, gap, setup;
    uint32_t club[16];
    uint32_t stage;                     /* made */
    int last;                           /* the day of its last match */
} Plan;

/* Makes plan p's Cup_Stage of p->n clubs (tree order) and p->rounds rounds at slot p->index, its first draw on day
 * p->first after today, each later round drawn the day after the last match before it and played 2 days after its
 * draw; a second leg p->gap days after the first. Its first round is not set up yet (commit). Returns the stage. */
static uint32_t make_stage(uint32_t obj, Plan *p)
{
    uint32_t year = (uint32_t)(int16_t)rd16(g_mem, obj + OBJ_YEAR);
    uint32_t table = season_sizes_game_malloc(ROUND_SIZE * (uint32_t)p->rounds);
    if (!table) return 0;
    memset(g_mem + table, 0, ROUND_SIZE * (size_t)p->rounds);
    int draw = p->first, legs = p->legs;
    for (int r = 0; r < p->rounds; r++) {
        uint32_t t = table + ROUND_SIZE * (uint32_t)r;
        int final = r == p->rounds - 1, teams = p->n >> r;
        wr16(g_mem, t + 7, (uint16_t)(final ? CODE_FINAL : CODE_SF));
        wr16(g_mem, t + 9, (uint16_t)r);
        wr16(g_mem, t + 0xb, 0);                    /* no home rule: the tree order (0x51e8b2) */
        /* The fixed bracket (0x200). One match: extra time and penalties on the day (3). Two legs, in the second leg
         * (+0xf, OR'd in after the first leg, 0x51a6b3): 3 extra time and penalties (away goals count), with 0x4 no away
         * goals; LEVEL_ET_HIGHER 0x2 | 0x4 extra time only, and +0x11 0x800 marks the round for
         * season_spa_po_tie_result (the flags of season_ladder_round_flags, season_ladder.h). */
        unsigned decide = p->level == LEVEL_ET_HIGHER ? 6u : p->level == LEVEL_NO_AWAY ? 7u : 3u;
        /* One match of the rule extra time, then the higher place (S14): 0x800 | 0x2, the higher place at home (the
         * tree's first entrant, the lower seed: Cup::create_tie_fixtures gives the fixture only 0x800, 0x51cd91..
         * 0x51cdce, and season_spa_po_fixture adds the extra time back). */
        unsigned one = p->level == LEVEL_ET_HIGHER ? 0x802u : 3u;
        wr16(g_mem, t + 0xd, (uint16_t)(0x200u | (legs == 2 ? 0u : one)));
        wr16(g_mem, t + 0xf, (uint16_t)(legs == 2 ? decide : 0u));
        wr16(g_mem, t + 0x11, (uint16_t)(legs == 2 && p->level == LEVEL_ET_HIGHER ? FLAG_HIGHER : 0u));
        g_mem[t + 0x17] = 6;
        wr16(g_mem, t + 0x18, (uint16_t)teams);
        wr16(g_mem, t + 0x1a, (uint16_t)(teams / 2));
        wr16(g_mem, t + 0x1c, (uint16_t)(r == 0 ? p->n : 0));
        wr16(g_mem, t + 0x1e, 0);
        g_mem[t + 0x21] = (uint8_t)(legs == 2 ? 2 : 1);
        g_mem[t + 0x22] = (uint8_t)(legs == 2 ? p->gap : 0);
        /* A neutral ground only for a round of one tie: the neutral venue is the nation's stadium (Stadium::
         * set_fixture_venue 0x85c260, flag 4, with no check that it is free), so several ties of one day there were
         * spread over the next days by resolve_same_day_clash 0x5ae380 and could run past the season change (as F550).
         * A round of several ties is at the ground of the tree's first entrant. */
        int play = draw + 2, one_neutral = p->neutral && legs == 1, at_neutral = one_neutral && teams == 2;
        season_playoffs_round_dates(table, r, draw, play, one_neutral ? 2 : 1, at_neutral ? 4 : 0, year);
        if (rt_unwinding) return 0;
        p->last = play + (legs == 2 ? p->gap : 0);
        draw = p->last + 1;
    }
    uint32_t list = season_sizes_game_malloc(4u * (uint32_t)p->n), seeds = season_sizes_game_malloc((uint32_t)p->n);
    uint32_t sz[1] = {0xb2};
    uint32_t stage = list && seeds && !rt_unwinding ? call_cdecl(F_NEW, 1, sz) : 0;
    if (!rt_unwinding && readable(stage)) {
        for (int i = 0; i < p->n; i++) {
            wr32(g_mem, list + 4u * (uint32_t)i, p->club[i]);
            g_mem[seeds + (uint32_t)i] = (uint8_t)(i + 1);
        }
        /* As season_po_shapes.c season_po_knockout_make: tree mode 1, the play-off flags 0x14. */
        uint32_t a[15] = {obj, (uint32_t)p->n, list, (uint32_t)p->rounds, rd32(g_mem, obj + OBJ_RECORD), table, year,
                          (uint32_t)p->index, 1, NAME_PLAYOFF, 0x14, 1, 0, 0, seeds};
        call_this(F_CUP_STAGE, stage, 15, a);
    }
    season_sizes_game_free(list);
    season_sizes_game_free(seeds);
    season_sizes_game_free(table);
    if (rt_unwinding || !readable(stage)) return 0;
    wr32(g_mem, rd32(g_mem, obj + OBJ_STAGES) + 4u * (uint32_t)p->index, stage);
    p->stage = stage;
    return stage;
}

/* Makes every stage of a plan, then sets up the first round of those with setup (Cup::set_up_round 0x51c800, which
 * draws it, 0x51c862..0x51c86c, and makes its fixtures). If one cannot be made, the ones made are deleted again (their
 * scalar deleting destructor, vtable +0, as start_new_season 0x856fe0) before any fixture exists, and their slots are
 * cleared. Returns 1 when all were made. */
static int commit(uint32_t obj, Plan *plan, int n)
{
    int made = 0;
    for (; made < n && !rt_unwinding; made++)
        if (!make_stage(obj, &plan[made])) break;
    if (rt_unwinding) return 0;
    if (made < n) {
        uint32_t stages = rd32(g_mem, obj + OBJ_STAGES);
        for (int i = 0; i < made && !rt_unwinding; i++) {
            uint32_t a[1] = {1};
            call_this(rd32(g_mem, rd32(g_mem, plan[i].stage)), plan[i].stage, 1, a);
            if (readable(stages)) wr32(g_mem, stages + 4u * (uint32_t)plan[i].index, 0);
        }
        fprintf(stderr, "recomp: spa playoffs: %d: a stage could not be made\n", (int16_t)rd16(g_mem, obj + OBJ_YEAR));
        return 0;
    }
    for (int i = 0; i < n && !rt_unwinding; i++)
        if (plan[i].setup) {
            uint32_t r0[1] = {0};
            call_this(F_SET_UP_ROUND, plan[i].stage, 1, r0);
        }
    return !rt_unwinding;
}

/* 1 when round 0 of a Cup_Stage is set up (tie 0 built, 0x51c862). */
static int set_up(uint32_t stage)
{
    uint32_t ties = rd32(g_mem, stage + CUP_TIES), t0 = readable(ties) ? rd32(g_mem, ties) : 0;
    return readable(t0) && g_mem[t0 + TIE_BUILT];
}

static int complete(uint32_t stage) { return is_cup(stage) && g_mem[stage + CUP_COMPLETE]; }

/* The winner and loser of tie k of the last round of a complete stage (entries 2k and 2k + 1 for a stage of one round;
 * for a bracket of two rounds k 0 gives the winner and the finalist). */
static void tie_result(uint32_t stage, int k, int rounds, uint32_t *win, uint32_t *lose)
{
    *win = *lose = 0;
    uint32_t e = rd32(g_mem, stage + CUP_ENTRIES);
    int n = (int16_t)rd16(g_mem, stage + OBJ_CLUBS);
    if (!readable(e)) return;
    if (rounds == 1) {
        for (int i = 2 * k; i < 2 * k + 2 && i < n; i++) {
            uint32_t c = rd32(g_mem, e + 6u * (uint32_t)i);
            if (g_mem[e + 6u * (uint32_t)i + 5] == 1) *win = c;
            else *lose = c;
        }
        return;
    }
    for (int i = 0; i < n && i < 64; i++) {
        uint8_t res = g_mem[e + 6u * (uint32_t)i + 5];
        if (res == 1) *win = rd32(g_mem, e + 6u * (uint32_t)i);
        if (res == 2) *lose = rd32(g_mem, e + 6u * (uint32_t)i);
    }
}

/* Writes the clubs of a stage whose first round is not set up yet, and sets it up. A stage whose draw came first keeps
 * the clubs it was made with, with a log line that the test runs look for. */
static void fill(uint32_t obj, uint32_t stage, const uint32_t *club, int n, int neutral, const char *what)
{
    uint32_t e = rd32(g_mem, stage + CUP_ENTRIES);
    int year = (int16_t)rd16(g_mem, obj + OBJ_YEAR), same = readable(e);
    for (int i = 0; same && i < n; i++) same = rd32(g_mem, e + 6u * (uint32_t)i) == club[i];
    if (set_up(stage)) {
        if (!same)
            fprintf(stderr, "recomp: spa playoffs: %d: FAULT: %s was drawn before its clubs were known\n", year, what);
        return;
    }
    for (int i = 0; i < n; i++)
        if (!readable(club[i]) || !readable(e)) {
            fprintf(stderr, "recomp: spa playoffs: %d: FAULT: %s: club %d of the round before not known\n", year, what,
                    i + 1);
            return;
        }
    for (int i = 0; i < n; i++) wr32(g_mem, e + 6u * (uint32_t)i, club[i]);
    /* Its draw tomorrow and its first match in 3 days (the stage was made with a draw WAITING days on, so that the Cup
     * does not draw it itself, 0x51fb7b..0x51fbbb, before the round before it ends: a round of one match can end days
     * after its date). */
    uint32_t rounds = rd32(g_mem, stage + CUP_ROUNDS);
    int one_neutral = neutral && g_mem[rounds + 0x21] == 1;
    season_playoffs_round_dates(rounds, 0, 1, 3, one_neutral ? 2 : 1, one_neutral && n == 2 ? 4 : 0,   /* make_stage */
                                (uint32_t)(int16_t)rd16(g_mem, obj + OBJ_YEAR));
    if (rt_unwinding) return;
    uint32_t r0[1] = {0};
    call_this(F_SET_UP_ROUND, stage, 1, r0);
    if (rt_unwinding) return;
    fprintf(stderr, "recomp: spa playoffs: %d: %s drawn\n", year, what);
}

/* ---- Statuses ---- */

static uint32_t row_of(uint32_t group, uint32_t club)
{
    uint32_t t = rd32(g_mem, group + OBJ_TABLE);
    int n = (int16_t)rd16(g_mem, group + OBJ_CLUBS);
    for (int i = 0; readable(t) && i < n && i < 64; i++)
        if (rd32(g_mem, t + (uint32_t)i * ROW_SIZE) == club) return t + (uint32_t)i * ROW_SIZE;
    return 0;
}

static int promoting;                   /* promote's own call of 0x857b70 */

static uint32_t club_row(uint32_t obj, const SpaPoForm *f, uint32_t club)
{
    uint32_t g[SPA_GROUPS];
    int n = groups(obj, f, g);
    for (int i = 0; i < n; i++) {
        uint32_t r = row_of(g[i], club);
        if (r) return r;
    }
    return 0;
}

/* A club goes up: the original's promotion of a play-off group's winner (0x857b70, stage 3, code 0: status 0 and the
 * record), once. */
static void promote(uint32_t obj, const SpaPoForm *f, uint32_t club)
{
    uint32_t row = club_row(obj, f, club);
    if (!row || g_mem[row + ROW_STATUS] == ST_UP) return;
    uint32_t a[6] = {club, 0, 3, 0, 0, 0}, rec[3] = {club, rd32(g_mem, obj + OBJ_RECORD), 0x64};
    promoting++;
    if (f->form == FORM_S14) {
        /* As 0x857c53..0x857c73 (the status below): 0x857b70 does not know the fifth group's tag. */
        call_this(F_PROMOTED, rd32(g_mem, STAFF_RECORDS), 3, rec);
    } else {
        call_this(F_RESULT, obj, 6, a);
    }
    promoting--;
    if (rt_unwinding) return;
    if (g_mem[row + ROW_STATUS] != ST_UP) g_mem[row + ROW_STATUS] = ST_UP;
    fprintf(stderr, "recomp: spa playoffs: %d: %.40s goes up\n", (int16_t)rd16(g_mem, obj + OBJ_YEAR),
            win_str(club + 4));
}

static void out(uint32_t obj, const SpaPoForm *f, uint32_t club)
{
    uint32_t row = club_row(obj, f, club);
    if (row && g_mem[row + ROW_STATUS] != ST_UP) g_mem[row + ROW_STATUS] = ST_OUT;
}

/* ---- The days ---- */

/* The leg gap that lets the play-off end before the season change: 7 days, or 4, or 3; 0 for none. rounds: the rounds
 * of two legs one after the other (each takes its draw, 2 days, the gap and a day); extra: the days more (the day of
 * margin before each round whose clubs come later). */
static int fit_gap(uint32_t obj, int rounds, int extra)
{
    int left = season_po_days_to_change(obj);
    static const int gaps[3] = {7, 4, 3};
    for (int i = 0; i < 3; i++)
        if (left < 0 || rounds * (4 + gaps[i]) + extra <= left) return gaps[i];
    fprintf(stderr, "recomp: spa playoffs: %d: %d days to the season change, too few for the play-off\n",
            (int16_t)rd16(g_mem, obj + OBJ_YEAR), left);
    return 0;
}

static void plan_set(Plan *p, int index, const uint32_t *club, int n, int rounds, int legs, int neutral, int level,
                     int first, int gap, int setup)
{
    memset(p, 0, sizeof *p);
    p->index = index, p->n = n, p->rounds = rounds, p->legs = legs, p->neutral = neutral, p->level = level;
    p->first = first, p->gap = gap, p->setup = setup;
    for (int i = 0; i < n && i < 16; i++) p->club[i] = club[i];
}

/* ---- P19 and P20: the wrap of create_promotion_playoff_groups ---- */

static int build_p19(uint32_t obj, const SpaPoForm *f)
{
    uint32_t g[4], top[4][4];
    if (groups(obj, f, g) != 4) return 0;
    for (int i = 0; i < 4; i++)
        if (places(g[i], top[i], 4) != 4) return 0;
    int gap = fit_gap(obj, 2, 0);
    if (!gap) return 0;
    Plan plan[4];
    for (int k = 0; k < 4; k++) {
        /* Bracket k: the 1st of group k, the 2nd of k + 1, the 3rd of k + 2, the 4th of k + 3 (each bracket one club of
         * each group, as the original's draw 0x857591..0x8576fb); 4th v 1st and 3rd v 2nd, the higher place at home in
         * the second leg; then the two winners. */
        uint32_t c[4] = {top[(k + 3) & 3][3], top[k][0], top[(k + 2) & 3][2], top[(k + 1) & 3][1]};
        plan_set(&plan[k], 3 + k, c, 4, 2, 2, 0, f->level, 1, gap, 1);
    }
    if (!commit(obj, plan, 4)) return 0;
    wr32(g_mem, obj + OBJ_STAGE_NOW, 6);
    season_shape_ladder(obj, season_sizes_row_season(obj, FILE_B), 16);
    fprintf(stderr, "recomp: spa playoffs: %d: four brackets of four (P19), legs %d days apart, the last match on day "
                    "%d\n", (int16_t)rd16(g_mem, obj + OBJ_YEAR), gap, plan[3].last);
    return 1;
}

/* P20, slot 3: tie 0 G4 winner v G1 winner, tie 1 G3 v G2 (the group winners), ties 2 to 5 the 4th of group j + 2 v
 * the 2nd of group j, ties 6 and 7 the 3rd of groups 3 v 1 and 4 v 2 (the lower place at home first). Slots 4 (round
 * 2), 5 (the title final) and 6 (round 3) get their clubs and dates later (fill). 2019/20 (en.wikipedia "2020 Segunda
 * División B play-offs"; es.wikipedia "Anexo:Promoción de ascenso a Segunda División de España 2020"): one match a tie at
 * neutral grounds, extra time and penalties, no title final (round 3 in slot 5) and no play-out of the 16th. */
#define P20_ONE_DAYS 14                 /* three rounds of one match (about days 3, 7 and 11) and a margin */
static int build_p20(uint32_t obj, const SpaPoForm *f)
{
    uint32_t g[4], top[4][4];
    if (groups(obj, f, g) != 4) return 0;
    for (int i = 0; i < 4; i++)
        if (places(g[i], top[i], 4) != 4) return 0;
    int one = f->legs == 1, gap = one ? 0 : fit_gap(obj, 3, 2), left = season_po_days_to_change(obj);
    if (one ? left >= 0 && left < P20_ONE_DAYS : !gap) return 0;
    uint32_t r1[16] = {top[3][0], top[0][0], top[2][0], top[1][0]};
    for (int j = 0; j < 4; j++) {
        r1[4 + 2 * j] = top[(j + 2) & 3][3];
        r1[5 + 2 * j] = top[j][1];
    }
    r1[12] = top[2][2], r1[13] = top[0][2], r1[14] = top[3][2], r1[15] = top[1][2];
    Plan plan[4];
    int n = season_spa_po_stages(f);
    plan_set(&plan[0], 3, r1, 16, 1, f->legs, one, f->level, 1, gap, 1);
    plan_set(&plan[1], 4, r1 + 4, 8, 1, f->legs, one, f->level, WAITING, gap, 0);
    if (f->title) plan_set(&plan[2], 5, r1, 2, 1, f->title, 0, f->level, WAITING, gap, 0);
    plan_set(&plan[n - 1], 2 + n, r1 + 4, 4, 1, f->legs, one, f->level, WAITING, gap, 0);
    if (!commit(obj, plan, n)) return 0;
    wr32(g_mem, obj + OBJ_STAGE_NOW, (uint32_t)(2 + n));
    int season = season_sizes_row_season(obj, FILE_B);
    season_shape_ladder(obj, season, 16);
    if (f->title) season_shape_title(obj, season, 4);
    note_form(obj, season, f);
    if (one)
        fprintf(stderr, "recomp: spa playoffs: %d: group winners' ties and the route (P20), one neutral match a tie, no "
                        "title final, round 1 ends on day %d\n", (int16_t)rd16(g_mem, obj + OBJ_YEAR), plan[0].last);
    else
        fprintf(stderr, "recomp: spa playoffs: %d: group winners' ties and the route (P20), legs %d days apart, round 1 "
                        "ends on day %d\n", (int16_t)rd16(g_mem, obj + OBJ_YEAR), gap, plan[0].last);
    return 1;
}

/* ---- S14: the play-off of the subgroups season (2020/21) ---- */

/* The real form (RFEF circular 76 of 2020/21 and its normas, pp. 19-20; es.wikipedia "Anexo:Promoción de ascenso a
 * Segunda División de España 2021"): the 1st to 3rd of each of the five promotion groups and the best 4th, 16 clubs,
 * two rounds of one match at four grounds in Extremadura; each winner of round 2 goes up (4). The better-placed club is
 * the designated home club; a match level after extra time goes to it, and to penalties when both hold the same place.
 * Round 1: a group winner v the 4th, the other winners v 3rds, a 2nd v the 3rd left, the other 2nds v each other; round
 * 2 a new draw, the better place v the worse; no two clubs of one group where it can be helped. The losers and the
 * clubs of the promotion groups below the play-off places go to the Primera División RFEF, as do the 1st and 2nd of
 * each group for its places ("D"); the rest of D and the groups of permanence ("E") go to the Segunda RFEF and the
 * Tercera RFEF, which the game does not hold (L5: they leave the tier).
 * The game plays that: the five groups of season_spa_groups.c; round 1 drawn at random within those rules; round 2 by
 * place, the best v the worst, then the next, no two clubs of one group where it can be helped. Each group keeps its
 * other clubs of C and the 1st and 2nd of D, and its other clubs go down: 36 stay (12 losers of the play-off, 14 of C
 * and 10 of D), and with the 4 relegated from the Segunda they make the 40 of 2021/22, as in real life (36 from the
 * Segunda B and 4 from the Segunda, es.wikipedia "Primera División RFEF 2021-22"; group_refill, season_divisions.c, then
 * adds no club of the pool). The best 4th: the points a match (the groups of 21 play two matches more), then the goal
 * difference and the goals a match. */

#define S14_FIRST (SPA_GROUPS_SLOT + 1)     /* the slot of round 1 */

static uint32_t s14_club[16];           /* the play-off's clubs and their places in their promotion groups (1 to 4) */
static int s14_place[16], s14_group[16], s14_count;

/* The clubs of a section of a group in place order; with barred 0, only those that no reserve rule bars from the
 * division above (season_esp_barred). */
static int s14_section_places(uint32_t group, int section, uint32_t *out, int want, int barred_too, int talk)
{
    uint32_t club[64];
    int n = season_po_order(group, club, 64), k = 0;
    uint32_t above = record_of(KEY_SECOND);
    for (int i = 0; i < n && k < want && !rt_unwinding; i++) {
        if (season_subgroups_section_of(group, club[i]) != section) continue;
        if (!barred_too && above && season_esp_barred(club[i], above, NULL)) {
            if (talk)
                fprintf(stderr, "recomp: spa playoffs: %.40s (promotion group place %d) is a reserve side of a club above, "
                            "the next place plays\n", win_str(club[i] + 4), k + 1);
            continue;
        }
        out[k++] = club[i];
    }
    return k;
}

/* 1 when table row a is better than row b: points a match, goal difference a match, goals a match. */
static int s14_better(uint32_t a, uint32_t b)
{
    int pa = (int8_t)g_mem[a + ROW_PLAYED], pb = (int8_t)g_mem[b + ROW_PLAYED];
    int va[3] = {(int16_t)rd16(g_mem, a + ROW_FOR + 4u),
                 (int16_t)rd16(g_mem, a + ROW_FOR) - (int16_t)rd16(g_mem, a + ROW_FOR + 2u),
                 (int16_t)rd16(g_mem, a + ROW_FOR)};
    int vb[3] = {(int16_t)rd16(g_mem, b + ROW_FOR + 4u),
                 (int16_t)rd16(g_mem, b + ROW_FOR) - (int16_t)rd16(g_mem, b + ROW_FOR + 2u),
                 (int16_t)rd16(g_mem, b + ROW_FOR)};
    for (int k = 0; k < 3; k++)
        if (va[k] * pb != vb[k] * pa) return va[k] * pb > vb[k] * pa;
    return 0;
}

static int s14_add(uint32_t club, int place, int group)
{
    s14_club[s14_count] = club;
    s14_place[s14_count] = place;
    s14_group[s14_count++] = group;
    return 1;
}

/* The play-off's places (s14_club, s14_place, s14_group): the 1st to 3rd of each of the five groups, then the best 4th
 * (index 15). 1 when there are 16. */
static int s14_places(uint32_t obj, const SpaPoForm *f, int talk)
{
    uint32_t g[SPA_GROUPS], top[4], best = 0, best_row = 0;
    int best_group = -1;
    if (groups(obj, f, g) != SPA_GROUPS) return 0;
    s14_count = 0;
    for (int i = 0; i < SPA_GROUPS; i++) {
        int n = s14_section_places(g[i], 0, top, 4, 0, talk);
        if (n < 3) return 0;
        for (int k = 0; k < 3; k++) s14_add(top[k], k + 1, i);
        uint32_t row = n > 3 ? row_of(g[i], top[3]) : 0;
        if (row && (!best || s14_better(row, best_row))) best = top[3], best_row = row, best_group = i;
    }
    return best ? s14_add(best, 4, best_group) : 0;
}

/* The clubs of place `place` (1 to 3) of the groups are s14 indices 3 g + place - 1; the 4th is 15. A random order of 0 to
 * n - 1. */
static void s14_shuffle(int *x, int n)
{
    for (int i = 0; i < n; i++) x[i] = i;
    for (int i = n - 1; i > 0 && !rt_unwinding; i--) {
        uint32_t a[1] = {(uint32_t)(i + 1)};
        int j = (int)(call_cdecl(F_RANDOM, 1, a) % (uint32_t)(i + 1)), t = x[i];
        x[i] = x[j], x[j] = t;
    }
}

/* Round 1 (two s14 indices a tie, the better place first): a winner v the 4th, the other winners v 3rds, a 2nd v the 3rd
 * left, the other 2nds in pairs; no two clubs of one group. */
static int s14_round1(uint32_t *out)
{
    for (int t = 0; t < 500 && !rt_unwinding; t++) {
        int w[SPA_GROUPS], s[SPA_GROUPS], d[SPA_GROUPS], pair[16], ok = 1;
        s14_shuffle(w, SPA_GROUPS);
        s14_shuffle(s, SPA_GROUPS);
        s14_shuffle(d, SPA_GROUPS);
        pair[0] = 3 * w[0], pair[1] = 15;
        for (int k = 1; k < 5; k++) pair[2 * k] = 3 * w[k], pair[2 * k + 1] = 3 * d[k - 1] + 2;
        pair[10] = 3 * s[0] + 1, pair[11] = 3 * d[4] + 2;
        for (int k = 0; k < 4; k++) pair[12 + k] = 3 * s[1 + k] + 1;
        for (int k = 0; k < 8 && ok; k++) ok = s14_group[pair[2 * k]] != s14_group[pair[2 * k + 1]];
        if (!ok) continue;
        for (int k = 0; k < 16; k++) out[k] = s14_club[pair[k]];
        return 1;
    }
    return 0;
}

static int s14_find(uint32_t club)
{
    for (int i = 0; i < s14_count; i++)
        if (s14_club[i] == club) return i;
    return -1;
}

/* The clubs that leave the tier (L5): each group's section D below its 2nd and every club of the sections below D. */
static void s14_down(uint32_t obj, const SpaPoForm *f)
{
    uint32_t g[SPA_GROUPS];
    int n = groups(obj, f, g);
    for (int i = 0; i < n && !rt_unwinding; i++) {
        uint32_t club[64];
        int m = season_po_order(g[i], club, 64), d = 0;
        for (int k = 0; k < m && !rt_unwinding; k++) {
            int sec = season_subgroups_section_of(g[i], club[k]);
            if (sec == 1 && d++ < 2) continue;
            uint32_t row = sec >= 1 ? row_of(g[i], club[k]) : 0;
            if (row && g_mem[row + ROW_STATUS] != ST_DOWN) g_mem[row + ROW_STATUS] = ST_DOWN;
        }
    }
}

static int build_s14(uint32_t obj, const SpaPoForm *f)
{
    if (!s14_places(obj, f, 1)) return 0;
    int left = season_po_days_to_change(obj);
    if (left >= 0 && left < 9) return 0;
    uint32_t r1[16];
    if (!s14_round1(r1)) return 0;
    Plan plan[2];
    plan_set(&plan[0], S14_FIRST, r1, 16, 1, 1, 1, LEVEL_ET_HIGHER, 1, 0, 1);
    plan_set(&plan[1], S14_FIRST + 1, r1, 8, 1, 1, 1, LEVEL_ET_HIGHER, WAITING, 0, 0);
    if (!commit(obj, plan, 2)) return 0;
    wr32(g_mem, obj + OBJ_STAGE_NOW, S14_FIRST + 1);
    wr32(g_mem, obj + OBJ_STAGE_COUNT, S14_FIRST + 2);
    s14_down(obj, f);
    int season = season_sizes_row_season(obj, FILE_B);
    season_shape_structure(obj, season, "groups");
    season_shape_ladder(obj, season, 16);
    fprintf(stderr, "recomp: spa playoffs: %d: the play-off of the promotion groups (S14), 16 clubs, round 1 on day "
                    "%d\n", (int16_t)rd16(g_mem, obj + OBJ_YEAR), plan[0].last);
    return 1;
}

/* No time for the play-off: the four best winners of the promotion groups go up (the nearest form), and the season closes
 * with no play-off stages (+0x30 at the last group and +0x2c one more, 0x6849d1). */
static void s14_nearest(uint32_t obj, const SpaPoForm *f)
{
    uint32_t g[SPA_GROUPS], c[SPA_GROUPS], row[SPA_GROUPS];
    int n = groups(obj, f, g), k = 0;
    for (int i = 0; i < n && !rt_unwinding; i++) {
        if (s14_section_places(g[i], 0, &c[k], 1, 0, 0) != 1) continue;     /* logged by build_s14 */
        row[k] = row_of(g[i], c[k]);
        k += row[k] != 0;
    }
    for (int up = 0; up < 4 && up < k && !rt_unwinding; up++) {
        int best = -1;
        for (int i = 0; i < k; i++)
            if (row[i] && (best < 0 || s14_better(row[i], row[best]))) best = i;
        row[best] = 0;
        promote(obj, f, c[best]);
    }
    s14_down(obj, f);
    season_shape_structure(obj, season_sizes_row_season(obj, FILE_B), "groups");
    wr32(g_mem, obj + OBJ_STAGE_NOW, SPA_GROUPS_SLOT);
    wr32(g_mem, obj + OBJ_STAGE_COUNT, SPA_GROUPS_SLOT + 1);
}

/* 1 when club a comes before club b: the better place, then the lower group. */
static int s14_before(int a, int b)
{
    return s14_place[a] != s14_place[b] ? s14_place[a] < s14_place[b] : s14_group[a] < s14_group[b];
}

/* Round 2: the eight winners by place (then group), the best v the worst, the next v the next; a pair of one group
 * swaps its worse club with another pair's where that helps. Each pair: the better place first (the home seed). */
static int s14_round2(const uint32_t *w, uint32_t *out)
{
    int idx[8];
    for (int i = 0; i < 8; i++) {
        int x = s14_find(w[i]), j = i;
        if (x < 0) return 0;
        for (; j > 0 && s14_before(x, idx[j - 1]); j--) idx[j] = idx[j - 1];
        idx[j] = x;
    }
    int hi[4], lo[4];
    for (int k = 0; k < 4; k++) hi[k] = idx[k], lo[k] = idx[7 - k];
    for (int k = 0; k < 4; k++)
        if (s14_group[hi[k]] == s14_group[lo[k]])
            for (int m = 0; m < 4; m++)
                if (m != k && s14_group[hi[k]] != s14_group[lo[m]] && s14_group[hi[m]] != s14_group[lo[k]]) {
                    int t = lo[k];
                    lo[k] = lo[m], lo[m] = t;
                    break;
                }
    for (int k = 0; k < 4; k++) {
        int a = hi[k], b = lo[k];
        if (s14_before(b, a)) a = lo[k], b = hi[k];
        out[2 * k] = s14_club[a];
        out[2 * k + 1] = s14_club[b];
    }
    return 1;
}

void season_spa_po_fixture(uint32_t f)
{
    if (!on() || !readable(f)) return;
    /* The side that goes through on a level score: 0x800 the home side, 0x1000 the away side (0x51cdbe..0x51cdce, by
     * the seeds; the play-off puts the better place at home with the lower seed, so 0x800). */
    uint16_t flags = rd16(g_mem, f + 0x38);
    if (!(flags & 0x1800u) || (flags & 0x2u)) return;
    uint32_t rec = rd32(g_mem, f + 0x14), objects = rd32(g_mem, COMP_OBJECTS);
    if (!readable(rec) || !readable(objects)) return;
    int32_t id = (int32_t)rd32(g_mem, rec), slots = (int32_t)rd32(g_mem, COMP_SLOTS);
    uint32_t obj = id >= 0 && id < slots ? rd32(g_mem, objects + 4u * (uint32_t)id) : 0;
    if (!readable(obj) || !third(obj)) return;
    SpaPoForm fm = form_now(obj);
    int index = (int8_t)g_mem[f + 0x42], first = fm.form == FORM_S14 ? S14_FIRST : 1;
    if ((fm.form != FORM_S14 && fm.form != FORM_P21) || index < first || index >= first + season_spa_po_stages(&fm))
        return;
    /* Not slot(): the fixtures of round 1 are made before +0x30 is written (commit). */
    uint32_t stage = slot_any(obj, index), rounds = is_cup(stage) ? rd32(g_mem, stage + CUP_ROUNDS) : 0;
    if (!readable(rounds) || (rd16(g_mem, rounds + 0xd) & 0x802u) != 0x802u) return;
    uint32_t home = rd32(g_mem, f + 0x1c), away = rd32(g_mem, f + 0x20);
    int ph = 0, pa = 0;
    if (fm.form == FORM_P21) {
        ph = place_of(obj, &fm, home), pa = place_of(obj, &fm, away);
    } else {
        int a = s14_find(home), b = s14_find(away);
        if (a >= 0 && b >= 0) ph = s14_place[a], pa = s14_place[b];
    }
    /* A club whose place is not known: the side that the original marked goes through after extra time. */
    unsigned want = ph > 0 && pa > 0 ? season_spa_po_one_flags(ph, pa) : (flags & 0x1800u) | 0x2u;
    wr16(g_mem, f + 0x38, (uint16_t)((flags & ~0x1800u) | want));
}

/* The class's 9 stage slots (operator new of 0x24 bytes, 0x855fa5) again at the start of an edition (+0x30 -1 at
 * 0x856ff6, before the rules at 0x856ffd): 2019/20 ends with fewer (no play-out), and advance_stage 0x857150 of a later
 * season with the play-out needs +0x30 7 < +0x2c - 1 (0x857159..0x857162). After a load the array has the saved count of
 * slots, and it grows before the class makes its group stages (season_divisions.c): so also after each of these (+0x30 0
 * to 2). group_build (season_divisions.c) sets the
 * count of the form with two groups after. */
#define CLASS_STAGES 9
static void class_stage_count(uint32_t obj)
{
    int count = (int32_t)rd32(g_mem, obj + OBJ_STAGE_COUNT);
    uint32_t stages = rd32(g_mem, obj + OBJ_STAGES);
    if ((int32_t)rd32(g_mem, obj + OBJ_STAGE_NOW) <= 2 && count > 4 && count < CLASS_STAGES && readable(stages) &&
        rt_is_block(stages) && rt_block_size(stages) >= 4u * CLASS_STAGES)
        wr32(g_mem, obj + OBJ_STAGE_COUNT, CLASS_STAGES);
}

void season_spa_po_rules(uint32_t obj, int index)
{
    /* The rules come before the fixtures (no state yet): the form of the row. */
    if (!on() || !third(obj)) return;
    SpaPoForm f = form_of_row(season_rules_row_of(FILE_B, season_playoffs_season_now(obj, FILE_B)));
    class_stage_count(obj);
    if (f.form != FORM_S14 && !f.no_playout) return;
    uint32_t t = index < 0 ? obj : slot_any(obj, index);
    if (!readable(t)) return;
    if (f.no_playout) {                                 /* 2019/20: nobody goes down, no play-out of the 16th */
        g_mem[t + UP_PLAYOFF + 1] = 0;
        g_mem[t + UP_PLAYOFF + 2] = 0;
        return;
    }
    g_mem[t + UP] = 0;
    g_mem[t + UP_PLAYOFF] = 0;
    g_mem[t + UP_PLAYOFF + 1] = 0;
    g_mem[t + UP_PLAYOFF + 2] = 0;
}

void o_00857570(void);
RT_WRAP(00857570, spa_po_groups)
{
    uint32_t obj = cpu.ecx;
    SpaPoForm f = form_now(obj);
    int done = 0;
    if (f.form == FORM_P19) done = build_p19(obj, &f);
    else if (f.form == FORM_P20) done = build_p20(obj, &f);
    if (rt_unwinding) return;
    if (done) {
        rt_ret_stdcall(0, 0);
        return;
    }
    if (f.form == FORM_P19 || f.form == FORM_P20)
        fprintf(stderr, "recomp: spa playoffs: %d: the original's play-off groups\n",
                (int16_t)rd16(g_mem, obj + OBJ_YEAR));
    o_00857570();
}

/* create_relegation_playoff 0x857860, thiscall: none in 2019/20. The season then closes with the stages made so far
 * (+0x2c, 0x6849d1). */
void o_00857860(void);
RT_WRAP(00857860, spa_po_playout)
{
    uint32_t obj = cpu.ecx;
    SpaPoForm f = form_now(obj);
    if (f.no_playout) {
        wr32(g_mem, obj + OBJ_STAGE_COUNT, rd32(g_mem, obj + OBJ_STAGE_NOW) + 1u);
        rt_ret_stdcall(0, 0);
        return;
    }
    cpu.ecx = obj;
    o_00857860();
}

/* ---- P21 and S14: the wrap of advance_stage ---- */

/* The clubs of P21: per group the winner and the 2nd to 5th, of the clubs that the reserve rule lets go up. */
static int p21_clubs(uint32_t obj, const SpaPoForm *f, uint32_t w[2], uint32_t po[2][4])
{
    uint32_t g[2], c[5];
    if (groups(obj, f, g) != 2) return 0;
    for (int i = 0; i < 2; i++) {
        if (places(g[i], c, 5) != 5) return 0;
        w[i] = c[0];
        for (int k = 0; k < 4; k++) po[i][k] = c[1 + k];
    }
    return 1;
}

/* No time: each group's winner and the next club go up (the nearest form of 0.6.2, Q521), and the season closes as
 * with no play-off (+0x2c 1, 0x6849d1). */
static void p21_nearest(uint32_t obj, const SpaPoForm *f)
{
    uint32_t w[2], po[2][4];
    if (p21_clubs(obj, f, w, po))
        for (int i = 0; i < 2 && !rt_unwinding; i++) {
            promote(obj, f, w[i]);
            promote(obj, f, po[i][0]);
        }
    wr32(g_mem, obj + OBJ_STAGE_COUNT, 1);
}

/* Slot 1: the semi-finals, 5th of group 2 v 2nd of group 1, 4th of 1 v 3rd of 2, 5th of 1 v 2nd of 2, 4th of 2 v 3rd of
 * 1 (cross-group, the lower place at home first, one match: the better place); slot 2: the two finals, clubs later (step); slot 3: the title final
 * of the group winners, when the season has one. */
static int build_p21(uint32_t obj, const SpaPoForm *f)
{
    uint32_t w[2], po[2][4];
    if (!p21_clubs(obj, f, w, po)) return 0;
    int one = f->legs == 1, gap = one ? 0 : fit_gap(obj, 2, 1);
    if (!one && !gap) return 0;
    if (one && season_po_days_to_change(obj) >= 0 && season_po_days_to_change(obj) < 9) return 0;
    uint32_t semi[8] = {po[1][3], po[0][0], po[0][2], po[1][1], po[0][3], po[1][0], po[1][2], po[0][1]};
    for (int k = 0; one && k < 8; k += 2) {             /* one match: the better place first */
        uint32_t x = semi[k];
        semi[k] = semi[k + 1], semi[k + 1] = x;
    }
    Plan plan[3];
    plan_set(&plan[0], 1, semi, 8, 1, f->legs, one, f->level, 1, gap, 1);
    int second = 1 + 2 + gap + 2;                     /* the day after the semi-finals' last match + 1 */
    plan_set(&plan[1], 2, semi, 4, 1, f->legs, one, f->level, WAITING, gap, 0);
    int n = 2;
    if (f->title) {
        uint32_t t[2] = {w[1], w[0]};
        plan_set(&plan[2], 3, t, 2, 1, f->title, f->title == 1, f->level, f->title == 1 ? second : 1, gap, 1);
        n = 3;
    }
    if (!commit(obj, plan, n)) return 0;
    wr32(g_mem, obj + OBJ_STAGE_NOW, (uint32_t)n);
    wr32(g_mem, obj + OBJ_STAGE_COUNT, (uint32_t)n + 1u);
    int season = season_sizes_row_season(obj, FILE_B);
    season_shape_ladder(obj, season, 8);
    if (n == 3) season_shape_title(obj, season, 2);
    note_form(obj, season, f);
    fprintf(stderr, "recomp: spa playoffs: %d: cross-group play-off of the 2nd to 5th (P21)%s, legs %d, the semi-finals "
                    "end on day %d\n", (int16_t)rd16(g_mem, obj + OBJ_YEAR), n == 3 ? " and the title final" : "", f->legs,
            plan[0].last);
    return 1;
}

void o_00857150(void);
RT_WRAP(00857150, spa_po_advance)
{
    uint32_t obj = cpu.ecx;
    SpaPoForm f = form_now(obj);
    if (f.form == FORM_S14) {
        /* The five group tables are complete (+0x30 at the fifth): the play-off in place of the original's stages (it has
         * no play-out of the 16th-placed clubs: the groups send their clubs down by section, s14_down). */
        if ((int32_t)rd32(g_mem, obj + OBJ_STAGE_NOW) == SPA_GROUPS_SLOT && !build_s14(obj, &f) && !rt_unwinding) {
            fprintf(stderr, "recomp: spa playoffs: %d: no play-off of the promotion groups, their winners go up\n",
                    (int16_t)rd16(g_mem, obj + OBJ_YEAR));
            s14_nearest(obj, &f);
        }
        if (!rt_unwinding) rt_ret_stdcall(0, 0);
        return;
    }
    if (f.form != FORM_P21 || (int32_t)rd32(g_mem, obj + OBJ_STAGE_NOW) != 0 ||
        (int32_t)rd32(g_mem, obj + OBJ_STAGE_COUNT) < 2) {
        o_00857150();
        return;
    }
    if (!build_p21(obj, &f) && !rt_unwinding) {
        fprintf(stderr, "recomp: spa playoffs: %d: no play-off, the runners-up go up\n",
                (int16_t)rd16(g_mem, obj + OBJ_YEAR));
        p21_nearest(obj, &f);
    }
    if (rt_unwinding) return;
    rt_ret_stdcall(0, 0);
}

/* ---- The daily step ---- */

/* The play-off's Cup_Stages of the season: P19 and P20 slots 3 to 6 (2019/20: 3 to 5), S14 slots 4 and 5, P21
 * slots 1 to 2 or 3. 0 when the slots hold none of them (a season of the original's groups, or a save of an earlier build). */
static int ours(uint32_t obj, const SpaPoForm *f, int *first, int *count)
{
    *first = f->form == FORM_P21 ? 1 : f->form == FORM_S14 ? S14_FIRST : 3;
    *count = season_spa_po_stages(f);
    for (int i = *first; i < *first + *count; i++)
        if (!is_cup(slot(obj, i))) return 0;
    /* A save of an earlier build in 2019/20 holds the title final of 2 clubs where this one has round 3 of 4. */
    return f->form != FORM_P20 || (int16_t)rd16(g_mem, slot(obj, *first + *count - 1) + OBJ_CLUBS) == 4;
}

static void step(uint32_t obj)
{
    SpaPoForm f = form_now(obj);
    int first, count;
    if (f.form == FORM_NONE || !ours(obj, &f, &first, &count)) return;
    uint32_t s[4], w[8], l[8];
    for (int i = 0; i < count; i++) s[i] = slot(obj, first + i);
    if (f.form == FORM_P19) {
        for (int k = 0; k < 4 && !rt_unwinding; k++) {
            if (!complete(s[k])) continue;
            uint32_t e = rd32(g_mem, s[k] + CUP_ENTRIES);
            tie_result(s[k], 0, 2, &w[0], &l[0]);
            if (w[0]) promote(obj, &f, w[0]);
            for (int i = 0; i < 4 && readable(e); i++)
                if (rd32(g_mem, e + 6u * (uint32_t)i) != w[0]) out(obj, &f, rd32(g_mem, e + 6u * (uint32_t)i));
        }
        return;
    }
    if (f.form == FORM_S14) {
        if (!s14_places(obj, &f, 0)) return;          /* each day: the log line came at the build */
        s14_down(obj, &f);
        if (complete(s[0])) {
            uint32_t r2[8];
            for (int k = 0; k < 8; k++) tie_result(s[0], k, 1, &w[k], &l[k]);
            if (s14_round2(w, r2)) fill(obj, s[1], r2, 8, 1, "round 2 of the play-off of the promotion groups");
        }
        if (complete(s[1]))
            for (int k = 0; k < 4 && !rt_unwinding; k++) {
                tie_result(s[1], k, 1, &w[k], &l[k]);
                if (w[k]) promote(obj, &f, w[k]);
            }
        return;
    }
    if (f.form == FORM_P21) {
        if (getenv("RECOMP_SPA_PO_LOG"))            /* tests: the stages each day */
            fprintf(stderr, "recomp: spa playoffs: day %d: semi-finals complete %d set up %d, finals complete %d set up "
                            "%d\n", (int16_t)rd16(g_mem, 0x00ae2c90u), complete(s[0]), set_up(s[0]), complete(s[1]),
                    set_up(s[1]));
        if (complete(s[0])) {
            for (int k = 0; k < 4; k++) tie_result(s[0], k, 1, &w[k], &l[k]);
            for (int k = 0; k < 4; k++)
                if (l[k]) out(obj, &f, l[k]);
            uint32_t fin[4];
            order_tie(obj, &f, w[0], w[1], fin);
            order_tie(obj, &f, w[2], w[3], fin + 2);
            fill(obj, s[1], fin, 4, f.legs == 1, "the finals");
        }
        if (complete(s[1]))
            for (int k = 0; k < 2 && !rt_unwinding; k++) {
                tie_result(s[1], k, 1, &w[k], &l[k]);
                if (w[k]) promote(obj, &f, w[k]);
                if (l[k]) out(obj, &f, l[k]);
            }
        return;
    }
    /* P20. */
    if (complete(s[0])) {
        for (int k = 0; k < 8; k++) tie_result(s[0], k, 1, &w[k], &l[k]);
        for (int k = 0; k < 2 && !rt_unwinding; k++)
            if (w[k]) promote(obj, &f, w[k]);
        for (int k = 2; k < 8; k++)
            if (l[k]) out(obj, &f, l[k]);
        /* Round 2: the losers of the group winners' ties and the winners of round 1, the better place v the worse; the
         * title final of the two winners. */
        uint32_t r2[8], t[2] = {w[1], w[0]};
        uint32_t in[8] = {w[2], l[0], w[3], l[1], w[4], w[5], w[6], w[7]};
        pair_by_place(obj, &f, in, 8, r2);
        fill(obj, s[1], r2, 8, f.legs == 1, "round 2");
        if (f.title && !rt_unwinding) fill(obj, s[2], t, 2, 0, "the title final");
    }
    if (complete(s[1]) && !rt_unwinding) {
        for (int k = 0; k < 4; k++) tie_result(s[1], k, 1, &w[k], &l[k]);
        for (int k = 0; k < 4; k++)
            if (l[k]) out(obj, &f, l[k]);
        uint32_t r3[4];
        pair_by_place(obj, &f, w, 4, r3);
        fill(obj, s[count - 1], r3, 4, f.legs == 1, "round 3");
    }
    if (complete(s[count - 1]))
        for (int k = 0; k < 2 && !rt_unwinding; k++) {
            tie_result(s[count - 1], k, 1, &w[k], &l[k]);
            if (w[k]) promote(obj, &f, w[k]);
            if (l[k]) out(obj, &f, l[k]);
        }
}

/* SpaSecondB::update_for_date 0x858160, thiscall (today, full) ret 8. */
void o_00858160(void);
RT_WRAP(00858160, spa_po_day)
{
    uint32_t obj = cpu.ecx;
    step(obj);
    if (rt_unwinding) return;
    cpu.ecx = obj;
    o_00858160();
}

/* SpaSecondB +0x44 0x857b70 (club, code, stage, &status, fixture, arg) ret 0x18: a result of a stage of this file goes
 * nowhere (the daily step reads the stages); promote's own call passes. */
void o_00857b70(void);
RT_WRAP(00857b70, spa_po_result)
{
    uint32_t obj = cpu.ecx;
    int stage = (int8_t)(rt_arg(2) & 0xff);
    SpaPoForm f = form_now(obj);
    int first, count;
    if (!promoting && f.form != FORM_NONE && ours(obj, &f, &first, &count) && stage >= first &&
        stage < first + count) {
        rt_ret_stdcall(0, 6);
        return;
    }
    if (f.form == FORM_S14 && stage == SPA_GROUPS_SLOT) wr32(g_mem, cpu.esp + 0xcu, 2);    /* the fifth group: as a group */
    cpu.ecx = obj;
    o_00857b70();
}

/* SpaSecondB::get_club_array 0x8581a0, thiscall (&clubs, &count) ret 8: it reads slots 1 and 2 as group tables, so this
 * file's stages there are hidden from it. */
void o_008581a0(void);
RT_WRAP(008581a0, spa_po_club_array)
{
    uint32_t obj = cpu.ecx, saved[2];
    if (season_spa_groups_clubs(obj, rt_arg(0), rt_arg(1))) {       /* S14: the five tables */
        rt_ret_stdcall(0, 2);
        return;
    }
    season_spa_po_hide(obj, saved);
    cpu.ecx = obj;
    o_008581a0();
    season_spa_po_show(obj, saved);
}

/* ---- Extra time, then the higher place ---- */

int season_spa_po_tie_result(uint32_t f)
{
    if (!on() || !readable(f) || cpu.eax != 4) return 0;
    uint32_t rec = rd32(g_mem, f + 0x14), objects = rd32(g_mem, COMP_OBJECTS);
    if (!readable(rec) || !readable(objects)) return 0;
    int32_t id = (int32_t)rd32(g_mem, rec), slots = (int32_t)rd32(g_mem, COMP_SLOTS);
    uint32_t obj = id >= 0 && id < slots ? rd32(g_mem, objects + 4u * (uint32_t)id) : 0;
    if (!readable(obj) || !third(obj)) return 0;
    uint32_t stage = slot(obj, (int8_t)g_mem[f + 0x42]);
    if (!is_cup(stage)) return 0;
    int round = (int16_t)rd16(g_mem, f + 0x34), nr = (int16_t)rd16(g_mem, stage + CUP_ROUND_COUNT);
    uint32_t rounds = rd32(g_mem, stage + CUP_ROUNDS);
    if (round < 0 || round >= nr || nr > 4 || !readable(rounds)) return 0;
    uint32_t rt = rounds + (uint32_t)round * ROUND_SIZE;
    if (g_mem[rt + 0x21] != 2 || !(rd16(g_mem, rt + 0x11) & FLAG_HIGHER) || !(rd16(g_mem, rt + 0x0f) & 0x2u)) return 0;
    g_mem[f + 0x3d] = 8;
    cpu.eax = 1;
    fprintf(stderr, "recomp: spa playoffs: %d: level after extra time, the higher place goes through\n",
            (int16_t)rd16(g_mem, obj + OBJ_YEAR));
    return 1;
}

/* Cup::apply_round_rules 0x521d60, thiscall (fixture, tie) ret 8: it ORs the round's +0x0f into a second leg after the
 * first (0x521d76..0x521d7b, called at 0x51a6b3). A second leg of LEVEL_ET_HIGHER between two clubs of the same place in
 * their groups gets penalties too (0x1), so the tie code decides it and season_spa_po_tie_result finds no level tie. */
void o_00521d60(void);
RT_WRAP(00521d60, spa_po_round_rules)
{
    uint32_t cup = cpu.ecx, f = rt_arg(0);
    o_00521d60();
    if (rt_unwinding || !on() || !is_cup(cup) || !readable(f)) return;
    uint32_t obj = object_of(KEY_THIRD);
    if (!obj || rd32(g_mem, cup + OBJ_RECORD) != rd32(g_mem, obj + OBJ_RECORD)) return;
    SpaPoForm fm = form_now(obj);
    if (fm.form != FORM_P21 || slot_any(obj, (int8_t)g_mem[f + 0x42]) != cup) return;
    uint32_t rounds = rd32(g_mem, cup + CUP_ROUNDS);
    if (!readable(rounds) || g_mem[rounds + 0x21] != 2 || !(rd16(g_mem, rounds + 0x11) & FLAG_HIGHER)) return;
    unsigned flags = season_spa_po_second_flags(rd16(g_mem, f + 0x38), place_of(obj, &fm, rd32(g_mem, f + 0x1c)),
                                                place_of(obj, &fm, rd32(g_mem, f + 0x20)));
    wr16(g_mem, f + 0x38, (uint16_t)flags);
}

/* ---- The title ---- */

int season_spa_po_honours(uint32_t obj, uint32_t *saved, int max)
{
    SpaPoForm f = form_now(obj);
    int first, count;
    if (!f.title || !ours(obj, &f, &first, &count)) return 0;
    uint32_t final = slot(obj, f.form == FORM_P20 ? 5 : 3), win, lose;
    if (!complete(final)) return 0;
    tie_result(final, 0, 1, &win, &lose);
    if (!readable(win) || !readable(lose)) return 0;
    /* The finalists can come from other groups than the object's own table (group 1), so season_po_rows_swap, which
     * moves clubs of the table, cannot place them: the club pointers of the rows are written here, the winner and the
     * finalist first and the table's other clubs after them in order, and season_po_rows_restore puts them back. */
    uint32_t t = rd32(g_mem, obj + OBJ_TABLE);
    int n = (int16_t)rd16(g_mem, obj + OBJ_CLUBS), k = 2;
    if (!readable(t) || n < 3 || n > max) return 0;
    for (int i = 0; i < n; i++) saved[i] = rd32(g_mem, t + (uint32_t)i * ROW_SIZE);
    wr32(g_mem, t, win);
    wr32(g_mem, t + ROW_SIZE, lose);
    for (int i = 0; i < n && k < n; i++)
        if (saved[i] != win && saved[i] != lose) wr32(g_mem, t + (uint32_t)k++ * ROW_SIZE, saved[i]);
    fprintf(stderr, "recomp: spa playoffs: %d: %.40s wins the title final, the honours give it the title\n",
            (int16_t)rd16(g_mem, obj + OBJ_YEAR), win_str(win + 4));
    return n;
}
