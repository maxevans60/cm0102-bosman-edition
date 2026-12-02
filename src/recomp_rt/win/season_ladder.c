/* The play-off ladder and the play-out (0.7.4 slice 2; season_ladder.h; the shape words ladder:N and playout:N of
 * docs/research/2026-12-01-format-shapes.md).
 *
 * Which divisions. A row of season_ladder_table.c names the division, the seasons of its rules rows and the form. Three
 * kinds of league class can play it:
 * - a plain league (advance_stage +0x28 the empty function 0x5a8f60, result +0x44 the base 0x686940): the wraps of
 *   season_playoffs.c call season_ladder_advance from 0x5a8f60 and pass the results to the English handler 0x576c50;
 * - EngFirst (vtable 0x969c68): EngFirst::advance_stage 0x572ff0 moves +0x30 to 0 and calls
 *   EngFirst::create_playoff_stage 0x573080 (0x57306b..0x573073), which takes the rows 3rd to 6th at fixed offsets
 *   (+0x76, +0xb1, +0xec, +0x127 of the table at 0x5730f3..0x573120) into a Cup_Stage of +0xbf clubs. The wrap of 0x573080
 *   builds the ladder in its place. Its result handler is 0x576c50 itself;
 * - ItaSerB (vtable 0x96c480): ItaSerB::set_up_rules 0x6468a0 gives no play-off places (+0xbf 0 at 0x6468f8) and its
 *   update_for_date 0x647050 builds a tie-break stage only when +0x2c is 0 (0x6470d5), setting +0x2c to 1 and calling
 *   advance_stage 0x646b20 (0x647152..0x64716a), which calls create_tiebreak_playoff_stage 0x646bb0. Here +0x2c is set
 *   at set_up_rules, so the class's tie-break check does not run in a ladder season and League::update_for_date
 *   0x6847c0 calls advance_stage on the day the table is complete (0x6849d1..0x6849e3). The wrap of 0x646bb0 builds the
 *   ladder; the wrap of the result handler 0x646e70 passes the stage results to 0x576c50 (0x646e70 moves a tie-break
 *   winner above its opponent, 0x646ead..). Serie B played no tie-break match from 2005/06 (head-to-head,
 *   season_sizes_ita.c); in 2004/05 a ladder season has none either (lead decision of slice 2).
 * A nation slice whose class has its own play-off code wraps that class's stage builder and result handler the same way,
 * with season_ladder_build and season_ladder_to_english (season_ladder.h), and adds its vtable to ladder_class.
 *
 * The places. After set_up_rules (season_playoffs_rules calls season_ladder_rules first): +0xbe the places above the
 * ladder, +0xbf its clubs, and with a play-out +0xc0 2 and +0xc1 the direct relegation places, so that League::
 * update_positions_and_status 0x684cd0 gives the ladder rows status 1, the play-out rows status 2 and the direct places
 * status 0 and 3 (0x684e11..0x684ef5, 0x685149..0x68525e). The stage count +0x2c is 1, or 2 with a play-out, with no
 * stage yet (+0x30 -1). Only when the division above relegates the direct places and one more (balanced, as the
 * play-off of four): else the class keeps its places. The places and +0x2c, +0x30 are in the save (League save
 * 0x6891c0 writes stages 0 to +0x30 at 0x689908..0x6899f7; load 0x688e44..0x688e5b allocates +0x2c slots), so a
 * loaded game keeps the ladder; every test below reads the rules and the places again, and keeps no state of its own.
 *
 * The stages. On the day the table is complete: the ladder is a Cup_Stage (0x522e00) of the rounds of
 * season_ladder_plan, built from EngFirst's round table (EngFirst::create_schedule 0x571980 stage 0: two-leg
 * semi-finals and a one-match final; it reads only the year +0x40 of the league, so any league can ask it): a round of
 * two legs copies the semi-final row, a round of one match the final row. Its fields: +0x07 the round's name (120, 130,
 * 150 as the play-off of six), +0x18 clubs, +0x1a ties, +0x1c new clubs, +0x1e their first list slot, +0x0d the match
 * flags with the fixed pairs bit 0x200 (Cup::draw_round 0x51c410 then skips the draw 0x51e220 at 0x51c5e4..0x51c5f1),
 * +0x0b without bits 0x01 and 0x08 (no home swap of Cup::set_home_teams_for_round 0x51e870 at 0x51e8b7, 0x51e9c7), +0x0f
 * the flags that 0x51a6b3 ORs into a second leg (0x521d76). The play-out is a second Cup_Stage of one two-leg round.
 * Both are in the stage array, and +0x30 is the last one: the league closes its season when all are complete
 * (0x6849b3..0x6849cf). A stage's id (the eighth argument of 0x522e00, kept at +0x44; ItaSerC1a::create_playoff_stages
 * 0x64ba70 gives its play-out 1 at 0x64bca6) is its slot in the array: each fixture carries it (+0x42, 0x51cd2d) and
 * League +0x04 0x685d30 finds the stage by it (0x685dd0..0x685dec, box league.cpp 3214 when it is past +0x30). So the
 * play-out alone, when the ladder is not held, has id 0.
 *
 * The ties. Before Cup::draw_round builds a round, season_ladder_draw_round writes its ties by table place (the stage
 * does not keep the list order, season_playoffs.c item 273): the round's sides in seed order (new clubs by place, then
 * the winners by the tie they won) and seed i v seed 2k - 1 - i. A two-leg tie has the lower place at home first, so the
 * higher place has the second leg; a one-match tie is at the higher place, a final as its row says.
 *
 * Level ties. Extra time and penalties: the rows' flags (3). The higher place goes through: two legs, +0x0f 0x800 | 0x4
 * (no extra time, no penalties, no away goals), so the tie code 0x51f2f0 sends the second leg's home side through on a
 * level aggregate (0x51f64c..0x51f670, before the extra time test at 0x51f696); one match, +0x0d 0x800, which
 * Cup::create_tie_fixtures turns into 0x800 (the home side through) when the home slot's list byte +4 is below the away
 * slot's, else 0x1000 (the away side through) (0x51cd87..0x51cdce): the draw writes each slot's table place there.
 * Extra time, then the higher place, one match: +0x0d 0x800 | 0x2; create_tie_fixtures drops the 0x2 and
 * season_ladder_fixture puts it back on the fixture. The engine plays extra time on 0x2 (0x6bd930) and the one-match
 * code tests extra time (0x51c10f..0x51c174) before 0x800 (0x51c323). Two legs: the tie code tests 0x800 on the
 * 90-minute aggregate (0x51f4a0..0x51f4be, 0x51f621..0x51f670) before extra time (0x51f696), so 0x800 cannot be in the
 * second leg. +0x0f is 0x2 | 0x4 (extra time, no away goals, no penalties): a tie level after extra time comes back
 * undecided (4, 0x51f74c..0x51f875), and season_ladder_tie_result (the wrap of 0x51f2f0) sends the second leg's home
 * side, the higher place, through as 0x800 does (+0x3d 8, result 1, 0x51f65d..0x51f664). The round's +0x11 0x800 marks
 * such a round (+0x11 is read only for the extra match after such a tie, 0x51ac80, which this hook replaces). The flags
 * come from season_ladder_round_flags (season_ladder_plan.c, unit-tested).
 *
 * Re-seeding (a row's reseed): each round pairs its clubs by their own places, the highest left v the lowest left (the
 * Championship's semi-finals from 2026/27). Else a preliminary winner takes the seed of its tie (a fixed bracket).
 *
 * Results. Stage results reach the English handler 0x576c50: code 1 (the final's winner) gives the row status 0 at
 * 0x576d9e, so the chain 0x689c80 moves it up. A result of a club of the play-out goes to play-out code here: the
 * loser's row gets status 3 and goes down with the direct places.
 *
 * The points gap and no time. When the gap rule holds, or the ladder cannot end before its season change can wait
 * (season_playoffs_hold, 60 days), the first club goes up (status 0) and the play-out loser down (status 3), with no
 * stage, as the nearest form of the play-off of four.
 *
 * One tie with the division above (a row with upper_tie; Serie B 2003/04, item P08 of 0.7.4 slice 9b). In place of a
 * ladder the club of first_place (+0xbf 1) plays one tie of two legs with the play-off club of the division above
 * (season_playoffs.c, TIE_PAIRS: the division above gets +0xc0 1 there). Its stage is slot 0, the play-out slot 1. The
 * tie waits for the division above (its table and its own tie-break stage, season_playoffs_upper_tie): until then
 * build gives no stage and puts +0x30 back to -1, so League::update_for_date calls advance_stage again the next day
 * (0x6849d1..0x6849e3: while +0x30 < +0x2c - 1). The list is the upper club, then the lower club: a fixed pair (0x200)
 * is list slot 0 at home first, the Serie A club as in 2004. Its winner gets code 1 in the English handler: a club of
 * this division goes up (status 0 at 0x576d9e), and then the upper club goes down (season_playoffs_upper_tie_won). A
 * tie that is not held (no time, no club) moves nobody: the direct places alone move. Only with the league sizes on
 * (the tie's condition in season_playoffs.c): Serie A grows from 18 to 20 that season.
 *
 * The rule of level points (a row's level_points, Serie B from 2015/16): at the draw of a two-leg final or play-out,
 * when its two clubs ended level on points, the round's deciding flags (+0x0f, which 0x51a6b3 ORs into the second leg
 * when it is made, 0x521d76) become extra time and penalties with no away goals (season_ladder_points_decide).
 *
 * The base game and RECOMP_SEASON_CODE=off: season_playoffs_on is 0, so no division is marked and every wrap passes to
 * the original. */
#include "win.h"
#include "season.h"
#include "season_change.h"
#include "season_ladder.h"
#include "season_playoffs.h"
#include "season_rules.h"
#include "season_shape.h"
#include "season_sizes.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define F_EMPTY 0x005a8f60u             /* advance_stage of the classes with no stages */
#define F_BASE_RESULT 0x00686940u       /* League +0x44, base */
#define F_ENG_RESULT 0x00576c50u        /* EngFirst +0x44 */
#define F_ENG_ROUNDS 0x00571980u        /* EngFirst::create_schedule, thiscall (stage, &rounds, &name, flag) */
#define F_CUP_STAGE 0x00522e00u         /* Cup_Stage::Cup_Stage, thiscall, 15 arguments */
#define F_SET_UP_ROUND 0x0051c800u      /* Cup::set_up_round, thiscall (round) */
#define F_MALLOC 0x00944e46u
#define F_FREE 0x009452cau
#define F_NEW 0x00944cf1u
#define VT_ENG_FIRST 0x00969c68u        /* EngFirst::EngFirst 0x5716c7 */
#define VT_ITA_SER_B 0x0096c480u        /* ItaSerB::ItaSerB 0x645857 */

#define GAME_DATE 0x00ae2c90u
#define COMP_OBJECTS 0x00adadfcu
#define COMP_SLOTS 0x00adadf8u
#define COMP_RECORD 4u
#define COMP_STAGES 0xcu
#define COMP_STAGE_COUNT 0x2cu
#define COMP_STAGE_NOW 0x30u
#define COMP_CLOSED 0x4cu               /* s32, 0 until League::update_for_date closes the season (0x6849e8) */
#define COMP_TIE_CHECK 0xe6u            /* s32, ItaSerB's tie-break check (0x6470e6) */
#define COMP_CLUBS 0x3eu
#define COMP_YEAR 0x40u
#define COMP_TABLE 0xb1u
#define ROW_SIZE 0x3bu
#define ROW_POINTS 0x19u                /* s16 (ItaSerB::update_for_date compares it at 0x647119..0x64711d) */
#define ROW_STATUS 0x37u
#define UP 0xbeu
#define UP_PLAYOFF 0xbfu
#define DOWN_PLAYOFF 0xc0u
#define DOWN 0xc1u
#define STATUS_UP 0
#define STATUS_DOWN 3

#define ROUND_SIZE 0x68u
#define CUP_ROUNDS 0xa3u                /* the round table of a Cup */
#define CUP_LIST 0xa7u                  /* the list, 6 bytes a slot: club +0, byte +4 */
#define CUP_TIES 0xadu                  /* one block of ties per round, 0x35 bytes a tie */
#define CUP_ROUND_COUNT 0x3cu
#define TIE_SIZE 0x35u
#define TIE_BUILT 0x34u
#define WAIT_DAYS 60                    /* season_playoffs.c: the longest wait of a season change */

#define FLAG_ET 0x0002u
#define FLAG_FIXED 0x0200u
#define FLAG_HOME_THROUGH 0x0800u
#define FLAG_AWAY_THROUGH 0x1000u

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

static uint32_t game_malloc(uint32_t size)
{
    uint32_t a[1] = {size};
    uint32_t p = call_cdecl(F_MALLOC, 1, a);
    if (!rt_unwinding && readable(p)) memset(g_mem + p, 0, size);
    return rt_unwinding || !readable(p) ? 0 : p;
}

static void game_free(uint32_t p)
{
    uint32_t a[1] = {p};
    if (readable(p) && !rt_unwinding) call_cdecl(F_FREE, 1, a);
}

/* The classes that can play a ladder: 1 plain, 2 EngFirst, 3 ItaSerB, 0 none. */
static int ladder_class(uint32_t obj)
{
    if (!readable(obj)) return 0;
    uint32_t vt = rd32(g_mem, obj);
    if (vt == VT_ENG_FIRST) return 2;
    if (vt == VT_ITA_SER_B) return 3;
    return readable(vt) && rd32(g_mem, vt + 0x28) == F_EMPTY && rd32(g_mem, vt + 0x44) == F_BASE_RESULT ? 1 : 0;
}

/* The ladder of a league this season, or NULL. */
static const SeasonLadder *ladder_now(uint32_t obj)
{
    if (!season_playoffs_on() || !ladder_class(obj)) return NULL;
    const char *file = season_change_file(obj);
    if (!file || file[0] == '?') return NULL;
    return season_ladder_find(file, season_playoffs_season_now(obj, file));
}

static int places_set(uint32_t obj, const SeasonLadder *l)
{
    if ((int8_t)g_mem[obj + UP] != l->first_place - 1 || (int8_t)g_mem[obj + UP_PLAYOFF] != l->clubs) return 0;
    return l->playout_direct <= 0 ||
           ((int8_t)g_mem[obj + DOWN_PLAYOFF] == 2 && (int8_t)g_mem[obj + DOWN] == l->playout_direct);
}

int season_ladder_marked(uint32_t obj)
{
    const SeasonLadder *l = ladder_now(obj);
    return l && (int32_t)rd32(g_mem, obj + COMP_STAGE_COUNT) >= 1 && places_set(obj, l);
}

/* ---- The places of each season ---- */

int season_ladder_rules(uint32_t obj)
{
    int cls = ladder_class(obj);
    if (!season_playoffs_on() || !cls) return 0;
    const char *file = season_change_file(obj);
    const SeasonLadder *l = ladder_now(obj);
    int direct = l ? l->first_place - 1 : 0;
    /* A ladder: the division above relegates the direct places and one more. One tie with the division above: the
     * tie's rows and the league sizes (season_playoffs_upper_tie_shape). */
    /* X19: J1 of 2023 sends 1 down and takes 3 up, as it grows from 18 to 20 clubs (season_places_jap_grows, the same
     * exception as the play-off of four in season_playoffs_rules; the size step moves each club on its own). */
    int fits = l && (l->upper_tie ? season_playoffs_upper_tie_shape(obj) :
                     season_playoffs_balanced(obj, direct) ||
                         (!strcmp(file, "jap_j2") && season_changing_rules() &&
                          season_places_jap_grows(season_playoffs_season_now(obj, file), direct)));
    if (rt_unwinding) return 0;
    if (!fits) {
        /* At a new game the constructors run before the object table is filled, so no division above is found;
         * the new_game pass of season_sizes.c runs the rules again. */
        if (l && !season_change_is_creating())
            fprintf(stderr, l->upper_tie ? "recomp: ladder: %s %d: no tie with the division above (its rows or the "
                                           "league sizes), place %d stays\n"
                                         : "recomp: ladder: %s %d: the division above does not relegate %d, no ladder\n",
                    file, (int16_t)rd16(g_mem, obj + COMP_YEAR), direct + 1);
        /* A plain league after a season of a ladder and a play-out (the row of the season before; with changing rules
         * off the row stays): its two stages go. The row decides, not the count: other leagues of this class test hold
         * two stages of their own. ArgPrm (vtable 0x967324: +0x28 0x5a8f60, +0x44 0x686940) has the Clausura and the
         * aggregate table (+0x2c 2 at 0x4042c1, +0x30 1 at 0x405c24 in create_stages 0x405950). With +0x30 -1 its
         * add_result 0x405c50, which gives each result to the aggregate table too (match +0x42 1 at 0x405c7a), stops on
         * the box of league.cpp 3214 (1 past +0x30: 0x685ddb..0x685de3; open item 309). No plain league has a row with a
         * play-out yet. */
        const SeasonLadder *before = !season_changing_rules() ? l :
                                     season_ladder_find(file, season_playoffs_season_now(obj, file) - 1);
        if (cls == 1 && !season_change_is_creating() && before && before->playout_direct > 0 &&
            (int32_t)rd32(g_mem, obj + COMP_STAGE_COUNT) == 2) {
            uint32_t a = rd32(g_mem, obj + COMP_STAGES);
            if (readable(a)) wr32(g_mem, a, 0), wr32(g_mem, a + 4, 0);
            wr32(g_mem, obj + COMP_STAGE_NOW, 0xffffffffu);
            wr32(g_mem, obj + COMP_STAGE_COUNT, 0);
        }
        /* EngFirst keeps one stage from its constructor (+0x2c 1 at 0x5716ed); a season whose ladder was not held
         * (stages 0) gets it back. */
        if (cls == 2 && (int32_t)rd32(g_mem, obj + COMP_STAGE_COUNT) == 0 && readable(rd32(g_mem, obj + COMP_STAGES)))
            wr32(g_mem, obj + COMP_STAGE_COUNT, 1);
        /* A plain league goes on to the play-off of four or six (season_playoffs.c); a class of its own keeps its own. */
        return 0;
    }
    int stages = l->playout_direct > 0 ? 2 : 1;
    uint32_t arr = rd32(g_mem, obj + COMP_STAGES);
    /* An array holds at least +0x2c slots: the load allocates +0x2c x 4 (0x688e4b), EngFirst's constructor 4 with +0x2c
     * 1 (0x5716ed..0x5716fe), and this code `stages` x 4. A new array only when that is too few (or there is none). The
     * old one stays: EngFirst::start_new_season deleted its stages already (0x572e76..0x572e8c), and a free here could
     * free a block that the class frees too. The second run at a new game (sizes_new_game) reuses the first's. */
    if (!readable(arr) || (int32_t)rd32(g_mem, obj + COMP_STAGE_COUNT) < stages) {
        arr = game_malloc(4u * (uint32_t)stages);
        if (!arr) return 0;
        wr32(g_mem, obj + COMP_STAGES, arr);
    }
    for (int i = 0; i < stages; i++) wr32(g_mem, arr + 4u * (uint32_t)i, 0);
    wr32(g_mem, obj + COMP_STAGE_NOW, 0xffffffffu);
    wr32(g_mem, obj + COMP_STAGE_COUNT, (uint32_t)stages);
    g_mem[obj + UP] = (uint8_t)direct;
    g_mem[obj + UP_PLAYOFF] = (uint8_t)l->clubs;
    if (l->playout_direct > 0) {
        g_mem[obj + DOWN_PLAYOFF] = 2;
        g_mem[obj + DOWN] = (uint8_t)l->playout_direct;
    }
    /* ItaSerB holds its season open for its tie-break check: start_new_season sets +0x4c (0x6469c1), set_up_rules sets
     * +0xe6 (0x6468a4, 0x646940), and only the check clears them, with stage count 0 (0x6470d5, 0x6470fb,
     * 0x64717f..0x647185). The ladder's stage count skips the check, so the season closes as a plain league's does
     * (League::update_for_date 0x6849e8 needs +0x4c 0; with +0xe6 set the close shows an error box, 0x684a1e). With
     * +0xe6 0 the check does not run either when no stage is built (stage count 0 again, 0x6470e6). As CroA2a in
     * season_playoffs.c. */
    if (cls == 3) {
        wr32(g_mem, obj + COMP_CLOSED, 0);
        wr32(g_mem, obj + COMP_TIE_CHECK, 0);
    }
    int season = season_sizes_row_season(obj, file);
    season_shape_ladder(obj, season, l->clubs);
    if (!strcmp(file, "jap_j2")) {      /* slice 19b: the form of Japan's rows (tools/seasons/play_off_forms.tsv) */
        char form[40];
        snprintf(form, sizeof form, "%d-%d,semi%d%c,final%s%c", l->first_place, l->first_place + l->clubs - 1, l->semi_legs,
                 "pre"[l->level_semi], l->final_at == LADDER_NEUTRAL ? "N" : l->final_at == LADDER_AT_HIGHER ? "H" :
                 l->final_at == LADDER_AT_LOWER ? "L" : "2", "pre"[l->level_final]);
        season_shape_form(obj, season, form);
    }
    if (l->playout_direct > 0) season_shape_playout(obj, season, 2);
    if (l->upper_tie)
        fprintf(stderr, "recomp: ladder: %s %d: place %d plays one tie with the division above%s\n", file,
                (int16_t)rd16(g_mem, obj + COMP_YEAR), l->first_place, l->playout_direct > 0 ? ", a play-out" : "");
    else
        fprintf(stderr, "recomp: ladder: %s %d: places %d to %d%s\n", file, (int16_t)rd16(g_mem, obj + COMP_YEAR),
                l->first_place, l->first_place + l->clubs - 1, l->playout_direct > 0 ? ", a play-out" : "");
    return 1;
}

/* ---- The stages ---- */

static uint32_t row_club(uint32_t obj, int index)
{
    uint32_t table = rd32(g_mem, obj + COMP_TABLE);
    int n = (int16_t)rd16(g_mem, obj + COMP_CLUBS);
    if (!readable(table) || index < 0 || index >= n) return 0;
    return rd32(g_mem, table + (uint32_t)index * ROW_SIZE);
}

static int row_points(uint32_t obj, int index)
{
    uint32_t table = rd32(g_mem, obj + COMP_TABLE);
    if (!readable(table) || index < 0 || index >= (int16_t)rd16(g_mem, obj + COMP_CLUBS)) return 0;
    return (int16_t)rd16(g_mem, table + (uint32_t)index * ROW_SIZE + ROW_POINTS);
}

static void set_status(uint32_t obj, int index, int status)
{
    uint32_t table = rd32(g_mem, obj + COMP_TABLE);
    if (readable(table) && index >= 0 && index < (int16_t)rd16(g_mem, obj + COMP_CLUBS))
        g_mem[table + (uint32_t)index * ROW_SIZE + ROW_STATUS] = (uint8_t)status;
}

/* The table place (1 the top) of a club, 0 when not found. */
static int place_of(uint32_t obj, uint32_t club)
{
    int n = (int16_t)rd16(g_mem, obj + COMP_CLUBS);
    for (int i = 0; club && i < n && i < 64; i++)
        if (row_club(obj, i) == club) return i + 1;
    return 0;
}

static int round_legs(const SeasonLadder *l, int type)
{
    if (type == LADDER_ROUND_PRE) return 1;
    if (type == LADDER_ROUND_SEMI) return l->semi_legs == 2 ? 2 : 1;
    return l->final_at == LADDER_TWO_LEGS ? 2 : 1;
}

static int round_level(const SeasonLadder *l, int type)
{
    return type == LADDER_ROUND_PRE ? l->level_pre : type == LADDER_ROUND_SEMI ? l->level_semi : l->level_final;
}

/* EngFirst's round table of stage 0 (two rows: two-leg semi-finals, a one-match final), or 0. */
static uint32_t eng_rounds(uint32_t obj)
{
    uint32_t outs = game_malloc(8);
    if (!outs) return 0;
    uint32_t ra[4] = {0, outs, outs + 4, 0};
    uint32_t eng = call_this(F_ENG_ROUNDS, obj, 4, ra);
    int n = (int16_t)rd16(g_mem, outs);
    game_free(outs);
    if (rt_unwinding) return 0;
    if (!readable(eng) || n != 2) {
        game_free(eng);
        return 0;
    }
    return eng;
}

/* Writes round r of a stage's table from EngFirst's rows: legs 2 from the semi-final row, 1 from the final row. */
static void write_round(uint32_t t, uint32_t eng, int r, int id, int clubs, int ties, int add, int from, int legs,
                        int level, int fixed)
{
    uint32_t src = legs == 2 ? eng : eng + ROUND_SIZE;
    memcpy(g_mem + t, g_mem + src, ROUND_SIZE);
    wr16(g_mem, t + 0x07, (uint16_t)id);
    wr16(g_mem, t + 0x09, (uint16_t)r);
    wr16(g_mem, t + 0x18, (uint16_t)clubs);
    wr16(g_mem, t + 0x1a, (uint16_t)ties);
    wr16(g_mem, t + 0x1c, (uint16_t)add);
    wr16(g_mem, t + 0x1e, (uint16_t)from);
    unsigned first, decide, extra;
    season_ladder_round_flags(level, legs, rd16(g_mem, t + 0x0d) & ~FLAG_FIXED, rd16(g_mem, t + 0x0f), &first, &decide,
                              &extra);
    wr16(g_mem, t + 0x0d, (uint16_t)(fixed ? first | FLAG_FIXED : first));
    wr16(g_mem, t + 0x0f, (uint16_t)decide);
    wr16(g_mem, t + 0x11, (uint16_t)extra);      /* the template's +0x11 can hold heap bytes (season_ties.c) */
    if (fixed) g_mem[t + 0x0b] &= (uint8_t)~0x09u;
}

/* The days of a stage: the first draw on day 1 and the first match on day 3 after the table, each later round drawn the
 * day after the last match before it and played 3 days after that draw; a second leg season_ladder_leg_gap days after
 * the first (`gap`, EngFirst's, or the row's final_gap for a two-leg final). Gives the day of the last match. With
 * table, writes the dates and the gap of each round of two legs (+0x22, the days from the first leg to the second:
 * Cup::create_tie_fixtures dates the second leg so, 0x51d13c..0x51d175). */
static int stage_days(uint32_t table, const SeasonLadderPlan *p, const SeasonLadder *l, int gap, uint32_t year)
{
    int last = 0;
    for (int r = 0; r < p->rounds && !rt_unwinding; r++) {
        int draw = last + 1, match = r == 0 ? 3 : last + 4, legs = round_legs(l, p->type[r]);
        int final = p->type[r] == LADDER_ROUND_FINAL, neutral = final && l->final_at == LADDER_NEUTRAL;
        int days = legs == 2 ? season_ladder_leg_gap(l, p->type[r], gap) : 0;
        if (table) {
            season_playoffs_round_dates(table, r, draw, match, final ? 2 : 1, neutral ? 4 : 0, year);
            if (legs == 2 && !rt_unwinding) g_mem[table + (uint32_t)r * ROUND_SIZE + 0x22] = (uint8_t)days;
        }
        last = match + days;
    }
    return last;
}

/* A new Cup_Stage of the league, or 0. */
static uint32_t new_stage(uint32_t obj, int clubs, uint32_t list, int rounds, uint32_t table, uint32_t year,
                          uint32_t id)
{
    uint32_t sz[1] = {0xb2};
    uint32_t stage = call_cdecl(F_NEW, 1, sz);
    if (rt_unwinding || !readable(stage)) return 0;
    uint32_t args[15] = {obj, (uint32_t)clubs, list, (uint32_t)rounds, rd32(g_mem, obj + COMP_RECORD), table, year, id,
                         1, 0xa0, 0x14, 0, 0, 0, 0};    /* as EngFirst 0x573180..0x573189 and ItaSerC1a 0x64bca6 */
    call_this(F_CUP_STAGE, stage, 15, args);
    return rt_unwinding ? 0 : stage;
}

/* The ladder's stage of the clubs of rows[0..n-1] (in place order), or 0. */
static uint32_t make_ladder(uint32_t obj, const SeasonLadder *l, const int *rows, int n, uint32_t eng, int gap,
                            uint32_t year)
{
    SeasonLadderPlan p;
    if (!season_ladder_plan(n, &p)) return 0;
    uint32_t table = game_malloc((uint32_t)p.rounds * ROUND_SIZE);
    if (!table) return 0;
    static const int id[3] = {120, 130, 150};
    for (int r = 0; r < p.rounds; r++) {
        int final = p.type[r] == LADDER_ROUND_FINAL;
        write_round(table + (uint32_t)r * ROUND_SIZE, eng, r, id[p.type[r]], p.clubs[r], p.ties[r], p.add[r],
                    p.from[r], round_legs(l, p.type[r]), round_level(l, p.type[r]),
                    !(final && l->final_at == LADDER_NEUTRAL));
    }
    stage_days(table, &p, l, gap, year);
    uint32_t list = rt_unwinding ? 0 : game_malloc(4u * (uint32_t)n);
    if (!list) {
        game_free(table);
        return 0;
    }
    for (int i = 0; i < n; i++) wr32(g_mem, list + 4u * (uint32_t)i, row_club(obj, rows[p.order[i]]));
    uint32_t stage = new_stage(obj, n, list, p.rounds, table, year, 0);
    game_free(list);
    game_free(table);
    return stage;
}

/* The play-out's stage: one round of two legs, the lower place at home first. */
static uint32_t make_playout(uint32_t obj, int high, int low, uint32_t eng, uint32_t year, uint32_t id)
{
    uint32_t table = game_malloc(ROUND_SIZE);
    if (!table) return 0;
    write_round(table, eng, 0, 150, 2, 1, 2, 0, 2, LADDER_HIGHER_PLACE, 1);
    season_playoffs_round_dates(table, 0, 1, 3, 2, 0, year);
    uint32_t list = rt_unwinding ? 0 : game_malloc(8);
    if (!list) {
        game_free(table);
        return 0;
    }
    wr32(g_mem, list, row_club(obj, low));
    wr32(g_mem, list + 4, row_club(obj, high));
    uint32_t stage = new_stage(obj, 2, list, 1, table, year, id);
    game_free(list);
    game_free(table);
    return stage;
}

/* The tie with the division above: one round of two legs, list slot 0 (the club of the division above) at home first
 * (fixed pairs), the round's id 150 so that the winner gets code 1 (as build_tie of season_playoffs.c). */
static uint32_t make_tie(uint32_t obj, const SeasonLadder *l, uint32_t upper_club, int row, uint32_t eng,
                         uint32_t year)
{
    uint32_t table = game_malloc(ROUND_SIZE);
    if (!table) return 0;
    write_round(table, eng, 0, 150, 2, 1, 2, 0, 2, l->level_final, 1);
    season_playoffs_round_dates(table, 0, 1, 3, 2, 0, year);
    uint32_t list = rt_unwinding ? 0 : game_malloc(8);
    if (!list) {
        game_free(table);
        return 0;
    }
    wr32(g_mem, list, upper_club);
    wr32(g_mem, list + 4, row_club(obj, row));
    uint32_t stage = new_stage(obj, 2, list, 1, table, year, 0);
    game_free(list);
    game_free(table);
    return stage;
}

/* Builds the stages of a marked league on the day its table is complete. The caller is advance_stage: a plain league
 * comes with +0x30 -1, EngFirst and ItaSerB with +0x30 0 (their advance_stage moved it, 0x57306b, 0x646b20). */
static void build(uint32_t obj)
{
    const SeasonLadder *l = ladder_now(obj);
    const char *file = season_change_file(obj);
    uint32_t year = (uint32_t)(int16_t)rd16(g_mem, obj + COMP_YEAR), arr = rd32(g_mem, obj + COMP_STAGES);
    int count = (int16_t)rd16(g_mem, obj + COMP_CLUBS), first = (int8_t)g_mem[obj + UP];
    int rows[SEASON_LADDER_MAX], n = 0, held = 1, k = 0;
    if (l) n = season_playoffs_rows(obj, first, rows, l->clubs);
    if (rt_unwinding) return;
    if (!l || n < 1 || !readable(arr)) {
        fprintf(stderr, "recomp: ladder: %s %u: no ladder or no clubs\n", file, year);
        wr32(g_mem, obj + COMP_STAGE_COUNT, 0);
        wr32(g_mem, obj + COMP_STAGE_NOW, 0xffffffffu);
        return;
    }
    if (n < 2) held = 0;
    /* One tie with the division above in place of a ladder: wait while the division above plays and the tie can still
     * end in time (as build_tie of season_playoffs.c, 10 days). */
    uint32_t upper_club = 0;
    int tie = 0, left = season_playoffs_days_left(obj);
    if (l->upper_tie) {
        held = 0;
        tie = season_playoffs_upper_tie(obj, &upper_club);
        if (rt_unwinding) return;
        if (tie < 0 && left >= 0 && 10 <= left + WAIT_DAYS) {
            if (ladder_class(obj) != 1) wr32(g_mem, obj + COMP_STAGE_NOW, 0xffffffffu);
            return;
        }
        tie = tie > 0;
    }
    if (held && l->gap > 0 && row_points(obj, rows[0]) - row_points(obj, rows[1]) > l->gap) {
        fprintf(stderr, "recomp: ladder: %s %u: place %d leads place %d by %d points (over %d), no play-off\n", file,
                year, rows[0] + 1, rows[1] + 1, row_points(obj, rows[0]) - row_points(obj, rows[1]), l->gap);
        held = 0;
    }
    if (held && l->window > 0) {
        int m = 1;
        while (m < n && row_points(obj, rows[0]) - row_points(obj, rows[m]) <= l->window) m++;
        if (m < n)
            fprintf(stderr, "recomp: ladder: %s %u: %d clubs within %d points of place %d\n", file, year, m, l->window,
                    rows[0] + 1);
        n = m;
        if (n < 2) held = 0;
    }
    int po = l->playout_direct > 0, high = count - l->playout_direct - 2, low = high + 1;
    /* Not over the ladder's rows: playoff_rows can pass a reserve side and reach a lower row. */
    if (po && (high <= first + l->clubs - 1 || high <= rows[n - 1] || low >= count)) po = 0;
    if (po && l->playout_gap >= 0 && row_points(obj, high) - row_points(obj, low) > l->playout_gap) {
        fprintf(stderr, "recomp: ladder: %s %u: place %d leads place %d by %d points (over %d), no play-out, place %d "
                        "goes down\n", file, year, high + 1, low + 1, row_points(obj, high) - row_points(obj, low),
                l->playout_gap, low + 1);
        set_status(obj, low, STATUS_DOWN);
        po = 0;
    }
    uint32_t eng = held || po || tie ? eng_rounds(obj) : 0;
    if (rt_unwinding) return;
    int gap = eng ? g_mem[eng + 0x22] : 0;     /* the days between the legs of EngFirst's semi-finals */
    SeasonLadderPlan p;
    season_ladder_plan(n, &p);
    int span = held ? stage_days(0, &p, l, gap, year) : 0;
    if ((po || tie) && span < 3 + gap) span = 3 + gap;
    if ((held || po || tie) && (!eng || left < 0 || span > left + WAIT_DAYS)) {
        fprintf(stderr, "recomp: ladder: %s %u: %d days to the season change, %d needed (or no round table), no "
                        "play-off\n", file, year, left, span);
        held = 0;
        tie = 0;
        if (po) set_status(obj, low, STATUS_DOWN);
        po = 0;
    }
    if (held) {
        uint32_t s = make_ladder(obj, l, rows, n, eng, gap, year);
        if (rt_unwinding) return;
        if (s) wr32(g_mem, arr + 4u * (uint32_t)k++, s);
        else held = 0;
    }
    if (tie) {
        uint32_t s = make_tie(obj, l, upper_club, rows[0], eng, year);
        if (rt_unwinding) return;
        if (s) wr32(g_mem, arr + 4u * (uint32_t)k++, s);
        else tie = 0;
    }
    if (l->upper_tie && !tie)
        fprintf(stderr, "recomp: ladder: %s %u: no tie with the division above, place %d stays\n", file, year,
                rows[0] + 1);
    if (!held && !l->upper_tie) {
        fprintf(stderr, "recomp: ladder: %s %u: place %d goes up\n", file, year, rows[0] + 1);
        set_status(obj, rows[0], STATUS_UP);
    }
    if (po) {
        uint32_t s = make_playout(obj, high, low, eng, year, (uint32_t)k);
        if (rt_unwinding) return;
        if (s) wr32(g_mem, arr + 4u * (uint32_t)k++, s);
        else set_status(obj, low, STATUS_DOWN), po = 0;
    }
    game_free(eng);
    /* Only now: the save reads stages[0..+0x30] (0x689918). No stage: the season closes as with no play-off. */
    wr32(g_mem, obj + COMP_STAGE_COUNT, (uint32_t)k);
    wr32(g_mem, obj + COMP_STAGE_NOW, (uint32_t)(k - 1));
    for (int i = 0; i < k && !rt_unwinding; i++) {
        uint32_t r0[1] = {0};
        call_this(F_SET_UP_ROUND, rd32(g_mem, arr + 4u * (uint32_t)i), 1, r0);
    }
    if (rt_unwinding) return;
    if (held)
        fprintf(stderr, "recomp: ladder: %s %u: play-off of places %d to %d drawn on day %d, %d rounds, the last match "
                        "on day %d after the table\n", file, year, rows[0] + 1, rows[n - 1] + 1,
                (int16_t)rd16(g_mem, GAME_DATE), p.rounds, span);
    if (tie)
        fprintf(stderr, "recomp: ladder: %s %u: tie of place %d (%.40s) with %.40s of the division above drawn on day "
                        "%d, two legs\n", file, year, rows[0] + 1, win_str(row_club(obj, rows[0]) + 4),
                win_str(upper_club + 4), (int16_t)rd16(g_mem, GAME_DATE));
    if (po)
        fprintf(stderr, "recomp: ladder: %s %u: play-out of places %d and %d drawn on day %d\n", file, year, high + 1,
                low + 1, (int16_t)rd16(g_mem, GAME_DATE));
}

int season_ladder_advance(uint32_t obj)
{
    if (ladder_class(obj) != 1 || !season_ladder_marked(obj)) return 0;
    if ((int32_t)rd32(g_mem, obj + COMP_STAGE_NOW) == -1 && readable(rd32(g_mem, obj + COMP_STAGES))) build(obj);
    return 1;
}

int season_ladder_build(uint32_t obj)
{
    if (!ladder_class(obj) || !season_ladder_marked(obj)) return 0;
    build(obj);
    return 1;
}

int season_ladder_to_english(uint32_t obj, int stage)
{
    return (stage & 0xff) != 0xff && season_ladder_marked(obj);
}

/* EngFirst::create_playoff_stage 0x573080, thiscall () ret 0: the ladder in a ladder season. */
void o_00573080(void);
RT_WRAP(00573080, ladder_eng_first)
{
    uint32_t obj = cpu.ecx;
    if (season_ladder_build(obj)) {
        if (!rt_unwinding) rt_ret_stdcall(0, 0);
        return;
    }
    o_00573080();
}

/* ItaSerB::create_tiebreak_playoff_stage 0x646bb0, thiscall () ret 0: the ladder in a ladder season. */
void o_00646bb0(void);
RT_WRAP(00646bb0, ladder_ita_ser_b)
{
    uint32_t obj = cpu.ecx;
    if (season_ladder_build(obj)) {
        if (!rt_unwinding) rt_ret_stdcall(0, 0);
        return;
    }
    o_00646bb0();
}

/* ItaSerB +0x44 0x646e70 (club, code, stage, &status, fixture, arg) ret 0x18: a stage result of a ladder season goes to
 * the English handler (below); the league's own results (stage 0xff) stay with the class. */
void o_00646e70(void);
RT_WRAP(00646e70, ladder_ita_ser_b_result)
{
    if (season_ladder_to_english(cpu.ecx, g_mem[cpu.esp + 0xc])) {
        rt_jump(F_ENG_RESULT);
        return;
    }
    o_00646e70();
}

/* ---- Results ---- */

/* 1 when the stage of id `stage` (its slot) is the play-out: the last stage, of one round, both of whose clubs (list
 * slots 0 and 1) hold the two places above the direct relegation places. A ladder can reach those places only when
 * build gave no play-out (its rows test). */
static int playout_stage(uint32_t obj, int stage)
{
    const SeasonLadder *l = ladder_now(obj);
    uint32_t arr = rd32(g_mem, obj + COMP_STAGES);
    if (!l || l->playout_direct <= 0 || stage != (int32_t)rd32(g_mem, obj + COMP_STAGE_NOW) || stage < 0 || stage > 1 ||
        !readable(arr))
        return 0;
    uint32_t cup = rd32(g_mem, arr + 4u * (uint32_t)stage), list = readable(cup) ? rd32(g_mem, cup + CUP_LIST) : 0;
    if (!readable(list) || (int16_t)rd16(g_mem, cup + CUP_ROUND_COUNT) != 1) return 0;
    int count = (int16_t)rd16(g_mem, obj + COMP_CLUBS);
    for (uint32_t i = 0; i < 2; i++) {
        int p = place_of(obj, rd32(g_mem, list + 6u * i));
        if (p < count - l->playout_direct - 1 || p > count - l->playout_direct) return 0;
    }
    return 1;
}

/* 1 when the stage of id `stage` is the tie with the division above: slot 0 of a row with upper_tie, one round whose
 * list holds a club that is not in the league's table (the play-out's two clubs both are). */
static int tie_stage(uint32_t obj, int stage)
{
    const SeasonLadder *l = ladder_now(obj);
    uint32_t arr = rd32(g_mem, obj + COMP_STAGES);
    if (!l || !l->upper_tie || stage != 0 || !readable(arr)) return 0;
    uint32_t cup = rd32(g_mem, arr), list = readable(cup) ? rd32(g_mem, cup + CUP_LIST) : 0;
    if (!readable(list) || (int16_t)rd16(g_mem, cup + CUP_ROUND_COUNT) != 1) return 0;
    return !place_of(obj, rd32(g_mem, list)) || !place_of(obj, rd32(g_mem, list + 6));
}

/* EngFirst +0x44 0x576c50 (club, code, stage, &status, fixture, arg) ret 0x18, also the handler of the ladder of a plain
 * league and of ItaSerB: a stage result (stage not 0xff) of a club of the play-out's two places is a play-out result.
 * Code 1 is the winner of the last round, 0 the loser of the final and 2 a loser before it (0x576d23..0x576d52). The
 * loser's row gets status 3: it goes down. */
void o_00576c50(void);
RT_WRAP(00576c50, ladder_result)
{
    uint32_t obj = cpu.ecx, club = rd32(g_mem, cpu.esp + 4);
    int code = (int8_t)g_mem[cpu.esp + 8], stage = g_mem[cpu.esp + 0xc];
    if (stage != 0xff && season_ladder_marked(obj)) {
        const SeasonLadder *l = ladder_now(obj);
        int place = place_of(obj, club), count = (int16_t)rd16(g_mem, obj + COMP_CLUBS);
        /* The play-out is the last stage built (build: the ladder first, then the play-out). */
        if (l && l->playout_direct > 0 && place && place >= count - l->playout_direct - 1 &&
            place <= count - l->playout_direct && playout_stage(obj, stage)) {
            if (code == 0 || code == 2) set_status(obj, place - 1, STATUS_DOWN);
            if (code == 0 || code == 1 || code == 2)
                fprintf(stderr, "recomp: ladder: %s %d: play-out %s: %.40s (place %d)\n", season_change_file(obj),
                        (int16_t)rd16(g_mem, obj + COMP_YEAR), code == 1 ? "won, stays" : "lost, goes down",
                        win_str(club + 4), place);
            rt_ret_stdcall(0, 6);
            return;
        }
    }
    /* The tie with the division above: a winner of this division goes up (the English handler gives its row status 0),
     * and the club of the division above goes down. */
    if (stage != 0xff && season_ladder_marked(obj) && tie_stage(obj, stage)) {
        if (code == 1) {
            int place = place_of(obj, club);
            if (place) season_playoffs_upper_tie_won(obj);
            fprintf(stderr, "recomp: ladder: %s %d: tie with the division above won by %.40s (%s)\n",
                    season_change_file(obj), (int16_t)rd16(g_mem, obj + COMP_YEAR),
                    readable(club) ? win_str(club + 4) : "?", place ? "goes up" : "stays up");
        }
        o_00576c50();
        return;
    }
    if (stage != 0xff && season_ladder_marked(obj) && code == 1)
        fprintf(stderr, "recomp: ladder: %s %d: play-off won by %.40s (place %d)\n", season_change_file(obj),
                (int16_t)rd16(g_mem, obj + COMP_YEAR), readable(club) ? win_str(club + 4) : "?", place_of(obj, club));
    o_00576c50();
}

/* ---- The ties of a round ---- */

typedef struct { int16_t slot, tie, round; int place; } Side;

static void side_get(uint32_t tie, int s, uint32_t list, uint32_t league, Side *v)
{
    v->slot = (int16_t)rd16(g_mem, tie + 2u * (uint32_t)s);
    v->tie = (int16_t)rd16(g_mem, tie + 0x0au + 2u * (uint32_t)s);
    v->round = (int16_t)rd16(g_mem, tie + 0x0eu + 2u * (uint32_t)s);
    v->place = v->slot >= 0 && v->slot < 16 ? place_of(league, rd32(g_mem, list + 6u * (uint32_t)v->slot)) : 0;
}

static void side_set(uint32_t tie, int s, const Side *v)
{
    wr16(g_mem, tie + 2u * (uint32_t)s, (uint16_t)v->slot);
    wr16(g_mem, tie + 0x0au + 2u * (uint32_t)s, (uint16_t)v->tie);
    wr16(g_mem, tie + 0x0eu + 2u * (uint32_t)s, (uint16_t)v->round);
}

int season_ladder_draw_round(uint32_t cup, int round)
{
    if (!season_playoffs_on() || !readable(cup) || round < 0) return 0;
    uint32_t rec = rd32(g_mem, cup + COMP_RECORD), objects = rd32(g_mem, COMP_OBJECTS);
    if (!readable(rec) || !readable(objects)) return 0;
    int32_t id = (int32_t)rd32(g_mem, rec), slots = (int32_t)rd32(g_mem, COMP_SLOTS);
    uint32_t league = id >= 0 && id < slots ? rd32(g_mem, objects + 4u * (uint32_t)id) : 0;
    if (!readable(league) || !season_ladder_marked(league)) return 0;
    uint32_t arr = rd32(g_mem, league + COMP_STAGES);
    int count = (int32_t)rd32(g_mem, league + COMP_STAGE_COUNT), ours = 0;
    for (int i = 0; i < count && i < 2 && readable(arr); i++) ours |= rd32(g_mem, arr + 4u * (uint32_t)i) == cup;
    if (!ours) return 0;
    const SeasonLadder *l = ladder_now(league);
    uint32_t rounds = rd32(g_mem, cup + CUP_ROUNDS), ties = rd32(g_mem, cup + CUP_TIES), list = rd32(g_mem, cup + CUP_LIST);
    int nr = (int16_t)rd16(g_mem, cup + CUP_ROUND_COUNT);
    if (!l || round >= nr || nr > 3 || !readable(rounds) || !readable(ties) || !readable(list)) return 1;
    uint32_t rt = rounds + (uint32_t)round * ROUND_SIZE, t0 = rd32(g_mem, ties + 4u * (uint32_t)round);
    int k = (int16_t)rd16(g_mem, rt + 0x1a), legs = g_mem[rt + 0x21];
    if (k < 1 || k > 4 || !readable(t0)) return 1;
    Side s[2 * 4], seed[2 * 4];
    for (int t = 0; t < k; t++) {
        uint32_t tie = t0 + (uint32_t)t * TIE_SIZE;
        if (g_mem[tie + TIE_BUILT]) return 1;              /* a round already built */
        side_get(tie, 0, list, league, &s[2 * t]);
        side_get(tie, 1, list, league, &s[2 * t + 1]);
        if (!s[2 * t].place || !s[2 * t + 1].place) return 1;     /* a winner to come */
    }
    /* Seed order: the new clubs by place, then the winners by the tie they won (a fixed bracket); with re-seeding every
     * club by its place (the Championship's semi-finals: the 3rd v the lowest place left). */
    int m = 0;
    for (int pass = 0; pass < 2; pass++)
        for (int want = 0; want < 64; want++)
            for (int i = 0; i < 2 * k && m < 2 * k; i++) {
                int fresh = s[i].tie < 0 || l->reseed;
                if (pass == 0 && fresh && s[i].place == want + 1) seed[m++] = s[i];
                if (pass == 1 && !fresh && s[i].tie == want) seed[m++] = s[i];
            }
    if (m != 2 * k) return 1;
    int playout = cup != rd32(g_mem, arr) || (count == 1 && seed[0].place > l->first_place + l->clubs - 1);
    int final = playout || round == nr - 1;
    int one_high = legs != 2 && (rd16(g_mem, rt + 0x0d) & FLAG_HOME_THROUGH);
    for (int t = 0; t < k; t++) {
        int hi, lo;
        season_ladder_pair(k, t, &hi, &lo);
        Side better = seed[hi].place < seed[lo].place ? seed[hi] : seed[lo];
        Side worse = seed[hi].place < seed[lo].place ? seed[lo] : seed[hi];
        /* Two legs: the lower place at home first. One match: the higher place, or the final's ground. */
        int home_worse = legs == 2 || (final && !playout && l->final_at == LADDER_AT_LOWER);
        uint32_t tie = t0 + (uint32_t)t * TIE_SIZE;
        side_set(tie, 0, home_worse ? &worse : &better);
        side_set(tie, 1, home_worse ? &better : &worse);
        /* The rule of level points: a two-leg final or play-out of two clubs level on points gets extra time and
         * penalties (+0x0f, read when the second leg is made). */
        if (l->level_points && final && legs == 2 && k == 1) {
            int level = row_points(league, better.place - 1) == row_points(league, worse.place - 1);
            wr16(g_mem, rt + 0x0f, (uint16_t)season_ladder_points_decide(rd16(g_mem, rt + 0x0f), level));
            /* No mark of extra time, then the higher place (season_ladder_tie_result): penalties decide. */
            if (level) wr16(g_mem, rt + 0x11, 0);
            if (level)
                fprintf(stderr, "recomp: ladder: %s %d: %s of two clubs level on points: extra time and penalties\n",
                        season_change_file(league), (int16_t)rd16(g_mem, league + COMP_YEAR),
                        playout ? "play-out" : "final");
        }
        /* The higher place through after one match: list byte +4 below the other side's (0x51cdb6..0x51cdc1). Over two
         * legs too (+0x0f 0x800): apply_round_rules 0x521d60 compares the same bytes when it ORs +0x0f into the second
         * leg. It keeps 0x800 (the second leg's home side through) only when that side's byte is the lower one
         * (0x521ddf), and with equal bytes (Cup_Stage::Cup_Stage 0x522e00 leaves them 0 here, 0x522fe3) it takes 0x800
         * out and puts penalties 0x1 in (0x521deb..0x521df1). */
        if (one_high || (legs == 2 && (rd16(g_mem, rt + 0x0f) & FLAG_HOME_THROUGH))) {
            g_mem[list + 6u * (uint32_t)better.slot + 4] = (uint8_t)better.place;
            g_mem[list + 6u * (uint32_t)worse.slot + 4] = (uint8_t)worse.place;
        }
        fprintf(stderr, "recomp: ladder: %s %d: %s round %d tie %d: place %d v place %d%s\n",
                season_change_file(league), (int16_t)rd16(g_mem, league + COMP_YEAR), playout ? "play-out" : "play-off",
                round + 1, t + 1, home_worse ? worse.place : better.place, home_worse ? better.place : worse.place,
                legs == 2 ? " (two legs)" : "");
    }
    return 1;
}

/* ---- Extra time, then the higher place ---- */

/* The fixture of a stage of a ladder (its competition record +0x14 is the league's), or 0. */
static uint32_t fixture_league(uint32_t f)
{
    uint32_t rec = rd32(g_mem, f + 0x14), objects = rd32(g_mem, COMP_OBJECTS);
    if (!readable(rec) || !readable(objects)) return 0;
    int32_t id = (int32_t)rd32(g_mem, rec), slots = (int32_t)rd32(g_mem, COMP_SLOTS);
    uint32_t league = id >= 0 && id < slots ? rd32(g_mem, objects + 4u * (uint32_t)id) : 0;
    return readable(league) && season_ladder_marked(league) ? league : 0;
}

/* The round record that a fixture of the league plays: its stage index +0x42 (the Cup_Stage's +0x44, 0x51cd2d; League
 * +0x04 0x685d30 indexes the stage array with it, 0x685dd0..0x685dec) and its round index +0x34, or 0. */
static uint32_t fixture_round(uint32_t league, uint32_t f)
{
    int index = (int8_t)g_mem[f + 0x42], now = (int32_t)rd32(g_mem, league + COMP_STAGE_NOW);
    uint32_t arr = rd32(g_mem, league + COMP_STAGES);
    uint32_t stage = readable(arr) && index >= 0 && index <= now && index < 2 ? rd32(g_mem, arr + 4u * (uint32_t)index) : 0;
    if (!readable(stage)) return 0;
    int round = (int16_t)rd16(g_mem, f + 0x34), nr = (int16_t)rd16(g_mem, stage + CUP_ROUND_COUNT);
    uint32_t rounds = rd32(g_mem, stage + CUP_ROUNDS);
    if (round < 0 || round >= nr || nr > 3 || !readable(rounds)) return 0;
    return rounds + (uint32_t)round * ROUND_SIZE;
}

int season_ladder_tie_result(uint32_t f)
{
    if (!season_playoffs_on() || !readable(f) || cpu.eax != 4) return 0;
    uint32_t league = fixture_league(f), rt = league ? fixture_round(league, f) : 0;
    if (!rt || g_mem[rt + 0x21] != 2 || !(rd16(g_mem, rt + 0x11) & FLAG_HOME_THROUGH) || !(rd16(g_mem, rt + 0x0f) & FLAG_ET))
        return 0;
    g_mem[f + 0x3d] = 8;
    cpu.eax = 1;
    fprintf(stderr, "recomp: ladder: %s %d: level after extra time, the higher place goes through\n",
            season_change_file(league), (int16_t)rd16(g_mem, league + COMP_YEAR));
    return 1;
}

/* A fixture (0x5aa680's argument, the struct that Cup::create_tie_fixtures 0x51cb90 fills: the competition record +0x14
 * from the Cup's +4 at 0x51ccaa, the round index +0x34 from the round's +0x09 at 0x51cd08, the match flags +0x38 at
 * 0x51cd28) of a one-match round whose flags hold 0x800 | 0x2 (write_round, LADDER_ET_HIGHER): the fixture holds only
 * 0x800 or 0x1000 (0x51cdce), and gets the extra time 0x2 back. The match engine plays extra time on 0x2 (0x6bd930),
 * and the tie code then sends the side of 0x800 or 0x1000 through on a level score (0x51c10f..0x51c174, 0x51c323). */
void season_ladder_fixture(uint32_t f)
{
    if (!season_playoffs_on() || !readable(f)) return;
    uint16_t flags = rd16(g_mem, f + 0x38);
    if (!(flags & (FLAG_HOME_THROUGH | FLAG_AWAY_THROUGH)) || (flags & FLAG_ET)) return;
    uint32_t league = fixture_league(f), rt = league ? fixture_round(league, f) : 0;
    if (!rt || g_mem[rt + 0x21] == 2 ||
        (rd16(g_mem, rt + 0x0d) & (FLAG_HOME_THROUGH | FLAG_ET)) != (FLAG_HOME_THROUGH | FLAG_ET))
        return;
    wr16(g_mem, f + 0x38, (uint16_t)(flags | FLAG_ET));
}
