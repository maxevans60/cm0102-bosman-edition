/* The Croatian promotion play-offs of two groups, 2001/02 to 2004/05 (0.7.4 slice 14, issue 187, item P47). The real
 * form and the sources: docs/research/2026-12-02-greece-croatia.md.
 *
 * Real life. 2001/02: the winner of the Druga HNL North plays the Prva HNL's 11th and the winner of the South its 12th,
 * two legs each, the first at the Druga HNL club. 2002/03 to 2004/05: the winners of the North and the South (the 1st of
 * each play-off group) play two legs, the winner goes up, and the loser plays the Prva HNL's 11th over two legs.
 * 2005/06: Belisce, the North's winner, had no licence. Both ties were cancelled, Sibenik (South) went up and Medimurje
 * (the 11th) stayed (en.wikipedia "2005-06 Croatian Second Football League", Promotion play-off; "2005-06 Croatian First
 * Football League", Relegation play-off; RSSSF kroa06). 0.8.3: the rows give the form of 2004/05 (Q272: the licence is an outcome), so the game plays form 2 in 2005/06. A row
 * with the text "none" plays form 3: no stage, and before the chain
 * the North's winner loses its status. It keeps the
 * title: code 5 writes only the title record (0x868c50 at 0x686957).
 *
 * Clubs level on points in the South and in the Prva HNL have their tie-break. Its result swaps the rows and their places
 * +4 (0x7ebd05, 0x7ebd56..0x7ebd62). The sort of season_po_order keeps the swap: the stage's maker sets the first
 * tie-break code +0xc5 to 6 (0x516339), and with that code the comparison of two clubs level on points is their place +4
 * (0x6832cc, 0x6833c6..0x6833d1; the sort 0x6827d0 goes there at 0x682835..0x68283c when +0xad is 0).
 *
 * The game. The North is CroA2a (vtable 0x969178) and the South CroA2b (0x96922c), the Prva HNL CroA1. CroA2a's
 * advance_stage 0x516060 makes only the tie-break stage of clubs level on points, which CroA2a::update_for_date 0x516360
 * starts with a stage count +0x2c of 0 (0x516385) and +0xe6 set (0x51638e). Its start_new_season frees the stage array
 * and sets +0x2c 0, +0x30 -1 and +0x4c 1 (0x515ed1..0x515f01) and set_up_rules sets +0xe6 (0x515e80). As in a season of
 * the tie of season_playoffs.c (tie_rules), the stage count of the play-offs keeps the tie-break out of the North's
 * season, and +0x4c and +0xe6 are cleared so that the season closes (League::update_for_date 0x6849e8, 0x684a1e). Clubs
 * level on points at the top of the North have their places by the table then.
 *
 * Both champions have status 5, and the chain 0x5150f0 moves the rows of status 0 and 5 up and 3 down (0x689c80), so the
 * settle takes status 5 from a champion that does not go up, in both tables, and gives a Prva HNL club that lost its tie
 * status 3. The stages sit in the North's object. The clubs of the South are another table's and the Prva HNL's a higher
 * one, as in the ties of season_playoffs.c.
 *
 * Save and load: as season_gre_po.c. The entry waits for the play-offs (season_playoffs_hold). Only a season game with
 * changing rules on. */
#include "win.h"
#include "season.h"
#include "season_change.h"
#include "season_names.h"
#include "season_cro_po.h"
#include "season_playoffs.h"
#include "season_po_plan.h"
#include "season_po_shapes.h"
#include "season_rules.h"
#include "season_shape.h"
#include "season_sizes.h"
#include "season_template.h"

#include <stdio.h>
#include <string.h>

#define VT_NORTH 0x00969178u
#define KEY_A1 0x009cf8a4u              /* the record ids of the three divisions (season_sizes_cro.c) */
#define KEY_NORTH 0x009cf8a8u
#define KEY_SOUTH 0x009cf8acu
#define COMP_OBJECTS 0x00adadfcu
#define COMP_SLOTS 0x00adadf8u

#define COMP_STAGES 0xcu
#define COMP_STAGE_COUNT 0x2cu
#define COMP_STAGE_LAST 0x30u
#define COMP_CLUBS 0x3eu
#define COMP_YEAR 0x40u
#define COMP_CLOSED 0x4cu
#define COMP_TABLE 0xb1u
#define UP 0xbeu
#define UP_PLAYOFF 0xbfu
#define DOWN_PLAYOFF 0xc0u
#define DOWN 0xc1u
#define COMP_TIE_FLAG 0xe6u
#define GAME_DATE 0x00ae2c90u
#define ROW_SIZE 0x3bu
#define ROW_STATUS 0x37u
#define ST_UP 0
#define ST_DOWN 3
#define ST_CHAMPION 5
#define ST_NONE 0xff

#define STAGES CRO_PO_TIES
#define TABLE_MAX 64
#define ENTRY_COMPS 256
#define MARGIN 2

static int readable(uint32_t p) { return p >= 0x10000u && p < 0xfff00000u; }
static int on(void) { return season_game_changes() && season_changing_rules() && season_sizes_on() && season_rules_count(); }
static int year_of(uint32_t obj) { return (int16_t)rd16(g_mem, obj + COMP_YEAR); }
static const char *name(uint32_t club) { return readable(club) ? win_str(club + 4) : "?"; }

static uint32_t league(uint32_t key)
{
    int32_t id = (int32_t)rd32(g_mem, key), slots = (int32_t)rd32(g_mem, COMP_SLOTS);
    uint32_t objects = rd32(g_mem, COMP_OBJECTS);
    uint32_t o = id >= 0 && id < slots && readable(objects) ? rd32(g_mem, objects + 4u * (uint32_t)id) : 0;
    return readable(o) ? o : 0;
}

static int form_in(int season)
{
    const SeasonRule *r = season >= 0 ? season_rules_row_of("cro_a2a", season) : NULL;
    if (!r || season_sizes_clubs("cro_a2b", season) < 2) return 0;
    return season_cro_po_form(season, r->playoffs_text);
}

/* A form with ties. */
static int ties(int f) { return f == 1 || f == 2; }

static int form_of(uint32_t obj)
{
    if (!on() || !readable(obj) || rd32(g_mem, obj) != VT_NORTH) return 0;
    int f = form_in(season_sizes_row_season(obj, "cro_a2a"));
    return ties(f) ? f : 0;
}

static int live(uint32_t obj)
{
    return form_of(obj) && (int32_t)rd32(g_mem, obj + COMP_STAGE_COUNT) == STAGES + 1 &&
           readable(rd32(g_mem, obj + COMP_STAGES));
}

int season_cro_po_unfinished(int e, int year, const char **file)
{
    uint32_t buf[ENTRY_COMPS];
    if (!on()) return 0;
    int n = season_change_entry_comps(e, buf, ENTRY_COMPS), seen = 0;
    for (int i = 0; i < n && !rt_unwinding; i++) {
        if (!form_of(buf[i]) || year_of(buf[i]) >= year) continue;
        if (live(buf[i])) {
            *file = "cro_a2a";
            return 2;
        }
        seen = 1;
    }
    return seen;
}

void season_cro_po_rules(uint32_t obj)
{
    if (!on() || !readable(obj)) return;
    const char *file = season_change_file(obj);
    int a1 = !strcmp(file, "cro_a1"), north = !strcmp(file, "cro_a2a");
    if (!a1 && !north && strcmp(file, "cro_a2b")) return;
    int season = season_sizes_row_season(obj, file), f = form_in(season);
    if (!f) return;
    if (!ties(f)) {
        const SeasonRule *r = season_rules_row_of(file, season);
        if (a1 && r && r->down >= 0) g_mem[obj + DOWN] = (uint8_t)r->down;
        if (!north && !a1) g_mem[obj + UP] = 1;      /* the South's winner, by its status 5 as before */
        return;
    }
    if (a1) {
        /* The row's direct places (the loser of a tie goes down beside them) and the places of the ties. */
        const SeasonRule *r = season_rules_row_of(file, season);
        if (r && r->down >= 0) g_mem[obj + DOWN] = (uint8_t)r->down;
        CroPoPlan plan;
        g_mem[obj + DOWN_PLAYOFF] = (uint8_t)(season_cro_po_plan(season, f, &plan) ? plan.upper_places : 0);
        return;
    }
    g_mem[obj + UP_PLAYOFF] = 1;
    season_shape_ladder(obj, season, 1);
    char text[CRO_PO_TEXT];
    if (season_cro_po_text(season, f, text)) season_shape_form(obj, season, text);
    if (!north || (int32_t)rd32(g_mem, obj + COMP_STAGE_LAST) >= 0) return;
    uint32_t arr = rd32(g_mem, obj + COMP_STAGES);
    if (!readable(arr) || (int32_t)rd32(g_mem, obj + COMP_STAGE_COUNT) != STAGES + 1) {
        arr = season_sizes_game_malloc(4u * (STAGES + 1));
        if (!arr) return;
        memset(g_mem + arr, 0, 4u * (STAGES + 1));
        wr32(g_mem, obj + COMP_STAGES, arr);
    }
    wr32(g_mem, obj + COMP_STAGE_COUNT, STAGES + 1);
    wr32(g_mem, obj + COMP_CLOSED, 0);
    wr32(g_mem, obj + COMP_TIE_FLAG, 0);
    fprintf(stderr, "recomp: cro po: %d (edition %d): form %d\n", season, year_of(obj), f);
}

/* ---- Time ---- */

static int left_days(uint32_t obj)
{
    int upd = season_playoffs_update_day(obj), wait = season_playoffs_wait_days();
    if (upd < 0) return -1;
    int today = (int16_t)rd16(g_mem, GAME_DATE), year = (int16_t)rd16(g_mem, GAME_DATE + 2), left = upd - today;
    if (left < -wait) left += season_template_year_days(year);
    return left + wait;
}

static int fits(uint32_t obj, int ties)
{
    int l = left_days(obj);
    return l >= 0 && ties * (season_po_knockout_days(2, 1, 2) + 1) + MARGIN <= l;
}

/* The table and the tie-break of level clubs are over: CroA1 and CroA2b share CroA2a::update_for_date 0x516360, which
 * clears +0xe6 when no clubs are level (0x5163e5) or makes one stage (0x516400). */
static int done(uint32_t lg)
{
    if (!season_playoffs_table_done(lg)) return 0;
    if ((int32_t)rd32(g_mem, lg + COMP_STAGE_COUNT) == 0) return rd32(g_mem, lg + COMP_TIE_FLAG) == 0;
    return (int32_t)rd32(g_mem, lg + COMP_STAGE_LAST) >= 0 && season_po_stage_done(season_po_stage_at(lg, 0));
}

/* ---- The ties ---- */

static int tie(uint32_t obj, int index, uint32_t home, uint32_t away, int legs)
{
    if (!readable(home) || !readable(away)) return 0;
    uint32_t club[2] = {home, away};
    if (!season_po_knockout_make(obj, index, club, 2, 1, legs, SEASON_PO_NAME_PLAYOFF) || rt_unwinding) return 0;
    fprintf(stderr, "recomp: cro po: %d: tie drawn in slot %d on day %d: %.40s v %.40s, %d legs\n", year_of(obj), index,
            (int16_t)rd16(g_mem, GAME_DATE), name(home), name(away), legs);
    return 1;
}

static uint32_t place(uint32_t lg, int at)
{
    uint32_t club[TABLE_MAX];
    int n = season_po_order(lg, club, TABLE_MAX);
    return !rt_unwinding && at >= 0 && at < n ? club[at] : 0;
}

static uint32_t side_club(uint32_t obj, uint32_t south, uint32_t a1, int side)
{
    uint32_t win = 0, lose = 0;
    switch (side) {
    case CRO_PO_N1: return place(obj, 0);
    case CRO_PO_S1: return place(south, 0);
    case CRO_PO_LOSER: return season_po_knockout_winners(season_po_stage_at(obj, 0), &win, &lose) ? lose : 0;
    case CRO_PO_A11: return place(a1, 10);
    default: return place(a1, 11);
    }
}

/* Builds the next ties. 1 built, 0 waits, -1 not played. */
static int build(uint32_t obj, const CroPoPlan *plan, int now)
{
    uint32_t a1 = league(KEY_A1), south = league(KEY_SOUTH);
    int first = now + 1, last = plan->together ? STAGES - 1 : first;
    if (!a1 || !south || year_of(a1) != year_of(obj) || year_of(south) != year_of(obj)) return -1;
    if (!fits(obj, plan->together ? 1 : STAGES - first)) return -1;
    for (int i = first; i <= last; i++)
        for (int s = 0; s < 2; s++) {
            int side = s ? plan->tie[i].b : plan->tie[i].a;
            uint32_t lg = side == CRO_PO_S1 ? south : side == CRO_PO_A11 || side == CRO_PO_A12 ? a1 : 0;
            if (lg && !done(lg)) return rt_unwinding ? -1 : 0;
        }
    for (int i = first; i <= last; i++) {
        uint32_t a = side_club(obj, south, a1, plan->tie[i].a), b = side_club(obj, south, a1, plan->tie[i].b);
        int swap = plan->tie[i].host;
        if (rt_unwinding || !tie(obj, i, swap ? b : a, swap ? a : b, plan->tie[i].legs)) return -1;
    }
    return 1;
}

/* The status of a club's row in a league. */
static void set_status(uint32_t lg, uint32_t club, int status)
{
    int at = lg ? season_po_row_of(lg, club) : -1;
    if (at >= 0) g_mem[rd32(g_mem, lg + COMP_TABLE) + (uint32_t)at * ROW_SIZE + ROW_STATUS] = (uint8_t)status;
}

static void settle(uint32_t obj, int f)
{
    uint32_t a1 = league(KEY_A1), t[2] = {obj, league(KEY_SOUTH)}, up[STAGES] = {0, 0}, down[STAGES] = {0, 0};
    uint32_t arr = rd32(g_mem, obj + COMP_STAGES);
    int made = (int32_t)rd32(g_mem, obj + COMP_STAGE_LAST) + 1, decided = 0, season = season_sizes_row_season(obj, "cro_a2a");
    uint32_t champion[2] = {place(obj, 0), t[1] ? place(t[1], 0) : 0};
    for (int i = 0; i < made && i < STAGES && !rt_unwinding; i++) {
        uint32_t win = 0, lose = 0;
        if (!season_po_knockout_winners(season_po_stage_at(obj, i), &win, &lose)) continue;
        int lower_won = win == champion[0] || win == champion[1];
        if (lower_won) up[i] = win;
        if (lower_won && lose != champion[0] && lose != champion[1]) down[i] = lose;
        decided = f == 1 ? made == STAGES : 1;
    }
    if (rt_unwinding) return;
    if (decided) {
        for (int k = 0; k < 2; k++) {
            if (!champion[k]) continue;
            int goes = champion[k] == up[0] || champion[k] == up[1];
            set_status(t[k], champion[k], goes ? ST_UP : ST_NONE);
        }
        for (int i = 0; i < STAGES; i++)
            if (down[i]) set_status(a1, down[i], ST_DOWN);
    }
    if (made < STAGES)                       /* the format-row check sees the ties that are not played */
        for (int k = 0; k < 2; k++)
            if (t[k]) season_shape_form(t[k], season, NULL);
    fprintf(stderr, "recomp: cro po: %d: settled, %d of %d ties: %.40s %s, %.40s %s", year_of(obj), made, STAGES,
            name(champion[0]), !decided ? "by the table" : champion[0] == up[0] || champion[0] == up[1] ? "up" : "stays", name(champion[1]),
            !decided ? "by the table" : champion[1] == up[0] || champion[1] == up[1] ? "up" : "stays");
    for (int i = 0; i < STAGES; i++)
        if (down[i]) fprintf(stderr, ", %.40s down from the Prva HNL", name(down[i]));
    fprintf(stderr, "\n");
    for (int i = 0; readable(arr) && i < STAGES + 1; i++) wr32(g_mem, arr + 4u * (uint32_t)i, 0);
    wr32(g_mem, obj + COMP_STAGE_COUNT, 0);
    wr32(g_mem, obj + COMP_STAGE_LAST, 0xffffffffu);
}

int season_cro_po_advance(uint32_t obj)
{
    CroPoPlan plan;
    if (!live(obj)) return 0;
    int f = form_of(obj), now = (int32_t)rd32(g_mem, obj + COMP_STAGE_LAST);
    if (!season_cro_po_plan(season_sizes_row_season(obj, "cro_a2a"), f, &plan)) return 0;
    int r = now >= STAGES - 1 || (plan.together && now >= 0) ? -1 : build(obj, &plan, now);
    if (rt_unwinding) return 1;
    if (r < 0 && now < STAGES - 1)
        fprintf(stderr, "recomp: cro po: %d: ties after slot %d not played (%d days to the end of the wait)\n", year_of(obj),
                now, left_days(obj));
    if (r < 0 && (int32_t)rd32(g_mem, obj + COMP_STAGE_LAST) == now) settle(obj, f);
    return 1;
}

void season_cro_po_chain(void)
{
    uint32_t north = league(KEY_NORTH);
    if (!on() || !north || ties(form_in(season_sizes_row_season(north, "cro_a2a"))) ||
        !form_in(season_sizes_row_season(north, "cro_a2a")))
        return;
    uint32_t winner = place(north, 0);
    if (rt_unwinding || !winner) return;
    set_status(north, winner, ST_NONE);
    fprintf(stderr, "recomp: cro po: %d: no play-offs, %.40s (North) stays\n", year_of(north), name(winner));
}

int season_cro_po_result(uint32_t obj, int stage)
{
    return stage >= 0 && stage != 0xff && form_of(obj) && stage <= (int32_t)rd32(g_mem, obj + COMP_STAGE_LAST);
}
